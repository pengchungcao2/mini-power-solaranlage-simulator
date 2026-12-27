import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {config,defaultPlan,device,mod} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {pay,quote} from '../src/purchase.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {spatialPlan,surveyedRuns,collectorPaths,installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {generate} from '../src/lab-energy.js'
import {shellMetrics,surfaces} from '../src/surfaces.js'
import {installedPose,installedDevice} from '../src/retrofit-layout.js'
import {outletWorld} from '../src/ac-outlet.js'
import {wiring} from '../src/wiring.js'
import {branchEnd} from '../src/pv-branches.js'

const near=(x,y,t=1e-8)=>assert.ok(Math.abs(x-y)<t,x+' versus '+y)
const crossed=[4,3,2,1,1,2,3,4]
const reload=p=>normalize(JSON.parse(JSON.stringify(p)),catalog)
function sample({ports=crossed,dev='solix4',site='flat',legacy=false,pinned=false}={}){
 const plan={...defaultPlan(site),count:ports.length,width:12,depth:8}
 ensure(plan)
 const g={phase:'order',planning:true,plan,dev,ac:true,checked:true,tracks:pinned?[.5]:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:ports}
 if(legacy)g.receipt={}
 const wx=shellMetrics(plan),d=installedDevice(g,device(dev))
 const {anchor,pose}=installedPose(g,surfaces(plan,wx),d)
 const points=plan.layout.map(slot=>panelTerminal(installedPanel(plan,slot,mod(slot.model)),false,site))
 const fresh=()=>wiring(g,wx,points,outletWorld(plan,wx).point,pose,anchor,d)
 const loom=fresh()
 const lengths=loom.lengths()
 g.receipt=null
 g.offer=quote(plan,dev,lengths)
 assert.ok(g.offer)
 g.offer.checked=true
 const receipt=pay(g)
 assert.ok(receipt)
 Object.assign(g,{phase:'operation',planning:false,receipt})
 const p=fromGame(g,config(g),catalog)
 const runs=surveyedRuns(p.spatial,ports.length)
 return {p,g,runs,lengths,loom,fresh}
}

test('crossed 7, 8 and 12 module roofs keep the Y landings apart regardless of request order',()=>{
 for(const site of ['flat','pitch'])for(const ports of [
  [4,3,2,2,3,4,1],crossed,[4,3,2,1,4,3,3,1,4,2,1,2]
 ]){
  const {g,fresh,lengths}=sample({site,ports})
  const a=fresh(),b=fresh(),c=fresh()
  const entries=lengths.junctions.map(j=>j.panels[0])
  assert.equal(entries.length,ports.length===7?3:4)
  const joints=entries.map(i=>a.run(i).trunk.pts[0])
  for(let i=0;i<joints.length;i++)for(let j=0;j<i;j++)
   assert.ok(joints[i].distanceTo(joints[j])>=.18)
  for(const i of [...entries].reverse())assert.deepEqual(a.run(i).trunk.pts,b.run(i).trunk.pts)
  const pinned={...g,tracks:ports.map(v=>v===4?null:.5)}
  const unopposed=c.run(0,pinned).trunk.pts[0]
  assert.ok(unopposed.distanceTo(joints[0])>=.18)
  assert.deepEqual(c.run(0).trunk.pts,a.run(0).trunk.pts)
  assert.deepEqual(a.run(0,pinned).trunk.pts[0],unopposed)
 }
})

