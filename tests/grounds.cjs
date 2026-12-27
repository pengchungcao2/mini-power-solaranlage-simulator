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
 await begin()
 const clear=(await state()).plan.scenery
 assert.deepEqual(clear,[])
 await shot('layout')
 await click('scenery')
 await shot('empty')
 for(const kind of ['tree','pine','house','chimney','skylight']){
  await click('addProp:'+kind)
  assert.equal((await state()).plan.scenery.at(-1).kind,kind)
  if(['house','skylight'].includes(kind))await shot(kind)
 }
 await click('plotView:detail');await shot('glass')
 await choose('roofSide','rearRoof');assert.equal((await state()).plan.scenery[4].face,'rearRoof')
 await click('undoProp');assert.equal((await state()).plan.scenery[4].face,'roof')
 await choose('object',2)
 await click('plotView:plan')
 await field('yaw',37)
 assert.equal((await state()).plan.scenery[2].yaw,37)
 await p.locator('[data-ui="scale"]').fill('0.8')
 assert.equal((await state()).plan.scenery[2].scale,.8)
 await shot('map')
 await click('otherStyle')
 await click('copyProp')
 assert.equal((await state()).plan.scenery.length,6)
 await click('deleteProp');assert.equal((await state()).plan.scenery.length,5)
 await click('undoProp');assert.equal((await state()).plan.scenery.length,6)
 await click('deleteProp')
 await choose('object',0)
 await field('u',-520)
 await click('plotView:street')
 const done=(await state()).plan.scenery
 assert.equal(done[0].x,-5.2)
 await shot('garden')
 await click('finishPlot');await phase('layout')
 await click('home');await p.reload();await click('free');await click('resume:free')
 assert.deepEqual((await state()).plan.scenery,done)
 await click('trial');await click('dev:hms4');await click('custom')
 await choose('face','roof')
 await shot('roof-placement')
 await click('detailUnit');await shot('roof-device');await click('useXY')
 await click('autoPlan');await shot('roof-lines');await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 await shot('summary')
 await click('day');await shot('shading')
 await p.keyboard.press('Escape');await phase('summary')
 await click('modify');await click('scenery')
 await choose('object',1);await click('deleteProp');await click('finishPlot')
 await phase('summary');assert.equal((await state()).plan.scenery.length,4)
 await click('endTrial');await phase('layout')
 assert.equal((await state()).plan.design.dev,'hms4')
 await click('trial');await phase('wire');assert.equal((await state()).cables.filter(Boolean).length,4)
 noErrors()
 console.log('FREEDOM TEST PASSED')
}catch(e){await err(e)}finally{await b.close()}})()
