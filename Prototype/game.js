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
    const a=new Float32Array(sim.memory.buffer,sim.readWorld(),72);
    let at=0;
    function group(count,names){
        const keys=names.split(' ');
        return Array.from({length:count},()=>{
            const o={};for(const k of keys)o[k]=a[at++];return o;
        });
    }
    const [main]=group(1,'tick result low');
    main.players=group(2,'x z y yaw pitch alert smoke stun score hide third done action target need cloud len');
    main.drones=group(4,'x z off');main.clouds=group(2,'x z left');main.items=group(5,'x z taken');
    main.exit=group(1,'x z')[0];
    return main;
}
const names=['Migill','Sproot'], colors=['#5ff4ff','#ff9473'];
const renderer=new T.WebGLRenderer({canvas:$('#screen'),antialias:false,powerPreference:'high-performance'});
renderer.autoClear=false;
const camera=new T.PerspectiveCamera(67,1,.065,190);
const scenes=[];
let coop=true,station=true,phase='menu',world,level,quality=0,ratio=1,dirty=true;
let audio,previousTime=0,acc=0,elapsed=0,frames=0;
const held=new Set(),tapped=new Set(),pads=[null,null],before=[0,0],latch=[0,0];
const panes=names.map((name,i)=>{
    const pane=document.createElement('section');pane.className='hud';pane.style.setProperty('--accent',colors[i]);
    pane.innerHTML='<header><b>'+name+'</b><strong></strong></header><div class="warn"><div></div></div><small></small><canvas class="map" width="160" height="180"></canvas><div class="reticle"></div><div class="prompt"></div><div class="foot"><span></span><span></span></div>';
    hud.appendChild(pane);
    return pane;
});
$('#clock').style.zIndex=2;
function resize(){
    const maxPixels=[2200000,1050000,4200000][quality];
    ratio=Math.min(quality===2?1.5:1,devicePixelRatio,Math.sqrt(maxPixels/innerWidth/innerHeight));
    renderer.setPixelRatio(ratio);renderer.setSize(innerWidth,innerHeight);
    dirty=true;elapsed=frames=0;
}
addEventListener('resize',resize);resize();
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
function show(next){
    phase=next;dirty=true;acc=0;tapped.clear();latch.fill(0);elapsed=frames=0;
    panel.hidden=next==='play';hud.hidden=!panel.hidden;help.hidden=true;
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
}
function go(){
    sound();
    if(phase!=='pause')reset();
    show('play');beep(540);
}
function menuKey(code){
    if(!help.hidden){if(['Escape','Enter','KeyH','Back'].includes(code))help.hidden=true;return;}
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
$('#home').onclick=()=>show('menu');
$('#quality').onclick=()=>{
    quality=(quality+1)%3;$('#quality').textContent='Якість • '+['Авто','Еко','Висока'][quality];resize();
};
addEventListener('keydown',e=>{
    if(e.ctrlKey||e.altKey||e.metaKey||e.code==='Tab')return;
    if(['ArrowLeft','ArrowUp','ArrowDown','ArrowRight','Space','Enter'].includes(e.code))e.preventDefault();
    if(e.repeat)return;

    held.add(e.code);tapped.add(e.code);menuKey(e.code);
});
addEventListener('keyup',e=>held.delete(e.code));
function pause(){
    held.clear();tapped.clear();if(phase==='play')show('pause');
}
addEventListener('blur',pause);document.addEventListener('visibilitychange',()=>{if(document.hidden)pause();});
const layouts=[
    ['KeyA','KeyD','KeyW','KeyS','KeyQ','KeyE','KeyF','KeyG','KeyR','Space','KeyC'],
    ['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','Comma','Period','KeyJ','KeyK','KeyL','KeyM','KeyN']
];
function poll(){
    let all=[];
    try{all=Array.from(navigator.getGamepads?.()||[]).filter(p=>p?.connected);}catch{}
    for(let i=0;i<2;i++)if(pads[i]!=null && !all.some(p=>p.index===pads[i])){
        pads[i]=null;before[i]=latch[i]=0;pause();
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
        const entering=phase!=='play'||!help.hidden;
        if(entering){
            for(const [button,code] of [[0,'Enter'],[1,'Back'],[2,'KeyH'],[3,'Home'],[9,'Enter'],
                [12,'ArrowUp'],[13,'ArrowDown'],[14,'ArrowLeft'],[15,'ArrowRight']]){
                if(edge&(1<<button)){menuKey(code);break;}
            }
        }else if(edge&512)show('pause');
        const axis=j=>{
            const v=pad?.axes[j]||0;return Math.sign(v)*Math.max(0,(Math.abs(v)-.16)/.84);
        };
        const key=j=>+held.has(k[j]);
        const buttons=[2,1,3,0,11];
        for(let j=0;j<5;j++)if(!entering && ((edge&(1<<buttons[j]))||tapped.has(k[j+6])))latch[i]|=1<<j;
        data.push([key(1)-key(0)||axis(0),key(3)-key(2)||axis(1),key(5)-key(4)||axis(2),-axis(3)]);
    }
    tapped.clear();return data;
}
function map(canvas,i){
    const c=canvas.getContext('2d');c.setTransform(5,0,0,5,80,90);
    c.clearRect(-16,-18,32,36);
    for(const o of boxes){
        c.fillStyle=o.type===2?'#46c9d8':'#65738c';c.fillRect(o.x-o.w/2,o.z-o.d/2,o.w,o.d);
    }
    c.fillStyle='#caf34d';c.fillRect(-2,-18,4,1);
    for(const g of world.items)if(!g.taken){
        c.save();c.translate(g.x,g.z);c.rotate(.785);c.fillRect(-.72,-.72,1.44,1.44);c.restore();
    }
    for(const d of world.drones)if(!d.off){
        c.fillStyle='#ff5944';c.beginPath();c.arc(d.x,d.z,.81,0,6.29);c.fill();
    }
    for(let j=0;j<2;j++)if(i===j||coop){
        const a=world.players[j];c.save();c.translate(a.x,a.z);c.rotate(a.yaw);
        c.fillStyle=colors[j];c.beginPath();c.moveTo(0,-1.7);c.lineTo(1.05,1);c.lineTo(0,.64);c.lineTo(-1.05,1);c.fill();c.restore();
    }
}
function drawHUD(){
    const sec=Math.ceil(180-world.tick/60),time=Math.floor(sec/60)+'∶'+String(sec%60).padStart(2,'0');
    const gravity=world.low?'0.3 G':'1 G';
    const countdown=Math.ceil((world.low?14:8)-world.tick/60%14);
    $('#clock').innerHTML=time+'<br><small>'+(station?gravity+' · '+countdown+'с':'ДВІР')+'</small>';
    for(let i=0;i<2;i++){
        const a=world.players[i],pane=panes[i],find=s=>pane.querySelector(s);
        find('strong').textContent=coop?'◆ '+(5-a.need)+' / 5':'◆ '+a.score+' / 3';
        find('.warn div').style.width=a.alert*100+'%';
        find('small').textContent=a.done?'На виході':a.hide>=0?'У схованці':a.cloud?'У диму':
            a.alert>.01?'Увага  '+Math.round(a.alert*100)+'%':a.need<=0?'До виходу':'Непомітно';
        const k=pads[i]!==null?['X','Y','B','A','R3']:i?['J','L','K','M','N']:['F','R','G','Пробіл','C'];
        const act=['','Взяти модуль','Сховатися','Вийти зі схованки','Завершити','Зайнято'][a.action];
        find('.prompt').textContent=a.stun?'Оглушення  '+a.stun.toFixed(1)+' с':a.done?'Чекаємо напарника':
            act?(a.action===5?'':k[0]+'  ·  ')+act:a.target>=0?k[1]+'  ·  Оглушити':'';
        find('.foot span').textContent=k[2]+'  Дим'+(a.smoke?'  '+Math.ceil(a.smoke)+' с':'  ✓');
        find('.foot span:last-child').textContent=k[3]+'  Стрибок    /    '+k[4]+'  Камера';
        map(find('canvas'),i);
    }
}
function draw(){
    const w=innerWidth,h=innerHeight;
    renderer.setScissorTest(false);renderer.clear();
    level.update(world);
    if(phase!=='play'){
        renderer.setViewport(0,0,w,h);
        camera.aspect=w/h;camera.fov=57;camera.updateProjectionMatrix();
        if(station){camera.position.set(-10,5.25,7.8);camera.lookAt(-3,4,-12);}
        else{camera.position.set(-10,3.8,7.5);camera.lookAt(-4,3.5,-12);}
        level.heroes.forEach(g=>g.visible=true);
        renderer.render(level.scene,camera);dirty=false;return;
    }
    renderer.setScissorTest(true);
    for(let i=0;i<2;i++){
        const a=world.players[i],s=Math.sin(a.yaw),c=Math.cos(a.yaw);
        const first=a.len<.8;
        const x=Math.floor(w*i/2),width=Math.floor(w*(i+1)/2)-x;
        renderer.setViewport(x,0,width,h);renderer.setScissor(x,0,width,h);
        camera.aspect=width/h;camera.fov=first?79:70;camera.updateProjectionMatrix();
        camera.position.set(a.x-(first?0:a.len*s),a.y+(first?1.6:2.55),a.z+(first?0:a.len*c));
        camera.rotation.set(a.pitch-(first?.095:.29),-a.yaw,0,'YXZ');
        level.heroes.forEach((g,j)=>{
            const b=world.players[j];g.visible=b.hide<0&&!b.done&&(i===j?!first:!b.cloud);
        });
        renderer.render(level.scene,camera);
    }
    drawHUD();
}
function frame(now){
    const elapsedMs=now-previousTime;previousTime=now;const data=poll();
    if(phase==='play'){
        acc+=Math.min(.2,elapsedMs/1000);
        const past=world;
        while(acc>=1/60){
            sim.advance(...data[0],latch[0],...data[1],latch[1]);latch.fill(0);acc-=1/60;
        }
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