test('a short centre drop starts at the panel and reaches the same fixed body as both neighbours',()=>{
 const ports=[1,1,1,2,2,2,3,3,3,4,4,4]
 for(const site of ['flat','pitch']){
  const {loom,g}=sample({site,ports})
  const wx=shellMetrics(g.plan)
  const normal=wx.flat?new Vector3(0,1,0):new Vector3(0,Math.cos(wx.al),Math.sin(wx.al))
  let short=0
  for(const [i] of ports.entries()){
   const route=loom.run(i),{axis}=route.branch
   const end=branchEnd(route.pts,route.branch)
   if(route.pts.length===2)short++
   assert.deepEqual(end.line[0],route.pts[0])
   near(axis.dot(normal),0)
   near(end.tip.clone().sub(route.trunk.pts[0]).dot(axis),.079)
  }
  assert.ok(short>0)
 }
})
test('paid MPPT collectors retain one measured descent per Y after comparison and reload',()=>{
 for(const fixture of [{},{dev:'eco5',ports:[1,2,3,4,1,2,3,4,1,2,3,4],site:'pitch'},
   {dev:'solix',ports:[1,2,3,4,1]},{pinned:true}]){
  const {p,g,runs,lengths,loom}=sample(fixture)
  const before=JSON.stringify(g)
  const q=reload(p)
  assert.deepEqual(q.spatial.wires,p.spatial.wires)
  assert.deepEqual(q.panels.map(x=>x.mppt),g.cables)
  assert.equal(q.strings,4)
  assert.equal(q.voltage,38)
  near(q.metres*q.strings,lengths.pv)
  near(runs.reduce((sum,r)=>sum+r.metres,0),lengths.pv)
  const plan=spatialPlan(q)
  const groups=collectorPaths(plan.wires)
  assert.equal(groups.length,lengths.junctions.length)
  assert.equal(plan.wires.filter(w=>w.kind==='dc'&&!w.junction).length,fixture.pinned?5:4)
  for(const node of lengths.junctions){
   const {trunk,leads}=groups.find(x=>x.trunk.mppt===node.port)
   assert.deepEqual(leads.map(w=>w.index),node.panels)
   const run=runs.find(r=>r.mppt===node.port)
   near(trunk.trunkMetres,node.meters)
   near(run.trunkMetres,node.meters)
   const check=(path,points)=>{
    assert.equal(path.length,points.length)
    path.forEach((v,i)=>near(new Vector3().copy(v).distanceTo(points[i]),0,1e-6))
   }
   check(trunk.points,loom.run(node.panels[0]).trunk.pts)
   for(const w of leads){
    check(w.points,loom.run(w.index).pts)
    assert.deepEqual(w.points.at(-1),trunk.points[0])
    near(run.branches.find(b=>b.index===w.index).metres,lengths.dc[w.index])
   }
  }
  assert.equal(JSON.stringify(g),before)
 }
})

test('native millimetre routes, crossed MPPTs, missing survey fields and manual overrides',()=>{
 const {p,lengths}=sample()
 p.origin='UE5'
 for(const w of p.spatial.wires){
  w.mm=w.points.map(v=>[v.x,v.y,v.z].map(a=>Math.round(a*1000)))
  delete w.points
 }
 delete p.metres
 delete p.strings
 for(const a of p.panels)delete a.mppt
 const q=reload(p)
 assert.equal(collectorPaths(spatialPlan(q).wires).length,4)
 assert.deepEqual(q.panels.map(a=>a.mppt),crossed)
 assert.equal(q.strings,4)
 near(q.metres*4,lengths.pv)
 const changed=reload({...q,metres:4,strings:3,voltage:39})
 assert.equal(changed.strings,3)
 assert.equal(changed.metres,4)
 assert.equal(changed.voltage,39)
 const incomplete=structuredClone(q.spatial)
 delete incomplete.wires[0].trunkMetres
 assert.equal(surveyedRuns(incomplete,8),null)
 const missing=structuredClone(q.spatial)
 missing.wires.pop()
 missing.wires.pop()
 assert.equal(surveyedRuns(missing,8),null)
})

test('collector losses follow individual module currents and the sum on each shared descent',()=>{
 const {p,lengths}=sample()
 p.panels[0].shade=1
 const {series}=generate(p)
 const day=series[165],t=149
 const watts=day.byPanel.map(row=>row[t])
 assert.equal(watts[0],0)
 assert.ok(watts[7]>50)
 const amps=watts.map(n=>n/38)
 const resistance=(p.section===6?3.39:5.09)*2/1000
 const leads=lengths.dc.reduce((total,m,i)=>total+m*amps[i]**2,0)
 const trunks=lengths.junctions.reduce((total,j)=>total+j.meters*j.panels.reduce((s,i)=>s+amps[i],0)**2,0)
 near(day.wire[t],(leads+trunks)*resistance)
 const manual=generate({...p,metres:2}).series[165]
 near(manual.wire[t],4*2*resistance*(manual.gross[t]/4/38)**2)
})

test('legacy bank orders preserve independent measured cables and never infer new Y joints',()=>{
 const {p,runs,lengths}=sample({legacy:true})
 const q=reload(p)
 assert.equal(q.strings,8)
 assert.equal(q.voltage,38)
 near(q.metres*8,lengths.pv)
 assert.equal(runs,null)
 assert.equal(collectorPaths(spatialPlan(q).wires).length,0)
 assert.ok(q.spatial.wires.every(w=>!w.junction&&!w.trunkMetres&&!w.mppt))
})

