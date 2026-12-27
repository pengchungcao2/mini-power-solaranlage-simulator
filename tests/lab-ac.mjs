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
