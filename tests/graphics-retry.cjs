// Offline start, manual and automatic loading, WebGL loss and in-place recovery.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const url=pathToFileURL(path.resolve(process.env.SOLAR_TEST_HTML||'web-trial-20261225/Labor.html')).href
const key='mp.solarwerk.webtrial.20261225.v1'
async function check(){
 const unavailable=process.argv.includes('--no-webgl')
 const browser=await chromium.launch({channel:'chrome',headless:true,chromiumSandbox:true,args:[unavailable?'--disable-webgl':'--use-angle=swiftshader','--mute-audio']})
 try{
  const p=await browser.newPage({offline:true,viewport:{width:1080,height:690}})
  const errors=[]
  p.setDefaultTimeout(25000)
  p.on('pageerror',e=>errors.push(e.message))
  p.on('request',req=>{if(/^https?:/.test(req.url()))errors.push(req.url())})
  const click=key=>p.locator('[data-do="'+key+'"]:visible').first().click()
  const game=()=>p.evaluate(key=>JSON.parse(localStorage.getItem(key)).ongoing.free,key)
  const status=()=>p.getAttribute('body','data-renderer')
  const shot=name=>process.env.SOLAR_GRAPHICS_EVIDENCE&&p.screenshot({path:path.join(process.env.SOLAR_GRAPHICS_EVIDENCE,name+'.jpg'),quality:80})
  const lose=async()=>{
   await p.locator('#world').evaluate(c=>c.getContext('webgl2').getExtension('WEBGL_lose_context').loseContext())
   await p.waitForSelector('body[data-renderer=canvas2d]',{state:'attached'})
  }
  const ready=async()=>{
   await p.waitForSelector('body[data-phase=layout]',{state:'attached'})
   await p.locator('#loading').waitFor({state:'hidden'})
  }
  const three=async()=>{
   assert.match(await status(),/^webgl2/)
   assert.equal(await p.locator('#world').evaluate(c=>!!(c.onpointerdown&&c.onwheel&&!c.getContext('webgl2').isContextLost())),true)
   assert.equal(await p.evaluate(()=>location.hash==='#plan'||!!window.trialHalted),false)
  }
  if(!unavailable)await p.addInitScript(()=>{
   const get=HTMLCanvasElement.prototype.getContext
   HTMLCanvasElement.prototype.getContext=function(kind,...args){
    if(window.blockGL&&kind==='webgl2'&&this.id==='world')return null
    return get.call(this,kind,...args)
   }
  })
  await p.goto(url+'#plan')
  await click('free')
  await p.locator('#loading').waitFor({state:'hidden'})
  await click('house:family')
  await p.fill('[data-param=budget]','9100')
  await click('specs')
  await p.selectOption('[data-param=count]','2')
  await click('launch');await ready()
  assert.equal(await status(),'canvas2d')
  await click('pause');await click('saves');await click('saveSlot:1')
  await p.waitForSelector('[data-do="loadSlot:1"]')
  const saved=await game()
  // A URL left behind by the old error screen must not bind the saved game to 2D.
  await p.reload()
  await p.selectOption('#quickSlot','free:1')
  await click('readSlot:1');await ready()
  console.log('Manual slot:',await status(),await p.evaluate(()=>location.hash))
  if(unavailable){
   assert.equal(await p.evaluate(()=>document.createElement('canvas').getContext('webgl2')===null),true)
   assert.equal(await status(),'canvas2d')
   assert.match(await p.locator('#message').textContent(),/WebGL 2/)
   const before=await game()
   await click('try3D')
   assert.match(await p.locator('#message').textContent(),/WebGL 2/)
   assert.deepEqual(await game(),before)
   await click('confirmPlan')
   await p.waitForSelector('body[data-phase=device]',{state:'attached'})
   assert.deepEqual(errors,[])
   console.log('Chrome without WebGL retained the 2D game and kept controls working.')
   return
  }
  await three()
  assert.deepEqual((await game()).plan,saved.plan)
  const before=await game()
  await p.evaluate(()=>window.startMarker=true)
  for(let i=0;i<2;i++){
   await lose()
   if(i===1)await p.setViewportSize({width:390,height:680})
   await p.evaluate(()=>window.blockGL=true)
   await click('try3D')
   assert.equal(await status(),'canvas2d')
   assert.match(await p.locator('#message').textContent(),/WebGL 2/)
   const box=await p.locator('[data-do=try3D]').boundingBox()
   assert.ok(box.x>=0&&box.x+box.width<=p.viewportSize().width)
   await shot('try-'+i)
   assert.deepEqual(await game(),before)
   await p.evaluate(()=>window.blockGL=false)
   await click('try3D')
   await three()
   await shot('restored-'+i)
   assert.equal(await p.evaluate(()=>window.startMarker),true)
   assert.deepEqual(await game(),before)
  }
  console.log('Repeated context loss, failed retries and recoveries retained the game.')
  await p.setViewportSize({width:1080,height:690})
  await click('home')
  await p.selectOption('#trial-graphics','plan')
  assert.equal(await p.evaluate(()=>window.startMarker),true)
  await p.reload()
  await p.selectOption('#quickSlot','free:0')
  await ready();await three()
  assert.deepEqual((await game()).plan,saved.plan)
  await p.reload()
  await p.evaluate(()=>window.blockGL=true)
  await p.selectOption('#quickSlot','free:0')
  await ready()
  assert.equal(await status(),'canvas2d')
  assert.match(await p.locator('#message').textContent(),/WebGL 2/)
  await p.evaluate(()=>window.blockGL=false)
  await click('try3D')
  await three()
  await click('confirmPlan')
  await p.waitForSelector('body[data-phase=device]',{state:'attached'})
  for(const action of ['dev:solix4','custom','useXY','autoPlan','applyPlan','spot:AC'])await click(action)
  await p.locator('[data-order=accept]').check()
  await click('pay');await click('readDispatch');await click('freeze')
  const paid=await game()
  assert.ok(paid.receipt)
  await lose()
  await click('try3D');await three()
  assert.deepEqual(await game(),paid)
  await click('arrived');await click('unbox')
  await p.waitForFunction(k=>JSON.parse(localStorage.getItem(k)).ongoing.free.opening===1,key)
  assert.deepEqual((await game()).receipt,paid.receipt)
  assert.deepEqual(errors,[])
  console.log('Automatic slot, initial WebGL failure, paid delivery, retry and unboxing passed.')
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
