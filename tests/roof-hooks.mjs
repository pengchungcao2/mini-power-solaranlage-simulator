import {test} from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,CylinderGeometry,Group,InstancedMesh,Matrix4,Mesh,MeshStandardMaterial,Raycaster,Vector3} from 'three'
import {defaultPlan} from '../src/rules.js'
import {ensure,regular,problems,footprint} from '../src/layout.js'
import {shellMetrics,surfaces} from '../src/surfaces.js'
import {fixtureProfile,objectAnchor,objectIssue} from '../src/parcel.js'
import {createMount,MOUNTS,mountPoints} from '../src/mounts.js'
import {makeFastener} from '../src/hardware.js'
import {clips,installationPlan,mounting} from '../src/assembly.js'
import {preparation,pendingRoofHooks} from '../src/construction.js'
import {newPanelPlan,commissionPanel,movePanel,panelOffers} from '../src/retrofit-panel.js'
import {hookPose,hookMotion,animateHooks,hookBase,roofWorkshop,roofHookPoints,hookIntro,hookSeat,hookView} from '../src/roof-hooks.js'
import {solid,contact} from './geometry/mesh-audit.mjs'
import {labels} from './geometry/yard30.mjs'
import {roofAssembly} from '../web-trial-20261225/roof-assembly.js'

test('the prompt follows the visible lift, fastening and return strokes',()=>{
 for(const [t,verb,icon] of [[0,'Dachziegel anheben','ArrowUpFromLine'],[.314,'Dachziegel anheben','ArrowUpFromLine'],[.315,'Dachhaken einsetzen','Wrench'],[.669,'Dachhaken einsetzen','Wrench'],[.67,'Dachziegel zurücklegen','ChevronDown'],[1,'Dachziegel zurücklegen','ChevronDown']]){
  const pose=hookPose(t)
  assert.deepEqual([pose.verb,pose.icon],[verb,icon])
 }
})

const loader=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {tileLayer,ridgeCap}=await import('../src/roofing.js')
const {scenery}=await import('../src/art.js')
const {panel}=await import('../src/equipment.js')
const {pvFrame}=await import('../src/retrofit-pv-placement.js')
const {makeRetrofitScene}=await import('../src/retrofit-scene.js')
const {placementDuration}=await import('../src/retrofit-pv-scene.js')
loader.deregister()

const near=(a,b)=>assert.ok(Math.abs(a-b)<1e-6,a+' vs '+b)
function roof(plan){
 const wx=shellMetrics(plan),slope=new Group(),stage=new Group()
 slope.position.set(0,wx.peak,.5-wx.run);slope.rotation.set(wx.al,0,0,'YXZ')
 const tile=new MeshStandardMaterial({vertexColors:true}),wood=new MeshStandardMaterial()
 let seed=413
 tileLayer(slope,wx.w,wx.run/Math.cos(wx.al),tile,()=>((seed=1664525*seed+1013904223>>>0)/4294967296))
 const batch=slope.children[0],source=batch.instanceMatrix.array.slice()
 const session=roofWorkshop(slope,stage,wood)
 const normal=new Vector3(0,1,0).applyQuaternion(slope.quaternion)
 function probe(x,z,material){
  const origin=slope.localToWorld(new Vector3(x,.66,z)),objects=[]
  slope.updateWorldMatrix(true,true)
  slope.traverseVisible(node=>{if(node.material===material)objects.push(node)})
  const hits=new Raycaster(origin,normal.clone().negate()).intersectObjects(objects,false)
  return hits.length?.66-hits[0].distance:null
 }
 function finish(){
  session.dispose()
  assert.deepEqual(batch.instanceMatrix.array,source)
  assert.equal(batch.children.length,0)
 }
 return {slope,stage,batch,session,normal,tile,wood,probe,finish,wx}
}

// Original, overlapping neighbours remain instanced. Restrict this audit
// to the actual roof triangles near the moving tile, including the upper lip.
function neighbours(batch,x,z){
 const m=new Matrix4(),copy=new InstancedMesh(batch.geometry,batch.material,batch.count)
 batch.updateWorldMatrix(true,false)
 let n=0
 for(let i=0;i<batch.count;i++){
  batch.getMatrixAt(i,m)
  if(Math.abs(m.elements[12]-x)>.55||Math.abs(m.elements[14]-z)>1.3||m.elements[0]<.1)continue
  copy.setMatrixAt(n++,m.premultiply(batch.matrixWorld))
 }
 copy.count=n
 return solid(copy)
}

// Match tiledRoof() in art.js, including the overlapping ridge sockets
// and the continuous seal. Their axes stay horizontal as the slope changes.
function ridge({w,peak,run},tile){
 const pieces=Math.ceil(w/.366),caps=new Group(),z=.5-run
 for(let i=0;i<pieces;i++){
  const m=new Mesh(ridgeCap,tile)
  m.position.set(w*((i+.5)/pieces-.5),peak+.011,z)
  m.scale.x=w/pieces+.015
  caps.add(m)
 }
 const seal=new Mesh(new CylinderGeometry(.118,.118,1,18).rotateZ(-Math.PI/2),tile)
 seal.position.set(0,peak+.004,z);seal.scale.x=w+.18
 return [solid(caps),solid(seal)]
}

