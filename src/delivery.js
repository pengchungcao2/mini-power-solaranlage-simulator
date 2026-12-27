import * as T from 'three'
import {V,PI,sin,cos,min,max,group,mat,clean} from './art.js'
import {palletJack} from './delivery-porter.js'
import {lorry,bed,deck,braking} from './delivery-truck.js'
import {freight} from './delivery-cargo.js'

const duration=26,street=17.5,parked=-7.45,landing=8.824
const clamp=x=>max(0,min(1,x)),ease=x=>x*x*(3-2*x)
const ramp=(t,a,b)=>ease(clamp((t-a)/(b-a)))
// Trapezoidal velocity keeps the travelling feet in their walking cycle.
function travel(t,a,b,lead){
 const u=max(0,min(t-a,b-a)),v=min(u,lead,b-a-u)
 const distance=u<lead?u*u/(2*lead):u>b-a-lead?b-a-lead-v*v/(2*lead):u-lead/2
 return {fraction:distance/(b-a-lead),motion:v/lead}
}
export function moveLoad(parent,load,index){
 const {length,cargo}=load,outer=index===1
 const rig=group(parent),fork=group(rig),jack=palletJack(fork,length,outer)
 rig.name=outer?'Zubehör':'Modulpalette';rig.add(cargo)
 // Fit both pallets through the 2.27 m clear doorway. Keep the two
 // original turning radii, hence the same landing and inspection points.
 const z=street+(outer?.615:-.519),R=outer?3.152:1.9,turnZ=z-R,turnX=-2.538
 const startX=parked+.928+length/2,roller=length/2-.304
 const line=turnX-startX-roller,arc=PI/2*R,total=line+arc+turnZ-landing+roller
 const stop=outer?21.91:22.39,begin=outer?11.78:13.16
 const loadOut=3.31
 return function pose(t,x,height){
  const boarding=travel(t,6.43,9.34,.53)
  const {fraction,motion}=travel(t,begin,stop,.765)
  const pull=travel(t,stop+.64,25.93,.487),back=pull.fraction*(length+2.408)
  const d=total*fraction
  // Describe the path of the fixed fork rollers. The steerable axle and
  // the operator swing around that point, as on a pedestrian pallet truck.
  const a=clamp((d-line)/arc)*PI/2
  const X=startX+(x-parked)-loadOut*(1-boarding.fraction)+min(line,d)+R*sin(a)+roller*(1-cos(a))
  const Z=z-R*(1-cos(a))+roller*sin(a)-max(0,d-line-arc)
  const ground=height*(1-ramp(d,.33,1.9))+.015*ramp(d,line+arc-.45,line+arc+.8)
  const raise=ramp(t,5.91,6.49)*(1-ramp(t,stop+.08,stop+.53))
  rig.position.set(X,ground,Z);rig.rotation.y=a
  cargo.position.y=.044*raise
  fork.position.x=-back
  const pulse=sin(PI*ramp(t,5.9,6.49))+sin(PI*ramp(t,stop+.04,stop+.53))
  const steer=ramp(d,line-.4,line+.4)*(1-ramp(d,line+arc-.4,line+arc+.4))
  const gait=loadOut*boarding.fraction+d-back+a*(Math.hypot(R,length+.46)-R)
  jack(t,gait,max(boarding.motion,motion,pull.motion),.044*raise,pulse,.73*steer)
  return rig.position
 }
}

function shot(eye,target){return {eye:V(...eye),target:V(...target)}}
function mix(a,b,u){return {eye:a.eye.lerp(b.eye,u),target:a.target.lerp(b.target,u)}}
function view(t,x){
 // Establishing view, then a cut to the back of the parked vehicle.
 if(t<4.2)return shot([x-11.84,2.34+.16*t,22.26+t*.422],[x-4.45,1.48,17.5])
 if(t<11.74){
  const k=ramp(t,4.2,9.51),l=ramp(t,9.03,11.74)
  return shot([-1.31+.43*k,2.44+1.08*k-.94*l,14.18-.57*k],[-6.79+.96*k,1.898-.341*k-.82*l,17.43])
 }
 if(t<16.52){
  const k=ramp(t,11.74,16.9)
  return shot([.384+4.56*k,1.624+1.76*k,14.383-.913*k],[-5.48+4.41*k,.791+.046*k,17.55-1.67*k])
 }
 const end=shot([.723,2.347,5.924],[.014,.193,landing])
 if(t<25.89){
  const k=ramp(t,16.52,21.98),stop=ramp(t,22.26,25.89)
  const dolly=shot([-1.07+1.593*k,1.685+.472*k,10.178-5.3*k],[-.21+.224*k,.857-.19*k,15.46-6.55*ramp(t,16.52,22.19)])
  return mix(dolly,end,stop)
 }
 return end
}

// A portrait camera stays on the street and tracks down its length. Simply
// backing up the landscape camera would put it inside the opposite houses.
function portrait(t,x,loads){
 if(t<4.2)return shot([x-15.67-.205*t,2.38+.157*t,20.23+.307*t],[x-5.06,1.58,17.294])
 if(t<11.74){
  const k=ramp(t,4.2,9.33),l=ramp(t,9.12,11.74)
  return shot([2.31-.622*k,2.31+1.51*k-1.42*l,15.282+1.342*k],[-6.72+.974*k,1.9-.344*k-.74*l,17.56])
 }
 if(t<16.52){
  const k=ramp(t,11.74,16.52)
  const target=loads[0].clone().lerp(loads[1],.5);target.y=.784
  return {eye:V(3.12+3.68*k,2.4+1.9*k,15.2-5.29*k),target}
 }
 const end=shot([.227,4.483,3.09],[0,.205,landing])
 if(t<25.89){
  const k=ramp(t,16.52,21.98)
  const centre=(loads[0].x+loads[1].x)*.5
  const dolly=shot([-.142+.241*k,2.09+.721*k,7.85-5.7*k],[centre,.755,15.46-6.55*ramp(t,16.52,22.19)])
  return mix(dolly,end,ramp(t,22.26,25.89))
 }
 return end
}

