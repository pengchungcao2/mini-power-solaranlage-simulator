import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation,liveMeter,resetOperation} from '../src/operation.js'
import {enterHome,makeItem} from '../src/room-plan.js'
import {retrofitOptions,retrofitOrder,retrofitStep,retrofitSpent,startPanelPlan,panelQuote,tigoOrder,tigoQuote} from '../src/retrofit.js'
import {planEconomics,operationEconomics,currentEconomics,comparisonEconomics,investmentCents} from '../src/economics.js'

const close=(a,b)=>assert.ok(Number.isFinite(a)&&Math.abs(a-b)<1e-6,a+' ≠ '+b)
const option=(g,id)=>retrofitOptions(g).find(q=>q.id===id)
function house(dev='hms',count=2){
 const plan={...defaultPlan('garden'),count,width:9,depth:6}
 ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 assert.ok(receipt)
 const g={plan,dev,receipt,phase:'operation',ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:plan.layout.map((_,i)=>i+1)}
 g.operation=newOperation(config(g))
 enterHome(g.operation,plan)
 return g
}
function install(g,o){
 assert.ok(o?.ok)
 const before=structuredClone(g),d=comparisonEconomics(g,o)
 assert.deepEqual(g,before)
 assert.equal(d.cost,o.cents/100)
 close(d.annual,d.after-d.before)
 close(d.net,d.annual-d.cost)
 close(d.loadBefore,d.loadAfter)
 close(d.before,operationEconomics(g).annual)
 if(d.annual>=.005)close(d.payback,d.cost/d.annual)
 else assert.equal(d.payback,null)
 const invested=investmentCents(g)
 if(o.kind==='tigo')assert.ok(tigoOrder(g,o))
 else{
  assert.ok(retrofitOrder(g,o.id))
  assert.equal(investmentCents(g),invested)
  assert.equal(operationEconomics(g).reserved,d.cost)
  const pending=g.retrofit.order
  for(let i=0;i<16&&g.retrofit.order;i++)assert.ok(retrofitStep(g,pending.phase,pending.connected))
  assert.equal(g.retrofit.order,null)
 }
 assert.equal(investmentCents(g),invested+o.cents)
 assert.equal(investmentCents(g),retrofitSpent(g))
 close(d.after,operationEconomics(g).annual)
 return d
}
test('planning and operation value the whole invoice and forecast the same non-leap year as the running meter',()=>{
 const g=house('solix4'),s=g.operation
 const planning=planEconomics({...g,built:g.built.map(()=>null)},g.receipt)
 const r=operationEconomics(g)
 assert.equal(planning.cost,g.receipt.cents/100)
 close(planning.annual,r.annual)
 close(r.payback,r.investment/r.annual)
 assert.deepEqual([r.net,r.saved,r.years,r.paid],[-r.investment,0,0,false])
 assert.ok(resetOperation(g,2029,12,31,757))
 s.paused=false;s.weather='clear';s.stored=s.initialStored=1.25
 s.active=['fridge']
 Object.assign(s.home.find(a=>a.id==='washer'),{program:true,from:1381,to:113})
 const projection=operationEconomics(g)
 const meter=liveMeter(config(g),s)
 // Service incidents are outside the steady-operation forecast. Count the
 // whole year in 5-day blocks without firing the optional service tutorial.
 for(let i=0;i<73;i++){
  s.days=0
  meter.advance(5*1440)
  assert.equal(s.fault,null)
 }
 close(s.used*g.plan.rate,projection.annual)
 assert.ok(s.charged>0&&s.discharged>0)
})

test('trade-in is applied once, packs and a second inverter match independently commissioned systems',()=>{
 const g=house()
 const q=option(g,'swap-solix')
 assert.ok(q.credit>0)
 const swap=install(g,q)
 close(swap.cost,(q.price-q.credit)/100)
 const bp=install(g,option(g,'pack-bp2700'))
 assert.ok(Number.isFinite(bp.annual))
 install(g,option(g,'parallel-solix'))
 const other=house('solix4',4)
 install(other,option(other,'pack-bp5000'))
})

test('new PV and Tigo estimates include the placement and optimizers without mutating the quote',()=>{
 const g=house('hms',1)
 assert.ok(startPanelPlan(g,'garden',1))
 const d=install(g,panelQuote(g))
 assert.ok(d.annual>0)
 const hit=house('hit10',5)
 hit.cables.fill(1)
 hit.built[2].shade=.58
 const tigo=install(hit,tigoQuote(hit,[2]))
 assert.ok(tigo.annual>0)
})

test('an additional appliance changes both avoided purchases and the actual annual bill',()=>{
 const g=house(),item={...makeItem('washer',0,0,0,'extra'),program:true,from:720,to:780}
 const d=comparisonEconomics(g,{kind:'appliance',item,cents:0})
 close(d.loadAfter-d.loadBefore,365*.55)
 close(d.extraBill+d.annual,365*.55*g.plan.rate)
 assert.equal(d.payback,null)
 g.operation.home.push(item)
 assert.deepEqual(comparisonEconomics(g,{kind:'appliance',item,cents:0}),d)
 item.watts=1100
 const revised=comparisonEconomics(g,{kind:'appliance',item,cents:0})
 close(revised.loadAfter-revised.loadBefore,365*1.1)
})

test('actual payback is recorded at the meter crossing and resets when investment changes',()=>{
 const g=house(),s=g.operation,c=config(g)
 s.minute=720;s.days=3;s.used=investmentCents(g)/100/c.rate-.00001
 liveMeter(c,s,investmentCents(g)).advance(1)
 const e=operationEconomics(g)
 assert.ok(e.paid&&e.net>0)
 assert.equal(e.paybackDay,4)
 assert.equal(e.remaining,0)
 assert.equal(operationEconomics(JSON.parse(JSON.stringify(g))).paybackDay,4)
 liveMeter(c,s,investmentCents(g)+10000)
 assert.equal(s.paybackDay,undefined)
 const early={day:4,investment:investmentCents(g)/100}
 const upgraded=()=>currentEconomics(JSON.parse(JSON.stringify(s)),c.rate,s.paybackCents,0)
 assert.deepEqual(upgraded().firstPayback,early)
 liveMeter(c,s,investmentCents(g)+12000)
 assert.deepEqual(upgraded().firstPayback,early)
 assert.equal(currentEconomics(s,c.rate,investmentCents(g)+10000,0).payback,null)
 assert.ok(resetOperation(g,2028,6,9,451))
 assert.equal(s.firstPayback,undefined)
 assert.deepEqual(s.start,{year:2028,month:5,date:9,minute:451})
 assert.deepEqual([s.charged,s.discharged,s.used],[0,0,0])
})

test('missing receipts, corrupted amounts and nonpositive savings never invent a payback',()=>{
 const g=house()
 const q=option(g,'swap-solix')
 for(const cents of [NaN,-1,Infinity]){
  assert.equal(comparisonEconomics(g,{...q,cents}),null)
  assert.equal(planEconomics(g,{...g.receipt,cents}),null)
 }
 assert.equal(comparisonEconomics(g,{...q,ok:false}),null)
 delete g.receipt
 const s=g.operation
 delete s.start;delete s.charged;delete s.discharged
 const e=operationEconomics(g)
 assert.deepEqual([e.investment,e.net,e.paid,e.payback],[null,null,null,null])
 liveMeter(config(g),s).advance(5)
 assert.equal(s.charged,undefined)
 assert.equal(s.discharged,undefined)
})
