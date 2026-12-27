// A paid run may use the slack left by its rounded bends. The survey,
// terminal mouldings, cable lengths and manual waypoints are never edited.
import {Box3,Matrix4,Vector3,Ray,Raycaster,Line3} from 'three'
import {floorGuide} from './device-shelter.js'
import {separateHms,sweepDrop} from './mc4-floor.js'
import {separateSolix} from './solix-floor.js'
import {separateWallLeads,wallObstacles} from './wall-leads.js'
import {routeYard} from './yard-routing.js'

const V=(...a)=>new Vector3(...a)
const {min,max,abs}=Math
const clearance=.011,gap=.019 // outer jacket 8.15 mm, band 9 mm
const cached=new WeakMap()

// One-time reduction of each shared mount mesh. A single bounding box
// would close off the centre of every module. Split the triangle soup
// into separate feet and ends, keeping low plates separate from ballast
// and upright hardware. Every triangle stays inside its measured box.
function envelopes(geometry){
 const {index,attributes:{position:p}}=geometry
 const prior=cached.get(geometry)
 if(prior?.version===p.version)return prior.boxes
 const buckets=new Map(),a=V(),b=V(),c=V()
 // Rounded edges on a ballast block include low triangles. Classify
 // that whole plate independently of the substantially narrower feet.
 const extents=new Box3().setFromBufferAttribute(p)
 const plate=extents.min.y>.01&&extents.max.y<.095&&extents.max.y-extents.min.y>.06
 for(let i=0;i<(index?.count??p.count);i+=3){
  a.fromBufferAttribute(p,index?index.getX(i):i)
  b.fromBufferAttribute(p,index?index.getX(i+1):i+1)
  c.fromBufferAttribute(p,index?index.getX(i+2):i+2)
  const h=max(a.y,b.y,c.y)
  const key=(a.x+b.x+c.x>0?1:0)+(a.z+b.z+c.z>0?2:0)+(plate?12:h<.035?0:h<.096?4:8)
  if(!buckets.has(key))buckets.set(key,new Box3())
  buckets.get(key).expandByPoint(a).expandByPoint(b).expandByPoint(c)
 }
 cached.set(geometry,{version:p.version,boxes:buckets})
 return buckets
}

function measured(local,matrix,foot=false){
 const box=local.clone().expandByScalar(clearance)
 const bounds=box.clone().applyMatrix4(matrix)
 const tips=[]
 if(foot){
  for(const x of [box.min.x-.005,box.max.x+.005])for(const z of [box.min.z-.005,box.max.z+.005])
   tips.push(V(x,0,z).applyMatrix4(matrix))
 }
 return {box,bounds,tips,inverse:matrix.clone().invert(),foot}
}

function solids(frames,plan,appliance){
 const all=[]
 for(const f of frames){
  const b=f.b
  if(!b||!f.Q||!f.center||!f.a)return
  b.updateWorldMatrix(true,true)
  const merged=new Map()
  b.traverseVisible(mesh=>{
   if(!mesh.isMesh)return
   for(const [k,box] of envelopes(mesh.geometry)){
    if(!mesh.matrixWorld.equals(b.matrixWorld))all.push(measured(box,mesh.matrixWorld,true))
    else if(merged.has(k))merged.get(k).union(box)
    else merged.set(k,box.clone())
   }
  })
  for(const box of merged.values())all.push(measured(box,b.matrixWorld,true))
  // Keep the laminate and rear frame in the module's own tilted plane.
  const matrix=new Matrix4().makeRotationFromQuaternion(f.Q).setPosition(f.center)
  const corner=V(f.w/2,f.h/2,f.a.th/2+.005)
  all.push(measured(new Box3(corner.clone().negate(),corner),matrix))
 }
 if(appliance)all.push({...measured(new Box3().setFromObject(appliance),new Matrix4()),cabinet:true})
 for(const item of plan.scenery||[]){
  const w=item.kind==='house'?8*(item.scale||1):['tree','pine'].includes(item.kind)?(item.crownOnly?.70:.78*(item.scale||1)):0
  if(!w)continue
  const r=w*.5+.06
  all.push(measured(new Box3(V(-r,0,-r),V(r,2,r)),new Matrix4().makeRotationY((item.yaw||0)*Math.PI/180).setPosition(item.x,0,item.z)))
 }
 return all
}

const line=new Ray(),head=V(),exit=V()
export function intersects(a,b,block){
 const {box,bounds,inverse}=block
 if(min(a.x,b.x)>bounds.max.x||max(a.x,b.x)<bounds.min.x||
    min(a.z,b.z)>bounds.max.z||max(a.z,b.z)<bounds.min.z||
    min(a.y,b.y)>bounds.max.y||max(a.y,b.y)<bounds.min.y)return false
 line.origin.copy(a).applyMatrix4(inverse)
 if(box.containsPoint(line.origin))return true
 head.copy(b).applyMatrix4(inverse)
 line.direction.subVectors(head,line.origin)
 return !!line.intersectBox(box,exit)&&exit.distanceToSquared(line.origin)<=line.direction.lengthSq()
}

