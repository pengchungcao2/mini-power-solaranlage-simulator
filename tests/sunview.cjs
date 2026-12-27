const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
 const errors=[]
 const mobile=process.argv.includes('mobile')
 const p=await b.newPage({viewport:mobile?{width:390,height:844}:{width:1400,height:890},isMobile:mobile,hasTouch:mobile})
 p.setDefaultTimeout(15000)
 p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
 p.on('console',e=>{if(e.type()==='error'){errors.push(e.text().slice(0,350));console.log(errors.at(-1))}})
 const click=async a=>p.locator('[data-do="'+a+'"]').first()[mobile?'tap':'click']()
 const shot=async n=>{await p.waitForTimeout(330);await p.screenshot({path:'research/qa2026/'+(mobile?'mobile-':'')+'day-'+n+'.jpg',quality:92})}
 const fields=async()=>p.locator('.powerPin strong').allTextContents()
 const read=id=>p.locator('#'+id).innerText()
 const seek=async v=>p.locator('#sunseek').fill(String(v))
 const controls=async open=>{
  if(mobile&&await p.locator('.sunform').isVisible()!==open)await click('solar:settings')
 }
 const choose=async(k,v)=>{
  if(['weather','month'].includes(k))await controls(true)
  else if(['a','b','ref'].includes(k))await controls(false)
  await p.selectOption('[data-sun='+k+']',v)
 }
 async function checkLayout(){
  const stats=await p.evaluate(()=>{
   const root=document.querySelector('.sunpanel'),r=root.getBoundingClientRect()
   const pins=[...document.querySelectorAll('.powerPin')].map(e=>e.getBoundingClientRect())
   const clash=(p,q)=>!(p.left>=q.right||p.right<=q.left||p.top>=q.bottom||p.bottom<=q.top)
   return {wide:root.scrollWidth>root.clientWidth+1,visible:pins.every((a,k)=>a.width&&a.left>=0&&a.right<=innerWidth&&!clash(a,r)&&pins.slice(k+1).every(p=>!clash(a,p))),r:[r.width,r.height],positions:pins.map(a=>[a.left,a.top,a.width].map(Math.round))}
  })
  console.log(stats)
  assert.ok(!stats.wide&&stats.visible)
 }
 try{
  await p.goto(pathToFileURL(path.resolve('Solarwerk-Europa.html')).href)
  await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)
  await shot('menu');await click('demo');await shot('noon')
  console.log(await fields(),await read('sunclock'),await read('sunac'))
  await checkLayout()
  const noon=await fields()
  const initial=p.viewportSize();await p.setViewportSize({...initial,width:initial.width+1});await p.waitForTimeout(140);assert.deepEqual(await fields(),noon);await p.setViewportSize(initial)
  assert.equal(noon.length,4)
  assert.ok(parseInt(noon[0])<parseInt(noon[1]))
  await choose('weather','cloudy');assert.ok(parseInt((await fields())[1])<parseInt(noon[1]));await choose('weather','clear');await controls(false);await seek(780);await shot('clear')
  assert.ok(parseInt(await read('suncut'))>0)
  await click('solar:tab');await shot('comparison')
  assert.notEqual(await read('duel0'),await read('duel1'))
  await choose('a','joly');assert.equal(await p.inputValue('[data-sun=b]'),'aiko')
  await choose('a','ulica');await choose('ref','2')
  await choose('month','11');await seek(970);await shot('winter')
  await choose('month','5');await click('solar:tab');await controls(true)
  await click('solar:range3');await seek(160);await shot('evening')
  await seek(360);await shot('night')
  assert.equal(await read('sunclock'),'00:00')
  assert.ok((await fields()).every(x=>x==='0 W'))
  await choose('rate','90');await click('solar:play')
  await p.waitForFunction(()=>+document.getElementById('sunseek').value>400)
  await click('solar:play')
  await seek(807);await shot('morning')
  assert.ok((await fields()).every(x=>parseInt(x)>0))
  await controls(true);await p.locator('[data-sun=from]').fill('17:52')
  await p.locator('[data-sun=to]').fill('05:38')
  assert.equal(await p.getAttribute('#sunseek','max'),'706')
  await click('home')
  assert.equal(await p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']||'{}').ongoing?.free??null),null)
  await shot('return');assert.deepEqual(errors,[])
  console.log('DAY SUCCESS')
 }catch(e){console.log(e.message,e.stack.slice(0,500));await shot('error');process.exitCode=1}
 finally{await b.close()}
})()