test('At the ridge the head lap stays seated and the moving pans clear the cap, seal and hook',()=>{
 for(const [model,h] of [['ulica',1.762],['joly',1.96]])for(const tilt of MOUNTS.pitch.angles){
  const depth=6,plan={...defaultPlan('pitch'),model,tilt,depth,count:1,
   layout:[{model,u:0,v:(depth-h)/2,yaw:0}]}
  assert.equal(problems(plan).msg,'')
  const {slope,stage,batch,session,tile,wood,probe,finish,wx}=roof(plan)
  const f=pvFrame(plan,0,null,createMount,{only:{kind:'hooks',index:0}})
  f.b.position.copy(f.place);stage.add(f.b)
  const {x,z}=slope.worldToLocal(f.b.localToWorld(new Vector3(...roofHookPoints(f.b)[0])))
  const motion=hookMotion(f.b,f.normal)
  session.scan()
  assert.ok(motion.covers.length)
  const [cap,seal]=ridge(wx,tile),fixed=solid(slope.getObjectByName('Ziegel · eingedeckt'))
  const bulk=neighbours(batch,x,z),tag=model+' '+tilt+'°'
  assert.ok(!contact(fixed,cap)&&!contact(fixed,seal),'head lap vs ridge '+tag)
  assert.ok(!contact(fixed,bulk),'head lap vs neighbouring tiles '+tag)
  const lap=probe(x,.18,tile)
  assert.ok(lap>0)
  near(probe(x+.034,z-.078,wood),hookBase)
  let seated
  for(let k=0;k<=100;k++){
   motion.pose(k/100)
   const steel=f.b.visible?seated??solid(f.b):null
   if(k/100>=hookSeat)seated=steel
   if(steel)assert.ok(!contact(steel,fixed),'hook against seated clay '+tag+' frame '+k)
   for(const {hinge} of motion.covers){
    const pan=solid(hinge),pose=tag+' frame '+k
    assert.ok(!contact(pan,cap),'cap '+pose)
    assert.ok(!contact(pan,seal),'seal '+pose)
    assert.ok(!contact(pan,fixed),'lap '+pose)
    assert.ok(!contact(pan,bulk),'neighbour '+pose)
    if(steel)assert.ok(!contact(pan,steel),'flange '+pose)
   }
   if(k===31){
    near(probe(x,.18,tile),lap)
    assert.equal(probe(x+.034,z-.078,tile),null)
   }
  }
  const closed=probe(x+.034,z-.078,tile)
  assert.ok(closed>.008)
  delete f.b.roofMotion
  session.rebuild()
  near(probe(x+.034,z-.078,tile),closed)
  near(probe(x,.18,tile),lap)
  finish()
 }
})

test('A legal uphill skylight clears the moving tile, including the lowest flashing',()=>{
 for(const tilt of [35,40,45])for(const d of [.35,.6,1.6]){
  const plan={...defaultPlan('pitch'),model:'ulica',tilt,count:1,scenery:[]}
  ensure(plan)
  const {slope,stage,session,finish,wx,tile,probe}=roof(plan)
  // Place the window just beyond the 65 mm plan clearance, allowing for
  // the millimetre rounding used by the scenery editor.
  const at=plan.depth/2+.24+.881+d/2+(.066-wx.run/2)/Math.cos(wx.al)
  const item=objectAnchor(plan,surfaces(plan).roof,{kind:'skylight',w:1.2,d,scale:1,variant:0},0,at)
  plan.scenery.push(item)
  assert.equal(problems(plan).msg,'')
  assert.ok(!objectIssue(plan,item))
  const light=scenery(new Group(),item.kind,{tilt,variant:0,fixture:fixtureProfile(item,wx.al)})
  light.position.copy(item)
  const target=solid(light),f=pvFrame(plan,0,null,createMount,{only:{kind:'hooks',index:0}})
  f.b.position.copy(f.place);stage.add(f.b)
  const {x,z}=slope.worldToLocal(f.b.localToWorld(new Vector3(...roofHookPoints(f.b)[0])))
  const motion=hookMotion(f.b,f.normal)
  session.scan()
  assert.ok(motion.covers.length)
  const seated=solid(slope.getObjectByName('Ziegel · eingedeckt'))
  for(let k=0;k<=100;k++){
   motion.pose(k/100)
   for(const {hinge} of motion.covers){
    const pan=solid(hinge),pose=tilt+'° d='+d+' frame '+k
    assert.ok(!contact(pan,target),'skylight '+pose)
    assert.ok(!contact(pan,seated),'seated overlap '+pose)
    if(k===31)assert.ok(hinge.rotation.x<-.8)
   }
   if(k===31)assert.equal(probe(x+.034,z-.078,tile),null)
  }
  assert.ok(probe(x+.034,z-.078,tile)>.008)
  finish()
 }
})

