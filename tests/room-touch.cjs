// Mobile fallbacks and crowded room navigation using the actual offline controls.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const path=require('node:path'),fs=require('node:fs'),{pathToFileURL}=require('node:url')
const dir='research/spielhaus-20261225/rotations/'
fs.mkdirSync(dir,{recursive:true})
const html=path.resolve('web-trial-20261225',process.env.SOLAR_HTML||'Spielhaus.html')
const mode=process.argv[2]||'plan'
const sizes=mode==='plan'?[[320,568],[844,390],[390,844],[1280,720]]:[[390,844],[1366,768]]
async function journey(browser,[width,height]){
 const touch=width<960
 const ctx=await browser.newContext({viewport:{width,height},offline:true,hasTouch:touch,isMobile:touch})
 const p=await ctx.newPage(),errors=[],network=[]
 p.on('pageerror',err=>errors.push(err.message))
 p.on('request',req=>{if(/^https?:/.test(req.url()))network.push(req.url())})
 p.setDefaultTimeout(7500)
 const bt=s=>p.locator('[data-do="'+s+'"]').first()
 const click=async locator=>touch?locator.tap():locator.click()
 const act=s=>click(bt(s))
 const indoor=s=>act('room:'+s)
 const wait=async()=>p.waitForTimeout(mode==='plan'?375:700)
 const id=mode+'-'+width
 const snap=async s=>{await wait();await p.screenshot({path:dir+id+'-'+s+'.jpg',quality:90})}
 async function visibility(label){
  await wait()
  const res=await p.evaluate(()=>{
   const pins=[...document.querySelectorAll('#hotspots .loadPin')].filter(el=>!el.hidden)
   const errors=[]
   const boxes=pins.map(el=>{
    const {x,y,width,height}=el.getBoundingClientRect()
    const hit=document.elementFromPoint(x+width/2,y+height/2)
    if(!hit||!el.contains(hit))errors.push([el.title,'covered',hit?.className])
    if(x<-.5||y<-.5||x+width>innerWidth+.5||y+height>innerHeight+.5)errors.push([el.title,'outside'])
    return {x,y,width,height,title:el.title}
   })
   for(const [j,a] of boxes.entries())for(const b of boxes.slice(j+1)){
    if(a.x<b.x+b.width-1&&b.x<a.x+a.width-1&&a.y<b.y+b.height-1&&b.y<a.y+a.height-1)errors.push([a.title,'overlap',b.title])
   }
   return {pins:pins.length,errors,scrollX:Math.max(0,document.documentElement.scrollWidth-innerWidth)}
  })
  console.log(id,label,JSON.stringify(res))
  assert.equal(res.scrollX,0)
  assert.deepEqual(res.errors,[])
  return res.pins
 }
 try{
  await p.goto(pathToFileURL(html).href+(mode==='plan'?'#plan':''))
  await act('free');await act('house:family');await act('demo')
  await act('monitor:start');await act('monitor:play');await act('monitor:inside')
  await snap('ground')
  assert.equal(await visibility('base'),6)
  const tv=p.locator('#hotspots .loadPin[data-spot="1"]')
  const before=await p.innerText('#runLoad')
  await click(tv);await wait()
  assert.equal(await tv.getAttribute('aria-pressed'),'true')
  assert.notEqual(await p.innerText('#runLoad'),before)
  assert.equal(await tv.getAttribute('data-power'),'80 W')
  for(const name of ['dish','dryer','lamp','oven','lamp','fan']){
   await indoor('add');await p.selectOption('[data-home="kind"]',name)
   await indoor('okAdd')
   assert.ok(await p.locator('[data-room-floor]').count())
   await indoor('done')
  }
  await act('monitor:list')
  assert.equal(await p.locator('.runLoads [data-watts]').count(),12)
  await indoor('focus-tv')
  await snap('max')
  assert.equal(await visibility('max'),12,'Appliances need distinct targets at the default view')
  const y=touch&&height>width?height*.32:height*.42,x=width*.32
  await p.mouse.move(x,y);await p.mouse.down()
  await p.mouse.move(x+width*.29,y+height*.09,{steps:10});await p.mouse.up()
  await snap('rotate');await visibility('rotate')
  await p.mouse.wheel(0,-325);await wait()
  await visibility('zoom')
  await act('recenter');await p.waitForTimeout(1400)
  assert.equal(await visibility('reset'),12)
  await indoor('clock')
  await p.fill('[data-home="from"]','22:00');await p.fill('[data-home="to"]','07:00')
  await click(tv);await wait()
  assert.equal(await p.inputValue('[data-home="to"]'),'07:00')
  await indoor('upper');await snap('upper')
  await indoor('ground');await visibility('return')
  assert.deepEqual(network,[]);assert.deepEqual(errors,[])
 }catch(e){await snap('error');console.error(errors);throw e}finally{await ctx.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:mode==='plan'?['--disable-webgl']:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
 try{for(const dims of sizes)await journey(b,dims)}finally{await b.close()}
})().catch(err=>{console.error(err);process.exit(1)})