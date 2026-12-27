// Real pointer and touch controls in a fresh offline browser profile.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const path=require('node:path'),fs=require('node:fs'),{pathToFileURL}=require('node:url')
const out='research/neustart/web/'
fs.mkdirSync(out,{recursive:true})
async function check(browser,mobile){
 const context=await browser.newContext({viewport:mobile?{width:390,height:844}:{width:1440,height:900},isMobile:mobile,hasTouch:mobile})
 const p=await context.newPage(),errors=[]
 const base=out+(mobile?'mobile':'desktop')+'-'
 const click=async selector=>mobile?p.locator(selector).first().tap():p.locator(selector).first().click()
 const act=name=>click('[data-do="'+name+'"]')
 const shot=async label=>{await p.waitForTimeout(300);await p.screenshot({path:base+label+'.jpg',quality:92});console.log(base+label)}
 const phase=name=>p.waitForSelector('body[data-phase="'+name+'"]',{state:'attached'})
 const data=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']))
 p.on('pageerror',err=>{errors.push(err.message);console.error(err.message,err.stack?.slice(0,320))})
 try{
  await p.goto(pathToFileURL(path.resolve(process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html')).href)
  await p.waitForSelector('.landing')
  assert.equal(await p.title(),'Mini Power Solaranlage Simulator 2027')
  await p.evaluate(()=>{localStorage['mp.solarwerk.europa.v1']=JSON.stringify({
   profile:{version:1,wallet:310,trophies:[],owned:[],fixed:[],completed:7,records:{park:{score:98}},park:{rows:8}},
   ongoing:{free:{plan:{id:'park'},rows:8}},muted:true
  })})
  await p.reload();await act('career');await shot('jobs')
  assert.equal(await p.locator('.jobs button').count(),6)
  assert.equal(await p.locator('[data-do="job:park"]').count(),0)
  await act('home');await act('free')
  const active=['fence','balcony','wall','garden','flat','pitch']
  const sites={'apartment':['balcony'],'bungalow':['flat'],'duplex':active,'family':active}
  const selector='[data-param="id"]'
  assert.equal(await p.locator('[data-do="resume:free"]').count(),0)
  assert.equal(await p.locator('.houseMenu button').count(),4)
  for(const [house,allowed] of Object.entries(sites)){
   await act('house:'+house)
   assert.deepEqual(await p.locator(selector+' option').evaluateAll(nodes=>nodes.map(el=>el.value)),allowed)
   assert.equal(await p.locator(selector).isDisabled(),allowed.length===1)
   if(allowed.length===1)await shot(house)
  }
  await p.selectOption(selector,'pitch')
  const slider=p.locator('[data-param="budget"]')
  assert.equal(await slider.inputValue(),'50000')
  await slider.press('Home');assert.equal(await slider.inputValue(),'0')
  await slider.press('End');assert.equal(await slider.inputValue(),'50000')
  const dial=p.locator('[data-compass]'),r=await dial.locator('svg').boundingBox()
  const cx=r.x+r.width/2,cy=r.y+r.height/2,rad=.35*r.width
  if(mobile){
   const client=await context.newCDPSession(p)
   const touch=(type,x,y)=>client.send('Input.dispatchTouchEvent',{type,touchPoints:x?[{x,y,id:2}]:[]})
   await touch('touchStart',cx,cy+rad);await touch('touchMove',cx+rad,cy);await touch('touchEnd')
  }else{
   await p.mouse.move(cx,cy+rad);await p.mouse.down();await p.mouse.move(cx+rad,cy,{steps:5});await p.mouse.up()
  }
  const az=Number(await p.inputValue('[data-param="azimuth"]'))
  assert.ok(Math.abs(az+90)<=2,'Ost '+az)
  await shot('compass')
  await act('specs');await act('launch');await phase('layout')
  const save=await data()
  assert.equal(save.profile.records.park.score,98);assert.equal(save.profile.park.rows,8)
  assert.equal(save.retired.free.rows,8);assert.equal(save.ongoing.free.plan.azimuth,az)
  await act('home');await act('demo');await act('monitor:start');await phase('operation')
  await act('monitor:play');await act('monitor:inside')
  const pins=p.locator('.loadPin')
  assert.equal(await pins.count(),6)
  const before=await p.innerText('#runLoad')
  await click('[data-spot="1"]')
  assert.notEqual(await p.innerText('#runLoad'),before)
  await shot('room')
  assert.ok(await pins.evaluateAll(els=>{
   const rects=els.map(el=>el.getBoundingClientRect())
   return rects.every((a,k)=>a.width>0&&a.left>=0&&a.right<=innerWidth&&rects.slice(k+1).every(b=>a.left>=b.right||a.right<=b.left||a.bottom<=b.top||a.top>=b.bottom))
  }))
  await act('monitor:list')
  assert.equal(await p.getAttribute('[data-do="appliance:tv"]','aria-pressed'),'true')
  await act('appliance:pc')
  assert.equal(await p.getAttribute('[data-do="appliance:pc"]','aria-pressed'),'true')
  await shot('switches')
  await act('appliance:pc');await act('appliance:tv')
  await act('monitor:outside')
  await p.selectOption('[data-run="speed"]','10080');await act('monitor:play')
  await p.waitForSelector('.runAlarm',{timeout:60000})
  await p.selectOption('[data-run="speed"]','90')
  assert.match(await p.innerText('.runAlarm'),/WLAN/);await shot('wifi')
  await act('monitor:phone');await act('monitor:event-check')
  assert.ok(await p.locator('.servicePhone').isVisible())
  const clock=await p.innerText('#runTime')
  await p.waitForFunction(t=>document.querySelector('#runTime')?.innerText!==t,clock)
  await act('service:wifi')
  await act('monitor:event-outage')
  await p.waitForSelector('#runTimeLeft',{timeout:60000})
  assert.match(await p.innerText('.runNotice'),/Manueller Netzausfall/)
  assert.match(await p.innerText('#runTimeLeft'),/h \d+ min/)
  const used=await p.innerText('#runUsed')
  assert.notEqual(used,'0,00 kWh')
  await shot('outage');await act('monitor:list');await act('appliance:kettle')
  assert.match(await p.innerText('#runTimeLeft'),/Last zu hoch/)
  await act('appliance:kettle');await act('monitor:outside')
  await act('monitor:event-check');await shot('service')
  await act('service:outage');await act('monitor:play')
  assert.equal(await p.locator('.runAlarm').count(),0)
  await shot('resolved')
  assert.match(await p.innerText('.servicePhone'),/Behoben\s*2/)
  await act('monitor:closePhone')
  assert.match(await p.innerText('.dock.run'),/Schätzung ab Start · Keine Messdaten/)
  await p.selectOption('[data-run="speed"]','10080');await act('monitor:play')
  await p.waitForFunction(()=>document.querySelector('#message')?.textContent.includes('Hagel vorbei'),null,{timeout:60000})
  await shot('hail')
  await p.waitForFunction(()=>document.querySelector('#message')?.textContent.includes('Schnee geschmolzen'),null,{timeout:60000})
  await act('monitor:play')
  await shot('thaw')
  await act('monitor:phone')
  await p.locator('.runEvents summary').click()
  assert.match(await p.innerText('.servicePhone'),/Tag 206/)
  assert.match(await p.innerText('.servicePhone'),/Tag 149/)
  await shot('weather-log')
  await act('monitor:closePhone');await act('monitor:exit');await p.waitForSelector('.landing')
  assert.deepEqual(errors,[])
  fs.writeFileSync(base+'check.json',JSON.stringify({mobile,az,sites,retained:save.retired.free,used,faultDays:[43,90],weatherDays:[149,206],resolved:2,errors},null,2))
 }catch(error){console.error((await p.locator('body').innerText()).slice(-800));await shot('failure');throw error}
 finally{await context.close()}
}
;(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
 try{for(const mobile of [false,true])if(!process.argv[2]||process.argv[2]===(mobile?'mobile':'desktop'))await check(browser,mobile)}
 finally{await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)})
