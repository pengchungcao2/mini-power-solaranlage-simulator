import {CubicBezierCurve3,QuadraticBezierCurve3} from 'three'

// Bottom centres in appliance coordinates. Every cabinet, including the
// controller, bears on its own two rails. The gaps between them stay open.
export function rackBays(m){
 const {width,depth,rearPorts}=m.size
 const bay=(x,w,d,hub=false)=>({x,w,d,z:(depth-d)/2,hub,
  rail:rearPorts&&!hub&&m.bracket?w/2+.002:w*.372})
 if(!m.rig)return [bay(0,width,depth)]
 const bays=m.rig.towers.map(t=>bay(t.at.x,t.size.width,t.size.depth))
 const hub=m.rig.hub
 if(hub)bays.push(bay(hub.position.x,hub.userData.size.width,hub.userData.size.depth,true))
 return bays
}

// Equipment-local dimensions for the covered preset. The back is measured
// from the actual support plane, including the gap for rear connectors.
export function shelterSize(m){
 const {width,height,depth}=m.size
 const back=m.vertical?m.at.clone().sub(m.center).dot(m.facing):-depth/2-.033
 const front=depth/2+.068,eave=height/2+.119
 // The gap between the first head and the Power Dock stays free of cases,
 // even when a third head or expansion packs are fitted.
 const hub=m.rig?.hub
 const inlet=m.f?.id==='wall'&&hub?
  {x:hub.position.x-hub.userData.size.width/2-.033,z:back+.077,r:.018}:null
 // One vertical entry per bank of DC inputs. The outermost side sockets
 // already sit beyond the left eave. Their tails can come around that edge.
 const entries=[]
 if(m.f?.id==='wall'&&(m.size.sidePorts||m.size.rearPorts))
  for(const [i,bay] of rackBays(m).entries()){
   if(bay.hub||!i&&m.size.sidePorts)continue
   const x=m.size.sidePorts?bay.x-bay.w/2-.066:bay.x
   entries.push({i,x,z:back+.052,r:.027})
  }
 return {back,front,eave,peak:eave+(front-back)*.09,width:width+.124,inlet,entries}
}

// Only the visual service tails use this geometry, never the persistent
// polyline or the bill. One small record is shared by the whole loom.
export function cableRack(m,covered){
 const {width,height,sidePorts:side}=m.size
 // The SolarFlow has the AC socket on the left, its four PV pairs on
 // the right. Mirror the single-bay routing frame, leaving the case fixed.
 const right=m.size.pvRight?m.right.clone().negate():m.right
 return {side,width,height,depth:m.size.depth,center:m.center,base:m.base,right,facing:m.facing,pvRight:m.size.pvRight,
  vertical:m.vertical,slope:m.slope,bays:rackBays(m),cover:covered?shelterSize(m):null}
}

// On level installations, guide the last floor span under the runners and
// between the levelling feet. All projections are in the horizontal plane,
// so the same clearance applies after rotating an indoor unit.
function floorLead(rack,line,ac){
 if(line.length<4||rack.slope)return line
 const {center,width,height,depth,base,bays,right,facing}=rack
 const route=ac?line.slice().reverse():line.slice()
 const [from,foot,arm,tip]=route.slice(-4)
 const floor=center.y-height/2-base
 if(Math.abs(foot.y-floor)>.09||Math.abs(foot.y-from.y)>.001)return line
 // Midway between the 8.5 mm pad and the underside of the steel runner.
 const y=floor+.019
 const dir=foot.clone().sub(from).setY(0),len=dir.length()
 if(len<.08)return line
 dir.normalize()
 const normal=dir.clone().set(-dir.z,0,dir.x)
 const end=foot.clone().setY(y)
 const start=end.clone().addScaledVector(dir,-Math.min(len*.94,width+depth+.32))
 const bends=[]
 function avoid(x,z){
  const delta=center.clone().addScaledVector(right,x).addScaledVector(facing,z).sub(end)
  const u=delta.dot(dir),v=delta.dot(normal)
  if(u>=0||u<=-len||Math.abs(v)>.085)return
  // Keep the span centred in a clear bay too. Otherwise a deflection
  // around one pin can push the previous straight run into the next leg.
  const shift=Math.sign(-v||1)*Math.max(0,.044-Math.abs(v))
  bends.push({u,p:end.clone().addScaledVector(dir,u).addScaledVector(normal,shift)})
 }
 for(const bay of bays)for(const x of [-bay.rail,bay.rail])for(const z of [-.345,.345])
  avoid(bay.x+x,bay.z+z*bay.d)
 if(rack.cover)for(const s of [-1,1])avoid(s*(width/2+.028),rack.cover.back+.009)
 bends.sort((a,b)=>a.u-b.u)
 // On a raised raceway, start the rise inside the clear rear slot. This
 // avoids paying for an extra vertical drop to the ground and back.
 const rise=!ac&&foot.y-y>.03?[end.clone().addScaledVector(dir,-.037),foot]:[end]
 const shoulder=arm.distanceTo(tip)>.02&&!ac?arm.clone().lerp(tip,.26):arm
 route.splice(-3,3,start,...bends.map(b=>b.p),...rise,shoulder,tip)
 return ac?route.reverse():route
}

