import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,Group,Matrix4,PerspectiveCamera,Ray,Triangle,Vector3} from 'three'
import {defaultPlan,device} from '../src/rules.js'
import {ensure,regular,problems} from '../src/layout.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {surfaces,shellMetrics,housing} from '../src/surfaces.js'
import {wiring,stringMap} from '../src/wiring.js'
import {collectorMap} from '../src/pv-collector.js'
import {drawCable,groundTrace,gardenOverview} from '../src/cable-visual.js'
import {manualGardenConflict} from '../src/garden-routing.js'
import {outletWorld,positionOutlet} from '../src/ac-outlet.js'
import {ensureHouseDesign} from '../src/house-design.js'
import {newPanelPlan} from '../src/retrofit-panel.js'

const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {equipmentInstance}=await import('../src/atelier3d.js')
const {createMount}=await import('../src/mounts.js')
const {makeRetrofitScene}=await import('../src/retrofit-scene.js')
const {pvFrame,pvPreview}=await import('../src/retrofit-pv-placement.js')
hooks.deregister()

const plan={...defaultPlan('garden'),width:9,depth:6,flow:1,count:3}
ensure(plan)
const wx=shellMetrics(plan),faces=surfaces(plan,wx),outlet=outletWorld(plan,wx).point
const near=(a,b)=>assert.ok(Math.abs(a-b)<1e-6,`${a} vs ${b}`)
function housingBox(node,size){
 return new Box3().setFromCenterAndSize(node.getWorldPosition(new Vector3()),
  new Vector3(size.width,size.height,size.depth))
}
// A wire has very long triangles. Checking just its vertices misses an
// entire span through the canopy. Include the instanced braces as well.
function anyFace(root,check){
 let hit=false
 const matrix=new Matrix4(),tri=new Triangle()
 root.updateWorldMatrix(true,true)
 root.traverseVisible(mesh=>{
  if(hit||!mesh.isMesh||mesh.isLine2||mesh.geometry.type==='PlaneGeometry')return
  const {index,attributes:{position}}=mesh.geometry
  const morph=mesh.morphTargetInfluences?.[0]
  const vertex=(p,i)=>{
   const k=index?index.getX(i):i
   return (morph?mesh.getVertexPosition(k,p):p.fromBufferAttribute(position,k)).applyMatrix4(matrix)
  }
  for(let n=0;n<(mesh.isInstancedMesh?mesh.count:1);n++){
   if(mesh.isInstancedMesh){mesh.getMatrixAt(n,matrix);matrix.premultiply(mesh.matrixWorld)}
   else matrix.copy(mesh.matrixWorld)
   for(let i=0;i<(index?.count??position.count);i+=3){
    vertex(tri.a,i);vertex(tri.b,i+1);vertex(tri.c,i+2)
    if(check(tri)){hit=true;return}
   }
  }
 })
 return hit
}
const touches=(root,box)=>anyFace(root,tri=>box.intersectsTriangle(tri))
// A bounding box cannot distinguish a real bore from a painted-on ring.
// Check both edge directions on the drawn cable, seal, sheet and cradle.
function meshContact(lead,support,region){
 const volume=new Box3().setFromObject(lead),faces=[]
 if(region)volume.intersect(region)
 anyFace(support,t=>{
  if(volume.intersectsTriangle(t))faces.push({tri:t.clone(),bounds:new Box3().setFromPoints([t.a,t.b,t.c])})
 })
 if(!faces.length)return false
 const ray=new Ray(),hit=new Vector3(),span=new Box3()
 function edge(a,b,t){
  ray.origin.copy(a);ray.direction.subVectors(b,a)
  return !!ray.intersectTriangle(t.a,t.b,t.c,false,hit)&&hit.distanceToSquared(a)<=ray.direction.lengthSq()&&
   (!region||region.containsPoint(hit))
 }
 const cuts=(p,t)=>edge(p.a,p.b,t)||edge(p.b,p.c,t)||edge(p.c,p.a,t)
 return anyFace(lead,t=>{
  span.setFromPoints([t.a,t.b,t.c])
  return faces.some(({tri,bounds})=>bounds.intersectsBox(span)&&(cuts(tri,t)||cuts(t,tri)))
 })
}
function labels(t){
 const gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 const previous=globalThis.document
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(previous)globalThis.document=previous;else delete globalThis.document})
}
test('Covered wall preset seats flush, keeps the surveyed AC length and takes the lead clear of the case and canopy',t=>{
 labels(t)
 for(const dev of ['hms','hms4','hms2000','solix','solix4']){
  const g={plan,dev,loc:0,cables:[1,2,3],acBends:[]}
  const d=installedDevice(g),{pose,anchor}=installedPose(g,faces,d)
  const stage=new Group(),support=new Group()
  stage.add(support)
  const unit=equipmentInstance(stage,pose,d,true,support)
  stage.updateMatrixWorld(true)
  const cover=support.getObjectByName('Wetterschutz')
  const canopy=new Box3().setFromObject(cover,true)
  near(canopy.min.z,anchor.z)
  assert.ok(canopy.max.z>pose.center.z+pose.size.depth/2)
  assert.ok(canopy.max.x-canopy.min.x<pose.size.width+.15)
  const run=state=>wiring(state,wx,[],outlet,pose,anchor,d).run('ac')
  const covered=run(g),uncovered=run({...g,loc:3})
  const length=covered.pts.slice(1).reduce((sum,p,i)=>sum+p.distanceTo(covered.pts[i]),0)
  near(covered.meters,uncovered.meters)
  near(length,covered.meters)
  near(covered.pts[0].distanceTo(pose.ac),0)
  near(covered.pts.at(-1).distanceTo(outlet),0)
  const lead=drawCable(stage,covered,'ac',{plan,wx})
  assert.equal(touches(lead,canopy),false,dev+' / canopy')
  assert.equal(touches(lead,housingBox(unit,pose.size)),false,dev+' / housing')
  const pin={x:1.04,y:1.42,z:0,face:'wall'}
  const manual={...g,acBends:[pin]}
  assert.deepEqual(run(manual).pins,run({...manual,loc:3}).pins)
 }
})

