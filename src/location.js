// Search in local (u,v) coordinates on the chosen surface, never in the
// air. Scores use exactly the same routing and port assignment as the game.
// This is a bounded search, not a proof of an absolute minimum.
import {deviceAnchor,defaultAnchor,uv,canTurn,machinePose} from './surfaces.js'
import {placementIssue} from './parcel.js'
import {footprint} from './layout.js'
import {wiring} from './wiring.js'
import {terminalPose} from './retrofit-layout.js'

const {max}=Math
// The cable graph inserts a waypoint on each side of a wall penetration.
// In a floor cutaway, keep only the parts of the run inside that room.
// A route can leave and return via a manual waypoint on another face.
export function storeyRuns(path,f,rise){
 const result=[]
 if(!path?.available||!f)return result
 const {x,y,z}=f.origin
 let current=[]
 const close=terminal=>{
  if(current.length>1){
   const run=terminal?{...path,pts:current}:{available:true,pts:current}
   // The short HMS jumper belongs on the appliance floor only.
   if(path.hiAC){
    if(current[0]===path.pts[0])run.hiAC=path.hiAC
    else delete run.hiAC
   }
   result.push(run)
  }
  current=[]
 }
 for(const p of path.pts){
  if(Math.abs(p.x-x)<=f.width/2+.001&&Math.abs(p.z-z)<=f.height/2+.001&&
     p.y>=y-.001&&p.y<y+rise-.001)current.push(p)
  else if(current.length)close(false)
 }
 close(true)
 return result
}
export function placementStudy(plan,faces,device,wx,points,ac,replacement=null){
 const blank={plan,dev:device.id,cables:points.map(()=>null),receipt:replacement?.receipt}
 const cache=new Map()
 const key=c=>[c.face,c.x,c.y,c.z,c.yaw].join('/')
 function model(c){
  const pose=terminalPose(machinePose(faces[c.face],c,device),device)
  return wiring(blank,wx,points,ac,pose,c,device)
 }
 function evaluate(c){
  const k=key(c)
  if(cache.has(k))return cache.get(k)
  let score=null
  if(!placementIssue(plan,c,device,footprint,faces)){
   const loom=model(c)
   if(replacement)score=replacement(loom,c)
   else{
    const proposal=loom.optimize()
    if(proposal)score={anchor:{...c},total:proposal.after.total,ports:proposal.plan.cables}
   }
  }
  if(cache.size>=240)cache.clear()
  cache.set(k,score)
  return score
 }
 function* explore(current){
  const f=faces[current.face]
  const seen=new Set(),proposals=[]
  const first=evaluate(current)
  if(first)proposals.push(first)
  seen.add(key(current))
  const original=current.yaw||0
  function* consider(u,v,yaw=original){
   const c=deviceAnchor(plan,f,device,u,v,yaw)
   const k=key(c)
   if(seen.has(k))return
   seen.add(k)
   const check=evaluate(c)
   if(check)proposals.push(check)
   yield
  }
  const rank=()=>proposals.sort((a,b)=>a.total-b.total)
  // Seed with the current position, module outlets, transfer point and a
  // coarse sweep that also reaches the perimeter and both sides of obstacles.
  const lu=f.width*.5,lv=f.height*.5
  const projected=[...points,ac].map(q=>uv(f,q))
  for(const [u,v] of projected)yield* consider(u,v)
  for(const n of [projected.length,points.length]){
   const mid=k=>projected.slice(0,n).reduce((a,p)=>a+p[k],0)/n
   yield* consider(mid(0),mid(1))
  }
  const rows=lv<1.6?2:4
  for(let j=0;j<=rows;j++)for(let i=0;i<=4;i++)yield* consider(lu*(i/2-1),lv*(j*2/rows-1))
  let du=lu/4,dv=lv/rows
  for(let pass=0;pass<5&&proposals.length;pass++){
   const seeds=rank().slice(0,pass===0?2:1)
   for(const seed of seeds){
    const [u,v]=uv(f,seed.anchor)
    for(const a of [-1,0,1])for(const b of [-1,0,1])if(a||b)yield* consider(u+a*du,v+b*dv)
   }
   du*=.5;dv*=.5
  }
  // On flat surfaces an upright unit can also be turned towards the wiring.
  if(canTurn(f)&&proposals.length){
   const [u,v]=uv(f,rank()[0].anchor)
   for(const yaw of [-135,-90,-45,0,45,90,135,180])yield* consider(u,v,yaw)
  }
  const best=rank()[0]
  if(!best)return null
  const saved=first?max(0,first.total-best.total):null
  return {first,best,saved,checked:proposals.length,tried:seen.size}
 }
 // Compare valid candidates from every surface. The original spot competes
 // on its own surface, even if the coarse sampling would have missed it.
 function* compare(current,progress){
  const first=evaluate(current)
  const rows=[],all=Object.values(faces)
  for(const f of all){
   const start=f.id===current.face?current:defaultAnchor(plan,f,device)
   const result=yield* explore(start)
   const best=result?.best||null
   rows.push({face:f.id,label:f.label,best,checked:result?.checked||0})
   progress?.(rows.length,all.length)
   yield
  }
  rows.sort((a,b)=>(a.best?.total??Infinity)-(b.best?.total??Infinity))
  return {first,rows}
 }
 return {evaluate,explore,compare,model}
}

// Give rendering and pointer input time between groups of candidates.
// A stale proposal can never move a device after a face or phase change.
export function runStudy(study,anchor,done,progress=null){
 const iterator=progress?study.compare(anchor,progress):study.explore(anchor)
 let timer=0,stopped=false
 function work(){
  const limit=performance.now()+6
  do{
   if(stopped)return
   const step=iterator.next()
   if(step.done){done(step.value);return}
  }while(performance.now()<limit)
  timer=setTimeout(work,4)
 }
 timer=setTimeout(work,0)
 return ()=>{stopped=true;clearTimeout(timer)}
}