// Recover the small extra length of a square turn by opening up the last
// free corner. Both adjacent spans must be on the same mounting surface.
function trimTurn(points,bend,available){
 const from=points.at(-1),prev=points.at(-2)
 if(from.distanceTo(bend)<=available)return
 const leg=prev.clone().sub(from),len=leg.length()
 const delta=bend.clone().sub(from),dot=delta.dot(leg.normalize())
 const trim=dot+available<=0?len:(delta.lengthSq()-available**2)/(2*(dot+available))
 if(trim>=len-.001)points.pop()
 else points[points.length-1]=from.clone().addScaledVector(leg,trim)
}
const span=(points,start=0,end=points.length-1)=>{
 let total=0
 for(let i=start;i<end;i++)total+=points[i].distanceTo(points[i+1])
 return total
}

// On an exposed bank a grid lead can return diagonally through the next
// tower. Use the clear space over the row or behind the backplates. Keep
// the measured lead if a manual waypoint leaves no room for a service loop.
function wallGrid({pts,rack,pins}){
 const {center,right,facing,bays,side,width,height,depth,cover}=rack
 const [socket,tip,drop,base,end]=pts
 if(end&&side&&!cover&&bays.length===1&&!pins?.length&&Math.abs(right.x)>.999&&
    end.clone().sub(center).dot(right)<-width/2-.055&&
    (end.y<center.y+height/2+.075||Math.abs(base.x-drop.x)>.0001)){
  // The wall carrier has a 31 mm gap and 10 mm fixings. Keep the
  // 15.6 mm AC jacket midway between the screws and the back skin.
  const rail=center.clone().addScaledVector(facing,-depth/2-.011).setY(tip.y-.040)
  const guide=[socket,tip,rail.clone().addScaledVector(right,width/2+.065),
   rail.addScaledVector(right,-width/2-.065),...pts.slice(4)]
  if(span(guide)<=span(pts))return guide
 }
 if(!end||Math.abs(base.y-drop.y)>.0001||Math.abs(base.clone().sub(drop).dot(right))>.0001||
   pins?.some(p=>p.distanceToSquared(base)<1e-10))return pts
 const hub=bays.at(-1).hub
 if(!side&&!hub)return pts
 const x=end.clone().sub(center).dot(right)
 if(!hub&&!cover&&x>width/2+.065)return pts
 const top=center.y+(cover?.peak??height/2)+.052
 const line=[socket,tip]
 let i=4
 if(end.y>tip.y){
  if(end.y<top&&pts[5]?.y>=top&&!pins?.some(p=>p.distanceToSquared(end)<1e-10))i++
  if(pts[i].y<top)return pts
  if(hub&&!cover){
   const front=tip.clone().setY(top)
   // Keep the original hanging loop when routing over the top of an
   // exposed controller, rather than stretching a diagonal to the outlet.
   const turn=front.clone().addScaledVector(right,-.067)
   const slack=span(pts,1,i)-turn.distanceTo(pts[i])-(top-tip.y)-.067
   if(slack>.12){
    const low=Math.max(drop.y,tip.y-slack/2)
    line.push(tip.clone().setY(low),turn.clone().setY(low),turn)
   }else line.push(front)
  }
  else if(!hub){
   const outside=tip.clone().addScaledVector(right,cover?.053:.018)
   line.push(outside.setY(top))
  }else return pts
  if(i===5)line.push(end.clone().setY(top))
 }else if(!hub&&x<-width/2-.055){
  const rail=center.clone().addScaledVector(facing,-depth/2-.011).setY(tip.y-.065)
  line.push(rail.clone().addScaledVector(right,width/2+.065),rail.addScaledVector(right,-width/2-.065))
 }else return pts
 if(i===5)trimTurn(line,pts[i],span(pts,0,i)-span(line))
 line.push(...pts.slice(i))
 return span(line)<=span(pts)+1e-8?line:pts
}

