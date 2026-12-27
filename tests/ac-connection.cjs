// Finish the final interaction from a legacy, pre-docking save. Full purchase,
// assembly and replacement paths run in project-flow.cjs and retrofit-play.cjs.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {chromium}=require('playwright'),{pathToFileURL}=require('node:url')
const dir=path.resolve(process.env.SOLAR_EVIDENCE||path.join(__dirname,'../tmp/ac-connection'))
const file=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Mini-Power-Solaranlage-Simulator-2027-Web.html'))
const key='mp.solarwerk.webtrial.20261225.v1'
const webgl=process.argv.includes('--3d')
fs.mkdirSync(dir,{recursive:true})

async function oldCheck(model){
 const {defaultPlan,free,device}=await import('../src/rules.js')
 const {fitQuantity,ensure}=await import('../src/layout.js')
 const {snapshotDevice,stringMap}=await import('../src/wiring.js')
 const {setHouse}=await import('../src/house-types.js')
 const {quote,pay}=await import('../src/purchase.js')
 const count=device(model).strings?5:2
 const plan={...defaultPlan('garden'),count,flow:1,width:9,depth:6,model:'joly',budget:50000}
 setHouse(plan,'duplex');fitQuantity(plan);ensure(plan)
 const cables=device(model).strings?stringMap(count,model).map(c=>c+1):[1,2]
 const offer=quote(plan,model,{complete:true,net:6,dc:cables.map(()=>3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev:model})
 assert.ok(receipt)
 const game={phase:'check',plan,receipt,dev:model,ac:true,checked:false,tracks:[],bends:[],loc:0,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables,readyAC:true,assemblyVersion:3,assemblyDevice:true,
  smartPage:4,settings:{},rows:1,miss:{safety:0,fix:0,wire:0},fixed:[],routeBends:[],railReady:[]}
 plan.design=snapshotDevice(game)
 return {profile:free(),ongoing:{free:game},muted:true}
}
async function run(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:webgl?['--use-angle=swiftshader','--enable-unsafe-swiftshader']:['--disable-webgl']})
 const routes=[[1440,900,'hms','drag'],[390,844,'solix4','touch-drag'],[740,360,'hit10','drag'],[320,568,'hms','keys']]
 try{for(const [width,height,model,method] of routes){
  const mobile=width<800
  const p=await browser.newPage({viewport:{width,height},isMobile:mobile,hasTouch:mobile,offline:true})
  p.setDefaultTimeout(webgl?25000:7500)
  const errors=[]
  p.on('pageerror',e=>errors.push(String(e)))
  const read=()=>p.evaluate(key=>JSON.parse(localStorage.getItem(key)).ongoing.free,key)
  const action=async id=>p.locator('[data-do="'+id+'"]').first().click()
  const shot=async label=>p.screenshot({path:path.join(dir,width+'-'+model+'-'+label+'.png')})
  const station=p.locator('[data-ac]'),plug=p.locator('[data-ac-plug]'),socket=p.locator('[data-ac-socket]')
  try{
   await p.goto(pathToFileURL(file).href)
   await p.evaluate(([key,save])=>localStorage.setItem(key,JSON.stringify(save)),[key,await oldCheck(model)])
   await p.reload();await action('free');await action('resume:free')
   await plug.waitFor()
   assert.deepEqual(errors,[])
   assert.equal(await station.getAttribute('data-ac'),model==='hit10'?'professional':'house')
   assert.equal((await read()).ac,false)
   assert.equal(await p.locator('[data-do="spot:✓"]').count(),0)
   assert.ok(await station.evaluate(el=>el.scrollWidth<=el.clientWidth+1&&el.scrollHeight<=el.clientHeight+1))
   await shot('ready')
   // The socket alone and a short, misplaced drag cannot energise the system.
   const a=await plug.boundingBox(),b=await socket.boundingBox()
   await p.mouse.click(b.x+b.width/2,b.y+b.height/2)
   await p.mouse.move(a.x+a.width/2,a.y+a.height/2);await p.mouse.down()
   await p.mouse.move(a.x+a.width/2+17,a.y+a.height/2+15,{steps:5});await p.mouse.up()
   assert.equal(await station.getAttribute('data-ac-state'),'idle')
   assert.equal((await read()).ac,false)
   if(method==='touch-drag'){
    const cd=await p.context().newCDPSession(p),from=await plug.boundingBox(),to=await socket.boundingBox()
    const touch=(type,t)=>cd.send('Input.dispatchTouchEvent',{type,touchPoints:type==='touchEnd'?[]:[{
     x:(from.x+from.width/2)*(1-t)+(to.x+to.width/2)*t,
     y:(from.y+from.height/2)*(1-t)+(to.y+to.height/2)*t
    }]})
    await touch('touchStart',0)
    for(let i=1;i<=6;i++)await touch('touchMove',i/6)
    await touch('touchEnd',1)
    await cd.detach()
   }
   else if(method==='keys'){await plug.press('Space');await p.keyboard.press('Enter')}
   else await plug.dragTo(socket)
   await p.locator('[data-ac-state="testing"]').waitFor()
   const connected=await read()
   assert.ok(connected.ac&&!connected.checked&&!connected.result)
   await shot('test')
   if(width===1440){
    await p.reload();await action('free');await action('resume:free')
   }
   await p.locator('body[data-phase="summary"]').waitFor({state:'attached'})
   const result=await read()
   assert.ok(result.ac&&result.checked&&result.result)
   assert.equal(result.receipt.cents,connected.receipt.cents)
   assert.deepEqual(errors,[])
   console.log(width,model,method,'passed')
  }catch(e){await shot('failed');console.error(errors,await p.locator('body').innerText());throw e}
  finally{await p.close()}
 }}finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
