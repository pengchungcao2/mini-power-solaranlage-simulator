import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,newRig,fromGame,normalize} from '../src/lab-project.js'
import {playable} from '../src/game-saves.js'
import {compare} from '../src/lab-energy.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {enterHome,addItem} from '../src/room-plan.js'
import {newOperation,liveMeter,operationYear,resetOperation} from '../src/operation.js'
import {makeEV} from '../src/ev-charge.js'

const clock=l=>[l.year,l.month,l.date,l.minute]
const close=(a,b)=>assert.ok(Math.abs(a-b)<1e-7,a+' ≠ '+b)
const meter=x=>[x.watts,x.kWh,x.stored,x.soc,x.euros,x.frame.load,x.frame.grid,x.frame.bill]
function source(){
 const p=defaultLab(catalog)
 p.rigs=[{...newRig('hms8002wb','sb3pro'),route:'ac'},newRig('hms8002wb','sb4pro'),newRig('hms8002wb','stream5000')]
 return p
}
function installed(){
 const plan={...defaultPlan('garden'),houseType:'family'}
 ensure(plan)
 const g={plan,dev:'solix4',built:structuredClone(plan.layout)}
 const c=config(g),s=g.operation=newOperation(c)
 enterHome(s,plan)
 Object.assign(addItem(s,'dish'),{program:true,from:1350,to:133,energy:12})
 Object.assign(s,{year:2027,month:11,date:31,minute:1437,stored:1.75,ac:5,grid:21})
 return {g,c,s}
}

test('ABC starts in the actual home at the same time and SoC without writing back',()=>{
 const {g,c}=installed(),p=fromGame(g,c,catalog)
 const before=structuredClone({p,g})
 const live=createLiveCompare(p,catalog,g)
 const [a,b,d]=live.lanes
 assert.deepEqual(clock(live),[2027,12,31,1437])
 for(const x of live.lanes){
  assert.equal(x.error,'')
  assert.deepEqual(x.p,a.p)
  assert.deepEqual(x.rig,p.rigs[0])
  assert.deepEqual([x.stored,x.kWh,x.euros],[1.75,0,0])
  close(x.soc,175/x.capacity)
  assert.equal(x.frame.perPanel.length,p.panels.length)
  assert.ok(meter(x).every(Number.isFinite))
 }
 assert.notEqual(a.p.home,b.p.home)
 assert.notEqual(b.p.panels,d.p.panels)
 assert.notEqual(a.rig,d.rig)
 assert.ok(live.setSpeed(3600))
 live.tick(.1)
 assert.deepEqual(clock(live),[2028,1,1,3])
 live.toggle()
 live.tick(30)
 assert.equal(live.elapsed,6)
 assert.ok(live.setSpeed(600))
 live.toggle()
 live.tick(2)
 assert.equal(live.elapsed,26)
 assert.deepEqual(meter(a),meter(b))
 assert.deepEqual(meter(a),meter(d))
 for(const x of live.lanes)assert.equal(x.frame.minute,23)
 live.reset()
 assert.equal(live.playing,false)
 assert.deepEqual([a.stored,b.stored,d.stored],[1.75,1.75,1.75])
 assert.deepEqual({p,g},before)
})

test('equipment changes replay only that lane up to the shared clock, advanced variants remain available',()=>{
 const p=source(),before=structuredClone(p)
 const live=createLiveCompare(p,catalog),[a,b,c]=live.lanes
 assert.deepEqual(a.p,b.p)
 assert.deepEqual(c.rig,a.rig)
 assert.ok(live.setSpeed(3600))
 live.tick(3)
 const first=meter(a)
 assert.equal(live.change(1,'bat','missing'),false)
 assert.equal(live.change(1,'bat',null),false)
 assert.ok(live.change(1,'bat','stream5000'))
 assert.ok(live.change(2,'inv','sun15mb0'))
 assert.equal(b.rig.bat,'stream5000')
 assert.equal(c.rig.inv,'sun15mb0')
 assert.equal(live.elapsed,180)
 assert.deepEqual(meter(a),first)
 for(const x of live.lanes)for(const key of ['inv','bat']){
  assert.ok(live.options(live.lanes.indexOf(x),key).some(o=>!o.disabled&&o.id===x.rig[key]))
 }
 live.finish()
 const final=live.lanes.map(meter)
 assert.notDeepEqual(final[0],final[1])
 assert.ok(live.ended&&!live.playing)
 live.reset()
 live.finish()
 assert.deepEqual(live.lanes.map(meter),final)
 assert.ok(live.change(1,'bat',''))
 assert.equal(b.capacity,0)
 assert.equal(b.soc,0)
 assert.deepEqual(p,before)
 const advanced=createLiveCompare(p,catalog,null,true)
 assert.deepEqual(advanced.lanes.map(x=>x.rig),p.rigs)
})