export function rackLead(path,branch,ac){
 const {rack,pts,pins}=path,line=branch?.line||pts
 if(!rack.vertical)return floorLead(rack,line,ac)
 if(ac)return wallGrid(path)
 if(pts.length<5)return line
 const {side,width,height,center,right,facing,bays,cover}=rack
 const socket=pts.at(-1),tip=line.at(-1)
 const socketX=socket.clone().sub(center).dot(right)
 const bay=bays.findIndex(b=>!b.hub&&Math.abs(socketX-b.x)<b.w/2+(rack.pvRight?.033:.02))
 if(bay===-1)return line
 // Hold the moulding square to the socket, including the outer arms of a Y.
 const arm=tip.clone().addScaledVector(side?right:facing,-(path.branch?.012:branch?.019:.057))
 const bottom=center.y-height/2
 const top=center.y+(cover?.peak??height/2)
 const lane=path.lane??0
 const pinned=p=>pins?.some(q=>q.distanceToSquared(p)<1e-10)
 // The last survey points describe the connection stub and its wall drop.
 // The wall solver may also pass a door jamb inside the cabinet silhouette.
 let cut=pts.length-4
 while(cut>1&&pts[cut-1].y>bottom+.003&&pts[cut-1].y<top+.06&&!pinned(pts[cut-1]))cut--
 const points=pts.slice(0,cut),from=points.at(-1)
 if(!from||pinned(pts.at(-4)))return line
 const lateral=from.clone().sub(center).dot(right)
 if(!cover&&side&&Math.abs(lateral)>width/2+.75&&from.y>bottom-.5&&from.y<top+.5){
  // A lead coming around the house corner need not dip all the way
  // below the carrier. Run across the clear gap behind the uprights.
  const rail=center.clone().addScaledVector(facing,-rack.depth/2-.011)
  points.push(rail.clone().addScaledVector(right,Math.sign(lateral)*(width/2+.10)).setY(arm.y-.029),
   rail.addScaledVector(right,arm.clone().sub(center).dot(right)).setY(arm.y-.029))
 }else if(from.y<=bottom+.003){
  // Keep the entire turn below the tray. A diagonal shortcut through the
  // footprint is especially visible on the cabinet nearest the doorway.
  const bend=arm.clone().setY(Math.max(from.y,bottom-.052))
  const approach=[]
  const budget=span(pts,cut-1)
  const available=budget-bend.distanceTo(arm)-arm.distanceTo(tip)-(path.mc4?tip.distanceTo(socket):0)
  const spare=available-from.distanceTo(bend)
  if(side&&!path.branch&&spare>.018&&arm.y-bend.y>.073){
   // Four stacked sockets get four separate approaches. The lowest
   // outside plug can take up the surplus from a detour around a doorway.
   const offset=Math.min(.019*(3-lane),spare*.57)
   if(offset>0){
    bend.addScaledVector(facing,offset)
    approach.push(bend.clone().setY(arm.y-.045))
   }else if(!bay&&spare>.065)bend.addScaledVector(right,-Math.min(.095,spare*.53))
  }
  // Tall packs leave less space below the runners. Borrow slack from
  // the last unpinned turn on the paving, never from a longer cable.
  const prev=points.at(-2)
  if(prev&&!pinned(from)){
   const paving=Math.abs(prev.y-from.y)<.001
   if(paving&&bottom-from.y<.038&&prev.clone().sub(center).dot(facing)>rack.depth/2+.15){
    // On a low wall mount the projecting arms almost reach the paving.
    // Approach the slot from the front, entirely outside the bearing pads.
    points[points.length-1]=bend.clone().addScaledVector(facing,rack.depth/2+.064-bend.clone().sub(center).dot(facing))
   }else if(paving||Math.abs(prev.clone().sub(from).dot(facing))<.001){
    trimTurn(points,bend,available)
   }
  }
  points.push(bend,...approach)
 }else if(from.y>=top+.06){
  // A feed coming down the wall passes vertically through a real bushing.
  const entry=cover?.entries.find(e=>e.i===bay)
  const next=points.length
  if(entry||cover&&side){
   const x=entry?entry.x+(lane%2?-.0085:.0085):-width/2-.102
   const z=entry?entry.z+(lane<2?.0085:-.0085):cover.back+.049+.018*(lane-1.5)
   const a=center.clone().addScaledVector(right,x).addScaledVector(facing,z)
   points.push(a.clone().setY(top+.075),a.setY(top-.068))
   points.push(arm.clone().setY(top-.09))
  }else points.push(arm.clone().setY(top+.024))
  if(cut<pts.length-4&&from.y>top+.085){
   // Retain the old wall path up to the weather cover, especially where
   // a shutter or a door head forced the route to turn just above it.
   const p=pts[cut],entry=points[next]
   const y=top+.077
   const bend=from.clone().lerp(p,(from.y-y)/(from.y-p.y))
   const available=span(pts,cut-1)-span(points,next)-points.at(-1).distanceTo(arm)
    -arm.distanceTo(tip)-(path.mc4?tip.distanceTo(socket):0)
   const approach=[from,bend]
   trimTurn(approach,entry,available-from.distanceTo(bend))
   if(approach.length>1)points.splice(next,0,approach[1])
  }
 }else return line
 points.push(arm)
 if(arm.distanceToSquared(tip)>1e-10)points.push(tip)
 return points
}

