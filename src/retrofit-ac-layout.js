import {Box3,Ray,Vector3} from 'three'
import {deviceAnchor,floorY,uv} from './surfaces.js'
import {placementIssue,dimensions} from './parcel.js'
import {footprint} from './layout.js'
import {outletWorld} from './ac-outlet.js'
import {retrofitSurface} from './retrofit-surfaces.js'

// Full model envelopes in metres, including handles and terminals, rounded
// outwards to millimetres. Keep the 2D and project transfer paths mesh-free.
const envelopes={
 streamac5000:[.300,.489,.301],
 sf2400ac:[.483,.283,.321], // Controller with one AB3000X
 sf2400acplus:[.354,.313,.257]
}
export const independentAC=id=>Object.hasOwn(envelopes,id)
const V=(...a)=>new Vector3(...a)
export const floor=.072
export const noACSpace='Keine freie Stellfläche für den AC-Speicher. Bitte die Umgebung prüfen.'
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
export function acLocation(g,id,m,faces,loom){
 const p=g.plan,[w,h,d]=envelopes[id]
 const space={id:'ac-bay',size:[w+.43,Math.max(h+floor,.495)+.055,d+.38],kwh:1,ports:0}
 const elevation=elevations(p)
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
  const base=c.face==='ground'?elevation(c.x,c.z):c.y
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
  c.y=base
  return true
 }
 const result=c=>({...c,x:c.x+.09,y:c.y+floor,yaw:0,tilt:0,w,h,d})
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

