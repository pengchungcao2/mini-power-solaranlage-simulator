const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const root=path.resolve(__dirname,'../research/neustart')
const url=pathToFileURL(path.resolve(root,'index.html')).href
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 try{
  for(const [width,height] of [[1440,940],[390,844]]){
   const p=await b.newPage({viewport:{width,height},isMobile:width<600,hasTouch:width<600})
   const errors=[]
   p.on('pageerror',err=>errors.push(err.message))
   p.on('requestfailed',r=>{if(!r.url().endsWith('.mp4')||!r.failure().errorText.includes('ABORTED'))errors.push(r.url()+' '+r.failure().errorText)})
   await p.goto(url)
   await p.locator('video').evaluate(v=>v.pause())
   await p.screenshot({path:path.resolve(root,'player-'+width+'.png'),fullPage:true})
   for(const i of [0,1,2]){
    const pick=p.locator('nav button').nth(i)
    await pick.click()
    const file=await p.locator('#clip').getAttribute('href')
    const frames=+fs.readFileSync(path.resolve(root,file.replace(/mp4$/,'result.txt')),'utf8').match(/frames=(\d+)/)[1]
    await p.waitForFunction(([file,n])=>{
     const v=document.querySelector('video')
     return v.currentSrc.endsWith(file)&&v.readyState>=2&&v.videoWidth===1600&&v.videoHeight===900&&Math.abs(v.duration-n/24)<.05
    },[file,frames],{timeout:10000})
    assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    const button=p.locator('#chapters button').last()
    await button.click()
    await p.waitForFunction(()=>document.querySelector('#chapters button:last-child').getAttribute('aria-current')==='true'&&document.querySelector('video').readyState>=2)
    const actual=await p.locator('video').evaluate(v=>{v.pause();return [v.duration.toFixed(2),v.currentTime.toFixed(2)]})
    console.log(width,file,actual.join(' / '))
   }
   await p.locator('#note').click()
   await p.waitForFunction(()=>{const v=document.querySelector('video');return v.currentTime>129&&v.currentTime<131&&v.readyState>=2&&!v.seeking})
   await p.locator('video').evaluate(v=>v.pause())
   await p.screenshot({path:path.resolve(root,'player-snow-'+width+'.png'),fullPage:true})
   assert.deepEqual(errors,[])
   await p.close()
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