const chord=new Line3(),closest=V()
// A pair includes its lacing bands. Keep two full envelopes apart,
// even on a diagonal and even if their projected centres never cross.
export function nearby(a,b,peers){
 line.origin.copy(a)
 line.direction.subVectors(b,a)
 const length=line.direction.length()
 if(length<1e-6)return true
 line.direction.divideScalar(length)
 const left=min(a.x,b.x),right=max(a.x,b.x),back=min(a.z,b.z),front=max(a.z,b.z)
 const low=min(a.y,b.y),high=max(a.y,b.y)
 for(const {u,v,box,radius=gap} of peers){
  if(left>box.max.x||right<box.min.x||back>box.max.z||front<box.min.z||
     low>box.max.y||high<box.min.y)continue
  if(line.distanceSqToSegment(u,v,closest)>=radius**2)continue
  if(closest.distanceToSquared(a)<=length**2||
     chord.set(u,v).closestPointToPoint(b,true,closest).distanceToSquared(b)<radius**2)return true
 }
 return false
}

function detour(start,end,blocks,budget,peers,retry,manual=false,underRack=false){
 const dir=end.clone().sub(start).setY(0),length=dir.length()
 if(length<.2)return
 dir.normalize()
 const along=p=>(p.x-start.x)*dir.x+(p.z-start.z)*dir.z
 const across=p=>(p.x-start.x)*dir.z-(p.z-start.z)*dir.x
 const y=min(.066,max(start.y,end.y))
 const at=(s,h,dx=0)=>start.clone().addScaledVector(dir,s).setY(h).add(V(dir.z*dx,0,-dir.x*dx))
 // The corner samples stand outside the obstacle. A final relaxation
 // tightens their bends before the actual insulated lengths are tested.
 const route=[{p:start,s:0,cost:0},{p:end,s:length,cost:Infinity}]
 budget+=.035
 const clear=(a,b)=>!blocks.some(q=>intersects(a,b,q))&&!nearby(a,b,peers)
 const seen=new Set()
 function offer(p){
  const s=along(p)
  if(s<.01||s>length-(manual?.002:.01)||abs(across(p))>.36||p.distanceTo(start)+p.distanceTo(end)>budget)return
  const key=p.toArray().map(n=>Math.round(n*1000)).join('/')
  if(seen.has(key))return
  seen.add(key)
  route.push({p,s,cost:Infinity})
 }
 for(const block of blocks){
  if(!block.foot)continue
  const {tips,bounds}=block
  if(min(...tips.map(across))>.33||max(...tips.map(across))<-.33)continue
  for(const p of tips)offer(p.clone().setY(y))
  const h=bounds.max.y+.002
  if(h>.175||h<=y)continue
  if(!intersects(start,end,block))continue
  for(const p of tips)offer(p.clone().setY(h))
  if(h>.125)for(const edge of [0,2]){
   for(const fraction of [.24,.76])offer(tips[edge].clone().lerp(tips[edge+1],fraction).setY(h))
  }
  const cut=(v,w)=>{
   line.origin.copy(v).applyMatrix4(block.inverse)
   line.direction.copy(w).applyMatrix4(block.inverse).sub(line.origin)
   line.intersectBox(block.box,exit)
   return length*exit.distanceTo(line.origin)/line.direction.length()
  }
  const left=cut(start,end)-.012,right=length-cut(end,start)+.012
  // A fixed corner can start immediately after a ballast edge. Add a
  // nearly vertical descent, keeping the full block and peer clearance.
  if(manual&&right>length-.01)offer(at(length-.003,h))
  for(const [s,k] of [[left,-1],[right,1]]){
   offer(at(s,h))
   offer(at(s+k*.36,y))
  }
 }
 for(const {u,v} of peers){
  const l=across(u),r=across(v)
  if(l*r>0||abs(l-r)<1e-5)continue
  const p=u.clone().lerp(v,l/(l-r))
  const s=along(p),w=.023*u.distanceTo(v)/abs(l-r)
  if(w>.28||p.y>.15)continue
  for(const k of [-1,1]){
   offer(at(s+k*w,p.y+.024))
   offer(at(s+k*(w+.15),y))
  }
 }
 if(retry){
  // Cross-row tees can point at the opposing leg of another tee.
  // Sample the centre, each edge of the 90 mm runner and either
  // side of the 230 mm ballast. Also offer a short exit alongside
  // neighbouring terminals, within the last two connector lengths.
  // Leave room for the actual foot and peer projections on long
  // diagonals. A uniform 220 mm mesh can exhaust the candidate limit.
  const step=underRack?max(.22,length/17):.22
  for(let s=.16;s<length-.025;s+=step)for(const h of [y,y+.04,y+.08])
   for(const w of [-.13,-.055,0,.055,.13])offer(at(s,h,w))
  for(const d of [.016,.03,.07,.155])for(const w of [-.045,0,.045])for(const h of [y,y+.036]){
   offer(at(length-d,h,w));offer(at(d,h,w))
  }
 }
 if(route.length>(retry?512:200))return
 route.sort((a,b)=>a.s-b.s)
 for(let i=1;i<route.length;i++){
  const to=route[i],remaining=to.p.distanceTo(end)
  const step=manual&&to.p===end ? .002 : .012
  for(let j=0;j<i;j++){
   const from=route[j]
   if(!Number.isFinite(from.cost)||to.s-from.s<step)continue
   const distance=from.p.distanceTo(to.p)
   if(max(from.p.y,to.p.y)>y+.002&&distance>.94)continue
   const cost=from.cost+distance
   if(cost>=to.cost||cost+remaining>budget)continue
   if(!clear(from.p,to.p))continue
   to.cost=cost;to.prev=from
  }
 }
 const last=route.at(-1)
 if(!last.prev)return
 const path=[]
 for(let k=last;k;k=k.prev)path.push(k.p)
 for(let pass=0;pass<4;pass++)for(let i=1;i<path.length-1;i++){
  const a=path[i-1],p=path[i],b=path[i+1]
  const target=a.clone().lerp(b,p.distanceTo(a)/(p.distanceTo(a)+p.distanceTo(b)))
  if(p.distanceToSquared(target)<.001**2)continue
  // At a tight corner a plate may block horizontal movement while
  // leaving room to smooth the rise, or vice versa. The fallback can
  // adjust one at a time, accepting only shorter, clear chords.
  const targets=retry?[target,p.clone().setY(target.y),target.clone().setY(p.y)]:[target]
  for(const v of targets)for(let t=1;t>=.03125;t*=.5){
   const q=path[i].clone().lerp(v,t)
   if(q.distanceTo(a)+q.distanceTo(b)>=path[i].distanceTo(a)+path[i].distanceTo(b))continue
   if(clear(a,q)&&clear(q,b)){path[i]=q;break}
  }
 }
 return path.reverse()
}

