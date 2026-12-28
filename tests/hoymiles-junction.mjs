// The interactive terminal plane is a separate installation accessory.
// Run with node --test tests/hoymiles-junction.mjs.
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Raycaster,Vector3,Box3,Group} from 'three'
import {defaultPlan,device} from '../src/rules.js'
import {map0Devices} from '../src/huawei-map0.js'

const hooks=registerHooks({load(url,c,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,c)
}})
const {equipment,unpackedEquipment,cradle}=await import('../src/equipment.js')
const {housing,surfaces,shellMetrics,defaultAnchor}=await import('../src/surfaces.js')
const {installedDevice,installedPose}=await import('../src/retrofit-layout.js')
const {buildInstalled}=await import('../src/retrofit-hardware.js')
const {outletWorld}=await import('../src/ac-outlet.js')
const {wiring}=await import('../src/wiring.js')
const {drawCable}=await import('../src/cable-visual.js')
const {storeyRuns}=await import('../src/location.js')
const {ensure}=await import('../src/layout.js')
hooks.deregister()

const fixture='Installation · PV + AC'
const terminals=key=>[...Array.from({length:4},(_,j)=>key.port(j)),key.ac]
for(const id of ['hiX','hit10','hit12','hit15','hit20','hit10b','hit12b','hit15b','hit20b']){
 test(id+' connects the original targets to a separate harness',()=>{
  const d=device(id),shape=housing(d),group=equipment(null,d)
  const original=unpackedEquipment(null,device(id.replace(/b$/,'')))
  const rail=group.getObjectByName(fixture),body=group.children[0]
  assert(rail)
  assert(!original.getObjectByName(fixture))
  assert.deepEqual(body.userData.size,original.children[0].userData.size)
  group.updateMatrixWorld(true)
  const bounds=new Box3().setFromObject(rail)
  assert(bounds.min.y>=-shape.height/2-.00001,'harness enters the shelf')
  for(const p of terminals(shape)){
   const ray=new Raycaster(p.clone().add(new Vector3(0,0,.03)),new Vector3(0,0,-1))
   const hit=ray.intersectObject(group)[0]
   assert(hit&&hit.object.parent===rail&&hit.point.distanceTo(p)<.00001)
   const face=group.children.filter(c=>c!==rail)
   const cover=ray.intersectObjects(face)[0]
   assert(cover&&cover.point.z<=shape.front+.005,'plug grown out of the cover')
   // Between the detachable terminal and the housing there must be air.
   const probe=new Raycaster(new Vector3(p.x,p.y,shape.front+.006),new Vector3(0,0,1),0,.005)
   assert.equal(probe.intersectObject(rail).length,0)
  }
  // Check that the loose ends actually touch the manufacturer's sockets.
  const source=name=>new Vector3(...body.userData.ports[name]).add(body.position)
  const pv=source('pv'),anchors=[source('ac')]
  if(id==='hiX'){
   for(let j=0;j<4;j++)for(const p of [0,1])
    anchors.push(pv.clone().add(new Vector3(0,p*.022,j*.034+p*.008)))
  }else anchors.push(pv,pv.clone().add(new Vector3(0,0,-.061)))
  for(const target of anchors){
   const v=new Vector3()
   const connected=rail.children.some(mesh=>{
    const a=mesh.geometry.attributes.position
    for(let i=0;i<a.count;i++)if(v.fromBufferAttribute(a,i).distanceTo(target)<.008)return true
    return false
   })
   assert(connected,'no tail at '+target.toArray())
  }
 })
}
test('HiBattery AC keeps the four PV connections at the paired HMS',()=>{
 const kit=equipment(null,device('hiAC'))
 assert(!kit.getObjectByName(fixture))
 assert(kit.getObjectByName('HMS · MC4 + AC'))
})