// A common cover is too wide to go around on the original lead. Bring the
// loop across the front lip, then back between the cases, above the shelf.
// The two legs of the loop share the slack left by the surveyed endpoints.
function dockLead(pts,m,inlet,peak){
 const [,tip,drop,base,end]=pts
 const x=m.center.x+inlet.x,z=m.center.z+inlet.z
 const top=m.center.y+peak+.092
 if(end.y<m.center.y+peak+.04)return false
 const elbow=tip.clone().setX(x).setY(tip.y+.045)
 const rear=elbow.clone().setZ(z).setY(tip.y+.183),rise=rear.clone().setY(top)
 const available=tip.distanceTo(drop)+drop.distanceTo(base)+base.distanceTo(end)
 const used=()=>Math.abs(x-tip.x)+elbow.y-tip.y+elbow.distanceTo(rear)+rear.distanceTo(rise)+rise.distanceTo(end)
 // On a low shelf the paving limits the slack. Take the steeper diagonal
 // between the cabinets, still reaching the bore vertically.
 if(available-used()<.04)rear.y=tip.y+.32
 const y=tip.y-(available-used())/2
 if(y>tip.y||y<drop.y)return false
 pts.splice(2,2,tip.clone().setY(y),elbow.clone().setY(y),elbow,rear,rise)
 return true
}

