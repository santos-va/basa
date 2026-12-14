// Count actual WebGL draws on one split-screen frame, excluding the menu.
const {chromium}=require('playwright');
const fs=require('node:fs');
(async()=>{
    const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',
        args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
    try{
        for(const file of process.argv.slice(2)){
            const page=await browser.newPage({viewport:{width:1280,height:720}});
            await page.evaluate(()=>{
                let cb;window.requestAnimationFrame=f=>cb=f;
                const proto=WebGL2RenderingContext.prototype;
                let calls=0;
                for(let name of ['drawArrays','drawElements','drawArraysInstanced','drawElementsInstanced']){
                    const draw=proto[name];
                    proto[name]=function(...args){calls++;return draw.apply(this,args);};
                }
                window.measure=()=>{
                    cb(0);document.querySelector('#go').click();calls=0;cb(34);
                    return calls;
                };
            });
            await page.setContent(fs.readFileSync(file,'utf8'));
            const n=await page.evaluate(()=>window.measure());
            if(!n)throw Error('Missing frame');
            console.log(file,n);await page.close();
        }
    }finally{await browser.close();}
})().catch(err=>{console.error(err);process.exitCode=1;});
