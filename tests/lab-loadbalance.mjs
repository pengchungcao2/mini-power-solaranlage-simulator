import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,newRig} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {compare,trial,residual} from '../src/lab-energy.js'
import {playback} from '../src/lab-playback.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' != '+y)

test('Ultra + AC Pro: round-off cannot block AC discharge or hide standby',()=>{
 const p={...defaultLab(catalog),standby:6}
 const rig=resolveScenario(p,{...newRig('hms8002wb','streamultra'),group:'52918717776219'},catalog)
 // Five hours of surplus fill both batteries. Once the DC unit empties,
 // only the remaining household demand comes from the AC companion.
 const gap=800-12*.95*.945
 const row=f=>Float64Array.from({length:288},(_,i)=>f(i))
 const day={m:0,date:1,gross:row(i=>i<60?2000:12),load:row(i=>i<60?0:800),wire:new Float64Array(288)}
 const r=trial(p,rig,{series:[day]}),frames=r.curve(0)
 const active=frames[96],empty=frames[200]
 near(active.stored,0)
 assert.ok(active.secondary>0)
 assert.equal(active.ain,0)
 near(active.aout,gap)
 near(active.grid,0)
 near(empty.soc,0)
 near(empty.grid,gap+p.standby)
 near(residual(r.year),0)
})

test('Replaying a finished comparison retains its tariff and appliance settings',()=>{
 const p=defaultLab(catalog)
 p.rigs=[{...p.rigs[0],study:{home:[{index:0,type:'fridge',mode:'on',w:75}]}}]
 p.tariff=.08
 const [r]=compare(p,catalog).runs,screen=playback(p,0,r)
 const bill=r.year.grid*p.rate-r.year.feed*p.tariff
 p.rate=1.5
 p.tariff=.5
 p.rigs[0].study.home[0].w=1000
 for(const clock of [screen,playback(p,0,r)]){
  const end=clock.at(364,287)
  near(end.euros,r.year.euros)
  near(end.bill,bill)
  near(end.activeLoads.find(x=>x.index===0).watts,75)
 }
})

test('A blackout remains visible with no unmet demand',()=>{
 const p={...defaultLab(catalog),incident:'outage',demand:0,loadScale:0}
 p.rigs=[p.rigs[0]]
 const [r]=compare(p,catalog).runs,clock=playback(p,0,r)
 assert.equal(clock.at(318,215).outage,false)
 assert.deepEqual(clock.at(318,215).activeLoads,[])
 const cut=clock.at(318,216)
 assert.equal(cut.outage,true)
 assert.equal(cut.trace.short,0)
 assert.equal(clock.at(318,264).outage,false)
})
