// Run from the project root: node tests/geometry/yard30.mjs [report-name]
// This opt-in suite never reads tmp fixtures, uses a browser or filters cases.
// The yard gate covers the original volume, all DC/support and Y/support
// pairs, full DC/AC and DC/appliance runs, the Y seats and accounting.
// The exit status also requires whole-run clearance. No existing pair is
// exempted simply because it already touched before commissioning.
// Case indices are zero-based. Line pairs are one-based in draw order,
// including each shared trunk. Module IDs alone would alias their trunks.
import {mkdirSync,writeFileSync} from 'node:fs'
import {solid,contact} from './mesh-audit.mjs'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,Group,Vector3} from 'three'
import {defaultPlan,isBankMPPT} from '../../src/rules.js'
import {regular,problems} from '../../src/layout.js'
import {installedDevice,installedPose} from '../../src/retrofit-layout.js'
import {packSpec} from '../../src/retrofit-parts.js'
import {surfaces,shellMetrics} from '../../src/surfaces.js'
import {wiring,stringMap} from '../../src/wiring.js'
import {collectorMap} from '../../src/pv-collector.js'
import {drawCable,groundTrace,gardenOverview} from '../../src/cable-visual.js'
import {outletWorld} from '../../src/ac-outlet.js'

const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {equipmentInstance}=await import('../../src/atelier3d.js')
const {createMount}=await import('../../src/mounts.js')
const {pvFrame}=await import('../../src/retrofit-pv-placement.js')
hooks.deregister()

function labels(){
 const gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 const previous=globalThis.document
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 return ()=>{if(previous)globalThis.document=previous;else delete globalThis.document}
}
// Match the installed world pass, including the AC lead and paid rack
// meshes. The solver receives real local transforms, never expected hits.
function gardenRun({count,dev,cols,tilt=20,model='joly',heads=1,yaw=0,loc=0,saved,
 houseType='duplex',depth=6,spacing=1,custom,offset=0,automatic=false,packs=0}){
 if(saved)return installedGarden(saved)
 const p={...defaultPlan('garden'),houseWidth:houseType==='duplex'?13.25:10.1,houseDepth:8,
  houseType,width:9,depth,model,flow:1,tilt,count}
 p.layout=regular(p,cols).map(f=>({...f,yaw:f.yaw+yaw,u:f.u+offset,v:f.v*spacing}))
 assert.equal(problems(p).msg,'')
 // The rig was linked when only the original four inputs were present.
 const history=Array.from({length:heads-1},(_,i)=>({kind:'parallel',tower:i+1,dev,hub:'dock',hosts:p.layout.slice(0,4).map((_,j)=>j%(i+2))}))
 const cables=heads===1&&isBankMPPT(dev)?stringMap(count,dev).map(i=>i+1):p.layout.map((_,i)=>i+1)
 if(packs)history.push({kind:'pack',tower:0,quantity:packs,pack:packSpec(dev).id})
 return installedGarden({plan:p,dev,loc:custom?3:loc,custom,cables,retrofit:{history}},automatic)
}

function installedGarden(g,automatic=false){
 const {plan:p,cables}=g
 const stage=new Group(),ground=[]
 const frames=p.layout.map((_,i)=>pvFrame(p,i,undefined,createMount))
 for(const f of frames){f.b.position.copy(f.place);stage.add(f.b)}
 const pts=frames.map(f=>f.at(.05,-.2,-.032))
 if(automatic)g.cables=collectorMap(p,pts,g.cables)
 const d=installedDevice(g),wx=shellMetrics(p),{pose,anchor}=installedPose(g,surfaces(p,wx),d)
 const overview=gardenOverview(g,pose,true)
 const circuit=wiring(g,wx,pts,outletWorld(p,wx).point,pose,anchor,d)
 const appliance=equipmentInstance(stage,pose,d,g.loc===0),ac={links:[]}
 for(const i of cables.keys())drawCable(stage,circuit.run(i),i,{plan:p,wx,ground,overview})
 drawCable(stage,circuit.run('ac'),'ac',{plan:p,wx,overview:ac})
 const trace=groundTrace(stage,ground)
 return {frames,stage,appliance,ac:ac.links[0],g,circuit,links:overview.links,anchor,d,
  solve:()=>overview.commission(trace,frames,appliance,ac.links[0])}
}

