// End-to-end test of the offline UE film. No external server required.
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const root=path.resolve(__dirname,'../research/karriere')
const url=pathToFileURL(path.resolve(root,'index.html')).href
const records=fs.readFileSync(path.resolve(root,'levels.csv'),'utf8').trim().split(/\r?\n/).slice(1).map(l=>l.split(',').map(Number))
const end=records.at(-1)[2]+1
const seekOK=async(p,t)=>{
 await p.waitForFunction(t=>{
  const v=document.querySelector('video')
  return !v.error && !v.seeking && v.readyState>=2 && v.currentTime>=t-.05 && v.currentTime<t+1.5
 },t,{timeout:10000})
 await p.locator('video').evaluate(v=>v.pause())
}
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 try{
  for(const [width,height] of [[1440,940],[390,844]]){
   const p=await b.newPage({viewport:{width,height},isMobile:width<600,hasTouch:width<600})
   const errors=[]
   p.on('pageerror',err=>errors.push(err.message))
   p.on('requestfailed',r=>{if(!r.url().endsWith('.mp4')||!r.failure().errorText.includes('ABORTED'))errors.push(r.url()+' '+r.failure().errorText)})
   await p.goto(url)
   const v=p.locator('video')
   await p.waitForFunction(()=>document.querySelector('video').readyState>=1)
   const info=await v.evaluate(v=>[v.duration,v.videoWidth,v.videoHeight])
   assert.ok(Math.abs(info[0]-end/24)<.05)
   assert.deepEqual(info.slice(1),[1920,1080])
   assert.equal(await p.locator('nav button').count(),6)
   assert.equal(await p.locator('nav img').evaluateAll(imgs=>imgs.filter(i=>i.naturalWidth===1920).length),6)
   await p.screenshot({path:path.resolve(root,'player-'+width+'.png'),fullPage:true})
   await p.locator('#start').click()
   await p.waitForFunction(()=>document.querySelector('video').currentTime>.08)
   await v.evaluate(v=>v.pause())
   let actions=0
   for(const [n,begin,last] of records){
    await p.locator('nav button').nth(n-1).click()
    await seekOK(p,begin/24)
    assert.equal(await p.locator('nav [aria-current]').count(),1)
    assert.ok((await p.locator('h2').textContent()).startsWith('0'+n))
    assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth))
    const file=await p.locator('#clip').getAttribute('href')
    assert.ok(fs.existsSync(path.resolve(root,file)) && file.startsWith('0'+n+'-'))
    const points=await p.evaluate(()=>chapters.find(c=>c.n===current+1).points)
    for(const [i,[word,f]] of points.entries()){
     assert.ok(f>=begin&&f<=last)
     if(width<600 && !['搬板','爬梯','结算'].includes(word))continue
     await p.locator('.tools button').nth(i).click()
     await seekOK(p,f/24)
     assert.equal(await p.locator('.tools [aria-current]').textContent(),word)
     actions++
    }
   }
   await v.evaluate(v=>{v.currentTime=v.duration-.22;return v.play()})
   await p.waitForFunction(()=>document.querySelector('video').ended,null,{timeout:6000})
   assert.equal(await v.evaluate(v=>v.error),null)
   assert.deepEqual(errors,[])
   console.log(width+'px PASS',info.join(' / '),'six chapters',actions,'action jumps','end of film')
   await p.close()
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
