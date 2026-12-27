import {clearMounts,mountConflict} from './cable-mounts.js'
import {nearby,intersects} from './garden-routing.js'
import {reserve,rackBlocks} from './solix-floor.js'
import {Vector3,QuadraticBezierCurve3,CubicBezierCurve3,Line3} from 'three'
const V=(...v)=>new Vector3(...v)
const {abs,min,max}=Math
function tiesAlong(span,knots){
 const changed=new Set(knots)
 const ties=span.ties.map(t=>{
  if(changed.has(t.p))return t
  const line=new Line3(),q=V()
  let best=Infinity,closest
  for(let i=1;i<knots.length;i++){
   line.set(knots[i-1],knots[i]).closestPointToPoint(t.p,true,q)
   const d=q.distanceToSquared(t.p)
   if(d<best){best=d;closest={...t,p:q.clone(),origin:t.origin||t.p,dir:line.delta(V()).normalize()}}
  }
  return closest
 })
 return {...span,knots,ties}
}

// Keep adjacent risers in the angular order of the incoming leads.
// The two open runners under a floor battery leave a low service slot.
function fanOut(game,frames,dc,result,fit,ac){
 if(dc.length<2||dc.some(l=>!l.path.mc4||!l.path.rack?.side||l.path.rack.vertical||
   l.path.rack.slope||l.path.rack.bays.length!==1||l.path.rack.cover))return
 const rack=dc[0].path.rack,{right,facing,center,width}=rack
 const y=center.y-rack.height/2-rack.base+.019
 const blocks=rackBlocks(rack)
 const list=dc.map(l=>{
  const s=result.get(l)||l.span,k=s.knots,tip=k.at(-1),heel=k.at(-3)
  let i=k.length-4
  while(i>1&&k[i].distanceTo(tip)<.80&&!l.path.pins?.some(p=>p.distanceTo(k[i])<.08))i--
  const a=k[i],dir=a.clone().sub(tip).setY(0).normalize()
  return {l,s,k,i,a,tip,heel,dir,angle:Math.atan2(dir.dot(facing),dir.dot(right))}
 })
 if(list.some(o=>o.i<2||o.a.distanceTo(o.tip)<.45||abs(o.a.y-y)>.025))return
 const under=list.every(o=>o.dir.dot(right)>.2)
 const group=list[0].tip
 if(list.some(o=>abs(o.tip.clone().sub(group).dot(facing))>.01))return
 list.sort((a,b)=>under?b.angle-a.angle:b.dir.dot(facing)-a.dir.dot(facing))
 const at=(x,z)=>center.clone().addScaledVector(right,x).addScaledVector(facing,z).setY(y)

 for(const [rank,o] of list.entries()){
  const {a,i,k,tip,heel,l,s}=o
  const lateral=((list.length-1)/2-rank)
  const shift=under?.041+lateral*.026:lateral*.041
  const v=tip.clone().addScaledVector(facing,shift).addScaledVector(right,-(under?.006:.018)-.008*(3-l.path.lane)).setY(y)
  const top=v.clone().setY(max(y+.035,tip.y-.052)),rise=v.clone().setY(y+.03)
  const bend=new CubicBezierCurve3(top,top.clone().setY(heel.y-.012),
   heel.clone().addScaledVector(right,-.016).setY(heel.y-.009),heel)
  const approach=[]
  if(under)approach.push(rank===0?at(-width*.47,.156):at(-width*.393,lateral*.040))
  const start=(approach.at(-1)||a).clone().sub(v).setLength(.033).add(v)
  const low=new QuadraticBezierCurve3(start,v,rise)
  const tail=under&&l.path.lane===3?
   [...approach,...new QuadraticBezierCurve3(at(-width*.495,-.089),v.clone().addScaledVector(right,-.025),heel).getPoints(9),...k.slice(-2)]:
   [...approach,...low.getPoints(5),...bend.getPoints(8),...k.slice(-2)]
  const knots=[...k.slice(0,i+1),...tail]
  if(knots.some((q,n)=>n>i&&blocks.some(b=>intersects(knots[n-1],q,b))))continue
  result.set(l,tiesAlong(s,knots))
 }
 if(!['flat','pitch'].includes(game.plan.id))return
 // At a split gland the two poles occupy more room than the straight
 // jackets. Reserve both socket ends, including those still to be routed.
 function sockets(peers,l,points){
  const pair=l.branch
  if(!pair?.up)return
  for(const sign of [-1,1]){
   const gap=sign*(pair.pitch??.0085)
   reserve(peers,l,points.slice(-3).map(p=>p.clone().addScaledVector(pair.up,gap)))
  }
 }
 // A full-width fan can exceed the available cable around a rotated
 // cabinet. Turn up at the edge of the runners instead. Start with the
 // lowest inlet, leaving the incoming line and all surveyed pins fixed.
 const ranked=list.slice().sort((a,b)=>a.heel.y-b.heel.y)
 for(const o of ranked){
  const {l,k,tip}=o
  let i=o.i
  while(i>2&&k[i].distanceTo(tip)<1.25&&!l.path.pins?.some(p=>p.distanceTo(k[i])<.08)&&abs(k[i-1].y-y)<.025)i--
  o.cut=i
 }
 const fixed=new Set(),measured=new WeakMap()
 function route(o,first){
  const {l,k,s,heel}=o
  // Front approaches need room to turn before crossing the first foot.
  const pitch=game.plan.id==='pitch'
  const i=pitch||first&&o.dir.dot(facing)>.80?o.cut:o.i
  const a=k[i],routed=[]
  if(ac&&(!under||!first))reserve(routed,ac,(result.get(ac)||ac.span).knots)
  for(const other of ranked)if(other!==o){
   const line=(result.get(other.l)||other.s).knots
   if(!first||fixed.has(other))reserve(routed,other.l,line)
   else{
    reserve(routed,other.l,line.slice(0,other.cut+1))
    reserve(routed,other.l,line.slice(-3))
   }
   sockets(routed,other.l,line)
  }
  // Several pitched-roof leads share a long descent. Solve their last
  // turn here, then separate the whole shared span in split().
  const busy=points=>points.some((q,n)=>n>i&&(!pitch||q.distanceTo(center)<.73)&&nearby(points[n-1],q,routed))
  const blocked=points=>points.some((q,n)=>n>i&&blocks.some(b=>intersects(points[n-1],q,b)))
  const current=result.get(l)||s
  const fits=measured.get(current)??fit(l,current)
  measured.set(current,fits)
  if(fits&&!busy(current.knots))return

  const lateral=((list.length-1)/2-list.indexOf(o))
  const offsets=[lateral*.034,0,.03,-.03,.06,-.06,.09,-.09,.12,-.12,.15,-.15]
  let spare
  const swings=pitch?[0,.12,-.12,.24,-.24,.36,-.36]:[0]
  for(const swing of swings)for(const depth of [.009,.04,.075,.11,-.01])
  for(const reach of [.22,.50,.84,.025,.085,.15])for(const offset of offsets){
   const corner=heel.clone().addScaledVector(right,-depth).addScaledVector(facing,offset).setY(y)
   const entry=corner.clone().lerp(a,reach).addScaledVector(facing,swing)
   const turn=new CubicBezierCurve3(entry,corner,
    corner.clone().addScaledVector(right,-.013).setY(heel.y-(heel.y-y)*.20),heel)
   const lead=[]
   if(pitch)for(let j=1;j<10;j++)lead.push(a.clone().lerp(entry,j/10))
   const points=[...k.slice(0,i+1),...lead,...turn.getPoints(12),...k.slice(-2)]
   if(blocked(points))continue
   const occupied=busy(points)
   if(occupied&&(fits||spare))continue
   const next=tiesAlong(s,points)
   if(mountConflict(game,l,frames,next)||!fit(l,next))continue
   measured.set(next,true)
   if(!occupied)return next
   spare=next
  }
  // If the AC lead occupies the low slot, go around the near edge or
  // across the outside of the rack, keeping both connector ends fixed.
  if(pitch){
   for(const z of [.22,.26,.30,.34,.38,-.24,-.31])for(const x of [.09,.14,.19,.24])for(const lift of [.04,.08,.12]){
    const corner=at(-width*.5-x,z)
    const arm=corner.clone().setY(y+lift)
    const end=heel.clone().addScaledVector(right,-.04)
    const turn=new CubicBezierCurve3(corner,arm,end,heel)
    const lead=[]
    for(let j=1;j<12;j++)lead.push(a.clone().lerp(corner,j/12))
    const points=[...k.slice(0,i+1),...lead,...turn.getPoints(12),...k.slice(-2)]
    if(blocked(points)||busy(points))continue
    const next=tiesAlong(s,points)
    if(fit(l,next))return next
   }
  }
  if(pitch&&a.clone().sub(center).dot(right)>width*.5){
   for(const z of [-.24,-.29,-.34,.27,.34])for(const x of [.12,.17,.22])for(const lift of [.065,.10,.135,.18]){
    const c=at(width*.5+x,z).setY(y+lift)
    const b=at(-width*.5-.08,z).setY(y+lift)
    const lead=[]
    for(let j=1;j<12;j++)lead.push(a.clone().lerp(c,j/12))
    const turn=new CubicBezierCurve3(b,b.clone().setY(heel.y),heel.clone().addScaledVector(right,-.04),heel)
    const points=[...k.slice(0,i+1),...lead,c,...turn.getPoints(12),...k.slice(-2)]
    if(blocked(points)||busy(points))continue
    const next=tiesAlong(s,points)
    if(fit(l,next))return next
   }
  }
  return spare
 }
 // Check the completed fan from each side. Remaining crossings on the
 // straight approaches are handled by split() together with the AC line.
 const orderings=[ranked,list,list.slice().reverse()]
 for(const order of orderings)for(const o of order){
  const span=route(o,order===ranked)
  if(span)result.set(o.l,span)
  fixed.add(o)
 }
}
const distances=points=>{
 const d=[0]
 for(let i=1;i<points.length;i++)d.push(d.at(-1)+points[i-1].distanceTo(points[i]))
 return d
}
// Lift only an occupied section, tapering back to the existing cable.
// The rounded turn around every player pin is fixed, as are both terminals.
function split(game,frames,pose,l,s,peers,fits){
 const k=[s.knots[0]]
 for(const b of s.knots.slice(1)){
  const a=k.at(-1)
  if(game.plan.id!=='flat'&&nearby(a,b,peers)){
   const n=Math.ceil(a.distanceTo(b)/.065)
   for(let j=1;j<n;j++)k.push(a.clone().lerp(b,j/n))
  }
  k.push(b)
 }
 const hits=[]
 for(let i=1;i<k.length;i++)if(nearby(k[i-1],k[i],peers))hits.push(i)
 if(!hits.length)return
 const d=distances(k)
 const locked=k.map((p,i)=>i<2||i>=k.length-3||l.path.pins?.some(v=>p.distanceTo(v)<.075))
 const groups=[]
 for(const i of hits){
  if(!groups.length||d[i-1]-d[groups.at(-1).at(-1)]>.42)groups.push([])
  groups.at(-1).push(i)
 }
 const blocks=l.path.rack&&!l.path.rack.vertical&&!l.path.rack.slope?rackBlocks(l.path.rack):[]
 const original={...s,knots:k}
 let prev=original
 for(const group of groups){
  const start=group[0]-1,end=group.at(-1)
  const weights=k.map((p,j)=>locked[j]?0:max(0,1-max(0,d[start]-d[j],d[j]-d[end])/.36))
  const floor=game.plan.id!=='pitch'||k[start].y<.24&&k[end].y<.24
  const offsets=floor?[[0,.03,0],[0,.05,0],[0,.075,0],[.035,0,0],[-.035,0,0],[0,0,.035],[0,0,-.035]]:
   [[.045,0,0],[0,.035,0],[0,0,.036],[.04,.03,.04],
    [.065,0,.035],[.05,.05,.06],[.065,-.035,.04],[.069,.043,.075],[.09,.075,.09]]
  // Around the corner switch from the front wall to the side wall,
  // gradually bringing the lateral offset back to zero at ground level.
  if(!floor)offsets.push([.042,.035,.042,true],[.075,.071,.075,true],[.104,.106,.104,true])
  for(const delta of offsets){
   const offset=V(...delta)
   const points=prev.knots.map((p,i)=>{
    if(!weights[i])return p
    if(!delta[3])return p.clone().addScaledVector(offset,weights[i])
    const wall=min(1,max(0,(p.y-.055)/.24))
    const side=min(1,max(0,(.16-p.z)/.24))
    return p.clone().addScaledVector(V(delta[0]*wall*side,delta[1],delta[2]*wall),weights[i])
   })
   if(points.some((p,i)=>i&&(weights[i-1]||weights[i])&&
     (nearby(points[i-1],p,peers)||blocks.some(b=>intersects(points[i-1],p,b)))))continue
   const next=tiesAlong(prev,points)
   if(mountConflict(game,l,frames,next)||!fits(l,next))continue
   prev=next
   break
  }
 }
 if(prev!==original)return prev
}

