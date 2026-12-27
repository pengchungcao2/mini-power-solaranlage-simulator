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

const readXY=async()=>{
 await click('scanFace')
 await p.waitForTimeout(600)
 return await p.locator('.dragZone').evaluate(e=>({x:parseFloat(e.style.left),y:parseFloat(e.style.top)}))
}
const mode=process.argv.includes('micro')?'hms4':'solix'
const hold=async(from,to,abort=false,name='')=>{
 const rec=await state()
 const cdp=narrow?await p.context().newCDPSession(p):null
 if(!narrow){
  await p.mouse.move(from.x,from.y);await p.mouse.down()
  await p.mouse.move(...to,{steps:5})
 }else{
  const send=(type,x,y)=>cdp.send('Input.dispatchTouchEvent',{type,touchPoints:[{x,y,id:1}]})
  await send('touchStart',from.x,from.y)
  await send('touchMove',(from.x+to[0])/2,(from.y+to[1])/2)
  await send('touchMove',...to)
 }
 await p.waitForTimeout(330)
 const which=await p.locator('.dragZone').innerText()
 console.log('holding',which)
 assert(which)
 assert.equal(await p.locator('[data-ui=face] option:checked').innerText(),which.split(' · belegt')[0])
 assert.deepEqual((await state()).custom,rec.custom)
 if(name)await shot(name)
 if(cdp){
  await cdp.send('Input.dispatchTouchEvent',{type:abort?'touchCancel':'touchEnd',touchPoints:[]})
  await cdp.detach()
 }else{
  if(abort)await p.evaluate(()=>window.dispatchEvent(new Event('blur')))
  await p.mouse.up()
 }
 await p.waitForTimeout(350)
 if(abort){
  assert.deepEqual((await state()).custom,rec.custom)
  assert((await state()).scanFace)
  assert.equal(await p.locator('.dragZone').textContent(),'')
  assert.equal(await p.locator('[data-ui=face]').inputValue(),rec.custom.face)
 }
 return which
}
try{
 await begin()
 await click('trial');await click('dev:'+mode);await click('custom')
 await choose('face','wall');await field('u',170);await field('v',47)
 const start=(await state()).custom
 const pt=await readXY()
 console.log('unit',pt,start,narrow)
 const roofPt=narrow?[260,212]:[1120,340],gardenPt=narrow?[202,446]:[1000,810]
 await hold(pt,roofPt,true)
 await hold(pt,roofPt,false,'carry-roof')
 const roofPos=await state()
 console.log(roofPos.custom)
 assert.equal(roofPos.custom.face,'roof')
 assert(!roofPos.scanFace)
 assert(!await p.isDisabled(sel('useXY')))
 const top=await readXY()
 await hold(top,gardenPt,false,'carry-garden')
 const garden=await state()
 console.log(garden.custom)
 assert.equal(garden.custom.face,'ground')
 assert(!await p.isDisabled(sel('useXY')))
 await click('useXY');await phase('wire');await click('autoPlan');await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 assert.deepEqual((await state()).custom,garden.custom)
 noErrors();console.log('DRAG across surfaces, cancel, wire and finish OK',mode)
}catch(e){await err(e)}finally{await b.close()}
})()