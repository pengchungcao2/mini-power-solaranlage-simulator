import {Box3,CubicBezierCurve3,Matrix4,QuadraticBezierCurve3,Vector3} from 'three'
import {sideYard} from './yard-corner.js'
const V=(...a)=>new Vector3(...a)

function station(points,z){
 const i=points.findIndex(p=>p.z<z)
 if(i<1)return
 const a=points[i-1],b=points[i]
 return {i,p:a.clone().lerp(b,(a.z-z)/(a.z-b.z)),dir:b.clone().sub(a).normalize()}
}

// Keep the incoming order on the paving, then stagger the risers by
// socket height so the low plugs can turn behind the taller leads.
function single({span,link,start,rank,extended},diagonal){
 const {knots}=span,tip=knots.at(-1),heel=knots.at(-3),lane=link.path.lane
 const right=link.path.rack.pvRight
 if(right||extended){
  // Zendure connects on the right, SunEnergyXT on the left. With a
  // tall stack the tray drops almost to the paving. Cross its lip at
  // deck height and let the cable rise alongside the outside rail.
  const entry=start.p,s=Math.sign(tip.x),dir=right?1:-1
  const x=tip.x+(right?.035:-.118)+rank*.030
  if(Math.abs(x)<1.07||s*entry.x<.3)return
  const z=tip.z+(right?.021+.029*(3-lane):.110+.032*(3-lane))
  const step=1.05+.034*(s>0?rank:3-rank)
  const corner=V(s*Math.max(step,s*(entry.x+(x-entry.x)*.33)),entry.y,1.18)
  // On a taller left-hand stack a longer turn into the upper sockets
  // leaves cable for the route past the panel feet, clear of the tray.
  const turn=right?.103:Math.min(.38,Math.max(.235,tip.y*.275))
  const rise=V(x,tip.y-turn,z)
  const offset=extended?Math.min(right?.16:.102,.14*(entry.x-x)):.19*(entry.x-x)
  const from=V(diagonal?x+offset:x,right?.066:.044,extended?(right?.538:.464):.455)
  const high=extended?Math.min(rise.y-.015,1.22):.184
  const arc=new QuadraticBezierCurve3(from,V(right?x:x-.004,.066,z),V(x,high,z))
  const end=new CubicBezierCurve3(rise,rise.clone().setY(heel.y-.01),heel.clone().setX(heel.x+dir*.032),heel)
  return [entry,corner,...arc.getPoints(7),...end.getPoints(9)]
 }
 const x=tip.x-.126+rank*.030+(diagonal&&tip.x>0?(rank-3)*.010:0),z=tip.z+.030+.028*(3-lane)
 const entry=start.p
 const corner=V(entry.x+(x-entry.x)*.14,entry.y,1.15)
 const rise=V(x,tip.y-.106,z)
 const end=new CubicBezierCurve3(rise,rise.clone().setY(heel.y-.010),heel.clone().setX(heel.x-.032),heel)
 const curve=[entry,corner]
 if(x<0){
  // Left of the door the runs arrive from beneath the carrier. Start
  // the diagonal rise below the crossbar and finish outside the case.
  const rack=link.path.rack
  if(corner.x> -1.05||rack.center.y-rack.height/2<(diagonal?.240:.265)||rise.y<.235)return
  if(diagonal){
   // Keep the crossing below the rail until the last turn. Allow a
   // 12 mm envelope above the curve's 228 mm high outside shoulder.
   curve.push(...new QuadraticBezierCurve3(V(x+(entry.x-x)*.24,.066,.42),
    V(x+.045,.074,.16),V(x,.228,.158)).getPoints(7))
  }else curve.push(V(x+.225,.066,.405),...new QuadraticBezierCurve3(
    V(x+.195,.066,.335),V(x+.050,.086,.165),V(x,.228,.158)).getPoints(7))
 }else{
  // Step edge at Z=1.1355, half width 1.0225. Leave room for the bands.
  corner.x=Math.max(1.052+.034*rank,corner.x)
  if(!diagonal)curve.push(V(x,.066,.405))
  const approach=diagonal?V(x+.8*(entry.x-x)*(.405-z)/(entry.z-z),.066,.405):V(x,.066,z+.11)
  curve.push(...new QuadraticBezierCurve3(approach,V(x,.066,z),V(x,.176,z)).getPoints(6))
 }
 curve.push(...end.getPoints(8))
 return curve
}