test('HMS jumper and grid lead seat on separate HiBattery sockets, including raised and rotated heads',()=>{
 const plan={...defaultPlan('pitch'),flow:1,scenery:[],count:4}
 ensure(plan)
 const wx=shellMetrics(plan),faces=surfaces(plan,wx),socket=outletWorld(plan,wx).point
 // The first and last circular sections of the actual drawn AC jacket.
 function centre(mesh,last=false){
  const {attributes,userData}=mesh.geometry,v=new Vector3()
  const start=last?(userData.sections-1)*12:0
  for(let i=0;i<12;i++)v.add(new Vector3().fromBufferAttribute(attributes.position,start+i))
  return v.divideScalar(12)
 }
 const same=(a,b)=>assert.ok(a.distanceTo(b)<.000002,a.toArray()+' vs '+b.toArray())
 for(const count of [0,1,2,3])for(const loc of [0,1,2,3]){
  const history=Array.from({length:count},()=>({kind:'pack',pack:'hb4020s'}))
  const g={plan,dev:'hiAC',loc,cables:[1,2,3,4],ac:true,retrofit:{history}}
  if(loc===3)g.custom={...defaultAnchor(plan,faces.floor0,device(g.dev)),yaw:63}
  const d=installedDevice(g),{pose,anchor}=installedPose(g,faces,d)
  const unit=buildInstalled(new Group(),d)
  unit.position.copy(pose.center);unit.quaternion.copy(pose.q);unit.updateMatrixWorld(true)
  const body=unit.getObjectByName('Lab · '+d.short)
  const terminal=k=>new Vector3(...body.userData.ports[k]).applyMatrix4(body.matrixWorld)
  const loom=wiring(g,wx,[],socket,pose,anchor,d),path=loom.run('ac')
  assert.ok(path.available)
  same(path.pts[0],pose.ac)
  const saved=JSON.stringify(path.pts),render=new Group()
  const grid=drawCable(render,path,'ac',{plan,wx})
  const jumper=render.getObjectByName('HMS · HiBattery AC')
  same(centre(grid),terminal('ac'))
  same(centre(grid,true),socket)
  same(centre(jumper),pose.ac)
  same(centre(jumper,true),terminal('offGrid'))
  assert.equal(JSON.stringify(path.pts),saved)
  if(loc===3){
   const runs=storeyRuns(path,faces.floor0,wx.floorRise)
   assert.equal(runs.filter(r=>r.hiAC).length,1)
   assert.equal(runs[0].hiAC,path.hiAC)
   const [via,home]=drawCable(new Group(),runs[0],'ac',{plan,wx}).hiACPaths
   same(via[0],pose.ac)
   same(via.at(-1),terminal('offGrid'))
   same(home[0],terminal('ac'))
  }
 }
})

const framed=['hiAC','hit10b','hit12b','hit15b','hit20b','huawei15b',
 ...map0Devices.filter(d=>d.batteryName).map(d=>d.id)]
for(const id of framed){
 test(id+' mounting frame clears the battery and reaches both inverter pads',()=>{
  const d=device(id),[,h]=d.size
  const scene=equipment(null,d)
  const frame=scene.children.find(c=>c.name.startsWith('Montagerahmen · '))
  const battery=scene.children.find((c,i)=>i>0&&c.isGroup&&c!==frame&&c.name!==fixture)
  assert.ok(frame&&battery)
  scene.updateMatrixWorld(true)
  const inv=scene.children[0],hms=id==='hiAC'
  const floor=-h/2,stand=new Box3().setFromObject(frame,true)
  const box=new Box3().setFromObject(battery,true)
  assert.ok(Math.abs(stand.min.y-floor)<.0001)
  frame.traverse(part=>{
   if(!part.isMesh)return
   const pos=part.geometry.attributes.position
   for(let i=0;i<pos.count;i++){
    const p=new Vector3().fromBufferAttribute(pos,i).applyMatrix4(part.matrixWorld)
    if(p.y<=box.max.y)assert.ok(p.z<box.min.z,'support inside battery')
   }
  })
  for(const s of [-1,1]){
   const x=s*(hms?.07323:.157)
   for(const y of hms?[.352]:[h/2-.095,h/2-.243]){
    const ray=(root,z,direction,dx=0)=>new Raycaster(new Vector3(x+dx,y,z),new Vector3(0,0,direction))
     .intersectObject(root,true)[0]?.point.z
    // HMS has a slotted backplate. Probe immediately beside the hole.
    const inset=hms?.007:0
    const a=ray(frame,.5,-1,inset),b=ray(inv,-.5,1,inset)
    assert.ok(Math.abs(a-b)<.0005,'pad and case: '+a+' / '+b)
   }
  }
 })
}