// A support can cross another jacket even when the two wires clear.
// Retain the mounting plane and slide the clamp only along its own wire.
function clearClips(links,result){
 const current=l=>result.get(l)||l.span
 for(const l of links){
  const peers=[]
  for(const other of links)if(other!==l){
   const span=current(other)
   reserve(peers,other,span.knots)
   for(const t of span.ties)if(t.base)reserve(peers,other,[t.p,t.p.clone().add(t.base)])
  }
  const span=current(l),k=span.knots
  let changed=false
  const ties=span.ties.map(t=>{
   if(!t.base)return t
   const axis=t.base.clone().normalize()
   const across=V().crossVectors(axis,t.dir).normalize()
   const step=t.origin?t.origin.clone().sub(t.p).dot(axis):0
   const base=axis.clone().multiplyScalar(max(.023,t.base.length()+step))
   const clear=(p,b)=>{
    const end=p.clone().add(b)
    if(nearby(p,end,peers))return false
    for(const dir of [t.dir,across])for(const offset of [-.011,.011]){
     if(nearby(p,end.clone().addScaledVector(dir,offset),peers))return false
    }
    return true
   }
   if(clear(t.p,base)){
    if(Math.abs(step)<.00001)return t
    changed=true
    return {...t,base}
   }
   for(const shift of [.035,-.035,.056,-.056,.095,-.095]){
    const b=base.clone().addScaledVector(across,shift)
    if(clear(t.p,b)){
     changed=true
     return {...t,base:b}
    }
   }
   for(const reach of [.035,.065,.10,.15,.22,.28])for(const sign of [-1,1]){
    const p=t.p.clone().addScaledVector(t.dir,reach*sign)
    const line=new Line3(),q=V()
    for(let i=1;i<k.length;i++){
     line.set(k[i-1],k[i]).closestPointToPoint(p,true,q)
     if(q.distanceToSquared(p)>.035**2)continue
     for(const shift of [0,.03,-.03,.06,-.06,.10,-.10,.14,-.14]){
      const arm=base.clone().addScaledVector(axis,t.p.clone().sub(q).dot(axis)).addScaledVector(across,shift)
      if(!clear(q,arm))continue
      changed=true
      return {...t,p:q,base:arm,dir:line.delta(V()).normalize()}
     }
    }
   }
   return t
  })
  if(changed)result.set(l,{...span,ties})
 }
}