// Redistribute the existing AC service loop around the cover. The socket,
// connector stub, wall waypoints and measured cable length stay unchanged.
export function shelterLead(route,m){
 const {pts}=route
 if(m.f?.id!=='wall'||pts.length<5)return
 const [,tip,drop,base,end]=pts
 if(tip.y<=drop.y||Math.abs(base.z-end.z)>1e-6||Math.abs(base.y-drop.y)>1e-6||
    Math.abs(base.x-drop.x)>1e-6||end.y<=tip.y)return
 const {width,peak,inlet}=shelterSize(m)
 if(inlet&&dockLead(pts,m,inlet,peak))return
 const sideLead=!!(m.size.acAxis||m.size.sidePorts)&&!m.rig?.hub
 const side=sideLead?Math.sign(tip.x-m.center.x):Math.sign(end.x-m.center.x)
 const x=m.center.x+side*Math.max(width/2+.052,side*(tip.x-m.center.x)+.045)
 const top=m.center.y+peak+.058
 const cross=side*(x-end.x)>0
 if(!side||cross&&end.y<top)return
 const wall=base.clone().setX(x)
 const bend=[wall]
 // Front connectors must clear the side before turning back to the wall.
 if(!sideLead&&!m.size.rearPorts&&!m.size.bottomPorts)bend.unshift(tip.clone().setX(x))
 // A wall waypoint beyond the canopy (e.g. at the next window) can
 // instead be reached along the outside of the front lip.
 if(inlet&&!cross)bend.unshift(tip.clone())
 const rise=cross?wall.clone().setY(top):end
 const length=y=>{
  for(const p of bend)p.y=y
  let span=tip.distanceTo(bend[0])
  for(let i=1;i<bend.length;i++)span+=bend[i-1].distanceTo(bend[i])
  return span+wall.distanceTo(rise)+rise.distanceTo(end)
 }
 const available=tip.distanceTo(drop)+drop.distanceTo(base)+base.distanceTo(end)
 let lo=drop.y,hi=tip.y
 if(length(hi)>available||length(lo)<available)return
 for(let i=0;i<30;i++){
  const y=(lo+hi)/2
  if(length(y)>available)lo=y
  else hi=y
 }
 if(cross)bend.push(rise)
 pts.splice(2,2,...bend)
}

// Opposite-side arrival. Cross each pair of feet on a level straight
// between the 8.5 mm pads and the underside of the steel runners. The
// feet and the entry plane are measured in the rotated rack's own frame.
function underRack(rack,lane,span){
 const {center,right,facing,base,height,width,depth,bays:[{rail}]}=rack
 const {knots:points}=span
 if(rack.cover||base<.039||points.length<10||span.raised?.size)return
 const x=p=>p.clone().sub(center).dot(right),z=p=>p.clone().sub(center).dot(facing)
 const bottom=center.y-height/2,y=bottom-base+.019
 const at=(u,v,h=y)=>center.clone().addScaledVector(right,u).addScaledVector(facing,v).setY(h)
 const pin=depth*.345,slot=pin-.035,pitch=.027,outer=rail+.043,inner=rail-.043
 const start=width/2+.39
 let cut=points.length-1
 while(cut>1&&x(points[cut-1])<start)cut--
 if(cut<2||Math.abs(points[cut].y-y)>.025)return
 const head=points[cut-1],step=points[cut]
 const entry=head.clone().lerp(step,(x(head)-start)/(x(head)-x(step)))
 const tip=points.at(-1),heel=points.at(-3)
 const lift=Math.min(.070,tip.y-.044-y-.012)
 if(lift<.032||slot<1.5*pitch||Math.abs(entry.y-y)>.025)return
 // One lead rounds the front of the first foot. Bring it into the
 // common slot between the rails before crossing the second pair.
 const track=[-slot+pitch,slot-pitch,slot,pin+.052][lane],exit=-slot+lane*pitch
 const anchors=[entry,at(outer,track),at(inner,track),at(-inner,exit),at(-outer,exit)]
 // Stagger the risers around the socket stack. Leave the lowest lead
 // room to turn in front of its neighbours and meet the original grip.
 const rise=at(x(tip)+Math.max(0,.05-lift)-[.031,.042,.037,.006][lane],z(tip)+[-.040,-.012,.025,.048][lane],tip.y-.044)
 const shift=lane===3?0:Math.max(0,-slot-z(tip)-.025)
 const arc=new QuadraticBezierCurve3(at(-width/2+.006,exit-.006),
  at(x(tip)-.015,exit-.034-shift*.5),at(x(rise),exit-.046-shift,y+lift))
 const grip=new CubicBezierCurve3(rise,rise.clone().addScaledVector(right,lane===3?.010:0).setY(heel.y-.019),
  heel.clone().addScaledVector(right,-.016),heel)
 anchors.push(...arc.getPoints(6),...grip.getPoints(8))
 const knots=[...points.slice(0,cut),...anchors,...points.slice(-2)]
 const changed=new Set(anchors),turned=new Set([...span.turned||[],...anchors])
 const clear=p=>{
  if(p.z<1.26)return false
  const u=Math.abs(x(p))
  if(u>width/2+.022)return true
  return p.y>=y-.001&&p.y<=bottom-.017&&
   (Math.abs(u-rail)>.044||Math.abs(Math.abs(z(p))-pin)>.031)
 }
 // Keep every tie at its original station along the incoming span.
 const ties=span.ties.map(t=>{
  const u=x(t.p)
  if(u>x(head))return t
  for(let i=cut;i<knots.length;i++){
   const a=knots[i-1],b=knots[i]
   if(x(b)>u)continue
   return {...t,p:a.clone().lerp(b,(x(a)-u)/(x(a)-x(b))),dir:b.clone().sub(a).normalize()}
  }
 })
 if(ties.some(t=>!t))return
 return {changed,clear,span:{...span,knots,ties,turned,rerouted:true}}
}