test('Lower hooks enter above the raised clay and clear a downslope chimney on a steep roof',()=>{
 function highest(shape,axis){
  let max=-Infinity
  for(const {start,end,at} of shape.blocks)for(let i=start;i<end;i++)max=Math.max(max,at(i).dot(axis))
  return max
 }
 for(const [model,h] of [['ulica',1.762],['joly',1.96]])for(const tilt of [40,45])for(const [d,index] of [[.3,2],[.5,3]]){
  const plan={...defaultPlan('pitch'),tilt,model,count:1,depth:4,scenery:[],
   layout:[{model,u:0,v:0,yaw:0}]}
  const {slope,stage,session,finish,wx,normal}=roof(plan)
  const f=pvFrame(plan,0,null,createMount,{only:{kind:'hooks',index}})
  f.b.position.copy(f.place);stage.add(f.b)
  const {x}=slope.worldToLocal(f.b.localToWorld(new Vector3(...roofHookPoints(f.b)[0])))
  const at=plan.depth/2+.24-h/2-d/2-(.066+wx.run/2)/Math.cos(wx.al)
  const item=objectAnchor(plan,surfaces(plan).roof,{kind:'chimney',w:1,d,scale:1,variant:0},x,at)
  plan.scenery.push(item)
  assert.equal(problems(plan).msg,'')
  assert.ok(!objectIssue(plan,item,footprint,0))
  const stack=scenery(new Group(),item.kind,{tilt,variant:0,fixture:fixtureProfile(item,wx.al)})
  stack.position.copy(item)
  const chimney=solid(stack),motion=hookMotion(f.b,f.normal)
  session.scan()
  motion.pose(.315)
  const pans=motion.covers.map(c=>solid(c.hinge))
  assert.ok(pans.length)
  const underside=-highest(solid(f.b),normal.clone().negate())
  for(const pan of pans)assert.ok(underside>highest(pan,normal),'entry must clear the lifted edge')
  let last=Infinity
  for(const t of [.315,.323,.337,.349,.359,.38,.42,.446,.49,.59,.63,hookSeat]){
   motion.pose(t)
   const steel=solid(f.b),tag=model+' '+tilt+'° t='+t
   assert.ok(!contact(steel,chimney),'chimney '+tag)
   // The entire hook starts uphill of the chimney and travels farther
   // from it along the roof normal, including the short entry interval.
   assert.ok(steel.box.max.z<chimney.box.min.z&&steel.box.max.z<=last,tag)
   last=steel.box.max.z
   for(const pan of pans)assert.ok(!contact(steel,pan),'raised clay '+tag)
  }
  near(f.b.position.distanceTo(motion.origin),0)
  finish()
 }
})

test('A side chimney never hides the hook or moving pans from the default close-up',()=>{
 const item={kind:'chimney',w:1,d:1.2,scale:1,variant:0,x:1.14,y:7.427,z:-1.725,face:'roof',yaw:0}
 const plan={...defaultPlan('pitch'),tilt:40,count:1,depth:4,scenery:[item],
  layout:[{model:'joly',u:0,v:.56,yaw:0}]}
 assert.equal(problems(plan).msg,'')
 assert.equal(objectIssue(plan,item,footprint,0),'')
 const {stage,slope,session,finish,wx,normal}=roof(plan)
 const stack=scenery(new Group(),item.kind,{tilt:plan.tilt,variant:0,fixture:fixtureProfile(item,wx.al)})
 stack.position.copy(item);stack.updateWorldMatrix(true,true)
 const f=pvFrame(plan,0,null,createMount,{only:{kind:'hooks',index:1}})
 f.b.position.copy(f.place);stage.add(f.b)
 const pin=f.b.localToWorld(new Vector3(...roofHookPoints(f.b)[0])).addScaledVector(normal,.093)
 const motion=hookMotion(f.b,f.normal)
 session.scan()
 const aim=pin.clone().addScaledVector(normal,.217*.5-.047)
  .addScaledVector(new Vector3(0,0,-1).applyQuaternion(slope.quaternion),.134)
 const ray=new Raycaster(),pt=new Vector3()
 function blocked(eye,target){
  ray.set(eye,target.clone().sub(eye).normalize())
  ray.near=.038;ray.far=eye.distanceTo(target)
  return ray.intersectObject(stack).length>0
 }
 assert.ok(blocked(aim.clone().addScaledVector(hookView(normal),1.33),pin))
 for(const reach of [1.33,2.1]){
  const dir=hookView(normal,aim,[{node:stack}],reach)
  const eye=aim.clone().addScaledVector(dir,reach)
  assert.ok(!blocked(eye,pin)&&!blocked(eye,aim))
  for(const time of [.2,.31,.4,.5,.65,.82,1]){
   motion.pose(time)
   for(const node of [f.b,...motion.covers.map(c=>c.hinge)]){
    node.updateWorldMatrix(true,true)
    node.traverseVisible(mesh=>{
     if(!mesh.isMesh)return
     const a=mesh.geometry.attributes.position
     for(let i=0;i<a.count;i++)assert.ok(!blocked(eye,pt.fromBufferAttribute(a,i).applyMatrix4(mesh.matrixWorld)))
    })
   }
  }
 }
 assert.equal(stack.visible,true)
 finish()
})

