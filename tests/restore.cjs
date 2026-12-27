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

const data=g=>[g.dev,g.loc,g.loc===3?g.custom:null,g.cables,g.tracks,g.bends,g.acTrack??null,g.acBends||[]]
const equal=async a=>assert.deepEqual(data(await state()),data(a))
try{
 await begin('balcony')
 await click('trial');await click('dev:solix');await click('custom')
 await choose('face','wall');await field('u',168);await field('v',357)
 const chosen=(await state()).custom
 await click('useXY')
 await click('spot:1');await click('spot:4');await click('commitCable')
 await click('spot:2');await click('spot:3');await click('commitCable')
 const original=await state()
 assert.deepEqual(original.custom,chosen)
 assert.deepEqual(original.cables,[4,3])
 await click('rewire');await click('devices');await click('dev:hms')
 assert.deepEqual((await state()).cables,[null,null])
 await click('restoreDevice')
 await equal(original)
 await click('rewire');await click('devices');await click('dev:hms')
 await click('custom');await choose('face','yardRight')
 await click('useXY')
 assert.equal((await state()).dev,'hms')
 await click('undoPlan');await equal(original)
 await click('rewire');await click('custom');await choose('face','ground')
 await field('u',558);await field('v',-409)
 await click('findShort')
 await p.waitForFunction(()=>document.querySelector('[data-do="findShort"] span')?.innerText==='Zurück')
 await click('useXY');await phase('wire');assert.notDeepEqual(data(await state()),data(original))
 await click('home');await boot();await click('free');await click('resume:free')
 await click('undoPlan');await equal(original)
 await click('rewire');await click('spot:1');await phase('wire')
 assert.equal((await state()).loc,0)
 await click('rewire');await click('custom');const a=(await state()).custom
 assert.equal(a.face,'wall');assert.equal(a.x,1.63)
 await click('backPlace');await click('restoreDevice')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 await click('modify');await click('editWires');await click('rewire')
 await click('devices');await click('dev:zen');await click('custom')
 await choose('face','balcony');await click('useXY')
 await click('undoPlan');assert.equal((await state()).dev,'solix');assert.equal((await state()).loc,0)
 noErrors();console.log('RESTORE COMPLETE',narrow?'phone':'desktop')
}catch(e){await err(e)}finally{await b.close()}
})()
