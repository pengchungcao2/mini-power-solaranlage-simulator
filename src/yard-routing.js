// Commission automatic garden runs in world space. A free-standing cabinet
// can be on either side of the house, outside the raised paving, or facing
// away from the modules. The survey is immutable. Use only its spare length.
import {Box3,Matrix4,Vector3,QuadraticBezierCurve3} from 'three'
import {rackBlocks,reserve} from './solix-floor.js'
import {wallObstacles as wallRack} from './wall-leads.js'
import {wallObstacles} from './surfaces.js'
const V=(...a)=>new Vector3(...a)
const {min,max,abs,ceil}=Math
const length=k=>k.reduce((s,p,i)=>i?s+p.distanceTo(k[i-1]):0,0)

function yard(plan,wx,blocks,rack,feet){
 const near=blocks.filter(b=>!b.cabinet)
 const all=rack.vertical?wallRack(near,rack):[...near,...rackBlocks(rack,feet)]
 const inverse=new Matrix4()
 function barrier(x,z,u,v,y,ground=false){
  const box=new Box3(V(x,-1,z),V(u,y,v)).expandByScalar(.011)
  const block={box,bounds:box,inverse,ground,wall:!ground}
  all.push(block)
  return block
 }
 const half=wx.bw/2
 barrier(-half,-wx.extent,half,0,wx.dh).house=true
 barrier(-1.07,0,1.07,1.135,.24)
 for(const q of wallObstacles(plan,wx).wall)if(q.entry)barrier(q.x-.855,0,q.x+.855,.975,.28)
 const w=ceil(plan.width/1.71)*.856+.425,d=ceil(plan.depth/1.335)*.668+.33,z=1.75+plan.depth*.5
 barrier(-w,z-d,w,z+d,.044,true)
 barrier(-half,0,half,.92,.032,true)
 barrier(-1.07,0,1.07,7.8,.027,true)
 return all
}

// Preserve the grip, both sockets and every clamp. A clamp on a moved
// section follows the replacement, not the now empty surveyed straight.
function spanAlong(span,knots,dc){
 // End the wide twin-jacket fan locally. Without these sections a long
 // straight is lofted to the width of the terminal over its entire rise.
 if(dc){
  const heel=knots.at(-2),point=knots.at(-3),d=point.distanceTo(heel)
  const tail=[.09,.05,.028,.012].filter(s=>d>s+.002).map(s=>heel.clone().lerp(point,s/d))
  knots.splice(-2,0,...tail)
 }
 const lengths=[0]
 for(let i=1;i<knots.length;i++)lengths.push(lengths[i-1]+knots[i-1].distanceTo(knots[i]))
 const ties=span.ties.map((t,i)=>{
  if(knots.includes(t.p))return t
  const s=(i+.5)*lengths.at(-1)/span.ties.length
  const n=lengths.findIndex(d=>d>=s),a=knots[n-1],b=knots[n]
  return {...t,p:a.clone().lerp(b,(s-lengths[n-1])/(lengths[n]-lengths[n-1])),dir:b.clone().sub(a).normalize(),base:null}
 })
 return {...span,knots,ties,turned:new Set(knots),rerouted:true}
}

function socket(frame,links,l){
 const {path,span}=l,k=span.knots
 if(!path.mc4)return
 const {axis,up,pitch}=path.mc4
 const tip=k.at(-1)
 for(const sign of [-1,1]){
  const outer=tip.clone().addScaledVector(up,sign*pitch)
  reserve(frame,l,[outer.clone().addScaledVector(axis,.013),outer.clone().addScaledVector(axis,-.035)])
 }
 reserve(frame,l,k.slice(-2))
 const d=k[1].clone().sub(k[0]).normalize()
 const head=k[0].clone().addScaledVector(d,path.outlet?.016:.024)
 reserve(frame,l,[k[0],head])
 // Both mouldings of a Y occupy the space between the three collars.
 if(path.outlet)for(const arm of links)if(arm.path.trunk===path){
  const p=arm.span.knots.at(-1)
  reserve(frame,l,[k[0],p])
 }
 return head
}

