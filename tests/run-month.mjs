import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {enterHome,addItem} from '../src/room-plan.js'
import {newOperation,liveMeter,reportIncident} from '../src/operation.js'
import {startMonth,stopMonth,runMonthFrame} from '../src/run-month.js'

const plan={...defaultPlan('garden'),houseType:'family'}
ensure(plan)
const cfg=config({plan,dev:'solix4',built:plan.layout})
function complete(s,meter){
 for(let i=0;s.monthRun&&i<500;i++)runMonthFrame(s,meter)
}
test('A calendar month clips to the last day, crossing year end and preserving time and pause',()=>{
 for(const [month,date,to,day,span] of [[0,31,1,28,28],[2,31,3,30,30],[11,31,0,31,31],[5,4,6,4,30]]){
  const s={...newOperation(cfg),month,date,minute:873,paused:true}
  const m=liveMeter(cfg,s)
  assert.ok(startMonth(s))
  assert.ok(!startMonth(s))
  runMonthFrame(s,m)
  assert.ok(s.days<=1&&s.monthRun)
  complete(s,m)
  assert.deepEqual([s.days,s.month,s.date,s.minute,s.paused,s.monthRun],[span,to,day,873,true,undefined])
 }
})
test('Month runs resume across leap day in civil games and keep February at 28 days in legacy saves',()=>{
 for(const [year,month,date,target,span,legacy] of [
  [2028,0,31,29,29,false],[2028,1,29,29,29,false],
  [2100,0,31,28,28,false],[2028,0,31,28,28,true]
 ]){
  const s={...newOperation(cfg,'civil'),year,month,date,minute:719,autoEvents:false}
  if(legacy)delete s.calendar
  const reference=structuredClone(s)
  liveMeter(cfg,reference).advance(span*1440)
  assert.ok(startMonth(s))
  assert.equal(s.monthRun.date,target)
  runMonthFrame(s,liveMeter(cfg,s))
  const restored=JSON.parse(JSON.stringify(s))
  complete(restored,liveMeter(cfg,restored))
  assert.deepEqual([restored.year,restored.month,restored.date,restored.minute],[year,month+1,target,719])
  assert.deepEqual(restored,reference)
 }
})
test('A scheduled household, battery and meter exactly match normal minute-by-minute operation',()=>{
 const s=newOperation(cfg)
 enterHome(s,plan)
 s.active=['fridge','fan']
 Object.assign(addItem(s,'dish'),{program:true,from:1350,to:133})
 const ref=structuredClone(s)
 liveMeter(cfg,ref).advance(30*1440)
 assert.ok(startMonth(s))
 const m=liveMeter(cfg,s)
 runMonthFrame(s,m)
 const restored=JSON.parse(JSON.stringify(s))
 complete(restored,liveMeter(cfg,restored))
 assert.deepEqual(restored,ref)
})
test('A persistent fault does not suspend a month, and an early stop commits only elapsed minutes',()=>{
 const s={...newOperation(cfg),days:41,date:12,minute:716},m=liveMeter(cfg,s)
 s.eventOpen=true
 assert.ok(startMonth(s))
 complete(s,m)
 assert.equal(s.fault,'wifi')
 assert.ok(s.eventOpen)
 assert.deepEqual([s.days,s.date,s.minute,s.paused],[71,12,716,false])
 assert.ok(startMonth(s))
 runMonthFrame(s,m)
 const minute=s.minute,days=s.days
 stopMonth(s)
 runMonthFrame(s,m)
 assert.deepEqual([s.days,s.minute,s.paused,s.monthRun],[days,minute,false,undefined])
 assert.ok(reportIncident(s,s.fault))
})