test('2D manual, automatic and retrofit views reveal timber, seat the hook, then cover its flange',async t=>{
 const T=await import('three')
 const plan={...defaultPlan('pitch'),tilt:40,count:1,depth:4,layout:[{model:'joly',u:0,v:.56,yaw:0}]}
 const {stage,slope,session,finish,normal,tile}=roof(plan)
 const f=pvFrame(plan,0,null,createMount,{only:{kind:'hooks',index:0}})
 f.b.position.copy(f.place);stage.add(f.b)
 const aim=f.b.localToWorld(new Vector3(...roofHookPoints(f.b)[0])).addScaledVector(normal,.15)
  .addScaledVector(new Vector3(0,0,-1).applyQuaternion(slope.quaternion),.134)
 const motion=hookMotion(f.b,f.normal)
 session.scan()
 const camera=new T.PerspectiveCamera(41,4/3,.038,240)
 camera.position.copy(aim).addScaledVector(hookView(normal),1.33)
 camera.lookAt(aim);camera.updateMatrixWorld()
 // Keep the software depth test and rasterizer, replacing only the final
 // browser canvas upload with readback from its actual RGBA buffer.
 t.after(labels())
 let pixels
 document.createElement=()=>({getContext:()=>({
  createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData:frame=>{pixels=frame.data}
 })})
 const ctx={canvas:{width:320,height:240},drawImage(){}}
 const game={plan,retrofit:{order:{kind:'panel',phase:'place'}}},rail={residence:slope}
 for(const [stageCode,fx] of [['install',{motions:[motion]}],['arrayShot',{arrivals:[{pending:{motion}}]}],
   ['operation',{retrofit:{root:stage,panels:{first:1,frames:[null,{hooks:f.b}]}}}]]){
  const snapshots=[]
  for(const time of [0,.31,.52,1,0]){
   motion.pose(time)
   slope.updateMatrixWorld();stage.updateMatrixWorld()
   assert.ok(roofAssembly(ctx,T,{game,stageCode,stage,rail,fx},camera))
   let wood=0,steel=0
   for(let i=0;i<pixels.length;i+=4){
    const r=pixels[i],g=pixels[i+1],b=pixels[i+2]
    if(g>130&&g>b+26&&r>g+24&&r<g*1.41)wood++
    if(b>r&&g>r&&g>=150)steel++
   }
   snapshots.push({wood,steel})
  }
  const [shut,open,insert,closed,undo]=snapshots
  assert.ok(open.wood>shut.wood+300&&open.steel===0,stageCode+' lift')
  assert.ok(insert.steel>closed.steel+60&&closed.steel>20,stageCode+' seat')
  assert.ok(closed.wood<open.wood*.1,stageCode+' close')
  assert.deepEqual(undo,shut)
  assert.ok(motion.covers.every(c=>c.whole.material===tile))
 }
 finish()
})

test('Flange and shank clear both courses and intact neighbours from lift to closure at every roof pitch',()=>{
 for(const [i,tilt] of MOUNTS.pitch.angles.entries()){
  const plan={...defaultPlan('pitch'),tilt,count:1}
  ensure(plan)
  const {slope,stage,batch,session,normal,wood,tile,probe,finish}=roof(plan)
  const {cols,across,delta}=batch.userData.courses
  const x=(Math.floor(cols/2)-cols/2+[0,.5,.035,.711,.069,.5][i])*across
  const z=(6+[.49,-.49,-.1,.19,-.49,.49][i])*delta+.0365*delta/.331+.0425
  const frame=pvFrame(plan,0,null,createMount,{only:{kind:'hooks',index:0}})
  const hook=frame.b.clone(),point=new Vector3(...roofHookPoints(hook)[0])
  hook.position.copy(slope.localToWorld(new Vector3(x,0,z))).sub(point)
  stage.add(hook)
  const motion=hookMotion(hook,normal)
  session.scan()
  assert.equal(motion.covers.length,[2,1,2,1,2,1][i])
  const fixed=solid(batch.getObjectByName('Ziegel · eingedeckt')),bulk=neighbours(batch,x,z)
  assert.ok(!contact(fixed,bulk),'replacement lips vs original overlaps at '+tilt+'°')
  assert.ok(probe(x+.034,z-.078,tile)>.008)
  near(probe(x+.034,z-.078,wood),hookBase)
  for(const t of [0,.08,.14,.21,.31,.32,.49,.59,.63,.66,.72,.81,.88,.92,.95,.98,1]){
   motion.pose(t)
   const steel=hook.visible?solid(hook):null
   const covers=motion.covers.map(({hinge})=>solid(hinge))
   const tag=tilt+'° t='+t
   for(const a of covers){
    assert.ok(!contact(a,fixed),'lower pan '+tag)
    assert.ok(!contact(a,bulk),'neighbour '+tag)
    if(steel)assert.ok(!contact(a,steel),'arm or foot '+tag)
   }
   if(covers.length>1)assert.ok(!contact(covers[0],covers[1]),'side joint '+tag)
   if(steel){
    assert.ok(!contact(steel,fixed),'lower course vs hook '+tag)
    assert.ok(!contact(steel,bulk),'untouched roof vs hook '+tag)
   }
   if(t===.31){
    assert.equal(hook.visible,false)
    assert.equal(probe(x+.034,z-.078,tile),null)
    assert.ok(motion.covers.every(({hinge})=>hinge.rotation.x<-.8))
   }
   if(t===.49)assert.ok(hook.visible&&hook.position.distanceTo(motion.origin)>.09)
   if(t===.66){
    assert.equal(probe(x+.034,z-.078,tile),null)
    near(hook.position.distanceTo(motion.origin),0)
   }
  }
  assert.ok(probe(x+.034,z-.078,tile)>.008)
  assert.equal(probe(x+.005,z-.055,tile),null)
  assert.ok(probe(x+.029,z-.055,tile)>.008)
  assert.ok(probe(x+.005,z+.022,tile)>.008)
  const underside=slope.localToWorld(new Vector3(x+.034,-.04,z-.078))
  const [plate]=new Raycaster(underside,normal).intersectObject(hook)
  near(slope.worldToLocal(plate.point).y,probe(x+.034,z-.078,wood))
  finish()
 }
})