// Measure each of the two independently transported jackets on the actual
// mesh. The longer outside curve can exceed the nominal centre polyline.
function jacketMargin({path,span,cable}){
 const pos=cable.geometry.attributes.position,n=cable.geometry.userData.sections??span.knots.length
 const limit=path.meters-(path.mc4?.035:0)
 assert.ok(Number.isInteger(n)&&n>=span.knots.length)
 const lengths=[],centres=[]
 for(let side=0;side<2;side++){
  let last,length=0
  for(let i=0;i<n;i++){
   const p=new Vector3()
   for(let j=0;j<9;j++)p.add(new Vector3().fromBufferAttribute(pos,(side*n+i)*9+j).applyMatrix4(cable.matrixWorld))
   p.divideScalar(9)
   if(side===0)centres.push(p.clone())
   else centres[i].lerp(p,.5)
   if(last)length+=last.distanceTo(p)
   last=p
  }
  lengths.push(length)
 }
 // A rejected routing proposal can leave the renderer holding a stale
 // mesh. Verify the pair midpoint at every knot, allowing extra sampled
 // rings near the terminals and 1 µm of Float32 position round-off.
 let next=0
 for(const p of centres)if(next<span.knots.length&&p.distanceTo(span.knots[next])<1e-6)next++
 assert.equal(next,span.knots.length,'drawn jacket differs from accepted route')
 assert.ok(centres[0].distanceTo(span.knots[0])<1e-6&&centres.at(-1).distanceTo(span.knots.at(-1))<1e-6,
  'drawn jacket ends differ from accepted sockets')
 return {lengths,limit,marginMm:1000*(limit-Math.max(...lengths))}
}


// Preserve the 30 original cases and their order. A history with parallel
// heads deliberately represents a rig commissioned before panel upgrades.
const base=[
  {count:3,dev:'solix',cols:2,houseType:'family'},
  {count:4,dev:'eco5',cols:2,model:'ulica'},
  {count:3,dev:'hms4',model:'aiko',tilt:10,cols:2},
  {count:2,dev:'solix4',yaw:45,cols:1,depth:8,spacing:2},
  {count:4,dev:'solix',cols:2,yaw:180,loc:2},
  {count:4,dev:'hms4',cols:2,custom:{face:'ground',x:3.85,z:2.2}},
  {count:6,dev:'solix4',cols:3,model:'aiko',tilt:25,heads:2},
  {count:8,dev:'solix4',cols:4,model:'aiko'},
  {count:12,dev:'solix4',cols:4,heads:3,model:'ulica'}
 ]
const grouped=Array.from({length:8},(_,i)=>({count:i+5,cols:i===0||i===1?3:4,dev:"solix4",model:i%2?"ulica":"joly"}))
const extra=[
 {count:1,dev:'hms',cols:1,offset:-2,yaw:90},
 {count:2,dev:'hms',cols:2,offset:1.75,yaw:180},
 {count:4,dev:'solix',cols:2,houseType:'family',custom:{face:'wall',x:-2.3,y:.42,z:0}},
 {count:4,dev:'hms4',cols:2,custom:{face:'ground',x:4.15,z:2.5,yaw:30}},
 {count:4,dev:'hms4',cols:2,houseType:'family',offset:.65,loc:1},
 {count:4,dev:'solix4',cols:2,custom:{face:'ground',x:-3.75,z:6.7,yaw:45}},
 {count:4,dev:'solix4',cols:2,model:'ulica',offset:-1},
 {count:11,dev:'solix',cols:3,heads:3},
 {count:12,dev:'solix4',cols:4,heads:3}
]
const all=[...base,...extra,...grouped.map(row=>({...row,automatic:true})),...grouped.slice(4)]

const yard=new Box3(new Vector3(-10,.04,1.26),new Vector3(10,.25,12))
const mm=v=>v.toArray().map(x=>+(x*1000).toFixed(3))
const diff=(a,b)=>a.filter(id=>!b.includes(id))
const zonePairs=(hits,key)=>hits.filter(h=>h.zones[key]).map(h=>h.pair)

