import {test} from 'node:test'
import assert from 'node:assert/strict'
import {dayModel,PRESETS} from '../src/energy.js'
const near=(a,b)=>assert.ok(Math.abs(a-b)<1e-8,`${a} vs ${b}`)
const base={city:'munich',panels:[{wp:500},{wp:500,shade:.1},{wp:480},{wp:450}],azimuth:0,tilt:30,watts:800,kwh:2.688,demand:3200,weather:'clear'}
test('the live clock counts only completed minutes since midnight, independent of scrubbing',()=>{
 const day=dayModel(base)
 const noon=day.today(780)
 assert.deepEqual(day.today(780.99),noon)
 assert.deepEqual(day.today(0).panels,[0,0,0,0])
 assert.equal(day.today(0).ac+day.today(0).used,0)
 assert.ok(day.energy(0,0).ac>0)
 for(const t of [1439,1080,17,180,1021,780]){
  const live=day.today(t),ref=day.energy(0,t)
  near(live.ac,ref.ac)
  live.panels.forEach((v,j)=>near(v,ref.panels[j]))
 }
 assert.deepEqual(day.today(780),noon)
 near(noon.panels[1],.9*noon.panels[0])
})
test('storage shifts savings to evening without creating PV energy or counting exports',()=>{
 const run=cfg=>dayModel({...base,...cfg})
 const auto=run({}),off=run({mode:'direct'}),backup=run({mode:'backup'})
 assert.ok(auto.today(1439).used>backup.today(1439).used)
 assert.ok(backup.today(1439).used>off.today(1439).used)
 near(auto.today(1440).ac,off.today(1440).ac)
 assert.ok(auto.today(1440).feed<off.today(1440).feed)
 near(run({demand:0}).today(1440).used,0)
 near(run({fault:'trip'}).today(1440).used,0)
 const veryLow=run({demand:900})
 assert.ok(veryLow.today(60).used>0)
 near(veryLow.today(60).ac,0)
 near(veryLow.today(1440).soc,veryLow.today(0).soc)
})
test('day ledger reconciles AC, household use, feed, charge and losses at every preset city, month and weather class',()=>{
 for(const {id:city} of PRESETS)for(const weather of ['clear','normal','cloudy'])for(let m=0;m<12;m++){
  const day=dayModel({...base,city,weather},m),initial=day.today(0),final=day.today(1440)
  near(initial.soc,final.soc)
  near(final.grid+final.used,base.demand/365)
  for(let t=0;t<=1440;t+=15){
   const {ac,used,feed,loss,soc}=day.today(t)
   near(ac,used+feed+loss+(soc-initial.soc)*base.kwh)
   assert.ok(soc>=.1&&soc<=1)
  }
 }
})
test('orientation and station affect the estimate and paired north azimuths are equivalent',()=>{
 const run=(azimuth,city)=>dayModel({...base,azimuth,city},3).today(780)
 near(run(-180).ac,run(180).ac)
 assert.ok(run(0).ac>run(180).ac)
 assert.ok(run(-90).ac>run(90).ac)
 assert.notEqual(run(0,'hamburg').used,run(0,'munich').used)
})