test('A lifted pan clears previously installed modules one row up or beside an offset rail',t=>{
 t.after(labels())
 for(const [cols,x,offset] of [[1,0,0],[2,.136,0],[2,.08,.08],[2,.136,.08]]){
  const plan={...defaultPlan('pitch'),count:2,depth:4.15}
  plan.layout=regular(plan,cols)
  for(const slot of plan.layout)slot.u+=x
  if(cols===2){
   plan.layout[0].u-=.098 // 120 mm between independent rows
   plan.layout[0].v=offset
  }
  assert.equal(problems(plan).msg,'')
  const {stage,session,finish}=roof(plan)
  const old=pvFrame(plan,0,null,createMount),added=pvFrame(plan,1,null,createMount,{hookStage:'hooks'})
  old.b.position.copy(old.place);added.b.position.copy(added.place)
  const glass=panel(stage,old.a,true)
  glass.position.copy(old.center);glass.quaternion.copy(old.Q)
  stage.add(old.b,added.b)
  const motion=hookMotion(added.b,added.normal)
  session.scan()
  const neighbours=[solid(old.b),solid(glass)]
  assert.ok(motion.covers.length>=4)
  for(const t of [.09,.13,.16,.22,.29,.49,.79,.85,.9]){
   motion.pose(t)
   for(const {hinge} of motion.covers){
    const pan=solid(hinge)
    for(const obstacle of neighbours)assert.ok(!contact(pan,obstacle),'existing roof hardware at '+t)
   }
  }
  finish()
 }
})

test('A joined extension can open a pan near the last frame even between the tile crests',t=>{
 t.after(labels())
 // 8.91 and 8.92 m put the same roof at opposite ends of its tile
 // width range. An extra column fits at the second width.
 for(const side of [-1,1])for(const [qty,reach,houseWidth] of [[1,.211,8.92],[1,.23,8.91],[1,.245],[4,.37,8.91]]){
  const plan={...defaultPlan('pitch'),houseWidth,count:1}
  ensure(plan)
  const {stage,session,batch,finish,slope}=roof(plan),{cols,across}=batch.userData.courses
  const line=(Math.floor(cols/2)-cols/2-(qty===1?0:4*side))*across
  const u=Math.round((line+side*(reach+.0016+(qty===1?1.134*.31:.366)-1.156))*1000)/1000
  plan.layout[0].u=u
  const slots=Array.from({length:qty},(_,i)=>({...plan.layout[0],u:u+side*1.156*(i+1)}))
  const combined=installationPlan({plan},{site:'pitch',slots})
  assert.equal(problems(combined).msg,'')
  const old=pvFrame(combined,0,null,createMount),added=pvFrame(combined,1,null,createMount,{hookStage:'hooks'})
  old.b.position.copy(old.place);added.b.position.copy(added.place)
  const glass=panel(stage,old.a,true)
  glass.position.copy(old.center);glass.quaternion.copy(old.Q)
  stage.add(old.b,added.b)
  const motion=hookMotion(added.b,added.normal)
  session.scan()
  const clay=solid(slope.getObjectByName('Ziegel · eingedeckt'))
  const fixed=[solid(old.b),solid(glass),clay]
  assert.ok(motion.covers.length>=(qty===1?4:2))
  for(const time of [.09,.13,.16,.22,.29,.49,.59,.62,.65,.79,.85,.9]){
   motion.pose(time)
   if(added.b.visible)assert.ok(!contact(solid(added.b),clay),'flange strikes seated clay at '+time)
   for(const {hinge} of motion.covers){
    const pan=solid(hinge)
    for(const obstacle of fixed)assert.ok(!contact(pan,obstacle),'side '+side+' reach '+reach+' time '+time)
   }
  }
  finish()
 }
})

