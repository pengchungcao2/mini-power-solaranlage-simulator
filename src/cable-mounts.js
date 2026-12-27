// Installed roof runs only. Never change the surveyed path, a customer
// waypoint, the connector, or the purchased length.
import {Box3,Ray,Vector3} from 'three'
import {mountingHoles} from './hardware.js'

const V=(...a)=>new Vector3(...a)
const {min,max,abs,cos,sin}=Math
const safe=t=>Math.max(0,Math.min(1,t))
const smooth=t=>t*t*(3-2*t)
const axis=V(0,1,0),ray=new Ray(),hit=V()
const cache=new WeakMap()

// Per rack, project into its own axes. Split the two vertical blades from
// the low ballast and foot group so a pair can pass over a stone.
function racks(frames){
 if(cache.has(frames))return cache.get(frames)
 const result=[]
 for(const f of frames){
  if(f.b?.userData.site!=='flat'||!f.place)continue
  const local=p=>p.clone().sub(f.place).applyAxisAngle(axis,-f.yaw)
  const angle=f.rot+Math.PI/2,at=mountingHoles(f.w,f.h,f.a)
  const front=at.y*cos(angle)-f.a.th*.5*sin(angle)
  const rear=-at.y*cos(angle)-f.a.th*.5*sin(angle)
  for(const s of [-1,1]){
   const x=s*at.x
   const box=(r,a,b,h)=>new Box3(V(x-r,-.01,a),V(x+r,h,b)).expandByScalar(.012)
   result.push({local,y:f.place.y,x,foot:box(.116,rear+.082,front-.057,.089),
    blades:[box(.049,rear+.016,rear+.13,.53),box(.047,front-.066,front+.02,.14)]})
  }
 }
 cache.set(frames,result)
 return result
}
function cuts(box,a,b){
 if(box.containsPoint(a))return true
 ray.origin.copy(a)
 ray.direction.subVectors(b,a)
 return !!ray.intersectBox(box,hit)&&hit.distanceToSquared(a)<=ray.direction.lengthSq()
}
function strike(block,points,bladesOnly=false){
 let a=block.local(points[0])
 for(let i=1;i<points.length;i++){
  const b=block.local(points[i])
  if(!bladesOnly&&cuts(block.foot,a,b)||block.blades.some(box=>cuts(box,a,b)))return i
  a=b
 }
 return 0
}

function pitched(link,f){
 // The complete R059 assembly already includes the paired, clipped leads
 // from the junction box to the sleeve at the lower edge (mounts.leadPair).
 // Start the extension at the sleeve, avoiding a second through-rail drop.
 const {span,path}=link,{knots}=span
 if(!f?.at||!knots[0].equals(path.pts[0])||path.pts.length<3)return
 const exit=f.at(.05,-f.h/2-.001,-.060)
 const ahead=f.at(.05,-f.h/2-.042,-.061)
 const stop=path.pts[2],limit=stop.distanceTo(path.pts[1])
 if(stop.z<=ahead.z+.04||path.pins?.some(p=>p.distanceTo(stop)<.001))return
 const i=knots.findIndex((p,i)=>i>0&&p.distanceTo(stop)<min(.14,limit*.13))
 if(i<0||knots[i].z<=ahead.z)return
 const end=knots[i]
 const n=Math.ceil(ahead.distanceTo(end)/.31)
 const head=[exit,ahead]
 for(let j=1;j<n;j++)head.push(ahead.clone().lerp(end,j/n))
 const ties=span.ties.filter(t=>!knots.slice(0,i).includes(t.p))
 for(let j=3;j<head.length-1;j+=2)ties.push({p:head[j],dir:end.clone().sub(ahead).normalize()})
 return {...span,knots:head.concat(knots.slice(i)),ties}
}

