import test from 'node:test'
import assert from 'node:assert/strict'
import c from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,normalize} from '../src/lab-project.js'
import {backupDemand,backupResult,stations} from '../src/lab-backup.js'
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-6,`${x} versus ${y}`)
test('Every power station follows the outlet limit, usable DC energy and inverter idle loss',()=>{
 const p=defaultLab(c),h=p.backup
 h.loads=[]
 assert.ok(stations.length>=10)
 for(const s of stations){
  h.w=150
  let r=backupResult(h,s,backupDemand(p))
  assert.equal(r.reason,'empty')
  near(r.minutes,60*.95*s.wh/(150/.85+10))
  near(r.served,2.5*r.minutes)
  h.w=s.ac+1
  r=backupResult(h,s,backupDemand(p))
  assert.equal(r.reason,'overload')
  near(r.served,0)
 }
})
test('Switch on after midnight, delayed overload, 72h cap, no load, no charge, malformed selections',()=>{
 const p=defaultLab(c)
 p.home=[{type:'tv',w:1500,on:true,manual:false,from:40,to:120}]
 Object.assign(p.backup,{loads:[0,0,'1',22,{}],start:1380,w:50,eff:100,idle:0})
 let q=normalize(p,c),h=q.backup,s={wh:5000,ac:1500}
 assert.deepEqual(h.loads,[0])
 const run=()=>backupResult(h,s,backupDemand(q))
 let r=run();assert.equal(r.reason,'overload');near(r.minutes,100);near(r.served,50*100/60)
 q.shift=120;near(run().minutes,220)
 h.loads=[];assert.equal(run().reason,'limit')
 h.startPct=5;near(run().minutes,0)
 h.w=0;assert.equal(run().reason,'idle')
})