test('Tap, cancel, grouped completion and a saved partial rail run use the same roof seats',()=>{
 const plan={...defaultPlan('pitch'),count:4}
 ensure(plan)
 const g={plan,phase:'install',prep:{step:0,focus:true},pick:3,built:Array(4).fill(null),railReady:Array(4).fill(false)}
 const {stage,slope,session,finish}=roof(plan)
 function load(state){
  stage.clear()
  const a=preparation(state),installed=[]
  for(const i of a.slots){
   const f=pvFrame(plan,i,null,createMount,{progress:a.done[i]})
   f.b.position.copy(f.place);stage.add(f.b)
   installed.push(...(roofHookPoints(f.b)||[]).map(p=>slope.worldToLocal(f.b.localToWorld(new Vector3(...p)))))
  }
  const moving=(a.remainingHooks||[]).map(q=>{
   const f=pvFrame(plan,q.i,null,createMount,{only:q})
   f.b.position.copy(f.place);stage.add(f.b)
   return hookMotion(f.b,f.normal)
  })
  session.rebuild()
  return {moving,installed}
 }
 const first=load(g)
 assert.equal(first.moving.length,8)
 const raised=m=>m.covers.length>0&&m.covers.every(({hinge})=>hinge.position.y>.07)
 animateHooks(first.moving,.47,false)
 assert.deepEqual(first.moving.map(raised),[true,...Array(7).fill(false)])
 animateHooks(first.moving,0,false)
 assert.ok(first.moving.every(m=>!raised(m)&&m.covers.every(c=>c.whole.visible&&!c.cut.visible)))
 animateHooks(first.moving,1,false)
 const current=stage.children.find(node=>node.roofMotion)
 const seated=slope.worldToLocal(current.localToWorld(new Vector3(...roofHookPoints(current)[0])))
 g.prep.step=1
 const saved=JSON.parse(JSON.stringify(g)),next=load(saved)
 assert.equal(next.moving.length,7)
 assert.equal(next.installed.length,1)
 near(seated.distanceTo(next.installed[0]),0)
 assert.equal(pendingRoofHooks(saved)[0],1)
 animateHooks(next.moving,.51,true)
 assert.ok(next.moving.every(raised))
 animateHooks(next.moving,1,true)
 assert.ok(next.moving.every(m=>m.covers.every(c=>c.cut.visible&&!c.whole.visible&&c.hinge.position.y===0)))
 saved.prep.step=8
 const ready=load(saved)
 assert.equal(ready.installed.length,8)
 assert.equal(ready.moving.length,0)
 assert.equal(pendingRoofHooks(saved),null)
 assert.equal(preparation(saved).q.kind,'rails')
 const cover=slope.getObjectByName('Ziegel · eingedeckt')
 saved.prep.step++
 load(saved)
 assert.equal(slope.getObjectByName('Ziegel · eingedeckt'),cover)
 finish()
})
test('A mixed-site PV expansion opens before the hooks arrive, closes before its rails and reloads at the same pose',t=>{
 t.after(labels())
 const plan={...defaultPlan('garden'),count:1,flow:1}
 ensure(plan)
 const g={plan,dev:'solix',loc:0,cables:[1],built:plan.layout.map(({model})=>({model,shade:0}))}
 const qty=2,draft=newPanelPlan(g,'pitch',qty)
 const order={...draft,kind:'panel',model:'joly',from:g.dev,connections:qty,connected:0}
 g.retrofit={order,history:[]}
 const intro=hookIntro/placementDuration(qty,'pitch')
 const snapshots=[]
 for(const start of [0,2,6]){
  const saved=JSON.parse(JSON.stringify(g)),o=saved.retrofit.order
  const {stage,session,wx,finish}=roof(saved.plan)
  session.scan()
  const rig=makeRetrofitScene(stage,saved,{wx,roofWork:session})
  const steps=[['isolate',1],['place',.29*intro],['place',.5*intro],['place',.67*intro],
   ['place',intro],['place',intro+.05],['place',1],['connect',.5]]
  for(let i=start;i<steps.length;i++){
   const [phase,progress]=steps[i]
   Object.assign(o,{phase,progress})
   const view=rig.update(saved)
   assert.ok([...view.eye,...view.target].every(Number.isFinite))
   const hooks=[],rails=[],sheets=[]
   stage.traverse(node=>{if(node.roofMotion)hooks.push(node)})
   stage.traverseVisible(node=>{
    if(node.name.startsWith('Montagesatz ·'))rails.push(node)
    if(node.name.startsWith('Zusatzmodul ·'))sheets.push(node)
   })
   assert.equal(hooks.length,qty)
   for(const node of hooks){
    const m=node.roofMotion
    assert.ok(m.covers.length>=roofHookPoints(node).length)
    assert.equal(m.covers.every(c=>c.hinge.position.y>.07),i>=1&&i<=3)
    assert.equal(node.visible,i>=2)
    if(i===2)assert.ok(node.position.distanceTo(m.origin)>.09)
    if(i>=3)near(node.position.distanceTo(m.origin),0)
   }
   if(i<=4)assert.equal(rails.length,0)
   if(i<=5)assert.equal(sheets.length,0)
   if(i>=6){assert.equal(rails.length,qty);assert.equal(sheets.length,qty)}
   const pose=hooks.map(n=>[...n.position,n.visible,n.roofMotion.covers.map(c=>[c.hinge.rotation.x,c.hinge.position.y,c.cut.visible])])
   if(!start)snapshots.push(pose)
   else assert.deepEqual(pose,snapshots[i])
  }
  rig.dispose();finish()
 }
})
function railBounds(rack){
 rack.updateWorldMatrix(true,true)
 return new Box3().setFromObject(rack.children.find(m=>m.name.endsWith('_alloy')))
}
function roofSeats(rack){
 return roofHookPoints(rack).map(p=>rack.localToWorld(new Vector3(...p)).toArray())
}

