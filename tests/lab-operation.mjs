import test from 'node:test'
import assert from 'node:assert/strict'
import {config,defaultPlan} from '../src/rules.js'
import {simulate} from '../src/energy.js'
import {storageLoss,nextStorage} from '../src/operation.js'
import {acRetrofits} from '../src/ac-retrofit.js'
import {upgradeOverview} from '../src/lab-upgrade.js'
import {ensure} from '../src/layout.js'
import {newOperation,liveMeter,resetOperation,operationYearDays,minuteBalance} from '../src/operation.js'
import {quote,pay} from '../src/purchase.js'
import {previewRetrofit,retrofitOptions} from '../src/retrofit.js'
import {quoteTest,quoteFigures} from '../src/lab-upgrade-quote.js'
import {upgradeFigures} from '../src/economics-ui.js'
import {operationEconomics,comparisonEconomics,planEconomics} from '../src/economics.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import catalog from '../src/lab-home-catalog.js'
import {addItem,enterHome} from '../src/room-plan.js'

const near=(x,y)=>assert.ok(Number.isFinite(x)&&Math.abs(x-y)<1e-7,x+' ≠ '+y)
function house(dev='solix',count=4){
 const plan={...defaultPlan('garden'),count,width:9,depth:6,rate:.38,demand:2400,budget:50000}
 ensure(plan)
 const g={plan,dev,phase:'operation',ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:plan.layout.map((x,i)=>count-i)}
 const offer=quote(g.plan,g.dev,{complete:true,net:6,dc:Array(count).fill(3)})
 offer.checked=true
 g.receipt=pay({...g,phase:'order',planning:true,offer})
 assert.ok(g.receipt)
 g.operation={...newOperation(config(g),'civil'),autoEvents:false}
 return g
}
const live=g=>createLiveCompare(fromGame(g,config(g),catalog),catalog,g)
const meter=g=>liveMeter({...config(g),...g.settings},g.operation)
function same(lane,g){
 const s=g.operation
 near(lane.stored,s.stored)
 near(lane.kWh,s.ac)
 near(lane.euros,s.used*g.plan.rate)
 near(lane.frame.bill,s.grid*g.plan.rate)
 for(const [x,y] of [['used','used'],['load','load'],['grid','grid'],['feed','feed'],['charge','charged'],['out','discharged'],['loss','loss']]){
  near(lane.frame[x],s[y])
 }
 near(lane.kWh+s.initialStored,lane.frame.used+lane.frame.feed+lane.frame.loss+lane.stored)
}

test('A real leap anniversary reconciles the price card, commissioned proposal and both operational cash ledgers',()=>{
 const g=house()
 const plan=planEconomics(g,g.receipt)
 assert.equal(plan.days,366)
 near(plan.annual,operationEconomics(g).annual)
 Object.assign(g.operation,{weather:'clear',initialStored:1.27,stored:1.27})
 const q=retrofitOptions(g).find(x=>x.id==='pack-bp2700')
 const proposed=previewRetrofit(g,q)
 const estimate=comparisonEconomics(g,q),snapshot=structuredClone(g)
 const price=quoteFigures(g,q)
 const html=upgradeFigures(g,q)
 assert.match(html,/Anlagentest · 366 Tage/)
 assert.match(html,/Dauerbetrieb · 366 Tage/)
 const l=quoteTest(g,q,true).live
 assert.deepEqual(g,snapshot)
 assert.equal(price.days,366)
 assert.equal(l.elapsed,366*1440)
 assert.equal(l.operating,true)
 const [a,b]=l.lanes
 near(a.euros,estimate.before)
 near(b.euros,estimate.after)
 near(b.euros-a.euros,estimate.annual)
 assert.equal(price.delta,(Math.round(b.euros*100)-Math.round(a.euros*100))/100)
 for(const [i,t] of [g,proposed].entries()){
  const m=meter(t)
  m.advance(365*1440)
  assert.deepEqual([t.operation.month,t.operation.date],[4,31])
  m.advance(1440)
  assert.deepEqual([t.operation.year,t.operation.month,t.operation.date],[2028,5,1])
  same(l.lanes[i],t)
  const e=operationEconomics(t)
  near(e.years,1)
  near(e.annual,e.saved)
  near(e.net,e.saved-e.investment)
  near(e.payback,e.investment/e.annual)
  near(e.projection.months.reduce((sum,m)=>sum+m.saved,0),e.annual)
 }
})

