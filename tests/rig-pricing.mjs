import {test} from 'node:test'
import assert from 'node:assert/strict'
import {setHouse} from '../src/house-types.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {device,devicesFor,defaultPlan,initialRig,legacyRig,isBankMPPT,bankLimit,isMicroPair,groupedPV,supports,retrofitCapacity,config} from '../src/rules.js'
import {deviceCents,cablePlan,quote,pay,partsList,restoreOffer} from '../src/purchase.js'
import {newBench} from '../src/cable-bench.js'
import {bestPorts} from '../src/cable.js'
import {groupedInputs,stringRows} from '../src/wiring.js'
import {meterFixed,meterFor} from '../src/smart-meter.js'
import {readFileSync} from 'node:fs'

function project(count){
 const p=setHouse({...defaultPlan('pitch'),flow:1,count},'family')
 fitQuantity(p)
 ensure(p)
 return p
}
const path=n=>({complete:true,dc:Array.from({length:n},(_,i)=>6+i/2),net:5.7})
const data=file=>JSON.parse(readFileSync(new URL('../src/'+file,import.meta.url)))
const catalogue=data('lab-catalog.json')
const inverter=id=>catalogue.inverters.find(d=>d.id===id)
function checkout(plan,dev){
 const offer=quote(plan,dev,{complete:true,dc:Array(plan.count).fill(5),net:1})
 assert.ok(offer)
 offer.checked=true
 const g={dev,plan,offer,planning:true,phase:'order',built:plan.layout}
 g.receipt=pay(g)
 assert.deepEqual(g.receipt,offer)
 const restored=JSON.parse(JSON.stringify(g))
 restoreOffer(restored)
 assert.deepEqual(restored.receipt,offer)
 return {tech:offer.items.filter(item=>item.group===2),bill:offer,system:config(restored)}
}
test('Equipment tiers intersect at four panels and retain the rated optional HIT pair',()=>{
 for(let n=1;n<=40;n++){
  const p=project(n)
  const ids=devicesFor(p).map(d=>d.id)
  assert.equal(new Set(ids).size,ids.length)
  if(n>4)assert.equal(ids.filter(id=>id.startsWith('hit')).length,2)
  for(const [id,lo,hi] of [['hms2000',1,4],['hmsduo',4,8],['hmsmix',4,6],['solix',1,8],
   ['eco5',1,12],['solix4',1,12],['huawei15',12,40],['huawei15b',12,40]]){
   const valid=n>=lo&&n<=hi
   assert.equal(ids.includes(id),valid,id+' offered at '+n)
   assert.equal(supports(p,device(id)),valid,id+' supported at '+n)
   if(!valid)assert.equal(quote(p,id,path(n)),null)
  }
 }
})
test('One or two HMS microinverters remain meter-free, with one shared simulated AC limit',()=>{
 const price=inverter('hms20004wb').price*100
 assert.equal(price,24900)
 for(const [id,lo,hi,cents] of [['hms2000',1,4,price],['hmsduo',4,8,2*price],['hmsmix',4,6,13900+price]]){
  assert.equal(isMicroPair(id),lo===4)
  assert.equal(deviceCents(id),cents)
  assert.equal(device(id).ports,hi)
  for(let n=lo;n<=hi;n++){
   const {tech,system,bill}=checkout({...project(n),meterLan:true},id)
   assert.equal(tech.reduce((s,item)=>s+item.qty,0),lo===4?2:1)
   assert.equal(tech.reduce((s,item)=>s+item.cents,0),cents)
   assert.equal(tech.find(x=>x.sku==='11009').qty,id==='hmsduo'?2:1)
   if(id==='hmsmix')assert.equal(tech[0].label,device('hms').name)
   assert.ok(!tech.some(item=>item.meter)&&!bill.meterLan&&!meterFor(id,true))
   assert.equal(bill.cuts.length,n)
   assert.equal(system.watts,800)
   assert.equal(system.kwh,0)
  }
 }
})
test('Solarbank 3 works as a single four-group system through eight modules',()=>{
 assert.equal(bankLimit('solix'),8)
 for(let n=4;n<=8;n++){
  const p=project(n),{tech,bill,system}=checkout(p,'solix')
  assert.equal(tech.filter(x=>x.meter).length,1)
  assert.equal(tech.filter(x=>!x.meter).length,1)
  assert.equal(tech.find(x=>!x.meter).cents,94900)
  assert.equal(bill.cuts.length,n)
  assert.equal(system.kwh,2.688)
  assert.ok(!system.series&&!legacyRig(p,'solix'))
  const groups=stringRows(p,'solix')
  assert.equal(groups.length,4)
  assert.ok(groups.every(r=>r.size>=1&&r.size<=2))
 }
})
test('Huawei base uses the regular meter. The LUNA bundle includes exactly one listed DTSU666-H.',()=>{
 const inv=inverter('sun15mb0')
 const bundle=data('lab-shop.json').flatMap(row=>row[4]).find(v=>v[1]==='13229')
 assert.equal(bundle[4].inv,inv.id)
 for(const n of [12,13,20,21,30,31,40])for(const id of ['huawei15','huawei15b']){
  const kit=id==='huawei15b',d=device(id)
  const expected=kit?bundle[3]:inv.price
  const {tech,bill,system}=checkout({...project(n),meterLan:true},id)
  assert.equal(d.mppt,inv.mppt)
  assert.equal(d.pvWatts,inv.pvMax)
  assert.equal(d.ports,4)
  assert.equal(system.watts,inv.acOut)
  assert.equal(system.kwh,kit?bundle[4].kwh:0)
  assert.equal(tech.length,2)
  assert.equal(tech[0].sku,kit?bundle[1]:inv.sku)
  assert.equal(tech[0].cents,expected*100)
  assert.equal(deviceCents(id),expected*100)
  assert.ok(tech[1].meter&&tech[1].cents===0)
  assert.equal(meterFixed(id),kit)
  assert.equal(bill.meterLan,false)
  assert.equal(tech[1].label,'Huawei DTSU666-H')
  assert.equal(bill.cuts.length,Math.ceil(n/10))
  assert.equal(bill.cuts.reduce((s,v)=>s+v,0),5*n)
 }
})
const systems=[
 ['solix4',159900,'dock','Anker SOLIX Power Dock',28390],
 ['eco5',139900,'gateway','EcoFlow STREAM Gateway',39900]
]
for(const [id,price,hub,name,cost] of systems){
 test(id+' · 4–12 panels receive one four-input device, one meter and independent DC cuts',()=>{
  const d=device(id)
  for(let n=4;n<=12;n++){
   const p=project(n)
   assert.ok(devicesFor(p).includes(d)&&supports(p,d)&&isBankMPPT(id))
   assert.equal(groupedPV(p,id),n>4)
   assert.equal(d.ports,4)
   assert.equal(initialRig(p,id),null)
   assert.equal(deviceCents(id),price)
   assert.equal(deviceCents(id,p),price)
   const offer=quote(p,id,path(n)),g={dev:id,plan:p,phase:'order',planning:true,offer,built:p.layout}
   const groups=stringRows(p,id)
   assert.equal(groups.length,4)
   assert.equal(groups.reduce((sum,row)=>sum+row.size,0),n)
   assert.ok(groups.every(row=>row.label.startsWith('MPPT ')&&row.size>=1&&row.size<=3))
   assert.equal(groupedInputs(g),n>4)
   assert.equal(offer.rig,undefined)
   assert.deepEqual(offer.cuts,path(n).dc)
   assert.equal(offer.items.find(x=>x.sku==='31002').qty,n*2)
   assert.ok(newBench(offer)?.metres>=offer.cuts[0])
   const tech=offer.items.filter(x=>x.group===2)
   assert.equal(tech.filter(x=>x.meter).length,1)
   assert.equal(tech.find(x=>x.label===d.name).qty,1)
   assert.ok(tech.every(x=>!x.hub&&x.label!==name))
   assert.equal(tech.reduce((s,x)=>s+x.cents,0),price)
   assert.ok(partsList(offer,2).includes('1 × '+d.name))
   assert.equal(retrofitCapacity(g),5.024)
   assert.equal(pay(g),false)
   offer.checked=true
   g.receipt=pay(g)
   assert.ok(g.receipt)
   assert.equal(g.receipt.left,g.receipt.start-g.receipt.cents)
   assert.equal(pay(g),false)
   const restored=JSON.parse(JSON.stringify(g))
   restoreOffer(restored)
   assert.equal(restored.receipt.rig,undefined)
   const c=config(restored)
   assert.equal(c.kwh,5.024)
   assert.ok(!c.series)
   assert.equal(c.watts,800)
   assert.equal(c.panels.length,n)
   restored.plan.count=n+1
   assert.equal(retrofitCapacity(restored),c.kwh)
  }
  const big=project(13)
  assert.ok(!devicesFor(big).includes(d)&&!supports(big,d)&&!groupedPV(big,id))
  assert.equal(quote(big,id,path(13)),null)
 })
 test(id+' · previously paid two- and three-head receipts retain their cost and storage',()=>{
  for(const n of [5,8,9,12]){
   const p=project(n),count=Math.ceil(n/4),rig=legacyRig(p,id)
   assert.deepEqual(rig,{count,hub,ports:count*4,kwh:count*5024/1000,linkCostCents:cost+(count-1)*price})
   const receipt=quote(p,id,path(n)),item=receipt.items.find(x=>x.label===device(id).name)
   // Earlier multi-head invoices predate the individual MPPT splitters.
   receipt.items=receipt.items.filter(x=>!x.branch)
   delete receipt.branchVersion
   delete receipt.lengths.mppt
   item.qty=count;item.cents=count*price
   receipt.items.push({group:2,label:name,qty:1,hub,cents:cost})
   receipt.cents=receipt.items.reduce((s,x)=>s+x.cents,0);receipt.left=receipt.start-receipt.cents
   receipt.checked=true;receipt.rig=rig
   const restored=JSON.parse(JSON.stringify({dev:id,plan:p,phase:'delivery',receipt}))
   restoreOffer(restored)
   assert.deepEqual(restored.receipt,receipt)
   assert.equal(retrofitCapacity(restored),rig.kwh)
  }
 })
}

