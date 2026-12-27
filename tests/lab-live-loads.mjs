import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {defaultLab,loadItem,newRig} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {furniture} from '../src/room-plan.js'
import {makeEV} from '../src/ev-charge.js'

const near=(x,y)=>assert.ok(Number.isFinite(x)&&Math.abs(x-y)<1e-7,x+' ≠ '+y)
const plan=()=>({...defaultLab(catalog),home:[],demand:0,rate:.4,tariff:0})
const game=()=>({operation:{calendar:'civil',year:2028,month:0,date:1,minute:1439,stored:0}})
const outputs=l=>l.lanes.map(x=>[x.frame.load,x.frame.bill,x.frame.grid,x.frame.feed,x.euros,x.stored])
const row=(l,id)=>l.loadPlan.find(r=>r.id===id)

test('Daily plan offers all powered devices, excludes furniture, preserves duplicates and accepts the full list',()=>{
 const p=plan()
 p.home=[{...loadItem('tv'),manual:true},loadItem('tv')]
 const live=createLiveCompare(p,catalog)
 const types=Object.keys(furniture).filter(t=>furniture[t][1]>0)
 assert.deepEqual(new Set(live.loadPlan.map(x=>x.type)),new Set([...types,'ev']))
 assert.equal(live.loadPlan.length,types.length+2)
 assert.equal(row(live,'home-0').duration,1440)
 assert.notEqual(row(live,'home-1').name,row(live,'home-0').name)
 const appliances=live.loadPlan.filter(r=>!r.ev)
 assert.ok(live.setLoads(appliances.map(({id})=>({id,enabled:true,start:103,end:104}))))
 live.finish()
 const total=appliances.reduce((s,r)=>s+r.watts/60000,0)
 for(const lane of live.lanes){
  near(lane.frame.load,total)
  near(lane.frame.bill,total*p.rate)
  assert.equal(lane.p.home.length,appliances.length)
 }
 assert.equal(p.home.length,2)
})

test('Invalid edits are atomic, full-day and overnight changes retain elapsed time, reset restores original balances',()=>{
 const p=plan()
 p.home=[{...loadItem('tv'),on:false}]
 const saved=structuredClone(p),live=createLiveCompare(p,catalog),id='home-0'
 live.finish()
 const before=outputs(live),initial=live.loadPlan
 for(const bad of [{id,start:-1},{id,end:1440},{id,duration:0},{id,duration:1441},{id,duration:NaN},
   {id,enabled:'yes'},{id,start:0,end:1,duration:2},{id:'missing'},{id,watts:100}]){
  assert.equal(live.setLoads([{id:'ev',enabled:true},bad]),false)
  assert.equal(live.loadPlan,initial)
  assert.deepEqual(outputs(live),before)
 }
 assert.ok(live.setLoad(id,{enabled:true,start:1438,end:3}))
 assert.equal(row(live,id).duration,5)
 assert.ok(live.setLoad(id,{start:1437}))
 assert.equal(row(live,id).end,2)
 assert.equal(live.elapsed,1440)
 assert.ok(live.ended&&!live.playing)
 near(live.lanes[0].frame.load,80*5/60000)
 assert.ok(live.setLoad(id,{end:1437}))
 assert.equal(row(live,id).duration,1440)
 near(live.lanes[0].frame.load,80*24/1000)
 assert.ok(live.resetLoads())
 assert.deepEqual(outputs(live),before)
 assert.deepEqual(p,saved)
})

for(const op of [false,true]){
 const name=op?'commissioned one-minute':'lab five-minute'
 test(name+' meter replays a leap anniversary, a midnight switch and all three bills without writing a save',()=>{
  const p=plan(),g=op?game():null
  if(g)p.origin='Spiel'
  const original=structuredClone({p,g})
  const live=createLiveCompare(p,catalog,g)
  assert.equal(live.operating,op)
  live.setStart(2028,1,1,1439)
  live.setPeriod(365)
  live.finish()
  const before=outputs(live)
  assert.ok(live.setLoad('add-toaster',{start:1439,duration:2,enabled:true}))
  assert.equal(live.days,366)
  for(const x of live.lanes){
   near(x.frame.load,366*2/60)
   near(x.frame.grid,x.frame.load)
   near(x.frame.bill,x.frame.load*.4)
   near(x.euros,0)
   near(x.frame.trace.load,1000)
  }
  assert.ok(live.setLoad('add-toaster',{enabled:false}))
  assert.deepEqual(outputs(live),before)
  assert.deepEqual({p,g},original)
 })
 test(name+' EV window crosses midnight and respects the cheaper tariff, wallbox exclusion and energy target',()=>{
  const p=plan(),g=op?game():null
  p.home=[loadItem('wallbox')]
  p.ev={...p.ev,mode:'cheap',cheapFrom:1320,cheapTo:60,cheapRate:.15,km:0,initial:0,target:100,eff:90,limit:3000}
  if(g)p.origin='Spiel'
  const saved=structuredClone({p,g})
  const live=createLiveCompare(p,catalog,g)
  live.setStart(2028,1,1,1439)
  assert.ok(live.setLoad('ev',{enabled:true,start:1439,end:63}))
  assert.equal(row(live,'home-0').enabled,false)
  live.finish()
  for(const x of live.lanes){
   near(x.frame.load,61*3000/60000)
   near(x.frame.grid,x.frame.load)
   near(x.frame.bill,x.frame.load*.15)
   near(x.frame.trace.evSoc,x.frame.load*.9)
   near(x.euros,0)
  }
  assert.ok(live.setLoad('home-0',{enabled:true,start:1439,duration:2}))
  assert.equal(row(live,'ev').enabled,false)
  near(live.lanes[0].frame.load,2*11000/60000)
  near(live.lanes[0].frame.bill,2*11000/60000*.4)
  assert.deepEqual({p,g},saved)
 })
}