// Separate a single floor unit's risers before the last 44 mm into
// each plug. Oblique approaches keep the original service loop.
export function floorGuide({path},span){
 const {rack,lane,pts}=path
 if(!rack?.side||rack.vertical||rack.slope||rack.bays.length!==1||
    !Number.isInteger(lane)||lane<0||lane>3||!path.mc4||pts.length!==5)return
 const foot=pts.at(-3),dir=foot.clone().sub(pts.at(-4)).setY(0)
 if(dir.length()<1)return
 const along=dir.normalize().dot(rack.right)
 if(along<=-.7)return underRack(rack,lane,span)
 if(along<.7)return
 const points=span.knots.slice(),tip=points.at(-1),height=tip.y-.044
 if(points.length<10||points.at(-5).y<=height||points.at(-6).y>=height)return
 points.splice(-5,0,points.at(-5).clone().setY(height))
 const turned=new Set(span.turned),changed=new Set()
 const knots=points.map((p,i)=>{
  if(i>=points.length-3||i<2)return p
  const d=foot.clone().sub(p).dot(dir)
  if(d>.8||d<-.05)return p
  const rise=Math.min(1,Math.max(0,(tip.y-p.y)/.044))
  const across=Math.min(1,(.8-d)/.46,rise)
  const back=Math.min(1,Math.max(0,(.58-d)/.4))*rise
  const q=p.clone().addScaledVector(rack.facing,(lane-1.5)*.023*across)
   .addScaledVector(rack.right,-.024*(3-lane)*back)
  changed.add(q)
  turned.add(q)
  return q
 })
 // Stay beyond the cabinet side and both load-bearing runners.
 const clear=p=>p.clone().sub(rack.center).dot(rack.right)<-rack.width/2-.022
 const ties=span.ties.map(t=>{
  for(let i=1;i<points.length;i++){
   const a=points[i-1],b=points[i]
   if(!changed.has(knots[i-1])&&!changed.has(knots[i]))continue
   const len=a.distanceTo(b),s=a.distanceTo(t.p)
   if(len<1e-8||s+b.distanceTo(t.p)-len>1e-8)continue
   return {...t,p:knots[i-1].clone().lerp(knots[i],s/len),dir:knots[i].clone().sub(knots[i-1]).normalize()}
  }
  return t
 })
 return {changed,clear,span:{...span,knots,ties,turned,rerouted:true}}
}
