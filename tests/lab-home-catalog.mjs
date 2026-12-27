import test from 'node:test'
import assert from 'node:assert/strict'
import raw from '../src/lab-catalog.json' with {type:'json'}
import catalog from '../src/lab-home-catalog.js'
import {newRig,normalize} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {freshBench,candidate,matchBench} from '../src/lab-bench.js'
import {products,matching,pageCount} from '../src/lab-products.js'
import {kitsFor} from '../src/lab-offers.js'
import {systems} from '../src/lab-view.js'

const excluded=['luna1071s11','luna1612s11','luna2152s10']
const codes=/luna1071s11|luna1612s11|luna2152s10|LUNA2000-(?:107-1S11|161-2S11|215-2S10)/i
const kits=excluded.map(id=>kitsFor(id)[0])
function previous(){
 const p=freshBench()
 p.name='Huawei LUNA2000-107-1S11 HV-Speichersystem'
 p.rigs=excluded.map((id,i)=>({...newRig('sun15mb0',id,kits[i].kwh),kit:kits[i].variant,
  route:'ac',charge:85000,discharge:108000,price:18000,manual:89,margin:.1}))
 p.picks=[...kits.map(k=>k.variant),kitsFor('sb3pro')[0].variant]
 return p
}
test('Only the three C&I cabinets disappear from the home shelf, pictures, variant search and model codes',()=>{
 assert.equal(raw.batteries.length,107)
 assert.deepEqual(catalog.batteries,raw.batteries.filter(b=>!excluded.includes(b.id)))
 assert.equal(catalog.batteries.length,104)
 assert.equal(pageCount,607)
 assert.equal(products().size,4045)
 const bench=matchBench('')
 assert.equal(bench.length,104)
 for(const [i,id] of excluded.entries()){
  const b=raw.batteries.find(x=>x.id===id)
  assert.ok(b)
  assert.ok(!products().has(kits[i].variant))
  assert.deepEqual(matchBench('',id),[])
  for(const term of [id,b.name,kits[i].sku,kits[i].variant]){
   assert.ok(!matchBench(term).some(x=>x.id===id))
   assert.ok(!matching({find:term}).flat().some(x=>x.m.bat===id))
  }
 }
 for(const id of ['luna7s1','luna14s1']){
  assert.ok(bench.some(x=>x.id===id))
  assert.ok([...products().values()].some(x=>x.m.bat===id))
 }
})
test('All three quick lanes reject the industrial units even when passed the full legacy catalogue',()=>{
 const old=previous(),copy=structuredClone(old)
 for(const variants of [false,true]){
  const live=createLiveCompare(old,raw,null,variants)
  for(const i of [0,1,2]){
   const options=live.options(i,'bat')
   assert.doesNotMatch(JSON.stringify(options),codes)
   assert.equal(live.lanes[i].rig.bat,'')
   assert.equal(live.lanes[i].capacity,0)
   for(const id of excluded)assert.equal(live.change(i,'bat',id),false)
   assert.ok(options.some(b=>b.id==='luna14s1'&&!b.disabled))
   assert.equal(live.change(i,'bat','luna14s1'),true)
   assert.equal(live.lanes[i].rig.bat,'luna14s1')
  }
 }
 assert.deepEqual(old,copy)
})
test('Archive recovery and all three advanced pickers keep the PV system, with no inherited commercial power or costs',()=>{
 const old=previous(),copy=structuredClone(old),p=normalize(old,catalog)
 assert.deepEqual(old,copy)
 assert.deepEqual(p.picks,[old.picks.at(-1)])
 assert.doesNotMatch(JSON.stringify(p),codes)
 assert.deepEqual(normalize(p,raw),p)
 for(const [i,r] of p.rigs.entries()){
  assert.equal(r.inv,'sun15mb0')
  assert.deepEqual([r.bat,r.kit,r.route,r.capacity,r.charge,r.discharge,r.price,r.manual,r.margin],['','','auto',0,0,0,null,0,0])
  const html=systems({p,index:i})
  assert.doesNotMatch(html,codes)
  assert.match(html,/Ohne Speicher/)
  assert.match(html,/luna14s1/)
  for(const id of excluded)assert.deepEqual(candidate(p,i,id),r)
  assert.equal(candidate(p,i,'luna14s1').bat,'luna14s1')
 }
})
