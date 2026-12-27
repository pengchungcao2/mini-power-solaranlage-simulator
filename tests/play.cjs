const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=process.argv.includes('mobile'),p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1240,height:800},isMobile:narrow,hasTouch:narrow})
const more = process.argv.includes('sites')
let siteId
async function remainingSites(){
 for(const id of ['balcony','garden','flat','park']){
  siteId=id
  await click('free')
  await p.selectOption('[data-param=id]',id)
  await p.selectOption('[data-param=count]','1')
  if(id==='balcony')await p.selectOption('[data-param=tilt]','90')
  await click('launch');await phase('layout')
  if(id!=='balcony'){
   await p.locator('[data-pos=yaw]').fill('37');await p.locator('[data-pos=yaw]').press('Tab')
   assert.equal((await state()).plan.layout[0].yaw,37)
  }
  await p.locator('[data-pos=u]').fill('8.7');await p.locator('[data-pos=u]').press('Tab')
  assert.equal((await state()).plan.layout[0].u,.087)
  await click('confirmPlan');await click('safe')
  if(id==='flat'){await click('spot:2');for(let i=0;i<8;i++)await click('up')}
  await phase('slot');await click('spot:1')
  await click(id==='balcony'?'mount:Balkonhaken':'mount:Ballastträger')
  used.fix=false
  if(id==='balcony')await hardware();else await prepare()
  await phase('lift');await hold();await phase('align')
  await click('snap');await click('align');if(id!=='balcony')await hardware();await phase('device')
  await click('dev:hms');await click('spot:1')
  await click('spot:1');await click('spot:2');await click('commitCable')
  await click('spot:AC');await click('spot:✓');await phase('summary')
  assert.ok((await state()).result.ok);await shot('result')
  if(id==='park'){
   await click('park');await click('month');await shot('month')
   assert.ok((await state()).sandbox.park.income>0)
  }
  await click('home')
 }
 assert.deepEqual(errors,[]);console.log('SITES SUCCESS')
}

