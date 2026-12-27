// Run against an already-built offline page. No browser profile or game data is reused.
const {chromium}=require('playwright')
const fs=require('node:fs'),path=require('node:path')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const file=path.resolve(process.env.SOLAR_TEST_HTML||'web-trial-20261225/Labor.html')
assert.ok(fs.statSync(file).isFile())
const dir=path.resolve(__dirname,'../tmp')
fs.mkdirSync(dir,{recursive:true})
const profile=fs.mkdtempSync(path.join(dir,'gl-test-'))
const driver=process.argv.includes('--hardware')?'d3d11':'swiftshader'
const args=['--headless=new','--enable-automation','--enable-gpu','--use-angle='+driver,'--no-first-run','--no-default-browser-check','--no-startup-window','--user-data-dir='+profile,'--remote-debugging-pipe']

function prepare(mode){
 window.loseSurface=canvas=>{
  const gl=canvas.getContext('webgl2'),ext=gl?.getExtension('WEBGL_lose_context')
  if(!ext)throw Error('This test needs a working WEBGL_lose_context extension')
  const s=window.loss={gl,ext}
  canvas.addEventListener('webglcontextlost',event=>{s.lost=event.isTrusted&&gl.isContextLost()})
  canvas.addEventListener('webglcontextrestored',event=>{s.restored=event.isTrusted&&!gl.isContextLost()})
  ext.loseContext()
 }
 if(mode==='boot'){
  const link=WebGL2RenderingContext.prototype.linkProgram
  WebGL2RenderingContext.prototype.linkProgram=function(program){
   link.call(this,program)
   if(this.canvas.id==='world'){
    WebGL2RenderingContext.prototype.linkProgram=link
    queueMicrotask(()=>loseSurface(this.canvas))
   }
  }
 }
 if(mode.endsWith('no2d')){
  const get=HTMLCanvasElement.prototype.getContext
  HTMLCanvasElement.prototype.getContext=function(kind,...args){
   // Deny only the presentation canvas, leaving texture generation intact.
   if(kind==='2d'&&(this.id==='world'||this.classList.contains('v-image')))return null
   return get.call(this,kind,...args)
  }
 }
}
async function check(browser,mode){
 const errors=[],context=await browser.newContext({offline:true,viewport:{width:1366,height:768}})
 const p=await context.newPage()
 p.setDefaultTimeout(25000)
 p.on('pageerror',error=>errors.push(error.message))
 p.on('request',req=>{if(/^https?:/.test(req.url()))errors.push(req.url())})
 p.on('console',msg=>{if(/INVALID_OPERATION|INVALID_VALUE/.test(msg.text()))errors.push(msg.text())})
 await p.addInitScript(prepare,mode)
 const click=key=>p.locator('[data-do="'+key+'"]:visible').first().click()
 const edit=key=>p.locator('[data-hd="'+key+'"]:visible').first().click()
 const data=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.webtrial.20261225.v1']).ongoing.free)
 const restore=async(selector='#world')=>{
  if(mode!=='boot')await p.locator(selector).evaluate(el=>loseSurface(el))
  await p.waitForFunction(()=>window.loss?.lost)
  await p.evaluate(()=>loss.ext.restoreContext())
  await p.waitForFunction(()=>loss.restored)
  if(mode!=='no2d')assert.equal(await p.evaluate(()=>!!window.trialHalted),false)
 }
 try{
  await p.goto(pathToFileURL(file).href)
  if(mode.startsWith('lab')){
   await click('labor')
   const root=p.locator('#solar-lab'),batteries=root.locator('[data-live-rig=bat]')
   await root.locator('canvas.v-image[data-view]').waitFor()
   const play=root.locator('[data-live=play]'),time=root.locator('[data-live-clock]')
   if((await play.textContent()).includes('Pause'))await play.click()
   await batteries.nth(1).selectOption('sb4pro')
   const t=await time.textContent()
   await restore('#solar-lab canvas.v-image')
   if(mode==='lab-no2d')await root.locator('[data-act=liveTest]').click()
   else await root.locator('canvas.v-image[data-engine=cpu3d]').waitFor()
   assert.equal(await batteries.nth(1).inputValue(),'sb4pro')
   assert.equal(await time.textContent(),t)
   await batteries.nth(2).selectOption('stream5000')
   await play.click()
   await p.waitForFunction(before=>document.querySelector('[data-live-clock]').textContent!==before,t)
   assert.equal(await batteries.nth(2).inputValue(),'stream5000')
   await root.locator('[data-act=exit]').click()
  }else{
   await click('free')
   if(mode==='boot')await restore()
   await p.locator('#loading').waitFor({state:'hidden'})
   await click('house:family')
   if(mode==='no2d'){
    await restore()
    for(const id of ['#again','#tryPlan'])assert.ok(await p.locator(id).isVisible())
   }else{
    await click('houseStudio');await edit('tab:outside')
    await edit('finish:facade:holz');await edit('finish:frame:oak')
    if(mode==='edit'){
     await restore()
     assert.match(await p.locator('.hd-status').innerText(),/2D/)
    }
    await edit('finish:roof:terracotta');await edit('apply')
    await click('specs');await p.selectOption('[data-param=count]','2')
    await click('launch');await p.waitForSelector('body[data-phase=layout]',{state:'attached'})
    const plan=(await data()).plan
    assert.equal(plan.facade,'holz');assert.equal(plan.houseDesign.finish.frame,'oak')
    assert.equal(plan.houseDesign.finish.roof,'terracotta')
    if(mode==='paid'){
     await click('confirmPlan');await click('dev:solix4');await click('custom');await click('useXY')
     await click('autoPlan');await click('applyPlan');await click('spot:AC')
     await p.locator('[data-order=accept]').check();await click('pay')
     await click('readDispatch');await click('freeze')
     const before=await data()
     await restore()
     assert.deepEqual(await data(),before)
     await click('arrived');await click('unbox')
     await p.waitForFunction(()=>JSON.parse(localStorage['mp.solarwerk.webtrial.20261225.v1']).ongoing.free.opening===1)
     assert.deepEqual((await data()).receipt,before.receipt)
    }
    assert.equal(await p.getAttribute('body','data-renderer'),'canvas2d')
    assert.ok(await p.locator('#world').evaluate(c=>c.onpointerdown&&c.onwheel&&!!c.getContext('2d')))
   }
  }
  assert.deepEqual(errors,[])
  console.log(mode,'passed')
 }finally{await context.close()}
}
;(async()=>{
 let browser
 try{
  browser=await chromium.launch({channel:'chrome',ignoreDefaultArgs:true,headless:true,chromiumSandbox:true,args})
  for(const mode of ['boot','edit','paid','lab','lab-no2d','no2d'])await check(browser,mode)
 }finally{
  if(browser)await browser.close()
  if(path.dirname(profile)===dir&&path.basename(profile).startsWith('gl-test-')&&fs.lstatSync(profile).isDirectory())
   fs.rmSync(profile,{recursive:true,maxRetries:4,retryDelay:300})
 }
})().catch(error=>{console.error(error);process.exitCode=1})