// In a parallel bank the left tower stands above the front steps. The
// two narrow slots on the right are between the controller and towers.
function parallel({span,link,start,rank,bay},staged){
 const {knots}=span,tip=knots.at(-1),heel=knots.at(-3),{lane,rack}=link.path
 const entry=start.p,curve=[entry]
 const step=bay===0
 const x=tip.x+(step?-.132+rank*.033:-.064+rank*.024)
 const z=tip.z+.029+.027*(3-lane)
 const rise=V(x,Math.max(step?.294:.238,tip.y-.095),z)
 if(step){
  if(x>.90||tip.x<.80||tip.x>.92)return
  const at=(s,h)=>V(entry.x+(x-entry.x)*(entry.z-s)/(entry.z-.40),h,s)
  // When the direct climb crosses a neighbour, pass between the low
  // and high runs and climb just before the first riser.
  if(staged&&entry.y<.078){
   const h=entry.x<1.3?.089:entry.y
   curve.push(at(1.262,h),at(1.19,h))
  }
  const lift=.025*(rank%2)
  curve.push(at(1.15,.137+lift),at(.98,.139+lift),at(.839,.192+lift),at(.66,.196),
   at(.528,.255),V(x,.258,.401),...new QuadraticBezierCurve3(
    V(x,.258,z+.055),V(x,.258,z),V(x,.286,z)).getPoints(5))
 }else{
  // Cross below the runner. Start the vertical only in a free slot,
  // accounting for the controller as well as both neighbouring cases.
  if(x<1.3||rack.center.y-rack.height/2<.23||rack.bays.some(b=>
   Math.abs(x-rack.center.x-b.x)<b.w/2+.012))return
  const at=(s,h)=>{
   const side=rank===0&&s<.5?.036:0
   return V(Math.max(1.045,entry.x+(x-entry.x)*(entry.z-s)/(entry.z-.125)-side),h,s)
  }
  const h=.066+.026*(bay>1?2:rank%2)
  curve.push(at(1.15,entry.y>.103?Math.max(entry.y,h):h),at(.45,h),
   ...new QuadraticBezierCurve3(at(.339,h),at(.135,h+.015),V(x,.193,.139)).getPoints(7))
 }
 curve.push(...new CubicBezierCurve3(rise,rise.clone().setY(heel.y-.012),
  heel.clone().setX(heel.x-.028),heel).getPoints(8))
 return curve
}

function proposal({span,start,extended},curve){
 const {knots}=span,entry=start.p
 const next=[...knots.slice(0,start.i),...curve,...knots.slice(-2)]
 const ties=span.ties.map(t=>{
  if(t.p.z>=entry.z)return t
  const at=station(curve,t.p.z)
  if(at)return {...t,p:at.p,dir:at.dir}
  // A clip along a vertical rise can be behind every point on the
  // replacement bend. Keep its elevation on the new riser instead.
  if(extended){
   const i=curve.findIndex(p=>p.y>=t.p.y)
   if(i<1)return
   const a=curve[i-1],b=curve[i]
   return {...t,p:a.clone().lerp(b,(t.p.y-a.y)/(b.y-a.y)),dir:b.clone().sub(a).normalize()}
  }
 })
 if(ties.some(t=>!t))return
 const turned=new Set([...span.turned||[],...curve])
 return {...span,knots:next,ties,turned,rerouted:true}
}

// A custom mount can be over a step or too far off-axis for the short
// turns. Start the fan farther back so the runs reach the wall in order.
// Keep low plugs farther forward than leads climbing past them.
function sweep({span,start,link,rank},count,[pitch,stagger,shift]){
 const sign=link.path.rack.pvRight?1:-1
 const k=span.knots,tip=k.at(-1),heel=k.at(-3),lane=link.path.lane
 const p=start.p,s=Math.sign(tip.x),step=Math.abs(tip.x)<1.07
 const n=sign>0?rank:count-1-rank
 const x=tip.x+sign*((pitch<.02?.028:.04)+pitch*n),z=tip.z+.040+.032*(3-lane)
 const lift=stagger*(rank+1)
 const toward=(t,y)=>V(p.x+(x-p.x)*(p.z-t)/(p.z-z),y,t)
 const line=[p]
 const rise=V(x,Math.max(step?.29:.18,tip.y-.15),z)
 if(step){
  for(const [t,h] of [[1.168,.14],[.866,.197],[.539,.26]])line.push(toward(t,h+lift))
  line.push(V(x,.26+lift,.34))
 }else{
  const corner=toward(1.165,.066+lift)
  corner.x=s*Math.max(s*corner.x,1.055+.034*(s>0?rank:count-1-rank))
  const approach=toward(.50,.066+lift)
  approach.x+=shift*(x-approach.x)
  const arc=new QuadraticBezierCurve3(approach,V(x,.066+lift,z),V(x,Math.min(rise.y-.014,.66),z))
  line.push(corner,...arc.getPoints(8))
 }
 const end=new CubicBezierCurve3(rise,rise.clone().setY(heel.y-.01),heel.clone().setX(heel.x+sign*.032),heel)
 line.push(...end.getPoints(9))
 return line
}