test('Installed feet meet the wall carrier and the open stands clear bottom cables',()=>{
 const plan={...defaultPlan('pitch'),flow:1,scenery:[],count:12}
 ensure(plan)
 const faces=surfaces(plan,shellMetrics(plan))
 function build(dev,face,count=0){
  const history=Array.from({length:count},()=>({kind:'pack',pack:'hb4020s'}))
  const g={plan,dev,loc:3,cables:[1,2,3,4],ac:true,retrofit:{history}}
  const d=installedDevice(g)
  g.custom=defaultAnchor(plan,faces[face],d)
  const {pose,anchor}=installedPose(g,faces,d)
  assert.equal(anchor.face,face)
  const unit=buildInstalled(new Group(),d),stand=cradle(new Group(),pose)
  unit.updateMatrixWorld(true)
  stand.updateMatrixWorld(true)
  return {unit,stand,pose}
 }
 // Probe both surfaces from 1 mm away, including the instanced carrier.
 function contact(id,upper,lower,x,y,z){
  const surface=(object,dir)=>new Raycaster(new Vector3(x,y-dir*.001,z),
   new Vector3(0,dir,0),0,.002).intersectObject(object,true)[0]?.point.y
  for(const a of [surface(upper,1),surface(lower,-1)])
   assert.ok(Math.abs(a-y)<.00001,id+' contact '+[x,y,z]+' vs '+a)
 }
 for(const id of framed)for(const count of id==='hiAC'?[0,1,2,3]:[0]){
  const {unit,stand,pose}=build(id,'wall',count)
  const {width:w,depth:d,height:h}=pose.size,hms=id==='hiAC',hit=id.startsWith('hit')
  const wall=pose.at.clone().sub(pose.center).dot(pose.facing),floor=-h/2-.006
  const bounds=new Box3().setFromObject(unit,true)
  assert.ok(bounds.min.z>=wall&&Math.abs(bounds.min.y-floor)<.00001,id)
  for(const s of [-1,1]){
   const y=floor+count*.275,x=s*(hms?.07323:.157),z=-d/2-.016
   contact(id,unit,stand,x,y,z)
   if(count)contact(id,stand,stand,x,floor,z)
   else for(const t of [-1,1])
    contact(id,unit,stand,s*(hms?w*.372:hit?.57*.345:.2),floor,t*(hms?.065:d*.30))
  }
 }
 const bare=['bdm600x','huawei15',...map0Devices.filter(d=>!d.kwh).map(d=>d.id)]
 for(const id of bare)for(const face of ['ground','wall','roof']){
  const {unit,stand,pose}=build(id,face),nep=id==='bdm600x'
  const {depth:d,height:h}=pose.size,floor=-h/2-pose.base
  for(const s of [-1,1])for(const y of nep?[-.04,.057]:[h/2-.095,h/2-.243]){
   // Probe the NEP hanging plate alongside the bolt slot.
   const x=s*(nep?(y>0?.04775:.04075):.157)
   const seat=(obj,dir)=>new Raycaster(new Vector3(x,y,-dir*.4),
    new Vector3(0,0,dir)).intersectObject(obj,true)[0]?.point.z
   assert.ok(Math.abs(seat(unit,1)-seat(stand,-1))<.00001,id+' '+face+' rear pad')
  }
  if(pose.back)continue
  const bottom=new Box3().setFromObject(unit,true).min.y
  assert.ok(bottom>floor+.005,id+' lowest cable')
  assert.ok(Math.abs(new Box3().setFromObject(stand,true).min.y-floor)<.00001,id+' skid')
  for(const s of [-1,1])contact(id,stand,stand,s*(nep?.04075:.157),-h/2-(nep?0:.068),-d/2-.018)
  // The actual cable bundle must have a clear path to the floor.
  for(const x of (nep?[.056,-.103]:[id==='huawei15'?-.136:-.1571,pose.size.ac.x])){
   const p=new Vector3(x,floor-.001,nep?0:.018)
   const ray=new Raycaster(p,new Vector3(0,1,0),0,.12)
   assert.equal(ray.intersectObject(stand,true).length,0,id+' blocked cable')
  }
 }
})
