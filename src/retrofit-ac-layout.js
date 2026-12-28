import {Box3,Ray,Vector3} from 'three'
import {deviceAnchor,floorY,uv} from './surfaces.js'
import {placementIssue,dimensions} from './parcel.js'
import {footprint} from './layout.js'
import {outletWorld} from './ac-outlet.js'
import {retrofitSurface} from './retrofit-surfaces.js'
import {maxCase,maxPitch} from './solarbank-max.js'
import {maxMount} from './max-stand.js'

// Full model envelopes in metres, including handles and terminals, rounded
// outwards to millimetres. Keep the 2D and project transfer paths mesh-free.
const envelopes={
 streamac5000:[.300,.489,.301],
 sf2400ac:[.483,.283,.321], // Controller with one AB3000X
 sf2400acplus:[.354,.313,.257],
 sbmaxac:[maxCase.sbmaxac[0]+.05,maxCase.sbmaxac[1],maxCase.sbmaxac[2]+.01]
}
export const independentAC=id=>Object.hasOwn(envelopes,id)
const V=(...a)=>new Vector3(...a)
export const floor=.072
// Every bay has a levelled slab. The foot plates sit on the slab's
// upper face, at the same elevation as the bottom battery.
export function acMaxMount(packs=0){
 const [width,head,depth]=maxCase.sbmaxac
 const size={width,depth,height:head+packs*maxPitch}
 return maxMount({size,vertical:false,f:{id:'ground',tilt:0},base:0},packs,'sbmaxac')
}
// Anker A17E2 mounting base FAQ (a17e23z1-90): no direct wall mount.
// In a study without a surveyed AC bay, never inherit the inverter's
// wall/roof pose. Choose a level reference bay without editing the survey.
export function acStudyBay(plan,packs=0,installed=false){
 const {house,device,battery}=plan
 const [w,head,d]=envelopes.sbmaxac,h=head+packs*maxPitch
 if(installed&&battery&&!battery.tilt){
  const deck=battery.face==='balcony'&&plan.site==='balcony'&&
   Math.abs(battery.x+.09)+(w+.341)/2<=house.deckWidth/2&&
   Math.abs(battery.z-house.deckDepth/2)+(d+.217)/2<=house.deckDepth/2
  const ground=['ground','yardLeft','yardRight','yardBack'].includes(battery.face)
  const base=battery.y-(deck?house.deckY:0)
  if((deck||ground)&&base>=floor-.005&&base<=floor+.05)return {...battery,w,h,d}
 }
 const obstacles=[device,plan.rig?.second,plan.outlet,...plan.panels,...(plan.objects||[])].filter(Boolean)
 const busy=obstacles.map(p=>{
  const width=Math.hypot(p.w||.32,p.d||p.h||.18)
  return new Box3().setFromCenterAndSize(V(p.x,p.y,p.z),V(width,2*(p.h||.3),width))
 })
 // Lab wires contain plain survey points rather than Three.js vectors.
 const runs=[]
 for(const {points} of plan.wires||[])for(let i=1;i<points.length;i++){
  const a=V().copy(points[i-1]),v=V().subVectors(points[i],a),len=v.length()
  if(len)runs.push({ray:new Ray(a,v.normalize()),len})
 }
 const span=V(w+.43,Math.max(h+floor,.495)+.055,d+.38)
 const block=new Box3(),point=V()
 function free(x,z,y){
  block.setFromCenterAndSize(point.set(x,y+span.y/2,z),span)
  return !busy.some(box=>box.intersectsBox(block))&&!runs.some(({ray,len})=>
   block.containsPoint(ray.origin)||ray.intersectBox(block,point)&&point.distanceTo(ray.origin)<=len)
 }
 const bay=(x,z,deck=false)=>({x:x-.09,y:(deck?house.deckY:0)+floor,z,
  face:deck?'balcony':'ground',yaw:0,tilt:0,w,h,d})
 const sign=device?.x>0?1:-1
 if(plan.site==='balcony'&&house.deckDepth>1.1)for(const x of [1.46,-1.46,.73,-.73,0])
  if(Math.abs(x)+span.x/2<house.deckWidth/2&&free(x,.63,house.deckY))return bay(x,.63,true)
 for(const z of [1.71,2.52,3.54,4.65,5.75])for(const dx of [2,3.14,4.28,5.42,6.5])
  for(const x of [dx*sign,-dx*sign])if(free(x,z,0))return bay(x,z)
 // Very dense custom studies can occupy the entire front garden.
 const x=sign*(house.width/2+1.12)
 for(const side of [x,-x])for(let z=-.82;z>-house.depth;z-=.9)
  if(free(side,z,0))return bay(side,z)
 const beyond=Math.max(...busy.map(b=>b.max.z),...(plan.wires||[]).flatMap(w=>w.points.map(p=>p.z)),1.71)
 return bay(2*sign,beyond+span.z)
}
export const noACSpace='Keine freie Stellfläche für den AC-Speicher. Bitte die Umgebung prüfen.'
// Only the site belongs to the receipt. Height changes when another
// BP7000 is fitted. The cabinet, plinth and socket do not move.
export const acSite=({x,y,z,face})=>({x,y,z,face})
export const validACSite=p=>p&&p.y>=floor-1e-6&&['ground','balcony','yardRight','yardLeft','yardBack'].includes(p.face)&&
 [p.x,p.y,p.z].every(v=>Number.isFinite(v)&&Math.abs(v)<150)
