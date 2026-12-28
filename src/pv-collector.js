import {Vector3} from 'three'
import {cableAnchor,cableRoute} from './cable.js'

// A new survey can join parallel inputs on the array side. Preserve paid
// cable lengths from older games and any individually pinned routes.
export const previousWiring=g=>!!g.receipt&&g.receipt.lengths?.entryVersion!==2
const custom=(r,i)=>Number.isFinite(r.tracks?.[i])||r.bends?.[i]?.length
// A pinned group no longer occupies a shared landing. Other ports may
// reclaim it, so their cached routes also depend on this assignment.
export const collectorKey=(record,port)=>port+'|'+record.cables.map((p,i)=>custom(record,i)?-p:p).join(',')
// The same array is compared with many device positions. Only module
// positions, faces and orientations determine the balanced partition.
const layouts=new WeakMap()
export function collectorMap(plan,points,base){
 const n=points.length
 if(n<5||n>12||!Array.from(points).every(p=>p?.isVector3))return base
 const sites=points.map((_,i)=>plan.layout?.[i]?.site??plan.id)
 const yaw=points.map((_,i)=>plan.layout?.[i]?.yaw||0)
 const key=points.map((p,i)=>[sites[i],yaw[i],p.x,p.y,p.z].join(':')).join('|')
 const cache=layouts.get(points)
 if(cache?.key===key)return cache.map.slice()
 const dist=points.map((p,i)=>points.map((q,j)=>p.distanceTo(q)+
  (sites[i]!==sites[j]?1000:0)+(yaw[i]!==yaw[j]?100:0)))
 // Enumerate each feasible grouping once, using the lowest remaining
 // index in its next group. Use half the perimeter for a three-way Y.
 const memo=new Map(),min=n>8?2:1,large=n-min*4
 function choose(mask,left,big){
  if(!left)return {cost:0,groups:[]}
  const index=mask*5+left
  if(memo.has(index))return memo.get(index)
  const i=31-Math.clz32(mask&-mask),rest=mask^(1<<i)
  let best
  function group(ids,remaining,cost){
   const next=choose(remaining,left-1,big-(ids.length-min))
   cost+=next.cost
   if(!best||cost<best.cost-1e-8)best={cost,groups:[ids,...next.groups]}
  }
  for(let j=i+1;j<n;j++)if(rest&(1<<j)){
   const last=rest^(1<<j)
   if(min===2&&big)for(let k=j+1;k<n;k++)if(last&(1<<k))
    group([i,j,k],last^(1<<k),(dist[i][j]+dist[j][k]+dist[k][i])/2)
   if(min===1?big>0:left>big)group([i,j],last,dist[i][j])
  }
  if(min===1&&left>big)group([i],rest,0)
  memo.set(index,best)
  return best
 }
 const result=[],parts=choose((1<<n)-1,4,large).groups
 for(const port of new Set(base)){
  const size=base.filter(k=>k===port).length
  const idx=parts.findIndex(g=>g.length===size)
  if(idx<0)return base
  for(const i of parts.splice(idx,1)[0])result[i]=port
 }
 layouts.set(points,{key,map:result})
 return result.slice()
}
// Crossed pairs can have exactly the same centre. Reserve the landing
// for the lower port first, even when the caller requests MPPT 4 first.
// The 79 mm × 66 mm connector fits within 86 mm of its outlet. Project
// every alternative onto the protected roof so holes and edges still win.
function roofStart({record,points,source,plan,wx,preview,port},center){
 if(!Number.isInteger(port)||port<1||port>4)return null
 const snap=start=>cableAnchor({plan,wx,from:'roof',start,preview})
 const used=[]
 const clear=p=>p&&used.every(q=>p.distanceToSquared(q)>=.18**2)
 const slope=wx.flat?0:wx.al
 for(let n=1;n<=port;n++){
  let at=center
  if(n!==port){
   const ids=record.cables.flatMap((v,i)=>v===n?[i]:[])
   if(ids.length<2||ids.length>3||ids.some(i=>custom(record,i)||source(i)!=='roof'||!points[i]?.isVector3))continue
   at=ids.reduce((v,i)=>v.add(points[i]),new Vector3()).divideScalar(ids.length)
  }
  const origin=snap(at)
  let landing=origin
  if(origin&&!clear(origin)){
   landing=null
   for(let step=1;step<=4&&!landing;step++)for(const d of [.2*step,-.2*step]){
    const across=snap(origin.clone().setX(origin.x+d))
    if(clear(across)){landing=across;break}
    const along=snap(origin.clone().add(new Vector3(0,-Math.sin(slope)*d,Math.cos(slope)*d)))
    if(clear(along)){landing=along;break}
   }
  }
  if(n===port)return landing
  if(landing)used.push(landing)
 }
 return null
}