function checkDock(plan,dev,count,extra=false){
 const history=Array.from({length:count-1},(_,i)=>({kind:'parallel',dev,hub:'dock',tower:i+1}))
 if(extra)history.push({kind:'pack',pack:'bp2700',tower:0})
 const wx=shellMetrics(plan),outlet=outletWorld(plan,wx).point
 const g={plan,dev,loc:0,cables:[1,3,2],acBends:[],retrofit:{history}}
 const d=installedDevice(g),{pose,anchor}=installedPose(g,surfaces(plan,wx),d)
 assert.equal(pose.f.id,'wall')
 const stage=new Group(),support=new Group()
 stage.add(support)
 const unit=equipmentInstance(stage,pose,d,true,support)
 stage.updateMatrixWorld(true)
 const run=state=>wiring(state,wx,[],outlet,pose,anchor,d).run('ac')
 const covered=run(g),survey=run({...g,loc:3})
 near(covered.meters,survey.meters)
 near(covered.pts.slice(1).reduce((s,p,i)=>s+p.distanceTo(covered.pts[i]),0),survey.meters)
 near(covered.pts[0].distanceTo(pose.ac),0)
 near(covered.pts.at(-1).distanceTo(outlet),0)
 const lead=drawCable(stage,covered,'ac',{plan,wx})
 assert.equal(meshContact(lead,support),false,'AC jacket against supports')
 for(const node of unit.getObjectByName('Storage · installed').children)
  if(node.name!=='SOLIX · Power Dock')assert.equal(meshContact(lead,node),false,'AC jacket against '+node.name)
 const bore=support.getObjectByName('Kabeldurchführung').getWorldPosition(new Vector3())
 return {bore,pts:covered.pts,original:drawCable(stage,{...survey,rack:null},'ac',{plan,wx}),support}
}

test('Two and three heads feed the original Power Dock AC length through a real bore and clear the shelf',t=>{
 labels(t)
 for(const [dev,extra] of [['solix',false],['solix4',false],['solix',true]])for(const n of [2,3]){
  const {bore,pts,original,support}=checkDock(plan,dev,n,extra)
  assert.ok(pts.some((p,i)=>i&&p.y>bore.y&&pts[i-1].y<bore.y&&
   [p,pts[i-1]].every(q=>Math.hypot(q.x-bore.x,q.z-bore.z)<1e-6)))
  assert.ok(meshContact(original,support),'the uncorrected survey crosses the mount')
 }
})

test('A low or far-side custom outlet keeps the Power Dock lead clear without changing its paid route length',t=>{
 labels(t)
 const p=structuredClone(plan),design=ensureHouseDesign(p)
 for(const [x,height] of [[184,58],[392,85]])for(const count of [2,3]){
  design.outlet=positionOutlet(p,{x,z:design.depth/2,height},0,'wall')
  checkDock(p,'solix',count)
 }
})

function bank(dev,heads,n,{surface='garden',loc=0,pack,grouped=false}={}){
 const p={...defaultPlan(surface),count:n,width:9,depth:6,flow:1}
 ensure(p)
 const hub=dev==='eco5'?'gateway':dev==='eco'?'cable':'dock'
 const history=Array.from({length:heads-1},(_,i)=>({kind:'parallel',tower:i+1,dev,hub,
  hosts:Array.from({length:grouped?n:3},(_,j)=>j%(i+2))}))
 if(pack)history.push({kind:'pack',...pack})
 const cables=grouped?stringMap(n,dev).map(i=>i+1):Array.from({length:n},(_,i)=>i+1)
 return {plan:p,dev,loc:typeof loc==='string'?3:loc,custom:typeof loc==='string'?{face:loc}:null,
  cables,retrofit:{history}}
}

// Use the actual rounded jacket centreline drawn by the installation
// guide. A direct lead ends in a 35 mm plug. A Y has its own moulding.
function drawnMetres(group,route){
 const {instanceStart:a,instanceEnd:b}=group.children.find(n=>n.isLine2).geometry.attributes
 let length=route.mc4?.035:0
 const v=new Vector3(),u=new Vector3()
 for(let i=0;i<a.count;i++)length+=v.fromBufferAttribute(a,i).distanceTo(u.fromBufferAttribute(b,i))
 return length
}
function checkCarrier(g,{flex=false,original=false}={}){
 const p=g.plan,wx=shellMetrics(p),d=installedDevice(g)
 const {pose,anchor}=installedPose(g,surfaces(p,wx),d)
 const stage=new Group(),support=new Group()
 stage.add(support)
 const unit=equipmentInstance(stage,pose,d,g.loc===0,support)
 const points=p.layout.map((s,i)=>pvFrame(p,i).at(.05,-.2,-.032))
 const circuit=wiring(g,wx,points,outletWorld(p,wx).point,pose,anchor,d)
 const hub=d.rig?.hub
 stage.updateMatrixWorld(true)
 const controller=hub&&new Box3().setFromObject(unit.getObjectByName(hub.name),true).expandByScalar(-.005)
 const inverse=pose.q.clone().invert()
 // Exclude the mated socket tips, but reject a cable cutting through
 // any cabinet, including the first one next to a door.
 const bodies=(d.rig?.towers??[{size:pose.size,at:new Vector3(0,-pose.size.height/2,0)}]).map(t=>{
  const {width,height,depth}=t.size
  return new Box3().setFromCenterAndSize(t.at.clone().add(new Vector3(0,height/2,0)),
   new Vector3(width-.010,height-.002,depth-.010))
 })
 const label=[g.dev,bodies.length,p.id,anchor.face].join(' / ')
 assert.ok(support.children.some(n=>n.isGroup&&n.name!=='Wetterschutz'&&n.children.length),label+' missing carrier')
 unit.traverse(n=>{
  if(n.name==='Parallel · AC')assert.equal(meshContact(n,support),false,label+' / local AC')
 })
 for(const i of ['ac',...g.cables.keys()]){
  const rt=circuit.run(i),title=label+' / '+(i==='ac'?'AC':'PV '+(i+1))
  assert.ok(rt.available,title)
  const lead=new Group(),pts=rt.pts.map(p=>p.clone())
  const moving=flex&&i!=='ac'
  const cable=drawCable(lead,rt,i,{plan:p,wx,style:'focus',loose:moving})
  const drawn=drawnMetres(lead,rt)
  assert.ok(drawn<=rt.meters+.001,title+' / measured '+rt.meters+' m, drawn '+drawn+' m')
  assert.deepEqual(rt.pts,pts,title+' / changed survey')
  if(original&&i===0){
   const former=new Group()
   drawCable(former,{...rt,rack:null},i,{plan:p,wx})
   assert.ok(meshContact(former,support),title+' / old diagonal enters the first rail')
  }
  for(const gap of moving?[1,.5,0]:[0]){
   if(moving){cable.morphTargetInfluences[0]=gap;cable.setBranchGap?.(gap)}
   assert.equal(meshContact(lead,support),false,title+' / frame at '+gap)
   if(i!=='ac'&&controller)assert.equal(touches(lead,controller),false,title+' / controller at '+gap)
   assert.equal(anyFace(cable,t=>{
    for(const v of [t.a,t.b,t.c])v.sub(pose.center).applyQuaternion(inverse)
    return bodies.some(b=>b.intersectsTriangle(t))
   }),false,title+' / cabinet at '+gap)
  }
 }
}

test('Garden handover keeps the original 1/3/2 sockets and all eight new wired paths off the slotted rack',t=>{
 labels(t)
 for(const n of [1,2,3]){
  const g=bank('solix',n,3)
  g.cables=[1,3,2]
  checkCarrier(g,{original:n>1})
  if(n<3)continue
  const draft=newPanelPlan(g,'garden',8)
  g.plan.layout.push(...draft.slots)
  g.plan.count+=8
  g.cables.push(4,5,6,7,8,9,10,11)
  checkCarrier(g,{flex:true,original:true})
 }
})