function steer(link,span,blocks,others,trunk,fits,retry=false,locked){
 const {ties}=span
 const knots=span.knots.slice()
 // The first sampled point of a home run can be well beyond the
 // adjacent foot. Keep its axis and land the first guide at 20 mm.
 if(trunk&&knots[0].distanceTo(knots[1])>.03)
  knots.splice(1,0,knots[0].clone().lerp(knots[1],.020/knots[0].distanceTo(knots[1])))
 let length=link.path.mc4?.035:0
 for(let i=1;i<knots.length;i++)length+=knots[i-1].distanceTo(knots[i])
 const slack=link.path.meters-length-.002
 const branch=!!link.path.trunk
 const {rack}=link.path
 const reverse=!branch&&!trunk&&link.path.mc4&&rack?.side&&!rack.vertical&&!rack.slope&&
  !rack.cover&&rack.bays.length===1&&link.path.pts?.length===5&&link.points?.length>4&&
  link.path.pts[2].clone().sub(link.path.pts[1]).setY(0).normalize().dot(rack.right)<=-.7&&
  knots[0].clone().sub(rack.center).dot(rack.right)>1&&others.some(q=>q.shared&&q.link!==link)
 let blocked=false
 // Very short floor runs sometimes start with a visually overlong
 // connector bend. Allow a proposal, never a budget overrun in fits().
 if(slack<-.035&&!branch)return
 const ground=p=>p.y>.052&&p.y<(branch?.24:.067)&&p.z>=1.26&&!span.raised?.has(p)&&!locked?.has(p)
 for(let i=1;i<knots.length-3;i++){
  if(!ground(knots[i]))continue
  const first=i
  while(i+1<knots.length-(branch?4:2)&&ground(knots[i+1]))i++
  if(i===first)continue
  // Leave the originally surveyed convergence at the equipment alone.
  // A floor stand can be approached through a recessed slot; do not
  // try to solve the cable tray itself as if it were open paving.
  let end=i
  const shared=new Set()
  while(end>first+1){
   const p=knots[end]
   // A rotated floor stand can have two automatic approaches already
   // sharing a centreline. Backtracking until they part can skip the
   // entire array. Keep their existing approach corridor available.
   if(!trunk&&!branch)for(const q of others){
    if(q.shared&&q.link!==link&&q.box.containsPoint(p)&&
      chord.set(q.u,q.v).closestPointToPoint(p,true,closest).distanceToSquared(p)<.005**2)shared.add(q.link)
   }
   if(!blocks.some(s=>!s.foot&&s.bounds.containsPoint(p)&&s.box.containsPoint(head.copy(p).applyMatrix4(s.inverse)))&&
      !others.some(q=>q.link!==link&&!shared.has(q.link)&&q.box.containsPoint(p)&&chord.set(q.u,q.v).closestPointToPoint(p,true,closest).distanceToSquared(p)<gap**2))break
   end--
  }
  // A diagonal arrival can pass a levelling foot before entering the
  // rack. End the straight search before that fillet, retaining the
  // original 2 mm straightness guard and all surveyed points.
  if(reverse){
   const start=knots[first],dir=knots[end].clone().sub(start).setY(0).normalize()
   if(dir.dot(rack.right)<=-.7&&knots.slice(first,end+1).some(p=>abs((p.x-start.x)*dir.z-(p.z-start.z)*dir.x)>.002)){
    const guide=link.points[2]
    while(end>first+1&&knots[end].clone().sub(guide).dot(dir)>-.072)end--
   }
  }
  let a=knots[first]
  const b=knots[end]
  // The eased drop can open a longer trial chord. Only the actual
  // transported sleeves in fits() decide whether the route is affordable.
  const credit=reverse?.28*knots[0].distanceTo(knots[1]):0
  let budget=a.distanceTo(b)+slack+(first>2?.028+credit:0)
  if(branch&&first===1&&knots[0].distanceTo(a)>.048){
   // The Y body displaces its incoming sockets from the surveyed tee.
   // A diagonal drop can reclaim the surplus vertical leg, retaining
   // a straight 28 mm tail and the surveyed axis on both connectors.
   let leg=0
   for(let j=1;j<=end;j++)leg+=knots[j-1].distanceTo(knots[j])
   a=knots[0].clone().lerp(a,.028/knots[0].distanceTo(a))
   budget=leg-.028+slack
  }
  const axis=b.clone().sub(a).setY(0)
  const length=axis.length()
  if(length<.20)continue
  axis.normalize()
  const t=p=>(p.x-a.x)*axis.x+(p.z-a.z)*axis.z
  const straight=knots.slice(first,end+1)
  if(straight.some(p=>abs((p.x-a.x)*axis.z-(p.z-a.z)*axis.x)>.002))continue
  const bounds=new Box3().setFromPoints([a,b]).expandByScalar(.375)
  const near=blocks.filter(s=>bounds.intersectsBox(s.bounds))
  const inLane=p=>abs((p.x-a.x)*axis.z-(p.z-a.z)*axis.x)<.036&&abs(p.y-b.y)<.05
  const peers=others.filter(q=>q.link!==link&&bounds.intersectsBox(q.box)&&
   !(shared.has(q.link)&&(inLane(q.u)||inLane(q.v))))
  if(!reverse&&!straight.some((v,j)=>j&&(near.some(q=>q.foot&&intersects(straight[j-1],v,q))||nearby(straight[j-1],v,peers))))continue
  blocked=true
  const path=detour(a,b,near,budget,peers,retry,!!locked)
  if(!path)continue
  const out=[...knots.slice(0,first),...path,...knots.slice(end+1)]
  const turned=new Set(span.turned)
  for(const p of path)turned.add(p)
  const clips=ties.map(c=>{
   if(!straight.includes(c.p))return c
   const s=t(c.p),j=max(1,path.findIndex(p=>t(p)>=s))
   const u=path[j-1],v=path[j]
   return {...c,p:u.clone().lerp(v,(s-t(u))/(t(v)-t(u))),dir:v.clone().sub(u).normalize()}
  })
  const proposal={...span,knots:out,ties:clips,turned,rerouted:true}
  // The reverse fan needs spare cable at the far end. Ease the module
  // drop first when possible, leaving a straight sleeve on its axis.
  const extent=a.distanceTo(path[1])
  const ease=!trunk&&!branch&&first>=3&&knots[1].y-a.y>=.03&&knots[1].y-a.y<=.085&&
   extent>=.26&&(!locked||!knots.slice(0,first).some(p=>locked.has(p)))&&
   !ties.some(c=>(!locked||straight.includes(c.p))&&t(c.p)<.23)
  if((!reverse&&!locked||!ease)&&fits(link,proposal))return proposal
  // A low module outlet can leave very little slack at the first
  // quarter-turn. Ease the drop before its first strap, retaining the
  // moulded outlet, direction and every strap on the straight section.
  if(!ease)continue
  const release=reverse?min(.50,1-.036/knots[1].distanceTo(knots[0])):.22
  const drop=[knots[1].clone().lerp(knots[0],max(0,release))],target=a.clone().lerp(path[1],.21/extent)
  for(const s of [.25,.5,.75,1]){
   const q=drop[0].clone().lerp(target,s)
   q.y=target.y+(drop[0].y-target.y)*(1-s)**2
   drop.push(q)
  }
  if(drop.some((v,j)=>j&&(near.some(q=>intersects(drop[j-1],v,q))||nearby(drop[j-1],v,peers)))){
   if((reverse||locked)&&fits(link,proposal))return proposal
   continue
  }
  for(const p of drop)turned.add(p)
  proposal.knots=[knots[0],...drop,...out.slice(first+1)]
  if(fits(link,proposal))return proposal
 }
 if(blocked&&!retry&&(trunk||branch||reverse))return steer(link,span,blocks,others,trunk,fits,true)
}