let errors=[]
p.setDefaultTimeout(13000)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
p.on('console',e=>{if(e.type()==='error')console.log(e.text().slice(0,170))})
const sel=a=>'button[data-do="'+a+'"]'
const click=async a=>{if(narrow)await p.locator(sel(a)).first().tap();else await p.locator(sel(a)).first().click()}
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const shot=async n=>{await p.waitForTimeout(520);await p.screenshot({path:'research/qa2026/'+(more?siteId+'-':narrow?'m-':roof?'pitch-':'career-')+n+'.jpg',quality:90});console.log(n,await p.locator('body').getAttribute('data-phase'))}
const val=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']))
const state=async()=> (await val()).ongoing[roof||narrow||more?'free':'career']
const cur=async()=>await p.getAttribute('body','data-phase')
const hold=async()=>{const old=await p.locator(sel('hold')).elementHandle();await click('hold');await p.waitForFunction(b=>!b.isConnected,old,{timeout:15000})}
const used={}
let counts={end:0,mid:0}
async function prepare(){
 await phase('install')
 let seen=[],count=0
 while(await cur()==='install'){
  const name=await p.locator('.dock h2').innerText()
  const key=name.split(' ')[0]
  if(!seen.includes(key)){
   seen.push(key);await shot('near-'+key)
   if(['Dachhaken','Ballast','Profile','Leitungen','Schienen','Träger'].includes(key)){
    await click('detail');await shot('place-'+key);await click('detail')
   }
  }
  if(!count){
   await p.locator('[data-spot="1"]').click()
   await p.waitForFunction(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']).ongoing.free.prep.step===1)
   if(roof){await click('home');await p.reload();await p.waitForSelector('.landing');await click('free');await click('resume:free')
    assert.equal((await state()).prep.step,1)}
  }else if(await p.locator(sel('assist')).count()){
   await click('assist')
   await p.waitForFunction(n=>document.body.dataset.phase!=='install'||document.querySelector('.dock h2').innerText!==n,name)
  }else await hold()
  assert.ok(++count<60)
 }
 assert.deepEqual(seen,roof?['Dachhaken','Schienen','Profile','Leitungen']:['Träger','Ballast'])
 if(roof){assert.deepEqual((await state()).railReady,[true,true,true,true]);await shot('rails')}
}
async function hardware(){
 let part=await cur()
 if(!used[part])await shot(part)
 while((await cur())===part){
  if(await p.locator(sel('defer')).count()){await click('defer');break}
  const choice=p.locator('.many button:not([disabled])').first()
  let act=await choice.getAttribute('data-do')
  await click(act)
  if(await p.locator(sel('choose:end')).count()){
    let correct=(await p.locator('.dock').innerText()).includes('Zwei Rahmen')?'mid':'end'
    if(!used[correct]){
     if(!counts.end&&!counts.mid){await click('choose:'+(correct==='end'?'mid':'end'));assert.equal((await state()).miss.fix,1);assert.equal(await p.locator(sel('hold')).count(),0)}
     await click('choose:'+correct);await shot(correct);used[correct]=true
    }else await click('choose:'+correct)
    counts[correct]++
  }
  if(!used[part]&&!roof)await shot(part+'-detail')
  used[part]=true
  await hold()
  if(!more&&!roof&&!narrow&&!used.save&&act==='spot:2'){
    used.save=true;await click('home');await p.reload();await click('career');await click('resume:career')
    assert.deepEqual((await state()).fixed,[0,1])
  }
 }
}
try{
await p.goto(pathToFileURL(path.resolve(process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html')).href)
await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)
if(more)return await remainingSites()
await shot('start')
if(narrow||roof){
 await click('free')
 if(narrow){
  await p.selectOption('[data-param=id]','wall');await p.selectOption('[data-param=count]','1');await p.selectOption('[data-param=tilt]','60');await p.selectOption('[data-param=city]','berlin')
 }
 await click('launch');await phase('layout');await shot('layout')
 if(narrow){await p.selectOption('[data-ui=piece]','aiko');await click('shift:3');assert.equal((await state()).plan.layout[0].u,.05)}
 if(roof){
  assert.match(await p.innerText('#layoutMsg'),/4 Endklemmen.*6 Mittelklemmen/)
  await click('shift:3');assert.equal(await p.isDisabled(sel('confirmPlan')),true)
  await click('undo');await click('minus');assert.equal((await state()).plan.count,3)
  await click('plus');assert.equal((await state()).plan.count,4)
  await click('undo');await click('undo')
  assert.match(await p.innerText('#layoutMsg'),/4 Endklemmen.*6 Mittelklemmen/)
 }
 await click('confirmPlan');await click('safe');await click('spot:2');await click('up');await shot('ladder');for(let i=1;i<8;i++)await click('up')
}else{
 await click('career');await click('job:fence');await click('launch');await click('safe')
}
for(const j of (roof?[2,1,4,3]:[1])){
 await phase('slot');if(!used.slot){await shot('slot');used.slot=true}
 await click('spot:'+j);if(!roof&&!narrow)await click('panel:flex')
 await click(narrow?'mount:Wanddreiecke':roof?'mount:Dachhaken':'mount:Bänder')
 if(roof&&j===2)await prepare()
 if(narrow)await hardware()
 if(!used.lift){await shot('lift');used.lift=true}
 await hold();await phase('align')
 if(narrow||roof)await click('snap')
 else{for(let i=0;i<6;i++)await p.keyboard.press('ArrowLeft');for(let i=0;i<3;i++)await p.keyboard.press('ArrowUp')}
 await click('align');await hardware()
 if(narrow)await hardware()
 console.log('installed',j,counts,(await state()).built)
}
if(roof)assert.deepEqual(counts,{end:4,mid:6})
await shot('device')
await click(roof||narrow?'dev:solix':'dev:hms')
if(roof||narrow){
 await click('custom');await click('dshift:0');await shot('free-location');await click('useXY')
 const connect=async(i,k)=>{await click('spot:'+i);await click('spot:'+k);await phase('route');await p.locator('input[data-ui=route]').fill(String(i-2));if(!used.line){
 await shot('route');await click('viewLine');await shot('floor')
 const mark=async(x,y)=>{if(narrow)await p.touchscreen.tap(x,y);else await p.mouse.click(x,y)}
 for(let i=0;i<3;i++)await mark(narrow?139+i*44:702+i*75,narrow?265+i*21:355+i*41)
 assert.equal((await state()).routeBends.length,3)
 await click('undoBend');assert.equal((await state()).routeBends.length,2)
 await shot('bends');await click('viewLine');used.line=true
 }await click('commitCable')}
 await connect(1,4);await click('disconnect:0');await connect(1,4);assert.equal((await state()).bends[0].length,2)
 if(roof){for(let j of [3,4,2])await connect(j,5-j);assert.deepEqual((await state()).cables,[4,3,2,1]);assert.deepEqual((await state()).tracks,[-1,0,1,2])}
}else{await click('spot:1');await click('spot:1');await click('spot:1')}
await shot('wire');await click('spot:AC')
await click('spot:✓');await phase('summary');await shot('score')
const doneProj=await state()
await click('day');await phase('day')
await shot('playback')
assert.equal(await p.locator('.powerPin:visible').count(),doneProj.plan.count)
const real=await p.locator('.powerPin strong').allTextContents()
assert.deepEqual(real,await p.locator('.sunrows b').allTextContents())
assert.ok(real.every(s=>parseInt(s)>0))
await p.locator('#sunseek').fill('0');assert.ok((await p.locator('.powerPin strong').allTextContents()).every(x=>x==='0 W'))
await click('solar:tab');await p.locator('#sunseek').fill('780');await shot('compare')
assert.notEqual(await p.innerText('#duel0'),await p.innerText('#duel1'))
if(roof){
 await click('home');await p.reload();await p.waitForSelector('.landing');await click('free');await click('resume:free')
 await phase('day');assert.equal(await p.innerText('#sunclock'),'13:00')
 assert.equal(await p.locator('.sunpair').count(),1)
}
await click('summary');await phase('summary')
assert.deepEqual((await state()).result,doneProj.result)
if(!narrow&&!roof){
 let q=(await val()).profile;assert.ok(q.wallet>=38);assert.equal(q.completed,1)
 await click('shop');await click('buy:laser');assert.equal((await val()).profile.wallet,q.wallet-38);await click('close')
}
await click('report');await shot('report');await click('app');await shot('app')
for(let name of ['offline','trip','heat','shadow']){
 await p.locator('.sp-nav [data-value=alerts]').click();await p.locator('[data-do=drill][data-value='+name+']').click();await click('start')
 await click('spot:!');if(name==='shadow')await shot('issue');await click('resolve')
}
await click('close');await phase('summary')
if(roof||narrow){
 const prev=await state()
 await click('modify');await click('editWires');await click('rewire');await click('custom')
 await click('dshift:3');await click('useXY')
 const next=await state()
 assert.deepEqual(next.cables,prev.cables)
 assert.deepEqual(next.bends,prev.bends)
 assert.notEqual(next.custom.x,prev.custom.x)
 await click('spot:AC');await click('spot:✓');await phase('summary')
 assert.equal((await state()).result.score,prev.result.score)
}
if(!narrow&&!roof)assert.equal((await val()).profile.fixed.length,4)
else assert.deepEqual((await val()).profile.records,{})
assert.deepEqual(errors,[]);console.log('SUCCESS')
}catch(e){console.log(e.message,e.stack.slice(0,480));await shot('error');process.exitCode=1}finally{await b.close()}})()