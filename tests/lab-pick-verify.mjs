import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import c,{syncLabAccess} from '../src/lab-home-catalog.js'
import {candidate,freshBench,matchBench} from '../src/lab-bench.js'
import {newRig,normalize} from '../src/lab-project.js'
import {detailsOf,kitsFor} from '../src/lab-offers.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {copyThree,projectFor} from '../src/lab-variation.js'
import {compare} from '../src/lab-energy.js'

const inv='hms8002wb'
const names=term=>matchBench(term).map(x=>x.id)
const extensions=c.batteries.filter(b=>b.kind==='expansion')

test('Picker finds model codes, preserves AC+ and distinguishes stock from delivery by variant',()=>{
 for(const b of c.batteries){
  assert.deepEqual(names(b.id),[b.id],b.id)
  const part=b.name.match(/\(([^()]*)\)$/)?.[1]
  if(part)assert.deepEqual(names(part),[b.id],part)
  for(const term of [b.name,b.sku])assert.ok(names(term).includes(b.id),term)
  for(const k of kitsFor(b.id)){
   const actual=k.variant==='47675946828123'?'ab2000l':b.id
   assert.deepEqual(names(k.variant),[actual],k.variant)
  }
 }
 assert.deepEqual(names('SolarFlow 2400 AC+'),['sf2400acplus'])
 assert.deepEqual(names('SolarFlow 2400 AC + 1 × AB3000X'),['sf2400ac'])
 assert.deepEqual(names('Solarbank 3'),['sb3pro'])
 assert.deepEqual(matchBench('2 × AB3000X').map(x=>x.kit.sku),['12209'])
 assert.deepEqual(names('BP1600S'),[])
 assert.deepEqual(names('48893774659931'),['ab2000l'])
 assert.deepEqual(names('49286777700699'),['ab2000x'])
 assert.deepEqual(names('12002').sort(),['ab2000','ab2000l','ab2000x'])
 assert.deepEqual(names('12012').sort(),['ab2000l','ab2000s'])
 assert.deepEqual(names('Erweiterung').sort(),extensions.map(x=>x.id).sort())
})

test('An extension retains each listed host and its AC/DC connection, including on a second swap',()=>{
 const p=freshBench()
 for(const b of extensions){
  const {choices,host}=detailsOf(newRig(inv,b.id),c)
  if(!choices.length){assert.ok(host?.virtual,b.id);continue}
  for(const base of choices){
   for(const route of base.acIn&&base.kind==='integrated'?['auto','ac']:['auto']){
    p.rigs[1]={...newRig(inv,base.id),route}
    const before=resolveScenario(p,p.rigs[1],c)
    const next=candidate(p,1,b.id)
    const v=resolveScenario(p,next,c)
    assert.equal(next.host,base.id,b.id)
    assert.equal(v.b.id,base.id,b.id)
    assert.equal(v.route,before.route,b.id)
    assert.ok(v.cap>before.cap,b.id)
    assert.equal(next.inv,inv)
   }
  }
 }
 p.rigs[1]={...newRig(inv,'sb4pro'),route:'ac'}
 for(const [id,cap] of [['bp1600',6.624],['bp2700',7.712],['bp5000',10.048]]){
  p.rigs[1]=candidate(p,1,id)
  const v=resolveScenario(p,p.rigs[1],c)
  assert.equal(v.host.id,'sb4pro')
  assert.equal(v.route,'ac')
  assert.equal(v.cap,cap)
 }
 const unsupported=detailsOf(newRig(inv,'bp1600'),c).choices.map(b=>b.id)
 assert.ok(!unsupported.includes('sb1')&&!unsupported.includes('sbmaxac'))
 assert.ok(unsupported.includes('sb3pro')&&unsupported.includes('sb4pro'))
})

test('Solarbank 2 AC keeps its selected route across BP swaps and reloads, while a new Hall selection still starts integrated',t=>{
 t.after(()=>syncLabAccess(null))
 syncLabAccess({owned:['labHall']})
 const p=freshBench()
 p.rigs[1]=candidate(p,1,'sb2ac')
 const initial=resolveScenario(p,p.rigs[1],c)
 assert.equal(initial.b.id,'sb2ac')
 assert.equal(initial.route,'dc')
 assert.equal(initial.integrated,true)
 for(const route of ['ac','dc','auto']){
  p.rigs[1]={...newRig(inv,'sb2ac'),route}
  for(const [id,cap] of [['bp1600',3.2],['bp2700',4.288],['bp5000',6.624]]){
   p.rigs[1]=candidate(p,1,id)
   const saved=normalize(JSON.parse(JSON.stringify(p)),c)
   p.rigs[1]=saved.rigs[1]
   const v=resolveScenario(saved,saved.rigs[1],c)
   assert.equal(v.host.id,'sb2ac')
   assert.equal(saved.rigs[1].route,route)
   assert.equal(v.route,route==='ac'?'ac':'dc')
   assert.equal(v.integrated,route!=='ac')
   assert.equal(v.i.id,inv)
   assert.equal(v.cap,cap)
   assert.deepEqual(v.errors,[])
  }
 }
})

test('A × 3 and a change to B keep the other installations and every study setting after reload',()=>{
 // Set LAB_PICK_PROJECT to exercise the same path with an exported installation.
 const raw=process.env.LAB_PICK_PROJECT?JSON.parse(readFileSync(process.env.LAB_PICK_PROJECT,'utf8')):
  {...freshBench(),origin:'UE5',dev:'solix',rigs:undefined}
 const initial=normalize(raw,c),p=structuredClone(initial)
 p.rigs=copyThree(p.rigs)
 const original=compare(p,c).runs
 assert.deepEqual(original[0].year,original[1].year)
 assert.deepEqual(original[0].year,original[2].year)
 const study={tilt:51,limit:647,reserve:18,panels:[{index:0,shade:.38,wp:405}]}
 if(p.home.length)study.home=[{index:0,type:p.home[0].type,mode:'on',w:112}]
 p.rigs[1].study=study
 const before=structuredClone(p)
 const replacement=candidate(p,1,'hb4020ac')
 assert.deepEqual(p,before)
 assert.deepEqual(replacement.study,study)
 assert.notEqual(replacement.study.panels,study.panels)
 p.rigs[1]=replacement
 const q=normalize(JSON.parse(JSON.stringify(p)),c)
 const {runs}=compare(q,c)
 assert.equal(runs[1].rig.b.id,'hb4020ac')
 assert.equal(runs[1].rig.i.id,initial.rigs[0].inv)
 assert.equal(q.rigs[1].price,null)
 assert.deepEqual(q.rigs[1].study,study)
 assert.equal(projectFor(q,q.rigs[1]).panels[0].wp,405)
 for(const i of [0,2]){
  assert.deepEqual(q.rigs[i],before.rigs[i])
  assert.deepEqual(runs[i].year,original[i].year)
 }
 for(const k of ['panels','home','meter','rate','cursor','spatial'])assert.deepEqual(q[k],initial[k])
})