// Sparse visibility graph. Test a chord only when its source is reached
// and its destination can still fit the purchased length. Corners are in
// each support's own frame; long sides of the house are never cut across.
// Euclidean distance underestimates a run around two corners by several
// metres. For a side or rear yard use the shortest horizontal path around
// the house as a lower bound before testing the much smaller obstacles.
function estimate(goal,house,intersects){
 const {min:l,max:h}=house.bounds
 const distance=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
 const corners=[V(l.x,0,h.z),V(l.x,0,l.z),V(h.x,0,l.z),V(h.x,0,h.z)]
 const side=p=>[p.x<=l.x,p.z<=l.z,p.x>=h.x,p.z>=h.z]
 const cost=corners.map((q,i)=>side(goal)[i]||side(goal)[(i+3)%4]?distance(goal,q):Infinity)
 for(let pass=0;pass<2;pass++)for(let i=0;i<4;i++)for(const j of [(i+1)%4,(i+3)%4]){
  cost[i]=min(cost[i],cost[j]+distance(corners[i],corners[j]))
 }
 return p=>{
  if(!intersects(p,goal,house))return p.distanceTo(goal)
  const visible=side(p)
  let best=Infinity
  for(let i=0;i<4;i++)if(visible[i]||visible[(i+3)%4])best=min(best,distance(p,corners[i])+cost[i])
  return Math.hypot(best,p.y-goal.y)
 }
}
function search(a,b,blocks,peers,budget,intersects,nearby,anchors,retry){
 const clear=(u,v)=>!blocks.some(o=>intersects(u,v,o))&&!nearby(u,v,peers)
 const walk=(u,v)=>{
  if(max(u.y,v.y)>.161&&Math.hypot(u.x-v.x,u.z-v.z)>.76)return false
  return clear(u,v)
 }
 if(a.distanceTo(b)>budget)return
 if(walk(a,b))return [a,b]
 const house=blocks.find(q=>q.house)
 const around=intersects(a,b,house)
 const from=around?estimate(a,house,intersects):p=>p.distanceTo(a)
 const remaining=around?estimate(b,house,intersects):p=>p.distanceTo(b)
 const dir=b.clone().sub(a).setY(0).normalize(),across=V(dir.z,0,-dir.x)
 const run=b.clone().sub(a).dot(dir)
 const nodes=[],seen=new Set()
 function offer(p){
  const cost=from(p),left=remaining(p)
  if(cost+left>budget||min(cost,left)<.002||p.y<.011)return
  const key=p.toArray().map(n=>Math.round(n*500)).join('/')
  if(seen.has(key))return
  seen.add(key)
  if(blocks.some(q=>q.bounds.containsPoint(p)&&q.box.containsPoint(p.clone().applyMatrix4(q.inverse))))return
  nodes.push({p,left,g:Infinity,f:Infinity})
 }
 for(const p of anchors)offer(p)
 for(const o of blocks){
  if(o.ground||o.bounds.min.y>.22)continue
  const {min:l,max:h}=o.bounds
  if(retry&&o.foot&&h.y<.16&&h.y>.09&&intersects(a,b,o)){
   for(const axis of ['x','z'])if(abs(dir[axis])>.08)for(const edge of [l[axis]-.002,h[axis]+.002]){
    const along=(edge-a[axis])/dir[axis]
    if(along>0&&along<run)offer(a.clone().addScaledVector(dir,along).setY(h.y+.001))
   }
  }
  const tips=o.tips?.length?o.tips:[V(l.x,0,l.z),V(l.x,0,h.z),V(h.x,0,l.z),V(h.x,0,h.z)]
  for(const p of tips){
   const dx=Math.sign(p.x-(l.x+h.x)/2),dz=Math.sign(p.z-(l.z+h.z)/2)
   const tip=p.clone()
   if(!o.tips?.length)tip.add(V(.008*dx,0,.008*dz))
   offer(tip.clone().setY(.063))
   if(!o.foot)offer(tip.clone().setY(.096))
   if(o.foot&&h.y<.18&&h.y>.066)offer(tip.clone().setY(h.y+.004))
   if(!o.foot&&h.y>.24)for(const s of [.032,.062,.092,.122]){
    offer(tip.clone().add(V(dx*s,0,dz*s)).setY(.066))
    if(o.wall){
     offer(tip.clone().add(V(dx*s,0,dz*s)).setY(.096))
     offer(tip.clone().add(V(dx*s,0,dz*s)).setY(.128))
     offer(tip.clone().add(V(dx*s,0,dz*s)).setY(.155))
    }
   }
  }
 }
 for(const end of [a,b]){
  const s=end===a?1:-1
  for(const t of [0,.032,.082,.165,.32])for(const x of [0,.042,-.042,.09,-.09]){
    const p=end.clone().addScaledVector(dir,s*t).addScaledVector(across,x)
    offer(p.clone().setY(.063))
   if(t<.17)offer(p.clone().setY(.094))
   if(retry)for(const h of [.019,.13,.18])offer(p.clone().setY(h))
  }
 }
 for(const {u,v} of peers){
  const l=u.clone().sub(a).dot(across),r=v.clone().sub(a).dot(across)
  if(l*r>0||abs(l-r)<.00001)continue
  const p=u.clone().lerp(v,l/(l-r)),s=p.clone().sub(a).dot(dir)
  if(s<0||s>run||p.y>.2)continue
  for(const m of [-1,1])offer(p.clone().addScaledVector(dir,m*.046).setY(p.y+.027))
 }
 if(retry)for(let s=.28;s<run-.17;s+=max(.25,run/20)){
  const p=a.clone().addScaledVector(dir,s)
  for(const h of [.064,.092,.14])for(const x of [-.16,0,.16])offer(p.clone().addScaledVector(across,x).setY(h))
 }
 const goal={p:b,g:Infinity,f:Infinity,left:0}
 nodes.push(goal)
 let n={p:a,g:0}
 while(n){
  if(n===goal){
   const path=[]
   for(let v=n;v;v=v.prev)path.push(v.p)
   return path.reverse()
  }
  n.done=true
  let next,best=Infinity
  for(const o of nodes){
   if(o.done)continue
   const cost=n.g+n.p.distanceTo(o.p)
   if(cost<o.g&&cost+o.left<=budget&&walk(n.p,o.p)){
    o.g=cost;o.f=cost+o.left;o.prev=n
   }
   if(o.f<best){best=o.f;next=o}
  }
  n=next
 }
}