// Keep the first AC turn beyond the cabinet's side. A lead that crosses a
// DC pair immediately under a runner has too little space to rise there.
function gridTurn(ac,span,peers,fits){
 const rack=ac.path.rack
 if(!rack?.side||rack.slope||rack.vertical||rack.bays.length!==1)return
 const k=span.knots
 const tip=k[0],a=k[1]
 const {center,right,facing}=rack
 const side=Math.sign(tip.clone().sub(center).dot(right))
 const y=center.y-rack.height/2-rack.base+.019
 let last=2
 while(last<k.length-2&&k[last].distanceTo(tip)<1.25&&
       !ac.path.pins?.some(p=>p.distanceTo(k[last])<.08))last++
 if(last<4||!k.slice(2,last).some((q,j)=>nearby(k[j+1],q,peers)))return
 const blocks=rackBlocks(rack)
 for(const depth of [0,.025,.05,.09,.15,.22])for(const offset of [0,.05,-.05,.10,-.10,.16,-.16,.24,-.24,.32,-.32]){
  const corner=a.clone().addScaledVector(right,depth*side).addScaledVector(facing,offset)
  const mid=corner.clone().setY(y)
  const turn=new CubicBezierCurve3(a,corner,mid,k[last])
  const head=turn.getPoints(16)
  if(head.some((q,i)=>i&&(nearby(head[i-1],q,peers)||blocks.some(b=>intersects(head[i-1],q,b)))))continue
  const next=tiesAlong(span,[tip,...head,...k.slice(last+1)])
  if(fits(ac,next))return next
 }
}

