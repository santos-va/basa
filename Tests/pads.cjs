// Play the single-file build with two virtual standard pads, then two keyboard layouts.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
(async()=>{
    const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',
        args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
    try{
        const page=await browser.newPage({viewport:{width:960,height:540}});
        const errors=[];
        page.on('pageerror',e=>errors.push(String(e)));
        page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
        await page.addInitScript(()=>{
            let cb,now=0;
            window.requestAnimationFrame=f=>cb=f;
            let devices=[];
            window.pulses=[];
            window.rejectedSlot=null;
            const actuators=[0,1].map(slot=>({
                playEffect(type,params){
                    window.pulses.push({slot,type,...params});
                    return slot===window.rejectedSlot ? Promise.reject(new Error('Actuator unavailable')) : Promise.resolve('complete');
                },
                reset(){return Promise.resolve('complete');}
            }));
            Object.defineProperty(navigator,'getGamepads',{value:()=>devices});
            window.tick=(first,second,ms)=>{
                devices=[first,second].flatMap((data,i)=>data==null?[]:[{
                    index:i?5:1,connected:true,mapping:'standard',vibrationActuator:actuators[i],
                    axes:data.slice(1),buttons:Array.from({length:16},(_,j)=>({pressed:j===data[0]}))
                }]);
                cb(now+=ms);
                const stage=document.querySelector('#screen').getBoundingClientRect();
                const markers=Array.from(document.querySelectorAll('#markers .marker'),el=>{
                    const rect=el.getBoundingClientRect();
                    return {x:(rect.left+rect.right)/2,y:(rect.top+rect.bottom)/2,
                        visible:rect.width>0 && rect.height>0 && rect.left>=stage.left && rect.right<=stage.right &&
                            rect.top>=stage.top && rect.bottom<=stage.bottom && el.checkVisibility({opacityProperty:true,visibilityProperty:true})};
                });
                const mapOpen=document.querySelector('#map-bar')?.hidden===false;
                return {title:document.querySelector('h1').textContent,
                    labels:document.querySelector('footer').innerText,
                    playing:document.querySelector('#panel').hidden && !mapOpen,markers,mapOpen,
                    time:document.querySelector('#time').textContent,
                    controls:[...document.querySelectorAll('.foot')].map(e=>e.innerText),
                    prompts:[...document.querySelectorAll('.prompt')].map(e=>e.textContent),
                    selected:[...document.querySelectorAll('#choices .active')].map(e=>e.id)};
            };
        });
        await page.goto(pathToFileURL('Basa.html').href);
        const tick=(a=[],b=[],ms=34)=>page.evaluate(args=>window.tick(...args),[a,b,ms]);
        const pulses=()=>page.evaluate(()=>window.pulses.splice(0));
        const snap=async name=>{if(process.env.CAPTURE)await page.screenshot({path:process.env.CAPTURE+'/'+name+'.png'});};
        const visiblePair=m=>{
            assert(m.playing,'Expected a running round');
            assert.equal(m.markers.length,2,'Each player needs a world marker');
            assert(m.markers.every(p=>p.visible),'Both markers must fit in the active play area');
        };
        let m=await tick([0],[0]);
        assert(!m.playing && /Геймпад 1/i.test(m.labels) && /Геймпад 2/i.test(m.labels));
        assert(/Migill/i.test(m.labels) && /Sproot/i.test(m.labels));
        assert.deepEqual(m.selected,['coop','yard']);
        await snap('lobby');
        await tick();
        assert.deepEqual((await tick([],[15])).selected,['duel','yard']);
        assert.deepEqual((await tick([13])).selected,['duel','orbit']);
        await tick();
        assert.deepEqual((await tick([12])).selected,['duel','yard']);
        await page.keyboard.press('Tab');
        assert((await tick()).mapOpen,'Tab opens the tactical map from the lobby');
        await page.keyboard.press('Tab');
        m=await tick();
        assert(!m.mapOpen && !m.playing && m.title==='BASA');
        assert.deepEqual(m.selected,['duel','yard'],'Closing the map preserves lobby choices');
        assert((await tick([],[0])).playing);
        const start=await tick();
        visiblePair(start);
        await snap('yard');
        const map=await tick([],[8],0);
        assert(map.mapOpen,'Either controller can open the tactical map');
        assert.equal(await page.locator('#landmarks .map-item:visible').count(),5);
        assert(await page.locator('#landmarks .map-exit').isVisible());
        await snap('tactical-map');
        for(let i=0;i<8;i++)m=await tick([-1,-1,0],[-1,1,0],200);
        assert(m.mapOpen && m.markers.every(p=>p.visible));
        assert.deepEqual(m.markers,map.markers,'Map must freeze both heroes while their sticks are held');
        m=await tick([8],[],0);
        visiblePair(m);
        assert.equal(m.time,start.time,'Round clock must be frozen across the map');
        assert.deepEqual(m.markers,start.markers,'Closing the map must restore the live view at the same positions');
        m=await tick([1,-1,0,0,0],[-1,1,0,0,0],150);
        visiblePair(m);
        const smokePulses=await pulses();
        assert.equal(smokePulses.length,1,'Smoke deployment should give one pulse to its owner');
        assert.equal(smokePulses[0].slot,0);assert.equal(smokePulses[0].type,'dual-rumble');
        assert(smokePulses[0].duration>0 && smokePulses[0].strongMagnitude>0);
        assert(m.markers[0].x<start.markers[0].x-1 && m.markers[1].x>start.markers[1].x+1,
            'Opposite sticks must move different heroes apart on screen');
        assert(m.controls[0].includes('12')&&!m.controls[1].includes('12'));
        assert(m.prompts.every(t=>t.includes('Сховатися')));
        await page.evaluate(()=>window.rejectedSlot=1);
        await tick([2],[2]);
        const lockerPulses=await pulses();
        assert.deepEqual(lockerPulses.map(p=>p.slot),[0,1],'Both simultaneous locker entries should reach their own pad');
        assert.notEqual(lockerPulses[0].duration,smokePulses[0].duration);
        m=await tick();assert(m.prompts.every(t=>t.includes('Вийти зі схованки')));
        visiblePair(m);
        await snap('lockers');
        // A connected gamepad stays quiet if its player exits via the keyboard.
        await page.keyboard.press('f');await tick([],[]);await tick();
        assert.deepEqual(await pulses(),[]);
        await page.keyboard.press('f');await tick([],[]);await tick();
        assert.deepEqual(await pulses(),[]);
        await tick([2],[2]);await tick();
        const exits=await pulses();
        assert.deepEqual(exits.map(p=>p.slot),[0,1]);
        assert.notEqual(exits[0].duration,lockerPulses[0].duration);
        m=await tick(null,[]);assert(!m.playing&&m.title==='Пауза');
        assert((await tick(null,[8])).mapOpen,'The map opens from pause');
        await page.keyboard.press('Escape');
        m=await tick(null,[]);
        assert(!m.mapOpen && !m.playing && m.title==='Пауза','Closing the map must return to pause');
        m=await tick([0],[]);assert(!m.playing);
        await tick();assert((await tick([9],[])).playing);
        await tick();assert(!(await tick([],[9])).playing);
        assert.equal((await tick([3])).title,'BASA');

        // With both pads removed in the lobby, the same two slots accept WASD and arrows.
        m=await tick(null,null);
        assert(m.labels.includes('WASD') && /Стрілки/i.test(m.labels));
        await page.keyboard.press('ArrowRight');
        await page.keyboard.press('ArrowUp');
        assert.deepEqual((await tick(null,null)).selected,['coop','orbit']);
        await page.keyboard.press('Enter');
        const standing=await tick(null,null);
        await page.keyboard.down('w');
        await page.keyboard.down('ArrowDown');
        m=await tick(null,null,150);
        await page.keyboard.up('w');
        await page.keyboard.up('ArrowDown');
        visiblePair(m);
        assert(m.markers[0].y<standing.markers[0].y-1 && m.markers[1].y>standing.markers[1].y+1,
            'W and down arrow must move different heroes in opposite screen directions');
        await snap('orbit');
        await page.locator('#play-map').click({force:true});
        assert((await tick(null,null)).mapOpen,'The in-game HUD button opens the map');
        await page.locator('#close-map').click({force:true});
        visiblePair(await tick(null,null));
        await page.keyboard.press('Escape');
        assert.equal((await tick(null,null)).title,'Пауза');
        await page.keyboard.press('Enter');
        visiblePair(await tick(null,null));
        assert.deepEqual(errors,[]);
        console.log('PASS: shared yard duel with pads 1 + 5, movement, both lockers, smoke, per-slot vibration and keyboard suppression, rejected actuator, reconnect, pause, home, tactical map freeze/return; orbit co-op with WASD + arrows');
    }finally{await browser.close();}
})().catch(err=>{console.error(err);process.exitCode=1;});
