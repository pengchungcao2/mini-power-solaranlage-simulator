import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {retrofitBudget,retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,
 retrofitCapacity,previewRetrofit,retrofitTowers,startPanelPlan,panelQuote} from '../src/retrofit.js'
import {retrofitAction,currentUpgradeQuote,retrofitView} from '../src/retrofit-ui.js'
import {installedMeter,meterOptions} from '../src/smart-meter.js'
import {acStorage} from '../src/ac-retrofit.js'
import {acSurvey,spatialFromGame} from '../src/lab-spatial.js'
import {acPaving,acSite,noACSpace} from '../src/retrofit-ac-layout.js'
import {beginScenery,finishScenery} from '../src/live-scenery.js'
import {saveFile,readSaveFile} from '../src/game-transfer.js'
import {setHouse} from '../src/house-types.js'
import {operationReport} from '../src/operation-report.js'
import {materialList,productLinks} from '../src/material-list.js'
import {newOperation} from '../src/operation.js'
import {quoteTest} from '../src/lab-upgrade-quote.js'
import {comparisonEconomics} from '../src/economics.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import catalog from '../src/lab-home-catalog.js'

const products={streamac5000:[5024,129900],sf2400ac:[2880,54790],sf2400acplus:[2400,53500],sbmaxac:[7000,148900]}
function project(dev='hms',count=2){
 const plan={...defaultPlan('pitch'),count,budget:15000}
 if(dev==='bdm600x')Object.assign(plan,defaultPlan('balcony'),{model:'flex'})
 const built=ensure(plan).map(({model})=>({model,shade:0}))
 const offer=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 const cables=built.map((_,i)=>count-i)
 return {phase:'operation',plan,receipt,dev,built,cables,ac:true,checked:true,loc:1,
  tracks:[2,1],bends:[[],[]],acBends:[],operation:{stored:0,feed:2.5,days:2,minute:714,paused:true}}
}
const reload=x=>JSON.parse(JSON.stringify(x))
const acOffers=g=>retrofitOptions(g).filter(x=>x.kind==='ac')
const finish=g=>{
 while(g.retrofit.order){
  const o=g.retrofit.order
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
}
for(const [dev,count] of [['hms',2],['hms4',4],['hms2000',4],['hmsduo',8],['hmsmix',6]]){
 test(dev+' keeps every PV input, position, receipt and meter through all four AC upgrades',()=>{
  for(const [id,[wh,cents]] of Object.entries(products)){
   let g=project(dev,count)
   const before=reload(g),balance=retrofitBudget(g)
   const offers=acOffers(g)
   assert.deepEqual(offers.map(q=>q.id),Object.keys(products))
   const q=offers.find(q=>q.id===id)
   assert.deepEqual([q.dev,q.acStorage,q.wh,q.cents,q.credit,q.connections],[dev,id,wh,cents,0,1])
   const preview=previewRetrofit(g,q)
   assert.equal(preview.plan.acStorage,id)
   assert.equal(config(preview).kwh,wh/1000)
   assert.deepEqual(reload(g),before)
   assert.ok(retrofitOrder(g,id,q))
   for(const stage of ['unread','delivery','unpack','isolate','place','connect','test']){
    g=reload(g)
    assert.ok(restoreRetrofit(g))
    assert.equal(g.retrofit.order.phase,stage)
    assert.equal(g.plan.acStorage,undefined)
    assert.equal(retrofitCapacity(g),0)
    assert.equal(retrofitBudget(g),balance-cents)
    assert.equal(retrofitOrder(g,id),false)
    assert.equal(retrofitStep(g,stage,g.retrofit.order.connected),true)
    assert.equal(retrofitStep(g,stage),false)
   }
   g=reload(g)
   assert.ok(restoreRetrofit(g))
   assert.equal(g.retrofit.history.length,1)
   assert.equal(retrofitBudget(g),balance-cents)
   assert.equal(config(g).kwh,wh/1000)
   assert.equal(g.plan.acStorage,id)
   assert.equal(retrofitTowers(g)[0].dev,dev)
   assert.deepEqual(retrofitOptions(g).filter(o=>['swap','ac'].includes(o.kind)).map(o=>o.id),id==='sbmaxac'?['pack-bp7000']:[])
   const {retrofit,...installed}=g
   delete installed.plan.acStorage
   assert.deepEqual(installed,before)
  }
 })
}
test('Review is mandatory, no credit or battery duplication, and failed orders cannot charge the installation',()=>{
 const g=project(),id='sf2400ac'
 const act=key=>retrofitAction(g,'retrofit:'+key)
 act('open');act('category:storage');act('buy:'+id)
 assert.equal(g.retrofit,undefined)
 act('offer:'+id)
 const q=currentUpgradeQuote(g)
 assert.equal(q.cents,54790)
 assert.equal(q.wh,2880)
 assert.equal(q.parts.length,1)
 assert.equal(retrofitOrder(g,id,{...q,acStorage:'sf2400acplus'}),false)
 g.receipt.start=g.receipt.cents+54789;g.receipt.left=54789
 assert.equal(currentUpgradeQuote(g),null)
 act('buy:'+id)
 assert.equal(g.retrofit,undefined)
 act('back')
 g.receipt.start++;g.receipt.left++
 act('offer:'+id);act('buy:'+id)
 assert.equal(retrofitBudget(g),0)
 assert.equal(g.retrofit.order.kind,'ac')
 finish(g)
 assert.equal(retrofitBudget(g),0)
 assert.equal(config(g).kwh,2.88)
 for(const dev of ['solix','zen','hiAC'])assert.deepEqual(acOffers(project(dev)),[])
})
test('A damaged AC order supplies no free capacity and a damaged later receipt leaves the paid storage intact',()=>{
 const g=project('hms4')
 assert.ok(retrofitOrder(g,'streamac5000'))
 const bad=reload(g)
 bad.retrofit.order.wh++
 assert.equal(restoreRetrofit(bad),false)
 assert.equal(retrofitCapacity(bad),0)
 assert.equal(bad.plan.acStorage,undefined)
 finish(g)
 const altered=reload(g)
 altered.retrofit.history[0].acStorage='sf2400ac'
 assert.equal(restoreRetrofit(altered),false)
 assert.equal(altered.plan.acStorage,undefined)
 assert.equal(retrofitCapacity(altered),0)
 const after=reload(g)
 assert.ok(startPanelPlan(after,'pitch',1))
 const panel=panelQuote(after)
 assert.ok(panel?.ok,panel?.reason)
 assert.ok(retrofitOrder(after,panel.id,panel))
 finish(after)
 assert.ok(restoreRetrofit(after))
 assert.equal(after.plan.acStorage,'streamac5000')
 assert.equal(config(after).kwh,5.024)
 after.retrofit.history[1].cents++
 assert.equal(restoreRetrofit(after),false)
 assert.equal(after.plan.acStorage,'streamac5000')
 assert.equal(config(after).kwh,5.024)
})
function maxACOrder(loc=0){
 const g=project('hms4')
 g.plan=setHouse({...g.plan,flow:1},'family')
 Object.assign(g,{loc,cables:loc===0?[3,1]:[1,3],tracks:[null,null],acTrack:null})
 g.operation=newOperation(config(g),'civil')
 g.retrofitCart={id:'sbmaxac',extraPack:'bp7000',extraPacks:2}
 const q=acOffers(g).find(q=>q.id==='sbmaxac')
 assert.deepEqual(q.acAt,{x:1.91,y:.072,z:1.71,face:'ground'})
 assert.equal(retrofitOrder(g,q.id,{...q,acAt:{...q.acAt,x:6.41}}),false)
 assert.ok(retrofitOrder(g,q.id,q))
 return g
}
async function transferAC(g){
 const {game,error}=await readSaveFile(saveFile('free',{game:g,saved:12345}),'free')
 assert.ok(game,error)
 assert.ok(restoreRetrofit(game))
 return game
}
test('A17E2 rejects floating, misplaced or obstructed bays on both pending and installed receipts',async()=>{
 const g=project('hms4',4)
 g.plan=setHouse({...g.plan,flow:1},'family')
 Object.assign(g,{assemblyVersion:3,readyAC:true,result:{ok:true,grades:[]},tracks:Array(4).fill(null),
  acTrack:null,bends:g.built.map(()=>[]),retrofitCart:{id:'sbmaxac',extraPack:'bp7000',extraPacks:2}})
 g.operation=newOperation(config(g),'civil')
 const q=acOffers(g).find(q=>q.id==='sbmaxac')
 assert.deepEqual(q.acAt,{x:-2.09,y:.072,z:1.71,face:'ground'})
 assert.ok(retrofitOrder(g,q.id,q))
 const record=x=>x.retrofit.order??x.retrofit.history[0]
 for(const pending of [true,false]){
  if(!pending)finish(g)
  const intact=await transferAC(g)
  assert.deepEqual(record(intact).acAt,q.acAt)
  assert.equal(config(intact).kwh,pending?0:21)
  const payload=JSON.parse(await saveFile('free',{game:g,saved:12345}).text())
  for(const change of [{y:100},{y:.073},{x:120},{face:'balcony'},null]){
   const bad=reload(g)
   if(change)Object.assign(record(bad).acAt,change)
   else bad.plan.scenery=[{kind:'tree',face:'ground',x:-2.1,z:1.7,y:0,yaw:0,scale:1}]
   assert.equal(acSurvey(bad)('sbmaxac',2),null)
   if(!pending&&change)assert.ok(!spatialFromGame(bad)?.battery)
   assert.throws(()=>saveFile('free',{game:bad,saved:12345}))
   const altered=new Blob([JSON.stringify({...payload,game:bad})])
   assert.ok((await readSaveFile(altered,'free')).error)
   if(pending)assert.equal(retrofitStep(bad,'unread',0),false)
   assert.equal(restoreRetrofit(bad),false)
   assert.equal(bad.retrofit.invalid,true)
   assert.equal(bad.retrofit.order,null)
   assert.equal(bad.retrofit.history.length,0)
   assert.equal(config(bad).kwh,0)
  }
 }
})
test('A17E2 retains its paid site through new garden paving, PV wiring, delivery, transfer and BP7000 additions',async()=>{
 let g=maxACOrder()
 const at=g.retrofit.order.acAt
 g=await transferAC(g)
 assert.deepEqual(g.retrofit.order.acAt,at)
 finish(g)
 assert.deepEqual(g.retrofit.history[0].acAt,at)
 const tower=spatialFromGame(g).battery
 assert.deepEqual(acSite(tower),at)
 const cut=acPaving(g)
 assert.equal(cut(0,4,.849,.658),null)
 assert.deepEqual(cut(2,1.71,.4,.4),[])
 const pieces=cut(2,1.95,.849,.658)
 assert.ok(pieces.length&&pieces.every(t=>t.z-t.d/2>1.71+.552/2))
 const onPatio=reload(g)
 onPatio.retrofit.history[0].acAt.y+=.044
 assert.equal(acPaving(onPatio),null)
 assert.ok(startPanelPlan(g,'garden',2))
 const q=panelQuote(g)
 assert.ok(q?.ok,q?.reason)
 assert.deepEqual(spatialFromGame(previewRetrofit(g,q)).battery,tower)
 assert.ok(retrofitOrder(g,q.id,q))
 const legacy=reload(g)
 delete legacy.retrofit.history[0].acAt
 assert.deepEqual((await transferAC(legacy)).retrofit.history[0].acAt,at)
 g=await transferAC(g)
 finish(g)
 g=await transferAC(g)
 assert.equal(g.plan.count,4)
 assert.equal(config(g).kwh,21)
 assert.deepEqual(acSurvey(g)('sbmaxac'),tower)
 assert.deepEqual(spatialFromGame(g).battery,tower)
 const former=reload(g)
 delete former.retrofit.history[0].acAt
 const visible=spatialFromGame(former).battery
 assert.deepEqual(spatialFromGame(await transferAC(former)).battery,visible)
 const pack=acOffers(g).find(q=>q.id==='pack-bp7000')
 assert.deepEqual(pack.acAt,at)
 assert.ok(retrofitOrder(g,pack.id,pack))
 finish(g)
 g=await transferAC(g)
 const added=spatialFromGame(g).battery
 assert.deepEqual(acSite(added),at)
 assert.ok(added.h>tower.h)
 const damaged=reload(g)
 damaged.retrofit.history.at(-1).acAt.x+=1
 assert.equal(restoreRetrofit(damaged),false)
 assert.deepEqual(spatialFromGame(damaged).battery,tower)
})
test('A17E2 refuses a conflicting garden run or tree even when a free alternative bay exists',async()=>{
 const g=maxACOrder(2)
 finish(g)
 const tower=spatialFromGame(g).battery,balance=retrofitBudget(g)
 const panel=reload(g)
 assert.ok(startPanelPlan(panel,'garden',2))
 const q=panelQuote(panel)
 assert.equal(q.ok,false)
 assert.equal(q.reason,noACSpace)
 assert.equal(retrofitOrder(panel,q.id,q),false)
 assert.equal(retrofitBudget(panel),balance)
 assert.ok(beginScenery(g))
 g.phase='scenery'
 g.plan.scenery.push({kind:'tree',face:'ground',x:1.9,z:1.7,y:0,yaw:0,scale:1})
 assert.equal(acSurvey(g)('sbmaxac'),null)
 assert.deepEqual(spatialFromGame(g).battery,tower)
 assert.equal(finishScenery(g),false)
 assert.ok(finishScenery(g,false))
 g.phase='operation'
 assert.deepEqual(spatialFromGame(await transferAC(g)).battery,tower)
})
test('Old A17E2 saves without a bay recover once, including a pending purchase and a scenery draft',async()=>{
 const g=maxACOrder()
 const at=g.retrofit.order.acAt
 delete g.retrofit.order.acAt
 const pending=await transferAC(g)
 assert.deepEqual(pending.retrofit.order.acAt,at)
 finish(pending)
 delete pending.retrofit.history[0].acAt
 const recovered=await transferAC(pending)
 assert.deepEqual(recovered.retrofit.history[0].acAt,at)
 assert.ok(beginScenery(pending))
 pending.phase='scenery'
 delete pending.liveScenery.acAt
 pending.plan.scenery.push({kind:'tree',face:'ground',x:1.9,z:1.7,y:0,yaw:0,scale:1})
 assert.ok(restoreRetrofit(pending))
 assert.deepEqual(pending.retrofit.history[0].acAt,at)
 assert.equal(finishScenery(pending),false)
 Object.assign(pending.plan.scenery[0],{x:10,z:6})
 assert.ok(finishScenery(pending))
 pending.phase='operation'
 assert.deepEqual(acSite(spatialFromGame(await transferAC(pending)).battery),at)
})
test('A17E2 + BP7000 bundle, later pack-only delivery, restored meter and independent microinverter pair',()=>{
 let g=project('hmsmix',6)
 g.operation=newOperation(config(g),'civil')
 const saved=reload(g),balance=retrofitBudget(g)
 const act=key=>retrofitAction(g,'retrofit:'+key)
 act('open');act('category:storage');act('offer:sbmaxac')
 const bare=currentUpgradeQuote(g)
 assert.equal(bare.sku,'10005')
 assert.match(Buffer.from(materialList(g,bare)).toString('latin1'),/separat/)
 assert.equal(bare.meterId,'gen2')
 assert.deepEqual(meterOptions('sbmaxac'),['gen2','anker','pro','shelly'])
 act('meter:ir');act('packs:bp2700:1');act('packs:bp7000:6')
 assert.deepEqual(currentUpgradeQuote(g),bare)
 act('meter:pro');act('packs:bp7000:2')
 const first=currentUpgradeQuote(g)
 assert.deepEqual([first.extraPack,first.extraPacks,first.wh,first.cents,first.meterId,first.ship],
  ['bp7000',2,21000,148900+2*126634,'pro','pallet'])
 assert.deepEqual(first.parts.map(p=>p.price),[148900,126634,126634])
 assert.match(productLinks(g,first),/solarbank-max-ac-solo.*bp7000-erweiterungsakku/s)
 assert.match(retrofitView(g),/2 × Anker SOLIX BP7000/)
 assert.equal(retrofitOrder(g,first.id,bare),false)
 const copy=previewRetrofit(g,first)
 assert.equal(copy.plan.acPacks,2)
 assert.equal(config(g).kwh,0)
 assert.equal(installedMeter(g),'')
 act('buy:sbmaxac')
 assert.equal(g.retrofit.order.acPacks,2)
 finish(g)
 g=reload(g)
 assert.ok(restoreRetrofit(g))
 assert.equal(installedMeter(g),'Shelly Pro 3EM')
 assert.deepEqual(retrofitTowers(g),retrofitTowers(saved))
 assert.match(Buffer.from(operationReport(g)).toString('latin1'),/Shelly Pro 3EM.{0,12}separat/)
 const c=config(g)
 assert.deepEqual([c.kwh,c.watts,c.batteryLimitW,c.batteryChargeLimitW,c.dcChargeW],[21,800,800,3000,undefined])
 assert.match(c.model,/Solarbank Max AC.*2 × BP7000/)
 g.operation.stored=3.55
 act('open');act('category:storage');act('offer:pack-bp7000')
 const one=currentUpgradeQuote(g)
 act('packs:bp7000:4')
 assert.deepEqual(currentUpgradeQuote(g),one)
 act('packs:bp7000:3');act('meter:anker')
 const second=currentUpgradeQuote(g)
 assert.deepEqual([second.pack,second.quantity,second.sku,second.acPacks,second.meterId,second.parts.length,second.wh,second.cents],
  ['bp7000',3,'10014',5,undefined,3,42000,3*126634])
 assert.doesNotMatch(productLinks(g,second),/solarbank-max-ac-solo/)
 const pdf=Buffer.from(materialList(g,second)).toString('ascii')
 const msg=Buffer.from(pdf.match(/^%MPQUOTE1:([a-zA-Z0-9+/=]+)$/m)[1],'base64').toString('utf8')
 assert.match(msg,/3 × Anker SOLIX BP7000/)
 assert.equal(msg.match(/Shelly Pro 3EM/g)?.length,1)
 const estimate=comparisonEconomics(g,second)
 const live=quoteTest(g,second,true).live
 assert.equal(live.returnYear.cost,second.cents/100)
 assert.ok(Math.abs(estimate.annual-live.returnYear.delta)<.011)
 for(const [i,lane] of live.lanes.entries()){
  assert.equal(lane.error,'')
  assert.equal(lane.run.rig.cap,i?42:21)
  assert.equal(lane.run.rig.microPair.length,2)
  assert.deepEqual(lane.run.rig.units,{sbmaxac:1,bp7000:i?5:2})
 }
 act('buy:pack-bp7000')
 while(g.retrofit.order){
  g=reload(g)
  assert.ok(restoreRetrofit(g))
  assert.equal(config(g).kwh,21)
  assert.equal(g.operation.stored,3.55)
  assert.equal(retrofitBudget(g),balance-148900-5*126634)
  const o=g.retrofit.order
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
 assert.ok(restoreRetrofit(g))
 assert.equal(g.operation.stored,3.55)
 assert.equal(installedMeter(g),'Shelly Pro 3EM')
 assert.equal(config(g).kwh,42)
 assert.deepEqual(acOffers(g),[])
 for(const key of ['receipt','dev','built','cables','bends','tracks','loc'])assert.deepEqual(g[key],saved[key])
 const lab=normalize(fromGame(g,config(g),catalog),catalog)
 assert.equal(lab.rigs[0].pack,'bp7000:5')
 assert.equal(lab.meter,'Shelly Pro 3EM')
 assert.ok(Math.abs(lab.spatial.battery.h-1.731)<1e-6)
 const v=resolveScenario(lab,lab.rigs[0],catalog)
 assert.deepEqual([v.cap,v.chargeLimit,v.dischargeLimit,v.errors],[42,3000,800,[]])
 for(const key of ['acPacks','quantity','cents']){
  const corrupted=reload(g)
  corrupted.retrofit.history[1][key]++
  assert.equal(restoreRetrofit(corrupted),false)
  assert.equal(corrupted.plan.acPacks,2)
  assert.equal(config(corrupted).kwh,21)
 }
 const missingMeter=reload(g)
 delete missingMeter.retrofit.history[0].meterId
 assert.equal(restoreRetrofit(missingMeter),false)
 assert.equal(missingMeter.plan.acPacks,undefined)
 assert.equal(config(missingMeter).kwh,0)
})
test('Only valid BP7000 counts on A17E2 and no new PV connection or artificial 800 W gain for BDM-600X',()=>{
 for(const n of [null,'2',-1,1.5,6,NaN])assert.equal(acStorage('sbmaxac',n),null)
 assert.equal(acStorage('sf2400ac',1),null)
 const initial=project('bdm600x')
 assert.deepEqual(acOffers(initial).map(x=>x.id),['sbmaxac'])
 initial.retrofitCart={id:'sbmaxac',extraPack:'bp7000',extraPacks:5}
 const q=acOffers(initial)[0]
 assert.equal(q.cents,148900+126634*5)
 const g=previewRetrofit(initial,q)
 assert.ok(restoreRetrofit(g))
 assert.equal(g.dev,'bdm600x')
 const c=config(g),p=fromGame(g,c,catalog)
 const v=resolveScenario(p,p.rigs[0],catalog)
 assert.deepEqual([c.watts,c.kwh,v.i.id,v.ac,v.cap,v.dischargeLimit,v.errors],[600,42,'bdm600x',600,42,600,[]])
 assert.deepEqual(g.cables,initial.cables)
})
for(const [dev,count,ids] of [
 ['hms',2,['hms8002wb']],['hms4',4,['hms16004wb']],['hms2000',4,['hms20004wb']],
 ['hmsduo',8,['hms20004wb','hms20004wb']],['hmsmix',6,['hms20004wb','hms8002wb']],['bdm600x',2,['bdm600x']]
])test(dev+' retains the installed PV path and limits while lane B adds and removes a BP7000',()=>{
 const g=project(dev,count)
 assert.ok(retrofitOrder(g,'sbmaxac',acOffers(g).find(q=>q.id==='sbmaxac')))
 finish(g)
 const c=config(g)
 g.operation={...newOperation(c,'civil'),stored:6}
 const p=fromGame(g,c,catalog)
 p.home=[{type:'fridge',manual:true,on:true,w:4500,from:0,to:0}]
 const original=structuredClone({p,g})
 const live=createLiveCompare(p,catalog,g)
 const [a,b,d]=live.lanes,nep=dev==='bdm600x',pv=nep?600:800,max=nep?600:3500
 function check(lane,n,watts=pv){
  const v=lane.run.rig
  assert.equal(lane.error,'')
  assert.deepEqual((v.microPair||[v.i]).map(x=>x.id).sort(),ids)
  assert.deepEqual([v.acStorage,v.cap,v.ac,v.chargeLimit,v.dischargeLimit,lane.acWatts,lane.acMax],
   ['sbmaxac',7*(n+1),pv,watts>800?3500:3000,watts,watts,max])
  assert.deepEqual(v.units,n?{sbmaxac:1,bp7000:n}:{sbmaxac:1})
  assert.equal(lane.name.includes('BP7000'),n>0)
  assert.equal(lane.rig.installed,true)
  assert.equal(lane.p.acPacks??0,0)
 }
 check(b,0)
 assert.ok(live.change(1,'pack','bp7000:1'))
 check(b,1)
 const saved=normalize(reload({...p,rigs:live.editorRigs()}),catalog)
 const back=resolveScenario(saved,saved.rigs[1],catalog)
 assert.deepEqual([back.acStorage,back.cap,back.ac,back.microPair?.length??1,back.errors],['sbmaxac',14,pv,ids.length,[]])
 assert.equal(live.ac.apply(1,max+1),false)
 assert.equal(live.ac.request(1,max+1),null)
 assert.equal(live.ac.apply(1,3500),false)
 if(nep){
  assert.equal(live.ac.apply(1,800),false)
  assert.equal(live.ac.request(1,3500),null)
 }else{
  const approved=live.ac.sign(live.ac.request(1,3500))
  assert.match(approved.lines,/Eigener Stromkreis im Test/)
  assert.ok(live.ac.apply(1,3500,approved))
  check(b,1,3500)
  // With the PV inverter idle, only the separately approved battery can
  // cover this demand. Resetting the clock must not lose the signature.
  assert.equal(b.frame.trace.out,3500)
  assert.equal(a.frame.trace.out,800)
  if(dev==='hmsduo'){
   const restored=createLiveCompare(normalize(reload({...p,rigs:live.editorRigs()}),catalog),catalog,g,true)
   check(restored.lanes[1],1)
   assert.equal(restored.ac.current(1),undefined)
   assert.ok(live.setStart(2027,6,21,720))
   check(b,1,3500)
   assert.ok(b.frame.trace.pvAC<=800)
   assert.ok(Math.abs(b.frame.trace.ac-3500)<1e-8)
  }
 }
 const pending=live.ac.sign(live.ac.request(1,1200))
 assert.ok(live.change(1,'pack',''))
 assert.equal(live.ac.current(1),undefined)
 assert.equal(live.ac.apply(1,1200,pending),false)
 check(b,0);check(a,0);check(d,0)
 assert.deepEqual({p,g},original)
})
test('UE5 imports a separate A17E2 from the snapshot without inventing a PV tower or requiring a saved lab rig',()=>{
 for(const [dev,limit,n] of [['hms',800,0],['hms4',800,2],['bdm600x',600,5],['hmsmix',800,3]]){
  const pair=dev==='hmsmix'
  const wp=dev==='bdm600x'?250:500,count=pair?6:dev==='hms4'?4:2
  const anchor={x:1,y:.3,z:.5,w:.331,h:.18,d:.041}
  const battery={x:2,y:.07,z:.5,w:.67,h:.356+.275*n,d:.325}
  const spatial={site:'garden',house:{},device:anchor,battery,outlet:{x:1,y:.4,z:0},
   panels:Array.from({length:count},(_,x)=>({x,y:.6,z:2,w:1.9,h:1.1,wp}))}
  if(pair)spatial.rig={microPair:true,primary:'hms2000',secondary:'hms',second:{...anchor,x:.5},
   hosts:[0,0,0,0,1,1],localPorts:[1,2,3,4,1,2]}
  const raw={version:'solar-lab/1',origin:'UE5',dev,limit,spatial,site:spatial.site,
   panels:spatial.panels.map(({wp})=>({wp})),acStorage:'sbmaxac',acPacks:n,meter:'Shelly 3EM'}
  const p=normalize(reload(normalize(raw,catalog)),catalog)
  assert.equal(p.meter,raw.meter)
  assert.equal(p.spatial.battery.h,battery.h)
  assert.equal(p.rigs[0].pack,n?'bp7000:'+n:undefined)
  assert.equal(p.spatial.rig?.pack,undefined)
  const v=resolveScenario(p,p.rigs[0],catalog)
  assert.deepEqual([v.acStorage,v.cap,v.ac,v.chargeLimit,v.dischargeLimit,v.errors],['sbmaxac',7*(n+1),limit,3000,limit,[]])
  if(pair)assert.equal(v.microPair.length,2)
 }
})
