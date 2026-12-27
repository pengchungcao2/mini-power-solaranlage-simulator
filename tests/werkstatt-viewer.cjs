// End-to-end test of the offline UE film. No external server required.
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const root=path.resolve(__dirname,'../research/werkstatt')
const url=pathToFileURL(path.resolve(root,'index.html')).href
const rows=fs.readFileSync(path.resolve(root,'levels.csv'),'utf8').trim().split(/\r?\n/).slice(1).map(l=>l.split(',').map(Number))
const first=Number(fs.readFileSync(path.resolve(root,'00-Freies-Spiel.result.txt'),'utf8').match(/frames=(\d+)/)[1])
const records=[[0,0,first-1],...rows.map(([n,a,b])=>[n,first+a,first+b])]
const end=records.at(-1)[2]+1
const seekOK=async(p,t)=>{
 await p.waitForFunction(t=>{
  const v=document.querySelector('video')
  return !v.error && !v.seeking && v.readyState>=2 && v.currentTime>=t-.05 && v.currentTime<t+1.5
 },t,{timeout:10000})
 await p.locator('#film').evaluate(v=>v.pause())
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
   const v=p.locator('#film')
   await p.waitForFunction(()=>document.querySelector('video').readyState>=1)
   const info=await v.evaluate(v=>[v.duration,v.videoWidth,v.videoHeight])
   assert.ok(Math.abs(info[0]-end/24)<.05)
   assert.deepEqual(info.slice(1),[1920,1080])
   assert.equal(await p.locator('nav button').count(),7)
   assert.equal(await p.locator('nav img').evaluateAll(imgs=>imgs.filter(i=>i.naturalWidth===1920).length),7)
   await p.screenshot({path:path.resolve(root,'player-'+width+'.png'),fullPage:true})
   await p.locator('#start').click()
   await p.waitForFunction(()=>document.querySelector('video').currentTime>.08)
   await v.evaluate(v=>v.pause())
   let actions=0
   for(const [n,begin,last] of records){
    await p.locator('nav button').nth(n).click()
    await seekOK(p,begin/24)
    assert.equal(await p.locator('nav [aria-current]').count(),1)
    assert.ok((await p.locator('h2').textContent()).startsWith(n?'0'+n:'自由模式'))
    assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth))
    const file=await p.locator('#clip').getAttribute('href')
    assert.ok(fs.existsSync(path.resolve(root,file)) && file.startsWith('0'+n+'-'))
    const points=await p.evaluate(()=>chapters.find(c=>c.n===current).points)
    for(const [i,[word,f]] of points.entries()){
     assert.ok(f>=begin&&f<=last)
     if(width<600 && !['搬板','爬梯','结算','停电','选电表','电工安装','读数','搬压载块','扳手'].includes(word))continue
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
   console.log(width+'px PASS',info.join(' / '),'seven chapters',actions,'action jumps','end of film')
   await p.locator('#watch').click()
   const reel=p.locator('#reel')
   await p.waitForFunction(()=>document.querySelector('#reel').currentTime>.08)
   await reel.evaluate(el=>el.pause())
   assert.equal(await reel.evaluate(el=>el.duration),36)
   assert.equal(await p.locator('.cuts button').count(),9)
   for(let i=0;i<9;i++){
    await p.locator('.cuts button').nth(i).click()
    await p.waitForFunction(t=>{const el=document.querySelector('#reel');return !el.seeking&&el.readyState>=2&&el.currentTime>=t-.01&&el.currentTime<t+1.5},i*4,{timeout:10000})
    await reel.evaluate(el=>el.pause())
    assert.equal(await p.locator('.cuts button').nth(i).getAttribute('aria-current'),'true')
   }
   await p.locator('#close').click()
   await p.locator('#kit').click()
   await p.waitForFunction(()=>document.querySelector('#reel').currentTime>.08)
   await reel.evaluate(el=>el.pause())
   assert.equal(await reel.evaluate(el=>el.duration),30)
   assert.equal(await p.locator('.cuts button').count(),8)
   for(const [i,t] of [0,161,237,330,397,475,542,669].entries()){
    await p.locator('.cuts button').nth(i).click()
    await p.waitForFunction(t=>{const el=document.querySelector('#reel');return !el.seeking&&el.readyState>=2&&el.currentTime>=t-.01&&el.currentTime<t+1.5},t/24,{timeout:10000})
    await reel.evaluate(el=>el.pause())
    assert.equal(await p.locator('.cuts button').nth(i).getAttribute('aria-current'),'true')
    assert.ok((await p.locator('#cue').textContent()).length>4)
    if(i===6)await p.screenshot({path:path.resolve(root,'meter-'+width+'.png')})
   }
   await p.locator('#close').click()
   await p.locator('header a[href="vergleich.html"]').click()
   await p.waitForSelector('#position')
   assert.equal(await p.locator('#choose button').count(),7)
   for(let i=0;i<7;i++){
    await p.locator('#choose button').nth(i).click()
    await p.waitForFunction(()=>[...document.images].every(x=>{
     const priorFace=x.src.endsWith('/03-face.jpg')
     return x.complete&&x.naturalWidth===(priorFace?1600:1920)&&x.naturalHeight===(priorFace?900:1080)
    }))
    assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth))
    await p.locator('#left').click()
    assert.equal(await p.locator('#position').inputValue(),'100')
    await p.locator('#right').click()
    assert.equal(await p.locator('#position').inputValue(),'0')
    await p.locator('#position').focus()
    await p.keyboard.press('ArrowRight')
    assert.equal(await p.locator('#position').inputValue(),'0.5')
   }
   await p.locator('#choose button').nth(3).click()
   await p.screenshot({path:path.resolve(root,'vergleich-'+width+'.png'),fullPage:true})
   await p.locator('#label a').click()
   await p.waitForFunction(()=>document.querySelector('#film')?.currentTime>=36.9)
   assert.deepEqual(errors,[])
   console.log(width+'px PASS', '9 close-ups, 8 meter steps, 7 comparisons, deep link')
   await p.close()
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