test('calendar periods cross midnight and a real leap day at exactly the selected minute',()=>{
 const l=createLiveCompare(source(),catalog)
 const a=l.lanes[0]
 assert.ok(l.setStart(2028,2,28,1438))
 assert.equal(l.lanes[0],a)
 assert.equal(l.playing,false)
 assert.equal(l.setStart(2027,2,29,60),false)
 assert.equal(l.setStart(2028,4,31,60),false)
 assert.equal(l.setStart(2028,2,29,1440),false)
 assert.equal(l.setPeriod(366),false)
 for(const [days,m,d] of [[1,2,29],[7,3,6],[30,3,29],[365,2,28]]){
  assert.ok(l.setPeriod(days))
  assert.equal(a.kWh,0)
  l.finish()
  assert.deepEqual(clock(l),[days===365?2029:2028,m,d,1438])
  assert.equal(l.elapsed,l.duration)
  assert.ok(l.lanes.every(x=>x.kWh>0&&meter(x).every(Number.isFinite)))
 }
 assert.ok(l.setStart(2027,6,15,737))
 assert.equal(l.duration,366*1440)
 l.finish()
 assert.deepEqual(clock(l),[2028,6,15,737])
 assert.ok(l.setStart(2028,6,15,737))
 assert.equal(l.duration,365*1440)
 assert.ok(l.setStart(2028,2,29,547))
 l.finish()
 assert.deepEqual(clock(l),[2029,2,28,547])
})

test('live totals agree with the advanced annual energy balance over the same year',()=>{
 const p=source()
 p.rigs.length=1
 const l=createLiveCompare(p,catalog)
 l.setStart(2027,1,1,0)
 l.setPeriod(365)
 l.finish()
 const {year:y,rig,stored}=compare(p,catalog).runs[0]
 for(const x of l.lanes){
  close(x.kWh,y.solar-y.derate-y.wire-y.clipped-y.converter)
  close(x.euros,y.euros)
  close(x.stored,stored+rig.cap-rig.usable)
  close(x.frame.grid,y.grid)
  close(x.frame.load,y.load)
 }
})

test('one-click steps advance all three existing rigs from the displayed time, including a partial day',()=>{
 const p=source(),before=structuredClone(p)
 const l=createLiveCompare(p,catalog,null,true)
 const rigs=l.lanes.map(x=>x.rig)
 l.setStart(2028,1,31,1427)
 l.setSpeed(600)
 assert.equal(l.jump(2),false)
 assert.equal(l.jump('month'),true)
 assert.deepEqual(clock(l),[2028,2,29,1427])
 assert.equal(l.elapsed,29*1440)
 assert(!l.playing&&!l.ended)
 assert.deepEqual(l.lanes.map(x=>x.rig),rigs)
 assert.ok(l.lanes.every(x=>x.frame.minute===1427 && x.kWh>0 && x.euros>0))
 const totals=l.lanes.map(meter)
 l.reset()
 assert.equal(l.days,1)
 for(let i=0;i<4;i++)l.jump(7)
 l.jump(1)
 assert.deepEqual(l.lanes.map(meter),totals)
 l.toggle()
 l.tick(2.35)
 const elapsed=l.elapsed
 assert.deepEqual(clock(l),[2028,3,1,10])
 for(const [delta,date] of [[1,2],[3,5],[5,10],[7,17]]){
  l.jump(delta)
  assert.deepEqual(clock(l),[2028,3,date,10])
  assert.ok(l.playing && !l.ended && l.speed===600)
  assert.ok(l.lanes.every(x=>x.frame.minute===10))
 }
 close(l.elapsed,elapsed+16*1440)
 assert.deepEqual(p,before)
})

test('calendar year jump counts leap day, extends an expired timer and can restart from its original clock',()=>{
 const l=createLiveCompare(source(),catalog)
 l.setStart(2027,3,1,523)
 l.setPeriod(365)
 l.finish()
 const final=l.lanes.map(meter)
 assert.equal(l.elapsed,366*1440)
 l.reset()
 l.jump('year')
 assert.deepEqual(clock(l),[2028,3,1,523])
 assert.deepEqual(l.lanes.map(meter),final)
 assert.equal(l.days,731)
 l.finish()
 assert.ok(l.ended&&!l.playing)
 l.jump(3)
 assert.deepEqual(clock(l),[2029,3,4,523])
 assert.ok(!l.ended&&!l.playing)
 l.finish()
 l.toggle()
 assert.deepEqual(clock(l),[2027,3,1,523])
 assert.equal(l.days,366)
 assert.ok(l.playing&&!l.ended && l.lanes.every(x=>x.kWh===0))
 l.setStart(2028,2,29,721)
 l.jump('year')
 assert.deepEqual(clock(l),[2029,2,28,721])
 l.setStart(2029,1,31,721)
 l.jump('month')
 assert.deepEqual(clock(l),[2029,2,28,721])
})