test('Only the distant garden handover laces nearby leads, preserving all 11 paid paths and plugs',t=>{
 labels(t)
 const g=bank('solix',3,3),p=g.plan
 g.cables=[1,3,2]
 p.layout.push(...newPanelPlan(g,'garden',8).slots)
 p.count+=8
 g.cables.push(4,5,6,7,8,9,10,11)
 const saved=structuredClone(g),d=installedDevice(g)
 const {pose,anchor}=installedPose(g,faces,d)
 const overview=gardenOverview(g,pose),ground=[],stage=new Group(),support=new Group()
 equipmentInstance(stage,pose,d,true,support)
 const pts=p.layout.map((s,i)=>pvFrame(p,i).at(.05,-.2,-.032))
 const circuit=wiring(g,wx,pts,outlet,pose,anchor,d)
 for(const i of g.cables.keys())drawCable(stage,circuit.run(i),i,{plan:p,wx,ground,overview})
 const floor=groundTrace(stage,ground),frames=p.layout.map((s,i)=>pvFrame(p,i))
 const before=overview.links.map(l=>l.span),tight=overview.links[5],paid=tight.path
 tight.path={...paid,meters:paid.meters-.035}
 overview.commission(floor,frames)
 assert.ok(overview.links.every((l,i)=>l.span===before[i]))
 tight.path=paid
 overview.commission(floor,frames)
 const original=overview.links.map(l=>l.cable.geometry)
 const trace=overview.trace.geometry,children=stage.children.length
 const done={site:'garden',slots:[],completed:true}
 const camera=new PerspectiveCamera(41,1440/900,.038,240)
 const view=pvPreview(new Group(),p,done).update(done,0,[.025,.09,.975,.867],camera,900)
 const length=span=>span.knots.reduce((sum,v,i,a)=>i?sum+v.distanceTo(a[i-1]):sum,0)
 const bridged=overview.links.filter(l=>l.span.raised)
 assert.deepEqual(bridged.map(l=>l.id+1),[4,6])
 const open=new Box3(new Vector3(-5,0,1.25),new Vector3(5,.13,view.frontZ-.08))
 const clear=()=>{
  for(const l of bridged)for(const other of overview.links)if(l!==other)assert.equal(
   meshContact(l.cable,other.cable,open),false,'PV '+(l.id+1)+' vs '+(other.id+1))
 }
 for(const l of bridged){
  const prev=before[l.id]
  assert.equal(l.span.ties.length,prev.ties.length)
  for(const i of [0,1,-2,-1])assert.deepEqual(l.span.knots.at(i),prev.knots.at(i))
  assert.ok(length(l.span)+(l.path.mc4?.035:0)<=l.path.meters-.020)
  assert.ok([...l.span.raised].every(v=>v.y<=.107))
  assert.equal(meshContact(l.cable,support),false)
 }
 clear()
 camera.position.copy(view.eye)
 const lanes=overview.update(camera,900,view.frontZ)
 clear()
 assert.notEqual(overview.trace.geometry,trace)
 assert.equal(stage.children.length,children)
 assert.deepEqual(overview.links.filter(l=>lanes.has(l)).map(l=>l.id+1),[1,2,3,5,7,9,10])
 for(const link of overview.links){
  if(!lanes.has(link)){assert.equal(link.cable.geometry,original[link.id]);continue}
  const span=lanes.get(link),title='PV '+(link.id+1)
  assert.ok(length(span)+(link.path.mc4?.035:0)<=link.path.meters-.001,title)
  for(const i of [0,1,-2,-1])assert.deepEqual(span.knots.at(i),link.span.knots.at(i),title)
  assert.equal(meshContact(link.cable,support),false,title)
  const geo=link.cable.geometry
  geo.computeBoundingBox()
  assert.ok(geo.boundingBox.min.y>.044,title)
  // The centre fan already crosses two individual cables nearer the
  // wall. Only its unobstructed section beyond those crossings moves.
  const region=new Box3(new Vector3(-5,0,[2,5].includes(link.id+1)?2.00:1.30),
    new Vector3(5,.12,view.frontZ-.08))
  const outside=({knots})=>knots.filter(v=>v.z<region.min.z-.04||v.z>region.max.z+.02)
  assert.deepEqual(outside(span),outside(link.span),title)
  for(const other of overview.links)if(other!==link)assert.equal(
   meshContact(link.cable,other.cable,region),false,title+' vs '+(other.id+1))
 }
 assert.equal([...lanes.values()].flatMap(s=>s.ties).filter(t=>t.bundle).length,6)
 const assertRestored=()=>{
  assert.equal(overview.trace.geometry,trace)
  for(const l of overview.links)assert.equal(l.cable.geometry,original[l.id])
 }
 camera.position.y=1
 overview.update(camera,900,view.frontZ)
 assertRestored()
 camera.position.copy(view.eye)
 overview.update(camera,900,view.frontZ)
 overview.restore()
 assertRestored()
 assert.deepEqual(g,saved)
 assert.equal(gardenOverview({...g,tracks:[0]},pose),undefined)
 assert.equal(gardenOverview({...g,bends:[[{x:2,z:2}]]},pose),undefined)
 assert.equal(gardenOverview({...g,plan:{...p,scenery:[{kind:'tree',x:0,z:2}]}},pose),undefined)
 // No part of a proposed group may be moved if one lead is too short.
 for(const l of overview.links)l.path={...l.path,meters:length(l.span)+(l.path.mc4?.035:0)}
 overview.update(camera,900,view.frontZ)
 assertRestored()
})

