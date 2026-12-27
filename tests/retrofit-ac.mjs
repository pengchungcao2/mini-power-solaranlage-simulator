import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {retrofitBudget,retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,
 retrofitCapacity,previewRetrofit,retrofitTowers,startPanelPlan,panelQuote} from '../src/retrofit.js'
import {retrofitAction,currentUpgradeQuote} from '../src/retrofit-ui.js'

const products={streamac5000:[5024,129900],sf2400ac:[2880,54790],sf2400acplus:[2400,53500]}
function project(dev='hms',count=2){
 const plan={...defaultPlan('pitch'),count,budget:15000}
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
 test(dev+' keeps every PV input, position, receipt and meter through all three AC upgrades',()=>{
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
   assert.equal(retrofitOptions(g).some(o=>['swap','ac'].includes(o.kind)),false)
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
