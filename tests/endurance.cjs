const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=true,p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1440,height:900},isMobile:narrow,hasTouch:narrow})
let errors=[]
p.setDefaultTimeout(16500)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
p.on('console',e=>{if(e.type()==='error')console.log(e.text().slice(0,170))})
const sel=a=>'button[data-do="'+a+'"]'
const click=async a=>{if(narrow)await p.locator(sel(a)).first().tap();else await p.locator(sel(a)).first().click()}
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const shot=async n=>{await p.waitForTimeout(520);await p.screenshot({path:'research/atelier/'+(narrow?'m-':'pc-')+n+'.jpg',quality:90});console.log(n,await p.locator('body').getAttribute('data-phase'))}
const val=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']))
const state=async()=> (await val()).ongoing.free
const entry=process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html'
const boot=async()=>{await p.goto(pathToFileURL(path.resolve(entry)).href);await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)}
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

const fs=require('node:fs'),crypto=require('node:crypto')
const prove=process.argv.includes('--long')
const delivery=process.argv.includes('--delivery')
const list=delivery?Array.from({length:84},(_,i)=>i):process.argv.find(s=>s.startsWith('--only='))?.slice(7).split(',').map(Number)
const t0=Date.now(),out='research/atelier/'+(delivery?'final':list?(process.env.SOLAR_TEST_HTML?'verification':'focused'):prove?'endurance':'dryrun')+'.json'
const results={start:new Date(t0).toISOString(),build:crypto.createHash('sha256').update(fs.readFileSync(entry)).digest('hex'),mode:delivery?'delivery':list?'focused':prove?'endurance':'smoke',records:[],errors}
const client=await p.context().newCDPSession(p)
await client.send('Performance.enable')
const flush=()=>{results.elapsedSeconds=Math.round((Date.now()-t0)/1000);fs.writeFileSync(out,JSON.stringify(results,null,1))}
function now(){return Math.round((Date.now()-t0)/1000)}
const sites=['pitch','balcony','park','wall','flat','garden','fence']
const devices=['hms4','zen','hms','solix'],seasons=[8,5,0,9,3,7,10,6,1,11,2,4]
const sizes=[[1152,720],[375,755],[812,375],[960,660],[360,740],[768,980]]
const faces={
 pitch:['roof','ground','rearRoof','left','yardRight','wall','back','right','yardBack','yardLeft'],
 flat:['roof','wall','yardBack','left','ground','right','back','yardRight','yardLeft'],
 balcony:['railIn','wall','balcony','rail','ground','back','roof','left','right','rearRoof','yardRight','yardLeft'],
 wall:['wall','roof','right','ground','back','rearRoof','yardRight','left','yardBack','yardLeft'],
 garden:['ground','wall','left','right','back','roof','rearRoof','yardBack','yardLeft','yardRight'],
 fence:['fence','wall','left','right','back','ground','roof','rearRoof','yardLeft','yardRight','yardBack'],
 park:['ground']
}
const param=(key,val)=>p.selectOption('[data-param="'+key+'"]',String(val))
const solar=(key,val)=>p.selectOption('[data-sun="'+key+'"]',String(val))
async function exercise(i){
 const sid=i%7,stage=Math.floor(i/7)
 const site=sites[sid],dev=devices[(stage+sid)%4]
 const [width,height]=sizes[(stage+sid)%sizes.length]
 await p.setViewportSize({width,height})
 const note={i,site,dev,width,height,time:now()}
 results.records.push(note)
 await click('free')
 if(site!=='pitch')await param('id',site)
 if(site!=='fence')await param('model',['aiko','ulica','joly'][(sid+stage)%3])
 const maxCount={pitch:4,flat:3,garden:2,balcony:2,wall:2,fence:1,park:4}[site]
 const count=dev==='hms'?Math.min(2,maxCount):maxCount
 await param('count',count)
 await param('azimuth',[-90,-45,0,45,90][(sid+stage)%5])
 const cities=await p.locator('[data-param="city"] option').evaluateAll(list=>list.map(x=>x.value))
 await param('city',cities[(i+2)%cities.length])
 await click('launch');await phase('layout')
 let g=await state()
 assert.deepEqual(g.plan.scenery,[],'new terrain must start clear')
 assert.equal(g.plan.count,count)
 note.model=g.plan.model;note.city=g.plan.city;note.n=count
 await click('scenery')
 let add=[['tree'],['pine','house'],['tree','house','pine']][(stage+sid)%3].slice()
 if(site!=='park')add.push((stage+sid)%2?'skylight':'chimney')
 for(const kind of add)await click('addProp:'+kind)
 if(stage%3)await click('otherStyle')
 note.props=(await state()).plan.scenery.map(x=>x.kind)
 assert.deepEqual(note.props,add)
 assert.equal(await p.isDisabled(sel('finishPlot')),false)
 await click('finishPlot')
 await click('trial');await click('dev:'+dev);await phase('place')
 await click('custom')
 const want=faces[site][stage%faces[site].length]
 const all=await p.locator('[data-ui="face"] option').evaluateAll(a=>a.map(x=>x.value))
 assert(all.includes(want),'no available face '+want)
 await choose('face',want)
 if(site==='park'){
  await field('yaw',stage%2?75:-30)
 }
 note.face=want
 if(await p.isDisabled(sel('useXY'))){
  note.blocked=await p.locator('#deviceCoords').innerText()
  await choose('face','ground')
 }
 await p.waitForFunction(()=>document.querySelector('#predictedLength')?.innerText.endsWith(' m'))
 note.estimate=await p.locator('#predictedLength').innerText()
 await click('useXY');await click('autoPlan');await phase('wirePlan')
 note.total=await p.locator('.cableTotal strong').innerText()
 assert.equal(note.estimate,note.total)
 await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 g=await state()
 assert.equal(g.dev,dev);assert.equal(g.cables.length,count)
 assert.equal(new Set(g.cables).size,count)
 assert(g.result.annual>0,'missing annual yield')
 note.kwh=Math.round(g.result.annual);note.mount=g.custom
 note.shadow=g.result.shadeLoss
 await click('photo');await phase('photo')
 await click('shot:'+['plot','array'][i%2])
 await p.locator('#photoMinute').fill(String((i%8)*155+245))
 await click('leavePhoto')
 await phase('summary')
 assert.deepEqual((await state()).custom,g.custom)
 await click('day')
 await phase('day')
 const drawer=!(await p.locator('[data-sun="month"]').isVisible())
 if(drawer)await click('solar:settings')
 await solar('month',seasons[stage]);await solar('weather',['cloudy','normal','clear'][(sid+stage)%3])
 if(drawer)await click('solar:settings')
 await p.locator('#sunseek').fill('0')
 assert.equal(await p.locator('#pout0').innerText(),'0 W')
 await p.locator('#sunseek').fill('785')
 assert.match(await p.locator('#pout0').innerText(),/^[1-9]\d* W$/)
 note.clock=await p.locator('#sunclock').innerText()
 note.watts=await p.locator('#pout0').innerText()
 if(i%4===0){
  await click('solar:tab')
  await p.waitForSelector('#duel1')
  await click('solar:tab')
 }
 if(prove||delivery){
  await click('solar:play')
  await p.waitForTimeout(1400)
  await click('solar:play')
  assert.notEqual(await p.locator('#sunclock').innerText(),note.clock)
 }
 await p.locator('#sunseek').blur()
 await p.keyboard.press('Escape');await phase('summary')
 assert.deepEqual((await state()).result,g.result)
 await click('home')
 await p.waitForSelector('.landing')
 await p.waitForTimeout(240)
 noErrors()
 if(i%7===6||!i)await client.send('HeapProfiler.collectGarbage')
 const metrics=await client.send('Performance.getMetrics')
 note.seconds=now()-note.time
 for(const metric of metrics.metrics)if(['JSHeapUsedSize','Documents','Nodes','LayoutCount'].includes(metric.name))note[metric.name]=metric.value
 note.lost=await p.evaluate(()=>document.getElementById('world').getContext('webgl2').isContextLost())
 assert.equal(note.lost,false)
 note.ok=true
 console.log(now(),site,dev,note.face,note.total,note.kwh,note.watts,note.JSHeapUsedSize)
 flush()
}
try{
 await boot()
 const jobs=list||Array.from({length:prove?84:7},(_,i)=>i)
 for(const i of jobs){
  if(prove&&!list&&i)await p.waitForTimeout(Math.max(0,t0+i*60000-Date.now()))
  try{await exercise(i)}
  catch(e){
   const rec=results.records.at(-1)
   rec.failure=e.stack.substring(0,1280);rec.ok=false
   console.log(i,'FAILED',e.message.slice(0,180))
   await p.screenshot({path:'research/atelier/issue-'+i+'.jpg',quality:90}).catch(()=>{})
   flush()
   if(!prove||errors.length||results.records.filter(x=>x.failure).length>=4)throw e
   // Leave the failing record intact. Only the independent test page is reloaded.
   await boot()
   await p.evaluate(()=>localStorage.removeItem('mp.solarwerk.europa.v1'))
   await p.reload();await p.waitForSelector('.landing')
  }
 }
 assert(!results.records.some(x=>x.failure),'Incomplete route or daylight test')
 results.ok=true
 console.log('ENDURANCE PASSED')
}catch(e){
 results.ok=false;results.failure=e.stack.substring(0,720)
 await err(e)
}finally{flush();await b.close()}
})()