test('Side-fed duplex row separates the leads at the stairs, sockets and central module crossing',t=>{
 labels(t)
 const g=bank('solix',3,3),p=g.plan
 g.cables=[1,3,2]
 p.houseType='duplex'
 p.layout.push(...newPanelPlan(g,'garden',8).slots)
 p.count+=8
 g.cables.push(4,5,6,7,8,9,10,11)
 const saved=structuredClone(g),d=installedDevice(g),wx=shellMetrics(p)
 const {pose,anchor}=installedPose(g,surfaces(p,wx),d)
 const overview=gardenOverview(g,pose),ground=[],stage=new Group(),support=new Group()
 equipmentInstance(stage,pose,d,true,support)
 const frames=p.layout.map((s,i)=>pvFrame(p,i)),pts=frames.map(f=>f.at(.05,-.2,-.032))
 const circuit=wiring(g,wx,pts,outletWorld(p,wx).point,pose,anchor,d)
 for(const i of g.cables.keys())drawCable(stage,circuit.run(i),i,{plan:p,wx,ground,overview})
 const before=overview.links.map(l=>l.span)
 overview.commission(groundTrace(stage,ground),frames)
 const steps=[0,1,2].map(i=>new Box3(new Vector3(-1.0225,0,.0505+i*.318),new Vector3(1.0225,.2365-i*.06,.4995+i*.318)))
 for(const l of overview.links){
  const {id,span,cable,path}=l
  assert.equal(span.ties.length,before[id].ties.length)
  for(const k of [0,1,-2,-1])assert.deepEqual(span.knots.at(k),before[id].knots.at(k))
  const length=span.knots.reduce((sum,v,i,a)=>i?sum+v.distanceTo(a[i-1]):sum,0)
  assert.ok(length+(path.mc4?.035:0)<=path.meters-.020)
  assert.ok(!steps.some(b=>touches(cable,b)))
  assert.equal(meshContact(cable,support),false)
 }
 for(const [a,b] of [[1,7],[1,10],[4,7],[4,10],[7,10],[1,4],[2,5],[2,8],[2,11],[5,8],[5,11],[8,11],[3,6],[3,9],[6,9],[6,7]])
  assert.equal(meshContact(overview.links[a-1].cable,overview.links[b-1].cable),false,'PV '+a+' vs '+b)
 // Check the installed feet, including the blades, bolts and ballast.
 for(const [i,f] of frames.entries()){
  const {b,place}=pvFrame(p,i,undefined,createMount)
  b.position.copy(place)
  const area=new Box3().setFromCenterAndSize(f.center.clone().setY(.1),new Vector3(f.w,.2,f.h))
  for(const l of overview.links)if(touches(l.cable,area))
   assert.equal(meshContact(l.cable,b,area),false,'PV '+(l.id+1)+' vs stand '+(i+1))
 }
 assert.deepEqual(g,saved)
})

// Match the installed world pass, including the AC lead and paid rack
// meshes. The solver receives real local transforms, never expected hits.
function gardenRun({count,dev,cols,tilt=20,model='joly',heads=1,yaw=0,loc=0,
 houseType='duplex',depth=6,spacing=1,custom,tracks,bends,offset=0,automatic=false}){
 const p={...defaultPlan('garden'),houseWidth:houseType==='duplex'?13.25:10.1,houseDepth:8,
  houseType,width:9,depth,model,flow:1,tilt,count}
 p.layout=regular(p,cols).map(f=>({...f,yaw:f.yaw+yaw,u:f.u+offset,v:f.v*spacing}))
 assert.equal(problems(p).msg,'')
 // The rig was linked when only the original four inputs were present.
 const history=Array.from({length:heads-1},(_,i)=>({kind:'parallel',tower:i+1,dev,hub:'dock',hosts:p.layout.slice(0,4).map((_,j)=>j%(i+2))}))
 const cables=heads===1&&!dev.startsWith('hms')?stringMap(count,dev).map(i=>i+1):p.layout.map((_,i)=>i+1)
 const g={plan:p,dev,loc:custom?3:loc,custom,cables,tracks,bends,retrofit:{history}}
 const d=installedDevice(g),wx=shellMetrics(p),{pose,anchor}=installedPose(g,surfaces(p,wx),d)
 const stage=new Group(),ground=[],overview=gardenOverview(g,pose,true)
 const frames=p.layout.map((_,i)=>pvFrame(p,i,undefined,createMount))
 for(const f of frames){f.b.position.copy(f.place);stage.add(f.b)}
 const pts=frames.map(f=>f.at(.05,-.2,-.032))
 if(automatic)g.cables=collectorMap(p,pts,g.cables)
 const circuit=wiring(g,wx,pts,outletWorld(p,wx).point,pose,anchor,d)
 const appliance=equipmentInstance(stage,pose,d,g.loc===0),ac={links:[]}
 for(const i of cables.keys())drawCable(stage,circuit.run(i),i,{plan:p,wx,ground,overview})
 drawCable(stage,circuit.run('ac'),'ac',{plan:p,wx,overview:ac})
 const trace=groundTrace(stage,ground)
 function contacts(){
  const pairs=[]
  for(const [i,f] of frames.entries()){
   const b=new Box3().setFromObject(f.b,true)
   for(const l of overview.links)if(touches(l.cable,b)&&meshContact(l.cable,f.b,b))pairs.push([l.id+1,i+1])
  }
  return pairs
 }
 return {g,circuit,links:overview.links,contacts,frames,stage,appliance,ac:ac.links[0],
  solve:()=>overview.commission(trace,frames,appliance,ac.links[0])}
}

// Measure each of the two independently transported jackets on the actual
// mesh. The longer outside curve can exceed the nominal centre polyline.
function jacketMargin({path,span,cable}){
 const pos=cable.geometry.attributes.position,n=cable.geometry.userData.sections??span.knots.length
 const limit=path.meters-(path.mc4?.035:0)
 assert.ok(Number.isInteger(n)&&n>=span.knots.length)
 let longest=0
 for(let side=0;side<2;side++){
  let last,length=0
  for(let i=0;i<n;i++){
   const p=new Vector3()
   for(let j=0;j<9;j++)p.add(new Vector3().fromBufferAttribute(pos,(side*n+i)*9+j))
   p.divideScalar(9)
   if(last)length+=last.distanceTo(p)
   last=p
  }
  longest=Math.max(longest,length)
 }
 return limit-longest
}

test('Installed garden routes use measured feet and ballast on custom plots, including Y branches and shared home runs',t=>{
 labels(t)
 for(const row of [
  {count:3,dev:'solix',cols:2,houseType:'family'},
  {count:4,dev:'eco5',cols:2,model:'ulica'},
  {count:3,dev:'hms4',model:'aiko',tilt:10,cols:2},
  {count:2,dev:'solix4',yaw:45,cols:1,depth:8,spacing:2},
  {count:4,dev:'solix',cols:2,yaw:180,loc:2},
  {count:4,dev:'hms4',cols:2,custom:{face:'ground',x:3.85,z:2.2}},
  {count:4,dev:'hms4',cols:2,custom:{face:'ground',x:4.15,z:2.5,yaw:30}},
  {count:6,dev:'solix4',cols:3,model:'aiko',tilt:25,heads:2},
  {count:8,dev:'solix4',cols:4,model:'aiko'},
  // Keep the player's sequential input assignment here. The resulting
  // diagonal branches have to cross several neighbouring stands.
  ...[9,10,11,12].map(count=>({count,dev:'solix4',cols:4,model:count%2?'joly':'ulica'})),
  {count:12,dev:'solix4',cols:4,heads:3,model:'ulica'}
 ]){
  const {g,circuit,links,contacts,solve}=gardenRun(row),label=JSON.stringify(row)
  const before=links.map(l=>l.span),survey=JSON.stringify(links.map(l=>l.path)),bill=circuit.lengths()
  const save=structuredClone(g)
  if(row.count===8){assert.equal(bill.junctions.length,4);assert.equal(links.length,12)}
  if(row.count===3&&row.dev==='solix')assert.ok(contacts().length>0,label)
  solve()
  assert.deepEqual(contacts(),[],label)
  assert.ok(links.some(l=>l.span.rerouted),label)
  for(const [i,link] of links.entries()){
   if(!link.span.rerouted)continue
   const old=before[i],next=link.span
   assert.equal(next.ties.length,old.ties.length,label)
   for(const j of [0,-2,-1])assert.deepEqual(next.knots.at(j),old.knots.at(j),label)
   const axis=s=>s.knots[1].clone().sub(s.knots[0]).normalize()
   assert.ok(axis(old).distanceTo(axis(next))<1e-8,label)
   assert.ok(jacketMargin(link)>.0009,label)
  }
  assert.equal(JSON.stringify(links.map(l=>l.path)),survey)
  assert.deepEqual(g,save)
  assert.deepEqual(circuit.lengths(),bill)
 }
})

