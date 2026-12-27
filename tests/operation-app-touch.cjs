// Isolated touch regression. Point SOLAR_RELEASE_FILE at any standalone build.
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const {chromium}=require('playwright')
const file=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Labor.html'))
const key='mp.solarwerk.webtrial.20261225.v1'

async function fixture(){
 const {config,defaultPlan,free,assessment}=await import('../src/rules.js')
 const {ensure}=await import('../src/layout.js')
 const {quote,pay}=await import('../src/purchase.js')
 const {newOperation,liveMeter}=await import('../src/operation.js')
 const {enterHome}=await import('../src/room-plan.js')
 const plan={...defaultPlan('garden'),count:2,width:9,depth:6,flow:1,model:'joly',budget:50000}
 ensure(plan)
 const dev='eco5',offer=quote(plan,dev,{complete:true,net:6,dc:[3,3]})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 assert.ok(receipt)
 const g={plan,dev,receipt,phase:'operation',assemblyVersion:3,ac:true,checked:true,tracks:[],bends:[],loc:1,
  miss:{safety:0,fix:0,wire:0},built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[1,2],settings:{}}
 g.result={ok:true,...assessment(g)}
 const c=config(g),s=g.operation=newOperation(c)
 enterHome(s,plan)
 liveMeter(c,s,receipt.cents).advance(34*1440+785)
 s.paused=true;s.speed=180
 return {ongoing:{free:g},profile:free(),muted:true}
}

async function run(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl','--mute-audio']})
 try{
  const p=await browser.newPage({viewport:{width:390,height:844},isMobile:true,hasTouch:true,offline:true})
  const errors=[],cd=await p.context().newCDPSession(p)
  p.setDefaultTimeout(15000)
  p.on('pageerror',e=>errors.push(e.message))
  p.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
  const touch=(type,x,y)=>cd.send('Input.dispatchTouchEvent',{type,touchPoints:x==null?[]:[{x,y,id:1}]})
  const turn=async landscape=>{
   const [width,height]=landscape?[844,390]:[390,844]
   await cd.send('Emulation.setDeviceMetricsOverride',{mobile:true,width,height,screenWidth:width,screenHeight:height,
    deviceScaleFactor:1,screenOrientation:{type:landscape?'landscapePrimary':'portraitPrimary',angle:landscape?90:0}})
   await p.waitForFunction(([w,h])=>innerWidth===w&&innerHeight===h,[width,height])
   await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
  }
  const tap=id=>p.locator('[data-do="'+id+'"]').first().tap()
  const root=p.locator('#runSolar[open]'),slider=root.locator('[data-solar-reserve]')
  const app=id=>tap('monitor:solar-'+id)
  const tab=id=>root.locator('nav [data-do="monitor:solar-'+id+'"]').tap()
  const reserve=async(type,fraction)=>{
   const b=await slider.boundingBox()
   await touch(type,b.x+8+(b.width-16)*fraction,b.y+b.height/2)
  }
  const expectSaved=async n=>{
   assert.equal(await slider.inputValue(),String(n))
   assert.equal(await root.locator('[data-solar-pct]').innerText(),n+' %')
   assert.equal(await p.evaluate(k=>JSON.parse(localStorage.getItem(k)).ongoing.free.settings.backupReserve,key),n/100)
  }
  const bar=async(type,index)=>{
   const b=await root.locator('[data-hour]').nth(index).boundingBox(),r=await root.locator('.oa-scroll').boundingBox()
   await touch(type,b.x+b.width/2,Math.min(r.y+r.height-12,b.y+30))
  }
  await p.goto(pathToFileURL(file).href)
  await p.evaluate(([key,save])=>localStorage.setItem(key,JSON.stringify(save)),[key,await fixture()])
  await p.reload();await tap('free');await tap('resume:free');await app('app')
  await turn(true);await tab('device');await app('mode-backup')
  await root.locator('[data-solar-minus]').tap();await expectSaved(79)
  await reserve('touchStart',.8625);await reserve('touchMove',.6)
  assert.equal(await slider.inputValue(),'58')
  await turn(false)
  await reserve('touchMove',.5);await touch('touchEnd');await expectSaved(50)
  await reserve('touchStart',.5);await reserve('touchMove',.8)
  await turn(true);await touch('touchEnd')
  await expectSaved(50) // No movement at the new location, discard the preview.
  await turn(false)
  await reserve('touchStart',.5);await reserve('touchMove',.7);await touch('touchCancel')
  await expectSaved(50)

  await tab('day');await app('week')
  const selected=root.locator('[data-solar-hour]')
  await bar('touchStart',0);await bar('touchMove',2)
  assert.equal(await selected.inputValue(),'2')
  await turn(true);await bar('touchMove',3);await touch('touchEnd')
  assert.equal(await selected.inputValue(),'3')
  assert.equal(await root.locator('[data-solar-value="slot"]').innerText(),'02.07.')
  await turn(false);await tab('device');await expectSaved(50)

  await app('play')
  const control=await slider.elementHandle()
  await reserve('touchStart',.5);await reserve('touchMove',.6)
  await root.locator('[data-solar-value="date"]').filter({hasText:'06.07.'}).waitFor()
  assert.ok(await control.evaluate(el=>el.isConnected))
  assert.equal(await slider.inputValue(),'58')
  await reserve('touchMove',.4);await touch('touchEnd');await expectSaved(42)
  await root.locator('[data-solar-plus]').tap();await expectSaved(43)
  await app('play')
  assert.deepEqual(errors,[])
  console.log('PASS Solar-App rotation, release, cancellation, weekly chart and reserve across midnight')
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
