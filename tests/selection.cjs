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

const pinch=async (x,y)=>{
 const cdp=await p.context().newCDPSession(p)
 const points=(d)=>[{x:x-d,y,id:1},{x:x+d,y,id:2}]
 await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:points(38)})
 await cdp.send('Input.dispatchTouchEvent',{type:'touchMove',touchPoints:points(76)})
 await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]})
 await cdp.detach()
 await p.waitForTimeout(140)
}
const cx=narrow?195:955,cy=narrow?266:467
const expectAction=async k=>{
 const vis=await p.locator(sel(k)).first().evaluate(el=>{
  const r=el.getBoundingClientRect()
  return document.elementFromPoint(r.x+r.width*.5,r.y+r.height*.5)?.closest('button')===el
 })
 assert.ok(vis,k+' should be immediately reachable')
}
try{
 await begin()
 await click('scenery')
 for(const kind of ['pine','house','chimney'])await click('addProp:'+kind)
 await expectAction('finishPlot');await click('finishPlot');await click('measure')
 await p.locator('[data-param=width]').fill('15')
 await p.locator('[data-param=width]').press('Tab')
 await click('launch');await phase('layout');await shot('resize-conflict')
 assert.ok(await p.isDisabled(sel('trial'))&&await p.isDisabled(sel('confirmPlan')))
 await click('scenery')
 assert.equal((await state()).objectIndex,0)
 await click('deleteProp')
 assert.ok(await p.isDisabled(sel('finishPlot')))
 await click('deleteProp')
 await click('addProp:tree')
 await field('u',412);await field('v',-761)
 await click('finishPlot');await click('trial');await click('dev:solix')
 assert.ok(await p.isDisabled(sel('spot:3')))
 await p.keyboard.press('Digit3');await phase('place')
 assert.equal(await p.locator('[data-spot="3"]').count(),0)
 await click('custom')
 await choose('face','back')
 await field('u',0);await field('v',420)
 assert.ok(await p.isDisabled(sel('useXY')))
 await field('v',141.4);assert.ok(await p.isDisabled(sel('useXY')))
 await shot('rear-check')
 await choose('face','wall');await field('u',0);await field('v',420)
 assert.ok(await p.isDisabled(sel('useXY')))
 await click('scanFace');await shot('surface-3d')
 await tapAt(cx,cy)
 assert.equal((await state()).scanFace,false)
 console.log('selected surface',JSON.stringify((await state()).custom))
 await choose('face','yardRight')
 const start=(await state()).custom
 if(narrow){
  await pinch(cx,cy)
  assert.deepEqual((await state()).custom,start)
  await shot('pinched')
  await click('recenter');await p.waitForTimeout(250)
 }
 await action(cx,cy,cx+33,cy+35)
 const dragged=(await state()).custom
 assert.notDeepEqual(dragged,start)
 await choose('face','ground');await field('u',580);await field('v',-451)
 await expectAction('useXY')
 const old=(await state()).custom
 await shot('device-far')
 await click('findShort')
 await p.waitForFunction(()=>document.querySelector('[data-do="findShort"] span')?.innerText==='Zurück')
 const fresh=(await state()).custom
 assert.equal(fresh.face,old.face);assert.notDeepEqual(old,fresh)
 await shot('device-saving')
 const out=await p.locator('#predictedLength').innerText()
 console.log('location',JSON.stringify(old),JSON.stringify(fresh),out)
 assert.match(out,/→/)
 await click('findShort')
 assert.deepEqual((await state()).custom,old)
 await click('findShort')
 await p.waitForFunction(()=>document.querySelector('[data-do="findShort"] span')?.innerText==='Zurück')
 await click('useXY');await phase('wire')
 assert.equal((await state()).readyAC,true)
 const total=await p.locator('.taskmeta b').innerText()
 assert.equal(total.trim(),out.split('→').at(-1).trim())
 await click('autoPlan');await shot('best-lines')
 await click('backPlan');await click('spot:AC');await click('spot:✓');await phase('summary')
 await click('endTrial');await click('trial')
 assert.deepEqual((await state()).custom,fresh)
 noErrors()
 console.log('POSITION AND GESTURES PASSED')
}catch(e){await err(e)}finally{await b.close()}})()