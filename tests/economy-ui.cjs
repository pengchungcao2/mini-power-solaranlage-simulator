// Offline UI integration test. Isolated browser storage, initialized from
// the same paid model orders as the economics tests. No production saves.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const html=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Labor-Live-Test.html'))
const dir=path.resolve(process.env.SOLAR_EVIDENCE||path.join(__dirname,'../web-trial-20261225/evidence/economics'))
const key='mp.solarwerk.webtrial.20261225.v1'
const nf=new Intl.NumberFormat('de-DE',{style:'currency',currency:'EUR'})
const money=x=>(x>=.005?'+':'')+nf.format(Math.abs(x)<.005?0:x)

async function run(){
 fs.mkdirSync(dir,{recursive:true})
 const {config,defaultPlan,free,assessment}=await import('../src/rules.js')
 const {ensure}=await import('../src/layout.js')
 const {quote,pay}=await import('../src/purchase.js')
 const {newOperation,liveMeter}=await import('../src/operation.js')
 const {enterHome}=await import('../src/room-plan.js')
 const {retrofitOptions,tigoQuote}=await import('../src/retrofit.js')
 const {operationEconomics,comparisonEconomics}=await import('../src/economics.js')
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl']})
 const p=await browser.newPage({viewport:{width:1440,height:900}})
 p.setDefaultTimeout(12000)
 await p.context().setOffline(true)
 const errors=[],network=[],log={}
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
 p.on('request',req=>{if(/^https?:/.test(req.url()))network.push(req.url())})
 const click=a=>p.locator('[data-do="'+a+'"]').first().click()
 const shot=a=>p.screenshot({path:path.join(dir,a+'.jpg'),quality:90})
 const state=()=>p.evaluate(key=>JSON.parse(localStorage.getItem(key)).ongoing.free,key)
 async function start(dev,count,recovered=false,designed=false){
  const plan={...defaultPlan('garden'),count,width:9,depth:6,flow:1,scenery:[],houseType:'duplex',houseHeight:5.95,facade:'klinker'}
  ensure(plan)
  if(designed){
   const {ensureHouseDesign,editHouse}=await import('../src/house-design.js')
   const {roomOf}=await import('../src/room-plan.js')
   const d=ensureHouseDesign(plan),item=d.home.find(a=>a.type==='tv')
   assert.ok(editHouse(d,item.level,{kind:'room',id:roomOf(item,d).id,label:'Lesesalon'}).ok)
   assert.ok(editHouse(d,item.level,{kind:'item',id:item.id,program:true,from:1000,to:1330,watts:126}).ok)
   d.finish={wall:'sage',floor:'walnut',exterior:'sand',frame:'anthracite',roof:'slate'}
  }
  const offer=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
  offer.checked=true
  const receipt=pay({phase:'order',planning:true,plan,offer,dev})
  assert.ok(receipt)
  const g={plan,dev,receipt,phase:'operation',assemblyVersion:3,ac:true,checked:true,tracks:[],bends:[],loc:1,
   miss:{safety:0,fix:0,wire:0},built:plan.layout.map((x,i)=>({model:x.model,shade:dev==='hit10'&&i===2?.58:0})),
   cables:plan.layout.map((_,i)=>dev==='hit10'?1:i+1)}
  g.result={ok:true,...assessment(g)}
  const c=config(g),s=g.operation=newOperation(c)
  s.autoEvents=false
  enterHome(s,plan)
  const meter=liveMeter(c,s,receipt.cents)
  meter.advance(designed?1440*90:1440)
  if(recovered)for(let y=0;y<15&&!s.paybackDay;y++)meter.advance(365*1440)
  s.paused=true
  const fixture={ongoing:{free:g},profile:free(),muted:true}
  // Leave the previous session before seeding. Closing a running game
  // saves its own state on pagehide.
  if(!await p.locator('.landing').count())await p.reload()
  await p.evaluate(([key,fixture])=>localStorage.setItem(key,JSON.stringify(fixture)),[key,fixture])
  await p.reload()
  await click('free')
  await click('resume:free')
  await p.locator('#runNet').waitFor()
  const e=operationEconomics(g)
  assert.equal(await p.textContent('#runNet'),money(e.net))
  assert.equal(await p.textContent('[data-eco=investment]'),nf.format(e.investment))
  if(recovered)assert.equal(await p.textContent('#runPayback'),'Erreicht an Tag '+s.paybackDay)
  else assert.match(await p.textContent('#runPayback'),/Noch ca\./)
  return g
 }
 async function check(kind,label,o){
  const card=p.locator('[data-economics="'+kind+'"]')
  const field=name=>card.locator('[data-eco="'+name+'"]')
  await field('annual').waitFor()
  if(kind!=='appliance'){
   await card.locator('details:not([data-eco-meter]) > summary').click()
   await card.locator('details[data-eco-meter] > summary').click()
   await field('run-after').waitFor()
  }
  await card.scrollIntoViewIfNeeded()
  const width=await card.evaluate(n=>n.scrollWidth-n.clientWidth)
  assert.ok(width<=1,label+' overflows by '+width+'px')
  const text=await card.innerText()
  assert.doesNotMatch(text,/undefined|NaN|Infinity/)
  if(o){
   const {quoteFigures}=await import('../src/lab-upgrade-quote.js')
   const game=await state(),test=quoteFigures(game,o),meter=comparisonEconomics(game,o)
   assert.ok(test&&meter)
   const change=(Math.round(100*meter.after)-Math.round(100*meter.before))/100
   assert.equal(await field('cost').textContent(),nf.format(meter.cost))
   assert.equal(await field('annual').textContent(),money(test.delta))
   assert.equal(await field('before').textContent(),nf.format(test.savings[0]))
   assert.equal(await field('after').textContent(),nf.format(test.savings[1]))
   assert.equal(await field('net').textContent(),money(test.firstYear))
   assert.equal(await field('run-before').textContent(),nf.format(meter.before))
   assert.equal(await field('run-after').textContent(),nf.format(meter.after))
   assert.equal(await field('run-delta').textContent(),money(change))
   assert.equal(await field('run-net').textContent(),money(change-meter.cost))
   if(!test.payback)assert.equal(await field('payback').textContent(),'Keine')
  }
  log[label]=text
  console.log(label,text.split('\n').slice(0,6).join(' '))
  await shot(label)
 }
 try{
  await p.goto(pathToFileURL(html).href)
  await start('hms',1,true)
  await p.locator('.ec-operation summary').click()
  await shot('recovered')
  async function exportPDF(tag){
   const {operationReport}=await import('../src/operation-report.js')
   const pages=p.context().pages().length
   const dest=path.join(dir,tag+'.pdf')
   const button=p.locator('[data-do="monitor:report"]')
   await button.scrollIntoViewIfNeeded()
   const [download]=await Promise.all([p.waitForEvent('download',{timeout:35000}),button.click()])
   assert.match(download.suggestedFilename(),/^Mini-Power-Energiebericht-\d{8}-\d{4}\.pdf$/)
   await download.saveAs(dest)
   const bytes=fs.readFileSync(dest)
   assert.ok(bytes.equals(Buffer.from(operationReport(await state()))),'saved ledger should reproduce the same PDF')
   assert.equal(p.context().pages().length,pages)
   console.log(tag,bytes.length,'bytes, offline')
  }
  await exportPDF('amortisiert')
  await click('retrofit:open')
  await click('retrofit:plan')
  await click('retrofit:estimate')
  await check('panel','panel')
  await click('retrofit:close')
  for(const [id,count,choice] of [['hms',2,'swap-solix'],['solix',4,'pack-bp2700'],['solix4',4,'pack-bp5000']]){
   const g=await start(id,count)
   const o=retrofitOptions(g).find(q=>q.id===choice)
   await click('retrofit:open')
   await click('retrofit:offer:'+choice)
   await check(o.kind,choice,o)
   await click('retrofit:close')
   if(choice==='pack-bp2700')await exportPDF('solarbank3')
   assert.equal((await state()).retrofit?.history?.length??0,0)
  }
  await p.setViewportSize({width:390,height:844})
  const g=await start('hit10',5)
  await click('monitor:modules')
  await click('tigo:pick-3')
  await click('tigo:review')
  await check('tigo','tigo',tigoQuote(g,[2]))
  await click('tigo:install')
  await click('tigo:close')
  const updated=operationEconomics(await state())
  assert.ok(updated.investment>g.receipt.cents/100)
  assert.equal(await p.textContent('[data-eco=investment]'),nf.format(updated.investment))
  await p.locator('.ec-operation summary').click()
  await shot('mobile-investment')
  await exportPDF('tigo-im-betrieb')
  await click('monitor:list')
  await click('room:add')
  await check('appliance','appliance-preview')
  await p.selectOption('[data-home=kind]','washer')
  await check('appliance','washer-preview')
  assert.notEqual(log['washer-preview'],log['appliance-preview'])
  await click('room:done')
  await click('monitor:list')
  await click('room:focus-pc')
  await click('room:clock')
  await check('appliance','appliance-clock')
  await p.locator('[data-home=watts]').fill('750')
  await p.locator('[data-home=watts]').press('Tab')
  await check('appliance','appliance-power')
  assert.notEqual(log['appliance-clock'],log['appliance-power'])
  await p.setViewportSize({width:1440,height:900})
  await start('hms',2,false,true)
  await exportPDF('hausatelier')
  const designed=fs.readFileSync(path.join(dir,'hausatelier.pdf')).toString('latin1')
  for(const label of ['Lesesalon','Grundriss im Erdgeschoss','Grundriss im Obergeschoss','Nussbaum','Klinker','Schiefergrau'])
   assert.ok(designed.includes(label),label)
  assert.deepEqual(network,[])
  assert.deepEqual(errors,[])
  fs.writeFileSync(path.join(dir,'economy-ui.json'),JSON.stringify({log,errors,network},null,2))
 }catch(e){console.error((await p.locator('body').innerText()).slice(-800));await shot('economy-error');throw e}
 finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
