import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Box3,Raycaster,Vector3} from 'three'
import {defaultPlan,device,PROJECTS} from '../src/rules.js'
import {ensure,footprint} from '../src/layout.js'
import {surfaces,defaultAnchor} from '../src/surfaces.js'
import {placementIssue} from '../src/parcel.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {retrofitPack,retrofitHub} from '../src/retrofit-parts.js'
import {normalizeSpatial,spatialFromGame} from '../src/lab-spatial.js'
import {makeLabHardware} from '../src/lab-hardware.js'

const specs=[
 ['solix','bp2700',5,'solix4','dock'],['solix','bp5000',1,'solix','dock'],
 ['solix4','bp5000',5,'solix4','dock'],['solix4','bp2700',1,'solix','dock'],
 ['eco5','stream5000',2,'eco5','gateway'],['eco',null,0,'eco','cable'],
 ['hiX','hb4020s',3],['hiAC','hb4020s',3],['zen','ab2000l',5]
]
function scenario([dev,pack,count,other,hub],site='pitch',loc=1){
 const plan={...defaultPlan(site),flow:1,scenery:[]}
 ensure(plan)
 const built=plan.layout.map(x=>({model:x.model}))
 const history=Array.from({length:count},()=>({kind:'pack',pack}))
 const cables=[4,1,3,2].slice(0,built.length)
 if(hub)history.push({kind:'parallel',dev:other,hub,hosts:cables.map((_,i)=>i%2)})
 return {plan,dev,loc,built,cables,retrofit:{v:1,history},ac:true}
}
const near=(a,b)=>assert.ok(Math.abs(a-b)<.000002,a+' vs '+b)
const same=(a,b)=>near(new Vector3().copy(a).distanceTo(b),0)
test('STREAM 5000 casing, feet, expansion height, four rear sockets and grid lead agree with the portable scene',()=>{
 for(const count of [0,1,2])for(const paired of [false,true])for(const loc of [1,2,3]){
  const g=scenario(['eco5','stream5000',count,...(paired?['eco5','gateway']:[])],'pitch',loc)
  const frames=surfaces(g.plan)
  if(loc===3)g.custom={...defaultAnchor(g.plan,frames.floor0,device(g.dev)),yaw:71}
  const d=installedDevice(g),{pose}=installedPose(g,frames,d),s=spatialFromGame(g)
  const hw=makeLabHardware({b:{id:'stream5000'},integrated:true,units:count?{stream5000ext:count}:{}})
  try{
   const {size,ports}=hw.battery.userData,expected=.489+count*.519
   near(size.x,.295);near(size.y,expected);near(size.z,.298)
   near(s.battery.h,expected);near(s.battery.w,.295);near(s.battery.d,.298)
   if(paired)near(s.rig.second.h,.489)
   const terminal=(unit,point)=>new Vector3(...point).applyQuaternion(pose.q).add(unit)
   for(const [i,n] of g.cables.entries()){
    const second=paired&&i%2===1,unit=second?s.rig.second:s.battery
    const pt=terminal(unit,ports['pv'+(n-1)])
    if(second)pt.y-=count*.519
    same(pt,pose.port(n-1))
    const wire=s.wires.find(w=>w.index===i)
    same(wire.points.at(-1),pt)
    assert.ok(new Vector3().copy(wire.points.at(-2)).sub(pt).dot(pose.facing)<-.001)
   }
   if(!paired)same(pose.ac,terminal(s.battery,ports.ac))
   else same(pose.ac,terminal(s.rig.box,retrofitHub('gateway').userData.ac))
  }finally{hw.dispose()}
 }
})
test('Pending purchases leave the installed equipment untouched. Dimensions match the cached geometry',()=>{
 for(const [id,kind,count] of specs){
  if(!count)continue
  const g=scenario([id,kind,0])
  g.retrofit.order={kind:'pack',pack:kind}
  assert.equal(installedDevice(g),device(id))
  const pack=retrofitPack(id,kind)
  const b=new Box3().setFromObject(pack)
  near(b.min.y,0);near(b.max.y,pack.userData.size.height)
 }
 for(const type of ['dock','gateway','cable']){
  const a=retrofitHub(type),b=retrofitHub(type)
  assert.notEqual(a,b);assert.equal(a.children[0].geometry,b.children[0].geometry)
  near(new Box3().setFromObject(a).min.y,0)
  assert.equal(!!a.userData.ac,type!=='cable')
 }
})
for(const [hub,count,w,h,d,pitch] of [
 ['dock',5,.429,.345,.1745,.181],['gateway',4,.4189,.2537,.110,.214]
])test(hub+' original control coordinates still hit each physical socket',()=>{
 const group=retrofitHub(hub)
 group.updateMatrixWorld(true)
 const {size,ports}=group.userData
 near(size.width,w+.002);near(size.height,h);near(size.depth,d+.036)
 assert.equal(Object.keys(ports).length,count)
 for(const [i,key] of ['left','grid','right','third','fourth'].slice(0,count).entries()){
  const tip=new Vector3((i-(count-1)/2)*w*pitch,h*.246,(d+.036)/2)
  same(new Vector3(...ports[key]),tip)
  const origin=tip.clone().add(new Vector3(0,0,.03))
  const ray=new Raycaster(origin,new Vector3(0,0,-1),0,.04)
  const hit=ray.intersectObject(group,true)[0]
  assert.ok(hit,key)
  same(hit.point,tip)
 }
})
test('All installed towers fit their site after a reload without overwriting a saved custom location',t=>{
 let tested=0,pairs=0
 for(const {id} of PROJECTS)for(const def of specs)for(const loc of [0,1,2,3]){
  const g=scenario(def,id,loc)
  const faces=surfaces(g.plan)
  if(loc===3)g.custom={...defaultAnchor(g.plan,faces.balcony||faces.rearRoof||faces.roof,device(g.dev)),yaw:30}
  const original=JSON.stringify(g),d=installedDevice(g)
  const {pose,anchor}=installedPose(g,faces,d)
  assert.equal(placementIssue(g.plan,anchor,d,footprint,faces),'',id+'/'+def+'/'+loc)
  const {first,second,hub}=d.rig
  if(second){
   near(first.at.y,second.at.y)
   assert.ok(first.at.x+first.size.width/2<second.at.x-second.size.width/2)
   if(hub)near(hub.position.y,first.at.y)
   pairs++
  }
  for(const [i,n] of g.cables.entries()){
   const head=second&&i%2?second:first
   same(pose.port(n-1),pose.local(head.pv[n-1].clone().add(head.at)))
  }
  assert.equal(JSON.stringify(g),original)
  same(installedPose(JSON.parse(original),faces).pose.ac,pose.ac)
  tested++
 }
 t.diagnostic(tested+' placements, '+pairs+' parallel installations')
})
test('The portable survey keeps both actual tower bases, hub, assigned DC and grid connections',()=>{
 for(const def of specs){
  const g=scenario(def,'pitch',3)
  const faces=surfaces(g.plan)
  g.custom={...defaultAnchor(g.plan,faces.floor0,device(g.dev)),yaw:63}
  const d=installedDevice(g),{pose}=installedPose(g,faces,d)
  const s=spatialFromGame(g),{first,second,hub}=d.rig
  assert.deepEqual(normalizeSpatial(JSON.parse(JSON.stringify(s))),s)
  assert.equal(s.rig.primary,g.dev)
  assert.equal(s.rig.count,def[2])
  assert.equal(s.rig.pack,def[1])
  same(s.battery,pose.local(first.at.clone()))
  if(second)same(s.rig.second,pose.local(second.at.clone()))
  if(hub)same(s.rig.box,pose.local(hub.position.clone()))
  assert.equal(s.wires.length,g.plan.layout.length+1)
  for(const w of s.wires){
   if(w.kind==='ac')same(w.points[0],pose.ac)
   else same(w.points.at(-1),pose.port(g.cables[w.index]-1))
  }
  if(g.dev==='hiAC')assert.ok(s.device.y>s.battery.y+s.battery.h)
  const invalid=normalizeSpatial({...s,rig:{...s.rig,count:999,spare:'anything'}})
  assert.ok(!invalid.rig)
 }
})
