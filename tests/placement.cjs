const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=process.argv.includes('mobile'),p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1440,height:900},isMobile:narrow,hasTouch:narrow})
let errors=[]
p.setDefaultTimeout(23000)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
p.on('console',e=>{if(e.type()==='error')console.log(e.text().slice(0,170))})
const sel=a=>'button[data-do="'+a+'"]'
const click=async a=>{if(narrow)await p.locator(sel(a)).first().tap();else await p.locator(sel(a)).first().click()}
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const shot=async n=>{await p.waitForTimeout(520);await p.screenshot({path:'research/atelier/'+(narrow?'m-':'pc-')+n+'.jpg',quality:90});console.log(n,await p.locator('body').getAttribute('data-phase'))}
const val=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']))
const state=async()=> (await val()).ongoing.free
const boot=async()=>{await p.goto(pathToFileURL(path.resolve('Solarwerk-Europa.html')).href);await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)}
const action=async (x,y,xx,yy)=>{
 if(!narrow){await p.mouse.move(x,y);await p.mouse.down();await p.mouse.move(xx,yy,{steps:5});await p.mouse.up()}
 else{
 const s=await p.context().newCDPSession(p)
 for(let [type,x1,y1] of [['touchStart',x,y],['touchMove',xx,yy],['touchEnd']]){
  await s.send('Input.dispatchTouchEvent',{type,touchPoints:type==='touchEnd'?[]:[{x:x1,y:y1}]})
 }
 await s.detach()
 }
 await p.waitForTimeout(125)
}

const choose=async(k,v)=>p.selectOption('[data-ui="'+k+'"]',String(v))
const field=async(k,n)=>{
 const el=p.locator('[data-world="'+k+'"]')
 await el.fill(String(n))
 await el.press('Tab')
}
const begin=async(id='pitch')=>{
 await boot()
 await click('free')
 if(id!=='pitch')await p.selectOption('[data-param=id]',id)
 if(id!=='fence')await p.selectOption('[data-param=model]','aiko')
 await click('launch');await phase('layout')
}
const tapAt=async(x,y)=>{if(narrow)await p.touchscreen.tap(x,y);else await p.mouse.click(x,y)}
const err=async e=>{console.log(e.message,e.stack.slice(0,535));await shot('failed');process.exitCode=1}
const noErrors=()=>assert.deepEqual(errors,[])

try{
 await begin('balcony')
 await click('trial');await click('dev:solix');await click('custom')
 const all=await p.locator('[data-ui=face] option').evaluateAll(a=>a.map(x=>x.value))
 assert.equal(all.length,13)
 let count=0
 const trace=[]
 for(const face of all){
  await choose('face',face)
  await phase('deviceXY')
  const s=await state()
  const a=s.custom
  assert.equal(a.face,face)
  const blocked=await p.isDisabled(sel('useXY'))
  trace.push({face,...a,blocked})
  if(['wall','railIn','balcony','back','right','ground'].includes(face))await shot(face)
  if(face==='wall'){
   await field('u',168);await field('v',381)
   const prev=(await state()).custom
   assert.equal(prev.y,3.81);assert.equal(prev.x,1.68);assert.equal(prev.z,0)
   await click('dshift:1');assert.equal((await state()).custom.y,3.91)
   await click('detailUnit');await shot('balcony-wall');await click('detailUnit')
  }
  if(face==='ground'){
   await field('yaw',45);assert.equal((await state()).custom.yaw,45)
  }
  if(blocked){
   assert.equal(face,'rail')
   continue
  }
  await click('useXY');await phase('wire');await click('autoPlan');await phase('wirePlan')
  assert(await p.locator(sel('applyPlan')).count(),'no cable plan on '+face)
  if(['railIn','wall','yardBack'].includes(face))await shot(face+'-proposed')
  await click('backPlan');await click('rewire');await click('custom')
  count++
 }
 assert.ok(count>=12);console.log('surface routing',count,'chosen faces',JSON.stringify(trace))
 await choose('face','wall');await field('u',150);await field('v',357)
 assert.equal(await p.isDisabled(sel('useXY')),true,'Balcony door must remain clear')
 await field('u',168)
 await click('useXY')
 await click('spot:1');await click('spot:4');await phase('route')
 await p.locator('input[data-ui=route]').fill('-3.25')
 await click('viewLine');await choose('pinFace','wall')
 const px=narrow?152:805,py=narrow?237:413
 await tapAt(px,py)
 let g=await state()
 assert.equal(g.routeBends[0].face,'wall')
 await shot('wall-bend')
 await choose('pinFace','ground');await tapAt(px,py)
 g=await state()
 assert.equal(g.routeBends[1].face,'ground')
 assert(g.lineMeters>g.autoMeters)
 await click('commitCable')
 await click('spot:2');await click('spot:1');await click('commitCable')
 await click('reviewAC');await click('viewLine');await choose('pinFace','roof')
 await tapAt(px,py)
 await click('commitCable');assert.equal((await state()).acBends[0].face,'roof')
 const draft=await state()
 await click('autoPlan');await shot('proposal')
 const value=await p.locator('.cableTotal').innerText()
 assert.match(value,/kürzer/)
 console.log('saved',value)
 await click('compareOld');await shot('before');await click('compareNew')
 await click('applyPlan')
 assert.equal((await state()).acBends.length,0)
 await click('undoPlan')
 assert.deepEqual((await state()).cables,draft.cables)
 assert.deepEqual((await state()).acBends,draft.acBends)
 assert.deepEqual((await state()).bends,draft.bends)
 await click('reviewAC');await click('shorten');await click('commitCable')
 await click('autoPlan');await click('applyPlan')
 await click('home');await boot();await click('free');await click('resume:free')
 const restored=await state()
 assert.equal(restored.custom.y,3.57)
 assert.equal(restored.readyAC,true)
 await click('spot:AC');await click('spot:✓');await phase('summary')
 await shot('balcony-complete');noErrors();console.log('BALCONY TEST PASSED')
}catch(e){await err(e)}finally{await b.close()}})()
