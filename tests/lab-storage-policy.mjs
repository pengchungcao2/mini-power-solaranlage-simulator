import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay,deviceCents} from '../src/purchase.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {retrofitOptions,swapQuote,previewRetrofit,retrofitOrder,retrofitStep,retrofitBudget,retrofitSpent,restoreRetrofit} from '../src/retrofit.js'
import {investmentCents} from '../src/economics.js'
import catalog from '../src/lab-home-catalog.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {fromGame,newRig,defaultLab,normalize} from '../src/lab-project.js'
import {quoteTest} from '../src/lab-upgrade-quote.js'
import {compare} from '../src/lab-energy.js'
import {conditions} from '../src/lab-view.js'
import {liveView} from '../src/lab-live-ui.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' ≠ '+y)
const copy=g=>fromGame(g,config(g),catalog)
const option=(g,id)=>retrofitOptions(g).find(q=>q.id===id)
function house(dev='solix'){
 const plan={...defaultPlan('garden'),count:4,budget:50000,width:9,depth:6,rate:.38,demand:2400}
 ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:[3,3,3,3]})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 assert.ok(receipt)
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[4,3,2,1]}
 g.operation={...newOperation({...config(g),weather:'clear'}),autoEvents:false}
 return g
}
function buy(g,q){
 const initial=investmentCents(g),stored=g.operation.stored
 assert.ok(retrofitOrder(g,q.id,q))
 assert.equal(retrofitBudget(g),q.left)
 assert.equal(investmentCents(g),initial)
 assert.equal(retrofitSpent(g),initial+q.cents)
 let limit=20
 while(g.retrofit.order&&limit-->0)assert.ok(retrofitStep(g,g.retrofit.order.phase,g.retrofit.order.connected))
 assert.equal(g.retrofit.order,null)
 assert.equal(retrofitBudget(g),q.left)
 assert.equal(investmentCents(g),initial+q.cents)
 assert.equal(g.operation.stored,stored)
 const restored=JSON.parse(JSON.stringify(g))
 assert.ok(restoreRetrofit(restored))
 assert.equal(investmentCents(restored),initial+q.cents)
 return restored
}

test('Pausing storage is respected by the price card, both purchase columns and the commissioned meter',()=>{
 const g=house()
 g.operation.stored=1.27
 const q=option(g,'pack-bp2700')
 const normal=quoteTest(g,q)
 assert.ok(normal.delta>0)
 g.settings={mode:'backup',reserve:.1,backupReserve:.9}
 const backup=quoteTest(g,q)
 assert.ok(backup.delta<normal.delta)
 g.settings.mode='direct'
 const prior=structuredClone(g)
 const card=quoteTest(g,q)
 assert.equal(card.delta,0)
 assert.equal(card.payback,null)
 assert.equal(card.firstYear,-608)
 const {source,live}=quoteTest(g,q,true)
 assert.equal(live.returnYear,card)
 assert.equal(live.days,366)
 assert.equal(live.lanes[0].euros,live.lanes[1].euros)
 for(const x of live.lanes){
  near(x.stored,1.27)
  near(x.locked,x.stored)
 }
 assert.match(liveView({p:source,liveTest:live,camera:{view:'battery'}}),/Speicher pausiert/)
 assert.deepEqual(g,prior)
 const after=buy(structuredClone(g),q)
 const a=structuredClone(g)
 for(const t of [a,after]){
  liveMeter({...config(t),...t.settings},t.operation).advance(365*1440)
  near(t.operation.stored,1.27)
  assert.equal(t.operation.charged+t.operation.discharged,0)
 }
 near(a.operation.used,after.operation.used)
})

test('Backup uses the active floor, not the slider alone, and never creates charge',()=>{
 const g=house()
 g.operation.stored=1.27
 for(const [reserve,target,pct] of [[.1,undefined,80],[.1,0,10],[.6,.4,60],[.1,1.1,90]]){
  g.settings={mode:'backup',reserve,backupReserve:target}
  near(copy(g).reserve,pct)
 }
 const p=copy(g)
 const live=createLiveCompare(p,catalog,g)
 assert.ok(live.change(1,'pack','bp5000:5'))
 assert.ok(live.change(2,'bat',''))
 const [a,b,c]=live.lanes
 near(b.capacity,27.808)
 near(b.run.rig.usable,2.7808)
 for(const x of [a,b])near(x.locked,1.27)
 assert.equal(c.capacity+c.locked+c.stored,0)
 const html=liveView({p,liveTest:live,camera:{view:'battery'}})
 assert.match(html,/Reserve 1,27 kWh/)
 live.jump('year')
 for(const x of [a,b])near(x.locked,Math.min(x.stored,x.capacity*.9))
 assert.equal(c.locked,0)
 const edited=normalize({...p,reserve:20},catalog)
 near(createLiveCompare(edited,catalog,g).lanes[0].locked,2.688*.2)
 assert.equal(g.settings.backupReserve,1.1)
})