// Diagnostic only. Two distinct cables can have a coincident leg in the
// survey. This neither makes them one physical cable nor exempts the hit.
function overlap(a,b) {
 let length=0
 const dir=new Vector3(),u=new Vector3(),v=new Vector3(),cross=new Vector3()
 for(let i=1;i<a.length;i++){
  const d=dir.subVectors(a[i],a[i-1]).length()
  if(d<1e-8)continue
  dir.divideScalar(d)
  for(let j=1;j<b.length;j++){
   u.subVectors(b[j-1],a[i-1]);v.subVectors(b[j],a[i-1])
   if(cross.crossVectors(u,dir).length()>1e-8||cross.crossVectors(v,dir).length()>1e-8)continue
   const x=u.dot(dir),y=v.dot(dir)
   length+=Math.max(0,Math.min(d,Math.max(x,y))-Math.max(0,Math.min(x,y)))
  }
 }
 return +(length*1000).toFixed(3)
}

function peers(links,wires,cabinet) {
 const hits=[]
 for(let i=0;i<links.length;i++)for(let j=i+1;j<links.length;j++){
  const a=links[i],b=links[j],zones={}
  contact(wires[i],wires[j],(p,x,y)=>{
   const zone=yard.containsPoint(p)?'yard':cabinet.containsPoint(p)?'cabinetBounds':p.z<1.26?'wallSide':'elsewhere'
   const sample=zones[zone]??={}
   const kind=x.jacket&&y.jacket?'jackets':'fittings'
   sample[kind]??=mm(p)
   return false // inspect every intersection, including hits in a second zone
  })
  if(!Object.keys(zones).length)continue
  hits.push({pair:(i+1)+'-'+(j+1),zones,
   sameCollector:(a.path.trunk||a.path)===(b.path.trunk||b.path),
   surveyedOverlapMm:overlap(a.path.pts,b.path.pts),drawnOverlapMm:overlap(a.span.knots,b.span.knots)})
 }
 return hits
}

function inspect(scene) {
 const {links,stage,frames,ac,appliance}=scene
 stage.updateMatrixWorld(true)
 const ys=stage.children.filter(s=>s.userData.branch)
 const stands=frames.map(f=>solid(f.b)),box=solid(appliance),net=solid(ac.cable),joins=ys.map(y=>solid(y))
 const wires=links.map(({cable,span})=>{
  assert.ok(cable.parent===stage&&cable.visible&&cable.material.visible,'missing DC cable')
  const {geometry}=cable,n=geometry.userData.sections??span.knots.length
  assert.ok(geometry.attributes.position.count>=2*9*n&&geometry.index.count>=36*(n-1)*3,'truncated DC jacket')
  assert.ok(geometry.drawRange.start===0&&geometry.drawRange.count>=geometry.index.count,'partial DC cable')
  return solid(cable,36*(n-1))
 })
 const mounts=[],rack=[],acHits=[],plugs=[],yLeads=[]
 const owners=links.filter(q=>q.path.trunk&&q.path.branch.slot===0).map(q=>q.path.trunk)
 assert.equal(owners.length,joins.length,'orphaned Y connector')
 for(const [k,s] of stands.entries())for(const [j,l] of links.entries()){
  if(contact(wires[j],s))mounts.push([l.id+1,k+1])
 }
 for(const [j,l] of links.entries()){
  const wire=wires[j]
  if(contact(wire,box))rack.push(j+1)
  if(contact(wire,net))acHits.push(j+1)
  // Same seated-contact check as tests/device-shelter.mjs. Only the
  // intended tee gets inlet (15 mm) / outlet-pole (4.1 mm) exemptions.
  for(const [k,y] of joins.entries()){
   const owner=owners[k]
   const seated=owner&&(l.path.trunk===owner||l.path===owner)
   const tip=l.path.trunk?l.span.knots.at(-1):l.span.knots[0]
   const poles=l.path.outlet&&[-1,1].map(s=>tip.clone().addScaledVector(l.path.outlet,s*.012))
   contact(wire,y,p=>{
    if(seated&&(poles?poles.some(v=>v.distanceTo(p)<=.0041):p.distanceTo(tip)<=.015))return false
    yLeads.push({pair:(j+1)+'-'+(k+1),module:l.id+1,pointMm:mm(p),tipDistanceMm:1000*p.distanceTo(tip)})
    return true
   })
  }
 }
 for(const [j,y] of joins.entries())for(const [k,s] of stands.entries())if(contact(y,s))plugs.push([j,k])
 const hits=peers(links,wires,box.box)
 return {mounts,rack,acHits,plugs,yLeads,hits,yard:zonePairs(hits,'yard'),
  outside:hits.filter(h=>Object.keys(h.zones).some(z=>z!=='yard')).map(h=>h.pair)}
}