export function arrayJunction(options){
 const {record,slots,points,source,plan,wx,preview,port,to,end,endDir,mc4,rack,lane}=options
 const from=source(slots[0])
 if(slots.some(i=>source(i)!==from||custom(record,i)||!points[i]?.isVector3))return null
 const center=new Vector3()
 for(const i of slots)center.add(points[i])
 center.divideScalar(slots.length)
 if(from==='ground'&&plan.id==='garden'){
  const first=plan.layout?.[slots[0]]
  if(first&&slots.every(i=>(plan.layout[i]?.yaw||0)===(first.yaw||0))){
   // The module tail in world.js exits 50 mm to the right of centre.
   // Centre the 79 mm splitter itself in the gap between the feet.
   // Use module-local right, so the gap rotates together with the row.
   const yaw=(first.yaw||0)*Math.PI/180
   const right=new Vector3(Math.cos(yaw),0,-Math.sin(yaw))
   const forward=new Vector3(-right.z,0,right.x)
   if(slots.every(i=>Math.abs(points[i].dot(forward)-center.dot(forward))<.015)){
    center.addScaledVector(right,-.05)
    const axis=center.clone().sub(end).setY(0).normalize()
    center.addScaledVector(right,-.0395*axis.dot(right))
   }else if(slots.length===2&&slots.every(i=>Math.abs(points[i].dot(right)-center.dot(right))<.015)){
    // Two modules in one column: keep the common descent clear of the
    // front lead. The 160 mm shift leaves room for two 79 mm mouldings.
    center.addScaledVector(right,end.clone().sub(center).dot(right)>0?.16:-.16)
   }else{
    // A diagonal assignment can put a tee directly under a foot.
    // Where two adjacent columns bound it, use their actual midpoint.
    const x=center.dot(right)
    const columns=points.flatMap((p,i)=>p&&source(i)==='ground'&&(plan.layout[i]?.yaw||0)===(first.yaw||0)?[p.dot(right)-.05]:[])
    const left=Math.max(...columns.filter(v=>v<x)),r=Math.min(...columns.filter(v=>v>x))
    if(x-left>.43&&r-x>.43&&r-left<2.1){
     center.addScaledVector(right,(left+r)*.5-x)
     const axis=center.clone().sub(end).setY(0).normalize()
     center.addScaledVector(right,-.0395*axis.dot(right))
    }
   }
   if(slots.length===3&&slots.some(i=>points[i].clone().sub(center).setY(0).length()<.2)){
    // Keep an inlet under the middle panel, not the opposite outlet.
    center.addScaledVector(center.clone().sub(end).setY(0).normalize(),-.16)
   }
  }
 }
 const start=from==='roof'?roofStart(options,center):cableAnchor({plan,wx,from,start:center,preview})
 if(!start)return null
 const trunk=cableRoute({plan,wx,preview,from,start,to,end,endDir,index:port-1,equipment:true})
 if(!trunk.available||trunk.pts.length<2)return null
 Object.assign(trunk,{mppt:port,mc4,rack,lane})
 const slope=from==='roof'&&!wx.flat?wx.al:0
 const first=points[slots[0]],last=points[slots.at(-1)]
 let next=trunk.pts[1]
 // For a column pair the outlet is 160 mm to one side. Point its
 // inlet pair back into the gap, regardless of which way the battery
 // faces. Otherwise one 79 mm arm can use the entire panel drop before
 // the wire has cleared the underside of the laminate.
 if(from==='ground'&&plan.id==='garden'&&record.loc===3&&rack?.side&&slots.length===2){
  const across=start.clone().sub(first.clone().lerp(last,.5)).setY(0)
  if(Math.abs(across.length()-.16)<.0001&&Math.abs(across.dot(first.clone().sub(last)))<.0001){
   // A route that turns back on the splitter needs some lead-in. Swing
   // both arms as a unit. The shallower drop limits rotation on low rows.
   const towards=next.clone().sub(start).setY(0).normalize()
   across.normalize()
   if(towards.dot(across)<0)across.addScaledVector(towards,Math.min(.40,2*Math.max(0,Math.min(first.y,last.y)-start.y))).normalize()
   next=start.clone().add(across)
   trunk.exit=across
  }
 }
 // On three panels in a straight line the shared outlet sits 160 mm
 // from the middle drop. Facing along that line can put an outer plug
 // beyond the paid cut even with a perfectly straight jacket. Turn the
 // Y across the row without moving its surveyed outlet or either end.
 if(from==='ground'&&plan.id==='garden'&&record.loc===3&&rack?.side&&slots.length===3&&
   !rack.slope&&!rack.cover&&rack.bays?.length===1&&record.acTrack==null&&!record.acBends?.length&&
   record.cables?.every((_,i)=>source(i)==='ground'&&!custom(record,i))){
  const row=last.clone().sub(first).setY(0).normalize()
  const mid=points[slots[1]],offset=start.clone().sub(mid).setY(0)
  const along=offset.dot(row)
  if(first.clone().lerp(last,.5).distanceTo(mid)<.0001&&Math.abs(offset.length()-.16)<.0001&&Math.abs(along)>.16*.7){
   const out=new Vector3(row.z,0,-row.x)
   if(out.dot(offset)<0)out.negate()
   out.addScaledVector(row,Math.sign(along)*.4).normalize()
   next=start.clone().add(out)
   trunk.exit=out
  }
 }
 const {axis,spread}=collectorFrame(from,slope,start,next,first,last)
 trunk.outlet=new Vector3().crossVectors(axis,spread).normalize()
 const paths=slots.map((i,slot)=>{
  const path=cableRoute({plan,wx,preview,from,to:from,start:points[i],end:start,index:i})
  if(!path.available||path.pts.length<2)return null
  return {...path,mppt:port,trunk,branch:{kind:slots.length,slot,axis,side:false,spread,collector:true}}
 })
 return paths.every(Boolean)?paths:null
}

