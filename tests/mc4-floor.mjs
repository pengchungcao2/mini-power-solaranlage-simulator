import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group,Vector3} from 'three'
import {solid,contact} from './geometry/mesh-audit.mjs'
import {defaultPlan} from '../src/rules.js'
import {regular} from '../src/layout.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {surfaces,shellMetrics} from '../src/surfaces.js'
import {wiring} from '../src/wiring.js'
import {drawCable,groundTrace,gardenOverview} from '../src/cable-visual.js'
import {outletWorld} from '../src/ac-outlet.js'

const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {equipmentInstance}=await import('../src/atelier3d.js')
const {createMount}=await import('../src/mounts.js')
const {pvFrame}=await import('../src/retrofit-pv-placement.js')
hooks.deregister()

function install({x=4.15,z=2.5,yaw=0,tracks}){
 const plan={...defaultPlan('garden'),houseWidth:13.25,houseDepth:8,houseType:'duplex',
  width:9,depth:6,model:'joly',flow:1,tilt:20,count:4}
 plan.layout=regular(plan,2)
 const g={plan,dev:'hms4',loc:3,custom:{face:'ground',x,z,yaw},cables:[1,2,3,4],tracks,retrofit:{history:[]}}
 const d=installedDevice(g),wx=shellMetrics(plan),{pose,anchor}=installedPose(g,surfaces(plan,wx),d)
 const stage=new Group(),ground=[],overview=gardenOverview(g,pose,true)
 const frames=plan.layout.map((_,i)=>pvFrame(plan,i,undefined,createMount))
 for(const f of frames){f.b.position.copy(f.place);stage.add(f.b)}
 const circuit=wiring(g,wx,frames.map(f=>f.at(.05,-.2,-.032)),outletWorld(plan,wx).point,pose,anchor,d)
 const device=equipmentInstance(stage,pose,d),ac={links:[]}
 for(let i=0;i<4;i++)drawCable(stage,circuit.run(i),i,{plan,wx,ground,overview})
 drawCable(stage,circuit.run('ac'),'ac',{plan,wx,overview:ac})
 const trace=groundTrace(stage,ground)
 return {frames,stage,device,ac:ac.links[0],links:overview.links,
  state:()=>JSON.stringify([g,circuit.lengths(),overview.links.map(l=>l.path)]),
  solve:()=>overview.commission(trace,frames,device,ac.links[0])}
}

// Independently measure both transported pole centre lines on the mesh.
function withinBudget({cable,path}){
 const n=cable.geometry.userData.sections,positions=cable.geometry.attributes.position
 for(const side of [0,1]){
  let length=0,last
  for(let i=0;i<n;i++){
   const p=new Vector3()
   for(let j=0;j<9;j++)p.add(new Vector3().fromBufferAttribute(positions,(side*n+i)*9+j))
   p.divideScalar(9)
   if(last)length+=last.distanceTo(p)
   last=p
  }
  assert.ok(length+.035+.0009<path.meters)
 }
}

test('Ground HMS keeps independent MC4 approaches through rotated feet',t=>{
 const previous=globalThis.document,gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(previous)globalThis.document=previous;else delete globalThis.document})
 // Both sides of the house. The west-facing AC lead crosses the return
 // path at negative rotations. A rotated stand can also straddle a row.
 const rows=[{x:3.85,z:2.2},...[-90,-75,-60,-45,-30,-15,0,15,30,45,60,90].map(yaw=>({yaw})),
  ...[-90,-45,-30,-15,90].map(yaw=>({x:-4.15,yaw})),
  ...[-90,-75,-60,-45].map(yaw=>({x:-3.85,z:2.2,yaw})),
  {x:3.85,z:2.2,yaw:45},{x:3.85,z:2.2,yaw:60},{x:3.9,z:5.25,yaw:180}]
 for(const row of rows){
  const a=install(row),saved=a.state(),before=a.links.map(l=>l.span),grid=a.ac.cable.geometry
  a.solve()
  assert.equal(a.state(),saved)
  assert.equal(a.ac.cable.geometry,grid)
  const fixed=[a.device,a.ac.cable,...a.frames.map(f=>f.b)].map(m=>solid(m))
  const plugs=a.stage.children.filter(m=>m.name.startsWith('MC4')).map(m=>solid(m))
  assert.equal(plugs.length,4)
  const cables=a.links.map(l=>solid(l.cable))
  for(const [i,l] of a.links.entries()){
   const label=JSON.stringify(row)+' PV '+(i+1),k=l.span.knots,old=before[i].knots
   for(const j of [0,-2,-1])assert.deepEqual(k.at(j),old.at(j),label)
   const axis=v=>v[1].clone().sub(v[0]).normalize()
   assert.ok(axis(k).distanceTo(axis(old))<1e-8,label)
   assert.equal(l.span.ties.length,before[i].ties.length,label)
   for(const {p} of l.span.ties)assert.ok(k.some((v,j)=>j&&
    Math.abs(k[j-1].distanceTo(p)+p.distanceTo(v)-k[j-1].distanceTo(v))<1e-8),label)
   withinBudget(l)
   for(const b of [...fixed,...cables.slice(0,i),...plugs.filter((_,j)=>i!==j)])
    assert.equal(contact(cables[i],b),false,label)
  }
 }
 const pinned=install({yaw:30,tracks:[0,0,0,0]}),original=pinned.links.map(l=>l.span)
 pinned.solve()
 for(const [i,l] of pinned.links.entries())assert.equal(l.span,original[i])
 const short=install({yaw:30}),lead=short.links[2],span=lead.span
 lead.path={...lead.path,meters:lead.path.meters-.5}
 short.solve()
 assert.equal(lead.span,span)
})