function audit(i,row,validateScene) {
 const scene=gardenRun(row),{links,g,stage,circuit}=scene
 validateScene?.(scene,row)
 const countY=(row.heads??1)>1?0:Math.min(4,Math.max(0,row.count-4))
 const tees=()=>stage.children.filter(s=>s.userData.branch)
 const saved=JSON.stringify(g),bill=circuit.lengths(),survey=JSON.stringify(links.map(l=>l.path))
 const checkCount=()=>{
  assert.equal(links.length,row.count+countY,'missing lead or shared trunk')
  assert.equal(tees().length,countY,'missing Y')
  assert.equal(links.filter(l=>l.path.trunk).length,tees().reduce((s,y)=>s+y.userData.branch,0),'unseated Y')
  assert.equal(scene.frames.length,row.count,'missing stand')
  assert.ok(scene.frames.every(f=>f.b.parent===stage)&&scene.appliance.parent===stage,'detached support')
  assert.ok(scene.ac.cable.parent===stage&&scene.ac.cable.visible,'missing AC')
 }
 checkCount()
 assert.ok(bill.complete&&bill.count===row.count&&Number.isFinite(bill.total),'incomplete survey')
 const orig=links.map(l=>({knots:l.span.knots.map(p=>p.clone()),ties:l.span.ties.length}))
 const pre=inspect(scene)
 const start=performance.now()
 scene.solve()
 const ms=+(performance.now()-start).toFixed(2)
 checkCount()
 const post=inspect(scene)
 const same=saved===JSON.stringify(g)&&JSON.stringify(bill)===JSON.stringify(circuit.lengths())&&
  survey===JSON.stringify(links.map(l=>l.path))
 const issues=[]
 const check=(ok,msg)=>{if(!ok)issues.push(msg)}
 const axis=s=>s.knots[1].clone().sub(s.knots[0]).normalize()
 const measurements=links.map((l,j)=>{
  const s=l.span,k=s.knots,old=orig[j],id=j+1
  for(const n of [0,-2,-1])check(k.at(n).distanceTo(old.knots.at(n))<1e-8,'endpoint '+id+' / '+n)
  check(axis(s).distanceTo(axis(old))<1e-8,'outlet tangent '+id)
  check(s.ties.length===old.ties,'clip count '+id)
  for(const tie of s.ties)check(k.some((p,t)=>t&&
   Math.abs(k[t-1].distanceTo(tie.p)+tie.p.distanceTo(p)-k[t-1].distanceTo(p))<1e-7),'floating clip '+id)
  const length=jacketMargin(l)
  check(length.marginMm>.9,'insufficient length margin '+id)
  return {id,module:l.id+1,kind:l.path.trunk?'branch':l.path.outlet?'trunk':'direct',rerouted:!!s.rerouted,...length}
 })
 const changed=measurements.filter(l=>l.rerouted)
 const min=list=>list.length?Math.floor(Math.min(...list.map(l=>l.marginMm))):null
 const pairDelta=diff(post.yard,pre.yard),outsideDelta=diff(post.outside,pre.outside)
 const yDelta=diff(post.yLeads.map(h=>h.pair),pre.yLeads.map(h=>h.pair))
 check(same,'survey, save or bill changed')
 for(const field of ['yard','mounts','plugs','rack','acHits'])check(!post[field].length,field+' '+JSON.stringify(post[field]))
 check(!outsideDelta.length,'new DC contact outside yard '+outsideDelta)
 check(!post.yLeads.length,'DC/Y contact '+post.yLeads.map(h=>h.pair))
 return {i,row,ms,before:pre.mounts,blocked:post.mounts,original:pre.yard,now:post.yard,pairDelta,
  outsideDelta,yDelta,plugs:post.plugs,margin:min(changed),minAll:min(measurements),changed:changed.length,
  same,shared:links.filter(l=>l.path.trunk).length,ys:countY,measurements,pre,post,issues}
}

