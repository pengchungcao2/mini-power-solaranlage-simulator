// The two HMS sockets on a side share a surveyed drop. Let the upper
// jacket sweep forward before the lower one rises, in inverter space.
import {Box3,Matrix4,Line3,MathUtils,Vector3} from 'three'

// Keep the low cradle separate from the case. A world-space box around
// both closes the gap in front of the runner when the stand rotates.
function standBlocks(stand){
 const inverse=stand.matrixWorld.clone().invert(),blocks=[]
 for(const part of stand.children){
  const box=new Box3()
  part.traverseVisible(mesh=>{
   if(!mesh.isMesh||mesh.geometry.type==='PlaneGeometry')return
   const source=mesh.geometry
   if(!source.boundingBox)source.computeBoundingBox()
   if(mesh.isInstancedMesh){
    for(let i=0;i<mesh.count;i++){
     const m=new Matrix4()
     mesh.getMatrixAt(i,m)
     m.premultiply(mesh.matrixWorld).premultiply(inverse)
     const box=source.boundingBox.clone().applyMatrix4(m).expandByScalar(.012)
     blocks.push({box,inverse,bounds:box.clone().applyMatrix4(stand.matrixWorld)})
    }
    return
   }
   box.union(source.boundingBox.clone().applyMatrix4(inverse.clone().multiply(mesh.matrixWorld)))
  })
  if(box.isEmpty())continue
  box.expandByScalar(.012)
  blocks.push({box,inverse,bounds:box.clone().applyMatrix4(stand.matrixWorld)})
 }
 return blocks
}

// Four-input HMS cradle in equipment.cradle(): the uprights are at
// ±109 mm. A pair can pass between the two shoes or around the back of
// the foot. The inflated instance boxes, not the guide points, decide fit.
function underStand(old,knots,end,{inverse,matrix,side,level}){
 const start=old.findIndex(p=>p.y<level+.05)
 if(start<2||end<=start||!knots[end])return false
 const local=p=>p.clone().applyMatrix4(inverse)
 const from=local(knots[start]),to=local(knots[end]),sign=Math.sign(from.x)
 if(Math.abs(from.x)<.24||sign*to.x>-.2)return false
 const controls=[from]
 for(const [x,z] of [[.11,side],[-.11,-.076]]){
  const next=old.find(p=>sign*local(p).x<x)
  if(!next||Math.abs(local(next).z)>.15)continue
  for(const d of [.04,-.04])controls.push(new Vector3(sign*(x+d),level-matrix.elements[13],z))
 }
 controls.push(to)
 for(let i=start+1;i<end;i++){
  const x=local(knots[i]).x
  if(sign*x>=sign*from.x||sign*x<=sign*to.x)continue
  const j=controls.findIndex(p=>sign*p.x<sign*x)
  const a=controls[j-1],b=controls[j]
  knots[i].copy(a).lerp(b,(a.x-x)/(a.x-b.x)).applyMatrix4(matrix)
 }
 return true
}