// The middle leg of a three-way collector can approach from behind,
// directly over the two inlet sleeves. Turn around above the last
// straight instead of cutting through the sleeves on the way down.
function seatCollector(link,span,blocks,edges,fits){
 const {knots,ties}=span,tip=knots.at(-1),shoulder=knots.at(-2)
 const {axis,spread}=link.path.branch
 // The spine has a three-step fillet at the 13 mm moulded shoulder.
 const approach=knots.at(-6),start=ties.at(-1)?.p
 if(!approach||!start||approach.clone().sub(tip).dot(axis)>=0||approach.y<=tip.y||
    start.y<=tip.y||start.distanceTo(tip)>.45)return
 // Keep the last clip in place even if it lies inside a long chord.
 const cut=knots.findIndex((p,i)=>i&&chord.set(knots[i-1],p)
  .closestPointToPoint(start,true,closest).distanceToSquared(start)<1e-12)
 if(cut<2||cut>knots.length-6||knots[cut-1].distanceTo(start)<1e-6)return
 const peers=edges.filter(q=>q.link!==link)
 // Keep the 17 mm radius and the last straight. If the vertical
 // return runs out of clearance or cable, roll its plane 30 degrees
 // toward the incoming clip and pass above the neighbouring trunk.
 const side=Math.sign(start.clone().sub(tip).dot(spread))
 for(const roll of [0,side*Math.PI/6]){
  const up=V(0,Math.cos(roll),0).addScaledVector(spread,Math.sin(roll))
  const arc=[start]
  for(let i=0;i<7;i++){
   const theta=i*Math.PI/7
   arc.push(shoulder.clone().addScaledVector(axis,.017*Math.sin(theta))
    .addScaledVector(up,.017*(1+Math.cos(theta))))
  }
  if(roll&&nearby(start,arc[1],peers))arc.splice(1,0,start.clone().lerp(arc[1],.5).setY(tip.y+.064))
  arc.push(shoulder)
  if(arc.some((v,i)=>i&&(nearby(arc[i-1],v,peers)||blocks.some(q=>intersects(arc[i-1],v,q)))))continue
  const proposal={...span,knots:[...knots.slice(0,cut),...arc,tip],turned:new Set([...span.turned,...arc])}
  if(fits(link,proposal))return proposal
 }
}