test('Minute-by-minute clocks and active appliances follow the same meter on Feb 28, Feb 29 and March 1',()=>{
 const g=house()
 enterHome(g.operation,g.plan)
 Object.assign(addItem(g.operation,'dish'),{program:true,from:1439,to:2,watts:920})
 assert.ok(resetOperation(g,2028,2,28,1437))
 Object.assign(g.operation,{paused:false,autoEvents:false})
 const l=live(g),m=meter(g),s=g.operation
 l.setPeriod(3)
 l.setSpeed(600)
 for(let i=0;i<1450;i++){
  const a=l.lanes[0],x=m.read().net
  assert.deepEqual([l.year,l.month,l.date,l.minute],[s.year,s.month+1,s.date,s.minute])
  near(a.watts,x.pv)
  near(a.frame.trace.load,x.demand)
  near(a.frame.trace.charge,x.charge)
  near(a.frame.trace.out,x.discharge)
  same(a,g)
  m.advance(1)
  l.tick(.1)
 }
 assert.equal(l.date,1)
 assert.equal(l.month,3)
})

test('The year after a Feb 29 start ends on Feb 28 at the same minute, with no free full day',()=>{
 const g=house('hiAC')
 assert.equal(resetOperation(g,2100,2,29,1),false)
 assert.ok(resetOperation(g,2028,2,29,735))
 Object.assign(g.operation,{paused:false,autoEvents:false,weather:'cloudy'})
 const l=live(g)
 assert.equal(operationYearDays(g.operation),365)
 l.jump('year')
 meter(g).advance(365*1440)
 assert.deepEqual([l.year,l.month,l.date,l.minute],[2029,2,28,735])
 assert.deepEqual([g.operation.month,g.operation.date,g.operation.minute],[1,28,735])
 same(l.lanes[0],g)
 near(operationEconomics(g).annual,l.lanes[0].euros)
})

test('Old appliance switches and date-free saves keep the legacy ledger. Independent lab files stay independent',()=>{
 const g=house()
 delete g.operation.year
 delete g.operation.calendar
 g.operation.active=['tv','fridge','fan']
 const p=fromGame(g,config(g),catalog),l=createLiveCompare(p,catalog,g)
 const q=retrofitOptions(g).find(x=>x.id==='pack-bp2700')
 assert.match(upgradeFigures(g,q),/Dauerbetrieb · 365 Tage/)
 assert.equal(operationEconomics(g).projection.days,365)
 for(let i=0;i<52;i++)l.jump(7)
 l.jump(1)
 meter(g).advance(365*1440)
 same(l.lanes[0],g)
 near(operationEconomics(g).annual,l.lanes[0].euros)
 assert.equal(createLiveCompare(normalize(p,catalog),catalog).operating,false)
 assert.ok(l.setWeather('dwd2022'))
 assert.equal(l.operating,false)
 assert.ok(l.setWeather('normal'))
 assert.equal(l.operating,true)
})

test('Comparison caching reacts to weather, schedules, policy, leap calendar and suspended or invalid offers',()=>{
 const g=house(),q=retrofitOptions(g).find(x=>x.id==='pack-bp2700')
 const first=quoteTest(g,q)
 assert.equal(quoteTest(g,q),first)
 g.operation.active=['fridge']
 const second=quoteTest(g,q)
 assert.notDeepEqual(first.savings,second.savings)
 g.operation.weather='snow'
 assert.notDeepEqual(second.savings,quoteTest(g,q).savings)
 g.settings={mode:'direct'}
 assert.equal(quoteTest(g,q).delta,0)
 g.operation.year=2028
 assert.equal(quoteTest(g,q).days,365)
 assert.equal(quoteTest(g,{...q,cents:q.cents+1}),null)
 g.operation.fault='outage'
 assert.equal(quoteTest(g,q),null)
})

