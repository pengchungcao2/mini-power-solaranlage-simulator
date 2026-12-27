// Exercise door numbering, typed exclusions and the actual Canvas 2D result.
// SOLAR_RELEASE_FILE points to a fresh Web build. Screenshots are optional.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const path=require('node:path')
const file=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Mini-Power-Solaranlage-Simulator-2027-Web.html'))
const folder=process.env.SOLAR_EVIDENCE
if(folder)fs.mkdirSync(folder,{recursive:true})
async function run(b,type,mobile){
 const unit=type==='apartment',width=mobile?390:1366,height=mobile?844:768
 const c=await b.newContext({viewport:{width,height},isMobile:mobile,hasTouch:mobile,offline:true})
 const p=await c.newPage(),errors=[],steps=[],net=[]
 p.setDefaultTimeout(20000)
 p.on('pageerror',err=>errors.push(err.message))
 p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,200))})
 p.on('request',req=>{if(/^https?:/.test(req.url()))net.push(req.url())})
 const field=(k,a='hd-field')=>p.locator('[data-'+a+'="'+k+'"]').first()
 const click=async (a,k)=>{steps.push(k);let target=field(k,a);if(mobile)await target.tap();else await target.click()}
 const go=a=>click('do',a)
 const hd=a=>click('hd',a)
 const select=(k,v,a)=>field(k,a).selectOption(String(v))
 const val=(k,a)=>field(k,a).inputValue()
 const input=async (k,v,a)=>{steps.push(k+'='+v);await field(k,a).fill(String(v));await field(k,a).blur()}
 const phase=a=>p.locator('body[data-phase="'+a+'"]').waitFor({state:'attached'})
 const shot=async label=>{if(folder)await p.screenshot({path:path.join(folder,type+'-'+label+'.jpg'),quality:76})}
 const check=async()=>{assert.equal(await p.locator('.hd-error').count(),0,await p.locator('.hd-status').innerText());assert.deepEqual(errors,[])}
 const state=()=>p.evaluate(()=>Object.keys(localStorage).map(k=>k.startsWith('mp.solarwerk.')&&JSON.parse(localStorage[k]).ongoing?.free).find(Boolean))
 const compare=(q,original,watts)=>{
  const d=structuredClone(original.houseDesign)
  d.home.find(a=>a.type==='lamp').watts=watts
  assert.deepEqual(q.houseDesign,d)
  for(const key of ['houseType','houseWidth','houseDepth','houseHeight','azimuth','facade','scenery','id','unitBalcony','model','layout','count','width','depth','tilt'])assert.deepEqual(q[key],original[key],key+' after navigation')
 }
 // Count the light diagonal marks in the world canvas only. The warning
 // in the HTML card cannot satisfy this check if the cells hide the hatch.
 const marks=()=>p.locator('#world').evaluate(async canvas=>{
  // The software renderer throttles the world independently of the UI.
  await new Promise(resolve=>setTimeout(()=>requestAnimationFrame(resolve),150))
  const data=canvas.getContext('2d').getImageData(0,0,canvas.width,canvas.height).data
  let pixels=0
  for(let i=0;i<data.length;i+=4)if(data[i]>240&&data[i+1]>=210&&data[i+1]<240&&data[i+2]>165&&data[i+2]<197)pixels++
  return pixels
 })
 const fight=async()=>{
  const edited=(await state()).plan.layout,baseline=await marks()
  let changes=0
  for(const [k,v] of unit?[['u',102]]:[['u',0],['v',0]]){
   if(Number(await val(k,'pos'))===v)continue
   await input(k,v,'pos');changes++
  }
  assert.ok(changes)
  const msg=await p.locator('#layoutMsg').innerText()
  assert.match(msg,/Sperrfläche/)
  assert.equal(await field('confirmPlan','do').isDisabled(),true)
  assert.ok(await marks()>baseline+25,'Hatching must remain visible over an opaque module')
  await shot('hatched')
  if(!unit){
   await go('rotate:15');changes++
   assert.ok(await marks()>baseline+25,'Hatching on a rotated module')
   await shot('rotated')
  }
  for(let i=0;i<changes;i++)await go('undo')
  assert.deepEqual((await state()).plan.layout,edited)
  assert.ok(await field('confirmPlan','do').isEnabled())
  assert.ok(await marks()<=baseline+5,'Hatching disappears after undo')
  return msg
 }
 try{
  await p.goto(pathToFileURL(file).href)
  assert.equal(await p.evaluate(()=>localStorage.length),0)
  await go('free');await p.locator('#loading').waitFor({state:'hidden'})
  assert.equal(await p.getAttribute('body','data-renderer'),'canvas2d')
  await go('house:'+type)
  assert.equal(await val('id','param'),unit?'balcony':'flat')
  if(!await field('houseWidth','param').isVisible())await p.locator('.houseEditor summary').click()
  await input('houseWidth',unit?16.25:12.77,'param')
  await input('houseDepth',unit?10.85:9.13,'param')
  await select('azimuth',unit?-90:45,'param')
  await go('houseStudio')
  assert.equal(await p.locator('[data-hd^="floor:"]').count(),1)
  await input('label',unit?'Lesezimmer':'Wintergarten')
  await select('object','w0_0d0')
  const doorName=()=>field('object').evaluate(el=>el.selectedOptions[0].textContent)
  const door=await doorName()
  await input('width',100);await check()
  assert.equal(await doorName(),door)
  await hd('tab:outside');await hd('finish:frame:anthracite')
  await hd('tab:inside');await hd('finish:floor:walnut')
  await hd('tab:items');await field('query').fill('Stehleuchte');await hd('add:lamp')
  await input('watts',16);await select('mode','schedule');await input('from','18:10');await input('to','22:45');await check()
  await hd('apply');await go('houseEdit')
  await go('addProp:skylight')
  assert.equal(await field('scale','ui').count(),0)
  await input('w',2.03,'fixture')
  assert.equal(+await val('d','fixture'),1.6)
  await input('d',.78,'fixture')
  assert.equal(+await val('w','fixture'),2.03)
  await input('u',unit?350:-465,'world');await input('v',unit?345:230,'world')
  await shot('skylight')
  await go('addProp:chimney')
  await input('d',1.97,'fixture')
  assert.equal(+await val('w','fixture'),1)
  await input('w',.51,'fixture')
  await go('undoProp')
  assert.equal(+await val('w','fixture'),1)
  assert.equal(+await val('d','fixture'),1.97)
  await input('w',.51,'fixture')
  await input('u',unit?-435:455,'world');await input('v',225,'world')
  await shot('chimney')
  await go('addProp:zone')
  if(unit&&await val('roofSide','ui')!=='roof')await select('roofSide','roof','ui')
  await input('w',1.25,'zone');await input('d',.94,'zone');await input('u',0,'world');await input('v',unit?0:-160,'world')
  if(unit){
   await go('addProp:zone')
   if(await val('roofSide','ui')!=='rail')await select('roofSide','rail','ui')
   await input('w',.72,'zone');await input('d',.51,'zone');await input('u',133,'world')
  }
  assert.equal(await p.locator('#objectIssue.warn').count(),0)
  await go('finishPlot');await select('count',unit?1:3,'param')
  await go('launch');await phase('layout')
  const original=(await state()).plan
  assert.equal(original.houseType,type)
  assert.equal(original.houseWidth,unit?16.25:12.77)
  assert.equal(original.houseDepth,unit?10.85:9.13)
  assert.equal(original.azimuth,unit?-90:45)
  assert.equal(original.houseDesign.levels[0].walls[0].doors.find(o=>o.id==='w0_0d0').width,100)
  assert.equal(original.houseDesign.finish.frame,'anthracite')
  assert.equal(original.houseDesign.finish.floor,'walnut')
  assert.ok(original.houseDesign.levels[0].rooms.some(r=>r.label===(unit?'Lesezimmer':'Wintergarten')))
  const lamp=original.houseDesign.home.find(a=>a.type==='lamp')
  assert.ok(lamp.program&&lamp.from===1090&&lamp.to===1365&&lamp.watts===16)
  assert.equal(original.scenery[0].face,'roof')
  assert.equal(original.scenery[0].kind,'skylight')
  assert.deepEqual(original.scenery.slice(0,2).map(s=>[s.kind,s.w,s.d]),[['skylight',2.03,.78],['chimney',.51,1.97]])
  assert.deepEqual(original.scenery.slice(2).map(s=>[s.face,s.w,s.d]),unit?[['roof',1.25,.94],['rail',.72,.51]]:[['roof',1.25,.94]])
  console.log(type,'designed',original.houseDesign.width,original.houseDesign.depth,original.layout)
  const before=await fight()
  await go('pause');await go('saves');await go('saveSlot:1')
  await field('loadSlot:1','do').waitFor()
  await p.locator('#overlay button[data-do=close]').first().click()
  await go('measure');await go('toHouse');await go('houseStudio')
  await select('object','w0_0d0');assert.equal(await val('width'),'100');assert.equal(await doorName(),door)
  await select('object',lamp.id);assert.equal(await val('watts'),'16')
  await input('watts',29);await check();await hd('apply')
  await go('quickStart');await phase('layout')
  compare((await state()).plan,original,29)
  console.log(type,'edited 16→29 W, scene/layout retained')
  await p.reload();await go('free');await go('resume:free');await phase('layout')
  compare((await state()).plan,original,29)
  await p.reload();await go('saves');await go('loadSlot:1');await go('readSlot:1');await phase('layout')
  compare((await state()).plan,original,16)
  const after=await fight()
  assert.equal(before,after)
  await go('confirmPlan');await phase('device')
  await go(unit?'dev:hms':'dev:hms4')
  await go('spot:1');await go('autoPlan');await go('applyPlan');await go('spot:AC');await phase('order')
  const order=await state()
  compare(order.plan,original,16)
  assert.ok(order.offer?.cents)
  assert.deepEqual(errors,[]);assert.deepEqual(net,[])
  console.log(type,'PASS',width,'offline',steps.length,'steps. Blocked',before,'Auto and manual save passed. Order',order.offer.model,order.offer.cents)
 }catch(e){
  await shot('failure')
  console.error(type,'FAIL',steps.slice(-4),e.stack.slice(0,1300),errors,(await p.locator('body').innerText()).slice(-570))
  throw e
 }finally{await c.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl']})
 try{await run(b,'apartment',true);await run(b,'bungalow',false)}
 finally{await b.close()}
})().catch(err=>{console.error(err.message);process.exitCode=1})
