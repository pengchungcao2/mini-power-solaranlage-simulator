// Isolated browser. Seed a paid wall-mounted balcony HMS, then use only
// the normal shop, surface picker, save/reload and commissioning controls.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const key='mp.solarwerk.webtrial.20261225.v1'
async function fixture(){
 const {assessment,config,device,defaultPlan,free}=await import('../src/rules.js')
 const {setHouse}=await import('../src/house-types.js')
 const {resetHouseDesign}=await import('../src/house-design.js')
 const {ensure,footprint}=await import('../src/layout.js')
 const {surfaces,defaultAnchor}=await import('../src/surfaces.js')
 const {findPlacement}=await import('../src/parcel.js')
 const {newOperation}=await import('../src/operation.js')
 const {quote,pay}=await import('../src/purchase.js')
 const {playable}=await import('../src/game-saves.js')
 const p=setHouse(defaultPlan('balcony'),'apartment')
 p.budget=9100;p.count=2;p.scenery=[]
 resetHouseDesign(p)
 const wall=surfaces(p).wall,d=device('hms'),layout=ensure(p)
 const custom=findPlacement(p,wall,d,defaultAnchor(p,wall,d),footprint,surfaces(p))
 const offer=quote(p,d.id,{complete:true,net:6,dc:[4,4]})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan:p,offer,dev:d.id})
 assert.ok(receipt)
 const g={plan:p,assemblyVersion:3,dev:d.id,custom,loc:3,phase:'operation',rows:1,settings:{},receipt,
  built:layout.map(({model})=>({model,shade:0})),ac:true,checked:true,cables:[1,2],readyAC:false,
  railReady:[],history:[],tracks:[],bends:[],acBends:[],routeBends:[],miss:{safety:0,fix:0,wire:0}}
 g.result={...assessment(g),ok:true}
 g.operation={...newOperation(config(g)),days:2,date:3,minute:714,paused:true,ac:5,used:4,feed:1,grid:6,load:10}
 assert.ok(playable(g,'free'))
 return {profile:free(),ongoing:{free:g},muted:true}
}
async function run(b,html,width,height,folder){
 const initial=await fixture(),original=initial.ongoing.free
 const {retrofitBudget,retrofitCapacity}=await import('../src/retrofit.js')
 const mobile=width<600,ctx=await b.newContext({viewport:{width,height},isMobile:mobile,hasTouch:mobile,reducedMotion:'reduce'})
 const p=await ctx.newPage(),errors=[],log=[]
 p.setDefaultTimeout(75000)
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.message)})
 p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,200))})
 await p.route('**/*',r=>r.request().resourceType()==='document'?r.fulfill({contentType:'text/html; charset=utf-8',body:html}):r.fulfill({status:204}))
 const btn=k=>p.locator('[data-do="'+k+'"]').first()
 const tap=async k=>{log.push(k);if(mobile)await btn(k).tap();else await btn(k).click();assert.deepEqual(errors,[])}
 const rt=k=>tap('retrofit:'+k)
 const shot=async label=>{if(folder)await p.screenshot({path:path.join(folder,width+'-swap-'+label+'.jpg'),quality:76})}
 const read=()=>p.evaluate(k=>JSON.parse(localStorage[k]).ongoing.free,key)
 const phase=k=>p.locator('body[data-phase='+k+']').waitFor({state:'attached'})
 const select=f=>p.locator('[data-ui=face]').selectOption(f)
 const resume=async()=>{await p.reload();await tap('free');await tap('resume:free');await phase('operation')}
 const verify=(g,left,old=true)=>{
  assert.deepEqual(g.receipt,original.receipt)
  assert.equal(g.dev,old?'hms':'solix')
  if(old)assert.deepEqual(g.custom,original.custom)
  assert.ok(!g.retrofit?.invalid)
  assert.equal(retrofitBudget(g),left)
  for(const k of ['minute','days','ac','used','feed','grid','load','stored','paused'])assert.equal(g.operation[k],original.operation[k],k)
 }
 try{
  await p.goto('http://location.test/')
  await p.evaluate(([k,d])=>localStorage.setItem(k,JSON.stringify(d)),[key,initial])
  await resume()
  const before=retrofitBudget(original)
  await rt('open');await shot('shop')
  await rt('optimizer')
  assert.match(await p.locator('.dock.run.tigo').innerText(),/HIT/)
  await tap('tigo:close')
  await rt('category:storage')
  await rt('offer:swap-solix')
  const site=p.locator('[data-rt-location]')
  assert.equal(await site.getAttribute('data-rt-location'),'wall')
  await shot('original')
  await rt('chooseLocation');await phase('deviceXY')
  await select('floor2')
  await shot('floor')
  verify(await read(),before)
  await tap('backPlace');await phase('operation')
  assert.equal(await site.getAttribute('data-rt-location'),'wall')
  verify(await read(),before)
  await rt('chooseLocation');await select('floor2');await tap('useXY')
  assert.equal(await site.getAttribute('data-rt-location'),'floor2')
  await rt('keepLocation')
  assert.equal(await site.getAttribute('data-rt-location'),'wall')
  await rt('chooseLocation');await select('floor2');await tap('dshift:0');await tap('useXY')
  assert.equal(await site.getAttribute('data-relocated'),'true')
  assert.equal(await site.getAttribute('data-rt-location'),'floor2')
  await rt('packs:bp2700:2')
  assert.ok(await btn('retrofit:compareQuote').isVisible())
  await shot('packs')
  if(!mobile)await rt('packs:bp2700:0')
  const quote=Number(await p.locator('[data-rt-total]').getAttribute('data-rt-total'))
  await shot('review')
  console.log(width,'review',await site.innerText(),quote)
  await rt('buy:swap-solix')
  const order=(await read()).retrofit.order,left=before-order.cents
  assert.equal(order.cents,quote)
  assert.equal(order.extraPacks??0,mobile?2:0)
  assert.equal(order.cents,order.price-order.credit+order.wiringCents)
  assert.equal(order.anchor.face,'floor2')
  assert.equal(order.anchor.x,-.1)
  verify(await read(),left)
  await resume()
  verify(await read(),left)
  await rt('mail');await shot('mail');await rt('next:unread:0')
  if(folder){
   for(const [label,t] of [['vehicle',.06],['doors',.216],['unloading',.4],['departure',.944]]){
    await p.waitForFunction(u=>document.querySelector('[data-rt-progress]')?.value>=u,t)
    await shot(label)
   }
  }
  let n=0
  for(const step of ['collect','approach','unpack','isolate','disconnect','remove','place','connect','connect']){
   const k='next:'+step+':'+n
   await p.locator('[data-do="retrofit:'+k+'"]:enabled').waitFor()
   verify(await read(),left)
   if(step==='place')await shot('installed')
   await rt(k)
   if(step==='connect')n++
  }
  const plug=p.locator('[data-ac-plug]'),socket=p.locator('[data-ac-socket]')
  await plug.waitFor()
  if(mobile){await plug.tap();await socket.tap()}else await plug.dragTo(socket)
  await p.locator('[data-retrofit-screen=done]').waitFor()
  await shot('complete')
  await resume()
  const g=await read()
  verify(g,left,false)
  assert.equal(g.retrofit.history.length,1)
  assert.equal(g.retrofit.order,null)
  assert.deepEqual(g.custom,order.anchor)
  assert.equal(retrofitCapacity(g),mobile?8.064:2.688)
  assert.deepEqual(errors,[])
  console.log(width,'PASS',await p.getAttribute('body','data-renderer'),g.custom,order.wiringCents,order.cents,left)
 }catch(e){
  await shot('failure')
  console.error(width,log.slice(-6),(await p.locator('body').innerText()).slice(-900),errors)
  throw e
 }finally{await ctx.close()}
}
async function play(html,folder,webgl=true){
 if(folder)fs.mkdirSync(folder,{recursive:true})
 const b=await chromium.launch({channel:'chrome',headless:true,args:webgl?['--use-angle=swiftshader','--enable-unsafe-swiftshader']:['--disable-webgl']})
 try{
  for(const [w,h] of [[1366,768],[390,844]])await run(b,html,w,h,folder)
 }finally{await b.close()}
}
module.exports={play,fixture}
if(require.main===module)play(fs.readFileSync(process.env.SOLAR_RELEASE_FILE),process.env.SOLAR_EVIDENCE,!process.argv.includes('--2d')).catch(e=>{console.error(e);process.exitCode=1})
