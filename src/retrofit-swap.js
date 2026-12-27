// The delivery and the work use separate coordinate systems. Rebuild the
// old and prospective installation from the same surveyed faces and leads
// as a commissioned system. Never change the paid record during animation.
import * as T from 'three'
import {V,group,soft,mat,rod,pack} from './art.js'
import {equipmentInstance} from './atelier3d.js'
import {indicatorLights} from './retrofit-hardware.js'
import {installedDevice,installedPose} from './retrofit-layout.js'
import {surfaces,shellMetrics,indoors,floorY} from './surfaces.js'
import {swapPreview} from './retrofit-location.js'
import {wiring} from './wiring.js'
import {drawCable} from './cable-visual.js'
import {pvFrame} from './retrofit-pv-placement.js'
import {mc4Frame} from './hms-terminals.js'

const ease=T.MathUtils.smoothstep
const Y=V(0,1,0)
// A mounting datum can be several storeys above the paving. Stage the
// carton on a walkable surface and leave space for the folded cardboard.
export function swapStaging(plan,faces,m,parcel,leads=[]){
 const {id}=m.f,side=m.f.origin.clone().sub(m.at).dot(m.right)<0?-1:1
 const flap=parcel.foldHeight??parcel.h,marginX=parcel.w/2+flap+.045,marginZ=parcel.d/2+flap+.065
 const clamp=(x,extent)=>T.MathUtils.clamp(x,-Math.max(0,extent),Math.max(0,extent))
 const clear=floor=>{
  if(floor.containsPoint(m.center))return false
  for(const {route} of leads)for(let i=1;i<route.pts.length;i++){
   const from=route.pts[i-1],to=route.pts[i]
   const dir=to.clone().sub(from)
   if(floor.containsPoint(from)||floor.containsPoint(to))return false
   const hit=new T.Ray(from,dir.normalize()).intersectBox(floor,V())
   if(hit&&hit.distanceToSquared(from)<from.distanceToSquared(to))return false
  }
  return true
 }
 const onDeck=faces.balcony&&(['rail','railIn','balcony'].includes(id)||
  id==='wall'&&Math.abs(m.at.y-faces.balcony.origin.y)<2.78)
 if(onDeck){
  const f=faces.balcony,point=f.origin.clone()
  const limit=Math.max(0,f.width/2-marginX)
  const near=clamp(m.at.x+(m.at.x>0?-1:1)*(marginX+.28),limit)
  // Keep the new machine and packaging away from the surveyed DC leads
  // until the original inverter is disconnected. Never move a saved route.
  const floor=new T.Box3()
  point.x=near
  search:for(let i=0;i<32;i++)for(const sign of [side,-side]){
   const x=near+sign*.123*i
   if(Math.abs(x)>limit)continue
   floor.min.set(x-parcel.w/2-.078,point.y-.01,point.z-parcel.d/2-.088)
   floor.max.set(x+parcel.w/2+.078,point.y+parcel.h+.1,point.z+parcel.d/2+.088)
   if(clear(floor)){point.x=x;break search}
  }
  return {point,dir:V(0,0,1),face:'balcony',side}
 }
 if(indoors(id)||id==='roof'&&!m.slope){
  const f=m.f,offset=m.at.clone().sub(f.origin)
  const u=clamp(offset.dot(f.right)+side*(marginX+.31),f.width/2-marginX)
  const v=clamp(offset.dot(f.up),f.height/2-marginZ)
  return {point:f.origin.clone().addScaledVector(f.right,u).addScaledVector(f.up,v),
   dir:f.up.clone().negate(),face:id,side}
 }
 const dir=m.slope?V(0,0,id==='rearRoof'?-1:1):m.facing.clone()
 const point=m.at.clone().addScaledVector(m.right,side*(marginX+.24))
 point.addScaledVector(dir,m.vertical?marginZ+.18:.25)
 if(m.slope)point.z=(id==='rearRoof'?-shellMetrics(plan).extent-1.6:1.6)
 if(id==='wall')point.z=Math.max(point.z,1.56)
 point.y=floorY(plan,point.x,point.z)
 // A wall-mounted inverter can have live leads crossing the paved yard.
 // Reserve the entire opened box, including both flaps, before unpacking.
 if(id==='wall'&&plan.id==='garden'&&leads.length){
  const reach=parcel.d+flap+.05
  const edge=1.75+plan.depth/2-Math.ceil(plan.depth/1.335)*.668-.32
  const limit=Math.min(m.f.width/2,Math.ceil(plan.width/1.71)*.856+.41)-marginX
  const z=Math.max(point.z,Math.max(1.15,edge)+reach)
  const panels=plan.layout.flatMap((slot,i)=>{
   if((slot.site??plan.id)!=='garden')return []
   const a=pvFrame(plan,i,slot.model),bounds=new T.Box3()
   for(const u of [-1,1])for(const v of [-1,1])bounds.expandByPoint(a.at(u*a.w/2,v*a.h/2,0))
   bounds.min.y=0
   return [bounds]
  })
  const pad=new T.Box3()
  const origin=clamp(point.x,limit)
  search:for(let i=0;i<32;i++)for(const sign of [side,-side]){
   const x=origin+sign*.123*i
   if(Math.abs(x)>limit)continue
   const y=floorY(plan,x,z)
   pad.min.set(x-marginX,y-.015,z-reach)
   pad.max.set(x+marginX,y+parcel.h+.1,z+reach)
   if(panels.some(b=>pad.intersectsBox(b)))continue
   if(clear(pad)){point.set(x,y,z);break search}
  }
 }
 return {point,dir,face:m.slope?'ground':id,side}
}
function factory(parent,state,wx,faces,starts,ac,name){
 const device=installedDevice(state)
 const {pose,anchor}=installedPose(state,faces,device)
 const support=group(parent)
 const model=equipmentInstance(parent,pose,device,state.loc===0,support)
 model.name=name
 const loom=wiring(state,wx,starts,ac,pose,anchor,device)
 const leads=[...state.cables.keys(),'ac'].map(i=>{
  const root=group(parent),route=loom.run(i)
  root.name=name+' · '+(i==='ac'?'AC':'PV '+state.cables[i])
  const cable=drawCable(root,route,i,{plan:state.plan,wx,loose:i!=='ac'})
  function seat(t){
   root.visible=t>0
   if(cable&&i!=='ac'){
    const gap=1-t
    cable.morphTargetInfluences[0]=gap
    cable.setBranchGap?.(gap)
   }
  }
  return {seat,route}
 })
 return {model,pose,leads,support}
}

