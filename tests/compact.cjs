const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=true,p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1440,height:900},isMobile:narrow,hasTouch:narrow})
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

async function verify(id,k){
 const obj=await p.evaluate(k=>{
  const root=document.querySelector('#ui .dock')
  const el=document.querySelector('[data-do="'+k+'"]')
  const b=el.getBoundingClientRect(),dock=root?.getBoundingClientRect()
  const top=document.elementFromPoint(b.x+b.width/2,b.y+b.height/2)
  const covered=[b.top+3,b.bottom-3].some(y=>!el.contains(document.elementFromPoint(b.x+b.width/2,y)))
  const hidden=!!(covered||b.bottom>innerHeight||b.left<0||b.right>innerWidth||b.y<0||root&&(b.y<dock.y-1||b.bottom>dock.bottom+1)||!el.contains(top))
  const overflow=Array.from(document.querySelectorAll('#ui button,#ui .row,#ui header,#ui .dock,#ui .cableTotal,#ui .runRow')).filter(e=>e.scrollWidth-e.clientWidth>3&&getComputedStyle(e).display!=='none').map(e=>[e.dataset.do||e.className,e.scrollWidth-e.clientWidth])
  return {hidden,x:Math.round(b.x),y:Math.round(b.y),h:root?root.scrollHeight-root.clientHeight:0,overflow}
 },k)
 console.log(id,k,JSON.stringify(obj))
 if(obj.hidden||obj.overflow.length)errors.push(id+' '+k+': '+JSON.stringify(obj))
}
async function check(k){
 for(const [w,h] of [...(k==='applyPlan'||k==='commitCable'?[[480,270]]:[]),[320,568],[360,740],[568,320],[740,360],[844,390],[390,844]]){
  await p.setViewportSize({width:w,height:h})
  await p.waitForTimeout(265)
  await verify(w,k)
  if(k==='useXY')await verify(w,'findShort')
  if(k==='commitCable')for(const el of ['viewLine','undoBend','shorten','backPort'])await verify(w,el)
  if(k==='applyPlan')for(const el of ['compareOld','compareNew','focusRun:0','focusRun:ac'])await verify(w,el)
  if([320,480,568,740].includes(w))await p.screenshot({path:'research/atelier/device-'+w+'-'+k+'.jpg',quality:90})
 }
}
try{
 await begin()
 await click('scenery')
 await click('addProp:skylight')
 await check('finishPlot')
 await click('finishPlot')
 await click('trial');await click('dev:solix');await click('custom')
 await check('useXY')
 await click('useXY')
 await click('spot:1');await click('spot:4');await click('viewLine')
 await check('commitCable')
 await click('commitCable');await click('autoPlan');await check('applyPlan')
 await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 await click('photo')
 await check('savePhoto')
 noErrors();console.log('SMALL VIEWPORTS OK')
}catch(e){await err(e)}finally{await b.close()}
})()