test('A joined extension keeps both existing feet on each rail through placement, rollback and reload',t=>{
 t.after(labels())
 for(const side of [-1,1]){
  const plan={...defaultPlan('pitch'),count:1,model:'joly',flow:1}
  ensure(plan)
  const g={plan,dev:'solix',loc:0,cables:[1],built:[{model:'joly',shade:0}]}
  const draft=newPanelPlan(g,'pitch',1)
  Object.assign(draft.slots[0],{u:side*1.156,v:0,cable:2})
  const order={...draft,kind:'panel',from:g.dev,connections:1,connected:0}
  g.retrofit={order,history:[]}
  const initial=JSON.stringify(plan),intro=hookIntro/placementDuration(1,'pitch')
  const {stage,session,wx,finish}=roof(plan)
  const old=pvFrame(plan,0,null,createMount),original=old.b
  original.position.copy(old.place);stage.add(original)
  const glass=panel(stage,old.a,true)
  glass.position.copy(old.center);glass.quaternion.copy(old.Q)
  const fixings=new Group()
  fixings.position.copy(old.center);fixings.quaternion.copy(old.Q);stage.add(fixings)
  old.endClamps=clips(plan,0).map(q=>{
   const mesh=makeFastener(q);fixings.add(mesh)
   return {side:q.side,mesh}
  })
  const before=roofSeats(original)
  assert.equal(before.length,4)
  near(railBounds(original).max.x,.607)
  session.scan()
  const rig=makeRetrofitScene(stage,g,{wx,roofWork:session,frames:[old]})
  let added
  for(const [phase,progress] of [['isolate',1],['place',intro*.28],['place',intro*.5],['place',intro*.67],
    ['place',intro],['place',intro+.06],['place',1],['isolate',1],['connect',.5]]){
   Object.assign(order,{phase,progress})
   rig.update(g)
   const {frames:[current,next]}=rig.panels
   const joined=phase!=='isolate'
   assert.equal(original.parent===stage,!joined)
   assert.equal(current.b.parent,stage)
   assert.deepEqual(roofSeats(current.b),before)
   for(const c of old.endClamps)assert.equal(c.mesh.visible,!joined||c.side!==side)
   if(!joined)continue
   const [left,right]=side>0?[current.b,next.b]:[next.b,current.b]
   near(railBounds(left).max.x,side*.578)
   near(railBounds(right).min.x,side*.578)
   if(phase==='place'&&progress<intro){
    for(const {hinge} of next.hooks.roofMotion.covers){
     const tile=solid(hinge)
     for(const fixed of [current.b,glass,fixings])
      assert.ok(!contact(tile,solid(fixed)),'extension tile against existing assembly on side '+side)
    }
   }
   if(phase==='connect')added=roofSeats(next.hooks)
  }
  assert.equal(JSON.stringify(plan),initial)
  rig.dispose()
  assert.equal(original.parent,stage)
  assert.ok(old.endClamps.every(c=>c.mesh.visible))
  finish()
  commissionPanel(g,order)
  g.retrofit={history:[order],order:null}
  const restored=JSON.parse(JSON.stringify(g)),after=installationPlan(restored)
  assert.equal(restored.plan.layout[1].roofBatch,undefined)
  for(const [i,expected] of [before,added].entries()){
   const f=pvFrame(after,i,null,createMount)
   f.b.position.copy(f.place)
   assert.deepEqual(roofSeats(f.b),expected)
   const joints=mountPoints(...mounting(after,i).args).filter(q=>q.splice)
   assert.equal(joints.length,i?2:0)
   for(const q of joints)near(q.x+f.place.x,side*.578)
  }
  assert.equal([0,1].flatMap(i=>clips(after,i)).filter(q=>q.kind==='mid').length,2)
 }
})

test('Successive extensions preserve previous rows and splice once per seam, even when filling a gap',()=>{
 const slot=n=>({u:n*1.156,v:0,yaw:0,model:'joly'})
 const plan={...defaultPlan('pitch'),width:12,count:2,layout:[slot(-1),slot(1)]}
 const g={plan,built:[{},{}],cables:[1,2],retrofit:{history:[]}}
 const positions=p=>p.layout.map((s,i)=>mountPoints(...mounting(p,i).args)
  .filter(q=>q.kind==='hooks').map(q=>[q.x+s.u,q.y,q.z]))
 let installed=positions(plan)
 for(const parts of [[0],[-2,2],[3,4]]){
  const order={kind:'panel',site:'pitch',slots:parts.map(slot)}
  const proposed=installationPlan(g,order)
  assert.deepEqual(positions(proposed).slice(0,installed.length),installed)
  commissionPanel(g,order)
  g.retrofit.history.push(order,{kind:'pack'})
  const saved=installationPlan(JSON.parse(JSON.stringify(g)))
  installed=positions(saved)
  assert.deepEqual(installed,positions(proposed))
  const plates=saved.layout.flatMap((s,i)=>mountPoints(...mounting(saved,i).args)
   .filter(q=>q.splice).map(q=>Math.round((q.x+s.u)*1000)))
  const expected=[-578,578]
  if(saved.count>=5)expected.push(-1734,1734)
  if(saved.count>=7)expected.push(2890)
  assert.deepEqual(plates.sort(),expected.flatMap(x=>[x,x]).sort())
 }
})

test('A pitched extension lowers the module clear of a vertical chimney after replacing the tiles',t=>{
 t.after(labels())
 const plan={...defaultPlan('pitch'),tilt:45,count:1,depth:4,flow:1,model:'ulica',
  layout:[{model:'ulica',u:1.75,v:0,yaw:0}],scenery:[]}
 const {stage,session,finish,wx}=roof(plan)
 const at=plan.depth/2+.24-.881-.15-(.066+wx.run/2)/Math.cos(wx.al)
 const item=objectAnchor(plan,surfaces(plan).roof,{kind:'chimney',w:1,d:.3,scale:1,variant:0},-.352,at)
 plan.scenery.push(item)
 assert.equal(problems(plan).msg,'')
 assert.ok(!objectIssue(plan,item,footprint,0))
 const node=scenery(new Group(),item.kind,{tilt:45,variant:0,fixture:fixtureProfile(item,wx.al)})
 node.position.copy(item)
 const g={plan,dev:'solix',loc:0,cables:[1],built:[{model:'ulica',shade:0}]}
 g.retrofitPlan=newPanelPlan(g,'pitch',1)
 assert.ok(movePanel(g,0,0,0,0))
 const [o]=panelOffers(g,{towers:[{dev:'solix'}],left:1000000},1,g.retrofitPlan)
 assert.ok(o.ok)
 const order={...o,kind:'panel',model:'ulica',from:g.dev,connections:1,connected:0}
 g.retrofit={order,history:[]}
 const old=pvFrame(plan,0,null,createMount)
 old.b.position.copy(old.place);stage.add(old.b)
 session.scan()
 const rig=makeRetrofitScene(stage,g,{wx,roofWork:session,frames:[old],props:[{node}]})
 const obstacle=solid(node)
 let visible=0
 for(let k=0;k<=60;k++){
  Object.assign(order,{phase:'place',progress:k/60})
  rig.update(g)
  const f=rig.panels.frames[1],sheet=rig.root.getObjectByName('Zusatzmodul · '+f.a.model)
  if(sheet.parent.visible){
   visible++
   assert.ok(!contact(solid(sheet),obstacle),'chimney / module at '+k)
  }
  if(f.b.visible&&f.b.parent.visible)assert.ok(!contact(solid(f.b),obstacle),'chimney / support at '+k)
 }
 assert.ok(visible>5)
 rig.dispose();finish()
})

