import test from 'node:test'
import assert from 'node:assert/strict'
import catalog,{syncLabAccess} from '../src/lab-home-catalog.js'
import {defaultLab,newRig,normalize} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {spatialPlan} from '../src/lab-spatial.js'

const rig=(bat='',settings={})=>({...newRig('hms3501t',bat),...settings})
const project=(...rigs)=>({...defaultLab(catalog),spent:2068.55,rigs})
const meters=x=>[x.kWh,x.stored,x.soc,x.euros,x.frame.load,x.frame.bill,x.frame.grid,x.frame.feed]
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-7,x+' ≠ '+y)

test('Adding an AC-capable battery keeps the PV-only inverter and its clipping ceiling',t=>{
 t.after(()=>syncLabAccess(null))
 syncLabAccess({owned:['labHall']})
 const p=project(rig()),live=createLiveCompare(p,catalog)
 live.jump(7)
 const [a,b,c]=live.lanes,before=meters(a)
 assert.ok(live.change(1,'bat','sb3pro'))
 assert.equal(b.run.rig.route,'ac')
 assert.equal(b.run.rig.integrated,false)
 assert.equal(b.run.rig.ac,350)
 assert.equal(b.run.rig.i.id,'hms3501t')
 const explicit=createLiveCompare(project(rig('sb3pro',{route:'ac'})),catalog)
 explicit.jump(7)
 assert.deepEqual(meters(b),meters(explicit.lanes[0]))
 assert.deepEqual(meters(a),before)
 assert.deepEqual(meters(c),before)
 // Replacing an AC-only battery whose raw route is "auto" stays AC.
 assert.ok(live.change(1,'bat','hb4020ac'))
 assert.ok(live.change(1,'bat','sb4pro'))
 assert.equal(b.run.rig.route,'ac')
 // No AC input in the catalogue. Never invent one.
 assert.ok(live.change(2,'bat','sb2pro'))
 assert.equal(c.run.rig.integrated,true)
 assert.equal(c.run.rig.route,'dc')
})

test('Integrated heads stay DC when opened or restarted. Explicit inverter changes cannot reuse a DC fleet',()=>{
 const p=project(rig('sb3pro',{group:'51166714659163',towerPacks:[['bp2700'],[]]}))
 const saved=structuredClone(p)
 const l=createLiveCompare(p,catalog),[a,b,c]=l.lanes
 l.setStart(2028,2,29,647)
 l.reset()
 l.jump(7)
 for(const x of [a,b,c]){
  assert.equal(x.run.rig.integrated,true)
  assert.equal(x.capacity,8.064)
  assert.equal(x.run.rig.route,'dc')
 }
 const untouched=meters(a)
 assert.ok(l.change(1,'inv','hms4001t'))
 assert.equal(b.run.rig.i.id,'hms4001t')
 assert.equal(b.run.rig.ac,400)
 assert.equal(b.run.rig.route,'pv')
 assert.equal(b.rig.bat,'')
 assert.equal(b.rig.group,undefined)
 assert.equal(b.rig.towerPacks,undefined)
 assert.deepEqual(meters(a),untouched)
 assert.deepEqual(meters(c),untouched)
 assert.deepEqual(p,saved)
 // A supported AC fleet keeps both heads on its external PV path.
 const ac=createLiveCompare(project(rig('streamac5000',{group:'54203626455387'})),catalog)
 assert.ok(ac.change(1,'inv','hms4001t'))
 assert.equal(ac.lanes[1].run.rig.ac,400)
 assert.equal(ac.lanes[1].run.rig.route,'ac')
 assert.equal(ac.lanes[1].capacity,10.048)
})

