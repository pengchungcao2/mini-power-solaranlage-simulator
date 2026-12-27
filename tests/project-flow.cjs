const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=process.argv.includes('mobile'),p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1440,height:900},isMobile:narrow,hasTouch:narrow})
let errors=[],log=[],mode=process.argv.includes('career')?'career':'free'
const siteId=process.argv[2]||'pitch',q=process.argv.slice(2).join('-'),base='research/neustart/web/'+q+'-',fmt=process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html'
require('node:fs').mkdirSync(path.dirname(base),{recursive:true})
const large=process.argv.includes('large'),indoor=process.argv.includes('indoor')
p.setDefaultTimeout(30000)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,210))})
const sel=a=>'button[data-do="'+a+'"]'
const click=async a=>{log.push(a);const r=p.locator(sel(a)).first();if(narrow)await r.tap();else await r.click()}
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const shot=async n=>{await p.waitForTimeout(540);await p.screenshot({path:base+n+'.jpg',quality:92});console.log(n)}
const val=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']))
const state=async()=> (await val()).ongoing[mode]
const cur=async()=>await p.getAttribute('body','data-phase')
const hold=async()=>{const old=await p.locator(sel('hold')).elementHandle();await click('hold');await p.waitForFunction(b=>!b.isConnected,old,{timeout:15000})}
const used={}
let counts={end:0,mid:0}
const restore=async()=>{await click('home');await p.reload();await click(mode);await click('resume:'+mode)}
async function prepare(){
 let cnt=0
 while(await cur()==='install'){
  const name=await p.locator('.dock h2').innerText()
  if(!used[name]){await shot('prep-'+cnt);used[name]=true}
  if(await p.locator(sel('assist')).count()){
    await click('assist')
    await p.waitForFunction(n=>document.body.dataset.phase!=='install'||document.querySelector('.dock h2').innerText!==n,name)
  }else await hold()
  assert.ok(++cnt<60)
 }
}
async function hardware(){
 let part=await cur()
 if(!used[part])await shot(part)
 while((await cur())===part){
  if(await p.locator(sel('defer')).count()){await click('defer');break}
  if((large||mode==='career'||indoor)&&await p.locator(sel('assist')).count()){
   await click('assist');assert.notEqual(await cur(),part);break
  }
  const choice=p.locator('.many button:not([disabled])').first()
  let act=await choice.getAttribute('data-do')
  await click(act)
  if(await p.locator(sel('choose:end')).count()){
    let correct=(await p.locator('.dock').innerText()).includes('Zwei Rahmen')?'mid':'end'
    if(!used[correct]){

     await click('choose:'+correct);await shot(correct);used[correct]=true
    }else await click('choose:'+correct)
    counts[correct]++
  }
  if(!used[part]&&!roof)await shot(part+'-detail')
  used[part]=true
  await hold()
 }
}
try {
 await p.goto(pathToFileURL(path.resolve(fmt)).href)
 await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)
 await shot('menu');await click(mode)
 if(mode==='career')await click('job:'+siteId)
 else{
  assert.equal(await p.locator('.houseMenu button').count(),4)
  await click('house:'+({pitch:'family',garden:'duplex',balcony:'apartment',flat:'bungalow'}[siteId]||'family'))
  if(await p.inputValue('[data-param=id]')!==siteId)await p.selectOption('[data-param=id]',siteId)
  await p.fill('[data-param=budget]',large?'50000':'9100')
  await p.selectOption('[data-param=azimuth]','-45')
 }
 await shot('house');if(roof){await click('street');await shot('empty');await click('street');await click('streetView');await shot('street')}
 await click('specs');const n=large?40:roof?2:1
 await p.selectOption('[data-param=count]',String(n))
 await click('launch');await phase('layout');await shot('layout')
 let a=await state()
 assert.equal(a.plan.budget,mode==='free'&&!large?9100:50000)
 assert.equal(a.plan.street,true)
 await click('confirmPlan');await phase('device');await shot('devices')
 const model=large?'hit20':roof?'solix4':siteId==='flat'?'hms4':'hms'
 await click('dev:'+model)
 if(indoor){
  const level=siteId==='balcony'?2:siteId==='flat'?0:1
  await click('inside:floor'+level);await phase('deviceXY');await shot('inside')
  const c=(await state()).custom
  assert.equal(c.face,'floor'+level)
  assert.ok(c.y>2.7*level&&c.z<0)
  await click('dshift:3')
  assert.ok((await state()).custom.x>c.x)
  await click('useXY')
 }
 else if(roof&&!large){await click('custom');await click('useXY')}
 else await click('spot:1')
 await phase('wire');await click('autoPlan');await phase('wirePlan')
 await shot('wires');await click('applyPlan');await phase('wire')
 await click('spot:AC');await phase('order');await shot('order')
 const estimate=p.locator('[data-economics=plan]')
 await estimate.locator('[data-eco=annual]').waitFor()
 assert.match(await estimate.locator('[data-eco=annual]').innerText(),/\d,\d{2}\s*€/)
 assert.equal(await estimate.locator('[data-eco=cost]').textContent(),new Intl.NumberFormat('de-DE',{style:'currency',currency:'EUR'}).format((await state()).offer.cents/100))
 assert.equal(await p.locator(sel('pay')).isDisabled(),true)
 await click('backToWires');await click('spot:AC')
 await p.locator('[data-order=accept]').check();await click('pay');await phase('dispatch')
 await shot('dispatch')
 a=await state();const receipt=a.receipt
 assert.equal(a.arrival,0)
 assert.equal(await p.locator('#arrivalBar').count(),0)
 await click('readDispatch');await phase('delivery')
 assert.equal(receipt.start-receipt.left,receipt.cents);assert.equal(receipt.start,mode==='free'&&!large?910000:5000000)
 assert.equal(receipt.model,model);assert.equal(a.built.every(x=>!x),true)
 await shot('truck')
 if(!large&&(roof||narrow)){
   await click('freeze');await click('freeze');await click('rate')
   await p.waitForFunction(()=>parseFloat(document.getElementById('arrivalBar')?.style.width)>=38,{},{timeout:20000})
   await shot('liftgate');await p.waitForFunction(()=>parseFloat(document.getElementById('arrivalBar')?.style.width)>=71,{},{timeout:20000})
   await shot('portage')
 }else await click('arrived')
 await p.waitForSelector(sel('unbox'),{timeout:30000})
 await shot('warehouse')
 for(let j=1;j<=4;j++){
  await click('unbox')
  if(j===2){await restore();await phase('delivery')}
  await p.waitForSelector(sel(j===4?'secure':'unbox')+':enabled')
  assert.equal((await state()).opening,j)
 }
 assert.deepEqual((await state()).receipt,receipt)
 await shot('unpacked');await click('secure');await click('safe')
 if(['flat','pitch','wall'].includes(siteId)){
  await phase('access');await shot('ladder-rack')
  const rack=p.locator('[data-spot="Leiter"]')
  assert.ok(await rack.isVisible())
  assert.equal(await p.locator(sel('up')).count(),0)
  if(narrow)await click('hold');else await rack.click()
  await phase('ladder');assert.equal((await state()).ladder,1)
  await shot('ladder-carry')
  if(roof&&!large&&!narrow){
   // Cancelling a move must not advance, lose or place the carried ladder.
   await p.keyboard.press('w')
   await p.waitForFunction(()=>{
    if(!(parseFloat(document.querySelector('#progress')?.style.width)>5))return false
    window.dispatchEvent(new Event('blur'))
    return true
   })
   assert.equal(await p.locator('#progress').evaluate(e=>e.style.width),'0%')
   assert.equal((await state()).ladder,1)
   await restore();await phase('ladder')
   assert.equal((await state()).ladder,1)
   assert.ok(await p.locator(sel('spot:2')).isVisible())
  }
  if(narrow)await click('spot:2');else await p.keyboard.press('w')
  await p.waitForSelector(sel('hold'))
  assert.equal((await state()).ladder,2);await shot('ladder-ghost')
  if(narrow)await click('hold');else await p.keyboard.press('e')
  await p.waitForSelector(sel('ascend'))
  assert.equal((await state()).ladder,3)
  await shot('ladder-placed');await click('ascend');await phase('climb')
  await p.keyboard.press('w');assert.equal((await state()).step,1)
  await p.keyboard.press('s');assert.equal((await state()).step,0)
  await shot('ladder-climb')
  for(let i=0;i<8;i++)await click('up')
  assert.equal((await state()).step,8)
 }
 const mount={fence:'Bänder',pitch:'Dachhaken',wall:'Wanddreiecke',balcony:'Balkonhaken',flat:'Ballastträger',park:'Ballastträger',garden:'Ballastträger'}
 for(let j=1;j<=n;j++){
  if(large&&j===2){await click('finishArray');break}
  await phase('slot');await click('spot:'+j)
  if(await cur()==='rack')await click('mount:'+mount[siteId])
  await prepare()
  if(['wallAnchor','fix','brace'].includes(await cur()))await hardware()
  await phase('lift');await hold();await phase('align')
  for(let i=0;i<6;i++)await p.keyboard.press('ArrowLeft');for(let i=0;i<3;i++)await p.keyboard.press('ArrowUp')
  await click('align')
  while(['wallAnchor','fix','brace'].includes(await cur()))await hardware()
 }
 await phase('unitFix');await shot('mount-device');await click('fitDevice')
 await phase('cableBench')
 const benchStep=async i=>{
  assert.equal(await p.getAttribute('.cableStation','data-bench-step'),String(i))
  assert.equal((await state()).bench.phase,i)
  assert.equal(await p.locator(sel('attachLead')).count(),0)
  assert.ok(await p.locator('.cableStation').evaluate(e=>e.scrollWidth<=e.clientWidth+1&&e.getBoundingClientRect().bottom<=innerHeight+1))
 }
 const nextBench=async()=>narrow?click('bench:next'):p.keyboard.press('e')
 await benchStep(0);await shot('bench-tools')
 await click('bench:4');assert.ok(await p.locator(sel('bench:next')).isDisabled())
 await p.keyboard.press('e');await benchStep(0)
 if(narrow)await click('bench:6');else await p.keyboard.press('2')
 await nextBench();await benchStep(1);await shot('bench-cut')
 await nextBench();await benchStep(2);await nextBench();await benchStep(3)
 if(mode==='career'){await restore();await phase('cableBench');await benchStep(3)}
 await shot('bench-crimp')
 if(narrow)await click('hold');else await p.keyboard.press('e')
 await p.waitForSelector('[data-bench-step="4"]');await benchStep(4)
 assert.equal((await state()).bench.strokes,1)
 await nextBench();await benchStep(5);await shot('bench-test')
 await nextBench();await phase('wire')
 const made=await state()
 assert.equal(made.bench.strokes,1)
 assert.equal(made.bench.runs,receipt.cuts.length)
 assert.deepEqual(made.receipt,receipt)
 assert.equal(await p.locator(sel('attachAll')).count(),0)
 const ports=[...new Set(made.plan.design.cables)]
 for(const [j,port] of ports.entries()){
  const before=await state()
  const inputs=made.plan.design.cables.filter(c=>c===port).length
  if(receipt.branchVersion&&inputs>1){
   assert.equal(await p.locator(sel('attachLead')).count(),0)
   assert.equal(await p.locator(sel('spot:'+port)).count(),0)
   assert.match(await p.innerText('.dock.task'),new RegExp('Y-Stecker '+inputs+'→1'))
   if(inputs===3)assert.match(await p.innerText('.dock.task'),/Strom zu hoch.*Nicht nachbauen/)
   if(!j)await shot('y-pair')
   await click('branchLead:'+inputs)
   if(j===0){await restore();await phase('wire')}
   assert.equal((await state()).branchPort,port)
   assert.deepEqual((await state()).cables,before.cables)
   assert.equal((await state()).loosePort,null)
  }else assert.equal(await p.locator('[data-do^="branchLead:"]').count(),0)
  await click('attachLead')
  const loose=await state()
  assert.equal(loose.loosePort,port)
  assert.equal(loose.readyAC,false)
  assert.deepEqual(loose.cables,before.cables)
  assert.equal(await p.locator(sel('spot:AC')).count(),0)
  if(j===0){
   if(mode==='career'){await restore();await phase('wire')}
   const offset=model==='hmsmix'&&port>2?2:4*Math.floor((port-1)/4)
   await p.keyboard.press(String(port-offset===1?2:1))
   assert.deepEqual((await state()).cables,before.cables)
   await shot('device-connector')
  }
  const target=p.locator('#hotspots .pvSocket[data-spot="'+port+'"]')
  await target.waitFor({state:'visible'})
  if(j===0){if(narrow)await target.tap();else await target.click()}
  else await click('spot:'+port)
  await target.waitFor({state:'detached'})
  assert.equal((await state()).loosePort,null)
  assert.equal((await state()).branchPort,null)
  assert.deepEqual((await state()).cables,made.plan.design.cables.map(c=>ports.indexOf(c)<=j?c:null))
 }
 a=await state();assert.equal(a.dev,model);assert.deepEqual(a.cables,a.plan.design.cables);assert.deepEqual(a.built.map(x=>x.model),a.plan.layout.map(x=>x.model))
 await click('spot:AC')
 await p.evaluate(()=>{
  // Rendering a forty-panel scene on a software GPU can take longer
  // than the entire celebration. Capture the transient layer on insertion.
  const observer=new MutationObserver(()=>{
   const layer=document.querySelector('[data-celebration]')
   if(layer){window.victory=layer.innerText;observer.disconnect()}
  })
  observer.observe(document.body,{childList:true})
 })
 await phase('check')
 const source=p.locator('[data-ac-plug]'),socket=p.locator('[data-ac-socket]')
 assert.equal(await p.locator('[data-do="spot:✓"]').count(),0)
 assert.equal((await state()).ac,false)
 assert.equal(await p.getAttribute('[data-ac]','data-ac'),large?'professional':'house')
 await shot('ac')
 if(narrow){await source.tap();await socket.tap()}
 else if(mode==='career'){await source.press('Enter');await socket.press('Enter')}
 else await source.dragTo(socket)
 await p.locator('[data-ac-state="testing"]').waitFor()
 assert.equal((await state()).ac,true)
 await phase('summary')
 assert.match(await p.evaluate(()=>window.victory),/Anlage läuft/i);await shot('score')
 const r=(await state()).result;assert.ok(r.ok)
 await p.locator('[data-celebration]').waitFor({state:'detached'})
 await click('day');await phase('day');await shot('energy')
 await p.locator('#sunseek').fill('780');const real=await p.locator('.powerPin strong').allTextContents()
 assert.equal(real.length,n);assert.deepEqual(real,await p.locator('.sunrows b').allTextContents());assert.ok(real.every(s=>parseInt(s)>0))
 await p.locator('#sunseek').fill('0');assert.ok((await p.locator('.powerPin strong').allTextContents()).every(x=>x==='0 W'))
 await shot('night')
 await click('summary')
 if(indoor){
  await click('monitor:start');await phase('operation')
  await p.selectOption('[data-run=speed]','1440')
  await p.waitForFunction(()=>!document.getElementById('runDate')?.innerText.startsWith('Tag 1 '))
  await click('monitor:play');await click('monitor:list');await click('appliance:pc')
  const saved=(await state()).operation
  assert.ok(saved.days>=1&&saved.paused&&saved.used>0);await shot('monitor')
  await restore();await phase('operation')
  assert.deepEqual((await state()).operation,saved)
  await click('pause');await click('saves');await click('saveSlot:1')
  await p.waitForSelector(sel('loadSlot:1'))
  await click('close');await click('monitor:outside')
  await click('saves');await click('saveSlot:2');await shot('saved-games');await click('close')
  const outside=(await state()).operation
  await click('home');await p.reload()
  await click('saves');await shot('load-game');await click('loadSlot:1');await click('readSlot:1')
  await phase('operation')
  assert.deepEqual((await state()).operation,saved)
  await click('pause');await click('saves');await click('loadSlot:2');await click('readSlot:2')
  await phase('operation')
  assert.deepEqual((await state()).operation,outside)
  const here=p.url(),pages=p.context().pages().length
  await click('labor')
  const lab=p.locator('#solar-lab[open]')
  await lab.locator('.v-image[data-view="installation"]').waitFor()
  const ids=await lab.locator('.v-cell').evaluateAll(nodes=>nodes.map(el=>[...el.querySelectorAll('[data-live-rig]')].map(a=>a.value)))
  assert.deepEqual(ids,[ids[0],ids[0],ids[0]])
  assert.equal(await lab.locator('.lv-error:visible').count(),0)
  await shot('test-in-game')
  await lab.locator('[data-live-view="battery"]').click()
  await lab.locator('.v-image[data-view="battery"]').waitFor()
  await lab.locator('[data-live="finish"]').click()
  assert.equal(await lab.locator('progress').evaluate(e=>e.value),1)
  await shot('test-equipment')
  await p.locator('#solar-lab[open] [data-act="exit"]').click()
  await p.locator('#solar-lab').waitFor({state:'detached'})
  assert.equal(p.url(),here)
  assert.equal(p.context().pages().length,pages)
  assert.deepEqual((await state()).operation,outside)
  assert.deepEqual((await state()).receipt,receipt)
  assert.deepEqual((await state()).cables,made.plan.design.cables)
  assert.deepEqual((await state()).built,made.built)
  assert.ok(outside.ac>0&&Number.isFinite(outside.stored))
  console.log('Restored both manual slots and returned from Testen',outside.days,outside.minute,outside.ac,outside.stored)
  await click('monitor:exit');await phase('summary')
 }
 await click('report');await shot('report');await click('app');await shot('app')
 assert.deepEqual(errors,[])
 const out={mode,siteId,model,budget:receipt.start/100,cart:receipt.cents/100,left:receipt.left/100,restored:true,actions:log.length,n,counts,score:r.score,real,night:0,errors}
 require('node:fs').writeFileSync(base+'result.json',JSON.stringify(out,null,2))
 console.log(out)
}catch(e){console.error(log.slice(-6),await cur(),(await p.locator('body').innerText()).slice(-400));await shot('error');throw e}
finally{await b.close()}
})().catch(err=>{console.error(err);process.exit(1)})
