// Run from the project root against the bundled offline build.
const {chromium}=require('playwright'),assert=require('node:assert/strict')
const path=require('node:path'),fs=require('node:fs'),{pathToFileURL}=require('node:url')
const dir='research/spielhaus-20261225/'
const html=path.resolve('web-trial-20261225',process.env.SOLAR_HTML||'candidate.html')
const args=process.argv.slice(2)
async function test(browser,mode){
 const mobile=mode.includes('mobile'),plan=mode.includes('plan')
 const viewport=mobile?{width:390,height:844}:mode.includes('laptop')?{width:1280,height:720}:{width:1440,height:900}
 const context=await browser.newContext({viewport,isMobile:mobile,hasTouch:mobile,offline:true})
 const p=await context.newPage(),errors=[],network=[]
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.message,err.stack?.slice(0,340))})
 p.on('request',req=>{if(/^https?:/.test(req.url()))network.push(req.url().slice(0,65))})
 const shot=async n=>{await p.waitForTimeout(740);await p.screenshot({path:dir+mode+'-'+n+'.jpg',quality:92});console.log(mode,n)}
 const click=async selector=>{const el=p.locator(selector).first();await (mobile?el.tap():el.click())}
 const act=k=>click('[data-do="'+k+'"]'),room=k=>act('room:'+k),monitor=k=>act('monitor:'+k)
 const select=(key,v)=>p.selectOption('[data-home="'+key+'"]',v)
 const text=q=>p.innerText(q)
 p.setDefaultTimeout(7500)
 try{
  await p.goto(pathToFileURL(html).href+(plan?'#plan':''))
  await act('free')
  await act('house:family')
  const slider=p.locator('[data-param="budget"]')
  await slider.press('Home');assert.equal(await slider.inputValue(),'0')
  await slider.press('End');assert.equal(await slider.inputValue(),'50000')
  await act('demo')
  await monitor('start');await monitor('play');await monitor('inside')
  await shot('innen')
  const before=await text('#runLoad')
  await room('switch')
  assert.notEqual(await text('#runLoad'),before)
  await room('clock')
  await p.fill('[data-home="from"]','22:00');await p.fill('[data-home="to"]','07:00')
  assert.match(await text('#roomLoad'),/Über Nacht/)
  await shot('clock')
  await room('add');await select('kind','dish');await room('okAdd')
  await shot('move')
  const map=p.locator('[data-room-floor]')
  const r=await map.boundingBox()
  assert.ok(r.width>100&&r.height>74&&r.y+r.height<viewport.height,JSON.stringify(r))
  assert.ok((await map.locator('rect').count())>7)
  const circle=map.locator('circle')
  const old=await circle.getAttribute('cx')
  // Put the dish washer on a clear patch to the left of the partition.
  const point=await map.evaluate(el=>{
    const v=el.createSVGPoint();v.x=280;v.y=247
    const px=v.matrixTransform(el.getScreenCTM())
    return {x:px.x,y:px.y}
  })
  if(mobile)await p.touchscreen.tap(point.x,point.y);else await p.mouse.click(point.x,point.y)
  assert.notEqual(await circle.getAttribute('cx'),old,'Floor tap did not change placement')
  await shot('drop')
  await room('right');await room('turn');await room('lift');await room('done')
  assert.match(await text('[data-home="focus"]'),/Geschirrspüler/)
  await room('switch');await shot('oben')
  await room('add');await select('kind','green');await room('okAdd');await room('done')
  assert.equal(await p.locator('[data-do="room:clock"]').count(),0)
  await room('remove');await room('delete');await room('ground')
  await monitor('list');await shot('list')
  assert.equal(await p.getAttribute('[data-do="appliance:dish1"]','aria-pressed'),'true')
  await room('focus-tv')
  assert.equal(await p.inputValue('[data-home="to"]'),'07:00')
  for(const speed of [180,600]){
   await p.selectOption('[data-run="speed"]',String(speed));const t=await text('#runTime')
   await monitor('play');await p.waitForTimeout(1550);await monitor('play')
   assert.notEqual(await text('#runTime'),t)
  }
  await shot('fast')
  await monitor('outside')
  assert.equal(await p.locator('.roomEditor').count(),0)
  assert.deepEqual(network,[]);assert.deepEqual(errors,[])
  const out={mode,errors,network,viewport,clock:await text('#runTime'),used:await text('#runUsed')}
  fs.writeFileSync(dir+mode+'.json',JSON.stringify(out,null,2))
  console.log(out)
 }catch(e){console.error((await text('body')).slice(-450));await shot('error');throw e}
 finally{await context.close()}
}
;(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
 try{for(const t of args.length?args:['desktop','mobile','desktop-plan','mobile-plan'])await test(browser,t)}
 finally{await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)})