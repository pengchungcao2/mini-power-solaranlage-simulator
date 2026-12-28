import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group,Matrix4,Raycaster,Vector3} from 'three'
import {defaultPlan} from '../src/rules.js'
import {setHouse} from '../src/house-types.js'
import {surfaces,fixedAnchor,deviceAnchor,machinePose,shellMetrics,tileSeat} from '../src/surfaces.js'
import {installedDevice,terminalPose} from '../src/retrofit-layout.js'
import {maxTerminals,maxFeet,maxCase,maxPitch} from '../src/solarbank-max.js'
import {maxStand,maxMount} from '../src/max-stand.js'
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {cradle}=await import('../src/equipment.js')
hooks.deregister()

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-6,x+' vs '+y)
const tower=(plan,n)=>installedDevice({plan,dev:'sbmax',
 retrofit:{history:n?[{kind:'pack',pack:'bp7000',quantity:n}]:[]}})
const V=(...a)=>new Vector3(...a)
function vertices(root,visit){
 const t=new Matrix4()
 root.traverse(o=>{
  if(!o.isMesh)return
  const pos=o.geometry.attributes.position
  for(let i=0;i<(o.isInstancedMesh?o.count:1);i++){
   if(o.isInstancedMesh){o.getMatrixAt(i,t);t.premultiply(o.matrixWorld)}
   else t.copy(o.matrixWorld)
   for(let j=0;j<pos.count;j++)visit(V().fromBufferAttribute(pos,j).applyMatrix4(t))
  }
 })
}
function check(f,a,d,level){
 const pose=terminalPose(machinePose(f,a,d),d),start=pose.center.clone()
 const g=cradle(new Group(),pose)
 g.updateMatrixWorld(true)
 const {ac,pv}=maxTerminals('sbmax',d.rig?.first.packCount??0)
 const y=-pose.size.height/2,stand=maxStand(pose),mount=maxMount(pose)
 assert.ok(stand,f.id+' '+JSON.stringify(a))
 near(pose.center.distanceTo(start),0)
 const socket=([x,h,z])=>pose.local(V(x,h+y,z))
 near(socket(ac).distanceTo(pose.ac),0)
 pv.forEach((v,i)=>near(socket(v).distanceTo(pose.port(i)),0))
 // Neither the underside of the shoes nor a corner of the canted pads
 // may cut into a floor or pass below the tops of the roof tiles.
 let contact=Infinity
 vertices(g,v=>{
  const pt=pose.local(v.clone())
  const gap=pose.vertical?pt.y-level:pt.sub(V().copy(a)).dot(f.normal)-(f.tilt?tileSeat:0)
  contact=Math.min(contact,gap)
  // Only the two metal tongues can reach inside the box envelope.
  // They fit above the deck sheet and below the 5 mm rubber feet.
  const h=v.y-y,rear=.175-(h<mount.packs*maxPitch?maxCase.bp7000[2]:maxCase.sbmax[2])
  if(h>1e-6&&v.z>=rear-1e-6)assert.ok(mount.anchors.some(a=>h>=a-.000401&&h<=a+.004601)&&
   Math.abs(v.x)<.2715&&v.z<0,'frame intersects housing '+JSON.stringify(v))
 })
 near(contact,0)
 // Probe the actual pair of bolt heads at each specified height.
 for(const anchor of mount.anchors)for(const side of [-1,1]){
  const ray=new Raycaster(V(side*.238,y+anchor+.054,-.179),V(0,0,-1))
  near(ray.intersectObject(g,true)[0]?.point.z,-.196)
 }
 // Trace actual batched geometry. Each of the four case feet sits on
 // a runner and each of the four frame shoes touches its support plane.
 for(const side of [-1,1])for(const inset of maxFeet.fromFront){
  const ray=new Raycaster(V(side*maxFeet.side,y+.002,maxCase.sbmax[2]/2-inset),V(0,-1,0))
  near(ray.intersectObject(g,true)[0]?.point.y,y)
 }
 for(const foot of stand.feet){
  const ray=new Raycaster(V(foot.x,foot.y-.001,foot.z),V(0,1,0))
  near(ray.intersectObject(g,true)[0]?.point.y,foot.y)
 }
}
test('MAX wall presets are supported on the planting bed or balcony surface',()=>{
 const p=setHouse(defaultPlan('pitch'),'family'),frames=surfaces(p)
 for(const n of [0,1]){
  const d=tower(p,n)
  for(const id of [0,1])check(frames.wall,fixedAnchor(p,frames,id,d),d,.029)
 }
 const b=setHouse(defaultPlan('balcony'),'apartment'),{wall}=surfaces(b),d=tower(b,0)
 const level=shellMetrics(b).deckY+.004
 check(wall,deviceAnchor(b,wall,d,1.67,level+.42-wall.origin.y),d,level)
 const high=deviceAnchor(b,wall,d,1.67,level+2-wall.origin.y)
 assert.equal(maxStand(machinePose(wall,high,d)),null)
})
test('Dedicated wall base reaches the façade, all four feet and both BP7000 anchor points',()=>{
 const p=setHouse(defaultPlan('pitch'),'family'),{wall}=surfaces(p)
 for(let n=0;n<=3;n++){
  const d=tower(p,n),a=deviceAnchor(p,wall,d,1.15,4-wall.origin.y)
  const pose=terminalPose(machinePose(wall,a,d),d),y=-pose.size.height/2
  const m=maxMount(pose)
  assert.ok(m.supported&&m.type==='wall'&&!m.stand)
  const g=cradle(new Group(),pose)
  g.updateMatrixWorld(true)
  const rear=-pose.size.depth/2-m.wallGap
  vertices(g,v=>assert.ok(v.z>=rear-1e-6&&v.y>=y-.025001))
  for(const s of [-1,1]){
   for(const inset of maxFeet.fromFront){
    const ray=new Raycaster(V(s*maxFeet.side,y+.002,maxCase.sbmax[2]/2-inset),V(0,-1,0))
    near(ray.intersectObject(g,true)[0]?.point.y,y)
   }
   const base=new Raycaster(V(s*.272,y+.196,rear-.005),V(0,0,1))
   near(base.intersectObject(g,true)[0]?.point.z,rear)
   if(n){
    const bolt=new Raycaster(V(s*.210,y+n*maxPitch+.054,-.179),V(0,0,-1))
    near(bolt.intersectObject(g,true)[0]?.point.z,rear+.010)
   }
  }
 }
})
test('MAX and BP7000 stay level on both roof pitches, flat roofs, yards and rotated indoor floors',()=>{
 for(const [site,house] of [['pitch','family'],['flat','bungalow']]){
  const p=setHouse(defaultPlan(site),house),frames=surfaces(p)
  for(const n of [0,1,5]){
   const d=tower(p,n)
   for(const id of ['roof','rearRoof','floor0','floor1','ground','yardRight']){
    const f=frames[id]
    if(!f)continue
    for(const yaw of f.tilt?[0]:[0,45,90,225])check(f,deviceAnchor(p,f,d,0,0,yaw),d)
   }
  }
 }
})