const name=process.argv[2]??'latest'
export {audit,labels,inspect,jacketMargin,gardenRun}
if(import.meta.main){
assert.ok(process.argv.length<=3&&/^[a-z0-9_-]+$/i.test(name),'Use one simple report name. No case filtering.')
const out=new URL('../../tmp/R32Geo/',import.meta.url)
mkdirSync(out,{recursive:true})
const results=[],restore=labels(),start=performance.now()
try {
 for(const [i,row] of all.entries()){
  try {
   const r=audit(i,row)
   results.push(r)
   console.log(i,'yard',r.original.length,'->',r.now.length,'outside',r.post.outside.length,
    'Y contact',r.post.yLeads.length,'mm',r.minAll,'solve ms',r.ms,...r.issues)
  } catch(e) {
   results.push({i,row,issues:[e.stack]})
   console.error(i,e.message)
  }
 }
} finally {restore()}
const complete=results.filter(r=>r.post)
const sum=fn=>complete.reduce((s,r)=>s+fn(r),0)
const outside=complete.flatMap(r=>r.post.hits.filter(h=>r.post.outside.includes(h.pair)))
const classified=fn=>outside.filter(fn).length
const outsideDetails={
 wallOnly:classified(h=>h.zones.wallSide&&!h.zones.cabinetBounds),
 cabinetBoundsOnly:classified(h=>h.zones.cabinetBounds&&!h.zones.wallSide),
 wallAndCabinetBounds:classified(h=>h.zones.wallSide&&h.zones.cabinetBounds),
 elsewhere:classified(h=>h.zones.elsewhere),alsoInYard:classified(h=>h.zones.yard),
 sameCollector:classified(h=>h.sameCollector),surveyedCollinear:classified(h=>h.surveyedOverlapMm>0),
 drawnCollinear:classified(h=>h.drawnOverlapMm>0),
 jacketPairs:classified(h=>Object.entries(h.zones).some(([z,s])=>z!=='yard'&&s.jackets))
}
const totals={cases:complete.length,panels:sum(r=>r.row.count),lines:sum(r=>r.measurements.length),
 pairs:sum(r=>r.measurements.length*(r.measurements.length-1)/2),ys:sum(r=>r.ys),shared:sum(r=>r.shared),
 before:sum(r=>r.before.length),blocked:sum(r=>r.blocked.length),plugs:sum(r=>r.plugs.length),
 rack:sum(r=>r.post.rack.length),acHits:sum(r=>r.post.acHits.length),
 original:sum(r=>r.original.length),now:sum(r=>r.now.length),pairDelta:sum(r=>r.pairDelta.length),
 outside:sum(r=>r.post.outside.length),outsideDelta:sum(r=>r.outsideDelta.length),
 allDC:sum(r=>r.post.hits.length),yLeads:sum(r=>r.post.yLeads.length),yDelta:sum(r=>r.yDelta.length),
 minAll:Math.min(...complete.map(r=>r.minAll)),changed:sum(r=>r.changed),same:sum(r=>+r.same),
 failed:results.filter(r=>r.issues.length).map(r=>r.i),elapsedMs:Math.round(performance.now()-start)}
const yardPass=totals.cases===30&&totals.panels===202&&totals.lines===248&&totals.pairs===1266&&totals.ys===46&&
 totals.shared===112&&!totals.failed.length
const wholeRunClear=yardPass&&totals.allDC===0
const summary={ok:wholeRunClear,yardPass,wholeRunClear,totals,outsideDetails}
writeFileSync(new URL(name+'.json',out),JSON.stringify({...summary,results},null,1))
console.log(JSON.stringify(summary))
if(!wholeRunClear)process.exitCode=1
}