test('Changing the inverter of one installed stack keeps the pack identity and drops DC-only assumptions',()=>{
 const p={...project(rig('sb4pro',{installed:true,capacity:10.048,charge:2100,discharge:390,manual:99})),dev:'solix4'}
 p.spatial={...spatialPlan(p),rig:{primary:'solix4',pack:'bp5000',count:1}}
 const l=createLiveCompare(p,catalog),[a,b]=l.lanes
 assert.equal(a.run.rig.integrated,true)
 assert.equal(a.pack.value,'bp5000:1')
 assert.ok(l.change(1,'inv','hms4001t'))
 assert.equal(b.run.rig.route,'ac')
 assert.equal(b.capacity,10.048)
 assert.equal(b.pack.value,'bp5000:1')
 assert.deepEqual(b.run.rig.units,{sb4pro:1,bp5000:1})
 assert.deepEqual([b.rig.charge,b.rig.discharge,b.rig.manual],[0,0,0])
 assert.equal(a.run.rig.chargeLimit,2100)
 assert.equal(a.run.rig.installed,true)
})

test('Additional prices expire only after a real change and never return against a different A',()=>{
 const p=normalize(project(rig('sb3pro'),rig('sb4pro',{price:936.55}),rig('hb4020ac',{price:310}),rig('sb4pro',{price:401.25})),catalog)
 const saved=structuredClone(p)
 const live=createLiveCompare(p,catalog,null,true),[a,b,c]=live.lanes
 const prices=()=>live.lanes.map(x=>[x.rig.price,x.run.rig.price,x.p.rigs[0].price])
 live.jump(3)
 const old=prices()
 assert.equal(live.change(0,'pack','bp7000:3'),false)
 assert.ok(live.change(0,'bat','sb3pro'))
 assert.deepEqual(prices(),old)
 assert.ok(live.change(1,'inv','hms4001t'))
 assert.deepEqual(prices()[1],[null,null,null])
 assert.deepEqual(prices()[2],[310,310,310])
 const editor=live.editorRigs()
 assert.equal(editor.length,4)
 assert.equal(editor[3].price,401.25)
 editor[3].price=122
 assert.equal(live.editorRigs()[3].price,401.25)
 const other=[meters(b),meters(c)]
 assert.ok(live.change(0,'pack','bp2700:1'))
 assert.equal(a.capacity,5.376)
 assert.deepEqual(live.editorRigs()[3],{...saved.rigs[3],price:null})
 assert.deepEqual(prices()[2],[null,null,null])
 assert.deepEqual([meters(b),meters(c)],other)
 assert.ok(live.change(2,'bat','sb4pro'))
 assert.ok(live.change(2,'bat','hb4020ac'))
 live.reset()
 assert.deepEqual(prices()[2],[null,null,null])
 assert.deepEqual(p,saved)
 assert.equal(normalize({...p,rigs:live.lanes.map(x=>x.rig)},catalog).spent,2068.55)
})

test('An older yearless game, a partial first bin and February 29 on a 1 kW meter',()=>{
 const p={...project(rig()),demand:0,night:0,standby:0,rate:.38,tariff:.09,
  home:[{type:'fridge',w:1000,manual:true,on:true,from:0,to:0}]}
 const game={operation:{days:272,month:1,date:28,minute:1437,stored:0}}
 const original=structuredClone(game)
 const live=createLiveCompare(p,catalog,game)
 assert.deepEqual(live.start,{year:2028,month:2,date:28,minute:1437})
 live.jump('year')
 const [a,b,c]=live.lanes
 near(a.frame.load,8784)
 near(a.frame.grid+a.kWh,8784+a.frame.feed)
 near(a.frame.bill+a.euros,8784*p.rate)
 const final=meters(a)
 live.setPeriod(365)
 live.finish()
 assert.deepEqual(meters(a),final)
 assert.ok(live.change(1,'bat','sb4pro'))
 assert.ok(live.change(1,'pack','bp5000:2'))
 assert.ok(live.change(2,'inv','hms8002wb'))
 for(const lane of [a,b,c]){
  near(lane.frame.load,8784)
  near(lane.frame.bill+lane.euros,8784*p.rate)
 }
 assert.deepEqual(meters(a),final)
 live.setStart(2028,2,29,1437)
 for(const lane of [a,b,c])assert.deepEqual(meters(lane),Array(8).fill(0))
 live.finish()
 for(const lane of [a,b,c]){
  near(lane.frame.load,8760)
  near(lane.frame.bill+lane.euros,8760*p.rate)
 }
 assert.deepEqual(game,original)
})