function tighten(path,clear){
 const result=path.slice()
 for(let pass=0;pass<10;pass++)for(let i=1;i<path.length-1;i++){
  const a=result[i-1],p=result[i],b=result[i+1],d=a.distanceTo(p)
  const target=a.clone().lerp(b,d/(d+b.distanceTo(p)))
  if(target.distanceToSquared(p)<.00025**2)continue
  for(const q of [target,target.clone().setY(p.y),p.clone().setY(target.y),p.clone().setX(target.x),p.clone().setZ(target.z)]){
   // A diagonal past the far corner of a house can be metres long.
   // Its last few millimetres of slack must cover the outer jacket.
   for(let scale=1;scale>=1/512;scale*=.5){
    const v=p.clone().lerp(q,scale)
    if(a.distanceTo(v)+b.distanceTo(v)>=a.distanceTo(result[i])+b.distanceTo(result[i]))continue
    if(clear(a,v)&&clear(v,b)){result[i]=v;break}
   }
  }
 }
 return result
}

function ease(path,clear){
 const points=[path[0]]
 for(let i=1;i<path.length-1;i++){
  const p=path[i],a=path[i-1],b=path[i+1]
  const r=min(.052,a.distanceTo(p)*.32,b.distanceTo(p)*.32)
  if(r<.003){points.push(p);continue}
  const curve=new QuadraticBezierCurve3(p.clone().lerp(a,r/p.distanceTo(a)),p,p.clone().lerp(b,r/p.distanceTo(b))).getPoints(5)
  if(curve.every((v,j)=>!j||clear(curve[j-1],v)))points.push(...curve)
  else points.push(p)
 }
 return [...points,path.at(-1)]
}

