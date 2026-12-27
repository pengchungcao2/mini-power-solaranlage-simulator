import {test} from 'node:test'
import {dayModel} from '../src/energy.js'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {devicesFor,device,supports,config,defaultPlan,legacyRig} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {stringMap} from '../src/wiring.js'
import {quote,pay,restoreOffer} from '../src/purchase.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {retrofitBudget,retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,startPanelPlan,panelQuote} from '../src/retrofit.js'
import {playable} from '../src/game-saves.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {resolveScenario} from '../src/lab-fleet.js'

const copy=x=>JSON.parse(JSON.stringify(x))
function setup(dev,count){
 const plan={...defaultPlan('pitch'),count,flow:1}
 fitQuantity(plan);ensure(plan)
 const lengths={complete:true,net:6,dc:Array(count).fill(5)}
 const cables=count>4?stringMap(count,dev).map(n=>n+1):plan.layout.map((_,i)=>i+1)
 const offer=quote(plan,dev,lengths)
 return {phase:'order',planning:true,plan,dev,cables,offer,built:plan.layout.map(x=>({model:x.model,shade:0})),assemblyVersion:3,ac:true,checked:true,tracks:[],bends:[],loc:1}
}
function installed(dev,count){
 const g=setup(dev,count)
 g.offer.checked=true
 g.receipt=pay(g)
 assert.ok(g.receipt)
 g.phase='operation';g.planning=false
 g.operation=newOperation(config(g))
 return g
}
function commission(g){
 for(let i=0;i<24&&g.retrofit.order;i++){
  const o=g.retrofit.order
  assert.ok(restoreRetrofit(copy(g)))
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
 assert.equal(g.retrofit.order,null)
 assert.ok(restoreRetrofit(copy(g)))
}
const specs=[
 ['sxt500','sxt500','sxtb500',4,8,129900,5024,99900,5024,2500,2400,800],
 ['sxt500pro','sxt500pro','sxtb500',4,8,134900,5024,99900,5024,2500,2400,2400],
 ['sf2400pro','sf2400pro','ab3000l',1,4,64900,2400,46900,2880,3000,2400,2400],
 ['zen','sf800pro2','ab2000l',1,4,47900,1920,39900,1920,2640,1440,800]
]
for(const [id,model,pack,lo,hi,cents,wh,packCost,extra,dcInputW,dcChargeW,ac] of specs){
 test(id+' · panel bounds, checkout, bank wiring, no workshop fee',()=>{
  assert.equal(device(id).price,0)
  for(let n=1;n<=12;n++){
   const g=setup(id,n),ok=n>=lo&&n<=hi
   assert.equal(devicesFor(g.plan).includes(device(id)),ok)
   assert.equal(supports(g.plan,device(id)),ok)
   assert.equal(!!g.offer,ok)
   if(!ok)continue
   assert.equal(g.offer.items.find(a=>a.group===2&&!a.meter).cents,cents)
   assert.equal(g.offer.items.find(a=>a.branch)?.qty??0,Math.max(0,n-4))
   assert.equal(g.offer.items.filter(a=>a.meter).length,1)
   assert.equal(legacyRig(g.plan,id),null)
   if(n>4){
    assert.deepEqual(g.offer.lengths.mppt,g.cables)
    assert.equal(config(g).inputLimitW,625)
    assert.equal(quote(g.plan,id,{...g.offer.lengths,mppt:Array(n).fill(1)}),null)
   }
  }
 })
 test(id+' · five additional batteries, replay, energy and independent live test',()=>{
  const g=installed(id,hi),balance=retrofitBudget(g)
  const c=config(g)
  assert.deepEqual([c.watts,c.kwh,c.dcInputW,c.dcChargeW],[800,wh/1000,dcInputW,dcChargeW])
  const initial=fromGame(g,c,catalog)
  assert.equal(initial.rigs[0].bat,model)
  const first=createLiveCompare(initial,catalog,g)
  assert.equal(first.lanes[0].acMax,ac)
  if(ac>800){
   assert.equal(first.ac.apply(1,ac),false)
   assert.ok(first.ac.apply(1,ac,first.ac.sign(first.ac.request(1,ac))))
   assert.equal(first.lanes[1].run.rig.ac,ac)
   assert.equal(config(g).watts,800)
  }
  liveMeter(c,g.operation).advance(1440)
  assert.ok(g.operation.ac>0)
  const stored=g.operation.stored
  g.retrofitCart={id:'pack-'+pack,quantity:5}
  const q=retrofitOptions(g).find(o=>o.id===g.retrofitCart.id)
  assert.equal(q.cents,5*packCost)
  assert.ok(retrofitOrder(g,q.id,q))
  assert.equal(config(g).kwh,c.kwh)
  commission(g)
  assert.equal(config(g).kwh,(wh+5*extra)/1000)
  assert.equal(config(g).dcChargeW,dcChargeW)
  assert.equal(g.operation.stored,stored)
  assert.equal(retrofitBudget(g),balance-5*packCost)
  assert.ok(!retrofitOptions(g).some(o=>o.kind==='pack'||o.kind==='panel'&&o.ok))
  const reload=copy(g)
  assert.ok(playable(reload,'free'))
  assert.ok(restoreRetrofit(reload))
  const p=normalize(copy(fromGame(reload,config(reload),catalog)),catalog)
  const v=resolveScenario(p,p.rigs[0],catalog)
  assert.equal(v.cap,config(g).kwh)
  assert.deepEqual(v.units,{[model]:1,[pack]:5})
  const live=createLiveCompare(p,catalog,reload)
  assert.equal(live.lanes[0].pack.value,pack+':5')
  assert.ok(live.change(2,'pack',pack+':1'))
  assert.equal(live.lanes[2].capacity,(wh+extra)/1000)
  assert.equal(live.lanes[0].capacity,v.cap)
  assert.equal(live.lanes[2].acWatts,800)
  assert.equal(config(g).kwh,v.cap)
 })
}
test('Four additional modules on the 500 PRO use the original head and four two-way pairs',()=>{
 const g=installed('sxt500pro',4)
 assert.ok(startPanelPlan(g,'garden',4))
 const q=panelQuote(g)
 assert.ok(q?.ok,q?.reason)
 assert.equal(q.parts.find(x=>x.branch===2)?.qty,4)
 assert.ok(retrofitOrder(g,q.id,q))
 commission(g)
 assert.equal(g.plan.count,8)
 assert.equal(config(g).kwh,5.024)
 assert.equal(config(g).inputLimitW,625)
 const p=fromGame(g,config(g),catalog)
 assert.deepEqual(p.panels.map(m=>m.mppt),g.cables)
 assert.ok(!retrofitOptions(g).some(o=>o.kind==='panel'&&o.ok))
})
test('Old 800 Pro 2 quotes need review. Already paid upgrades keep the original price.',()=>{
 const pending=setup('zen',2)
 const line=pending.offer.items.find(x=>x.group===2&&!x.meter)
 line.price=699;line.cents=69900
 pending.offer.checked=true
 restoreOffer(pending)
 assert.equal(pending.offer.checked,false)
 assert.equal(pending.offer.items.find(x=>x.group===2&&!x.meter).cents,47900)
 const g=installed('hms4',4)
 assert.ok(retrofitOrder(g,'swap-zen'))
 const q=g.retrofit.order
 q.price+=22000;q.cents+=22000;q.left-=22000;q.parts[0].price=69900
 const expected=q.left
 commission(g)
 assert.equal(retrofitBudget(g),expected)
})
test('SunEnergyXT 500 and Pro pool four input shares, without duplicating losses or losing shade',()=>{
 for(const id of ['sxt500','sxt500pro'])for(let n=4;n<=8;n++){
  const c=config(installed(id,n))
  const noon=panels=>dayModel({...c,weather:'clear',panels}).at(780).panels
  const peak=noon(c.panels.map(m=>({...m,wp:1500})))
  assert.ok(Math.abs(peak.reduce((a,b)=>a+b,0)-2500*.945)<1e-5)
  const uneven=noon(c.panels.map((m,i)=>({...m,wp:i?120:1500,shade:i ? .6 : 0})))
  assert.ok(uneven[0]>625 && uneven.reduce((a,b)=>a+b,0)<2500*.945)
  assert.ok(uneven[0]>uneven[1]*20)
 }
})