test('Paired, triple and cross-row collectors keep both jackets inside the survey and away from the backs of the Y plugs',t=>{
 labels(t)
 for(const [count,model,automatic,extra] of [
  [8,'ulica',true],[12,'ulica',true],[11,'joly',false],[12,'ulica',false],
  [11,'joly',false,{offset:.12}],[12,'ulica',false,{tilt:19}]
 ]){
  const {links,contacts,stage,frames,solve}=gardenRun({count,dev:'solix4',cols:4,model,automatic,...extra})
  const joins=stage.children.filter(s=>s.userData.branch)
  assert.equal(joins.length,4)
  assert.equal(links.length,count+4)
  solve()
  assert.deepEqual(contacts(),[])
  for(const l of links)assert.ok(jacketMargin(l)>.0009,'length '+(l.id+1))
  for(const plug of joins){
   const box=new Box3().setFromObject(plug,true)
   for(const f of frames)assert.equal(meshContact(plug,f.b),false)
   for(const link of links){
    // Paired inlets: 8.5 mm either side of centre, plus a 6 mm
    // sleeve. On the trunk check the two 3.95 mm jacket ends
    // separately, as their centre spacing is 24 mm.
    const tip=link.path.trunk?link.span.knots.at(-1):link.span.knots[0]
    const poles=link.path.outlet&&[-1,1].map(s=>tip.clone().addScaledVector(link.path.outlet,s*.012))
    const outside={min:box.min,max:box.max,containsPoint:v=>box.containsPoint(v)&&
     (poles?poles.every(p=>v.distanceTo(p)>.0041):v.distanceTo(tip)>.015)}
    assert.equal(meshContact(link.cable,plug,outside),false,'plug '+(link.id+1))
   }
  }
 }
})

test('Installed garden keeps explicit tracks and pins, and keeps the original curve if it cannot afford an obstacle',t=>{
 labels(t)
 const row={count:3,dev:'solix',cols:2}
 const a=gardenRun({...row,tracks:[0],bends:[[],[{face:'ground',x:1.75,y:.066,z:1.85}]]})
 const original=a.links.map(l=>l.span)
 a.solve()
 assert.equal(a.links[0].span,original[0])
 assert.equal(a.links[1].span,original[1])
 assert.ok(a.links[2].span.rerouted)
 const b=gardenRun(row),short=b.links[2],before=short.span
 short.path={...short.path,meters:short.path.meters-.09}
 b.solve()
 assert.equal(short.span,before)
})

test('A manual track or ground pin keeps its entire rounded corner as adjacent straight runs pass the ballast',t=>{
 labels(t)
 for(const [id,row] of [
  [1,{count:4,dev:'eco5',cols:2,model:'ulica',tracks:[null,0]}],
  [2,{count:3,dev:'hms4',cols:2,model:'aiko',tilt:10,bends:[[],[],[{face:'ground',x:1.75,y:.066,z:1.85}]]}]
 ]){
  const {g,circuit,links,frames,ac,appliance,contacts,solve}=gardenRun(row)
  const fixed=links[id],turn=fixed.path.pts[2],before=links.map(l=>l.span)
  const keep=fixed.span.knots.filter(v=>v.distanceTo(turn)<=.07401)
  const bill=circuit.lengths(),save=structuredClone(g),survey=JSON.stringify(links.map(l=>l.path))
  assert.equal(keep.length,7)
  assert.ok(contacts().some(([i])=>i===id+1))
  solve()
  assert.deepEqual(contacts(),[])
  assert.equal(manualGardenConflict(g,links,frames,ac),undefined)
  const start=fixed.span.knots.indexOf(keep[0])
  assert.ok(start>=0&&keep.every((p,i)=>fixed.span.knots[start+i]===p))
  for(const [i,l] of links.entries()){
   for(const j of [0,-2,-1])assert.deepEqual(l.span.knots.at(j),before[i].knots.at(j))
   assert.equal(l.span.ties.length,before[i].ties.length)
   assert.ok(jacketMargin(l)>.0009)
   assert.equal(meshContact(l.cable,appliance),false)
   assert.equal(meshContact(l.cable,ac.cable),false)
   for(const other of links.slice(i+1))assert.equal(meshContact(l.cable,other.cable),false)
  }
  assert.equal(JSON.stringify(links.map(l=>l.path)),survey)
  assert.deepEqual(g,save)
  assert.deepEqual(circuit.lengths(),bill)
 }
})

test('A manual pin inside the ballast stays fixed and triggers a warning for the actual contact',t=>{
 labels(t)
 const pin={face:'ground',x:.18,y:.066,z:4.36}
 const {g,circuit,links,frames,ac,contacts,solve}=gardenRun({count:4,dev:'eco5',cols:2,model:'ulica',bends:[[],[pin]]})
 const original=structuredClone(g),bill=circuit.lengths(),fixed=links[1],turn=fixed.path.pins[0]
 const keep=fixed.span.knots.filter(v=>v.distanceTo(turn)<=.07401)
 solve()
 assert.deepEqual(contacts(),[[2,2]])
 assert.ok(keep.length>0&&keep.every(p=>fixed.span.knots.includes(p)))
 assert.match(manualGardenConflict(g,links,frames,ac),/^DC 2 berührt das Gestell/)
 assert.equal(manualGardenConflict({...g,bends:[]},links,frames,ac),undefined)
 assert.deepEqual(g,original)
 assert.deepEqual(circuit.lengths(),bill)
})

