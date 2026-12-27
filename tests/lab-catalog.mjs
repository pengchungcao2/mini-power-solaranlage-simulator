import test from 'node:test'
import assert from 'node:assert/strict'
import {products,caseFor,matching,adopt,equipmentFor,screenShelf,evaluateProducts} from '../src/lab-products.js'
import {normalize,defaultLab,newRig} from '../src/lab-project.js'
import {kitsFor} from '../src/lab-offers.js'
import {compare,residual} from '../src/lab-energy.js'
import c from '../src/lab-catalog.json' with {type:'json'}
import {syncLabAccess} from '../src/lab-home-catalog.js'
// This suite validates all historical SKUs including standalone units.
test.before(()=>syncLabAccess({owned:['labCollection','labHall']}))
test.after(()=>syncLabAccess(null))
const offers=[...products().values()],group=offers.filter(x=>x.m.multi)
const close=(a,b,eps=1e-6)=>assert.ok(Number.isFinite(a)&&Math.abs(a-b)<eps,a+' vs '+b)
test('Shop snapshot, explicit SKUs and every sales variation',()=>{
 assert.equal(offers.length,4045);assert.equal(matching({}).length,607)
 assert.equal(matching({stock:true}).flat().length,3443)
 assert.equal(offers.filter(x=>x.inv).length,963)
 assert.equal(offers.filter(x=>x.bat).length,3560)
 assert.equal(offers.filter(x=>x.m.count).length,3242)
 assert.equal(offers.filter(x=>x.m.unit).length,22)
 assert.equal(offers.filter(x=>x.station).length,11)
 assert.equal(offers.filter(x=>x.controller).length,14)
 assert.equal(c.inverters.length,135);assert.equal(c.batteries.length,107)
 const p=defaultLab(c)
 assert.equal(offers.filter(x=>equipmentFor(x,p)).length,3826)
 for(const x of offers){
  assert.ok(x.handle&&x.url.endsWith('='+x.id)&&x.price!==undefined)
  assert.equal(!!x.m.inv,!!x.inv);assert.equal(!!x.m.bat,!!x.bat)
  if(x.m.kit)assert.ok(kitsFor(x.m.bat).some(k=>k.variant===x.m.kit))
  if(x.m.count){assert.ok(x.m.wp>=50&&x.m.wp<1500);assert.ok(x.m.count<=48,x.id)}
 }
})
test('Each product in the shop can be compared on the same numeric basis as the transferred plan',()=>{
 const p=defaultLab(c)
 for(const x of offers){
  const example=caseFor(x,p);if(!example)continue
  const project=normalize(adopt(x,p),c)
  const {rig,plan}=example
  assert.equal(project.panels.length,plan.panels.length,x.id)
  for(const key of ['inv','bat','capacity','group'])assert.equal(project.rigs[0][key],rig[key],key+' / '+x.id)
  for(const key of ['voltage','strings','limit'])close(project[key],plan[key])
 }
})
test('All twenty-one multi-device offers keep their own charger count, conversion path, joint output cap and state overnight',async()=>{
 const p={...defaultLab(c),weather:'dwd2022',profile:'ops2017',limit:5000,panels:Array.from({length:8},()=>({wp:500,angle:0,shade:0})),incident:'outage',strings:4}
 assert.equal(group.length,21)
 const bulk=await screenShelf(p,group,()=>{},()=>true)
 for(const [j,x] of group.entries()){
  const copy=normalize(JSON.parse(JSON.stringify(adopt(x,p))),c)
  const result=compare(copy,c),r=result.runs[0],v=r.rig
  assert.equal(v.errors.length,0);assert.ok(v.fleet);close(v.cap,x.m.kwh)
  close(r.year.euros,bulk[j].total)
  const card=evaluateProducts({...p,picks:[x.id]})[0]
  close(r.year.euros,card.run.year.euros)
  assert.ok(r.year.short>0)
  close(residual(r.year),0)
  if(x.m.units.bp2700){close(v.ac,2400);close(v.cap,10.752);assert.equal(v.trackers,8)}
  if(x.m.units.streamultra)close(v.ac,800)
  if(x.m.units.streamac5000){close(v.cap,10.048);close(v.chargeLimit,5000);close(v.dischargeLimit,5000);assert.equal(v.route,'ac')}
  if(x.m.units.venuse3)close(v.dischargeLimit,5000)
  let ain=0,aout=0
  for(const [d,day] of r.days.entries()){
   assert.ok(day.end>=0&&day.end<=v.usable+1e-8)
   close(day.start,d?r.days[d-1].end:0)
   close(day.auxStart,d?r.days[d-1].secondary:0)
   if(!v.aux)continue
   assert.ok(day.secondary<=v.aux.usable+1e-8)
   const curve=r.curve(d)
   for(const t of curve){
    assert.ok(t.ac<=v.ac+.000001&&t.stored>=0&&t.secondary>=0)
    assert.ok(t.stored<=1.92*.90+.000001)
    assert.ok(!(t.charge>.001&&t.out>.001))
    close(t.soc,t.stored+t.secondary)
    ain+=t.ain;aout+=t.aout
   }
   close(curve.at(-1).soc,day.end)
  }
  if(v.aux)assert.ok(ain>aout&&aout>0)
 }
})
test('Fail closed when an incorrect group is imported. A bare AC battery inverter requires PV and a separate battery',()=>{
 const p=defaultLab(c)
 assert.throws(()=>normalize({...p,rigs:[{...newRig('hms8002wb','sb3pro'),group:'999'}]},c))
 const bare=offers.find(x=>x.sku==='12005')
 assert.equal(caseFor(bare,p),null)
 const pair=compare(normalize(adopt(bare,p),c),c)
 assert.ok(pair.runs[0].year&&pair.runs[1].year)
 assert.equal(pair.runs[1].rig.b.id,'sf2400ac')
 close(pair.runs[1].rig.cap,2.88)
})

test('Actual components take precedence over names and bare add-on packs never duplicate a starter battery',()=>{
 const p=defaultLab(c)
 const bare=offers.filter(x=>x.m.withoutHub)
 assert.equal(bare.length,8)
 for(const x of bare)for(const h of x.m.hostExamples){
  const example=caseFor(x,{...p,rigs:[newRig('hms8002wb',h.host)]})
  assert.equal(example.rig.kit,h.kit)
  close(example.resolved.cap,x.m.packModules*x.bat.nominal)
 }
 for(const [id,b,kwh] of [['49560452923739','hyper2000',3.84],['49047959601499','hyper2000',1.92],['48893774659931','ab2000l',1.92],['49286777700699','ab2000x',1.92]]){
  const item=products().get(id)
  assert.equal(item.bat.id,b)
  close(item.m.kwh,kwh)
  if(item.m.listedBat)assert.ok(!item.m.kit)
  else close(caseFor(item,p).resolved.cap,kwh)
 }
 const fixed=offers.filter(x=>x.handle===products().get('52918717743451').handle)
 assert.equal(fixed.length,12)
 for(const x of fixed)assert.equal(x.m.count*x.m.wp,2000)
})
