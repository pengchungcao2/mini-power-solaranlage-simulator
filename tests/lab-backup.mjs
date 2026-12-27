import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {backupDemand,backupResult,stations} from '../src/lab-backup.js'
import {freshBench,candidate} from '../src/lab-bench.js'
import {compare} from '../src/lab-energy.js'
import {normalize} from '../src/lab-project.js'
import {projectFor} from '../src/lab-variation.js'
import {backupView} from '../src/lab-view.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-7,x+' != '+y)
test('Reserve reached exactly before a load spike or at the 72 h boundary',()=>{
 const p=freshBench(),h=p.backup,unit={wh:2000,ac:1500}
 Object.assign(h,{loads:[1],start:1020,startPct:10,minPct:5,eff:100,idle:0,w:100})
 Object.assign(p.home[1],{from:1080,to:1200,w:1800})
 const run=()=>backupResult(h,unit,backupDemand(p))
 const r=run()
 assert.equal(r.reason,'empty')
 assert.equal(r.minutes,60)
 near(r.served,100)
 assert.equal(r.left,0)
 Object.assign(h,{startPct:5,start:1080})
 assert.deepEqual(run(),{minutes:0,reason:'empty',served:0,left:0})
 Object.assign(h,{loads:[],startPct:95,w:25})
 const end=run()
 assert.equal(end.reason,'empty')
 assert.equal(end.minutes,4320)
 near(end.served,1800)
})

test('Separate outlet follows A/B/C appliance plans and never powers the grid-tied home',()=>{
 const raw=freshBench()
 Object.assign(raw,{incident:'outage',demand:0})
 raw.rigs[1].study={loadScale:125,shift:60,home:[
  {index:0,type:'fridge',mode:'off'},{index:1,type:'tv',mode:'plan',w:260}
 ]}
 raw.rigs[2].study={home:[{index:1,type:'tv',mode:'off'}]}
 const before=backupDemand(projectFor(raw,raw.rigs[1]))
 raw.rigs[1]=candidate(raw,1,'hb4020ac')
 const p=normalize(raw,catalog),station=stations.find(x=>x.id==='c300x')
 const plans=p.rigs.map(r=>backupDemand(projectFor(p,r)))
 assert.deepEqual(plans[1],before)
 assert.deepEqual(plans.map(d=>d.series[0]),[145,0,65])
 assert.deepEqual(plans.map(d=>d.peak),[145,325,65])
 const [a,b,c]=plans.map(d=>backupResult(p.backup,station,d))
 near(a.minutes,60*288*.95/(145/.85+10))
 assert.equal(b.reason,'overload')
 assert.equal(b.minutes,60)
 near(b.left,288*.95-10)
 near(c.minutes,60*288*.95/(65/.85+10))

 const result=compare(p,catalog)
 for(const [index,r] of result.runs.entries()){
  near(r.year.short,[.58,.975,.26][index])
  const day=r.curve(318)
  for(const t of day.slice(216,264)){
   near(t.short,t.load)
   near(t.grid+t.feed+t.charge+t.out+t.used,0)
   near(t.soc,day[215].soc)
  }
  const view=backupView({p,index,result})
  assert.ok(view.includes(plans[index].series[0]+' W zu Beginn'))
  assert.ok(view.includes('Spitze '+plans[index].peak+' W'))
 }
})
