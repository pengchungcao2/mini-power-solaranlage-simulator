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

const tiny=process.argv.includes('tiny')
const clearance=async name=>{
 if(!tiny)return
 await p.waitForTimeout(720)
 const positions=await p.locator('.endpoint').evaluateAll(tags=>tags.map(t=>{
   const a=t.getBoundingClientRect(),d=document.querySelector('.dock').getBoundingClientRect()
   return {id:t.innerText,x:a.x,y:a.y,r:a.right,b:a.bottom,clear:a.x>=0&&a.y>=0&&a.right<=innerWidth&&a.bottom<=innerHeight&&
   (a.bottom<=d.y||a.x>=d.right||a.right<=d.x||a.y>=d.bottom)}
 }))
 console.log(name,positions)
 assert.equal(positions.length,2)
 const [a,d]=positions
 assert(a.clear&&d.clear,'Indicator hidden by tray')
 assert(a.b<=d.y||a.x>=d.r||a.r<=d.x||a.y>=d.b,'Indicators touching')
}
const tags=()=>p.locator('.endpoint').allTextContents()
const pressed=async k=>assert.equal(await p.getAttribute(sel(k),'aria-pressed'),'true')
const checked=async (k)=>{await click(k);await pressed(k)}
try{
 if(tiny)await p.setViewportSize({width:320,height:568})
 await begin()
 await click('trial');await click('dev:solix');await click('custom')
 await choose('face','wall')
 if(tiny){await field('u',170);await field('v',47)}
 await click('useXY')
 for(let n=0;n<4;n++){
  await click('spot:'+(n+1));await click('spot:'+(4-n))
  if(n===0)await p.locator('input[data-ui=route]').fill('-3.25')
  await click('commitCable')
  if(n===0){
   await click('autoPlan');await checked('focusRun:1')
   assert(await p.isDisabled(sel('compareOld')))
   await pressed('compareNew')
   await click('backPlan')
  }
 }
 const before=await state()
 await click('autoPlan')
 await checked('focusRun:0')
 await p.waitForTimeout(1200)
 const loc=()=>p.locator('.endpoint').first().boundingBox()
 const pt=await loc()
 const newNames=await tags()
 assert.equal(newNames.length,2)
 assert.equal(newNames[0],'M1')
 await clearance('new DC');await shot(tiny?'new320':'circuit-one')
 await checked('compareOld');await clearance('old DC');await shot(tiny?'old320':'circuit-was')
 assert.deepEqual(await tags(),['M1','PV 4'])
 const pt2=await loc()
 assert(Math.hypot(pt.x-pt2.x,pt.y-pt2.y)<1,'Camera moved while toggling')
 console.log('terminals',newNames,await tags(),pt,pt2)
 await checked('focusRun:ac');assert.deepEqual(await tags(),['AC','Ziel'])
 await clearance('old AC')
 if(tiny){
  await p.setViewportSize({width:480,height:270})
  await checked('compareNew');await clearance('new AC')
  await checked('focusRun:0');await clearance('landscape DC')
 }
 await checked('focusRun:all');assert.deepEqual(await tags(),[])
 await checked('compareNew');await click('applyPlan')
 await click('undoPlan')
 assert.deepEqual((await state()).cables,before.cables)
 assert.deepEqual((await state()).tracks,before.tracks)
 await click('spot:AC');await click('spot:✓');await phase('summary')
 noErrors();console.log('INSPECTED',narrow?'phone':'desktop')
}catch(e){await err(e)}finally{await b.close()}
})()