// Reserve the case, front lip, bearing rails and entrance steps from
// storageRack() and house(). The clearance includes lacing bands.
export function wallObstacles(blocks,{center,width,height,depth}){
 const bottom=center.y-height/2,front=center.z+depth/2
 const near=[...blocks],inverse=new Matrix4()
 function exclude(x,r,minY,maxY,minZ,maxZ){
  const box=new Box3(V(x-r,minY,minZ),V(x+r,maxY,maxZ)).expandByScalar(.011)
  near.push({bounds:box,box,inverse})
 }
 exclude(center.x,width/2,bottom,bottom+height,0,front)
 exclude(center.x,width/2+.0225,bottom-.008,bottom,front+.001,front+.025)
 for(const s of [-1,1])exclude(center.x+s*width*.372,.0355,bottom-.024,bottom,0,front+.013)
 for(let i=0;i<3;i++)exclude(0,1.0225,0,.2365-i*.06,0,.4995+i*.318)
 return near
}

// For wall units whose AC outlet faces away from the house socket,
// a diagonal climb can run through the lower rail. Stay beneath the
// tray until its far edge and rejoin the original wall run beyond it.
function belowShelf(ac,rack,blocks,intersects,fits){
 const {span}=ac,k=span.knots
 const direction=Math.sign(k.at(-1).x-k[0].x)
 if(direction*(k[0].x-rack.center.x)>=0)return
 const boxes=wallObstacles(blocks,rack)
 const hit=k.findIndex((b,i)=>i>2&&boxes.some(q=>intersects(k[i-1],b,q)))
 if(hit<3)return
 const x=rack.center.x+direction*(rack.width/2+.065)
 const y=rack.center.y-rack.height/2-.046
 if(y<.09)return
 let first=hit-1
 while(first>2&&k[first].y>y)first--
 const a=k[first]
 if(a.y>y||Math.abs(a.z-.049)>.003)return
 for(let end=hit+1;end<k.length-2;end++){
  const b=k[end]
  if((b.x-x)*direction<.18||Math.abs(b.z-.049)>.003)continue
  const corner=V(x,y,.049)
  const line=[a,a.clone().lerp(corner,.87),corner,corner.clone().lerp(b,.09),b]
  if(line.some((p,i)=>i&&boxes.some(q=>intersects(line[i-1],p,q))))continue
  const knots=[...k.slice(0,first),...line,...k.slice(end+1)]
  const ties=span.ties.map(t=>{
   if((t.p.x-a.x)*direction<=0||(b.x-t.p.x)*direction<=0)return t
   const [u,v]=(t.p.x-x)*direction<0?[a,corner]:[corner,b]
   return {...t,p:u.clone().lerp(v,(t.p.x-u.x)/(v.x-u.x)),dir:v.clone().sub(u).normalize()}
  })
  const next={...span,knots,ties,rerouted:true}
  if(fits(ac,next))return next
 }
}

// Two rows can be aligned almost exactly at the start of the fan. Give
// the farther run its own channel, preserving the panel's terminal axis.
// The entire displaced section is tested together with the wall run.
function freeEntry(members){
 const z=2.9
 for(const m of members){
  m.extended=true
  m.start=station(m.span.knots,z)
  if(!m.start||m.start.i<2||m.start.p.y>.18||m.span.raised?.size)return false
 }
 for(const m of members){
  const b=m.start.p,k=m.span.knots
  const other=members.find(n=>k[0].z>n.span.knots[0].z+.5&&b.distanceTo(n.start.p)<.024)
  if(!other)continue
  const dx=Math.sign(b.x-other.start.p.x||1)*.040
  const knots=k.map((p,i)=>i>=2&&i<=m.start.i&&p.z<k[0].z-.21?p.clone().setX(p.x+dx):p)
  const ties=m.span.ties.map(t=>{
   const at=t.p.z>=z&&station(knots,t.p.z)
   return at?{...t,p:at.p,dir:at.dir}:t
  })
  m.span={...m.span,knots,ties}
  m.start=station(knots,z)
  m.start.changed=2
 }
 members.sort((a,b)=>a.start.p.x-b.start.p.x)
 members.forEach((m,j)=>m.rank=j)
 return true
}

