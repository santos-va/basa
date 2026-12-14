import * as T from 'three';
import {create} from './scene.js';

const $=s=>document.querySelector(s), panel=$('#panel'),help=$('#help'),hud=$('#hud');
const module=new WebAssembly.Module(Uint8Array.from(atob('__ROUND__'),x=>x.charCodeAt(0)));
const sim=new WebAssembly.Instance(module).exports;
const boxes=Array.from({length:sim.countBoxes()},(_,i)=>{
    const address=sim.layout()+24*i;
    const [x,z,w,d,h]=new Float32Array(sim.memory.buffer,address,5);
    return {x,z,w,d,h,type:new Int32Array(sim.memory.buffer,address+20,1)[0]};
});
function state(){
    const a=new Float32Array(sim.memory.buffer,sim.readWorld(),68);
    let at=0;
    function group(count,names){
        const keys=names.split(' ');
        return Array.from({length:count},()=>{
            const o={};for(const k of keys)o[k]=a[at++];return o;
        });
    }
    const [main]=group(1,'tick result low');
    main.players=group(2,'x z y facingX facingZ alert smoke stun score hide done action target need cloud');
    main.drones=group(4,'x z off');main.clouds=group(2,'x z left');main.items=group(5,'x z taken');
    main.exit=group(1,'x z')[0];
    return main;
}
const names=['Migill','Sproot'], colors=['#5ff4ff','#ff9473'];
const stage=$('#stage'),markers=$('#markers');
const mapBar=$('#map-bar'),landmarks=$('#landmarks'),closeMap=$('#close-map');
const renderer=new T.WebGLRenderer({canvas:$('#screen'),antialias:false,powerPreference:'high-performance'});
const menuCamera=new T.PerspectiveCamera(57,1,.065,190);
const arenaCamera=new T.OrthographicCamera(-1,1,1,-1,.1,220);
const field=new T.Box3();
for(const box of boxes){
    // Include both the ground and the badge above a hero at the top of a low-G jump.
    field.expandByPoint(new T.Vector3(box.x-box.w/2,0,box.z-box.d/2));
    field.expandByPoint(new T.Vector3(box.x+box.w/2,5.4,box.z+box.d/2));
}
const center=field.getCenter(new T.Vector3()),extent=field.getSize(new T.Vector3());
const tilt=Math.PI/3;
arenaCamera.position.copy(center).add(new T.Vector3(0,40*Math.sin(tilt),40*Math.cos(tilt)));
arenaCamera.lookAt(center);
arenaCamera.updateMatrixWorld();
const scenes=[];
let coop=true,station=false,phase='menu',world,level,quality=0,ratio=1,dirty=true;
let mapOpen=false,returnFocus,skipMapElapsed=false;
let audio,previousTime=0,acc=0,elapsed=0,frames=0;
const held=new Set(),tapped=new Set(),pads=[null,null],before=[0,0],latch=[0,0];
// Keep each player's last input source so a keyboard player never vibrates an idle pad.
const padDriving=[false,false],keyboardLatch=[0,0],activeActuators=[null,null];
function stopTouch(){
    for(const actuator of activeActuators){
        try{actuator?.reset?.()?.catch(()=>{});}catch{}
    }
    activeActuators.fill(null);
}
function touch(slot,pad,contact){
    const actuator=pad?.vibrationActuator;
    if(!contact || !actuator?.playEffect)return;
    const values=new Float32Array(sim.memory.buffer,sim.contactPulse(contact),3);
    const [strongMagnitude,weakMagnitude,duration]=values;
    if(!duration)return;
    try{
        const result=actuator.playEffect('dual-rumble',{duration,strongMagnitude,weakMagnitude});
        activeActuators[slot]=actuator;
        result?.catch(()=>{}); // Browser policy or a disconnected device may reject playback.
    }catch{}
}
const panes=names.map((name,i)=>{
    const pane=document.createElement('section');pane.className='hud';pane.style.setProperty('--accent',colors[i]);
    pane.innerHTML='<header><span class="number">'+(i+1)+'</span><b>'+name+'</b><strong></strong></header><div class="warn"><div></div></div><div class="info"><small></small><span class="prompt"></span></div><div class="foot"><span></span><span></span></div>';
    hud.appendChild(pane);
    const find=s=>pane.querySelector(s);
    return {score:find('strong'),alert:find('.warn div'),status:find('small'),prompt:find('.prompt'),smoke:find('.foot span'),jump:find('.foot span:last-child')};
});
const badges=names.map((name,i)=>{
    const badge=document.createElement('span');
    badge.className='marker';badge.textContent=i+1;badge.style.setProperty('--accent',colors[i]);
    markers.appendChild(badge);
    return {element:badge,position:new T.Vector3()};
});
const timeLabel=$('#time'),objectiveLabel=$('#objective'),gravityLabel=$('#gravity');
function pin(symbol,style){
    const node=document.createElement('span');
    node.className=style;node.textContent=symbol;landmarks.appendChild(node);
    return node;
}
const itemPins=Array.from({length:5},()=>pin('◆','map-item'));
const exitPin=pin('↑ Вихід','map-exit'),pinPosition=new T.Vector3();
let width=1,height=1;
function resize(){
    width=Math.max(1,stage.clientWidth);height=Math.max(1,stage.clientHeight);
    const maxPixels=[2200000,1050000,4200000][quality];
    ratio=Math.min(quality===2?1.5:1,devicePixelRatio,Math.sqrt(maxPixels/width/height));
    renderer.setPixelRatio(ratio);renderer.setSize(width,height,false);
    menuCamera.aspect=width/height;menuCamera.updateProjectionMatrix();
    const projectedHeight=extent.z*Math.sin(tilt)+extent.y*Math.cos(tilt);
    // Leave room for the screen-sized badges even in a short or narrow window.
    const scale=Math.min(Math.max(1,width-40)/extent.x,Math.max(1,height-52)/projectedHeight);
    arenaCamera.right=width/(2*scale);arenaCamera.left=-arenaCamera.right;
    arenaCamera.top=height/(2*scale);arenaCamera.bottom=-arenaCamera.top;
    arenaCamera.updateProjectionMatrix();
    dirty=true;elapsed=frames=0;
}
new ResizeObserver(resize).observe(stage);resize();
function beep(hz,len=.1){
    if(!audio || audio.state!=='running')return;
    const g=audio.createGain(),s=audio.createOscillator(),t=audio.currentTime;
    s.frequency.value=hz;s.type='sine';g.gain.setValueAtTime(.055,t);g.gain.exponentialRampToValueAtTime(.001,t+len);
    s.connect(g);g.connect(audio.destination);s.start();s.stop(t+len);
}
function sound(){
    if(!window.AudioContext)return;
    audio??=new AudioContext();if(audio.state==='suspended')audio.resume().catch(()=>{});
}
function reset(){
    sim.reset(+coop,+station);world=state();
    level=scenes[+station]??=create(station,boxes);
    level.update(world);dirty=true;
}
function choose(c,s){
    coop=c;station=s;
    for(const [id,active] of [['coop',c],['duel',!c],['orbit',s],['yard',!s]]){
        $('#'+id).classList.toggle('active',active);$('#'+id).setAttribute('aria-pressed',active);
    }
    $('#desc').textContent=(c?'Зберіть 5 модулів і разом дістаньтеся виходу.':'Збери 3 модулі й дістанься виходу першим.')+
        (s?' Гравітація змінюється кожні 6–8 с.':' Ховайтеся від патрулів у світлі гірлянд.');
    reset();
}
function setVisibility(){
    panel.hidden=mapOpen||phase==='play';
    hud.hidden=mapOpen||phase!=='play';
    markers.hidden=!mapOpen&&phase!=='play';
    landmarks.hidden=mapBar.hidden=!mapOpen;
}
function setMap(open){
    mapOpen=open;
    if(open)stopTouch();
    if(open){
        returnFocus=document.activeElement;
        $('#map-place').textContent=(station?'Станція «Орбіта»':'Нічний двір')+' · '+(coop?'Кооперація':'Дуель');
    }
    // Keep the underlying phase, fixed-step remainder and round intact.
    setVisibility();held.clear();tapped.clear();latch.fill(0);keyboardLatch.fill(0);resize();
    skipMapElapsed=!open && phase==='play';
    if(open)closeMap.focus({preventScroll:true});
    else if(returnFocus?.getClientRects().length)returnFocus.focus({preventScroll:true});
}
function show(next){
    if(next!=='result')stopTouch();
    phase=next;dirty=true;acc=0;tapped.clear();latch.fill(0);keyboardLatch.fill(0);elapsed=frames=0;
    mapOpen=false;skipMapElapsed=false;setVisibility();help.hidden=true;
    $('#choices').hidden=next!=='menu';$('#home').hidden=next==='menu';
    $('footer span:last-child').hidden=next!=='menu';
    $('h1').className=next==='menu'?'':'compact';
    $('#tag').textContent=next==='menu'?'Локальний стелс • 2 гравці':(coop?'Кооперація':'Дуель')+'   /   '+(station?'Орбіта':'Нічний двір');
    const results=['','Migill виграв','Sproot виграв','Разом вийшли!','Нічия','Час вийшов'];
    $('h1').textContent=next==='menu'?'BASA':next==='pause'?'Пауза':results[world.result];
    $('#go span').textContent=next==='pause'?'Продовжити':next==='result'?'Ще раунд':'Почати гру';
    if(next==='menu')choose(coop,station);
    if(next==='result')$('#desc').textContent='Модулі   /   Migill  '+world.players[0].score+'   •   Sproot  '+world.players[1].score;
    if(next==='pause')$('#desc').textContent='Гра призупинена для обох. Можна підключити геймпад або продовжити на клавіатурі.';
    resize();
}
function go(){
    sound();
    if(phase!=='pause')reset();
    show('play');beep(540);
}
function menuKey(code){
    if(!help.hidden){if(['Escape','Enter','KeyH','Back'].includes(code))help.hidden=true;return;}
    if(code==='Tab'){setMap(!mapOpen);return;}
    if(mapOpen){
        if(['Escape','Back','Enter'].includes(code))setMap(false);
        return;
    }
    if(code==='Escape'||code==='Back'){
        if(phase==='play')show('pause');else if(phase==='pause')go();else if(phase==='result')show('menu');
        return;
    }
    if(phase==='play')return;
    if(code==='KeyH')help.hidden=false;
    if(code==='Enter')go();
    if(code==='Home'&&phase!=='menu')show('menu');
    if(phase!=='menu')return;
    if(code==='ArrowLeft'||code==='ArrowRight')choose(!coop,station);
    if(code==='ArrowUp'||code==='ArrowDown')choose(coop,!station);
}
$('#coop').onclick=()=>choose(true,station);$('#duel').onclick=()=>choose(false,station);
$('#orbit').onclick=()=>choose(coop,true);$('#yard').onclick=()=>choose(coop,false);
$('#go').onclick=go;$('#guide').onclick=()=>help.hidden=false;$('#back').onclick=()=>help.hidden=true;
$('#open-map').onclick=$('#play-map').onclick=()=>setMap(true);
closeMap.onclick=()=>setMap(false);
$('#home').onclick=()=>show('menu');
$('#quality').onclick=()=>{
    quality=(quality+1)%3;$('#quality').textContent='Якість • '+['Авто','Еко','Висока'][quality];resize();
};
addEventListener('keydown',e=>{
    if(e.ctrlKey||e.altKey||e.metaKey)return;
    if(e.code==='Tab'&&(e.shiftKey||!help.hidden))return;
    if(['ArrowLeft','ArrowUp','ArrowDown','ArrowRight','Space','Enter','Tab'].includes(e.code))e.preventDefault();
    if(e.repeat)return;

    held.add(e.code);tapped.add(e.code);menuKey(e.code);
});
addEventListener('keyup',e=>held.delete(e.code));
function pause(){
    stopTouch();held.clear();tapped.clear();if(phase==='play')show('pause');
}
addEventListener('blur',pause);document.addEventListener('visibilitychange',()=>{if(document.hidden)pause();});
const layouts=[
    ['KeyA','KeyD','KeyW','KeyS','KeyF','KeyG','KeyR','Space'],
    ['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','KeyJ','KeyK','KeyL','KeyM']
];
function poll(){
    let all=[];
    let screenCommand=false;
    try{all=Array.from(navigator.getGamepads?.()||[]).filter(p=>p?.connected);}catch{}
    for(let i=0;i<2;i++)if(pads[i]!=null && !all.some(p=>p.index===pads[i])){
        if(phase==='play')screenCommand=true;
        pads[i]=null;padDriving[i]=false;before[i]=latch[i]=keyboardLatch[i]=0;pause();
    }
    for(const g of all)if(!pads.includes(g.index)&&pads.includes(null)&&g.buttons.some(b=>b.pressed)){
        const index=pads.indexOf(null);
        pads[index]=g.index;
        // A join/reconnect press must never start a round, jump or spend an ability.
        before[index]=0xffff;
    }
    const data=[];
    for(let i=0;i<2;i++){
        const pad=all.find(p=>p.index===pads[i]),k=layouts[i];
        const label=names[i]+'  /  '+(pad?'Геймпад '+(i+1):i?'Стрілки':'WASD');
        const node=i?$('#two'):$('#one');if(node.textContent!==label)node.textContent=label;
        let mask=0;
        if(pad)for(let j=0;j<16;j++)if(pad.buttons[j]?.pressed)mask|=1<<j;
        const edge=mask&~before[i];before[i]=mask;
        const entering=mapOpen||phase!=='play'||!help.hidden;
        if(!screenCommand && (edge&256) && help.hidden){
            setMap(!mapOpen);screenCommand=true;
        }else if(!screenCommand && mapOpen){
            if(edge&2){setMap(false);screenCommand=true;}
        }else if(!screenCommand && entering){
            for(const [button,code] of [[0,'Enter'],[1,'Back'],[2,'KeyH'],[3,'Home'],[9,'Enter'],
                [12,'ArrowUp'],[13,'ArrowDown'],[14,'ArrowLeft'],[15,'ArrowRight']]){
                if(edge&(1<<button)){menuKey(code);screenCommand=true;break;}
            }
        }else if(!screenCommand && (edge&512)){show('pause');screenCommand=true;}
        const axis=j=>{
            const v=pad?.axes[j]||0;return Math.sign(v)*Math.max(0,(Math.abs(v)-.16)/.84);
        };
        const key=j=>+held.has(k[j]);
        const buttons=[2,1,3,0];
        let padAction=false;
        for(let j=0;j<buttons.length;j++){
            if(screenCommand || entering)continue;
            if(tapped.has(k[j+4]))keyboardLatch[i]|=1<<j;
            if(edge&(1<<buttons[j])){latch[i]|=1<<j;padAction=true;}
        }
        latch[i]|=keyboardLatch[i];
        const kx=key(1)-key(0),kz=key(3)-key(2),px=axis(0),pz=axis(1);
        if(kx || kz || keyboardLatch[i])padDriving[i]=false;
        else if(px || pz || padAction)padDriving[i]=true;
        data.push({x:kx||px,z:kz||pz,pad});

    }
    tapped.clear();return data;
}
function setText(node,value){
    if(node.textContent!==value)node.textContent=value;
}
function drawHUD(){
    const sec=Math.ceil(180-world.tick/60);
    setText(timeLabel,Math.floor(sec/60)+':'+String(sec%60).padStart(2,'0'));
    setText(objectiveLabel,coop?'Модулі '+(5-world.players[0].need)+' / 5':'Дуель · до 3');
    const countdown=Math.ceil((world.low?14:8)-world.tick/60%14);
    setText(gravityLabel,station?(world.low?'0.3 G':'1 G')+' · '+countdown+' с':'Нічний двір');
    for(let i=0;i<2;i++){
        const a=world.players[i],pane=panes[i];
        setText(pane.score,coop?'':'◆ '+a.score+' / 3');
        pane.alert.style.width=a.alert*100+'%';
        setText(pane.status,a.done?'На виході':a.hide>=0?'У схованці':a.cloud?'У диму':
            a.alert>.01?'Увага '+Math.round(a.alert*100)+'%':a.need<=0?'До виходу':'Непомітно');
        const k=pads[i]!==null?['X','Y','B','A']:i?['J','L','K','M']:['F','R','G','Пробіл'];
        const act=['','Взяти модуль','Сховатися','Вийти зі схованки','Завершити','Зайнято'][a.action];
        setText(pane.prompt,a.stun?'Оглушення '+a.stun.toFixed(1)+' с':a.done?'Чекаємо напарника':
            act?(a.action===5?'':k[0]+' · ')+act:a.target>=0?k[1]+' · Оглушити':'');
        setText(pane.smoke,k[2]+' Дим'+(a.smoke?' '+Math.ceil(a.smoke)+' с':' ✓'));
        setText(pane.jump,k[3]+' Стрибок');
    }
}
function placeBadges(){
    for(let i=0;i<2;i++){
        const a=world.players[i],p=badges[i].position;
        const locker=boxes[a.hide];
        if(locker)p.set(locker.x,locker.h+.2,locker.z);
        else p.set(a.x,a.y+2,a.z);
        p.project(arenaCamera);
        p.x=(1+p.x)*width/2;p.y=(1-p.y)*height/2;
    }
    const a=badges[0].position,b=badges[1].position;
    // Keep both numbers readable if the players stand on exactly the same spot.
    if(Math.abs(a.y-b.y)<24 && Math.abs(a.x-b.x)<22){
        const mid=(a.x+b.x)/2,direction=a.x<=b.x?1:-1;
        a.x=mid-11*direction;b.x=mid+11*direction;
    }
    for(const {element,position} of badges)
        element.style.transform='translate('+Math.round(position.x-10)+'px,'+Math.round(position.y-24)+'px)';
}
function placeLandmarks(){
    function anchor(node,x,y,z){
        pinPosition.set(x,y,z).project(arenaCamera);
        node.style.left=(1+pinPosition.x)*width/2+'px';
        node.style.top=(1-pinPosition.y)*height/2+'px';
    }
    world.items.forEach((item,i)=>{
        const node=itemPins[i];
        node.hidden=!!item.taken;
        if(!node.hidden)anchor(node,item.x,1.3,item.z);
    });
    anchor(exitPin,world.exit.x,3.8,world.exit.z);
}
function draw(){
    const overview=mapOpen||phase==='play';
    level.update(world,overview);
    if(overview){
        renderer.render(level.scene,arenaCamera);
        placeBadges();
        if(mapOpen)placeLandmarks();
        else drawHUD();
    }else{
        if(station){menuCamera.position.set(-10,5.25,7.8);menuCamera.lookAt(-3,4,-12);}
        else{menuCamera.position.set(-10,3.8,7.5);menuCamera.lookAt(-4,3.5,-12);}
        renderer.render(level.scene,menuCamera);
    }
    dirty=false;
}
function frame(now){
    const elapsedMs=now-previousTime;previousTime=now;const data=poll();
    if(phase==='play'&&!mapOpen){
        if(!skipMapElapsed)acc+=Math.min(.2,elapsedMs/1000);
        skipMapElapsed=false;
        const past=world;
        const contacts=[0,0];
        while(acc>=1/60){
            const events=sim.advance(data[0].x,data[0].z,latch[0],data[1].x,data[1].z,latch[1]);
            for(let i=0;i<2;i++)if(padDriving[i] && !keyboardLatch[i]){
                // Higher contact IDs take priority if rendering spans multiple simulation ticks.
                contacts[i]=Math.max(contacts[i],(events >>> (8*i)) & 255);
            }
            latch.fill(0);keyboardLatch.fill(0);acc-=1/60;
        }
        for(let i=0;i<2;i++)touch(i,data[i].pad,contacts[i]);
        world=state();
        if(world.low!==past.low)beep(320);
        world.players.forEach((a,i)=>{
            const b=past.players[i];
            if(a.score>b.score)beep(900,.24);
            if(a.alert>.3&&b.alert<=.3)beep(185,.27);
            if(a.smoke>b.smoke||a.stun>b.stun)beep(100,.3);
        });
        if(world.result){show('result');beep(680,.4);}
        if(!quality){
            frames++;
            elapsed+=elapsedMs;
            if(frames>=60){
                if(elapsed>1330 && ratio>.6){
                    ratio=Math.max(.6,ratio*.84);renderer.setPixelRatio(ratio);
                }
                frames=elapsed=0;
            }
        }
        draw();
    }else if(dirty)draw();
    requestAnimationFrame(frame);
}
show('menu');requestAnimationFrame(frame);