function frame(centre,dir,width,height,depth){
 const target=centre.clone(),eye=target.clone().add(dir.clone().normalize())
 return {eye,target,distance:(tx,ty)=>Math.max(.18,width/(2*tx),height/(2*ty))+depth}
}
// A pair of work gloves follows the housing, rather than a second courier
// at the installation point. The palm contacts the side below the sockets.
function gloves(parent){
 const pair=group(parent)
 pair.name='Montagehandschuhe'
 const hands=[-1,1].map(s=>{
  const palm=group(pair)
  soft(palm,s*.021,0,.002,.042,.083,.086,0x203445)
  soft(palm,s*.038,.008,.01,.021,.068,.071,0xe6882a)
  for(let i=0;i<4;i++)soft(palm,s*.012,.029-.019*i,-.056,.023,.018,.056,0x192a34)
  soft(palm,s*.012,.037,.036,.023,.033,.065,0x253947)
  // Continue the sleeves below the camera crop. No detached, capped arm
  // ends should be visible when the work bay is framed in portrait.
  const elbow=V(s*.131,-.073,.29)
  rod(palm,V(s*.033,-.019,.044),elbow,.048,0x203445)
  soft(palm,elbow.x,elbow.y,elbow.z,.102,.107,.116,0x203445)
  rod(palm,elbow,V(s*1.35,.17,2.4),.054,0x203445)
  rod(palm,V(s*.044,-.026,.073),V(s*.053,-.031,.095),.051,0xe88829)
  pack(palm)
  return {s,palm}
 })
 return (model,m,t)=>{
  pair.visible=!!model&&t>.001&&t<.999
  if(!pair.visible)return
  pair.position.copy(model.position);pair.quaternion.copy(m.q)
  const offset=(1-ease(t,0,.08)+ease(t,.916,1))
  for(const {s,palm} of hands)palm.position.set(s*(m.size.width/2+offset),
   -.19*m.size.height+.075*offset,m.size.depth/2-.026+.41*offset)
 }
}
export function swapSite(parent,g,order,site,parcel,resources){
 const work=group(parent)
 work.name='Gerätetausch · Montageort'
 const wx=site?.wx||shellMetrics(g.plan),faces=surfaces(g.plan,wx)
 const starts=g.plan.layout.map((p,i)=>(site?.frames?.[i]||pvFrame(g.plan,i,p.model)).at(.05,-.2,-.032))
 const outlet=site?.outlet||V(1.11,1.09,.25)
 const after=swapPreview(g,order)
 const old=factory(work,g,wx,faces,starts,outlet,'Altgerät')
 const next=factory(work,after,wx,faces,starts,outlet,'Neugerät')
 const before=indicatorLights([old.model],resources)
 const afterLights=indicatorLights([next.model],resources)
 const a=old.pose,b=next.pose
 const spot=swapStaging(g.plan,faces,a,parcel,old.leads)
 const destination=order.relocated?swapStaging(g.plan,faces,b,parcel):spot
 const {side}=spot
 const front=a.facing.clone().addScaledVector(a.up,.33).addScaledVector(a.right,-.15*side)
 const incoming=b.facing.clone().addScaledVector(b.up,.26).addScaledVector(b.right,b.size.pvRight?.68:b.size.sidePorts?-.68:.32)
 const low=spot.point.clone().addScaledVector(Y,parcel.h/2+.025)
 const mid=low.clone().lerp(a.center,spot.face==='ground'?.07:.26)
 const arms=gloves(work)
 // A hidden garden module leaves its attached DC lead ending in mid-air.
 // Look down past a nearby front row instead of removing that row.
 const yard=a.f.id==='wall'&&spot.face==='wall'&&g.plan.id==='garden'
 const nearRow=yard&&g.plan.layout.some((p,i)=>{
  if((p.site??g.plan.id)!=='garden')return false
  const f=site?.frames?.[i]||pvFrame(g.plan,i,p.model)
  return Math.abs(f.center.x-spot.point.x)<f.w/2+.92&&f.center.z>spot.point.z&&f.center.z-spot.point.z<2.1
 })
 const packing=spot.dir.clone().addScaledVector(Y,nearRow?2.12:.56)
 const status=mat(0x9beee2,{emissive:0x2ba780})
 resources.push(status)
 const light=soft(work,0,0,0,.044,.006,.003,status)
 light.name='Prüfanzeige'
 const pull=a.facing.clone().multiplyScalar(.25).addScaledVector(a.up,.116)
 function pose(o,t){
  const phase=o.phase,walk=phase==='approach',open=phase==='unpack',off=phase==='isolate'
  const unplug=phase==='disconnect',remove=phase==='remove',place=phase==='place'
  const connect=phase==='connect',grid=phase==='grid',test=phase==='test'
  const active=place||connect||grid||test
  const focus=active?b:a
  const store=place?destination:spot
  const opening=walk||open
  site?.cut?.(opening?store.face:focus.f.id,!!(connect&&b.size.rearPorts),opening&&yard||walk&&t<.42&&!indoors(focus.f.id))
  const handling=walk||open||off||unplug||remove||place&&t<.52
  parcel.root.visible=handling
  parcel.root.position.copy(store.point)
  parcel.root.rotation.y=Math.atan2(store.dir.x,store.dir.z)
  parcel.open(walk?0:open?t:1)
  const lift=ease(t,.05,.35),move=ease(t,.28,.8),lower=ease(t,.75,.98)
  old.model.visible=!active&&(!remove||t<.98)
  old.support.visible=!active&&!(unplug&&a.size.mc4)
  // Only a rear socket needs its obstructing wall bracket cut away.
  next.support.visible=active&&!(connect&&b.size.rearPorts)
  old.model.position.copy(a.center)
  if(remove)old.model.position.addScaledVector(pull,lift).addScaledVector(a.right,-side*.75*move).addScaledVector(a.up,-.19*lower)
  next.model.visible=active
  next.model.position.copy(b.center)
  if(place){
   const base=store.point.clone().addScaledVector(Y,.063+b.size.height/2)
   // Lower the load before passing under the fixed weather cover.
   const rise=after.loc===0?.22-.168*ease(move,.25,.77):.22
   next.model.position.lerp(base,1-move).addScaledVector(Y,rise*(lift-lower)).addScaledVector(b.facing,.125*(lift-lower))
  }
  arms(place?next.model:remove&&old.model.visible?old.model:null,focus,t)
  const n=o.connections
  for(let i=0;i<=n;i++){
   const d=i===n?0:i+1
   const undone=unplug?ease(t*(n+1)-d,.06,.96):remove||active?1:0
   old.leads[i].seat(1-undone)
   const seated=i===n?(grid?ease(t,.29,.71):+test):
    grid||test?1:connect?(i<o.connected?1:i===o.connected?ease(t,.18,.84):0):0
   next.leads[i].seat(seated)
  }
  light.visible=off||test||grid
  light.quaternion.copy(focus.q)
  light.position.copy(focus.local(V(0,focus.size.height*.134,focus.size.front+.011)))
  const power=test?ease(t,.12,.74):off?1-ease(t,.21,.8):0
  before.set(walk||open?1:off?power:0)
  afterLights.set(test?power:0)
  status.emissiveIntensity=power;status.color.setHex(power>.5?0x79f5c2:0x41494b)
  if(walk){
   const u=ease(t,.015,.983)
   const target=mid.clone().lerp(a.center,(1-u)*.74)
   const dir=packing.clone().addScaledVector(Y,.33*(1-u))
   const start=V(0,1.58,8.96),end=target.clone().addScaledVector(dir.normalize(),2.69)
   const delta=start.distanceTo(end)
   const eye=start.lerp(end,u)
   eye.y+=Math.sin(Math.PI*u)*(.29+.29*delta)+.017*Math.sin(u*Math.PI*14)
   return {eye,target}
  }
  if(open||place||remove){
   if(remove)return frame(a.center.clone().addScaledVector(a.right,-side*.29),front,1.52,1.14,.47)
   if(open)return frame(low,packing,Math.max(1.69,parcel.w+2*(parcel.foldHeight??parcel.h)+.1),
    Math.max(1.28,parcel.h+.51),.45)
   const from=store.point.clone().addScaledVector(Y,.063+b.size.height/2)
   const target=from.clone().lerp(b.center,.32+move*.68)
   return frame(target,store.dir.clone().addScaledVector(Y,.42),1.57,Math.max(1.04,b.size.height+.61),.39)
  }
  if(connect||unplug){
   const i=connect?o.connected:Math.min(n-1,Math.max(0,Math.floor(t*(n+1))-1))
   const m=focus,idx=g.cables[i]-1,socket=m.port(idx)
   const axis=mc4Frame(m,idx)?.axis||(m.size.pvRight?m.right:m.size.sidePorts?m.right.clone().negate():m.size.rearPorts?m.facing.clone().negate():m.facing)
   const dir=m.size.mc4?m.facing.clone().addScaledVector(axis,.23):axis.clone().addScaledVector(m.size.sidePorts?m.facing:m.right,.85)
   dir.addScaledVector(m.up,.32)
   if(connect&&m.size.rearPorts){
    // See all four rear pairs in portrait, while keeping the active input
    // nearest the viewer. Retain the orbit offsets owned by the player.
    const aim=socket.clone().addScaledVector(axis,-.105)
    aim.addScaledVector(m.right,m.center.clone().sub(socket).dot(m.right))
    aim.addScaledVector(m.up,.086)
    const rear=axis.clone().addScaledVector(m.right,.665).addScaledVector(m.up,.23)
    return frame(aim,rear,.546,.458,.105)
   }
   if(connect&&m.size.sidePorts){
    // Keep the entire row of sockets, mounting tray and side of the
    // cabinet in view. Avoid a camera jump between neighbouring ports.
    const {width,height}=m.size,head=Math.min(height,.39)
    const aim=m.center.clone().addScaledVector(m.right,width*(m.size.pvRight?.07:-.07)).addScaledVector(m.up,(height-head)/2+.032)
    return frame(aim,dir,width+.146,head+.214,.227)
   }
   if(connect)return frame(socket.clone().addScaledVector(axis,.032),dir,.4,.27,.078)
   return frame(a.center,front,.92,.6,.15)
  }
  return frame(focus.center,active?incoming:front,Math.max(.87,focus.size.width+.38),focus.size.height+.34,.23)
 }
 return {work,pose,dispose(){before.restore();afterLights.restore()}}
}