// A few wall leads converge before the last straight reaches the
// stairs. Offset a whole conflicting section, trying flat lanes first.
// Never fan out a free-standing appliance's recessed socket manifold.
function separate(link,span,blocks,edges,fits){
 const points=span.knots,m=points.length
 const peers=edges.filter(q=>q.link!==link)
 const hit=new Set()
 for(let i=2;i<m-3;i++){
  const a=points[i],b=points[i+1]
  if(max(a.z,b.z)<1.26&&!hit.size||min(a.z,b.z)<.275||min(a.y,b.y)<.052||max(a.y,b.y)>.068)continue
  if(nearby(a,b,peers)){hit.add(i);hit.add(i+1)}
 }
 if(!hit.size)return
 const shifted=shiftLane(link,span,blocks,peers,fits,hit)
 if(shifted)return shifted
 // A crossing under a module and one at the stairs may need opposite
 // offsets. Isolate a run between clear segments without disturbing
 // the landing. Check its transitions against the same full envelopes.
 const indices=[...hit]
 for(let i=0;i<indices.length;){
  const first=i++
  while(i<indices.length&&indices[i]===indices[i-1]+1)i++
  if(i-first===indices.length)break
  const run=indices.slice(first,i)
  if(run.some(k=>points[k].z<1.26))continue
  const local=shiftLane(link,span,blocks,peers,fits,run)
  if(local)return local
 }
}

function shiftLane(link,span,blocks,peers,fits,hit){
 const points=span.knots,m=points.length
 const rise=new Map()
 for(const i of hit)for(const j of [-1,1]){
  let s=0
  for(let n=i;n>=2&&n<m-2&&s<.19;n+=j){
   const p=points[n]
   if(p.y>.075||p.y<.05||p.z<.24||abs(p.x)<1.04&&p.z<1.16)break
   rise.set(p,max(rise.get(p)||0,1-s/.19))
   s+=p.distanceTo(points[n+j])
  }
 }
 if(!rise.size)return
 const moved=[]
 for(let i=2;i<m-1;i++)if(rise.has(points[i-1])||rise.has(points[i]))moved.push(i)
 // A fourth lead can sit beside a raised pair. A diagonal often needs
 // less slack than the next vertical level, especially on a short tee.
 for(const [x,h] of [[.024,0],[-.024,0],[.044,0],[-.044,0],[0,.025],[0,.047],[.022,.022],[-.022,.022]]){
  const offset=V(x,h,0),knots=points.map(p=>rise.has(p)?p.clone().addScaledVector(offset,rise.get(p)):p)
  const clear=moved.every(i=>{
   const a=knots[i-1],b=knots[i]
   // Same front steps as wallFan in cable-visual.js, plus clearance.
   if(min(a.z,b.z)<1.17&&(a.x*b.x<=0||min(abs(a.x),abs(b.x))<1.04))return false
   if(blocks.some(q=>intersects(a,b,q)))return false
   const former=points[i-1],next=points[i]
   // The final lead-in rejoins the original run below the cabinet.
   // Preserve only existing neighbours at that tight landing.
   if((a===former||b===next)&&max(a.z,b.z)<.5)
    return !peers.some(v=>nearby(a,b,[v])&&!nearby(former,next,[v]))
   return !nearby(a,b,peers)
  })
  if(!clear)continue
  const ties=span.ties.map(t=>{
   for(const i of moved){
    chord.set(points[i-1],points[i])
    if(chord.closestPointToPoint(t.p,true,closest).distanceToSquared(t.p)>=1e-10)continue
    return {...t,p:knots[i-1].clone().lerp(knots[i],chord.closestPointToPointParameter(t.p,true)),
     dir:knots[i].clone().sub(knots[i-1]).normalize()}
   }
   return t
  })
  const turned=new Set(span.turned)
  for(let i=0;i<m;i++)if(points[i]!==knots[i])turned.add(knots[i])
  const proposal={...span,knots,ties,turned,rerouted:true}
  if(fits(link,proposal))return proposal
 }
}