// A three-way Y can face back towards its own row. The short centre
// lead must clear the outer two, and a long diagonal must dip under the
// low frame edge before returning around the outside of its inlet.
function dressCollector(l,span,others,solids,intersects,nearby,fits){
 const k=span.knots,a=k[0],tip=k.at(-1),heel=k.at(-2)
 const {slot,axis,spread}=l.path.branch
 const clear=points=>points.every((p,i)=>!i||
  !solids.some(q=>intersects(points[i-1],p,q))&&!nearby(points[i-1],p,others))
 if(clear(k)&&fits(l,span))return
 const exit=a.clone().add(k[1].clone().sub(a).setLength(.008))
 function tryPath(knots){
  if(length(knots)>l.path.meters-.001||!clear(knots))return
  const next=spanAlong(span,knots,false)
  if(fits(l,next))return next
  for(const step of [1,-1,2,-2]){
   const rolled={...next,lay:step*Math.PI/12}
   if(fits(l,rolled))return rolled
  }
 }
 if(slot===1){
  const turn=heel.clone().addScaledVector(axis,.004).setY(heel.y+.04)
  return tryPath([a,exit,turn,heel,tip])
 }
 const forward=V(Math.sin(l.yaw),0,Math.cos(l.yaw))
 const drop=heel.clone().sub(a).dot(forward)>0?.29:.62
 for(const [side,reach] of [[.028,.003],[.019,-.004],[.019,-.013],[.015,-.009]]){
  const guard=heel.clone().addScaledVector(axis,reach).addScaledVector(spread,(slot-1)*side)
  const landing=exit.clone().lerp(guard,drop).setY(tip.y+.005)
  const next=tryPath([a,exit,landing,guard,heel,tip])
  if(next)return next
 }
}

