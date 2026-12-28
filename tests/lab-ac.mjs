import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {defaultLab,newRig} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {acFileText} from '../src/lab-ac.js'

const rig=id=>newRig('hms8002wb',id)
function source(){
 // Pause charging so two larger batteries cannot soak up the same DC
 // surplus and mask the effects of AC clipping in the gross PV reading.
 return {...defaultLab(catalog),weather:'clear',demand:0,storageMode:'direct',
  home:[{type:'fridge',manual:true,on:true,w:4500}],
  panels:Array.from({length:10},()=>({wp:500,shade:0,angle:0})),
  rigs:[{...rig('stream5000'),pack:'stream5000ext:1'}]}
}
const meter=x=>[x.kWh,x.euros,x.stored,x.frame.grid]
const sign=(l,i,w)=>l.ac.sign(l.ac.request(i,w))

for(const mode of ['standalone','operating'])test('AC changes replay only the selected lane at the same clock · '+mode,()=>{
 const p=source(),game=mode==='operating'?{operation:{calendar:'civil',year:2027,month:5,date:21,minute:0,stored:0}}:null
 if(game)p.origin='Spiel'
 const original=structuredClone({p,game})
 const live=createLiveCompare(p,catalog,game)
 live.setStart(2027,6,21,0)
 live.finish()
 const [a,b,c]=live.lanes,first=meter(a)
 assert.equal(a.acMax,3000)
 assert.ok(live.ac.apply(1,2500,sign(live,1,2500)))
 assert.ok(live.ac.apply(2,3000,sign(live,2,3000)))
 assert.deepEqual(live.lanes.map(l=>l.run.rig.ac),[800,2500,3000])
 assert.deepEqual(live.lanes.map(l=>l.run.rig.dischargeLimit),[800,2500,3000])
 assert.deepEqual(meter(a),first)
 assert.ok(a.kWh<b.kWh&&b.kWh<c.kWh)
 assert.ok(a.euros<b.euros&&b.euros<c.euros)
 assert.equal(live.elapsed,1440)
 const last=live.lanes.map(meter)
 console.log(mode,last.map(([kWh,euros])=>[kWh.toFixed(3),euros.toFixed(3)]))
 live.reset();live.finish()
 assert.deepEqual(live.lanes.map(meter),last)
 assert.ok(live.ac.apply(0,400))
 assert.ok(a.kWh<first[0]&&a.euros<first[1])
 assert.ok(live.ac.apply(0,800))
 assert.deepEqual(live.lanes.map(meter),last)
 assert.deepEqual({p,game},original)
})

for(const origin of ['Labor','Spiel'])test('E2700 Pro · one signed 1500 W comparison without BP2700 · '+origin,()=>{
 const p={...source(),origin,dev:'solix',limit:1500,storageMode:'auto',rigs:[rig('sb3pro')]}
 p.panels.length=8
 const game={operation:{calendar:'civil',year:2027,month:5,date:21,minute:0,stored:2.688}}
 const l=createLiveCompare(p,catalog,game),[a,b,c]=l.lanes
 assert.equal(c.acMax,1500)
 assert.equal(c.acWatts,800)
 assert.equal(l.ac.request(2,1501),null)
 const draft=l.ac.request(2,1500)
 assert.equal(l.ac.apply(2,1500,draft),false)
 assert.equal(c.run.rig.dischargeLimit,800)
 assert.ok(l.ac.apply(2,1500,l.ac.sign(draft)))
 assert.ok(l.ac.apply(1,1200,sign(l,1,1200)))
 assert.deepEqual(l.lanes.map(x=>x.run.rig.ac),[800,1200,1500])
 assert.deepEqual(l.lanes.map(x=>x.frame.trace.out),[800,1200,1500])
 l.tick(.5)
 assert.ok(a.euros<b.euros&&b.euros<c.euros&&c.frame.grid<b.frame.grid)
 l.setStart(2027,6,21,720)
 assert.ok(a.frame.trace.pvAC<b.frame.trace.pvAC&&b.frame.trace.pvAC<c.frame.trace.pvAC)
 assert.equal(c.run.rig.b.acOut,800)
 assert.equal(c.run.rig.b.dcDischarge,1200)
 assert.equal(c.run.rig.chargeLimit,1800)
 assert.ok(l.change(2,'pack','bp2700:1'))
 assert.equal(l.ac.current(2),undefined)
 assert.equal(c.acWatts,800)
 assert.equal(c.acMax,1500)
 assert.ok(l.ac.apply(2,1500,sign(l,2,1500)))
 assert.equal(c.run.rig.dischargeLimit,1500)
})

