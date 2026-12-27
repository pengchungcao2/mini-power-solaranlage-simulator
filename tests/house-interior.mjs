import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,Group,PerspectiveCamera,Raycaster,Vector3} from 'three'
import {defaultPlan} from '../src/rules.js'
import {HOUSE_TYPES,setHouse} from '../src/house-types.js'
import {editHouse,housePresets,resetHouseDesign} from '../src/house-design.js'
import {doorRect,enterHome,floorSize,roomsFor,watts} from '../src/room-plan.js'
import {shellMetrics,insideFloors,interiorPlan} from '../src/surfaces.js'
import {newObject} from '../src/parcel.js'
import {houseView} from '../src/house-camera.js'
import {floorFinishes,wallFinishes,interiorFinish} from '../src/house-finishes.js'

// Only asset URLs are replaced. Exercise the real compiled three.js meshes
// and their packed transforms without a WebGL context or browser.
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {makeHouseInterior}=await import('../src/house-interior.js')
const {makeAtelier,equipmentStorey}=await import('../src/atelier3d.js')
const {panel,editHome}=await import('../src/home-editor.js')
const {clean}=await import('../src/art.js')
hooks.deregister()
const near=(a,b)=>assert.ok(Math.abs(a-b)<.00001,a+' / '+b)
const family=()=>setHouse(defaultPlan('pitch'),'family')
function transforms(root){
 const result=[]
 root.traverse(node=>{
  if(node.userData.furnishing)result.push([node.userData.furnishing,...node.getWorldPosition(new Vector3()).toArray(),node.rotation.y])
 })
 return result
}

test('Four editable homes, every template and storey use identical positions in preview and operation',()=>{
 for(const home of HOUSE_TYPES)for(const preset of housePresets){
  const p=setHouse(defaultPlan(home.site),home.id),d=resetHouseDesign(p,preset.id),wx=shellMetrics(p)
  for(let level=0;level<d.levels.length;level++){
   const before=JSON.stringify(p),preview=new Group(),running=new Group()
   const view=makeHouseInterior(preview,p,level),state={level,minute:720},pins=[]
   const live=makeHouseInterior(running,p,level,null,state,n=>{pins.push(n)})
   assert.equal(JSON.stringify(p),before)
   assert.deepEqual(view.center,live.center)
   near(view.span,wx.bw);near(view.run,wx.extent)
   near(view.center.y-.72,home.id==='apartment'?wx.deckY:.24+level*wx.floorRise)
   near(view.center.z,-wx.extent/2)
   const onFloor=d.home.filter(a=>a.level===level)
   const poses=transforms(preview)
   assert.deepEqual(poses,transforms(running))
   assert.equal(poses.length,onFloor.length)
   assert.deepEqual(pins,onFloor.filter(watts).map(a=>d.home.indexOf(a)+1))
   for(const [id,x,y,z,angle] of poses){
    const item=onFloor.find(a=>a.id===id)
    near(x,item.x/100);near(y,view.center.y-.72);near(z,item.z/100+view.center.z)
    near(angle,-Math.PI*item.turn/2)
   }
   const bounds=new Box3().setFromObject(preview)
   for(const [w,h,rect] of [[1440,900,[.63,.18,.99,.96]],[390,844,[.01,.15,.99,.61]]]){
    const camera=new PerspectiveCamera(42,w/h,.038,240)
    const shot=houseView(wx,view,rect,camera)
    camera.position.copy(shot.eye);camera.lookAt(shot.center)
    camera.setViewOffset(w,h,-w*shot.x,h*shot.y,w,h);camera.updateMatrixWorld()
    for(const x of [bounds.min.x,bounds.max.x])for(const y of [bounds.min.y,bounds.max.y])for(const z of [bounds.min.z,bounds.max.z]){
     const v=new Vector3(x,y,z).project(camera)
     assert.ok((v.x+1)/2>=rect[0]&&(v.x+1)/2<=rect[2]&&(1-v.y)/2>=rect[1]&&(1-v.y)/2<=rect[3])
    }
   }
   let disposed=false
   preview.getObjectByName('Boden · Eiche').geometry.addEventListener('dispose',()=>{disposed=true})
   clean(preview);clean(running);assert.ok(disposed)
  }
 }
})

