import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {defaultPlan,devicesFor} from '../src/rules.js'
import {fitQuantity,ensure} from '../src/layout.js'
import {quote,pay,partsList,cablePlan,restoreOffer} from '../src/purchase.js'
import {newBench,doBench} from '../src/cable-bench.js'

const snapshot=JSON.parse(readFileSync(new URL('../research/spielhaus-20261225/preise.json',import.meta.url)))
const variants=snapshot.items.flatMap(x=>x.variants)
const price=sku=>Math.round(Number(variants.find(x=>x.sku===sku).price)*100)
function plan(site,n){
 const p={...defaultPlan(site),count:n}
 fitQuantity(p)
 ensure(p)
 return p
}
const path=(dc,net=1)=>({complete:true,dc,net})
const group=(q,k)=>q.items.filter(x=>x.group===k).reduce((s,x)=>s+x.cents,0)

test('NEUT red/black rolls use every pack size and retail price from the snapshot',()=>{
 const rolls=variants.filter(x=>x.title.startsWith('Schwarz&Rot'))
 assert.equal(rolls.length,9)
 for(const {title,sku} of rolls){
  const metres=Number(title.match(/(\d+)m$/)[1])
  const q=quote(plan('balcony',1),'hms',path([metres]))
  const row=q.items.find(x=>x.sku===sku)
  assert.equal(row.metres,metres)
  assert.equal(row.cents,price(sku))
  assert.equal(group(q,3),price(sku)+2*price('31002')+100)
 }
})

test('Optimize intact cuts, including nonadjacent pairs, without assuming scraps can be joined',()=>{
 assert.equal(cablePlan([4.5,5.5]).cents,3490)
 assert.equal(cablePlan([4.51,5.5]).cents,4990)
 assert.deepEqual(cablePlan([14,13,12,11]).rolls.map(x=>x.metres),[25,25])
 assert.equal(cablePlan([30,20]).cents,13990)
 assert.equal(cablePlan([110,150]).cents,93980)
 assert.equal(cablePlan([200.01]),null)
 for(const dc of [[NaN],[0],[Infinity],[-1],[null],[201]])assert.equal(quote(plan('balcony',1),'hms',path(dc)),null)
})

test('A single sample contact covers the paid intact cuts without changing the order',()=>{
 const cuts=[14,13,12,11],pack=cablePlan(cuts)
 assert.deepEqual(pack.groups.slice().sort(),[6,9])
 const receipt=quote(plan('pitch',4),'hms4',path(cuts))
 const copy=structuredClone(receipt),bench=newBench(receipt),g={phase:'cableBench',bench,receipt}
 assert.equal(bench.metres,25)
 assert.equal(bench.roll,pack.groups.indexOf(9)+1)
 assert.ok(doBench(g,'4'))
 assert.ok(!doBench(g,'next')&&!doBench(g,'crimp'))
 assert.equal(bench.phase,0)
 assert.ok(doBench(g,'6'))
 for(let i=0;i<3;i++)assert.ok(doBench(g,'next'))
 assert.equal(bench.phase,3)
 assert.ok(!doBench(g,'next')&&!doBench(g,'10'))
 assert.ok(doBench(g,'crimp')&&!doBench(g,'crimp'))
 assert.ok(doBench(g,'next')&&doBench(g,'next')&&!doBench(g,'next'))
 assert.equal(bench.strokes,1)
 assert.equal(bench.runs,4)
 assert.deepEqual(receipt,copy)
})

test('One kit per module, fittings included, ballast and fence straps separate',()=>{
 for(const [id,sku] of [['balcony','55103'],['garden','55102'],['flat','55102'],['park','55102'],['pitch','55100'],['wall','LV-B094']]){
  const p=plan(id,2),q=quote(p,'hms',path([10.7,10.8]))
  const kit=q.items.find(x=>x.sku===sku)
  assert.equal(kit.qty,2)
  assert.equal(kit.cents,2*price(id==='wall'?'23001':sku))
  const ballast=sku==='55102'
  assert.equal(group(q,1),kit.cents+(ballast?4000:0))
  if(ballast)assert.equal(q.items.find(x=>x.label==='Ballastplatte').qty,8)
  const rows=q.items.filter(x=>x.group===1&&x!==kit&&x.label!=='Ballastplatte')
  assert.ok(rows.length&&rows.every(x=>x.qty>0&&x.cents===0))
  assert.match(partsList(q,1),/im Set/)
  if(id==='wall')assert.match(partsList(q,1),/im Spiel geschätzt/)
  if(id==='pitch')assert.ok(rows.some(x=>x.label==='Schienenprofil')&&rows.some(x=>x.label==='Mittelklemme'))
  if(id==='balcony')assert.equal(q.cents,47386)
 }
 const fence=quote(plan('fence',1),'hms',path([7]))
 assert.equal(group(fence,1),1500)
 assert.match(partsList(fence,1),/geschätzt/)
})

test('DC uses one full cut per string and four connectors per path. AC stays separate.',()=>{
 const p=plan('pitch',11),id=devicesFor(p)[0].id
 const q=quote(p,id,path(Array(11).fill(5)))
 assert.deepEqual(q.cuts,[30,25])
 assert.equal(q.items.find(x=>x.sku==='31002').qty,4)
 assert.equal(group(q,3),10490+6490+4*279+100)
 assert.match(partsList(q,3),/Stäubli MC4-EVO 2/)
 const ac=quote(plan('balcony',2),'hiAC',path([4.6,5.4],20))
 assert.equal(group(ac,3),3490+4*279+2000)
 assert.equal(ac.items.filter(x=>x.measure==='m').length,1)
 const micro=quote(plan('balcony',2),'hms',path([4.77,5],9))
 assert.equal(group(micro,3),5506)
 assert.equal(micro.items.find(x=>x.measure==='m').cents,900)
})

test('Old pending offers refresh, paid receipts and current confirmations stay intact',()=>{
 const g={phase:'order',planning:true,plan:plan('balcony',2),dev:'hms',
  offer:{checked:true,cents:56420,lengths:path([10.7,10.8])}}
 assert.equal(pay(g),false)
 restoreOffer(g)
 assert.equal(g.offer.cents,47386)
 assert.equal(g.offer.checked,false)
 g.offer.checked=true
 restoreOffer(g)
 const receipt=pay(g)
 assert.equal(receipt.cents,47386)
 g.phase='delivery'
 g.receipt={...receipt,cents:56420,pricing:undefined}
 const old=structuredClone(g.receipt)
 restoreOffer(g)
 assert.deepEqual(g.receipt,old)
})
