// node tests/geometry/yard-expanded.mjs
// Exercise the real order, battery installation and JSON restore paths
// before testing the paid meshes. No fixture files or renderer needed.
import assert from 'node:assert/strict'
import {gardenRun,labels} from './yard30.mjs'
import {check} from './ground16.mjs'
import {MOUNTS} from '../../src/mounts.js'
import {config,ready,supports} from '../../src/rules.js'
import {placementIssue} from '../../src/parcel.js'
import {footprint} from '../../src/layout.js'
import {newOperation} from '../../src/operation.js'
import {quote,pay} from '../../src/purchase.js'
import {packSpec} from '../../src/retrofit-parts.js'
import {retrofitOrder,retrofitStep,restoreRetrofit} from '../../src/retrofit.js'

// Model, panel count, module, row shift, extra packs, face, X, Z, cabinet yaw, panel yaw.
const controls=[
 ['solix4',1,'ulica',.12,5,'yardLeft',-7.9,-6.15,285,45],
 ['sf2400pro',2,'aiko',-.05,0,'yardLeft',-7.65,-.79,285,90],
 ['sf2400pro',2,'joly',-.23,5,'yardBack',-2.27,-10.15,165],
 ['zen',2,'aiko',.15,5,'yardRight',7.65,-5.57,240],
 ['sf2400pro',3,'joly',.28,3,'ground',2.8,6.93,300],
 ['sf2400pro',3,'ulica',-.11,3,'yardLeft',-7.65,-2.15,150],
 ['zen',3,'joly',.23,0,'ground',2.13,1.51,60],
 ['zen',3,'joly',-.24,0,'yardRight',7.65,-.78,90],
 ['sf2400pro',4,'aiko',.05,3,'yardBack',-1.31,-10.15,135],
 ['solix',4,'ulica',-.15,0,'yardBack',-1.09,-10.15,135],
 ['zen',4,'ulica',.28,1,'yardBack',-1.3,-10.15,150,180],
 ['solix',8,'ulica',.28,0,'yardLeft',-7.65,-6.56,30],
 ['solix4',9,'ulica',.18,5,'ground',-2.7,6.96,345],
 ['solix4',10,'aiko',.18,1,'ground',0,1.75,30],
 ['solix4',11,'ulica',.18,5,'ground',-2.7,6.96,345],
 ['solix4',12,'ulica',-.12,0,'yardBack',-1.24,-10.15,240],
 ['solix4',12,'ulica',.21,0,'ground',-.33,7.36,120],
 ['solix4',12,'joly',.05,0,'ground',.66,1.7,195],
 ['solix4',12,'aiko',-.01,0,'yardLeft',-7.65,-3.65,75],
 ['solix4',12,'ulica',.18,1,'yardRight',7.9,-3.41,15]
].map(([dev,count,model,offset,packs,face,x,z,yaw,rotation=0])=>({
 dev,count,cols:Math.min(4,Math.ceil(count/2)),model,offset,packs,
 tilt:MOUNTS.garden.angle,yaw:rotation,spacing:rotation===90?2:1,custom:{face,x,z,yaw},automatic:count>4
}))

// Additional geometry stress only. The garden kit in the current UI is fixed at 20°.
const stress=[[11,10],[12,10],[15,30],[19,10]].map(([i,tilt])=>({...controls[i],tilt}))

function install(row){
 const {g,d,circuit,anchor}=gardenRun({...row,packs:0})
 assert.ok(ready(g.plan)&&supports(g.plan,d))
 assert.equal(placementIssue(g.plan,anchor,d,footprint),'')
 for(const [key,value] of Object.entries(row.custom))assert.equal(anchor[key],value,'initial placement')
 g.custom=anchor
 const offer=quote(g.plan,g.dev,circuit.lengths())
 assert.ok(offer)
 g.receipt=pay({...g,phase:'order',planning:true,offer:{...offer,checked:true}})
 assert.ok(g.receipt)
 Object.assign(g,{phase:'operation',ac:true,checked:true,tracks:[],bends:[],
  built:g.plan.layout.map(({model})=>({model,shade:0})),retrofit:{v:1,history:[]}})
 g.operation=newOperation({...config(g),weather:'clear'})
 if(row.packs){
  const id='pack-'+packSpec(row.dev).id
  g.retrofitCart={id,quantity:row.packs}
  assert.ok(retrofitOrder(g,id))
  const o=g.retrofit.order
  for(let i=0;i<15&&g.retrofit.order;i++)assert.ok(retrofitStep(g,o.phase,o.connected))
  assert.equal(o.phase,'done')
  assert.equal(o.quantity??1,row.packs)
 }
 const saved=JSON.parse(JSON.stringify(g))
 assert.ok(restoreRetrofit(saved))
 assert.deepEqual(saved.receipt,g.receipt)
 assert.deepEqual(saved.cables,g.cables)
 return saved
}

function run(rows){
 let lines=0,pairs=0,tees=0,expansions=0,minDC=Infinity,minAC=Infinity,minFloor=Infinity
 for(const [i,row] of rows.entries()){
  const saved=install(row)
  const r=check(i,{...row,saved})
  assert.ok(r.same)
  assert.deepEqual(r.issues,[],JSON.stringify(row)+' '+r.issues.join(', '))
  const n=r.measurements.length
  lines+=n
  pairs+=n*(n-1)/2
  tees+=r.ys
  if(row.packs)expansions++
  minDC=Math.min(minDC,...r.measurements.map(l=>l.marginMm))
  minAC=Math.min(minAC,r.grid.marginMm)
  minFloor=Math.min(minFloor,r.minGroundMm)
 }
 return {cases:rows.length,expansions,lines,pairs,tees,minDC,minAC,minFloor}
}

const restore=labels()
try{
 const normal=run(controls),extra=run(stress)
 console.log(JSON.stringify({normal,stress:extra}))
 const counts=({cases,expansions,lines,pairs,tees})=>[cases,expansions,lines,pairs,tees]
 assert.deepEqual(counts(normal),[20,11,165,973,36])
 assert.deepEqual(counts(extra),[4,2,57,384,16])
}finally{restore()}