// A shallow detour around an upright, keeping its ends and any pins fixed.
function bypass(points,block,whole,locked){
 const i=strike(block,points,!whole)
 if(!i)return points
 const a=points[i-1],b=points[i],side=V(b.z-a.z,0,a.x-b.x).normalize()
 if(!side.lengthSq())return
 const centre=a.clone().lerp(b,.5)
 const radius=whole?.95:.53
 const weights=points.map((p,j)=>locked[j]?0:smooth(safe((radius-p.distanceTo(centre))/(radius*.69))))
 for(let r=.015;r<=.22;r+=.015)for(const sign of [-1,1]){
  const trial=points.map((p,j)=>weights[j]?p.clone().addScaledVector(side,sign*r*weights[j]):p)
  if(!strike(block,trial,!whole))return trial
 }
}
function flat(link,blocks){
 const {span,path}=link,{knots}=span
 if(!blocks.length)return
 const ac=link.id==='ac'
 // Straighten the artificial drop under the panel. Keep a short straight
 // at its socket and use the recovered slack to clear the mounting feet.
 const start=knots[0],drop=path.pts[1]
 const straight=!ac&&drop&&start.y-drop.y>.06&&abs(start.x-drop.x)+abs(start.z-drop.z)<.001
 const j=straight?knots.findIndex((p,i)=>i>1&&p.distanceTo(drop)>.095&&p.y<drop.y+.015):-1
 const original=j>0?[start,start.clone().lerp(drop,.13),...knots.slice(j)]:knots
 const touched=blocks.filter(b=>strike(b,original))
 if(!touched.length&&j<0)return
 let points=[],previous=original[0]
 // Refine only roof segments near a possible crossing.
 for(const p of original){
  if(touched.length&&p.y>blocks[0].y&&previous.y>blocks[0].y&&
    touched.some(b=>abs(b.local(p).x-b.x)<1.25&&abs(b.local(p).z)<1.75)){
   const count=Math.ceil(previous.distanceTo(p)/.065)
   for(let k=1;k<count;k++)points.push(previous.clone().lerp(p,k/count))
  }
  points.push(p)
  previous=p
 }
 const locked=points.map((p,i)=>i<2||p.distanceTo(points.at(-1))<1.5||path.pins?.some(v=>p.distanceTo(v)<.095))
 for(const b of touched){
  const turn=bypass(points,b,ac,locked)
  if(turn)points=turn
 }
 // Drape jackets above low stones; approach with a smooth rise and fall.
 for(const b of touched){
  const local=points.map(b.local)
  const rise=local.map(p=>Math.max(0,b.foot.max.y+.008-p.y))
  for(let i=1;i<points.length;i++){
   if(!cuts(b.foot,local[i-1],local[i]))continue
   for(let k=0;k<points.length;k++){
    if(locked[k]||!rise[k])continue
    const dist=min(local[k].distanceTo(local[i]),local[k].distanceTo(local[i-1]))
    const y=b.y+local[k].y+rise[k]*smooth(safe(1-dist/.34))
    if(y>points[k].y)points[k]=points[k].clone().setY(y)
   }
  }
 }
 if(blocks.some(b=>strike(b,points)))return
 const ties=span.ties.map(t=>{
  const i=points.indexOf(t.p)
  if(i>=0)return t
  let nearest=1
  for(let j=2;j<points.length-1;j++)if(t.p.distanceToSquared(points[j])<t.p.distanceToSquared(points[nearest]))nearest=j
  return {...t,p:points[nearest],dir:points[nearest+1].clone().sub(points[nearest-1]).normalize()}
 })
 return {...span,knots:points,ties}
}
export function clearMounts(game,link,frames){
 const f=frames[link.id]
 if(f?.b?.userData.site==='pitch')return pitched(link,f)
 if(game.plan.id==='flat')return flat(link,racks(frames))
}
export function mountConflict(game,link,frames,span){
 return game.plan.id==='flat'&&racks(frames).some(b=>strike(b,span.knots))
}
