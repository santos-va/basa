// Scripted Chromium test of the single-file build with two virtual standard pads.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const fs=require('node:fs');
(async()=>{
    const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',
        args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
    try{
        const page=await browser.newPage({viewport:{width:960,height:540}});
        const errors=[];
        page.on('pageerror',e=>errors.push(String(e)));
        page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
        await page.evaluate(()=>{
            let cb,now=0;
            window.requestAnimationFrame=f=>cb=f;
            let devices=[];
            Object.defineProperty(navigator,'getGamepads',{value:()=>devices});
            window.tick=(first,second,ms)=>{
                devices=[first,second].flatMap((data,i)=>data==null?[]:[{
                    index:i?5:1,connected:true,mapping:'standard',
                    axes:data.slice(1),buttons:Array.from({length:16},(_,j)=>({pressed:j===data[0]}))
                }]);
                cb(now+=ms);
                return {title:document.querySelector('h1').textContent,
                    labels:document.querySelector('footer').innerText,
                    playing:document.querySelector('#panel').hidden,
                    controls:[...document.querySelectorAll('.foot')].map(e=>e.innerText),
                    prompts:[...document.querySelectorAll('.prompt')].map(e=>e.textContent),
                    selected:[...document.querySelectorAll('.active')].map(e=>e.id)};
            };
        });
        await page.setContent(fs.readFileSync('Basa.html','utf8'));
        const tick=(a=[],b=[],ms=34)=>page.evaluate(args=>window.tick(...args),[a,b,ms]);
        const snap=async name=>{if(process.env.CAPTURE)await page.screenshot({path:process.env.CAPTURE+'/'+name+'.png'});};
        let m=await tick([0],[0]);
        assert(!m.playing && m.labels.includes('ГЕЙМПАД 1') && m.labels.includes('ГЕЙМПАД 2'));
        assert(m.labels.includes('MIGILL') && m.labels.includes('SPROOT'));
        await snap('lobby');
        await tick();
        assert.deepEqual((await tick([],[15])).selected,['duel','orbit']);
        assert.deepEqual((await tick([13])).selected,['duel','yard']);
        await snap('courtyard');
        await tick();
        assert.deepEqual((await tick([12])).selected,['duel','orbit']);
        assert((await tick([],[0])).playing);
        await tick();
        await snap('split');
        m=await tick([1,-1,0,0,0],[11,1,0,0,0],150);
        assert(m.controls[0].includes('12')&&!m.controls[1].includes('12'));
        assert(m.prompts.every(t=>t.includes('Сховатися')));
        await tick([2],[2]);
        m=await tick();assert(m.prompts.every(t=>t.includes('Вийти зі схованки')));
        await tick([2],[2]);await tick();
        m=await tick(null,[]);assert(!m.playing&&m.title==='Пауза');
        m=await tick([0],[]);assert(!m.playing);
        await tick();assert((await tick([9],[])).playing);
        await tick();assert(!(await tick([],[9])).playing);
        assert.equal((await tick([3])).title,'BASA');
        assert.deepEqual(errors,[]);
        console.log('PASS: independent pads 1 + 5, join, both menus, action, smoke, disconnect, resume, pause, home');
    }finally{await browser.close();}
})().catch(err=>{console.error(err);process.exitCode=1;});