export const sameACSite=(a,b)=>validACSite(a)&&validACSite(b)&&a.face===b.face&&['x','y','z'].every(k=>Math.abs(a[k]-b[k])<1e-6)
function fixedSite(g,id,preview){
 const initial=g.retrofit?.history?.find(o=>o?.kind==='ac'&&o.acStorage===id&&o.acAt)
 if(initial)return initial.acAt
 const pending=g.retrofit?.order
 if(pending?.kind==='ac'&&pending.acStorage===id)return pending.acAt
 if(g.plan.acStorage===id&&g.liveScenery?.acAt)return g.liveScenery.acAt
 // A first-purchase preview uses the same bay as its reviewed quote.
 // A fresh quote still surveys the plot independently at checkout.
 const q=preview&&g.retrofitScreen==='review'&&g.retrofitChoice
 if(q?.kind==='ac'&&q.acStorage===id&&q.acFace)return {x:q.acX,y:q.acY,z:q.acZ,face:q.acFace}
 return null
}
export const acSlab=(id,w,d)=>({x:id==='sbmaxac'?.09:-.09,w:w+.341,d:d+.217})
// Only trim a new patio around a previously installed ground slab. A
// station built on the tiles still needs them underneath for support.
export function acPaving(g){
 const id=g.plan.acStorage,at=independentAC(id)&&fixedSite(g,id)
 if(at?.face!=='ground'||at.y-floor>=.042)return null
 const [w,,d]=envelopes[id],base=acSlab(id,w,d),cx=at.x+base.x,cz=at.z
 const dx=base.w/2+.004,dz=base.d/2+.004
 return (x,z,width,depth)=>{
  const x0=x-width/2,x1=x+width/2,z0=z-depth/2,z1=z+depth/2
  const left=Math.max(x0,cx-dx),right=Math.min(x1,cx+dx)
  const back=Math.max(z0,cz-dz),front=Math.min(z1,cz+dz)
  if(right<=left||front<=back)return null
  const parts=[]
  function part(a,b,c,d){
   if(b-a>.001&&d-c>.001)parts.push({x:(a+b)/2,z:(c+d)/2,w:b-a,d:d-c})
  }
  part(x0,left,z0,z1);part(right,x1,z0,z1)
  part(left,right,z0,back);part(left,right,front,z1)
  return parts
 }
}
// Match the additional tiled patio in retrofit-pv-placement. The primary
// garden already participates in floorY. Never straddle two floor levels.
function elevations(p){
 if(p.id==='garden'||!p.layout.some(panel=>panel.site==='garden'))return (x,z)=>floorY(p,x,z)
 const garden=retrofitSurface(p,'garden')
 const halfWidth=Math.ceil(garden.width/.856)*.428,halfDepth=Math.ceil(garden.depth/.668)*.334
 const center=1.75+garden.depth/2
 return (x,z)=>Math.abs(x)<halfWidth&&Math.abs(z-center)<halfDepth?.044:floorY(p,x,z)
}
// Keep the full bay clear, including the outlet, placement and cable
// bend radius. Use the same deterministic footprint for preview, reload,
// the permanent scene and transfer to the comparison bench.
export function acLocation(g,id,m,faces,loom,packs=g.plan.acPacks??0,check=false){
 const p=g.plan,[w,baseHeight,d]=envelopes[id]
 if(id==='sbmaxac'&&!acMaxMount(packs).supported)return null
 const h=baseHeight+(id==='sbmaxac'?packs*maxPitch:0)
 const pinned=fixedSite(g,id,!check),offset=-acSlab(id,w,d).x
 if(pinned&&!validACSite(pinned))return null
 const saved=pinned&&{...acSite(pinned),yaw:0,tilt:0,w,h,d}
 const space={id:'ac-bay',size:[w+.43,Math.max(h+floor,.495)+.055,d+.38],kwh:1,ports:0}
 // Paving added around an existing ground slab does not raise its
 // foundation. A bay installed on top of a patio keeps that level.
 const bare=saved?.face==='ground'&&Math.abs(saved.y-floor-floorY(p,saved.x-offset,saved.z))<1e-6
 const elevation=bare?(x,z)=>floorY(p,x,z):elevations(p)
 const baseAt=c=>c.face==='ground'?elevation(c.x,c.z):c.y
 const result=c=>({...c,x:c.x+offset,y:baseAt(c)+floor,yaw:0,tilt:0,w,h,d})
 let anchor
 if(saved){
  // A measured seat must fit the actual face and rest on its surface.
  // Never draw a clamped, floating or underground cabinet from a save.
  const f=faces[saved.face]
  if(!f)return null
  const [u,v]=uv(f,V(saved.x-offset,saved.y-floor,saved.z))
  anchor=deviceAnchor(p,f,space,u,v,f.right.z?90:0)
  if(!sameACSite(result(anchor),saved))return null
  // Keep the paid position visible during an unconfirmed scenery edit.
  // Checkout and journal replay additionally check all obstructions.
  if(!check)return saved
 }
 const outlet=outletWorld(p)
 // Allow for the backing plate, meter enclosure and the seated plug,
 // including a rotated outside wall or a floor stand.
 const utility=new Box3().setFromCenterAndSize(outlet.point,V(.61,.46,.61))
 if(outlet.side==='floor')utility.min.y-=outlet.height/100
 // Beyond the nominal house box the neighbour has projecting sills,
 // a doorstep and a contact plane. Keep a clear view of the AC plug.
 const neighbours=(p.scenery||[]).filter(o=>o.kind==='house').map(o=>{
  const {u,v,t}=dimensions(o),pad=2.4*(o.scale??1)
  return new Box3().setFromCenterAndSize(V(o.x,t/2,o.z),V(u+pad,t,v+pad))
 })
 const bounds=new Box3()
 for(const a of [-1,1])for(const b of [-1,1])for(const c of [-1,1])
  bounds.expandByPoint(m.local(V(a*(m.size.width/2+.24),b*(m.size.height/2+.15),c*(m.size.depth/2+.14))))
 const wires=[]
 for(const key of [...p.layout.keys(),'ac']){
  const path=loom?.run(key)
  for(const pts of [path?.pts,path?.trunk?.pts])if(pts)
   for(let i=1;i<pts.length;i++){
    const start=pts[i-1],delta=pts[i].clone().sub(start),lengthSq=delta.lengthSq()
    if(lengthSq)wires.push({ray:new Ray(start,delta.normalize()),lengthSq})
   }
 }
 const block=new Box3(),test=V(),sight=new Box3(),size=V(...space.size)
 const allowed=c=>{
  const base=baseAt(c)
  block.setFromCenterAndSize(test.set(c.x,base+size.y/2,c.z),size)
  if(block.intersectsBox(bounds)||block.intersectsBox(utility))return false
  if(wires.some(({ray,lengthSq})=>block.containsPoint(ray.origin)||ray.intersectBox(block,test)&&ray.origin.distanceToSquared(test)<=lengthSq))return false
  if(neighbours.length){
   sight.copy(block)
   sight.min.x-=.65;sight.max.z+=1.75
   if(neighbours.some(n=>n.intersectsBox(sight)))return false
  }
  if(c.face!=='balcony'&&p.street!==false&&Math.abs(c.x)+size.x/2>8.62&&c.z>-7.3&&c.z<10.35)return false
  if(placementIssue(p,c,space,footprint,faces))return false
  if(c.face==='ground')for(const k of [-1,0,1])for(const j of [-1,0,1])
   if(Math.abs(elevation(c.x+k*(w+.35)/2,c.z+j*(d+.23)/2)-base)>.002)return false
  return true
 }
 if(saved)return allowed(anchor)?saved:null
 const side=m.center.x>0?1:-1
 if(faces.balcony&&p.id==='balcony'){
  const f=faces.balcony
  for(const z of [.62,.95,1.32])for(const x of [side*.73,-side*.73,0,side*1.48,-side*1.48]){
   const [u,v]=uv(f,V(x,f.origin.y,z)),c=deviceAnchor(p,f,space,u,v)
   if(allowed(c))return result(c)
  }
 }
 if(faces.ground)for(const z of [1.71,2.52,3.54,4.65,5.75,6.94])
  for(const distance of [2,3.14,4.28,5.42,6.5])for(const x of [distance*side,-distance*side]){
   const [u,v]=uv(faces.ground,V(x,0,z)),c=deviceAnchor(p,faces.ground,space,u,v)
   if(allowed(c))return result(c)
  }
 // Check the side yards as well when the garden is fully occupied.
 for(const f of [faces.yardRight,faces.yardLeft,faces.yardBack])if(f)
  for(const u of [0,1.2,-1.2,2.4,-2.4,4.2,-4.2,5.4,-5.4])for(const v of [0,1,-1]){
   const c=deviceAnchor(p,f,space,u,v,f.right.z?90:0)
   if(allowed(c))return result(c)
  }
 // A dense custom plot can block every preferred position. Search the
 // remaining strips, without ever forcing a bay through a reserved area.
 for(const f of [faces.balcony,faces.ground,faces.yardRight,faces.yardLeft,faces.yardBack])if(f){
  for(let u=.4-f.width/2;u<f.width/2;u+=.34)for(let v=.4-f.height/2;v<f.height/2;v+=.34){
   const c=deviceAnchor(p,f,space,u,v,f.right.z?90:0)
   if(c.face==='ground'&&(Math.abs(c.x)<1.6||c.z>7.23))continue
   if(allowed(c))return result(c)
  }
 }
 return null
}

