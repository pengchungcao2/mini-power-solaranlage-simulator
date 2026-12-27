import {Box3,CubicBezierCurve3,QuadraticBezierCurve3,Matrix4,Vector3} from 'three'
const V=(...a)=>new Vector3(...a)
const {max,sign}=Math

// storageRack (equipment.js) has an open underside. Work in its own
// frame so a rotated cabinet's world bounds don't close that passage.
// The cable centre is 19 mm above the paving, above the 8.5 mm pads
// and below the runners. Reserve the crossbar, both runners and posts.
export function rackBlocks(rack,feet=0){
 const {center,right,facing,width,depth,base,height,bays:[{rail}]}=rack
 const matrix=new Matrix4().makeBasis(right,V(0,1,0),facing).setPosition(center)
 const inverse=matrix.clone().invert()
 const boxes=[]
 const at=(x1,y1,z1,x2,y2,z2,foot=false)=>{
  const box=new Box3(V(x1,y1,z1),V(x2,y2,z2))
  const bounds=box.clone().applyMatrix4(matrix)
  const tips=[]
  if(foot)for(const x of [x1-.006,x2+.006])for(const z of [z1-.006,z2+.006])tips.push(V(x,0,z).applyMatrix4(matrix))
  boxes.push({box,bounds,inverse,foot,tips})
 }
 const bottom=-height/2
 at(-width/2-.012,bottom+feet-.010,-depth/2-.012,width/2+.012,height/2+.012,depth/2+.012)
 at(-width/2-.033,bottom-.019,depth/2-.010,width/2+.033,bottom+.010,depth/2+.036)
 for(const x of [-rail,rail]){
  at(x-.047,bottom-.019,-depth/2-.010,x+.047,bottom+.010,depth/2+.024)
  for(const z of [-depth*.345,depth*.345])at(x-.023,bottom-base-.01,z-.022,x+.023,bottom+.01,z+.022,true)
 }
 return boxes
}
export function reserve(list,link,points){
 for(let i=1;i<points.length;i++){
  const u=points[i-1],v=points[i]
  list.push({link,u,v,box:new Box3().setFromPoints([u,v]).expandByScalar(.021)})
 }
}
// Fan the arrivals out in angular order on the ground, then stagger
// the four risers in socket order. Keep the final straight and grip.
function terminals(entries,frame,ground,free,{along,off,tier,pitch,shift,high,lean,compact,slots}){
 const {right,facing}=frame
 const direction=sign(entries.reduce((s,q)=>s+q.d.dot(facing),0))||1
 const axis=along?facing:right
 entries.sort((a,b)=>a.d.dot(axis)-b.d.dot(axis))
 for(const [rank,o] of entries.entries()){
  const {tip,lane,k,d,l}=o
  const heel=k.at(slots?-2:-3)
  // Approaching from behind a tall rack, use the rear edge of each slot.
  const side=(rank-(entries.length-1)/2)*pitch
  const v=tip.clone().addScaledVector(right,slots?slots[lane][0]:compact?off:along?-off-tier*(3-lane):-off+side)
   .addScaledVector(facing,slots?slots[lane][1]:along?side+shift:direction*(shift+tier*(3-lane)))
  const corner=v.clone().setY(ground)
  if(lean)corner.addScaledVector(right,.04).addScaledVector(facing,.016)
  const end=corner.clone().addScaledVector(d,slots?.040:.032)
  const mid=corner.clone().setY(ground+(compact?.025:.032))
  const top=v.clone().setY(max(mid.y+.005,tip.y-(slots?slots[lane][2]:high)))
  const bend=compact?new CubicBezierCurve3(top,top.clone().lerp(heel,.18),
   heel.clone().addScaledVector(right,slots?-.014:-.025).setY(heel.y-(slots?.009:.015)),heel):
   new CubicBezierCurve3(top,top.clone().setY(heel.y-.020),heel.clone().addScaledVector(right,-.014),heel)
  o.tail=[...new QuadraticBezierCurve3(end,corner,mid).getPoints(5),...bend.getPoints(compact?9:7),...k.slice(slots?-1:-2)]
  o.end=end
  if(!free(l,o.tail))return false
 }
 return true
}
// Project each original strap station onto the replacement polyline.
function proposal(o,path){
 const {span,p,start,end,tail}=o
 const knots=[p,...path.slice(0,-1),...tail]
 const dir=end.clone().sub(start).setY(0).normalize()
 const s=v=>(v.x-start.x)*dir.x+(v.z-start.z)*dir.z
 const ties=span.ties.map(t=>{
  const pos=s(t.p),i=path.findIndex(q=>s(q)>=pos)
  if(i<1)return
  const a=path[i-1],b=path[i]
  return {...t,p:a.clone().lerp(b,(pos-s(a))/(s(b)-s(a))),dir:b.clone().sub(a).normalize()}
 })
 return {...span,knots,ties:ties.some(t=>!t)?strapPositions(span,knots):ties,turned:new Set(path),rerouted:true}
}
function strapPositions(span,knots){
 const length=[0]
 for(let i=1;i<knots.length;i++)length.push(length[i-1]+knots[i-1].distanceTo(knots[i]))
 return span.ties.map((t,i)=>{
  const s=(i+.5)*length.at(-1)/span.ties.length
  const n=length.findIndex(d=>d>=s),a=knots[n-1],b=knots[n]
  return {...t,p:a.clone().lerp(b,(s-length[n-1])/(length[n]-length[n-1])),dir:b.clone().sub(a).normalize()}
 })
}
// A relocated unit can send the grid cable through the support of a
// module. End the bypass on the paving, before the original wall run.
function bypassGrid(ac,blocks,fixed,intersects,nearby,detour,fits){
 const {span}=ac,k=span.knots
 const hits=[]
 for(let i=1;i<k.length;i++)if(blocks.some(q=>q.foot&&intersects(k[i-1],k[i],q)))hits.push(i)
 if(!hits.length)return
 let first=hits[0]-1,last=hits.at(-1)
 while(first>2&&k[first-1].y<.075&&k[first].distanceTo(k[hits[0]])<.8)first--
 while(last<k.length-2&&k[last+1].z>1.3&&k[last].distanceTo(k[hits.at(-1)-1])<.8)last++
 if(first<2||last>=k.length-2||k[last].z<=1.26)return
 const a=k[first],b=k[last]
 let budget=ac.path.meters-.001
 for(let i=1;i<k.length;i++)if(i<=first||i>last)budget-=k[i-1].distanceTo(k[i])
 const window=new Box3().setFromPoints([a,b]).expandByScalar(.376)
 const near=blocks.filter(q=>q.bounds.intersectsBox(window))
 for(const retry of [false,true]){
  const path=detour(a,b,near,budget,fixed,retry)
  if(!path||path.some((p,i)=>p.z<=1.26||i&&nearby(path[i-1],p,fixed)))continue
  const knots=[...k.slice(0,first),...path,...k.slice(last+1)]
  const ties=span.ties.map(t=>{
   if(t.base||t.p.z>a.z||t.p.z<b.z)return t
   const j=path.findIndex(q=>q.z<t.p.z)
   if(j<1)return t
   const u=path[j-1],v=path[j]
   return {...t,p:u.clone().lerp(v,(u.z-t.p.z)/(u.z-v.z)),dir:v.clone().sub(u).normalize()}
  })
  const next={...span,knots,ties,rerouted:true}
  if(fits(ac,next))return next
 }
}
// The rounded grid turn can cut the 1.07 m stair margin in floorY().
// Keep another 12 mm for the jacket on the final ground segment.
function clearStairs(ac,span,fits){
 const k=span.knots
 if(!k.some(p=>p.z<1.15&&Math.abs(p.x)<1.082&&p.y<.10))return
 const moved=new Map()
 const knots=k.map((p,i)=>{
  if(i<2||i>=k.length-2||p.y>.10||p.z<.22||p.z>1.19||Math.abs(p.x)<1.03||Math.abs(p.x)>=1.082)return p
  const q=p.clone().setX(sign(p.x)*1.082)
  moved.set(p,q)
  return q
 })
 if(!moved.size)return
 const ties=span.ties.map(t=>{
  if(!moved.has(t.p))return t
  const n=k.indexOf(t.p)
  return {...t,p:moved.get(t.p),dir:knots[n+1].clone().sub(knots[n-1]).normalize()}
 })
 const next={...span,knots,ties,rerouted:true}
 if(fits(ac,next))return next
}
export function separateSolix(game,all,result,fits,blocks,intersects,nearby,ac,detour){
 const links=all.filter(l=>!l.path.trunk)
 if(all.some(l=>l.path.pins?.length||game.tracks?.[l.id]!=null||game.bends?.[l.id]?.length))return
 if(!ac||links.length<2||links.length>4||links.some(l=>!l.path.mc4||!l.path.rack?.side||l.path.rack.slope||
   l.path.rack.vertical||l.path.rack.cover||l.path.rack.bays.length!==1||l.path.rack.base<.039||
   !Number.isInteger(l.path.lane)||l.path.lane<0||l.path.lane>3||l.path.pts.length!==(l.path.outlet?4:5)))return
 const current=l=>result.get(l)||l.span
 const rack=links[0].path.rack,{right,center}=rack
 const y=center.y-rack.height/2-rack.base+.019
 const solids=[...blocks.filter(b=>!b.cabinet),...rackBlocks(rack)]
 const axis=V(),entries=[],fixed=[]
 for(const l of all)if(l.path.trunk)reserve(fixed,l,current(l).knots)
 let grid
 if(game.acTrack==null&&!game.acBends?.length&&!ac.path.pins?.length){
  grid=bypassGrid(ac,solids,fixed,intersects,nearby,detour,fits)
  grid=clearStairs(ac,grid||ac.span,fits)||grid
 }
 reserve(fixed,ac,(grid||ac.span).knots)
 const occupied=fixed.slice()
 let crossing=false
 for(const l of links){
  const span=current(l),k=span.knots
  const p=k[0],tip=k.at(-1),d=p.clone().sub(tip).setY(0)
  if(k.length<5||d.length()<.55||p.distanceTo(k[1])<.018||tip.z<1.12||tip.y<y+.086)return
  d.normalize()
  const start=p.clone().lerp(k[1],Math.min(1,.028/p.distanceTo(k[1])))
  axis.add(d)
  entries.push({l,k,p,tip,d,start,span,lane:l.path.lane})
  if(nearby(p,start,fixed)||solids.some(q=>intersects(p,start,q)))return
  reserve(fixed,l,[p,start])
  if(!crossing){
   crossing=k.some((b,i)=>i&&nearby(k[i-1],b,occupied))
   reserve(occupied,l,k)
  }
 }
 if(!crossing){
  if(grid)result.set(ac,grid)
  return
 }
 axis.normalize()
 const across=axis.dot(right)>.78
 const pinned=fixed.length
 const checked=new Set()
 // The strip near the facade is clear on either side of the steps.
 // Test the whole chord so a diagonal cannot cut across the entrance.
 const obstructed=(a,b)=>Math.min(a.z,b.z)<1.26&&
  (Math.min(a.z,b.z)<1.10||a.x*b.x<=0||Math.min(Math.abs(a.x),Math.abs(b.x))<1.30)
 function attempt(profile,dense=true){
  fixed.length=pinned
  const free=(l,tail)=>{
   if(tail.some((b,i)=>i&&(obstructed(tail[i-1],b)||nearby(tail[i-1],b,fixed)||solids.some(q=>intersects(tail[i-1],b,q)))))return false
   reserve(fixed,l,tail)
   return true
  }
  if(!terminals(entries,rack,y,free,profile))return
  const proposals=[]
  for(const o of entries){
   const {l,start,end,tail}=o
   const box=new Box3().setFromPoints([start,end]).expandByScalar(.376)
   const close=solids.filter(q=>q.bounds.intersectsBox(box))
   const peers=fixed.filter(q=>q.link!==l&&q.box.intersectsBox(box))
   let budget=l.path.meters-.035-start.distanceTo(o.p)
   for(let i=1;i<tail.length;i++)budget-=tail[i-1].distanceTo(tail[i])
   if(budget<start.distanceTo(end))return
   let next
   // Route the low section under the runners first. A longer approach
   // leaves space for a crossing before the nearest foot.
   for(const reach of dense?[.87,1.42,.51,0]:[.87]){
    // On a diagonal all three intermediate stations can fall inside
    // feet. Also allow a single continuous search from the panel.
    const join=reach?end.clone().addScaledVector(o.d,reach):end
    const bottom=reach?detour(join,end,close,budget-start.distanceTo(join),peers,dense):[end]
    if(!bottom)continue
    let length=0
    for(let i=1;i<bottom.length;i++)length+=bottom[i-1].distanceTo(bottom[i])
    const top=detour(start,join,close,budget-length,peers,dense,false,true)
    if(!top)continue
    const path=[...top.slice(0,-1),...bottom]
    if(path.some((p,i)=>i&&(obstructed(path[i-1],p)||nearby(path[i-1],p,peers)||solids.some(q=>intersects(path[i-1],p,q)))))continue
    const proposed=proposal(o,path)
    if(!proposed||!fits(l,proposed))continue
    checked.add(l)
    reserve(fixed,l,path)
    next=proposed
    break
   }
   if(!next)return
   proposals.push([l,next])
  }
  return proposals
 }
 // First try a straight bank on the incoming side. A diagonal crossing
 // can require a narrower central bank, a lean under the rear edge,
 // or an outer turn beyond the AC lead. Dimensions are in metres.
 const front={along:true,off:.027,tier:.016,pitch:.037,shift:.038,high:.08}
 const centerLine={along:true,off:.022,tier:.017,pitch:.038,shift:0,high:.122}
 const rear={along:true,off:.022,tier:.013,pitch:.029,shift:-.038,high:.122,lean:true}
 const side={off:.067,tier:.026,pitch:.037,shift:.027,high:.08}
 const outer={off:.083,tier:.022,pitch:.035,shift:.037,high:.067}
 const split=entries.some(o=>Math.abs(o.tip.clone().sub(entries[0].tip).dot(rack.facing))>.06)
 const narrow={off:split?.045:.016,tier:.030,pitch:.034,shift:.045,high:.12}
 const low={off:.060,tier:.025,pitch:.034,shift:.010,high:.12}
 const folded={compact:true,along:true,off:.025,pitch:.024,shift:-.025,high:.035}
 const back={compact:true,along:true,off:.022,pitch:.035,shift:-.075,high:.12}
 // Across the base of a low single cabinet, stagger the four rises
 // between the rails. Each slot fixes a lateral offset, depth and turn
 // radius relative to its own seated grip. All dimensions in metres.
 const level={compact:true,along:true,pitch:0,slots:rack.depth>.33?
  [[.028,.026,.055],[.028,-.026,.055],[.028,-.078,.080],[.010,-.104,.080]]:
  [[.028,.050,.055],[.028,.025,.055],[.028,-.035,.080],[.028,-.090,.080]]}
 // From the front, reverse the fan and leave a 40 mm pitch between
 // rises. The highest lead must turn above the next moulded grip.
 const forward={...level,slots:[[.028,.025,rack.depth>.33?.065:.055],
  [.028,.065,.075],[.023,.105,.090],[.010,.145,.075]]}
 // A nearly square approach has very little slack at the furthest tee.
 // Mirror the bank about the socket plane and leave a double gap at
 // the bottom. A tall rack can use the next slot across the runners.
 const dir=sign(axis.dot(rack.facing))||1
 const flush=offset=>attempt({...level,slots:[.100,.075,.050,0].map((z,i)=>
  [.028,dir*(z-offset),offset&&i===2?.055:.080])})
 // Mixed strings have more slack on their direct leads. Put these
 // outside the shorter tee outlets so each pair can rise independently.
 const mixed={...level,slots:[[.028,.175,.115],[0,.175,.055],[.028,.075,.080],[0,0,.055]]}
 // When the array faces the broad side, the upper leads have room
 // to start climbing sooner. Move the risers towards the arriving
 // leads in order of socket height and try alternating rails as well.
 function risers(depths,offsets,heights=[.15,.095,.075,.075]){
  return attempt({...level,slots:depths.map((z,i)=>[offsets[i],dir*z,heights[i]])})
 }
 function diagonal(){
  const rail=[.028,.028,.028,.028],split=[.028,0,.028,0],steps=[.18,.12,.06,0]
  // On deep racks the AC return can cut across the four approaches
  // at floor level. A bank along the outside edge leaves it intact.
  const deep=rack.depth>.33&&dir>0
  const tall=[.17,.155,.13,.08]
  return (deep&&links.every(l=>l.path.outlet)&&risers([.21,.18,.14,.08],[0,.01,.02,.028],tall))||
   risers(steps,rail,[.17,.155,.10,.08])||risers(steps,split)||
   (deep&&risers([.18,.205,.23,.255],[0,-.03,-.06,-.09],tall))||
   risers([.20,.155,.11,.09],split)||risers([.20,.155,.11,.09],rail)||
   risers([.18,.13,.095,.07],split)||risers([.18,.13,.095,.07],rail)||
   risers([.15,.12,.09,.06],[0,.01,.02,.028])||risers([.18,.13,.095,.07],[0,.01,.02,.028])
 }
 const lowStack=all.length===12&&rack.height<.40
 const primary=across?front:side
 const final=(lowStack&&(attempt(level)||axis.dot(rack.facing)>0&&attempt(forward)))||
  attempt(primary,false)||attempt(primary)||attempt(across?side:front)||
  attempt(centerLine)||attempt(rear)||attempt({...centerLine,tier:.013})||attempt(outer)||
  ((rack.pvRight||all.length>links.length)&&attempt(narrow))||attempt(low)||
  (all.length>links.length&&(attempt(back)||attempt(folded)))||
  (all.length===12&&across&&(flush(0)||flush(.025)))||
  (links.some(l=>l.path.outlet)&&links.some(l=>!l.path.outlet)&&attempt(mixed))||
  (rack.pvRight&&attempt({...low,off:.055,shift:.100}))||
  (links.length===4&&game.loc===3&&diagonal())

 // fits caches the paid pair's geometry. Restore the earlier accepted
 // mesh on a failed group, never commit only part of the fan.
 if(final){
  for(const [l,next] of final)result.set(l,next)
  if(grid)result.set(ac,grid)
 }
 else for(const l of checked)if(result.has(l))fits(l,result.get(l))
}