// A low module can leave less room for the drop than the offset of
// the actual Y inlets. Keep the inlet, outlet axis and the clip, but
// let the jacket descend gradually between both moulded connectors.
function shortDrop(link,span,blocks,edges,fits){
 const {knots:k,ties}=span
 const a=k[0],tip=k.at(-1),heel=k.at(-2)
 if(!link.path.branch?.collector||link.path.branch.kind!==2||ties.length!==1||
    k.length<5||tip.y<.052||tip.z<1.26||a.distanceTo(k[1])<.006)return
 const high=a.y>.18
 const b=high?k[1]:a.clone().lerp(k[1],.006/a.distanceTo(k[1]))
 if(high){
  if(!k.slice(2).some((p,i)=>blocks.some(q=>!q.foot&&intersects(k[i+1],p,q))))return
 }else if(link.path.meters-b.distanceTo(heel)>.026)return
 const peers=edges.filter(q=>q.link!==link)
 // On a tilted pair, descend before the low edge of the first frame.
 // Keep the relaxed bend around the collector's twin sleeves.
 const j=high?k.findIndex((p,i)=>i>2&&p.y<=tip.y+.004):k.length-2
 if(j<3)return
 const landing=k[j]
 const clip=b.clone().lerp(landing,.54).setY(tip.y+(high?0:.006))
 if(blocks.some(q=>intersects(b,clip,q)||intersects(clip,landing,q))||
    nearby(b,clip,peers)||nearby(clip,landing,peers))return
 const knots=[a,b,clip,...k.slice(j)]
 const next={...span,knots,ties:[{...ties[0],p:clip,dir:landing.clone().sub(b).normalize()}],turned:new Set(knots),rerouted:true}
 if(fits(link,next))return next
}

// After staggering the wall connectors a diagonal lead may have spare
// length for a crossing which was unaffordable before the wall pass.
// Prefer keeping the completed fan. A tight run can also draw slack
// from its rise at the wall. Neither terminal is moved.
function wallReturn(link,span,blocks,edges,fits){
 const {knots:k,ties}=span
 if(!link.path.outlet||!link.path.rack?.vertical||k[0].z<3.1)return
 const a=k[0].clone().lerp(k[1],Math.min(1,.024/k[0].distanceTo(k[1])))
 const end=k.findIndex(p=>p.z<2.8)
 if(end<2||k[end].z<1.15||k[end].y>.17)return
 const b=k[end-1].clone().lerp(k[end],(k[end-1].z-2.8)/(k[end-1].z-k[end].z))
 const near=blocks.filter(q=>q.bounds.max.z>=b.z-.36)
 if(!k.slice(1,end+1).some((p,i)=>near.some(q=>q.foot&&intersects(k[i],p,q))))return
 let budget=link.path.meters-.035-a.distanceTo(k[0])-b.distanceTo(k[end])
 for(let j=end+1;j<k.length;j++)budget-=k[j-1].distanceTo(k[j])
 const peers=edges.filter(q=>q.link!==link)
 const path=detour(a,b,near,budget+.06,peers,true,false,true)
 if(!path)return
 const knots=[k[0],...path,...k.slice(end)]
 const clips=ties.map(t=>{
  if(t.p.z>=a.z||t.p.z<=b.z)return t
  const i=path.findIndex(q=>q.z<=t.p.z)
  const x=path[i-1],y=path[i]
  return {...t,p:x.clone().lerp(y,(x.z-t.p.z)/(x.z-y.z)),dir:y.clone().sub(x).normalize()}
 })
 const next={...span,knots,ties:clips,turned:new Set([...span.turned||[],...path]),rerouted:true}
 if(fits(link,next))return next

 // Pull successive bends towards their neighbours, testing both
 // adjacent chords against every rack, laminate and neighbouring
 // lead, including the wall-side lengths above the floor.
 const obstacles=wallObstacles(blocks,link.path.rack)
 const clear=(a,b)=>!nearby(a,b,peers)&&!obstacles.some(q=>intersects(a,b,q))
 const after=knots.slice()
 for(let pass=0;pass<6;pass++)for(let i=after.length-3;i>1;i--){
  const a=after[i-1],p=after[i],b=after[i+1]
  const left=a.distanceTo(p),right=p.distanceTo(b)
  if(min(left,right)<1e-6)continue
  const target=a.clone().lerp(b,left/(left+right))
  if(target.distanceToSquared(p)<.00025**2)continue
  for(let t=1;t>=.03125;t*=.5){
   const q=p.clone().lerp(target,t)
   if(clear(a,q)&&clear(q,b)){after[i]=q;break}
  }
 }
 const adjusted=clips.map(t=>{
  const i=knots.findIndex((b,i)=>i&&chord.set(knots[i-1],b)
   .closestPointToPoint(t.p,true,closest).distanceToSquared(t.p)<1e-10)
  if(i<1)return
  return {...t,p:after[i-1].clone().lerp(after[i],chord.closestPointToPointParameter(t.p,true)),
   dir:after[i].clone().sub(after[i-1]).normalize()}
 })
 if(adjusted.some(t=>!t))return
 const taut={...next,knots:after,ties:adjusted,turned:new Set(after)}
 if(fits(link,taut))return taut
}