test('A single daily plan supersedes differing household overrides, stays after replacing a rig, and leaves source studies intact',()=>{
 const p=plan()
 p.home=[loadItem('oven')]
 p.rigs=[newRig('hms8002wb'),{...newRig('hms8002wb'),study:{shift:61,loadScale:200,night:800}},
  {...newRig('hms8002wb'),study:{home:[{index:0,type:'oven',mode:'off'}]}}]
 const saved=structuredClone(p),l=createLiveCompare(p,catalog,null,true)
 l.finish()
 const before=outputs(l)
 assert.notDeepEqual(before[0],before[1])
 assert.ok(l.setLoad('home-0',{start:1301,duration:1}))
 assert.ok(l.change(2,'inv','hms4001t'))
 for(const lane of l.lanes)near(lane.frame.load,1850/60000)
 assert.ok(l.setWeather('clear'))
 l.finish()
 for(const lane of l.lanes)near(lane.frame.load,1850/60000)
 assert.deepEqual(p,saved)
})
test('Imported meter readings remain the base and only explicitly selected appliances add demand',()=>{
 const p={...plan(),profile:'import',readings:Array(35040).fill(250),addHome:false,home:[loadItem('fridge'),loadItem('dish')]}
 const l=createLiveCompare(p,catalog)
 l.finish()
 assert.ok(!l.loadPlan.some(x=>x.enabled))
 near(l.lanes[0].frame.load,24)
 assert.ok(l.setLoad('home-0',{enabled:true}))
 near(l.lanes[0].frame.load,24+24*.065)
 assert.equal(l.lanes[0].p.home[1].on,false)
 assert.ok(l.resetLoads())
 near(l.lanes[0].frame.load,24)
 assert.equal(p.addHome,false)
})
test('Charging windows constrain the existing EV strategies without changing trips, targets or minimum power',()=>{
 const cfg={enabled:true,initial:50,target:51,capacity:40,eff:100,km:25,consumption:20,limit:3000}
 const reserve=makeEV({...cfg,mode:'reserve'},{start:300,duration:10})
 near(reserve.step(0,59,20,0).w,0)
 const first=reserve.step(0,60,20,0),last=reserve.step(0,61,first.soc,0)
 near(first.w,1800)
 near(last.soc,20.4)
 near(reserve.step(0,90,last.soc,0).drive,5)
 near(reserve.step(0,91,15.4,4000).w,0)
 const solar=makeEV({...cfg,mode:'solar'},{start:20,duration:10})
 near(solar.step(0,4,20,1000).w,0)
 near(solar.step(0,4,20,2000).w,2000)
 near(solar.step(0,6,20,2000).w,0)
 const fixed=makeEV({...cfg,mode:'fixed'},{start:450,duration:30})
 assert.equal(fixed.step(0,90,20,0).away,true)
 near(fixed.step(0,90,20,0).w,0)
})

test('Every day of a leap year retains its trip and buys only needed EV energy in the designated cheap window',()=>{
 for(const commissioned of [false,true]){
  const p=plan()
  if(commissioned)p.origin='Spiel'
  p.ev={...p.ev,mode:'cheap',cheapFrom:1320,cheapTo:360,cheapRate:.15,days:7,km:10,consumption:20,
   initial:100,target:100,capacity:50,eff:100,limit:3000}
  const live=createLiveCompare(p,catalog,commissioned?game():null)
  live.setStart(2028,1,1,0)
  live.setPeriod(365)
  live.finish()
  live.setLoad('ev',{enabled:true,start:1321,duration:44})
  for(const x of live.lanes){
   near(x.frame.load,732)
   near(x.frame.grid,732)
   near(x.frame.bill,109.8)
   near(x.frame.trace.evSoc,50)
   near(x.euros,0)
  }
  live.setLoad('ev',{start:700,duration:120})
  for(const x of live.lanes){
   near(x.frame.load,0)
   near(x.frame.bill,0)
   near(x.frame.trace.evSoc,0)
  }
 }
})
