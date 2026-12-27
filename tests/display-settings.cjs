// node tests/display-settings.cjs <offline build> [--no-webgl]
const assert=require('node:assert/strict')
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs'),path=require('node:path')
const url=pathToFileURL(path.resolve(process.argv[2]||'web-trial-20261225/Labor.html')).href
const unavailable=process.argv.includes('--no-webgl')

async function test(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:unavailable?['--disable-webgl']:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
 try{
  const p=await browser.newPage({offline:true,viewport:{width:1024,height:640}})
  const errors=[],samples=[]
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
  p.on('request',req=>{if(/^https?:/.test(req.url()))errors.push(req.url())})
  await p.addInitScript(()=>{
   window.shadows=[]
   if(!window.WebGL2RenderingContext)return
   const prototype=WebGL2RenderingContext.prototype
   const storage=prototype.texImage2D
   prototype.texImage2D=function(...args){
    if(this.canvas.id==='world'&&args[3]===args[4]&&args[3]>=768&&args[8]===null)window.shadows.push(args[3])
    return storage.apply(this,args)
   }
  })
  const click=k=>p.locator('[data-do="'+k+'"]:visible').first().click()
  const pick=(key,value)=>p.locator('#mp-settings input[name="'+key+'"][value="'+value+'"]').evaluate(el=>el.click())
  const selected=k=>p.locator('#mp-settings input[name="'+k+'"]:checked').inputValue()
  const save=()=>p.evaluate(()=>localStorage.getItem('mp.solarwerk.webtrial.20261225.v1'))
  const sample=async()=>{
   const r=await p.locator('#world').evaluate(el=>({
    mode:el.dataset.quality,res:el.dataset.resolution,shadow:+el.dataset.shadowSize,
    w:el.width,h:el.height,css:[el.clientWidth,el.clientHeight],
    engine:document.body.dataset.renderer,allocations:window.shadows.splice(0),
    webgl:document.body.dataset.renderer==='canvas2d'?null:el.getContext('webgl2').drawingBufferWidth
   }))
   if(r.webgl!==null)assert.equal(r.webgl,r.w)
   samples.push(r);console.log(JSON.stringify(r));return r
  }
  p.setDefaultTimeout(45000)
  await p.goto(url)
  await p.selectOption('#trial-graphics','eco')
  await p.reload()
  assert.equal(await p.locator('#trial-graphics').inputValue(),'eco')
  await click('free')
  await p.locator('#loading').waitFor({state:'hidden'})
  await click('house:family')
  await click('specs')
  await p.selectOption('[data-param=count]','2')
  await click('launch')
  await p.waitForSelector('body[data-phase=layout]',{state:'attached'})
  await p.locator('#loading').waitFor({state:'hidden'})
  const saved=await save()
  assert.ok(saved)
  await p.keyboard.press('F10')
  await p.locator('#mp-settings[open]').waitFor()
  const base=await sample()
  if(unavailable){
   assert.equal(base.mode,'plan')
   await pick('quality','high')
   assert.equal(await selected('quality'),'plan')
   assert.equal((await sample()).engine,'canvas2d')
  }else{
   assert.equal(base.mode,'eco')
   assert.ok(base.w*base.h<=220000)
   for(const [mode,size] of [['auto',0],['high',1536],['ultra',2048],['eco',0]]){
    await pick('quality',mode)
    const r=await sample()
    assert.equal(r.mode,mode)
    assert.equal(r.shadow,size)
    assert.deepEqual(r.css,base.css)
    if(size)assert.ok(r.allocations.includes(size),'actual shadow target '+size)
   }
   assert.ok(samples[1].w>base.w&&samples[2].w>samples[1].w&&samples[3].w>samples[2].w)
   for(const [res,pixels] of [['720p',921600],['1080p',2073600],['1440p',3686400],['2160p',8294400]]){
    await pick('resolution',res)
    const r=await sample()
    assert.equal(r.res,res)
    assert.ok(r.w*r.h<=pixels&&r.w*r.h>=pixels*.995)
    assert.deepEqual(r.css,base.css)
   }
   await pick('resolution','720p')
   await pick('quality','plan')
   assert.equal((await sample()).engine,'canvas2d')
   await pick('quality','high')
   assert.equal((await sample()).engine,'webgl2')
  }
  assert.equal(await save(),saved)
  await p.keyboard.press('Escape')
  await p.reload()
  await p.keyboard.press('F10')
  assert.equal(await selected('quality'),unavailable?'eco':'high')
  assert.equal(await selected('resolution'),unavailable?'auto':'720p')
  assert.deepEqual(errors,[])
  if(process.env.SOLAR_DISPLAY_EVIDENCE)fs.writeFileSync(process.env.SOLAR_DISPLAY_EVIDENCE,JSON.stringify({samples,errors},null,1))
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