export function separateRuns(game,pose,links,frames,fit){
 const result=new Map()
 for(const link of links){
  const span=clearMounts(game,link,frames)
  if(span)result.set(link,span)
 }
 const dc=links.filter(l=>l.id!=='ac')
 fanOut(game,frames,dc,result,fit,links.find(l=>l.id==='ac'))
 const current=l=>result.get(l)||l.span
 const ordered=game.plan.id==='balcony'?[...links.filter(l=>l.id==='ac'),...dc]:[...links].reverse()
 for(const l of ordered){
  const peers=[]
  for(const other of links)if(other!==l)reserve(peers,other,current(other).knots)
  if(game.plan.id==='balcony'&&l.id!=='ac'&&l.path.rack?.side&&!l.path.rack.vertical&&current(l).knots.length>=5){
   const s=current(l),k=s.knots
   const tip=k.at(-1),heel=k.at(-3)
   const rack=l.path.rack,blocks=rackBlocks(rack)
   let i=k.length-4
   while(i>2&&k[i].distanceTo(tip)<.65&&!l.path.pins?.some(p=>p.distanceTo(k[i])<.08))i--
   if(k.some((p,j)=>j>i&&nearby(k[j-1],p,peers))){
    const a=k[i]
    for(const reach of [.18,.36,.56,.78]){
     const lift=heel.clone().setY(a.y).lerp(a,reach)
     const turn=new QuadraticBezierCurve3(lift,heel.clone().setY(a.y),heel)
     const points=[...k.slice(0,i+1),...turn.getPoints(10),...k.slice(-2)]
     if(points.some((p,j)=>j>i&&(nearby(points[j-1],p,peers)||blocks.some(b=>intersects(points[j-1],p,b)))))continue
     const next=tiesAlong(s,points)
     if(fit(l,next)){result.set(l,next);break}
    }
   }
  }
  if(l.id==='ac'&&game.plan.id!=='flat'){
   const turn=gridTurn(l,current(l),peers,fit)
   if(turn)result.set(l,turn)
  }
  const span=split(game,frames,pose,l,current(l),peers,fit)
  if(span)result.set(l,span)
 }
 if(game.plan.id==='pitch'||game.plan.id==='balcony')clearClips(links,result)
 return result
}