// Measure back from the plug. Keep both ends of the rigid approach and
// the panel outlet in place. Map every clip onto its original fraction
// of the displaced segment, even when it rests between two new samples.
function sweep(span,reach,offset,lane){
 const path=span.knots,old=[path.at(-1)],knots=[path.at(-1)],turned=new Set(span.turned)
 if(path.at(-1).distanceTo(path.at(-2))>.048)return
 const cuts=[.07,.095,.12,.14,reach-.22,reach-.176,reach-.132,reach-.088,reach-.044,reach]
 const step=MathUtils.smoothstep
 let end
 function add(p,s){
  old.push(p)
  if(s<=.048||s>=reach){knots.push(p);return}
  const q=p.clone().addScaledVector(offset,step(s,.048,.14)*(1-step(s,reach-.22,reach)))
  knots.push(q)
  turned.add(q)
  end=knots.length
 }
 let s=0
 for(let i=path.length-1;i>0;i--){
  const a=path[i],b=path[i-1],len=a.distanceTo(b)
  if(i<=2&&s<reach)return
  if(i<path.length-1&&s<reach){
   if(lane){
    const part=Math.min(reach-s,len),n=Math.ceil(part/.02)
    for(let j=1;j<=n;j++){
     const d=part*j/n
     if(d<len-.001)add(a.clone().lerp(b,d/len),s+d)
    }
   }else for(const t of cuts)if(t>s+.001&&t<s+len-.001)add(a.clone().lerp(b,(t-s)/len),t)
  }
  s+=len
  add(b,s)
 }
 if(lane&&!underStand(old,knots,end,lane))return
 old.reverse();knots.reverse()
 const chord=new Line3(),closest=new Vector3()
 const ties=span.ties.map(t=>{
  for(let i=1;i<old.length;i++){
   if(old[i]===knots[i]&&old[i-1]===knots[i-1])continue
   chord.set(old[i-1],old[i])
   if(chord.closestPointToPoint(t.p,true,closest).distanceToSquared(t.p)>1e-12)continue
   const a=knots[i-1],b=knots[i]
   return {...t,p:a.clone().lerp(b,chord.closestPointToPointParameter(t.p,true)),dir:b.clone().sub(a).normalize()}
  }
  return t
 })
 return {...span,knots,ties,turned,rerouted:true}
}

export {sweep as sweepDrop}

export function separateHms(game,links,appliance,result,fits,blocks,intersects,nearby,ac,steer,detour){
 if(!ac||links.length<2||links.length>4||links.some(l=>!l.path.mc4||!l.path.groundStart||l.path.rack||l.path.trunk||
    l.path.pins?.length||game.tracks?.[l.id]!=null||game.bends?.[l.id]?.length))return
 const current=l=>result.get(l)||l.span
 const solids=[...blocks.filter(b=>!b.cabinet),...standBlocks(appliance)]
 const front=new Vector3(0,0,1).applyQuaternion(appliance.quaternion)
 function edges(l){
  const path=current(l).knots
  return path.slice(1).map((v,i)=>({u:path[i],v,link:l,box:new Box3().setFromPoints([path[i],v]).expandByScalar(.021)}))
 }
 const paths=new Map([...links,ac].map(l=>[l,edges(l)]))
 for(const link of [...links].sort((a,b)=>current(b).knots.at(-1).y-current(a).knots.at(-1).y)){
  const peers=[...links,ac].filter(l=>l!==link).flatMap(l=>paths.get(l))
  const src=current(link)
  // The final straight mates with the socket. Every other chord must
  // clear the feet, case, module and ballast, and the full AC/DC loom.
  const blocked=k=>k.some((v,i)=>i&&(nearby(k[i-1],v,peers)||
    i<k.length-1&&solids.some(b=>intersects(k[i-1],v,b))))
  if(!blocked(src.knots))continue
  const accept=p=>p&&!blocked(p.knots)&&fits(link,p)
  const offset=(out,lift)=>front.clone().multiplyScalar(out).setY(lift)
  let candidate
  outer:for(const reach of [.5,.95,1.8])for(const [out,lift] of [[.032,0],[0,.034],[.032,.043],[.032,.025],[-.032,.025]]){
   const next=sweep(src,reach,offset(out,lift))
   if(!next)break outer
   if(accept(next)){candidate=next;break outer}
  }
  if(!candidate){
   // A diagonal entry can leave sufficient length for a foot that the
   // first pass could not afford. Retry only an unmodified automatic run.
   const short=!result.has(link)&&sweep(src,.5,offset(0,.034))
   const improved=short&&steer(link,short,blocks,peers,false,fits)
   if(improved&&!blocked(improved.knots))candidate=improved
   else{
    const matrix=appliance.matrixWorld,inverse=matrix.clone().invert()
    const level=link.path.groundStart.y+.006
    lanes:for(const side of [0,-.076])for(const shift of [offset(0,0),offset(.032,.025)]){
     const next=sweep(improved||src,1.1,shift,{matrix,inverse,side,level})
     if(accept(next)){candidate=next;break lanes}
    }
   }
  }
  if(!candidate&&link.path.pts?.length===5&&src.knots[0].z>1.26&&src.knots.at(-1).z>1.26)
   candidate=reroute(link,src,peers,solids,front,detour,accept,nearby,intersects)
  if(candidate){
   result.set(link,candidate)
   paths.set(link,edges(link))
  }
 }
}