// Fit each actual corner in the unobstructed part of the window. Keep
// the pivot on the object and offset the lens, even in a portrait drawer.
export function inspectionFrame(area,id,aspect,fov,viewport,opening=0){
 const [x0,y0,x1,y1]=viewport||(aspect<1?[.05,.12,.95,.53]:[.38,.13,.96,.93])
 const target=area.getCenter(V())
 // Ease off the overhead view as the lid clears the glass. Re-fit all
 // corners along the short arc so even a tall stack stays in the drawer.
 const reveal=id===1?ramp(opening,.29,.97):0
 const angle=([72,69,82,46,74][id]-13*reveal)*PI/180
 const yaw=.085*sin(PI*reveal)
 const back=V(cos(angle)*cos(yaw),sin(angle),cos(angle)*sin(yaw))
 const right=V(sin(yaw),0,-cos(yaw)),up=back.clone().cross(right)
 const tan=Math.tan(fov*PI/360)
 const tx=tan*aspect*max(.12,x1-x0),ty=tan*max(.12,y1-y0)
 let distance=.28
 for(const x of [area.min.x,area.max.x])for(const y of [area.min.y,area.max.y])for(const z of [area.min.z,area.max.z]){
  const pt=V(x,y,z).sub(target)
  distance=max(distance,pt.dot(back)+max(Math.abs(pt.dot(right))/tx,Math.abs(pt.dot(up))/ty))
 }
 return {target,eye:target.clone().addScaledVector(back,distance*1.065),shiftX:(x0+x1-1)/2,shiftY:(1-y0-y1)/2}
}

// Pure random access: replay, skipping and revisiting any inspection step
// produce the same pose. All groups are local to this one delivery.
export function makeDelivery(stage,g){
 return prepareDelivery(stage,g).finish()
}

// Each advance builds one independent part. Receipt previews can yield
// between parts; clicking through immediately drains only the work left.
export function prepareDelivery(stage,g){
 const root=group(stage),resources=[]
 root.name='Anlieferung'
 const print=(width,height,draw,options={})=>{
  const c=document.createElement('canvas');c.width=width;c.height=height
  draw(c.getContext('2d'),width,height)
  const map=new T.CanvasTexture(c);map.anisotropy=4;map.colorSpace=T.SRGBColorSpace
  const m=mat(0xffffff,{map,roughness:.65,...options})
  resources.push(map,m)
  return m
 }
 const movers=[]
 let truck,goods,complete
 function advance(){
  if(complete)return complete
  if(!truck){truck=lorry(root,print);return}
  if(!goods){
   goods=freight(g,print)
   // Keep unclaimed pallets reachable by dispose() until the jacks take them.
   for(const load of goods.loads)root.add(load.cargo)
   return
  }
  const i=movers.length
  if(i<goods.loads.length){movers.push(moveLoad(root,goods.loads[i],i));return}
  movers.forEach(move=>move(duration,parked,deck))
  goods.measure()
  pose()
  const {parts,parcel,bounds}=goods
  complete={duration,pose,dispose,parts,parcel,bounds}
  return complete
 }
 function finish(){
  while(!complete)advance()
  return complete
 }
 function pose(t=0,step=0,aspect=16/9,fov=aspect<.625?55:41,viewport){
  t=duration*clamp(t);step=min(4,max(0,step))
  const x=parked+16.1*braking(t/4.08,1.63)
  const lower=ramp(t,9.52,11.69)
  truck(x,ramp(t,4.28,6.29),ramp(t,4.97,6.46),lower,t)
  const positions=movers.map(move=>move(t,x,bed-(bed-deck)*lower))
  goods.inspect(step)
  const width=max(.1,aspect*Math.tan(fov*PI/360))
  const weight=1-ramp(width,.241,.558)
  const cut=mix(view(t,x),portrait(t,x,positions),weight)
  const zoom=max(1,.241/width)
  if(zoom>1){
   const b=cut.eye.sub(cut.target)
   if(t<4.2)b.z=Math.min(4.1/zoom,b.z)
   b.multiplyScalar(zoom).add(cut.target)
   if(t>=16.52&&b.z<2.22){b.y+=2.22-b.z;b.z=2.22}
  }
  if(t<23.51)return cut
  const id=t<duration?0:min(4,max(0,g.freightView??Math.ceil(step)))
  const key=inspectionFrame(goods.bounds(step,id,g.freightRow),id,aspect,fov,viewport,step)
  if(t===duration)return key
  const u=ramp(t,23.51,25.98)
  return {...mix(cut,key,u),shiftX:key.shiftX*u,shiftY:(fov>41?.062:.026)*(1-u)+u*key.shiftY}
 }
 function dispose(){
  root.removeFromParent();clean(root)
  for(const resource of resources)resource.dispose()
 }
 return {advance,finish,dispose}
}
