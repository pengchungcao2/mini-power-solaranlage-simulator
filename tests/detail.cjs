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

p.on('console',e=>{if(/WebGL: INVALID|Shader Error|INCOMPLETE/i.test(e.text()))errors.push(e.text().slice(-340))})
try{
 if(!narrow)await p.setViewportSize({width:1210,height:743})
 await begin()
 const objs=async()=> (await state()).plan.scenery
 await click('scenery')
 assert.equal((await objs()).length,0)
 await click('addProp:tree');await click('plotView:detail');await shot('canopy')
 await field('u',0);await field('v',930)
 await click('plotView:street');await click('plotView:detail')
 assert.equal((await objs()).length,1)
 await shot('rear-garden')
 console.log('back tree',JSON.stringify((await objs())[0]))
 assert((await objs())[0].z<-8)
 assert(!await p.isDisabled(sel('finishPlot')))
 await click('addProp:house');await click('plotView:detail')
 const first=await objs()
 for(let i=0;i<3;i++){
  const item=(await objs())[1]
  assert.equal(item.x,first[1].x)
  assert.equal(item.z,first[1].z)
  await shot('terrace-'+item.variant)
  await click('otherStyle')
 }
 await click('deleteProp');await click('deleteProp')
 assert.deepEqual(await objs(),[])
 await click('finishPlot');await phase('layout')
 noErrors();console.log('NEIGHBOURHOOD OK',narrow?'phone':'desktop')
}catch(e){await err(e)}finally{await b.close()}
})()