test('A 22 mm row gap on a steep roof clears the installed frame through final seating',t=>{
 t.after(labels())
 for(const [model,h] of [['ulica',1.762],['joly',1.96]])for(const tilt of [35,40,45]){
  const k=(h+.022)/2
  const plan={...defaultPlan('pitch'),tilt,count:1,depth:4.15,flow:1,model,layout:[{model,u:0,v:k,yaw:0}],scenery:[]}
  const {stage,session,finish,wx}=roof(plan)
  const g={plan,dev:'solix',loc:0,cables:[1],built:[{model,shade:0}]}
  g.retrofitPlan=newPanelPlan(g,'pitch',1)
  assert.ok(movePanel(g,0,0,-k,0))
  const [o]=panelOffers(g,{towers:[{dev:'solix'}],left:1000000},1,g.retrofitPlan)
  assert.ok(o.ok)
  const order={...o,kind:'panel',model,from:g.dev,connections:1,connected:0}
  g.retrofit={order,history:[]}
  const old=pvFrame(plan,0,null,createMount)
  old.b.position.copy(old.place);stage.add(old.b)
  const glass=panel(stage,old.a,true)
  glass.position.copy(old.center);glass.quaternion.copy(old.Q)
  const obstacle=solid(glass)
  session.scan()
  const rig=makeRetrofitScene(stage,g,{wx,roofWork:session,frames:[old]})
  for(let a=775;a<=825;a++){
   Object.assign(order,{phase:'place',progress:a/1000})
   rig.update(g)
   const f=rig.panels.frames[1],sheet=rig.root.getObjectByName('Zusatzmodul · '+f.a.model)
   if(sheet.parent.visible){
    assert.ok(!contact(solid(sheet),obstacle),model+' frame '+a+' at '+tilt+'°')
   }
  }
  rig.dispose();finish()
 }
})

test('A chimney behind the nominal close-up still clears the fitted retrofit camera',t=>{
 t.after(labels())
 const tilt=20,x=.93
 const model='joly',qty=2,depth=4
 const plan={...defaultPlan('pitch'),tilt,count:1,width:7,depth,flow:1,model,layout:[{model,u:-2.312,v:0,yaw:0}],scenery:[]}
 const {stage,session,finish,wx,slope,normal}=roof(plan)
 const dir=hookView(normal)
 const q=(x-.122)/dir.x
 const at=depth/2+.24+.49+.134-(.148*normal.z+q*dir.z+wx.run/2)/Math.cos(wx.al)
 const item=objectAnchor(plan,surfaces(plan).roof,{kind:'chimney',w:.3,d:.5,scale:1,variant:0},x,at)
 plan.scenery.push(item)
 assert.equal(problems(plan).msg,'')
 assert.ok(!objectIssue(plan,item,footprint,0))
 const node=scenery(new Group(),item.kind,{tilt,variant:0,fixture:fixtureProfile(item,wx.al)})
 node.position.copy(item);node.scale.setScalar(item.scale);node.updateWorldMatrix(true,true)
 const g={plan,dev:'solix',loc:0,cables:[1],built:[{model,shade:0}]}
 g.retrofitPlan=newPanelPlan(g,'pitch',qty)
 assert.ok(movePanel(g,0,0,0,0))
 assert.ok(movePanel(g,1,-1.156,0,0))
 const [o]=panelOffers(g,{towers:[{dev:'solix'}],left:1000000},qty,g.retrofitPlan)
 assert.ok(o.ok)
 const order={...o,kind:'panel',model,from:g.dev,connections:qty,connected:0}
 g.retrofit={order,history:[]}
 const old=pvFrame(plan,0,null,createMount)
 old.b.position.copy(old.place);stage.add(old.b)
 session.scan()
 const rig=makeRetrofitScene(stage,g,{wx,roofWork:session,frames:[old],props:[{node}]})
 Object.assign(order,{phase:'place',progress:.52*hookIntro/placementDuration(qty,'pitch')})
 for(const viewport of [undefined,[.025,.105,.975,.78]]){
  const {eye,target}=rig.update(g,16/9,41,viewport)
  const f=rig.panels.frames[1],point=f.hooks.localToWorld(new Vector3(...roofHookPoints(f.hooks)[0]))
  const caster=new Raycaster()
  const ray=(from,to)=>{
   caster.set(from,to.clone().sub(from).normalize())
   caster.far=from.distanceTo(to)
   caster.near=.038
   return caster.intersectObject(node,false).length||caster.intersectObject(node,true).length
  }
  assert.equal(ray(eye,target),0)
  assert.equal(ray(eye,point),0)
 }
 rig.dispose();finish()
})