test('Garden landings separate the two jackets before the stairs and keep their clips on the displaced spans',t=>{
 labels(t)
 const area=new Box3(new Vector3(-10,.04,1.26),new Vector3(10,.25,12))
 // Pairs are one-based in drawing order, including shared Y trunks.
 for(const {pairs,...row} of [
   {count:3,dev:'solix',cols:2,houseType:'family',pairs:[[1,3]]},
   {count:2,dev:'solix4',cols:1,yaw:45,depth:8,spacing:2,pairs:[[1,2]]},
   {count:12,dev:'solix4',cols:4,heads:3,model:'ulica',pairs:[[4,8],[4,11]]},
   {count:11,dev:'solix',cols:3,heads:3,pairs:[[7,10]]},
   {count:12,dev:'solix4',cols:4,heads:3,pairs:[[3,7]]},
   {count:9,dev:'solix4',cols:4,pairs:[[9,12]]}
 ]){
  const {links,solve,contacts}=gardenRun(row)
  const touch=([a,b])=>meshContact(links[a-1].cable,links[b-1].cable,area)
  assert.ok(pairs.every(touch),JSON.stringify(row))
  solve()
  assert.deepEqual(pairs.filter(touch),[],JSON.stringify(row))
  assert.deepEqual(contacts(),[])
  for(const l of links){
   assert.ok(jacketMargin(l)>.0009)
   const k=l.span.knots
   for(const tie of l.span.ties)assert.ok(k.some((p,i)=>i&&
    Math.abs(k[i-1].distanceTo(tie.p)+tie.p.distanceTo(p)-k[i-1].distanceTo(p))<1e-8))
  }
 }
})

test('Parallel wall returns pass above the three front steps and beside the other towers',t=>{
 labels(t)
 // Limestone and gravel volumes in art.house(), including the nosings.
 const stair=[]
 for(let i=0;i<3;i++){
  stair.push(new Box3().setFromCenterAndSize(new Vector3(0,.094-i*.023,.268+i*.318),new Vector3(2.01,.196-i*.072,.446)),
   new Box3().setFromCenterAndSize(new Vector3(0,.213-i*.06,.275+i*.318),new Vector3(2.045,.047,.449)))
 }
 for(const row of [
  {count:6,dev:'solix4',cols:3,model:'aiko',tilt:25,heads:2},
  {count:12,dev:'solix4',cols:4,heads:3,model:'ulica'},
  {count:11,dev:'solix',cols:3,heads:3},
  {count:12,dev:'solix4',cols:4,heads:3}
 ]){
  const {links,solve,appliance,ac}=gardenRun(row)
  solve()
  for(const [i,l] of links.entries()){
   const label=row.dev+' / '+row.count+' / '+i
   assert.equal(stair.some(b=>touches(l.cable,b)),false,label)
   assert.equal(meshContact(l.cable,appliance),false,label)
   assert.equal(meshContact(l.cable,ac.cable),false,label)
   for(const q of links.slice(i+1))assert.equal(meshContact(l.cable,q.cable),false,label+' / '+q.id)
  }
 }
})

test('Opposite-side floor entries and wall returns clear each other from the array to the grip',t=>{
 labels(t)
 for(const row of [
  {count:4,dev:'solix4',cols:2,custom:{face:'ground',x:-3.75,z:6.7,yaw:45}},
  // At 53 degrees the array-side foot lies before the last straight.
  // The shorter cabinet needs a shallower turn into its lowest socket.
  {count:4,dev:'solix4',cols:2,custom:{face:'ground',x:-3.75,z:6.7,yaw:53}},
  {count:4,dev:'solix',cols:2,custom:{face:'ground',x:-3.75,z:6.7,yaw:45}},
  // Oblique rear entry with little spare length and two AC crossings.
  {count:4,dev:'solix4',cols:2,custom:{face:'ground',x:-3.75,z:6.7,yaw:60}},
  {count:4,dev:'solix',cols:2,custom:{face:'ground',x:3.9,z:5.25,yaw:180}},
  // The AC run cuts across all four arrivals under the equipment.
  {count:4,dev:'solix4',cols:2,custom:{face:'ground',x:3.8,z:2.35,yaw:270}},
  {count:4,dev:'solix',cols:2,yaw:180,loc:2},
  {count:8,dev:'solix4',cols:4,model:'aiko'},
  {count:4,dev:'solix',cols:2,houseType:'family',custom:{face:'wall',x:-2.3,y:.42,z:0}}
 ]){
  const {links,appliance,ac,contacts,solve,circuit,g}=gardenRun(row)
  const save=structuredClone(g),bill=circuit.lengths(),old=links.map(l=>l.span)
  const runs=links.filter(l=>l.path.rack)
  assert.equal(runs.length,4)
  const pairs=runs.flatMap((l,i)=>runs.slice(i+1).map(q=>[l,q]))
  const clashes=()=>pairs.filter(([l,q])=>meshContact(l.cable,q.cable)).length
  assert.equal(clashes(),6)
  solve()
  assert.equal(clashes(),0)
  assert.deepEqual(contacts(),[])
  assert.deepEqual(g,save)
  assert.deepEqual(circuit.lengths(),bill)
  for(const l of runs){
   assert.equal(meshContact(l.cable,appliance),false)
   assert.equal(meshContact(l.cable,ac.cable),false)
   assert.ok(jacketMargin(l)>.0009)
   const before=old[links.indexOf(l)],k=l.span.knots
   for(const i of [0,-2,-1])assert.deepEqual(k.at(i),before.knots.at(i))
   const axis=v=>v[1].clone().sub(v[0]).normalize()
   assert.ok(axis(k).distanceTo(axis(before.knots))<1e-8)
   assert.equal(l.span.ties.length,before.ties.length)
   for(const tie of l.span.ties)assert.ok(k.some((p,i)=>i&&
    Math.abs(k[i-1].distanceTo(tie.p)+tie.p.distanceTo(p)-k[i-1].distanceTo(p))<1e-8))
  }
 }
})

test('Front wall drops keep the upper HMS and rear battery leads off the neighbouring plugs and AC lead',t=>{
 labels(t)
 for(const row of [
  {count:4,dev:'eco5',cols:2,model:'ulica'},
  {count:3,dev:'hms4',model:'aiko',tilt:10,cols:2},
  {count:4,dev:'hms4',cols:2,houseType:'family',offset:.65,loc:1}
 ]){
  const {links,appliance,ac,solve}=gardenRun(row)
  const original=links.map(l=>l.span.knots)
  solve()
  for(const [i,l] of links.entries()){
   for(const k of [0,-2,-1])assert.deepEqual(l.span.knots.at(k),original[i].at(k))
   assert.ok(jacketMargin(l)>.0009)
   assert.equal(meshContact(l.cable,appliance),false)
   assert.equal(meshContact(l.cable,ac.cable),false)
   for(const other of links.slice(i+1))assert.equal(meshContact(l.cable,other.cable),false,
    row.dev+' '+(l.id+1)+' vs '+(other.id+1))
  }
 }
})

test('Each incoming PV lead clears the roof gland, runner, foot, controller and adjacent cabinets',t=>{
 labels(t)
 for(const [dev,heads,n,config,flex] of [
  ['solix4',1,4,{pack:{tower:0,pack:'bp5000'}}],
  ['solix',1,4,{pack:{tower:0,pack:'bp2700',quantity:2}}],
  ['solix',3,12,{pack:{tower:2,pack:'bp2700'}}],
  ['solix4',2,12,{grouped:true},true],
  ['solix',3,3,{surface:'pitch'}],
  ['eco5',3,3,{surface:'pitch'}],
  ['eco5',2,8,{pack:{tower:1,pack:'stream5000'}}],
  ['eco',2,8,{loc:2}],
  ['solix',3,12,{loc:2}],
  ['eco5',2,8,{loc:2}],
  ['eco5',1,4,{loc:'floor0'}],
  ['solix4',3,3,{loc:'back'}],
  ['solix',1,4,{surface:'wall'}]
 ])checkCarrier(bank(dev,heads,n,config),{flex})
})

