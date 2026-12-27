import test from 'node:test'
import assert from 'node:assert/strict'
import {normalize,loadItem} from '../src/lab-project.js'
import {compare} from '../src/lab-energy.js'
import {actions,questions,dishTest,prepareTrial,compareCharging,eventTime} from '../src/lab-mission.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}
const site=()=>normalize({version:'solar-lab/1',panels:[{wp:500},{wp:500}],city:'munich',weather:'dwd2024',tilt:30,azimuth:0,home:[loadItem('fridge'),loadItem('tv'),{...loadItem('dish'),w:480}],rigs:[{inv:'hms8002wb',bat:''}],demand:2400,limit:800,rate:.35,tariff:0},catalog)

test('Only the dishwasher moves. Same energy, same reference when hours match.',()=>{
 const p=site(),snapshot=structuredClone(p)
 const result=dishTest(p,catalog)
 assert.equal(result.error,undefined)
 assert.equal(result.valid,true)
 assert.equal(result.power,480)
 assert.ok(result.pvGain>0)
 assert.ok(Math.abs(result.pvGain*.35-result.year)<.00001)
 assert.ok(Math.abs(result.before.year.load-result.after.year.load)<1e-8)
 assert.equal(result.summary.length,365)
 const same=dishTest(p,catalog,19)
 assert.equal(same.pvGain,0);assert.equal(same.year,0)
 assert.deepEqual(p,snapshot)
 console.log('Dishwasher saving',result.year,'EUR, grid',result.pvGain,'kWh; days cheaper',result.summary.filter(x=>x>.005).length)
})
test('Overrides apply to other loads and the dishwasher aligns with the chosen local time',()=>{
 const p=site()
 p.rigs[0].study={shift:110,home:[{index:2,mode:'off'},{index:0,w:65}]}
 const r=dishTest(p,catalog,16)
 assert.equal(r.after.plan.home[0].w,65)
 assert.equal(r.after.plan.home[2].from+110,960)
 assert.ok(Math.abs(r.after.curve(165)[192].load-r.before.curve(165)[192].load-480)<.001)
 p.profile='ops2017';p.addHome=false
 assert.ok(dishTest(p,catalog).error)
})
test('Customer questions are isolated experiments with named references',()=>{
 const p=site(),snapshot=structuredClone(p)
 assert.equal(new Set(questions.map(x=>x.q)).size,20)
 for(const q of questions){
  assert.ok(actions[q.action]&&q.a&&q.refs.length>0&&q.refs.every(r=>r.title&&r.url.startsWith('https://')))
  const trial=prepareTrial(p,q.action)
  assert.ok(trial.tab>=1&&trial.tab<=8)
  trial.plan.home[0].w=800
  assert.deepEqual(p,snapshot)
 }
 assert.equal(prepareTrial(p,'pvonly').plan.ev.mode,'solar')
 assert.equal(prepareTrial(p,'night').plan.ev.mode,'cheap')
 assert.equal(prepareTrial(p,'outage').day,318)
})

test('Four charge plans share a commute. An insufficient inverter creates a real shortfall, not a bargain.',()=>{
 const base=site()
 assert.deepEqual(compareCharging(base,catalog),[])
 const p=prepareTrial(base,'night').plan,snapshot=structuredClone(p)
 const rows=compareCharging(p,catalog)
 assert.deepEqual(rows.map(x=>x.mode),['fixed','solar','reserve','cheap'])
 for(const t of rows){
  assert.ok(t.evDepartures>250)
  assert.equal(t.evDepartures,rows[0].evDepartures)
  assert.ok(Math.abs(t.evPv+t.evGrid-t.evAc)<1e-5)
  assert.ok(Math.abs(t.evDrive+t.evUnmet-t.evDepartures*7.2)<1e-5)
  assert.ok(Math.abs(t.evAc*.9+30-t.evDrive-t.evEnd)<1e-5)
 }
 assert.ok(rows[3].evCost<rows[0].evCost)
 assert.equal(rows[1].evAc,0)
 assert.ok(rows[1].gap>0&&rows[1].evUnmet>0)
 assert.deepEqual(p,snapshot)
})
test('Charging jumps find the next start even when the car is already charging',()=>{
 const p=prepareTrial(site(),'night').plan
 const run=compare(p,catalog).runs[0]
 const visit=(d,i,k)=>eventTime(run,d,i,k)
 const a=visit(0,0,'arrival')
 assert.deepEqual(a,{day:0,step:p.ev.back/5})
 assert.equal(visit(0,1,'pvcharge'),undefined)
 const b=visit(0,a.step,'power'),c=visit(b.day,b.step,'power')
 assert.notDeepEqual(b,c)
 for(const x of [b,c]){
  assert.ok(run.curve(x.day)[x.step].evW>0)
  assert.equal(x.step?run.curve(x.day)[x.step-1].evW:run.curve((x.day+364)%365)[287].evW,0)
 }
 p.ev.leave=21*60;p.ev.back=6*60
 const night=compare(p,catalog).runs[0]
 assert.deepEqual(eventTime(night,4,272,'arrival'),{day:5,step:72})
})