// On a rotated stand behind the array the same run may cross a foot,
// another lead and the grid cable. A local sweep cannot free all three.
// Give the existing obstacle solver the full span between the grips.
// Only try this on an automatic, unpinned ground connection.
function reroute(link,span,peers,solids,front,detour,accept,nearby,intersects){
 const k=span.knots,source=k[0],tip=k.at(-1),arm=k.at(-2),axis=link.path.mc4.axis
 if(source.distanceTo(k[1])<.038||span.ties.some(t=>t.base||t.bundle))return
 const from=source.clone().lerp(k[1],.038/source.distanceTo(k[1]))
 const area=new Box3().setFromPoints([from,arm]).expandByScalar(.40)
 const blocks=solids.filter(q=>q.bounds.intersectsBox(area))
 const close=peers.filter(q=>q.box.intersectsBox(area))
 const clear=(a,b)=>!nearby(a,b,close)&&!blocks.some(q=>intersects(a,b,q))
 if(!clear(source,from))return
 const available=link.path.meters-.035-source.distanceTo(from)-tip.distanceTo(arm)
 const approaches=[]
 for(const [dx,dz,dy] of [[.016,0,.03],[.012,.035,.025],[.01,-.032,.024]]){
  const to=arm.clone().addScaledVector(axis,dx).addScaledVector(front,dz)
  to.y-=dy
  if(clear(to,arm))approaches.push(to)
 }
 for(const retry of [false,true])for(const to of approaches.slice(0,retry?2:3)){
  const raw=detour(from,to,blocks,available-arm.distanceTo(to),close,retry)
  if(!raw)continue
  for(const path of [rounded(raw,clear),raw]){
   const knots=[source,...path,arm,tip],lengths=[0]
   for(let i=1;i<path.length;i++)lengths.push(lengths[i-1]+path[i].distanceTo(path[i-1]))
   const ties=span.ties.map((t,j)=>{
    const d=(j+.5)/span.ties.length*lengths.at(-1)
    const i=lengths.findIndex(v=>v>=d),a=path[i-1],b=path[i]
    return {...t,p:a.clone().lerp(b,(d-lengths[i-1])/(lengths[i]-lengths[i-1])),dir:b.clone().sub(a).normalize()}
   })
   const candidate={...span,knots,ties,turned:new Set(path),rerouted:true}
   if(accept(candidate))return candidate
  }
 }
}

// Soften each free bend independently. A neighbouring foot may prevent
// rounding one corner without preventing the next.
function rounded(path,clear){
 const points=[path[0]]
 for(let i=1;i<path.length-1;i++){
  const a=path[i-1],p=path[i],b=path[i+1]
  const r=Math.min(.045,p.distanceTo(a)*.3,p.distanceTo(b)*.3)
  const before=p.clone().lerp(a,r/p.distanceTo(a)),after=p.clone().lerp(b,r/p.distanceTo(b))
  const arc=[before]
  for(const t of [.25,.5,.75,1])arc.push(before.clone().lerp(p,t).lerp(p.clone().lerp(after,t),t))
  if(arc.every((v,j)=>!j||clear(arc[j-1],v)))points.push(...arc)
  else points.push(p)
 }
 points.push(path.at(-1))
 return points
}