test('The swap passes under the same fixed cover during extraction and lifting',t=>{
 labels(t)
 const order={phase:'unpack',kind:'swap',from:'hms4',dev:'solix',loc:0,kg:33,connections:3,connected:0}
 const g={plan,dev:'hms4',loc:0,cables:[1,2,3],retrofit:{order,history:[]}}
 const stage=new Group(),rig=makeRetrofitScene(stage,g,{wx,outlet})
 rig.update(g)
 const covers=[]
 stage.traverse(node=>{if(node.name==='Wetterschutz')covers.push(node)})
 assert.equal(covers.length,2)
 for(const [phase,key,cover,id] of [['remove','Altgerät',covers[0],'hms4'],['place','Neugerät',covers[1],'solix']]){
  const unit=stage.getObjectByName(key)
  for(let i=0;i<=40;i++){
   Object.assign(order,{phase,progress:i/40})
   rig.update(g)
   assert.ok(cover.parent.visible)
   if(unit.visible)assert.equal(touches(cover,housingBox(unit,housing(device(id)))),false,phase+' / '+i)
  }
 }
 rig.dispose()
})

test('Old and new swap looms clear the visible support through isolation, plug travel and test',t=>{
 labels(t)
 for(const [from,dev,n,extra] of [['hms','solix',1],['hms4','solix4',4,'bp5000'],['hms4','eco5',3]]){
  const g=bank(from,1,n)
  const o=g.retrofit.order={phase:'unpack',kind:'swap',from,dev,loc:0,kg:47,
   connections:n,connected:0,extraPacks:extra?1:0,extraPack:extra}
  const stage=new Group(),rig=makeRetrofitScene(stage,g,{wx,outlet})
  const seen=new Set()
  const strips=node=>{
   const lamps=[]
   node.traverseVisible(p=>{if(p.name.endsWith(' / led'))lamps.push(p.material.color.g)})
   return lamps
  }
  for(const phase of ['unpack','isolate','disconnect','remove','place','connect','grid','test']){
   for(const progress of ['disconnect','connect'].includes(phase)?[.05,.35,.74,.98]:[.5]){
    Object.assign(o,{phase,progress,connected:phase==='connect'?n-1:0})
    rig.update(g)
    if(dev==='solix'){
     const item=phase==='unpack'?stage.getObjectByName('Versandkarton'):stage.getObjectByName('Neugerät')
     if(['unpack','place','connect','grid','test'].includes(phase)){
      const lamps=strips(item)
      assert.ok(lamps.length,phase+' has a status strip')
      assert.ok(lamps.every(v=>phase==='test'?v>.1:v<.03),phase+' power indication '+lamps)
     }
    }
    const leads=[],frames=[]
    stage.traverseVisible(node=>{
     if(node.name==='Wetterschutz')frames.push(node.parent)
     if(node.name.includes(' · PV ')||node.name.endsWith(' · AC'))leads.push(node)
    })
    if(phase==='test'){assert.equal(frames.length,1);assert.equal(leads.length,n+1)}
    for(const frame of frames)for(const lead of leads){
     const key=lead.id+'/'+lead.children[0]?.morphTargetInfluences?.[0]
     if(seen.has(key))continue
     seen.add(key)
     assert.equal(meshContact(lead,frame),false,[dev,phase,lead.name,progress])
    }
   }
  }
  assert.ok(seen.size>=2*(n+1))
  rig.dispose()
 }
})

test('The isolated service table stays below every old and new link during pack and parallel orders',t=>{
 labels(t)
 for(const [dev,heads,kind,hub,pack] of [
  ['solix',1,'parallel','dock','bp2700'],
  ['eco5',2,'parallel','gateway','stream5000'],
  ['solix4',3,'pack',null,'bp5000']
 ]){
  const g=bank(dev,heads,4*heads)
  const adding=kind==='pack'
  const o=g.retrofit.order={kind,dev,from:dev,tower:adding?heads-1:heads,hub,pack:adding?pack:null,
   quantity:adding?2:1,extraPack:adding?null:pack,extraPacks:adding?0:1,connections:adding?1:heads+1}
  const stage=new Group(),rig=makeRetrofitScene(stage,g,{wx,outlet})
  for(const phase of ['isolate','place','connect','test']){
   Object.assign(o,{phase,progress:phase==='isolate'?0:1,connected:phase==='connect'?o.connections-1:0})
   rig.update(g)
   stage.updateMatrixWorld(true)
   const work=rig.root.children[0]
   if(dev==='solix'){
    const lamps=[]
    work.traverseVisible(node=>{
     if(node.name.endsWith(' / led'))lamps.push(node.material.color.g)
    })
    const on=phase==='test'||phase==='isolate'
    assert.ok(lamps.length&&lamps.every(v=>on?v>.1:v<.03),phase+' tower status '+lamps)
   }
   // Include the lip of the sliding bench. Its front sockets sit outside.
   const tray=new Box3(new Vector3(-3,-.17,-.329),new Vector3(3,.169,.336)).applyMatrix4(work.matrixWorld)
   let tubes=0
   work.traverseVisible(node=>{
    if(node.geometry?.type!=='TubeGeometry')return
    tubes++
    assert.equal(touches(node,tray),false,[dev,phase,node.name])
   })
   if(phase==='test'||phase==='isolate')assert.ok(tubes>=g.cables.length+1)
  }
  rig.dispose()
 }
})

