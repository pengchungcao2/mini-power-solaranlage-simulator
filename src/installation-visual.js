import * as T from 'three'
import {fasteningMotion} from './hardware.js'

const Z=new T.Vector3(0,0,1), Y=new T.Vector3(0,1,0)
const ink=new T.MeshBasicMaterial({color:0x151819})
const mint=new T.MeshBasicMaterial({color:0x44efd2})
const ochre=new T.MeshBasicMaterial({color:0xffbb39})
const plaster=new T.MeshStandardMaterial({color:0xe1d7c7,roughness:.92})
const mark=new T.TorusGeometry(.051,.0035,6,32)
const arrow=new T.ConeGeometry(.014,.036,10)
const dash=new T.CylinderGeometry(.0025,.0025,.132,7)
const chip=new T.IcosahedronGeometry(.0011,0)
const hole=new T.CircleGeometry(.0052,24)
const wall=new T.CircleGeometry(.014,24)
const crosshair=new T.BoxGeometry(.008,.00085,.00035)

// Each guide connects one actual bottom contact to the same contact in
// the moving assembly. This also handles two-module rails and rotated racks.
export function landingGuide(stage,seat,axis){
 const foot=new T.Mesh(mark,mint)
 foot.position.copy(seat).addScaledVector(axis,.004)
 foot.quaternion.setFromUnitVectors(Z,axis)
 const pointer=new T.Mesh(arrow,ochre),line=new T.Group()
 for(const y of [.29,.50,.71,.92]){
  const segment=new T.Mesh(dash,ochre)
  segment.position.y=y;line.add(segment)
 }
 stage.add(foot,pointer,line)
 const delta=new T.Vector3()
 return shift=>{
  const length=shift.length()
  foot.visible=length>.008
  pointer.visible=line.visible=length>.064
  if(!pointer.visible)return
  delta.copy(shift).normalize()
  line.position.copy(foot.position)
  line.scale.y=length
  line.quaternion.setFromUnitVectors(Y,delta)
  pointer.position.copy(foot.position).addScaledVector(delta,.023)
  pointer.quaternion.setFromUnitVectors(Y,delta.negate())
 }
}

function wallBore(stage,target,axis){
 const surface=new T.Group(),opening=new T.Mesh(hole,ink),cross=new T.Group()
 surface.quaternion.setFromUnitVectors(Z,axis)
 surface.position.copy(target).addScaledVector(axis,-.012)
 const backing=new T.Mesh(wall,plaster)
 backing.position.z=.00012;opening.position.z=.00037;cross.position.z=.00047
 const a=new T.Mesh(crosshair,ochre),b=a.clone()
 b.rotation.z=Math.PI/2;cross.add(a,b)
 surface.add(backing,opening,cross)
 const dust=Array.from({length:14},()=>{
  const particle=new T.Mesh(chip,plaster)
  surface.add(particle)
  return particle
 })
 stage.add(surface)
 return ({bore,cut},time)=>{
  cross.visible=bore===0
  opening.visible=bore>0
  opening.scale.setScalar(T.MathUtils.smoothstep(bore,0,.084))
  for(const [i,p] of dust.entries()){
   p.visible=cut>0
   if(!p.visible)continue
   const age=(time*19+i*.618)%1
   p.scale.setScalar((.58+(i%3)*.24)*cut)
   p.position.set(.033*Math.sin(i*3.4)*age,.021*Math.cos(i*.77)*age-.081*age*age,.005+age*(.023+i*.0017))
  }
 }
}

// The housing moves axially while the chuck rotates. Keep the bit's six
// flats indexed to the socket even on the rear, lateral and inclined screws.
export function driverContact(stage,tool,bolt,kind,target,axis){
 const head=bolt.getObjectByName('head'),body=bolt.getObjectByName('body')
 const spindle=tool.getObjectByName('bit'),hex=tool.getObjectByName('driverTip')
 const drill=tool.getObjectByName('masonry')
 const bore=kind==='anchor'?wallBore(stage,target,axis):null
 const initial=head.quaternion.clone()
 const localAxis=Z.clone().applyQuaternion(initial)
 const ref=tool.quaternion.clone().invert().multiply(head.getWorldQuaternion(new T.Quaternion()))
 const index=2*Math.atan2(ref.z,ref.w)
 const reach=tool.userData.bitLength*tool.scale.z
 return (time,shift)=>{
  const stroke=fasteningMotion(kind,time)
  bolt.visible=!stroke.drill
  head.quaternion.copy(initial);head.rotateZ(stroke.drill?0:stroke.spin)
  head.position.copy(localAxis).multiplyScalar(stroke.head)
  if(body)body.position.copy(localAxis).multiplyScalar(stroke.bridge)
  if(drill)drill.visible=stroke.drill
  hex.visible=!stroke.drill
  spindle.rotation.z=index+stroke.spin
  tool.position.copy(target).addScaledVector(axis,reach+stroke.tip)
  if(shift){
   bolt.position.copy(target).add(shift)
   tool.position.add(shift)
  }
  bore?.(stroke,time)
 }
}