test('one additional solar day is counted when the year spans February 29',()=>{
 const l=createLiveCompare(defaultLab(catalog),catalog)
 const sum=(year,month,date,time,days)=>{
  l.setStart(year,month,date,time)
  l.setPeriod(days)
  l.finish()
  return l.lanes[0].kWh
 }
 const leap=sum(2027,6,15,720,365),ordinary=sum(2028,6,15,720,365)
 assert.ok(leap>ordinary)
 close(leap-ordinary,sum(2028,2,29,0,1))
})

test('a partial first five-minute bin only charges for the remaining minutes',()=>{
 const car=makeEV({enabled:true,mode:'reserve',capacity:40,initial:50,target:51,eff:100,leave:450})
 const x=car.step(0,89,20.32,0,false,.4)
 close(x.w,2400)
 close(x.gain,.08)
 close(x.soc,20.4)
 assert.equal(car.step(0,90,20.4,0,false,.4).drive,0)
})

test('high-speed comparison keeps all three meters synchronized and reaches the exact annual totals',()=>{
 const p=source(),l=createLiveCompare(p,catalog,null,true)
 l.setPeriod(365)
 l.finish()
 const final=l.lanes.map(meter)
 l.reset()
 l.toggle()
 for(const tempo of [360000,10800000]){
  assert.ok(l.setSpeed(tempo))
  assert.equal(normalize({...p,cursor:{...p.cursor,tempo}},catalog).cursor.tempo,tempo)
  const before=l.elapsed
  l.tick(.005)
  assert.equal(l.elapsed-before,tempo*.005/60)
 }
 for(let i=0;i<500&&!l.ended;i++){
  l.tick(.08)
  assert.ok(l.lanes.every(x=>x.frame.minute===l.minute))
 }
 assert.equal(l.elapsed,l.duration)
 assert.deepEqual(l.lanes.map(meter),final)
})

test('fast single-system clock preserves scheduled consumption, interrupted events and save compatibility',()=>{
 const {g,c,s}=installed()
 Object.assign(g,{assemblyVersion:1,phase:'operation',cables:g.built.map((_,i)=>i+1)})
 s.days=39;s.minute=0
 s.speed=6000
 assert.ok(playable(g,'free'))
 s.speed=180000
 assert.ok(playable(g,'free'))
 const ref=structuredClone(s)
 liveMeter(c,ref).advance(8000)
 const m=liveMeter(c,s)
 let time=8000.25,updated=false
 for(let i=0;i<100&&time>=1;i++){
  const r=m.advanceFrame(time)
  time=r.remaining
  updated||=r.updated
 }
 assert.equal(time,.25)
 assert.ok(updated&&!s.paused)
 assert.equal(s.fault,'wifi')
 assert.deepEqual(s,ref)
})

test('single-system reset retains battery and furniture, clears meter and uses its fixed 365-day year',()=>{
 const {g,c,s}=installed()
 assert.equal(operationYear({days:213}),2027)
 assert.equal(operationYear({days:214}),2028)
 const before=structuredClone(g)
 assert.equal(resetOperation(g,2028,2,29,0),false)
 assert.equal(resetOperation({...g,retrofit:{order:{}}},2028,1,1,0),false)
 assert.deepEqual(g,before)
 Object.assign(s,{monthRun:{},events:[{}],resolved:3,fault:'wifi',phone:true})
 assert.ok(resetOperation(g,2030,12,31,1439))
 assert.equal(s.monthRun,undefined)
 assert.deepEqual([s.days,s.ac,s.grid,s.resolved,s.fault,s.phone,s.paused],[0,0,0,0,null,false,true])
 assert.deepEqual([s.stored,s.initialStored],[1.75,1.75])
 assert.deepEqual(s.home,before.operation.home.map(a=>'energy' in a?{...a,energy:0}:a))
 assert.deepEqual(g.built,before.built)
 s.paused=false
 liveMeter(c,s).advance(1)
 assert.deepEqual([s.year,s.month,s.date,s.minute],[2031,0,1,0])
})