// Orient both mouldings on the supporting surface in the game and lab.
// The outlet is the start of the common run.
export function collectorFrame(from,slope,start,next,first,last){
 const normal=['wall','rail','fence'].includes(from)?new Vector3(0,0,1):new Vector3(0,Math.cos(slope),Math.sin(slope))
 const axis=start.clone().sub(next).projectOnPlane(normal)
 if(axis.lengthSq()<1e-8)axis.set(0,0,-1).applyAxisAngle(new Vector3(1,0,0),slope)
 if(Math.abs(axis.clone().normalize().dot(normal))>.99)axis.set(0,1,0)
 axis.normalize()
 const spread=new Vector3().crossVectors(normal,axis).normalize()
 if(spread.dot(last.clone().sub(first))<0)spread.negate()
 return {axis,spread}
}

// One cut per home run. A module comes with a modelled one metre tail.
// Extra reach at the panel is a separate cut, never another full descent.
export function collectorCuts(lengths,ports){
 const joins=lengths.junctions
 if(!Array.isArray(joins)||!joins.length)return null
 const byPort=new Map(),cuts=[],extra=[]
 for(const j of joins){
  if(!j||!Number.isFinite(j.meters)||j.meters<=0||byPort.has(j.port)||!Array.isArray(j.panels))return null
  const indices=ports.flatMap((p,i)=>p===j.port?[i]:[])
  if(indices.length<2||indices.length!==j.panels.length||indices.some((i,k)=>i!==j.panels[k]))return null
  byPort.set(j.port,j)
 }
 ports.forEach((p,i)=>{
  const node=byPort.get(p)
  if(!node)cuts.push(lengths.dc[i])
  else{
   if(node.panels[0]===i)cuts.push(node.meters+node.panels.reduce((s,k)=>s+Math.max(0,lengths.dc[k]-1),0))
   if(lengths.dc[i]>1+1e-7)extra.push(lengths.dc[i]-1)
  }
 })
 return {cuts,extra}
}