export function separateWallLeads(game,links,result,fits,blocks,intersects,nearby,ac){
 if(game.loc===3&&(game.custom?.face==='yardLeft'||game.custom?.face==='yardRight'))
  return sideYard(game,links,result,fits,blocks,intersects,nearby,ac)
 if(!ac||links.some(l=>l.path.pins?.length||game.bends?.[l.id]?.length||game.tracks?.[l.id]!=null))return
 const bank=links.filter(l=>l.path.rack)
 if(bank.length<2||bank.length>12||!bank.every(({path:{rack,mc4,lane}})=>
  rack.vertical&&rack.side&&mc4&&(rack.pvRight?rack.right.x<-.999:rack.right.x>.999)&&
  Number.isInteger(lane)&&lane>=0&&lane<4))return
 const {bays,height,pvRight:right}=bank[0].path.rack
 const multi=bays.length>1,xt=game.dev?.startsWith('sxt')
 const extended=!multi&&(right||xt)&&height>.36
 if(right&&multi)return
 if(multi&&(!bank[0].path.rack.cover||game.plan.houseType!=='duplex'))return
 const members=bank.map(link=>({link,span:result.get(link)||link.span,extended}))
 if(xt&&!multi&&game.custom?.face==='wall'&&game.acTrack==null&&!game.acBends?.length&&!ac.path.pins?.length){
  const grid=belowShelf(ac,bank[0].path.rack,blocks,intersects,fits)
  if(grid)result.set(ac,grid)
 }
 // The garden reservation ends near the paving. Check the full height
 // here, including the two original points forming each connector axis.
 function tryBank(reach,near,paths){
  const peers=[]
  function reserve(link,{knots}){
   for(let i=1;i<knots.length;i++){
    const u=knots[i-1],v=knots[i]
    if(Math.min(u.z,v.z)>reach)continue
    peers.push({link,u,v,box:new Box3().setFromPoints([u,v]).expandByScalar(.021)})
   }
  }
  for(const l of [...links,ac])if(!bank.includes(l))reserve(l,result.get(l)||l.span)
  const fixed=peers.length
  function clear(build){
   peers.length=fixed
   for(const m of members){
    const path=build(m)
    if(!path)return false
    m.next=proposal(m,path)
    if(!m.next)return false
    reserve(m.link,m.next)
   }
   for(const {link,next,start} of members){
    const k=next.knots,others=peers.filter(q=>q.link!==link)
    for(let i=start.changed||start.i+1;i<k.length;i++){
     const a=k[i-1],b=k[i]
     if(Math.max(a.z,b.z)>reach||near.some(q=>intersects(a,b,q))||nearby(a,b,others))return false
    }
   }
   // Commit the bank together. A rejected sleeve must also restore any
   // earlier, already checked geometry in the renderer's cache.
   for(const m of members)if(!fits(m.link,m.next)){
    for(const {link} of members)if(result.has(link))fits(link,result.get(link))
    return false
   }
   for(const {link,next} of members)result.set(link,next)
   return true
  }
  return paths.some(clear)
 }
 function standard(){
  for(const m of members){
   const tip=m.span.knots.at(-1),{rack}=m.link.path
   if(!multi&&Math.abs(tip.x)<1.3||tip.y<.3||tip.z<.055||tip.z>(rack.pvRight?.27:.10)||m.span.raised?.size)return
   m.bay=rack.pvRight?0:rack.bays.findIndex(b=>!b.hub&&Math.abs(rack.center.x+b.x-b.w/2-tip.x-.047)<.001)
   if(m.bay<0)return
   m.start=station(m.span.knots,right||extended?1.52:1.28)
   if(!m.start||m.start.i<2||m.start.p.y>.14)return
  }
  members.sort((a,b)=>a.start.p.x-b.start.p.x)
  const count=new Map()
  for(const m of members){
   m.rank=count.get(m.bay)||0
   if(m.rank>3)return
   count.set(m.bay,m.rank+1)
  }
  const turn=multi?parallel:single,reach=right||extended?1.54:1.31
  const paths=[m=>turn(m,false)]
  if(multi||right||xt||game.custom?.face==='wall')paths.push(m=>turn(m,true))
  return tryBank(reach,blocks.filter(q=>q.bounds.min.z<=reach),paths)
 }
 const rack=bank[0].path.rack
 if(standard()||game.loc!==3||game.custom?.face!=='wall'||multi||rack.cover||
    members.length>4||!freeEntry(members))return
 // Pitch, lift per lane and fraction of the final turn taken early.
 // Prefer flat runs. A tight budget can require height instead of width.
 const options=[[.029,0,0],[.029,0,.5],[.029,.025,.5],[.029,.025,0],[.046,.025,.5],[.012,.025,0],[.022,.015,0]]
 tryBank(Infinity,wallObstacles(blocks,rack),options.map(opt=>m=>sweep(m,members.length,opt)))
}
