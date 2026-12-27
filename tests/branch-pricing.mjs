import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,bankLimit} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {stringMap} from '../src/wiring.js'
import {branchNeeds,branchPurchase,branchStock,quote,partsList,pay,restoreOffer} from '../src/purchase.js'

const groups=(id,n)=>stringMap(n,id).map(i=>i+1)
function job(dev,n,mppt){
 const plan={...defaultPlan('pitch'),count:n}
 fitQuantity(plan);ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:Array(n).fill(3),...(mppt?{mppt}:{})})
 return {dev,plan,offer,planning:true,phase:'order'}
}
const pairRows=q=>q.items.filter(x=>x.branch)
const qty=rows=>Object.fromEntries(rows.map(x=>[x.branch,x.qty]))
for(const id of ['solix','solix4','eco5']){
 test(id+' · one pair per MPPT group of two or three modules',()=>{
  for(let n=4;n<=bankLimit(id);n++){
   const g=job(id,n),q=g.offer
   const expected={2:n<=8?n-4:12-n,3:Math.max(0,n-8)}
   assert.deepEqual(branchNeeds(id,groups(id,n)),expected)
   assert.deepEqual({2:0,3:0,...qty(pairRows(q))},expected)
   const other=q.items.filter(x=>!x.branch).reduce((s,x)=>s+x.cents,0)
   let total=other
   for(const row of pairRows(q)){
    assert.equal(row.group,3)
    assert.equal(row.price,row.branch===2?9.90:14.90)
    assert.equal(row.estimated,true)
    assert.equal(row.cents,Math.round(row.price*100)*row.qty)
    assert.ok(partsList(q,3).includes(row.qty+' × '+row.label))
    assert.ok(row.label.includes(row.branch+'→1')&&row.label.includes('Paar'))
    total+=row.cents
   }
   assert.equal(q.cents,total)
   assert.equal(q.cents-other,expected[2]*990+expected[3]*1490)
   q.checked=true
   g.receipt=pay(g)
   assert.ok(g.receipt)
   const saved=JSON.parse(JSON.stringify(g))
   assert.deepEqual(branchStock(saved),expected)
   assert.deepEqual(branchPurchase(saved,id,groups(id,n)),[])
  }
 })
}
test('A hand-assigned group determines the part. Invalid groups cannot be quoted or substituted after review.',()=>{
 const custom=[4,4,4,1,2,3],g=job('solix4',6,custom)
 assert.deepEqual(qty(pairRows(g.offer)),{3:1})
 assert.deepEqual(qty(pairRows(job('solix4',6).offer)),{2:2})
 assert.equal(job('solix',6,custom).offer,null)
 assert.equal(job('eco5',6,[4,4,4,4,2,3]).offer,null)
 assert.equal(job('eco5',6,[4,4,4,1,2,5]).offer,null)
 assert.equal(job('eco5',6,[4,4,1,2,3]).offer,null)
 g.offer.checked=true
 g.cables=groups(g.dev,6)
 assert.equal(pay(g),false)
 restoreOffer(g)
 assert.equal(g.offer.checked,false)
 assert.deepEqual(qty(pairRows(g.offer)),{2:2})
 g.offer.checked=true
 pairRows(g.offer)[0].qty++
 assert.equal(pay(g),false)
})
test('Count purchases against only committed inventory. Replaced splitters can be reused.',()=>{
 const id='eco5',g=job(id,8)
 g.offer.checked=true
 g.receipt=pay(g)
 const after=groups(id,9),parts=branchPurchase(g,id,after)
 assert.deepEqual(qty(parts),{3:1})
 g.retrofit={order:{branchVersion:1,parts},history:[]}
 assert.deepEqual(branchStock(g),{2:4,3:0})
 g.retrofit.history.push({...g.retrofit.order,kind:'panel',bankGroups:true,cablesAfter:after})
 g.retrofit.order=null
 assert.deepEqual(branchStock(g),{2:4,3:1})
 assert.deepEqual(branchPurchase(g,id,groups(id,8)),[])
 assert.deepEqual(qty(branchPurchase(g,id,groups(id,12))),{3:3})
 assert.deepEqual(qty(branchPurchase(null,id,groups(id,12))),{3:4})
})
test('Pre-splitter paid work keeps its price and peak historic stock. Pending work requires review.',()=>{
 const id='solix4',g=job(id,5)
 const q=g.offer
 delete q.branchVersion
 delete q.lengths.mppt
 q.items=q.items.filter(x=>!x.branch)
 q.cents=q.items.reduce((s,x)=>s+x.cents,0);q.left=q.start-q.cents;q.checked=true
 assert.equal(pay(g),false)
 const paid={...g,receipt:structuredClone(q),cables:groups(id,10)}
 const original=structuredClone(paid.receipt)
 restoreOffer(paid)
 assert.deepEqual(paid.receipt,original)
 assert.deepEqual(branchStock(paid),{2:1,3:0})
 paid.retrofit={history:[8,9,10].map(n=>({kind:'panel',dev:id,bankGroups:true,cablesAfter:groups(id,n)}))}
 assert.deepEqual(branchStock(paid),{2:4,3:2})
 assert.deepEqual(qty(branchPurchase(paid,id,groups(id,12))),{3:2})
 restoreOffer(g)
 assert.equal(g.offer.checked,false)
 assert.ok(g.offer.cents>q.cents)
})
test('String inverters, microinverters and four independent inputs need no Y pairs',()=>{
 for(const [id,n] of [['hit10',12],['hmsduo',8],['hmsmix',6],['huawei15b',15],['solix4',4]]){
  assert.deepEqual(pairRows(job(id,n).offer),[])
  assert.deepEqual(branchNeeds(id,[1,2,3,4]),{2:0,3:0})
 }
})
