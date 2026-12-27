import {Box3,Matrix4,Vector3} from 'three'
const V=(...a)=>new Vector3(...a)

// A pair of direct PV leads and the AC return all turn around the same
// corner in a side yard. Stay on the surveyed path at each user pin.
export function sideYard(game,links,result,fits,blocks,intersects,nearby,ac){
 if(!ac||links.length!==2||game.tracks?.some(t=>t!=null)||!links.every(({path:{rack,mc4,trunk}})=>
    rack?.side&&rack.pvRight&&!rack.vertical&&!rack.slope&&!rack.cover&&rack.bays.length===1&&mc4&&!trunk))return
 const front=links[0].path.pts.find(p=>p.z>0&&p.z<.1&&[links[1],ac].every(l=>l.path.pts.some(v=>v.distanceTo(p)<.001)))
 if(!front)return
 const {rack}=links[0].path
 const {center,right,facing,width,depth,base}=rack
 if(base<.039||Math.abs(center.y-rack.height/2-base)>.001||front.distanceTo(center)<1.9)return
 const line=l=>result.get(l)||l.span
 const ordered=links.slice().sort((a,b)=>line(b).knots.at(-1).y-line(a).knots.at(-1).y)
 const tipA=line(ordered[0]).knots.at(-1),tipB=line(ordered[1]).knots.at(-1)
 if(tipA.y-tipB.y<.03||tipA.clone().setY(tipB.y).distanceTo(tipB)>.01)return
 const clamp=n=>Math.min(1,Math.max(0,n))
 const shifted=(l,j)=>{
  const span=line(l),tip=span.knots.at(-1)
  const raw=span.knots.slice()
  // Land below the runner before passing under the cabinet. A guide
  // just outside the case keeps the AC crossing clear of the bearing.
  const d=p=>p.clone().sub(center).dot(right)-width/2
  for(let i=raw.length-2;i>1;i--){
   if(Math.abs(raw[i].clone().sub(center).dot(facing))>depth*.75)continue
   if(raw[i].y>base||raw[i-1].y>base||d(raw[i-1])<.009||d(raw[i])>=.006)continue
   raw.splice(i,0,raw[i-1].clone().lerp(raw[i],(d(raw[i-1])-.006)/(d(raw[i-1])-d(raw[i]))))
  }
  // Preserve the straight socket axis after the last 32 mm of climb.
  const step=raw.findIndex((p,i)=>i&&p.y>tip.y-.018&&p.y-raw[i-1].y>.05&&p.distanceTo(tip)<.06)
  if(step<2||step>=raw.length-2)return
  raw.splice(step,0,raw[step].clone().setY(tip.y-.032))
  const knots=raw.map((p,i,k)=>{
   if(i<2||i>k.length-3||l.path.pins?.some(v=>v.distanceTo(p)<.075))return p
   // All three lines share the same surveyed house corner. Stack
   // the DC jackets over AC there, tapering back onto the paving.
   const rise=clamp((1.28-p.distanceTo(front))/.50)*.025*(j+1)
   if(rise)return p.clone().setY(p.y+rise)
   const local=p.clone().sub(center),s=local.dot(right),z=local.dot(facing),t=s-width/2
   if(Math.abs(z)<depth*.75&&p.y<base+.01&&t>-.012&&t<.29){
    return p.clone().setY(p.y+.024*clamp((t-.006)/.016)*clamp((.29-t)/.125))
   }
   const dist=Math.hypot(p.x-tip.x,p.z-tip.z)
   const delta=clamp((.080-dist)/.038)*clamp((tip.y-p.y)/.032)
   if(delta)return p.clone().addScaledVector(facing,delta*(j?.009:-.024))
   return p
  })
  const turned=new Set(span.turned)
  for(const [i,p] of knots.entries())if(p!==raw[i])turned.add(p)
  const ties=span.ties.map(t=>{
   const i=raw.findIndex((p,j)=>j&&Math.abs(raw[j-1].distanceTo(t.p)+t.p.distanceTo(p)-raw[j-1].distanceTo(p))<1e-7)
   if(i<1)return
   if(raw[i]===knots[i]&&raw[i-1]===knots[i-1])return t
   const u=raw[i-1].distanceTo(t.p)/raw[i-1].distanceTo(raw[i])
   return {...t,p:knots[i-1].clone().lerp(knots[i],u),dir:knots[i].clone().sub(knots[i-1]).normalize()}
  })
  if(ties.every(Boolean))return {...span,knots,ties,turned,rerouted:true}
 }
 const spans=ordered.map(shifted)
 if(spans.some(s=>!s))return
 // Only the side yard is missing from the garden's stand reservations.
 // Use the rotated case, feet, pads and rails from storageRack().
 const obstacles=blocks.slice()
 const matrix=new Matrix4().makeBasis(right,V(0,1,0),facing).setPosition(center.x,0,center.z)
 const inverse=matrix.clone().invert()
 function block(x,z,w,d,y,h){
  const box=new Box3(V(x-w/2,y,z-d/2),V(x+w/2,y+h,z+d/2)).expandByScalar(.0095)
  obstacles.push({box,inverse,bounds:box.clone().applyMatrix4(matrix)})
 }
 block(0,0,width,depth,base,rack.height)
 block(0,depth/2+.013,width+.045,.024,base-.008,.008)
 for(const s of [-1,1]){
  const x=s*width*.372
  block(x,.0065,.071,depth+.013,base-.008,.008)
  for(const z of [-1,1]){
   block(x,z*depth*.345,.042,.038,0,.0085)
   block(x,z*depth*.345,.023,.019,.008,base-.016)
  }
 }
 const reserve=({knots})=>knots.slice(1).map((v,i)=>({u:knots[i],v,
  box:new Box3().setFromPoints([knots[i],v]).expandByScalar(.021)}))
 for(const [i,{knots,turned}] of spans.entries()){
  const peers=[...reserve(line(ac)),...reserve(spans[1-i])]
  for(let j=1;j<knots.length;j++){
   const a=knots[j-1],b=knots[j]
   if(nearby(a,b,peers)||(turned.has(a)||turned.has(b))&&obstacles.some(q=>intersects(a,b,q)))return
  }
 }
 if(!ordered.every((l,j)=>fits(l,spans[j]))){
  for(const l of ordered)if(result.has(l))fits(l,result.get(l))
  return
 }
 ordered.forEach((l,j)=>result.set(l,spans[j]))
}
