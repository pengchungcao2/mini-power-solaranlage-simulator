import * as T from 'three'
import {group,box,rod,soft,V,Y,iron,alu,amber,dark,rubber} from './art.js'
import {hand} from './equipment.js'

const mint=new T.MeshBasicMaterial({color:0x50ffcf,toneMapped:false})
const ghost=new T.MeshBasicMaterial({color:0x41ffca,toneMapped:false,transparent:true,opacity:.46,depthWrite:false})
const rack=V(.91,.32,6.24)
const flat=new T.Quaternion().setFromRotationMatrix(new T.Matrix4().makeBasis(V(0,0,1),V(1,0,0),Y))
const ease=(t,a=0,b=1)=>T.MathUtils.smoothstep(t,a,b)

// Keep the same centre lines in the 3D model and its canvas projection.
export function ladderDimensions(r){
 const foot=V(r.X,0,2.89),head=V(r.X,r.high+.86,2.29)
 const length=foot.distanceTo(head),direction=head.clone().sub(foot).normalize()
 const rotation=new T.Quaternion().setFromUnitVectors(Y,direction)
 const spans=Array.from({length:r.sc.rungs+1},(_,i)=>length*r.high*i/(r.sc.rungs*(r.high+.86)))
 return {foot,head,direction,length,rotation,spans}
}

export function accessScene(stage,g,r,dot,width,height){
 const phase=g.phase,step=phase==='safety'?-1:phase==='access'?0:g.ladder
 const dim=ladderDimensions(r),tight=width<690&&width<height
 const stand=group(stage,...rack.toArray())
 for(const x of [-.61,.61]){
  box(stand,x,-.075,0,.09,.07,.74,amber)
  for(const z of [-.24,.24]){
   box(stand,x,-.21,z,.065,.22,.07,iron)
   box(stand,x,-.29,z,.12,.04,.16,rubber)
  }
 }
 const caseAt=r.toolCase,arrows=group(stage)
 const center=dim.foot.clone().lerp(dim.head,.5)
 const outline=group(stage,...center.toArray())
 outline.quaternion.copy(dim.rotation)
 if(step>=0&&step<3){
  for(const x of [-.275,.275]){
   box(outline,x,0,0,.086,dim.length,.071,ghost).castShadow=false
   box(outline,x,.041-dim.length/2,0,.173,.082,.24,mint).castShadow=false
  }
  for(const span of dim.spans)box(outline,0,span-dim.length/2,0,.52,.039,.079,ghost).castShadow=false
  for(const side of [-1,1])for(const y of [.42,.65]){
   const a=V(r.X+side*.21,y+.17,3.04),b=V(r.X,y,3.04)
   rod(arrows,a,b,.032,mint).castShadow=false
  }
 }
 const ladder=group(stage),rails=[],treads=[]
 if(step<3){
  for(const x of [-.275,.275]){
   const beam=soft(ladder,x,0,0,.063,1,.068,amber)
   const bottom=soft(ladder,x,0,0,.09,.093,.092,rubber)
   const cap=box(ladder,x,0,0,.082,.046,.078,dark)
   rails.push({beam,bottom,cap})
  }
  for(const span of dim.spans){
   const rung=group(ladder)
   box(rung,0,0,0,.53,.034,.07,alu)
   for(const x of [-.275,.275])box(rung,x,0,0,.073,.035,.075,iron)
   treads.push(rung)
  }
 }
 const gloves=[]
 if(step>=0&&step<3)for(const side of [-1,1]){
  const palm=hand(stage,side,true)
  gloves.push({side,palm})
 }
 let tag
 if(step===0){
  tag=dot('Leiter',rack.clone().add(V(0,.39,0)),'Leiter aufnehmen',true)
  tag.classList.add('accessPin')
 }else if(step===1){
  dot(1,V(-2.22,1.06,5.84),'Materiallager')
  dot(3,V(0,1.25,2.73),'Vor der Haustür')
 }
 if(step>0){
  tag=dot(2,V(r.X,step===3?r.high*.42:1.13,3.07),['','Zum Stellplatz gehen','Leiter aufstellen','Aufsteigen'][step])
  tag.classList.add('accessPin','suggested')
  tag.textContent=['','2 · Stellplatz','Aufstellen','Aufsteigen'][step]
 }
 // The first half stays in first person. Back up for the extension so the
 // player sees the real landing and the open ladder in one view.
 const storeEye=tight?V(-.82,2.8,10.03):V(.27,2.22,9.14)
 const storeAim=tight?V(1.27,.69,5.82):V(1.18,.66,5.48)
 const startEye=V(1.43,1.64,7.26),startAim=V(2.94,1.02,4.14)
 const endEye=V(r.X,1.64,5.4),endAim=V(r.X,.61,2.68)
 const wideEye=V(r.X+1.93,r.high*.49+1.56,4.2+(r.high+.86)*(tight?2.16:1.91))
 const wideAim=V(r.X,r.high*.48+.35,2.63)
 const cam=[V(),V()]
 let t=0
 function update(progress){
  t=progress
  const mix=ease(t)
  if(tag)tag.style.opacity=t>0?'0':'1'
  if(step<=0){
   cam[0].lerpVectors(storeEye,startEye,mix);cam[1].lerpVectors(storeAim,startAim,mix)
  }else if(step===1){
   cam[0].lerpVectors(startEye,endEye,mix);cam[1].lerpVectors(startAim,endAim,mix)
   cam[0].y+=.035*Math.sin(t*7*Math.PI)*Math.sin(t*Math.PI)
  }else{
   const raise=step===3?1:ease(t,.27,.87)
   cam[0].lerpVectors(endEye,wideEye,raise);cam[1].lerpVectors(endAim,wideAim,raise)
  }
  return cam
 }
 function sync(camera){
  if(step===3)return
  const carry=step<0?0:step===0?ease(t):1
  const swing=step===2?ease(t,0,.42):0
  const extension=step===2?ease(t,.41,1):0
  const span=1.63+(dim.length-1.63)*extension
  const near=V(0,tight?-.217:-.207,tight?-1.38:-1.095).applyQuaternion(camera.quaternion).add(camera.position)
  ladder.position.lerpVectors(rack,near,carry).lerp(dim.foot.clone().addScaledVector(dim.direction,span*.5),swing)
  ladder.quaternion.copy(flat).slerp(camera.quaternion.clone().multiply(flat),carry).slerp(dim.rotation,swing)
  rails.forEach(({beam,bottom,cap})=>{
   beam.scale.y=span;bottom.position.y=-span*.5+.047;cap.position.y=span*.5-.023
  })
  treads.forEach((rung,i)=>{
   const stored=.093+1.444*i/r.sc.rungs
   rung.position.y=stored+(dim.spans[i]-stored)*extension-span*.5
  })
  for(const {side,palm} of gloves){
   palm.visible=carry>.57&&swing<.5
   if(!palm.visible)continue
   const grip=V(.275,side*(tight?.134:.187),0).applyQuaternion(ladder.quaternion).add(ladder.position)
   palm.quaternion.copy(camera.quaternion)
   const offset=V(side*.032,-.058-(1-ease(carry,.57,1)+swing*2)*.27,.068).applyQuaternion(palm.quaternion)
   palm.position.copy(grip).add(offset)
  }
  outline.visible=extension<.97;arrows.visible=extension<.57
 }
 return {kind:'access',step,dim,caseAt,outline,update,sync}
}