test('Desktop and phone keep the PV sockets, support and cover in the clear area at connection and AC handover',t=>{
 labels(t)
 const order={phase:'connect',kind:'swap',from:'hms4',dev:'solix',loc:0,kg:33,connections:3,connected:0,progress:1}
 const g={plan,dev:'hms4',loc:0,cables:[1,3,2],retrofit:{order,history:[]}}
 const stage=new Group(),rig=makeRetrofitScene(stage,g,{wx,outlet})
 const {pose}=installedPose({...g,dev:'solix'},faces)
 for(const [w,h,fov,work,ac] of [
  [390,844,55,[.025,.095,.975,.804],[.025,.095,.975,.545]],
  [1440,900,41,[.025,.10,.975,.855],[.025,.10,.60,.97]]
 ]){
  const camera=new PerspectiveCamera(fov,w/h,.038,240)
  let first
  for(const [phase,index] of [['connect',0],['connect',1],['connect',2],['grid',3]]){
   order.phase=phase;order.connected=index
   const area=phase==='grid'?ac:work
   const shot=rig.update(g,w/h,fov,area)
   camera.position.copy(shot.eye);camera.lookAt(shot.target)
   camera.setViewOffset(w,h,-shot.shiftX*w,shot.shiftY*h,w,h)
   camera.updateMatrixWorld(true);stage.updateMatrixWorld(true)
   const covers=[]
   stage.traverseVisible(node=>{if(node.name==='Wetterschutz')covers.push(node)})
   assert.equal(covers.length,1)
   const visible=new Box3(),matrix=new Matrix4(),v=new Vector3()
   covers[0].parent.traverseVisible(mesh=>{
    if(!mesh.isMesh||mesh.geometry.type==='PlaneGeometry')return
    const position=mesh.geometry.attributes.position
    for(let i=0;i<(mesh.isInstancedMesh?mesh.count:1);i++){
     if(mesh.isInstancedMesh){mesh.getMatrixAt(i,matrix);matrix.premultiply(mesh.matrixWorld)}
     else matrix.copy(mesh.matrixWorld)
     for(let j=0;j<position.count;j++){
      v.fromBufferAttribute(position,j).applyMatrix4(matrix).project(camera)
      visible.expandByPoint(new Vector3((1+v.x)/2,(1-v.y)/2,v.z))
     }
    }
   })
   assert.ok(visible.min.x>=area[0]&&visible.min.y>=area[1]&&visible.max.x<=area[2]&&visible.max.y<=area[3],
    [w,phase,visible.min.toArray(),visible.max.toArray()])
   if(phase==='connect'){
    first??=shot.eye
    near(shot.eye.distanceTo(first),0)
    const row=[0,1,2,3].map(i=>pose.port(i).project(camera))
    for(const [i,p] of row.entries()){
     assert.ok(Math.abs(p.x)<.94&&Math.abs(p.y)<.72)
     if(i)assert.ok((row[i-1].y-p.y)*h/2>18)
    }
   }
  }
 }
 rig.dispose()
})

test('The garden cutaway retains the source module and its continuous floor trace above the paving',t=>{
 labels(t)
 const plan={...defaultPlan('garden'),flow:1,count:1}
 ensure(plan)
 const wx=shellMetrics(plan),outlet=outletWorld(plan,wx).point
 const order={phase:'unpack',kind:'swap',from:'hms',dev:'solix',loc:0,kg:33,connections:1,connected:0,progress:1}
 const g={plan,dev:'hms',loc:0,cables:[1],retrofit:{order,history:[]}}
 const stage=new Group(),f=pvFrame(plan,0)
 let showModules=false
 const rig=makeRetrofitScene(stage,g,{wx,outlet,frames:[f],cut(face,rear,show){showModules=show}})
 rig.update(g,390/844,55,[.025,.095,.975,.804])
 assert.equal(showModules,true)
 const {pose,anchor}=installedPose(g,surfaces(plan,wx))
 const start=f.at(.05,-.2,-.032)
 const path=wiring(g,wx,[start],outlet,pose,anchor,device('hms')).run(0)
 near(path.pts[0].distanceTo(start),0)
 const ground=[]
 drawCable(stage,path,0,{plan,wx,ground})
 const trace=groundTrace(stage,ground)
 assert.ok(trace.isLineSegments&&trace.material.depthTest&&!trace.material.depthWrite)
 const p=trace.geometry.attributes.position
 assert.ok(p.count>4&&p.count%2===0)
 for(let i=0;i<p.count;i++)assert.ok(p.getY(i)>.042)
 rig.dispose()
})

test('Adding panels powers down the installed tower until AC self-test, including resumed steps',t=>{
 labels(t)
 const p=structuredClone(plan)
 const g={plan:p,dev:'solix',loc:0,cables:[1,3,2],built:p.layout.map(({model})=>({model,shade:0}))}
 const d=installedDevice(g),{pose}=installedPose(g,faces,d)
 const stage=new Group(),retrofitUnit=equipmentInstance(stage,pose,d,true)
 const lamps=[]
 retrofitUnit.traverse(node=>{if(node.name.endsWith(' / led'))lamps.push([node,node.material])})
 assert.ok(lamps.length)
 const draft=newPanelPlan(g,'garden',1)
 const order={...draft,kind:'panel',model:'joly',from:g.dev,connections:1,connected:0}
 g.retrofit={order,history:[]}
 const steps=[['isolate',0,true],['isolate',1,false],['place',.71,false],['connect',1,false],['test',0,false],['test',1,true]]
 for(const resume of [0,3]){
  const rig=makeRetrofitScene(stage,g,{wx,outlet,retrofitUnit})
  for(const [phase,progress,on] of steps.slice(resume)){
   Object.assign(order,{phase,progress})
   rig.update(g)
   for(const [lamp,original] of lamps){
    assert.notEqual(lamp.material,original)
    assert.ok(original.color.g>.1,'cached device not dimmed')
    assert.ok(on?lamp.material.color.g>.1:lamp.material.color.g<.03,phase+' at '+progress)
   }
  }
  rig.dispose()
  for(const [lamp,original] of lamps)assert.equal(lamp.material,original)
 }
})

test('Panel handover fits the commissioned face above the completion bar on wide and narrow displays',()=>{
 for(const [initial,qty,site] of [[3,8,'garden'],[1,2,'garden'],[1,2,'pitch']]){
  const p=initial===3?structuredClone(plan):{...defaultPlan('garden'),count:initial,flow:1}
  ensure(p)
  const g={plan:p,dev:'solix',loc:0,cables:initial===3?[1,3,2]:[1]}
  const draft=newPanelPlan(g,site,qty)
  p.layout.push(...draft.slots)
  p.count+=qty
  const done={site,slots:[],completed:true}
  const preview=pvPreview(new Group(),p,done)
  for(const [w,h,top,bar] of [[1440,900,80,794],[390,844,75,648],[320,568,60,366],[960,540,67,410]]){
   const camera=new PerspectiveCamera(w<690?55:41,w/h,.038,240)
   const view=preview.update(done,0,[.025,top/h,.975,bar/h-.015],camera,h)
   camera.position.copy(view.eye);camera.lookAt(view.target)
   camera.setViewOffset(w,h,-w*view.shiftX,h*view.shiftY,w,h)
   camera.updateMatrixWorld(true)
   const bounds=new Box3()
   for(let i=0;i<p.count;i++){
    if((p.layout[i].site??p.id)!==site)continue
    const f=pvFrame(p,i)
    for(const x of [-.5,.5])for(const y of [-.5,.5])for(const z of [-.03,.03]){
     const v=f.at(x*f.w,y*f.h,z).project(camera)
     bounds.expandByPoint(new Vector3((1+v.x)*w/2,(1-v.y)*h/2,v.z))
    }
   }
   const gaps=[bounds.min.x,w-bounds.max.x,bounds.min.y-top,bar-bounds.max.y]
   assert.ok(Math.min(...gaps)>20,[w,site,gaps])
   const size=bounds.getSize(new Vector3())
   assert.ok(Math.max(size.x/w,size.y/(bar-top))>.60,[w,site,size.x,size.y])
  }
  preview.dispose()
 }
})