test('Unpaid bank quotes refresh to one device and require review. An unaffordable quote cannot be paid.',()=>{
 const p=project(9),g={dev:'eco5',phase:'order',planning:true,plan:p,offer:quote(p,'eco5',path(9))}
 g.offer.checked=true
 g.offer.rig=legacyRig(p,g.dev)
 assert.equal(pay(g),false)
 restoreOffer(g)
 assert.equal(g.offer.checked,false)
 assert.equal(g.offer.rig,undefined)
 p.budget=1000
 g.offer=quote(p,'eco5',path(9))
 g.offer.checked=true
 assert.ok(g.offer.left<0)
 assert.equal(pay(g),false)
 for(const d of ['hms4','hiAC','solix','hiX','eco','zen']){
  assert.ok(!supports(p,device(d)))
  assert.equal(quote(p,d,path(9)),null)
 }
 assert.deepEqual(devicesFor(p).slice(0,2).map(d=>d.id),['hit10','hit10b'])
})

test('Up to twelve intact DC cuts. Older multi-device layouts still support distinct PV sockets.',()=>{
 for(const n of [5,8,9,12]){
  const ports=4*Math.ceil(n/4)
  const matrix=Array.from({length:n},(_,i)=>Array.from({length:ports},(_,j)=>j===ports-i-1?1:4))
  const ids=bestPorts(matrix)
  assert.deepEqual(ids,Array.from({length:n},(_,i)=>ports-i-1))
  matrix[0].fill(Infinity)
  assert.equal(bestPorts(matrix),null)
  const cuts=path(n).dc,plan=cablePlan(cuts)
  let used=0
  for(const [i,group] of plan.groups.entries()){
   assert.equal(used&group,0)
   used|=group
   assert.ok(cuts.reduce((s,n,j)=>s+(group&(1<<j)?n:0),0)<=plan.rolls[i].metres)
  }
  assert.equal(used,(1<<n)-1)
 }
 assert.equal(cablePlan(Array(12).fill(200)).cents,12*46990)
 assert.equal(cablePlan(Array(13).fill(1)),null)
})