export function avoidGardenFeet(game,links,frames,spans,appliance,ac,fits){
 const blocks=solids(frames,game.plan,appliance)
 if(!blocks)return spans
 const result=new Map(spans)
 const trunks=new Set(links.map(l=>l.path.trunk).filter(Boolean))
 const paths=new Map(),pending=[]
 let snapshot
 const allEdges=()=>snapshot??=[].concat(...paths.values())
 const fan=!appliance&&!spans?.size&&links.length>1&&frames.length<=12
 const pinned=l=>l.path.pins?.length||game.bends?.[l.id]?.length||game.tracks?.[l.id]!=null
 function reserve(link,span,wall=false,full=false){
  const edges=[]
  const shared=!!appliance&&link!==ac&&!link.path.trunk&&!trunks.has(link.path)&&!pinned(link)
  const points=span.knots
  for(let i=1;i<points.length;i++){
   const u=points[i-1],v=points[i]
   if(!full&&(wall?min(u.z,v.z)>1.35:(max(u.z,v.z)<(fan?.18:1.22)||min(u.y,v.y)>.21)))continue
   edges.push({u,v,link,shared,box:new Box3().setFromPoints([u,v]).expandByScalar(.021)})
  }
  paths.set(link,edges)
  snapshot=null
 }
 if(ac)reserve(ac,ac.span)
 for(const link of links)reserve(link,result.get(link)||link.span)
 for(const link of links){
  if(pinned(link))continue
  const src=result.get(link)||link.span
  const updated=steer(link,src,blocks,allEdges(),trunks.has(link.path),fits)||
   (game.loc===3&&link.path.trunk&&shortDrop(link,src,blocks,allEdges(),fits))
  if(updated){
   result.set(link,updated)
   reserve(link,updated)
  }else if(!appliance&&(trunks.has(link.path)||link.path.rack?.height>.36))pending.push(link)
 }
 // Check the return against the final positions of all adjacent leads.
 if(trunks.size)for(const [link,span] of result){
  const b=link.path.branch
  if(!span.rerouted||!b?.collector||b.kind!==3||b.slot!==1||pinned(link))continue
  const update=seatCollector(link,span,blocks,allEdges(),fits)
  if(update){
   result.set(link,update)
   reserve(link,update)
  }
 }
 if(fan){
  for(const link of links){
   if(pinned(link)||link.path.trunk)continue
   const src=result.get(link)||link.span
   const update=separate(link,src,blocks,allEdges(),fits)
   if(update){
    result.set(link,update)
    reserve(link,update)
   }
  }
 }
 if(appliance&&game.plan.id==='garden'&&links.length>=2&&links.length<=4&&
    links.every(l=>!pinned(l)&&!l.path.trunk&&!trunks.has(l.path))){
  const guides=links.map(l=>floorGuide(l,result.get(l)||l.span))
  if(guides.every(Boolean)){
   for(let j=0;j<links.length;j++)reserve(links[j],guides[j].span)
   const safe=links.every((l,j)=>{
    const peers=allEdges().filter(q=>q.link!==l)
    const {span:{knots},changed,clear}=guides[j]
    for(let i=1;i<knots.length;i++){
     const a=knots[i-1],b=knots[i]
     if(!changed.has(a)&&!changed.has(b))continue
     if(!clear(a)||!clear(b)||nearby(a,b,peers)||blocks.some(q=>!q.cabinet&&intersects(a,b,q)))return false
    }
    return true
   })
   if(safe){
    if(links.every((l,j)=>fits(l,guides[j].span))){
     for(let j=0;j<links.length;j++)result.set(links[j],guides[j].span)
    }else{
     // Rebuild any already checked replacement in the render cache.
     for(const l of links)if(result.has(l))fits(l,result.get(l))
    }
   }
  }
 }
 if(appliance&&game.plan.id==='garden'&&['solix','solix4','sxt500','sxt500pro','zen','sf2400pro'].includes(game.dev))
  separateSolix(game,links,result,fits,blocks,intersects,nearby,ac,detour)
 if(appliance&&game.dev==='hms4')separateHms(game,links,appliance,result,fits,blocks,intersects,nearby,ac,steer,detour)
 if(!appliance&&game.plan.id==='garden')separateWallLeads(game,links,result,fits,blocks,intersects,nearby,ac)
 // A shorter wall entry can pay for a previously unaffordable foot
 // detour. Retry obstructed trunks and direct leads on tall racks.
 for(const l of pending){
  const span=result.get(l)
  if(!span||!span.knots.some((p,i,k)=>i&&blocks.some(q=>q.foot&&intersects(k[i-1],p,q))))continue
  for(const other of links)if(result.has(other))reserve(other,result.get(other))
  const retry=steer(l,span,blocks,allEdges(),trunks.has(l.path),fits)
  if(retry)result.set(l,retry)
 }
 if(game.loc===3&&trunks.size){
  for(const l of [...links,...(ac?[ac]:[])])reserve(l,result.get(l)||l.span,false,true)
  for(const l of links)if(!pinned(l)){
   const next=game.custom?.face==='wall'&&trunks.has(l.path)?
    wallReturn(l,result.get(l)||l.span,blocks,allEdges(),fits):
    l.path.trunk&&!result.has(l)&&shortDrop(l,l.span,blocks,allEdges(),fits)
   if(next){result.set(l,next);reserve(l,next,false,true)}
  }
 }
 // At the front wall two HMS inputs share a vertical run. Pass the
 // upper lead outside the lower one. Behind a rear-entry battery the
 // free space is below the shelf, so use only a vertical displacement.
 if(fan&&ac&&(game.dev==='hms4'||game.dev==='eco5')&&links.length<=4&&
    links.every(l=>l.path.mc4&&!l.path.trunk&&!trunks.has(l.path))){
  const current=l=>result.get(l)||l.span
  const manual=new Map()
  for(const l of links)if(pinned(l)){
   const {pts,pins=[],groundStart}=l.path
   const anchors=[...pins]
   // The surveyed track follows the module's ground drop. Use the
   // snapped point, including the original per-input lateral offset.
   const track=game.tracks?.[l.id]
   if(track!=null){
    const first=pts.indexOf(groundStart)
    if(first<0||!Number.isFinite(track))continue
    // A survey can include intermediate corners around the steps.
    const x=track+(l.id-1.5)*.032
    anchors.push(pts.find((p,j)=>j>first&&abs(p.x-x)<.0001&&abs(p.z-groundStart.z)<.0001))
   }
   if(!anchors.length||anchors.some(p=>!p||abs(p.y-.066)>.0001))continue
   // spine() rounds each corner inside 74 mm. Protect the entire
   // rounded turn, including either end of the neighbouring straights.
   const keep=l.span.knots.filter(v=>anchors.some(p=>v.distanceToSquared(p)<=.07401**2))
   if(anchors.every(p=>keep.some(v=>v.distanceToSquared(p)<=.07401**2)))manual.set(l,{keep,anchors})
  }
  for(const l of [...links,ac])reserve(l,current(l),true)
  const height=l=>current(l).knots.at(-1).y
  for(const l of [...links].sort((a,b)=>height(b)-height(a))){
   const span=current(l),tip=span.knots.at(-1),{rack,mc4:{axis}}=l.path
   const fixed=manual.get(l)
   if(pinned(l)&&(!fixed||fixed.anchors.some(p=>p.z<1.42)))continue
   if(tip.z<.05||tip.z>.15||tip.y<.29||abs(tip.x)<1.2)continue
   if(rack?(!rack.vertical||rack.side||axis.z>-.999):(abs(axis.x)<.8||axis.z<.4))continue
   const peers=allEdges().filter(q=>q.link!==l)
   const blocked=({knots})=>knots.some((b,i)=>{
    const a=knots[i-1]
    if(!a||min(a.z,b.z)>1.30)return false
    if(min(a.z,b.z)<1.17&&(a.x*b.x<=0||min(abs(a.x),abs(b.x))<1.04))return true
    return nearby(a,b,peers)||blocks.some(q=>intersects(a,b,q))
   })
   if(!blocked(span))continue
   const offsets=rack?[V(0,.032,0)]:[V(Math.sign(axis.x)*.032,0,0),V(0,.032,.032)]
   for(const offset of offsets){
    const next=sweepDrop(span,rack?(fixed?1.32:.5):.75,offset)
    if(!next||fixed?.keep.some(p=>!next.knots.includes(p))||blocked(next)||!fits(l,next))continue
    result.set(l,next)
    reserve(l,next,true)
    break
   }
  }
  if(manual.size){
   // Restore the array edges after the full-height socket check.
   for(const l of [...links,ac])reserve(l,current(l))
   for(const [l,{anchors,keep}] of manual){
    const locked=new Set(keep.filter(v=>anchors.some(p=>v.distanceToSquared(p)<.07399**2)))
    const accept=(link,next)=>keep.every(p=>next.knots.includes(p))&&fits(link,next)
    // At most one proposal for each straight between fixed turns.
    for(let i=0;i<=anchors.length;i++){
     const span=current(l),next=steer(l,span,blocks,allEdges(),false,accept,true,locked)
     if(!next)break
     for(const p of next.knots)if(!span.knots.includes(p))locked.add(p)
     result.set(l,next)
     reserve(l,next)
    }
   }
  }
 }
 routeYard(game,links,ac,result,fits,blocks,frames,intersects,nearby)
 return result
}