test('E2700 Pro · a separate PV inverter and custom discharge setting keep their own limits',()=>{
 const p={...source(),rigs:[{...rig('sb3pro'),route:'ac'},{...rig('sb3pro'),discharge:600}]}
 const l=createLiveCompare(p,catalog,null,true),[ac,dc]=l.lanes
 for(const i of [0,1])assert.ok(l.ac.apply(i,1500,sign(l,i,1500)))
 assert.equal(ac.run.rig.ac,800)
 assert.equal(ac.run.rig.acMeterLimit,1500)
 assert.equal(ac.run.rig.dischargeLimit,1500)
 assert.equal(dc.run.rig.ac,1500)
 assert.equal(dc.run.rig.dischargeLimit,600)
})

test('Only an exact, current, NPC-signed game file can authorize a new value above 800 W',()=>{
 const l=createLiveCompare(source(),catalog)
 const [a,b]=l.lanes
 for(const w of [-2,0,800.5,NaN,Infinity,3001,'1000']){
  assert.equal(l.ac.request(0,w),null)
  assert.equal(l.ac.apply(0,w),false)
 }
 const unsigned=l.ac.request(0,801)
 assert.match(acFileText(unsigned),/SPIELSIMULATION.*KEIN ECHTER NACHWEIS/)
 assert.equal(l.ac.apply(0,801),false)
 assert.equal(l.ac.apply(0,801,unsigned),false)
 assert.equal(l.ac.apply(0,801,{...unsigned,signed:true}),false)
 const signed=l.ac.sign(unsigned)
 assert.match(acFileText(signed),/Elektrikerin \(NPC\)/)
 assert.equal(l.ac.apply(0,802,signed),false)
 assert.equal(l.ac.apply(1,801,signed),false)
 assert.equal(a.acWatts,800)
 assert.ok(l.ac.apply(0,801,signed))
 assert.equal(a.acWatts,801)
 assert.equal(b.acWatts,800)
 assert.equal(l.ac.apply(0,801,signed),false)
 const pending=sign(l,0,3000)
 assert.ok(l.change(0,'pack','stream5000ext:2'))
 assert.equal(a.acMax,3000)
 assert.equal(a.acWatts,800)
 assert.equal(l.ac.current(0),undefined)
 assert.equal(l.ac.apply(0,3000,pending),false)
 assert.ok(l.change(0,'pack',''))
 assert.equal(a.acMax,2500)
 assert.equal(l.ac.request(0,2501),null)
 assert.ok(l.ac.apply(0,2500,sign(l,0,2500)))
 assert.ok(l.change(0,'bat','sb4pro'))
 assert.equal(a.acWatts,800)
 assert.equal(a.acMax,2500)
 assert.ok(l.change(0,'pack','bp5000:3'))
 assert.equal(a.acMax,2500)
 assert.ok(l.ac.apply(0,2400,sign(l,0,2400)))
 assert.ok(l.change(0,'inv','sun15mb0'))
 assert.equal(a.acWatts,800)
 assert.equal(a.acMax,15000)
 assert.equal(l.ac.current(0),undefined)
})

test('Large commissioned systems retain their original state. Edited copies cannot reuse approvals',()=>{
 const p={...source(),origin:'Spiel',limit:15000,rigs:[newRig('sun15mb0')]}
 const l=createLiveCompare(p,catalog,{})
 assert.equal(l.lanes[0].acWatts,15000)
 assert.ok(l.change(1,'bat','sb4pro'))
 assert.equal(l.lanes[1].acWatts,800)
 assert.equal(l.lanes[0].acWatts,15000)
 assert.ok(l.ac.apply(1,2000,sign(l,1,2000)))
 assert.equal(createLiveCompare({...p,rigs:l.editorRigs()},catalog,{},true).lanes[1].acWatts,800)
 assert.equal(p.limit,15000)
})