export function routeYard(game,links,ac,result,fits,blocks,frames,intersects,nearby){
 if(game.loc!==3||!ac||game.acTrack!=null||game.acBends?.length||ac.path.pins?.length||
   links.some(l=>l.path.pins?.length||game.tracks?.[l.id]!=null||game.bends?.[l.id]?.length))return
 const dc=links.filter(l=>!l.path.trunk),rack=dc[0]?.path.rack
 // Partly populated banks share the same housing, feet and wall turns.
 if(!rack?.side||rack.slope||rack.cover||rack.bays.length!==1||dc.length>4||dc.some(l=>!l.path.mc4))return
 // The Solarbank rests on 10 mm rubber buffers directly above the runners.
 // Their footprints lie inside the rail boxes. Keep the rest of the real
 // underside open, including the narrow exit over the last runner.
 const feet=game.dev==='solix'||game.dev==='solix4'?.010:0
 const solids=yard(game.plan,ac.wx,blocks,rack,feet)
 const peers=[],heads=new Map()
 // The two ferrules on the back of a module extend below its envelope.
 // Protect both, except for the lead seated on that particular outlet.
 for(const l of links)if(!l.path.outlet){
  const f=frames[l.id]
  if(!f?.at)continue
  for(const x of [.0425,.0575])reserve(peers,l,[f.at(x,-.20,-.032),f.at(x,-.144,-.015)])
 }
 const arms=links.filter(l=>l.path.trunk)
 const triples=arms.filter(l=>l.path.branch?.collector&&l.path.branch.kind===3)
 for(const l of triples.sort((a,b)=>abs(a.path.branch.slot-1)-abs(b.path.branch.slot-1))){
  const others=peers.filter(s=>s.link!==l)
  for(const other of arms)if(other!==l)reserve(others,other,(result.get(other)||other.span).knots)
  const next=dressCollector(l,result.get(l)||l.span,others,solids,intersects,nearby,fits)
  if(next)result.set(l,next)
 }
 for(const l of arms)reserve(peers,l,(result.get(l)||l.span).knots)
 for(const l of dc)heads.set(l,socket(peers,links,l))
 const order=[ac,...dc.slice().sort((x,y)=>x.span.knots.at(-1).y-y.span.knots.at(-1).y)]
 for(const l of order){
  const active=result.get(l)||l.span,others=peers.filter(s=>s.link!==l)
  const clear=(a,b)=>!solids.some(q=>intersects(a,b,q))&&!nearby(a,b,others)
  // The wall screws reach across the space behind the jacket. Check
  // them in both directions, whichever of the two runs is laid first.
  const valid=active.knots.every((b,i,k)=>!i||clear(k[i-1],b))&&
   !active.ties.some(t=>t.base&&nearby(t.p,t.p.clone().add(t.base),others))
  const k=l.span.knots
  if(!valid||!fits(l,active)){
   const tail=l===ac?k.findIndex((p,i)=>i>1&&abs(p.z-.049)<.0001&&p.y>.074&&abs(p.x)>1.084):-2
   const start=l===ac?k[1]:heads.get(l),end=k.at(tail===-1?-2:tail)
   if(l.path.outlet){
    // The outlet is fixed. Keep the return clear of its own moulding,
    // including the case where the cabinet is behind this junction.
    const stem=k[0].clone().lerp(start,-.35)
    reserve(others,l,[stem,stem.clone().lerp(start,-.4)])
   }
   const after=k.slice(k.indexOf(end)+1)
   const limit=l.path.meters-(l.path.mc4?.035:0)-.001-k[0].distanceTo(start)-length([end,...after])
   const anchors=l.path.pts.slice(1,-1)
   const {right,facing}=rack
   const heel=l===ac?start:end
   const sign=l===ac?1:-1
   // Each input needs its own approach outside the lower mouldings.
   // Include a high turn as well as a low foot, so the four sockets can
   // be served without borrowing the space directly below a neighbour.
   for(const depth of [-.12,-.06,-.03,0,.03,.06,.12])for(const offset of [.025,.065]){
    const r=heel.clone().addScaledVector(right,sign*offset).addScaledVector(facing,depth)
    anchors.push(r.clone().setY(.064),r.clone().setY(heel.y-.025))
    if(heel.y>.25)anchors.push(r.clone().setY(heel.y-.105))
   }
   if(!rack.vertical){
    const {center,depth,width,base,height}=rack
    // At the edge of the paving an approach beneath the rails can take
    // more of the lead than passing just outside their rear corners.
    const level=center.y-height/2-base+.019
    for(const x of [-width*.59,-width*.30,0,width*.30,width*.59])for(const z of [-depth*.65,-depth*.19,0,depth*.19,depth*.65]){
     anchors.push(center.clone().addScaledVector(right,x).addScaledVector(facing,z).setY(level))
    }
    for(const z of [-depth/2-.021,-depth/2-.058,depth/2+.055])for(const sign of [-1,1]){
     const edge=center.clone().addScaledVector(facing,z)
     for(const x of [width/2+.019,width/2+.103]){
      const p=edge.clone().addScaledVector(right,x*sign)
      for(const h of [.062,.094,.123,.155])anchors.push(p.clone().setY(h))
     }
    }
   }
   for(const x of [-1,1])for(const s of [.04,.08,.12,.17]){
    const lateral=x*(ac.wx.bw/2+s)
    for(const z of [-.46,-ac.wx.extent+.46])anchors.push(V(lateral,.066,z))
    for(const z of [s,-ac.wx.extent-s])anchors.push(V(lateral,.066,z),V(lateral,.096,z))
   }
   for(const retry of [false,true]){
    if(retry&&!rack.vertical){
     const {center,depth,width,base,height}=rack
     const level=center.y-height/2-base+.019
     for(const z of [-depth/2-.013,-depth*.31,-depth*.22,-depth*.13,0,depth*.13]){
      for(const x of [-width*.5-.013,-width*.5+.011,width*.5+.013,width*.5-.011]){
       const p=center.clone().addScaledVector(right,x).addScaledVector(facing,z)
       for(const y of [level,level+.009+feet,.067,.097,.149])anchors.push(p.clone().setY(y))
      }
     }
    }
    const path=search(start,end,solids,others,limit+(retry?.15:.025),intersects,nearby,anchors,retry)
    if(!path)continue
    const pulled=length(path)>limit-.025?tighten(path,clear):path
    for(const mid of [ease(pulled,clear),pulled]){
     const span=spanAlong(l.span,[k[0],...mid,...after],l!==ac)
     if(length(mid)>limit)continue
     if(fits(l,span)){result.set(l,span);break}
     // When only the outer jacket is too long, dress the pair on edge.
     // The mesh check still enforces the full length of both conductors.
     if(l!==ac)for(const step of [2,-2,4,-4,3,-3,1,-1,5,-5]){
      const rolled={...span,lay:step*Math.PI/12}
      if(fits(l,rolled)){result.set(l,rolled);break}
     }
     if(result.get(l)&&result.get(l)!==active)break
    }
    if(result.get(l)&&result.get(l)!==active)break
   }
  }
  const first=peers.length,route=(result.get(l)||l.span).knots
  reserve(peers,l,route)
  for(const t of (result.get(l)||l.span).ties)if(t.base)reserve(peers,l,[t.p,t.p.clone().add(t.base)])
  // Two neighbouring plug tails are wider than the floor leads.
  if(l!==ac)for(let j=first;j<peers.length;j++){
   const edge=peers[j]
   if(edge.v.distanceTo(route.at(-1))>.075)continue
   edge.radius=game.dev==='zen'?.025:.031
   edge.box.expandByScalar(edge.radius-.019)
  }
 }
}
