// Offline Chrome. SOLAR_RELEASE_FILE points to a Web trial HTML, SOLAR_EVIDENCE
// to an optional output directory. --seed refreshes just the paid checkpoint.
// --triple runs separate three-panel Dock and Gateway purchases. Combine with
// --seed, --3d, or a single route name. Two-panel runs keep their own evidence.
// --panel starts with one paid garden panel. Choose desktop (four panels
// plus storage), mobile (two on the original HMS), or both by default.
// --batch adds eight panels to a three-tower installation on desktop and
// two panels to one Solarbank on mobile. Each purchase is a single order.
// --batch --3d --lose-gpu forces 2D handover on the last paid plug.
// --cross compares garden and tiled-roof positions, cancels a quote,
// then moves and commissions one roof panel on the existing garden HMS.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {createRequire}=require('node:module'),{spawnSync}=require('node:child_process')
const {pathToFileURL}=require('node:url'),{chromium}=require('playwright')
const trial=path.resolve(__dirname,'../web-trial-20261225')
const html=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(trial,'Mini-Power-Solaranlage-Simulator-2027-Web.html'))
const triple=process.argv.includes('--triple'),batch=process.argv.includes('--batch'),webgl=process.argv.includes('--3d')
const cross=process.argv.includes('--cross'),panel=batch||cross||process.argv.includes('--panel')
assert.ok(process.argv.filter(a=>['--panel','--triple','--batch','--cross'].includes(a)).length<=1,'Choose one retrofit mode')
// --3d --hardware covers the actual local GPU. Keep SwiftShader for CI.
const loseGPU=process.argv.includes('--lose-gpu')
if(loseGPU)assert.ok(batch&&webgl,'Use --lose-gpu with --3d --batch')
const hardware=webgl&&process.argv.includes('--hardware')
const panels=triple||batch?3:panel?1:2
const root=path.resolve(process.env.SOLAR_EVIDENCE||path.join(__dirname,'../research/labor27/check-retrofit-play'),batch?'batch':cross?'cross':panel?'panel':triple?'triple':'')
const dir=panel&&webgl?path.join(root,'webgl'):root
const seedFile=path.join(cross?path.resolve(root,'../panel'):root,batch?'paid-hms4-wide.json':triple?'paid-hms4.json':'paid-hms.json'),key='mp.solarwerk.webtrial.20261225.v1'
fs.mkdirSync(dir,{recursive:true})
const write=(name,obj)=>fs.writeFileSync(name,JSON.stringify(obj,null,2))
function checkSeed(data,small=false){
 const g=data.ongoing.free
 assert.equal(data.profile.version,1)
 assert.ok(g.result.ok&&!g.demo&&!g.trial&&!g.retrofit?.order&&!g.retrofit?.history?.length)
 assert.equal(g.phase,'summary')
 assert.equal(g.dev,!small&&(triple||batch)?'hms4':'hms')
 if(batch&&!small)assert.deepEqual([g.plan.width,g.plan.depth],[9,6])
 assert.equal(g.receipt.model,g.dev)
 assert.equal(g.receipt.start-g.receipt.cents,g.receipt.left)
 assert.ok(g.receipt.left>=(triple?807850:500000))
 assert.equal(g.built.filter(Boolean).length,small?1:panels)
 return data
}
function buyFixture(){
 // Reuse the release's normal UI checkout and install walkthrough in a child
 // process. Adapt its garden size and stop at the first successful result.
 // No game code, storage values, clocks or receipts are changed.
 const file=path.join(trial,'verify.cjs')
 const runner=fs.readFileSync(file,'utf8')
 const end=runner.indexOf("new Function('require','process',test)")
 assert.ok(end>0,'Missing Web trial walkthrough')
 process.argv=[process.execPath,file,'garden','plan']
 process.env.SOLAR_RELEASE_FILE=html
 process.env.SOLAR_EVIDENCE=dir.replaceAll('\\','/')+'/checkout/'
 for(const name of ['SOLAR_YEAR','SOLAR_LAB_CHECK','SOLAR_DETAIL','SOLAR_WEATHER','SOLAR_INSPECT','METER_BOX_ONLY'])delete process.env[name]
 const adapt=src=>{
  assert.ok(src.includes('n=large?40:roof?2:1')&&src.includes("await click('day');"))
  if(triple||batch){
   assert.ok(src.includes("siteId==='flat'?'hms4':'hms'"))
   src=src.replace("siteId==='flat'?'hms4':'hms'","'hms4'")
  }
  if(batch){
   const select="await p.selectOption('[data-param=count]',String(n))"
   assert.ok(src.includes(select))
   src=src.replace(select,select+`
    for(const [key,value] of [['width','9'],['depth','6']]){
     const field=p.locator('[data-param='+key+']')
     await field.fill(value)
     await field.press('Tab')
    }`)
  }
  return src.replace('n=large?40:roof?2:1','n='+panels)
   .replace('await p.waitForTimeout(540);',"if(!['order','score','error'].includes(n))return;await p.waitForTimeout(540);")
   .replace("await click('day');","assert.deepEqual(errors,[]);assert.deepEqual(external,[]);assert.deepEqual(warnings,[]);capture(await val());return;")
 }
 fs.mkdirSync(path.dirname(seedFile),{recursive:true})
 const capture=data=>write(seedFile,checkSeed(data))
 new Function('require','process','__dirname','adapt','capture',runner.slice(0,end)+
  "new Function('require','process','capture',adapt(test))(require,process,capture)")(createRequire(file),process,trial,adapt,capture)
}
function seed(route){
 const small=batch&&route.id==='mobile'
 // Mobile reuses the fully paid single-panel checkout; no synthetic saves.
 const file=small?path.resolve(root,'../panel/paid-hms.json'):seedFile
 if(!fs.existsSync(file)){
  const flag=triple?'--triple':batch&&!small?'--batch':panel?'--panel':null
  const child=spawnSync(process.execPath,[__filename,'--seed',...(flag?[flag]:[])],{stdio:'inherit'})
  if(child.error)throw child.error
  assert.equal(child.status,0,'Paid checkout failed')
 }
 return checkSeed(JSON.parse(fs.readFileSync(file,'utf8')),small)
}
const routes=cross?[
 {id:'desktop',width:1440,height:900,orders:[['panel-joly',0]]},
 {id:'mobile',width:390,height:844,orders:[['panel-joly',0]]}
]:batch?[
 {id:'desktop',width:1440,height:900,orders:[
  ['swap-solix',2688],['parallel-solix',5376],['parallel-solix-3',8064],['panel-joly-8',8064]
 ]},
 {id:'mobile',width:390,height:844,orders:[['swap-solix',2688],['panel-joly-2',2688]]}
]:panel?[
 {id:'desktop',width:1440,height:900,orders:[
  ['panel-joly',0],['swap-solix',2688],['panel-joly',2688],['pack-bp2700',5376],['panel-joly',5376]
 ]},
 {id:'mobile',width:390,height:844,orders:[['panel-joly',0]]}
]:triple?[
 {id:'dock',width:1440,height:900,orders:[
  ['swap-solix',2688],['pack-bp2700',5376],['parallel-solix4',10400],
  ['pack-bp5000-2',15424],['parallel-solix-3',18112],['pack-bp2700-3',20800]
 ]},
 {id:'gateway',width:360,height:800,orders:[
  ['swap-eco5',5024],['pack-stream5000',10048],['parallel-eco5',15072],
  ['pack-stream5000-2',20096],['parallel-eco5-3',25120],['pack-stream5000-3',30144]
 ]}
]:[
 {id:'dock',width:1440,height:900,orders:[['swap-solix',2688],['pack-bp2700',5376],['parallel-solix',8064]]},
 {id:'cable',width:390,height:844,orders:[['swap-eco',1920],['parallel-eco',3840]]},
 {id:'gateway',width:360,height:800,orders:[['swap-eco5',5024],['pack-stream5000',10048],['parallel-eco5',15072]]}
]
const money=cents=>(cents/100).toLocaleString('de-DE',{style:'currency',currency:'EUR'})
const capacity=wh=>(wh/1000).toLocaleString('de-DE',{maximumFractionDigits:3})+' kWh'
const watts=wp=>wp.toLocaleString('de-DE')+' Wp'
const arrayLabel=n=>n+(n===1?' Modul':' Module')+' · '+watts(n*500)
const plain=text=>text.replace(/\s+/gu,' ').trim()
function contains(text,value){
 assert.ok(plain(text).includes(plain(value)),JSON.stringify(value)+' missing in '+plain(text))
}
async function play(browser,fixture,{id,width,height,orders}){
 const {retrofitBudget,retrofitCapacity,retrofitParallel,retrofitPacks,retrofitTowers}=await import('../src/retrofit.js')
 const {config,bankLimit}=await import('../src/rules.js')
 const {problems}=await import('../src/layout.js')
 const {liveMeter}=await import('../src/operation.js')
 const {retrofitInputs}=await import('../src/retrofit-towers.js')
 const {retrofitSurface}=await import('../src/retrofit-surfaces.js')
 const {cablePlan}=await import('../src/purchase.js')
 const mobile=width<600,ctx=await browser.newContext({viewport:{width,height},isMobile:mobile,hasTouch:mobile,offline:true})
 const p=await ctx.newPage(),errors=[],external=[],log=[],result={id,width,height,mobile,orders:[],errors,external}
 // Software WebGL may take longer to acknowledge a tap under build load.
 p.setDefaultTimeout(panel&&webgl?120000:40000)
 p.on('pageerror',e=>errors.push(e.message))
 p.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,350))})
 p.on('request',r=>{if(/^https?:/.test(r.url()))external.push(r.url())})
 const read=()=>p.evaluate(k=>JSON.parse(localStorage.getItem(k)),key)
 const state=async()=> (await read()).ongoing.free
 const btn=a=>p.locator('button[data-do="'+a+'"]').first()
 const tap=async a=>{
  log.push(a)
  const b=btn(a)
  if(mobile)await b.tap()
  else await b.click()
  if(panel)assert.deepEqual(errors,[],'Browser error after '+a+': '+errors.join(' / '))
 }
 const act=a=>tap('retrofit:'+a)
 const shot=async label=>p.screenshot({path:path.join(dir,id+'-'+label+'.jpg'),quality:90})
 const screen=async name=>{
  const el=p.locator('[data-retrofit-screen="'+name+'"]')
  await el.waitFor()
  if(name==='notice')await el.evaluate(e=>Promise.all(e.getAnimations().map(a=>a.finished)))
  const fit=await el.evaluate(e=>{
   const r=e.getBoundingClientRect()
   return {left:r.left,top:r.top,right:r.right,bottom:r.bottom,width:innerWidth,height:innerHeight,overflow:e.scrollWidth-e.clientWidth}
  })
  assert.ok(fit.left>=-1&&fit.top>=-1&&fit.right<=fit.width+1&&fit.bottom<=fit.height+1&&fit.overflow<=1,name+' '+JSON.stringify(fit))
  return el.innerText()
 }
 const resume=async phase=>{
  await p.reload()
  await tap('free')
  await tap('resume:free')
  await p.locator('body[data-phase="'+phase+'"]').waitFor({state:'attached'})
  await p.locator('#loading').waitFor({state:'hidden'})
  return state()
 }
 const initial=fixture.ongoing.free
 if(batch)result.receipt=initial.receipt.cents
 let left=initial.receipt.left,wh=0,dev=initial.dev,linkCost=0
 let active=initial
 const meter=async g=>{
  const c={...config(g),...g.settings}
  const pv=liveMeter(c,structuredClone(g.operation)).read().net.pv
  await p.locator('#runArray').waitFor()
  contains(await p.locator('#runArray').innerText(),arrayLabel(g.plan.count))
  assert.equal(plain(await p.locator('#runPV').innerText()),Math.round(pv).toLocaleString('de-DE')+' W')
  if(!c.kwh)assert.equal(await p.locator('#runBattery').count(),0)
  return pv
 }
 const enterPlan=async qty=>{
  assert.deepEqual(await p.locator('[data-rt-qty]').evaluateAll(nodes=>nodes.map(b=>Number(b.dataset.rtQty))),[1,2,3,4,5,6,7,8])
  await act('qty:'+qty)
  await screen('shop')
  assert.equal(await btn('retrofit:qty:'+qty).getAttribute('aria-pressed'),'true')
  assert.equal(await p.locator('[data-do^="retrofit:offer:panel-"]').count(),0)
  await act('plan')
  await screen('plan')
  assert.equal(await p.locator('[data-do^="retrofit:buy:"],[data-rt-quote]').count(),0)
  assert.equal(await p.locator('[data-rt-map]').getAttribute('data-site'),initial.plan.id)
 }
 const readPositions=async (qty,site)=>{
  await screen('plan')
  const map=p.locator('[data-rt-map]')
  assert.equal(await map.getAttribute('data-site'),site)
  const slots=await map.locator('[data-rt-piece]').evaluateAll(nodes=>nodes.map(el=>({
   index:Number(el.dataset.rtPiece),u:Number(el.dataset.u),v:Number(el.dataset.v)
  })).sort((a,b)=>a.index-b.index))
  assert.equal(slots.length,qty)
  for(const [i,s] of slots.entries())assert.ok(s.index===i&&Number.isFinite(s.u)&&Number.isFinite(s.v))
  return slots
 }
 const unpaid=async index=>{
  const g=await state()
  assert.ok(!g.retrofit?.order,'A quote must not create an order')
  ledger(g,left,wh,dev,index)
  assert.equal((await read()).profile.wallet,result.wallet)
 }
 const estimate=async (index,qty,site,free)=>{
  const positions=await readPositions(qty,site)
  await act('estimate')
  const review=await screen('review')
  const quote=p.locator('[data-retrofit-screen="review"] [data-rt-quote]')
  const q=await quote.evaluate(el=>({...el.dataset}))
  assert.equal(q.site,site)
  assert.equal(q.qty,String(qty))
  assert.equal(q.freePorts,String(free))
  const metres=Number(q.metres),cents=Number(q.cents)
  assert.ok(Number.isFinite(metres)&&metres>0&&Number.isSafeInteger(cents)&&cents>0)
  contains(review,metres.toLocaleString('de-DE',{maximumFractionDigits:3})+' m Kabelweg')
  contains(review,qty+' × '+(site==='pitch'?'KSENG Ziegeldach R059':'KSENG Ballastsystem 20°'))
  contains(review,money(cents))
  contains(review,money(left-cents))
  await unpaid(index)
  return {site,qty,positions,free,metres,cents}
 }
 const backToShop=async ()=>{
  await act('back')
  await screen('plan')
  await act('back')
  await screen('shop')
 }
 const full=async (label,qty,index)=>{
  await enterPlan(qty)
  await act('estimate')
  await screen('review')
  const card=p.locator('.rt-offer[data-kind="panel"]:disabled')
  assert.equal(await card.count(),1,'Expected an explicit limit on panel purchases')
  const reason=plain(await card.locator('.rt-error').innerText())
  assert.match(reason,/PV-Eing[aä]ng|Anschl[uü]ss|MPPT-Gruppen/i,'Expected a PV input limit explanation')
  assert.equal(await p.locator('[data-do^="retrofit:buy:"]:enabled').count(),0)
  await card.scrollIntoViewIfNeeded()
  await shot(label+'-blocked')
  result.limits??=[]
  result.limits.push({panels:active.plan.count,dev,reason})
  await backToShop()
  await unpaid(index)
 }
 const crossPlan=async index=>{
  // Compare quotes before spending. Closing the roof quote must restore
  // the unchanged ledger; reopening starts a fresh draft.
  const garden=await estimate(index,1,'garden',1)
  await shot('garden-quote')
  await act('back')
  await screen('plan')
  await act('site:pitch')
  const roof=await estimate(index,1,'pitch',1)
  assert.notEqual(roof.metres,garden.metres,'Switching faces did not recalculate the cable path')
  await shot('roof-quote-cancelled')
  await act('close')
  await p.locator('[data-retrofit-screen]').waitFor({state:'hidden'})
  await unpaid(index)
  const cancelledBalance=left
  await act('open')
  contains(await screen('shop'),money(left))
  await enterPlan(1)
  await act('site:pitch')
  await screen('plan')
  // Tap the empty roof rather than the module. Map metres onto its actual
  // rendered SVG so this works with both portrait and landscape layouts.
  const map=p.locator('[data-rt-map]')
  await map.scrollIntoViewIfNeeded()
  const position=await map.evaluate(el=>{
   const {width,height}=el.viewBox.baseVal,r=el.getBoundingClientRect()
   const point=new DOMPoint(width/2+1.8,height/2+.6).matrixTransform(el.getScreenCTM())
   return {x:point.x-r.left-el.clientLeft,y:point.y-r.top-el.clientTop}
  })
  if(mobile)await map.tap({position})
  else await map.click({position})
  const [start]=await readPositions(1,'pitch')
  assert.ok(Math.abs(start.u-1.8)<.1&&Math.abs(start.v+.6)<.1,'The map did not move the selected module to the chosen point')
  await act('move:left')
  const [finish]=await readPositions(1,'pitch')
  assert.ok(Math.abs(start.u-finish.u-.1)<.001,'Panel was not moved by one step')
  assert.equal(finish.v,start.v)
  await shot('roof-moved')
  const moved=await estimate(index,1,'pitch',1)
  assert.ok(moved.metres<roof.metres,'Moving closer did not shorten the cable path')
  assert.ok(moved.cents<roof.cents,'The shorter cable roll was not reflected in the quote')
  result.planning={garden,roof,cancelledBalance,moved}
  return moved
 }
 const towers=[]
 const ledger=(g,balance,storage,device,count)=>{
  assert.deepEqual(g.receipt,initial.receipt,'Original invoice changed')
  assert.equal(g.dev,device)
  assert.equal(g.retrofit?.history?.length??0,count)
  assert.ok(!g.retrofit?.invalid)
  assert.equal(retrofitBudget(g),balance)
  assert.equal(retrofitCapacity(g),storage/1000)
  const c=config(g)
  assert.equal(c.kwh,storage/1000)
  assert.equal(c.watts,800)
  assert.equal(c.panels.length,active.plan.count)
  if(panel){
   assert.equal(g.plan.count,active.plan.count)
   assert.deepEqual(g.plan.layout,active.plan.layout,'Panel moved before commissioning')
   assert.deepEqual(g.built,active.built)
   assert.deepEqual(g.cables,active.cables)
   assert.equal(g.result.power,g.plan.count*500)
  }
 }
 try{
  await p.goto(pathToFileURL(html).href)
  // Only seed a new isolated context, once. Never reseed on reload.
  await p.evaluate(([k,save])=>localStorage.setItem(k,JSON.stringify(save)),[key,fixture])
  await p.reload()
  await p.locator('.landing').waitFor()
  if(!panel&&id!=='dock'){
   await tap('shop')
   await tap('buy:laser')
   assert.equal(await btn('buy:eco').count(),0)
   await tap('close')
   const {profile}=await read()
   assert.ok(profile.owned.includes('laser'))
   assert.equal(profile.wallet,fixture.profile.wallet-38)
  }
  result.wallet=(await read()).profile.wallet
  await resume('summary')
  result.renderer=await p.getAttribute('body','data-renderer')
  if(process.argv.includes('--3d'))assert.match(result.renderer,/^webgl2/)
  else assert.equal(result.renderer,'canvas2d')
  if(hardware){
   result.adapter=await p.evaluate(()=>{
    const gl=document.querySelector('canvas').getContext('webgl2')
    const info=gl?.getExtension('WEBGL_debug_renderer_info')
    return info?gl.getParameter(info.UNMASKED_RENDERER_WEBGL):null
   })
   console.log(id,result.renderer,result.adapter)
   assert.ok(result.adapter && !/swiftshader|llvmpipe|basic render|software/i.test(result.adapter),'No hardware WebGL renderer')
  }
  await tap('monitor:start')
  await p.locator('body[data-phase=operation]').waitFor({state:'attached'})
  if(panel){
   // Freeze in the morning, before clipping can mask the extra production.
   if((await state()).operation.paused)await tap('monitor:play')
   await p.waitForFunction(()=>/^06:/.test(document.querySelector('#runTime')?.textContent))
  }
  if(!(await state()).operation.paused)await tap('monitor:play')
  if((await state()).operation.view!=='outside')await tap('monitor:outside')
  const frozen=(await state()).operation
  assert.ok(frozen.paused)
  if(panel){
   result.initialPV=await meter(await state())
   assert.ok(result.initialPV>0)
   result.minute=frozen.minute
  }
  const counters=g=>{
   for(const k of ['days','minute','stored','load','grid','used','ac','feed','loss'])assert.equal(g.operation[k],frozen[k],'Meter changed: '+k)
  }
  for(const [index,[option,target]] of orders.entries()){
   const [kind,model,suffix]=option.split('-'),nextDev=kind==='swap'?model:dev
   const qty=kind==='panel'?Number(suffix||1):1
   const tower=kind==='panel'?0:suffix?Number(suffix)-1:kind==='parallel'?1:0
   const label=panel?(index+1)+'-'+option:triple?option:kind
   const before=await state()
   const n=before.plan.count
   const hosts=towers.length||1
   const bank=hosts===1?bankLimit(dev):0
   const cables=[...before.cables]
   // The planner can leave a gap in its original numbering, e.g. 1, 2, 4.
   // Preserve the actual paid connections and fill unused IDs in order.
   if(bank){
    while(cables.length<n+qty){
     const loads=[1,2,3,4].map(group=>cables.filter(c=>c===group).length)
     cables.push(loads.indexOf(Math.min(...loads))+1)
    }
   }else for(let candidate=1;cables.length<n+qty;candidate++)
    if(!cables.includes(candidate))cables.push(candidate)
   const inputs=kind==='panel'?retrofitInputs(cables,hosts,false,!!bank):[]
   ledger(before,left,wh,dev,index)
   await p.locator('[data-retrofit-open]').first().waitFor()
   await act('open')
   const shop=await screen('shop')
   contains(shop,money(left))
   if(wh)contains(shop,capacity(wh))
   if(panel&&dev==='hms'&&n===2)await full('hms',1,index)
   if(batch&&!index)await full('insufficient-inputs',8,index)
   if(!panel&&!index){
    for(const device of ['eco','eco5']){
     const card=btn('retrofit:offer:swap-'+device)
     assert.equal(await card.isDisabled(),false,device+' should only require the project budget')
     assert.doesNotMatch(await card.innerText(),/freischalten/)
    }
    result.ecoLocked=false
    result.eco5Locked=false
   }
   const site=cross?'pitch':before.plan.id
   let planned
   if(kind==='panel'){
    const free=(bank||(dev==='hms'?2:4*hosts))-n
    await enterPlan(qty)
    if(qty>1)await act('panel:'+(qty-1))
    await shot(label+'-plan')
    planned=cross?await crossPlan(index):await estimate(index,qty,site,free)
    if(!index&&!cross){
     await backToShop()
     await unpaid(index)
     await enterPlan(qty)
     assert.deepEqual(await estimate(index,qty,site,free),planned)
    }
   }else{
    const offer=btn('retrofit:offer:'+option)
    assert.equal(await offer.getAttribute('data-kind'),kind)
    if(triple&&kind!=='swap')assert.equal(await offer.getAttribute('data-tower'),String(tower+1))
    if(kind==='parallel')assert.equal(await offer.getAttribute('data-hub'),batch?'dock':id)
    if(!index){
     await shot('shop')
     await act('offer:'+option)
     await screen('review')
     await act('back')
     await screen('shop')
     ledger(await state(),left,wh,dev,index)
    }
    await act('offer:'+option)
   }
   const review=await screen('review')
   if(kind==='panel'){
    const buy=btn('retrofit:buy:'+option)
    assert.ok(await buy.isEnabled())
    const attrs={model,wp:500,tower:inputs[n].tower+1,port:inputs[n].port,slot:true,qty,mounts:qty,'added-wp':qty*500}
    for(const [attr,value] of Object.entries(attrs))
     assert.equal(await buy.getAttribute('data-'+attr),String(value),attr)
    contains(review,'Jolywood')
    contains(review,'+'+watts(500*qty))
    contains(review,arrayLabel(n+qty))
   }else contains(review,capacity(target))
   if(kind==='parallel')contains(review,{dock:'Power Dock',cable:'Parallelkabel',gateway:'STREAM Gateway'}[batch?'dock':id])
   if(triple&&kind==='pack')contains(review,'Zusatzakku für Gerät '+(tower+1))
   if(kind==='parallel'&&tower===2){
    contains(review,'Drittes Hauptgerät')
    contains(review,money(0))
   }
   await shot(label+'-review')
   await act('buy:'+option)
   await screen('notice')
   const paid=await state(),order=paid.retrofit.order
   assert.equal(order.id,option)
   assert.equal(order.phase,'unread')
   assert.equal(order.wh,target)
   assert.equal(order.from,kind==='pack'?towers[tower].dev:dev)
   if(triple)assert.equal(order.tower,tower)
   assert.equal(order.connections,kind==='swap'?n:kind==='parallel'?tower+1:qty)
   if(kind==='panel'){
    assert.equal(order.dev,dev)
    assert.equal(order.site,site)
    assert.equal(order.freePorts,planned.free)
    if(bank){
     assert.equal(order.bankGroups,true)
     assert.deepEqual(order.cablesAfter,cables)
    }
    assert.equal(order.metres,planned.metres)
    assert.equal(order.cents,planned.cents)
    assert.equal(order.slots.length,qty)
    for(const [i,s] of order.slots.entries()){
     assert.equal(s.site??before.plan.id,site)
     assert.ok(Math.abs(s.u-planned.positions[i].u)<.001&&Math.abs(s.v-planned.positions[i].v)<.001)
    }
    assert.equal(order.mounts,qty)
    assert.equal(order.mountName,cross?'KSENG 55100':'KSENG 55102')
    contains(order.parts[1].name,order.mountName)
    if(cross)assert.doesNotMatch(order.parts[1].name,/55102|Ballastplatte/)
    assert.equal(order.model,model)
    assert.equal(order.tower,0)
    assert.equal(order.wp,500)
    assert.equal(order.totalWp,(n+qty)*500)
    assert.equal(order.nextCount,n+qty)
    assert.equal(order.port,inputs[n].port)
    assert.ok([order.u,order.v,order.yaw].every(Number.isFinite))
    assert.equal(order.wh,wh)
    assert.equal(order.parts.length,3)
    assert.match(order.parts[0].name,/Jolywood/)
    assert.match(order.parts[1].name,/KSENG/)
    assert.match(order.parts[2].name,/MC4/)
    assert.ok(Number.isFinite(order.metres)&&order.metres>0)
    assert.equal(order.parts[0].price,9900*qty)
    assert.equal(order.parts[1].price,4990*qty)
    if(qty===1&&order.metres<=10)assert.equal(order.cents,9900+4990+3490+2*279)
    assert.equal(order.kg,10+(cross?40:55)*qty)
    assert.equal(order.parts.reduce((sum,p)=>sum+p.kg,0),order.kg)
    assert.equal(order.parts[2].price,cablePlan(order.slots.map(s=>s.metres)).cents+2*279*qty)
    if(batch){
     assert.equal(order.qty,qty)
     contains(order.parts[1].name,qty+' × '+order.mountName)
     contains(order.parts[1].name,4*qty+' × Ballastplatte')
     contains(review,qty+' × KSENG Ballastsystem 20°')
     contains(review,money(4990*qty))
     assert.equal(order.addedWp,500*qty)
     assert.equal(hosts,mobile?1:3)
     assert.equal(new Set(inputs.map(s=>s.tower+'-'+s.port)).size,n+qty)
     for(const [i,s] of order.slots.entries()){
      assert.equal(s.model,model)
      assert.equal(s.cable,cables[n+i])
      assert.equal(s.tower,(n+i)%hosts)
      assert.equal(s.port,inputs[n+i].port)
      assert.ok(s.port>=1&&s.port<=4)
      assert.ok([s.u,s.v,s.yaw,s.metres].every(Number.isFinite)&&s.metres>0)
     }
    }
   }
   if(kind==='parallel')assert.equal(order.parts.length,tower===1?2:1,'Hub charged more than once')
   assert.equal(order.credit,kind==='swap'?Math.floor(initial.receipt.items.find(x=>x.group===2&&!x.meter).cents/2):0)
   assert.equal(order.price,order.parts.reduce((sum,x)=>sum+x.price,0))
   assert.equal(order.cents,order.price-order.credit)
   assert.ok(order.cents>0)
   if(triple&&tower>0)linkCost+=order.cents
   left-=order.cents
   assert.equal(order.left,left)
   // The panel, garden mount and DC cable arrive on a single pallet.
   assert.equal(order.ship,kind==='panel'||Math.max(...order.parts.map(x=>x.kg))>=40?'pallet':'parcel')
   contains(review,money(left))
   contains(review,money(order.cents))
   ledger(paid,left,wh,dev,index)
   const restored=await resume('operation')
   await screen('notice')
   assert.deepEqual(restored.retrofit,paid.retrofit,'Paid order changed across reload')
   ledger(restored,left,wh,dev,index)
   if(!index)await shot('paid-reload')
   await act('mail')
   const mail=await screen('mail')
   contains(mail,money(order.cents))
   if(kind==='panel'){
    contains(mail,arrayLabel(n+qty))
    contains(mail,qty+' × '+(cross?'KSENG Ziegeldach R059':'KSENG Ballastsystem 20°'))
   }
   for(const part of order.parts)contains(mail,part.name)
   if(kind==='parallel'||kind==='panel')await shot(triple||panel?label+'-mail':'mail')
   await act('next:unread:0')
   const delivery=await screen('work')
   contains(delivery,order.ship==='parcel'?'Paketdienst':'Spedition')
   if(kind==='panel')contains(delivery,qty+' × '+order.mountName)
   await p.waitForFunction(()=>document.querySelector('[data-rt-progress]')?.value>0,null,{timeout:8000})
   if(kind==='parallel'||kind==='panel'){
    await p.waitForFunction(()=>document.querySelector('[data-rt-progress]')?.value>=.45)
    await shot(triple||panel?label+'-delivery':'delivery')
   }
   const steps=[...(kind==='swap'?['collect','approach']:[]),'unpack','isolate',...(kind==='swap'?['disconnect','remove']:[]),
    'place',...Array(order.connections).fill('connect'),...(kind==='swap'?['grid']:[]),'test']
   let connected=0
   for(const phase of steps){
    if(kind==='swap'&&phase==='grid'){
     const plug=p.locator('[data-ac-plug]'),socket=p.locator('[data-ac-socket]')
     await plug.waitFor()
     const g=await state()
     assert.equal(g.retrofit.order.phase,'grid')
     ledger(g,left,wh,dev,index);counters(g)
     await screen('work');await shot(label+'-ac')
     if(mobile){await plug.tap();await socket.tap()}else await plug.dragTo(socket)
     continue
    }
    if(kind==='swap'&&phase==='test'){
     await p.locator('[data-retrofit-screen="done"]').waitFor()
     continue
    }
    const advance='next:'+phase+':'+connected
    await p.locator('button[data-do="retrofit:'+advance+'"]:enabled').waitFor()
    const g=await state()
    assert.equal(g.retrofit.order.phase,phase)
    assert.equal(g.retrofit.order.connected,connected)
    ledger(g,left,wh,dev,index)
    counters(g)
    const work=await screen('work')
    if(kind==='panel'){
     if(phase==='place'||phase==='unpack')contains(work,qty+' × '+order.mountName)
     if(phase==='connect'){
      const {tower,port}=order.slots[connected]
      contains(work,'Modul '+(n+connected+1))
      contains(work,order.bankGroups?'MPPT-Gruppe '+order.slots[connected].cable:'Gerät '+(tower+1)+' · PV-Eingang '+port)
      contains(work,(connected+1)+' von '+qty)
      if(qty>1&&connected===qty-1)await shot(label+'-last-connection')
      // Test a graphics driver reset at the last paid plug, while the
      // installed unit is dark and the final handover has not happened.
      if(loseGPU && connected===qty-1){
       const before=await state()
       await p.locator('#world').evaluate(canvas=>{
        const gl=canvas.getContext('webgl2'),ext=gl?.getExtension('WEBGL_lose_context')
        if(!ext)throw Error('Missing context loss extension')
        const status=window.testGPU={gl,ext}
        canvas.addEventListener('webglcontextlost',event=>{status.lost=event.isTrusted&&gl.isContextLost()},{once:true})
        canvas.addEventListener('webglcontextrestored',event=>{status.restored=event.isTrusted&&!gl.isContextLost()},{once:true})
        ext.loseContext()
       })
       await p.waitForFunction(()=>window.testGPU?.lost&&document.body.dataset.renderer==='canvas2d')
       await p.evaluate(()=>testGPU.ext.restoreContext())
       await p.waitForFunction(()=>window.testGPU.restored)
       assert.equal(await p.evaluate(()=>!!window.trialHalted),false)
       assert.deepEqual(await state(),before,'Graphics recovery changed a paid connection')
       await shot(label+'-driver-recovery')
       console.log(id,'driver recovery',connected+1,'of',qty,'in 2D with identical saved game')
      }
     }
     if(phase==='test')contains(work,arrayLabel(n+qty))
    }
    if(triple&&phase==='connect'&&kind!=='swap')contains(work,'Gerät '+(kind==='pack'?tower+1:connected+1))
    if(phase==='unpack'||phase==='connect'&&connected===0)await shot(label+'-'+phase)
    if(kind==='panel'&&phase==='place')await shot(label+'-place')
    if(triple&&(phase==='place'||phase==='connect'&&connected===2))await shot(label+'-'+phase+'-'+connected)
    await act(advance)
    if(phase==='connect')connected++
    if(kind==='panel'&&phase==='connect'&&(connected===qty||connected===Math.floor(qty/2))){
     // Re-enter midway through wiring and again before commissioning.
     // The entire order must stay pending without a second charge.
     const restored=await resume('operation')
     assert.equal(restored.retrofit.order.phase,connected===qty?'test':'connect')
     assert.equal(restored.retrofit.order.connected,connected)
     assert.equal(restored.retrofit.order.port,order.port)
     assert.equal(restored.retrofit.order.cents,order.cents)
     assert.deepEqual(restored.retrofit.order.slots,order.slots)
     assert.equal(restored.retrofit.order.mounts,qty)
     assert.equal(restored.retrofit.order.site,site)
     if(batch||cross)await shot(label+'-reload-'+connected)
     ledger(restored,left,wh,dev,index)
     counters(restored)
    }
    if(kind==='parallel'&&phase==='connect'&&connected===1){
     const restored=await resume('operation')
     assert.equal(restored.retrofit.order.phase,'connect')
     assert.equal(restored.retrofit.order.connected,1)
     ledger(restored,left,wh,dev,index)
    }
   }
   const done=await screen('done')
   contains(done,money(left))
   if(kind==='panel'){
    contains(done,batch?qty+' Module aktiv':'Modul '+(n+1)+' aktiv')
    contains(done,watts(order.totalWp))
   }else contains(done,capacity(target))
   const completed=await state()
   assert.equal(completed.retrofit.order,null)
   const last=completed.retrofit.history.at(-1)
   assert.equal(last.id,order.id)
   assert.equal(last.connected,order.connections)
   assert.equal(last.phase,'done')
   if(kind==='panel'){
    assert.equal(completed.plan.count,n+qty)
    assert.deepEqual(completed.plan.layout.slice(0,n),before.plan.layout)
    assert.deepEqual(completed.built.slice(0,n),before.built)
    assert.deepEqual(completed.built.slice(n).map(p=>p.model),Array(qty).fill(model))
    assert.equal(completed.plan.id,initial.plan.id)
    if(cross)assert.equal(completed.railReady[n],true,'Pitch module did not receive rails')
    const installed=completed.plan.layout.slice(n).map(s=>({model:s.model,u:s.u,v:s.v,yaw:s.yaw,site:s.site??initial.plan.id}))
    assert.deepEqual(installed,order.slots.map(({u,v,yaw})=>({model,u,v,yaw,site})))
    assert.deepEqual(completed.cables,cables)
    assert.deepEqual(last.slots,order.slots)
    assert.equal(last.site,site)
    assert.equal(last.mounts,qty)
    assert.equal(last.cents,order.cents)
    if(batch&&!mobile)assert.deepEqual(retrofitParallel(completed).hosts,inputs.map(s=>s.tower))
    for(const face of new Set([initial.plan.id,site])){
     const area=retrofitSurface(completed.plan,face)
     assert.equal(area.count,(face===initial.plan.id?n:0)+(face===site?qty:0))
     assert.equal(problems(area).bad.size,0,'Installed modules overlap or exceed the '+face+' site')
    }
    assert.ok(completed.result.annual>before.result.annual,'Annual PV did not grow')
    active=completed
   }else if(kind==='pack'){
    towers[tower].packs++
    towers[tower].pack=model
    towers[tower].wh+=target-wh
   }else towers.push({tower,dev:model,packs:0,pack:null,wh:target-wh})
   if(triple){
    assert.deepEqual(retrofitTowers(completed),towers)
    if(kind==='parallel')assert.deepEqual(last.hosts,Array.from({length:panels},(_,i)=>i%towers.length))
   }
   wh=target;dev=nextDev
   ledger(completed,left,wh,dev,index+1)
   counters(completed)
   await shot(label+'-done')
   if(!batch&&(kind==='parallel'||triple&&index===orders.length-1)){
    await act('compare')
    const report=p.locator('#solar-lab .l-link-report')
    await report.waitFor()
    const comparison=await report.innerText()
    contains(comparison,money(triple?linkCost:order.cents))
    if(towers.length===3)contains(comparison,'Alle drei Geräte')
    await shot(label+'-costs')
    await p.locator('#solar-lab [data-act="exit"]').click()
   }else if(kind==='panel'&&index===0){
    await act('open')
    await screen('shop')
    await act('close')
   }else await act('done')
   if(wh)await p.locator('#runBattery').waitFor()
   if(panel)await meter(completed)
   const final=await resume('operation')
   assert.deepEqual(final.retrofit,completed.retrofit,'Completed journal changed across reload')
   ledger(final,left,wh,dev,index+1)
   counters(final)
   assert.equal((await read()).profile.wallet,result.wallet)
   const entry={option,wh,cents:order.cents,credit:order.credit,left,ship:order.ship,steps,paidReload:true,doneReload:true}
   if(panel){
    const pv=await meter(final),previous=result.orders.at(-1)?.pv??result.initialPV
    if(kind==='panel')assert.ok(pv>previous,'Live PV did not increase at the same simulated minute')
    else assert.equal(pv,previous)
    Object.assign(entry,{count:final.plan.count,wp:final.result.power,pv,annual:final.result.annual,cables:final.cables,port:order.port,testReload:kind==='panel'})
    if(kind==='panel')Object.assign(entry,{...planned,mounts:order.mounts,mountName:order.mountName,parts:order.parts,slots:order.slots,partialReload:Math.floor(qty/2)})
   }
   result.orders.push(entry)
   console.log(id,option,capacity(wh),money(left),panel?arrayLabel(final.plan.count)+' · '+Math.round(entry.pv)+' W':'','paid + completed saves restored')
  }
  const end=await state()
  if(batch&&!mobile)assert.equal(retrofitParallel(end).hub,'dock')
  else if(panel)assert.equal(retrofitParallel(end),null)
  else assert.equal(retrofitParallel(end).hub,id)
  assert.equal(retrofitPacks(end),orders.filter(([k])=>k.startsWith('pack-')).length)
  await act('open')
  const finalShop=await screen('shop')
  if(wh)contains(finalShop,capacity(wh))
  contains(finalShop,money(left))
  if(batch||panel&&bankLimit(dev)){
   const remaining=(towers.length>1?4*towers.length:bankLimit(dev))-end.plan.count
   await enterPlan(1)
   await estimate(orders.length,1,initial.plan.id,remaining)
   await backToShop()
   await full('final',remaining+1,orders.length)
  }else if(panel)await full('final',1,orders.length)
  else assert.equal(await p.locator('[data-kind="parallel"][data-do^="retrofit:offer:"]').count(),0)
  if(triple){
   assert.equal(await p.locator('[data-rt-tower]').count(),3)
   for(const t of towers){
    const group=p.locator('[data-rt-tower="'+(t.tower+1)+'"]')
    contains(await group.innerText(),capacity(t.wh))
    assert.equal(t.packs,1)
   }
   result.towers=towers
   result.linkCostCents=linkCost
   result.hosts=retrofitParallel(end).hosts
   await shot('towers')
  }
  await act('close')
  await shot('installed')
  if(triple){
   await tap('monitor:exit')
   contains(await p.locator('.dock.results .amount').first().innerText(),money(left))
   await shot('summary')
  }
  assert.deepEqual(errors,[])
  assert.deepEqual(external,[])
  return result
 }catch(e){
  const progress=await p.locator('[data-rt-progress]').evaluateAll(items=>items.map(i=>i.value))
  console.error(id,log.slice(-6),progress,errors,external,(await p.locator('body').innerText()).slice(-800))
  await shot('failure')
  throw e
 }finally{await ctx.close()}
}
async function main(){
 const selected=process.argv.find(a=>routes.some(r=>r.id===a))
 const cases=routes.filter(r=>!selected||r.id===selected)
 const fixtures=new Map(cases.map(route=>[route,seed(route)]))
 const b=await chromium.launch({channel:'chrome',headless:true,args:hardware?['--enable-gpu']:webgl?['--use-angle=swiftshader','--enable-unsafe-swiftshader']:['--disable-webgl']})
 const report={file:html,chrome:b.version(),webgl,...(batch?{}:{receipt:fixtures.get(cases[0]).ongoing.free.receipt.cents}),runs:[]}
 try{
  const run=async route=>{
   const result=await play(b,fixtures.get(route),route)
   write(path.join(dir,route.id+'-result.json'),result)
   return result
  }
  if(webgl){for(const route of cases)report.runs.push(await run(route))}
  else{
   const done=await Promise.allSettled(cases.map(run))
   const failed=done.filter(r=>r.status==='rejected')
   if(failed.length)throw new AggregateError(failed.map(r=>r.reason),'Retrofit playback failed')
   report.runs=done.map(r=>r.value)
  }
  if(!selected)write(path.join(dir,'result.json'),report)
 }finally{await b.close()}
}
if(process.argv.includes('--seed'))buyFixture()
else main().catch(e=>{console.error(e);process.exitCode=1})
