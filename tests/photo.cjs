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
p.on('console',e=>{if(/WebGL: INVALID|Shader Error|INCOMPLETE/i.test(e.text()))errors.push(e.text().slice(-340))})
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

const fs=require('node:fs/promises')
async function take(label){
 const event=p.waitForEvent('download')
 await click('savePhoto')
 const d=await event,file='research/atelier/'+(process.env.SOLAR_TEST_HTML?'stage-':'')+(narrow?'phone-':'hero-')+label+'.png'
 await d.saveAs(file)
 const bytes=await fs.readFile(file)
 assert.ok(bytes.length>80000)
 console.log(label,bytes.readUInt32BE(16),bytes.readUInt32BE(20))
}
async function setValue(k,v){
 const slider=p.locator('#photoMinute')
 if(k==='month')await p.selectOption('#photoMonth',String(v));else await slider.fill(String(v))
 await p.waitForTimeout(140)
}
try{
 await begin()
 await click('photo');await phase('photo')
 await shot('photo')
 await take('street')
 await click('leavePhoto')
 await click('scenery')
 for(const kind of ['tree','pine','house','chimney','skylight'])await click('addProp:'+kind)
 await choose('object',0);await field('u',-680)
 await choose('object',2);await field('u',1210)
 await field('yaw',-18);await click('otherStyle')
 const orig=await state()
 await click('photo')
 await shot('look')
 await setValue('time',1030)
 await take('park')
 await click('shot:array');await take('array')
 await click('shot:plot')
 await setValue('time',840)
 await take('plot')
 await click('shot:street')
 await setValue('month',11)
 await setValue('time',1035)
 await take('blue')
 await p.keyboard.press('Escape')
 await phase('scenery')
 assert.deepEqual((await state()).plan,orig.plan)
 await click('finishPlot');await phase('layout')
 await click('trial');await click('dev:hms4');await click('custom')
 await choose('face','roof')
 await click('useXY')
 await click('autoPlan');await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 await shot('photo-button')
 await click('photo');await click('shot:array')
 await setValue('month',4);await setValue('time',980)
 await take('installed')
 await click('leavePhoto')
 await phase('summary')
 await click('day')
 await phase('day')
 await p.keyboard.press('Escape')
 await phase('summary')
 noErrors();console.log('PHOTO OK')
}catch(e){await err(e)}finally{await b.close()}
})()
