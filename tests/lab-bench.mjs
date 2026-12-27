import test from 'node:test'
import assert from 'node:assert/strict'
import {candidate,freshBench,matchBench,benchCard} from '../src/lab-bench.js'
import {newRig,normalize} from '../src/lab-project.js'
import {groupOffer,resolveScenario} from '../src/lab-fleet.js'
import {kitsFor} from '../src/lab-offers.js'
import {compare} from '../src/lab-energy.js'
import c,{syncLabAccess} from '../src/lab-home-catalog.js'
const inv='hms8002wb'
test('new installation has three alternative AC paths, same roof and external inverter',()=>{
 const p=freshBench(),r=compare(p,c).runs
 assert.equal(r.length,3)
 assert.equal(new Set(r.map(x=>x.rig.b.id)).size,3)
 assert.equal(new Set(r.map(x=>x.year.solar)).size,1)
 assert.equal(new Set(r.map(x=>x.year.load)).size,1)
 assert.equal(new Set(r.map(x=>x.year.euros)).size,3)
 for(const x of r){
  assert.equal(x.rig.route,'ac')
  assert.equal(x.rig.i.id,inv)
  assert.ok(x.rig.cycle.measured)
 }
})
test('all unlocked storage catalogue positions, order variants and multiple capacities per SKU can be reached from the picture',t=>{
 t.after(()=>syncLabAccess(null))
 syncLabAccess({owned:['labCollection','labHall']})
 const p=freshBench(),models=matchBench('')
 assert.equal(models.length,c.batteries.length)
 let ct=0
 for(const x of c.batteries){
  assert.ok(models.some(b=>b.id===x.id))
  for(const k of kitsFor(x.id)){
   const a=matchBench(k.sku),b=matchBench('',x.id)
   const hit=y=>y.id===x.id&&y.kit?.variant===k.variant
   assert.ok(a.some(hit),k.sku)
   assert.ok(b.some(hit),x.id)
   const next=candidate(p,1,x.id,k.variant)
   const v=resolveScenario(p,next,c)
   if(groupOffer(k.variant,x.id))assert.equal(v.fleet,true)
   else assert.equal(v.kit.variant,k.variant)
   ++ct
  }
 }
 assert.equal(ct,187)
 for(const sku of ['12222','12527'])assert.deepEqual(matchBench(sku).map(x=>x.kit.kwh),[1.92,3.84,5.76,7.68])
})
test('swapping out an extension preserves the actual AC coupling, not that of the standalone pack',()=>{
 for(const [bat,host]of [['ab3000x','sf2400ac'],['stream5000ext','streamac5000']]){
  const p=freshBench()
  p.rigs[1]={...newRig(inv,bat),host,price:200,charge:300,manual:73}
  const before=structuredClone(p)
  assert.equal(resolveScenario(p,p.rigs[1],c).route,'ac')
  const next=candidate(p,1,'sb3pro')
  assert.equal(resolveScenario(p,next,c).route,'ac')
  assert.deepEqual(p,before)
  assert.equal(next.price,null);assert.equal(next.charge,0);assert.equal(next.manual,0)
 }
})
test('15216 always uses both devices even when an older file contains only a kit ID',()=>{
 const p=freshBench(),item=matchBench('15216')[0]
 p.limit=8000
 p.rigs[2]=candidate(p,2,item.id,item.kit.variant)
 assert.equal(p.rigs[2].group,item.kit.variant)
 for(const mode of [true,false]){
  if(!mode)delete p.rigs[2].group
  const n=normalize(p,c),v=resolveScenario(n,n.rigs[2],c)
  assert.equal(v.cap,10.048);assert.equal(v.chargeLimit,5000);assert.equal(v.dischargeLimit,5000)
 }
})
test('invalid AC or DC match has a warning, no financial result and a way to edit',()=>{
 const p=freshBench()
 p.rigs[0]=candidate(p,0,'luna7s1')
 const r=compare(p,c).runs[0]
 assert.match(r.error,/Hybridwechselrichter/)
 const html=benchCard(r,0,p,'#fff')
 assert.ok(!html.includes('<strong>'))
 assert.ok(html.includes('data-change="0"')&&html.includes('data-act="edit:0"'))
})
