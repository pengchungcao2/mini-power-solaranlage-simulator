import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {normalizeEV} from '../src/ev-charge.js'
import {defaultLab} from '../src/lab-project.js'
import {trial,compare,demandCurve,residual,netBill} from '../src/lab-energy.js'
import {playback} from '../src/lab-playback.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-7,x+' != '+y)
const project=(ev={})=>({...defaultLab(catalog),home:[],demand:0,rate:.35,tariff:.08,
 ev:normalizeEV({enabled:true,mode:'fixed',km:0,...ev})})
const source=(pv,load=0,d=0)=>({m:0,date:1,d,wire:new Float64Array(288),
 gross:Float64Array.from({length:288},(_,i)=>pv(i)),load:new Float64Array(288).fill(load)})
const unity={peak:1,at:()=>1,pts:[]}
const rig={errors:[],has:false,route:'ac',pvMax:22000,ac:22000,inverterMax:22000,
 usable:0,chargeLimit:0,dischargeLimit:0,direct:unity,cycle:unity}
const run=(p,day,machine=rig)=>trial(p,machine,{series:[day]})
function check(e,p){
 near(residual(e),0)
 near(e.evAc,e.evGrid+e.evPv)
 near(e.evAc,e.evGain+e.evLoss)
 near(e.evInitial+e.evGain,e.evEnd+e.evDrive)
 near(e.charge-e.out,e.loss+e.change)
 const rate=p.ev.mode==='cheap'?p.ev.cheapRate:p.rate
 near(e.evCost,e.evGrid*rate)
 near(e.bill,(e.grid-e.evGrid)*p.rate+e.evCost-e.feed*p.tariff)
 near(e.bill,netBill(e,p))
 near(e.bill+e.euros,(e.load-e.short-e.evAc)*p.rate+e.evAc*rate)
}

test('A 2.5-minute charge imports first, then exports at the instantaneous cap',()=>{
 const p={...project({capacity:10,initial:49,target:50,eff:100,limit:2400}),exportLimit:400}
 const r=run(p,source(i=>i===0?800:0)),t=r.curve(0)[0]
 near(t.evPower,2400);near(t.evFraction,.5)
 // The car takes all 756 W for half the interval. For the other half,
 // 400 W can be exported. Curtailment is recorded on the original DC side.
 near(t.evW,1200);near(t.evPv,378);near(t.evGrid,822)
 near(t.grid,822);near(t.feed,200);near(t.ac,578);near(t.curtailed,800-578/.945)
 near(r.year.limited,178/12000);near(r.year.evEnd,5)
 near(r.year.direct,378/12000)
 check(r.year,p)
})

test('AC and DC home storage take priority. Neither charges the car by discharging.',()=>{
 const p=project({mode:'solar',initial:0,limit:3680})
 // Straddle the EV minimum after the PV adjustment and household charging.
 const day=source(i=>i===0?3300:i===1?3800:0,100)
 for(const route of ['ac','dc']){
  const machine={...rig,route,has:true,usable:5,chargeLimit:2000,dischargeLimit:3000}
  const r=run(p,day,machine),trace=r.curve(0)
  near(trace[0].charge,2000);near(trace[0].feed,1018.5);near(trace[0].evW,0)
  near(trace[1].charge,2000);near(trace[1].evW,1491);near(trace[1].grid,0)
  near(trace[2].out,100);near(trace[2].evW,0)
  near(r.year.evGrid,0);check(r.year,p)
  const fixed=project({mode:'fixed',initial:0})
  const all=run(fixed,day,machine),z=all.curve(0)[2]
  near(z.out,100);near(z.grid,3680);near(z.evGrid,3680)
  check(all.year,fixed)
 }
})

test('All modes stay off during an outage. A low tariff applies only to purchased EV power.',()=>{
 const first=source(()=>1000,100)
 const p=project({mode:'cheap',cheapFrom:0,cheapTo:5,cheapRate:.11,limit:2400})
 const r=run(p,first),x=r.curve(0)[0]
 near(x.evGrid,1555);near(x.evPv,845);near(r.year.evCost,1555/12000*.11)
 near(r.year.euros,.1*24*.35+845/12000*.11+r.year.feed*.08)
 check(r.year,p)
 for(const mode of ['fixed','solar','reserve','cheap']){
  const q={...project({mode,initial:0,capacity:250,target:100,leave:1320,back:300,
   days:7,cheapFrom:0,cheapTo:0}),incident:'outage'}
  const day={...source(()=>3000,70,318),m:10,date:15}
  const z=run(q,day),trace=z.curve(0)
  assert.ok(trace[215].evW>0)
  for(const t of trace.slice(216,264)){
   assert.equal(t.outage,true)
   near(t.evW+t.grid+t.feed+t.evGain+t.evLoss,0)
   near(t.evSoc,trace[215].evSoc)
   near(t.short,70)
  }
  near(z.year.short,.28);check(z.year,q)
 }
})

test('Annual totals, costs and replay agree. A legacy wallbox is muted without deleting its original schedule.',()=>{
 const p=project({mode:'cheap',cheapRate:.12,km:40,cheapFrom:60,cheapTo:300})
 p.home=[{type:'wallbox',w:3600,on:true,manual:true},{type:'tv',w:40,on:true,manual:true}]
 const old=structuredClone(p);old.ev.enabled=false
 near(demandCurve(old)[0],3640);near(demandCurve(p)[0],40)
 const {runs}=compare(p,catalog)
 for(const [i,r] of runs.entries()){
  assert.ok(r.year,r.error)
  check(r.year,p)
  assert.equal(r.year.evDepartures,261)
  assert.equal(r.year.evShort,1)
  near(r.year.evUnmet,0)
  near(r.year.load-r.year.evAc,.04*24*365)
  let soc=30
  for(const day of r.days){
   near(day.e.evInitial,soc);check(day.e,p);soc=day.e.evEnd
  }
  near(soc,r.year.evEnd)
  for(const month of r.months)check(month,p)
  const view=playback(p,i,r)
  const start=view.at(0,12)
  assert.ok(start.trace.evCheap&&start.trace.evGrid>0)
  assert.deepEqual(start.activeLoads.map(a=>a.index),[1])
  near(start.netPerHour,.04*.35+3.68*.12)
  const end=view.at(364,287)
  near(end.trace.evSoc,r.year.evEnd);near(end.bill,r.year.bill)
  near(end.euros,r.year.euros);near(end.used,r.self);near(end.load,r.year.load)
  near(view.at(0,12).trace.evSoc,start.trace.evSoc)
 }
 assert.equal(p.home[0].w,3600)
})