// Only report an observed intersection. The enlarged routing boxes also
// contain safe gaps, so use them just to pick candidates. Trace actual
// jacket edges against the installed hardware and the other leads.
export function manualGardenConflict(game,links,frames,ac){
 const all=ac?[...links,ac]:links
 const manual=all.filter(l=>l===ac?game.acTrack!=null||game.acBends?.length:
  game.tracks?.[l.id]!=null||game.bends?.[l.id]?.length)
 if(!manual.length||!frames.length)return
 const feet=solids(frames,game.plan)?.filter(q=>q.foot)
 if(!feet)return
 const ray=new Raycaster(),a=V(),b=V(),hits=[]
 const paths=all.map(link=>{
  link.cable.updateWorldMatrix(true,false)
  const k=link.span.knots
  const edges=k.slice(1).map((v,i)=>({u:k[i],v,box:new Box3().setFromPoints([k[i],v]).expandByScalar(.021)}))
  return {link,edges}
 })
 for(const l of manual){
  const g=l.cable.geometry,n=g.userData.sections,ring=l===ac?12:9
  const others=paths.filter(t=>t.link!==l)
  for(let i=1;i<n;i++)for(let side=0;side<(l===ac?1:2);side++){
   const k=(i+side*n)*ring
   a.fromBufferAttribute(g.attributes.position,k-ring).applyMatrix4(l.cable.matrixWorld)
   b.fromBufferAttribute(g.attributes.position,k).applyMatrix4(l.cable.matrixWorld)
   const targets=others.filter(t=>nearby(a,b,t.edges)).map(t=>t.link.cable)
   if(feet.some(q=>intersects(a,b,q)))for(const f of frames)targets.push(f.b)
   if(!targets.length)continue
   ray.ray.origin.copy(a)
   ray.ray.direction.subVectors(b,a)
   ray.far=ray.ray.direction.length()
   if(ray.far<1e-6)continue
   ray.ray.direction.normalize()
   if(ray.intersectObjects(targets,true,hits).length){
    const name=l===ac?'AC':'DC '+(l.id+1)
    const other=others.find(t=>t.link.cable===hits[0].object)
    return name+' berührt '+(other?'eine andere Leitung':'das Gestell')+'. Bitte den manuellen Leitungsweg prüfen.'
   }
  }
 }
}