test('Equipment placement shows the selected whole storey on desktop and phone, without the roof props',()=>{
 for(const home of HOUSE_TYPES){
  const plan=setHouse(defaultPlan(home.site),home.id)
  // An old plan should not acquire a permanent design just for the preview.
  if(home.id!=='bungalow')resetHouseDesign(plan,'default')
  const design=interiorPlan(plan),wx=shellMetrics(plan)
  plan.scenery=['skylight','chimney'].map(kind=>({...newObject(plan,kind),w:kind==='chimney'?.48:2.22,d:kind==='chimney'?1.81:.68}))
  const before=JSON.stringify(plan)
  for(const face of insideFloors(plan,wx)){
   const storey=new Group(),view=equipmentStorey(storey,plan,face)
   near(view.span-.4,face.width)
   near(view.run-.4,face.height)
   near(view.center.y-.72,face.origin.y)
   near(view.center.z,face.origin.z)
   const onFloor=design.home.filter(a=>a.level===face.level)
   assert.deepEqual(transforms(storey).map(a=>a[0]),onFloor.map(a=>a.id))
   assert.ok(storey.getObjectByName('Grundriss · '+design.levels[face.level].label))
   for(const [w,h,left,bottom] of [[1366,768,459,699],[390,844,8,431]]){
    const camera=new PerspectiveCamera(42,w/h,.038,240)
    const scene=new Group(),kit=new Group()
    const A=makeAtelier({scene,camera,canvas:{clientWidth:w,clientHeight:h},kit,setCam(eye,center,x,y){
     camera.position.copy(eye);camera.lookAt(center)
     camera.setViewOffset(w,h,-w*x,h*y,w,h);camera.updateMatrixWorld()
    }})
    const g={plan,dev:'hms4',phase:'place'}
    A.prepare(g,{wx},true)
    assert.equal(A.props.length,2)
    assert.ok(A.scenery.visible)
    A.faceCamera(face)
    assert.equal(A.section,face.id)
    assert.equal(A.scenery.visible,false)
    for(const x of [-1,1])for(const z of [-1,1])for(const y of [0,wx.floorRise]){
     const q=face.origin.clone().add(new Vector3(x*view.span/2,y,z*view.run/2)).project(camera)
     const a=(1+q.x)*w/2,b=(1-q.y)*h/2
     assert.ok(a>=left&&a<w&&b>=105&&b<=bottom,[home.id,w,h,a,b])
    }
    A.prepare(g,{wx},true)
    assert.ok(A.scenery.visible)
    clean(scene);clean(kit)
   }
   clean(storey)
  }
  assert.equal(JSON.stringify(plan),before)
 }
})

test('A reversed partition leaves the full doorway open, with solid wall on both sides',()=>{
 for(const rotate of [true,false]){
  const p=family(),d=resetHouseDesign(p,'empty')
  const coords=rotate?{z1:250,z2:-250,x1:0,x2:0}:{x1:250,x2:-250,z1:0,z2:0}
  const wall=editHouse(d,0,{kind:'wall',...coords})
  assert.ok(wall.ok,wall.reason)
  const door=editHouse(d,0,{kind:'door',wall:wall.id,width:90,offset:175})
  assert.ok(door.ok,door.reason)
  const w=d.levels[0].walls[0],[x,z]=doorRect(w,w.doors[0])
  const scene=new Group(),{center}=makeHouseInterior(scene,p,0,{kind:'door',id:door.id})
  scene.updateMatrixWorld(true)
  for(const off of [-1,-.44,0,.44,1]){
   const origin=center.clone().add(new Vector3(x/100+(rotate?-.2:off),-.28,z/100+(rotate?off:-.2)))
   const ray=new Raycaster(origin,rotate?new Vector3(1,0,0):new Vector3(0,0,1),0,.4)
   assert.equal(ray.intersectObject(scene,true).length>0,Math.abs(off)>.45)
  }
  assert.ok(scene.getObjectByName('Durchgang · '+door.id))
  clean(scene)
 }
})

test('Finish controls select both stone and timber. Running furniture map uses the resized floor and labels',()=>{
 const p={...family(),houseWidth:13.21,houseDepth:12.41}
 const d=resetHouseDesign(p,'studio'),state={view:'inside',level:0,minute:720}
 enterHome(state,p)
 const [w,h]=floorSize(state.home),count=roomsFor(state.home,0).length
 assert.match(panel(state,p),new RegExp(count+' Zimmer'))
 editHome(state,p,'move')
 assert.ok(panel(state,p).includes('viewBox="0 0 '+w+' '+h+'"'))
 assert.ok(panel(state,p).includes('#ffb95d'))
 for(const [i,floor] of floorFinishes.entries()){
  const wall=wallFinishes[i]
  Object.assign(d.finish,{floor:floor.id,wall:wall.id})
  const group=new Group()
  makeHouseInterior(group,p,0)
  const surface=group.getObjectByName('Boden · '+floor.name)
  assert.equal(surface.material.userData.floorFinish,['stone','slate'].includes(floor.id)?'tile':'plank')
  assert.equal(surface.material.color.getHexString(),floor.color.slice(1))
  let painted=false
  group.traverse(o=>{if(o.material?.color.getHexString()===wall.color.slice(1))painted=true})
  assert.ok(painted)
  clean(group)
 }
 Object.assign(d.finish,{wall:'constructor',floor:'__proto__'})
 assert.deepEqual(interiorFinish(p),{floor:floorFinishes[0],wall:wallFinishes[0]})
})