test('An AC companion has its own reserve and follows the same pause across a test file round trip',()=>{
 const r={...newRig('hms8002wb','streamultra'),group:'52918717776219'}
 const p={...defaultLab(catalog),weather:'clear',reserve:80,rigs:[r]}
 const game={operation:{year:2028,month:4,date:29,minute:0,stored:0}}
 const live=createLiveCompare(p,catalog,game)
 live.setSpeed(3600)
 live.tick(17)
 const a=live.lanes[0]
 assert.ok(a.stored>a.locked)
 assert.equal(a.frame.trace.secondary,0)
 near(a.locked,1.92*.8)
 const paused=normalize(JSON.parse(JSON.stringify({...p,storageMode:'direct'})),catalog)
 assert.match(conditions({p:paused}),/value="direct" selected>Speicher pausiert/)
 const held=createLiveCompare(paused,catalog,{operation:{...game.operation,stored:3.64}})
 held.jump('year')
 near(held.lanes[0].stored,3.64)
 near(held.lanes[0].locked,3.64)
 const run=compare(paused,catalog).runs[0]
 assert.equal(run.year.charge+run.year.out,0)
 assert.ok(run.high<1e-8)
 const resumed=normalize({...paused,storageMode:'auto'},catalog)
 assert.ok(compare(resumed,catalog).runs[0].year.out>0)
})

test('All purchasable single-head stacks from zero to the last slot bill exactly once',()=>{
 const cases=[['solix','bp2700',5,2688,60800],['solix','bp5000',5,5024,97900],
  ['solix4','bp2700',5,2688,60800],['solix4','bp5000',5,5024,97900],
  ['hiAC','hb4020s',3,4020,69900],['hiX','hb4020s',3,4020,69900],
  ['zen','ab2000l',5,1920,39900],['eco5','stream5000',2,5024,119900]]
 for(const [dev,pack,max,wh,cost] of cases){
  let g=house(dev)
  const initial=investmentCents(g),head=config(g).kwh
  for(let n=0;n<=max;n++){
   const invested=initial+n*cost
   assert.equal(investmentCents(g),invested)
   assert.equal(retrofitBudget(g),5000000-invested)
   near(config(g).kwh,head+n*wh/1000)
   const p=copy(g)
   assert.equal(p.spent,invested/100)
   const q=option(g,'pack-'+pack)
   if(n===max){assert.equal(q,undefined);break}
   assert.equal(q.cents,cost)
   const preview=previewRetrofit(g,q)
   assert.equal(investmentCents(g),invested)
   g=buy(g,q)
   assert.deepEqual(copy(g),copy(preview))
  }
 }
})

test('The original micro receives one trade-in credit across replacement and follow-up pack orders',()=>{
 const g=house('hms4')
 g.loc=2
 g.retrofitCart={id:'swap-solix',extraPack:'bp2700',extraPacks:2}
 const q=swapQuote(g,'solix')
 assert.ok(q.ok,q.reason)
 assert.equal(q.credit,Math.floor(deviceCents('hms4')/2))
 assert.equal(q.cents,deviceCents('solix')+2*60800-q.credit)
 const after=buy(g,q)
 assert.ok(!retrofitOptions(after).some(x=>x.kind==='swap'))
 after.retrofitCart={id:'pack-bp2700',quantity:3}
 const next=option(after,'pack-bp2700')
 assert.equal(next.cents,3*60800)
 const {live}=quoteTest(after,next,true)
 const complete=buy(after,next)
 const test=createLiveCompare(copy(complete),catalog,complete)
 test.jump('year')
 assert.equal(test.lanes[0].euros,live.lanes[1].euros)
 assert.equal(test.lanes[0].capacity,16.128)
 assert.equal(investmentCents(complete),g.receipt.cents+q.cents+next.cents)
})
