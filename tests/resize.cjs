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
const boot=async()=>{await p.goto(pathToFileURL(path.resolve(process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html')).href);await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)}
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
 await click('edit:1')
 await choose('piece','ulica')
 await click('edit:0');await click('snapmode')
 for(let i=0;i<3;i++)await click('shift:0')
 assert.equal(await p.isDisabled(sel('trial')),false)
 const customLayout=(await state()).plan.layout
 assert.equal(customLayout[1].model,'ulica')
 await click('scenery')
 await click('addProp:tree')
 await field('u',-573);await field('v',-200)
 await click('addProp:skylight')
 const objects=(await state()).plan.scenery
 assert.equal(objects[0].x,-5.73)
 await click('finishPlot');await click('measure')
 const width=p.locator('[data-param="width"]')
 await width.fill('12.4');await width.press('Tab')
 await click('launch');await phase('layout')
 assert.deepEqual((await state()).plan.layout,customLayout)
 assert.equal(await p.isDisabled(sel('trial')),true)
 await click('scenery')
 await shot('too-close')
 assert.equal(await p.isVisible(sel('freeSpot')),true)
 await click('freeSpot')
 const moved=(await state()).plan.scenery
 assert.equal(moved[1].x,objects[1].x)
 assert.equal(moved[0].variant,objects[0].variant)
 assert.equal(moved[0].scale,objects[0].scale)
 assert(moved[0].x < -7.33)
 assert(Math.abs(moved[0].z-objects[0].z)<.12)
 await shot('space')
 await click('undoProp')
 assert.deepEqual((await state()).plan.scenery,objects)
 await click('freeSpot')
 assert.deepEqual((await state()).plan.scenery,moved)
 await click('finishPlot')
 assert.deepEqual((await state()).plan.layout,customLayout)
 await click('trial');await click('dev:solix');await click('custom')
 await choose('face','roof')
 await click('useXY')
 await click('autoPlan');await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 await click('modify');await click('scenery')
 await choose('object',1)
 await field('u',0);await field('v',0)
 assert.equal(await p.isVisible(sel('freeSpot')),true)
 const roofItem=(await state()).plan.scenery[1]
 await click('freeSpot');await click('finishPlot');await phase('summary')
 assert.equal((await state()).plan.scenery[1].face,roofItem.face)
 assert.deepEqual((await state()).plan.scenery[0],moved[0])
 noErrors()
 console.log('RESIZE + NEAR SPACE OK',objects[0].x,moved[0].x,'m')
}catch(e){await err(e)}finally{await b.close()}
})()
