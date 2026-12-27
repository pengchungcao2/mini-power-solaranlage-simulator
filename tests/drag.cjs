const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=process.argv.includes('mobile'),p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1240,height:800},isMobile:narrow,hasTouch:narrow})
let errors=[]
p.setDefaultTimeout(13000)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
p.on('console',e=>{if(e.type()==='error')console.log(e.text().slice(0,170))})
const sel=a=>'button[data-do="'+a+'"]'
const click=async a=>{if(narrow)await p.locator(sel(a)).first().tap();else await p.locator(sel(a)).first().click()}
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const shot=async n=>{await p.waitForTimeout(520);await p.screenshot({path:'research/qa2026/'+(narrow?'m-':roof?'pitch-':'career-')+n+'.jpg',quality:90});console.log(n,await p.locator('body').getAttribute('data-phase'))}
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
try{
 await boot()
 await click('free')
 await click('launch');await phase('layout');await p.waitForTimeout(500)
 const start=(await state()).plan.layout
 const [x,y,xx,yy]=narrow?[130,280,83,251]:[670,400,555,345]
 await action(x,y,xx,yy);await shot('separate')
 let shifted=(await state()).plan.layout
 assert.ok(shifted[0].u<start[0].u-.6&&shifted[0].v>start[0].v+.2)
 assert.equal(await p.isDisabled(sel('confirmPlan')),false)
 assert.match(await p.innerText('#layoutMsg'),/8 Endklemmen.*4 Mittelklemmen/)
 await action(xx,yy,x,y)
 assert.deepEqual((await state()).plan.layout,start)
 await click('undo');await p.selectOption('[data-ui=piece]','aiko')
 assert.equal((await state()).plan.layout[0].model,'aiko')
 await click('home');await p.reload();await click('free');await click('resume:free')
 assert.equal((await state()).plan.layout[0].model,'aiko')
 await click('confirmPlan');await click('replan');await phase('layout')
 assert.equal((await state()).plan.layout[0].model,'aiko')
 await click('measure');await p.selectOption('[data-param=id]','garden');await click('launch')
 if(await p.locator(sel('begin')).count())await click('begin')
 await click('rotate:90');await click('shift:1');await shot('garden')
 assert.equal((await state()).plan.layout[0].yaw,90)
 await click('undo');await click('undo')
 assert.equal((await state()).plan.layout[0].yaw,0)
 assert.deepEqual(errors,[]);console.log('DRAG SUCCESS',narrow?'mobile':'desktop')
}catch(e){console.log(e.message,e.stack.slice(0,550));await shot('drag-error');process.exitCode=1}finally{await b.close()}})()