test('A full DC store must stay full in surplus instead of alternating charge and discharge under high demand',()=>{
 const c=config(house('solix4')),balance=minuteBalance(c)
 const x=balance(652.848271,349.070071,937.794745,c.kwh)
 assert.equal(x.discharge,0)
 assert.equal(x.charge,0)
 near(x.grid,x.demand-x.used)
 assert.ok(balance(652.848271,0,937.794745,c.kwh).discharge>0)
})

test('Only converted AC surplus charges an addition. Loss, clipping and reserve stay on the correct side of the meter',()=>{
 const origin=house('hms4',4)
 const cycles={streamac5000:.80,sf2400ac:.84,sf2400acplus:.845,sbmaxac:.835}
 const offers=retrofitOptions(origin).filter(o=>o.kind==='ac')
 assert.equal(offers.length,4)
 for(const q of offers){
  const c=config(previewRetrofit(origin,q)),balance=minuteBalance(c)
  const rte=cycles[q.id],limit=c.watts
  assert.equal(limit,800)
  assert.equal(c.dcInputW,undefined)
  assert.equal(c.dcChargeW,undefined)
  near(c.batteryEta**2,rte)
  assert.equal(acRetrofits[q.id].cycle,rte)
  const initial=c.kwh*c.reserve,charge=balance(756,1500,156,initial)
  assert.deepEqual([charge.pv,charge.charge,charge.used,charge.feed],[756,600,156,0])
  const filled=nextStorage(c.kwh,initial,charge)
  near(filled-initial,.01*Math.sqrt(rte))
  const out=balance(0,0,800,filled)
  near(out.discharge,600*rte)
  near(storageLoss(charge)+storageLoss(out),.01*(1-rte))
  near(nextStorage(c.kwh,filled,out),initial)
  assert.equal(out.pv,0)
  assert.equal(out.feed,0)
  const full=balance(756,1500,1600,c.kwh)
  near(full.discharge,44)
  near(full.used,800)
  near(full.grid,800)
  near(balance(756,1500,0,c.kwh).feed,756)
  near(minuteBalance({...c,mode:'direct'})(756,0,0,0).charge,0)
  const cut=balance(756,1500,900,c.kwh,true)
  // The A17E2 backup outlet has its own rating. Its grid connection
  // still shares the original 800 W limit tested above.
  const backup=q.id==='sbmaxac'?900:800
  assert.deepEqual([cut.pv,cut.feed,cut.grid,cut.charge,cut.discharge,cut.shortfall],[0,0,0,0,backup,900-backup])
 }
})

test('AC quotes and operating bills agree for one or two original microinverters and keep their original PV yield',()=>{
 for(const [dev,count,id] of [['hms',2,'streamac5000'],['hmsmix',6,'sf2400ac'],['hmsduo',8,'sf2400acplus'],['hms4',4,'sbmaxac']]){
  const g=house(dev,count),q=retrofitOptions(g).find(o=>o.id===id)
  const initial=structuredClone(g),next=previewRetrofit(g,q)
  const c=config(next),estimate=comparisonEconomics(g,q),live=quoteTest(g,q,true).live
  const [before,after]=live.lanes
  assert.deepEqual(g,initial)
  assert.equal(next.dev,g.dev)
  assert.equal(next.plan.acStorage,id)
  assert.equal(next.operation.stored,0)
  assert.equal(after.run.rig.acStorage,id)
  assert.equal(after.run.rig.route,'ac')
  assert.equal(after.rig.inv,before.rig.inv)
  if(count>4)assert.deepEqual(after.run.rig.microPair,before.run.rig.microPair)
  if(id==='sf2400ac')assert.deepEqual(after.run.rig.units,{ab3000x:1})
  const restored=normalize(fromGame(next,c,catalog),catalog)
  assert.equal(restored.rigs[0].bat,id)
  assert.match(upgradeOverview(live),/AC-Rundlauf/)
  near(before.kWh,after.kWh)
  near(simulate(config(g)).year.pv,simulate(c).year.pv)
  assert.ok(after.frame.charge>0&&after.frame.out>0&&after.frame.grid<before.frame.grid)
  meter(next).advance(live.days*1440)
  same(after,next)
  near(estimate.after,operationEconomics(next).annual)
  near(estimate.annual,after.euros-before.euros)
  near(estimate.cost,acRetrofits[id].price)
 }
})
