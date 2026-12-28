import * as T from 'three'
import {Line2} from 'three/addons/lines/Line2.js'
import {LineGeometry} from 'three/addons/lines/LineGeometry.js'
import {LineMaterial} from 'three/addons/lines/LineMaterial.js'
import {wallGap} from './cable.js'
import {branchEnd} from './pv-branches.js'
import {mc4End} from './mc4.js'
import {rackLead} from './device-shelter.js'
import {avoidGardenFeet} from './garden-routing.js'
import {separateRuns} from './cable-separation.js'

// Matches the circuit list. The insulation itself is matte, including in
// photographs. Only the crimp sleeves carry these colours outside the editor.
const colours=[0xffb248,0x71edcd,0x9ac4ff,0xef94a6,0xf6fbfd]
const jacket=new T.MeshStandardMaterial({vertexColors:true,roughness:.54,metalness:.09})
const V=(...xyz)=>new T.Vector3(...xyz)
const {min,max,abs,round,cos,sin,PI}=Math
const near=(a,b)=>abs(a-b)<.0001
const down=V(0,-1,0)

// Only add a foot where both ends of a straight span lie on a known surface.
function fixing(a,b,site,wx){
 if(site==='balcony'&&wx&&near(a.y,wx.deckY+.07)&&near(b.y,wx.deckY+.07))return V(0,-.066,0)
 if(!wx||site==='park')return null
 for(const [axis,wall,gap] of [['z',0,wallGap],['z',-wx.extent,-wallGap],['x',wx.bw/2,wallGap],['x',-wx.bw/2,-wallGap]]){
  if(near(a[axis],wall+gap)&&near(b[axis],wall+gap)){
   const offset=V();offset[axis]=-gap;return offset
  }
 }
 return null
}

// Local fillets, never a spline through the whole run. Short socket leads
// stay straight for the moulded grip. The centreline in cable.js is read-only.
function spine(pts,site,wx){
 const knots=[],ties=[]
 const add=p=>knots.push(p)
 let start=pts[0]
 add(start)
 for(let i=1;i<pts.length;i++){
  const prev=pts[i-1],corner=pts[i],next=pts[i+1]
  const r=next?min(.074,prev.distanceTo(corner)*.35,next.distanceTo(corner)*.35):0
  const end=r?corner.clone().lerp(prev,r/prev.distanceTo(corner)):corner
  const len=start.distanceTo(end)
  if(len>.39){
   const dir=end.clone().sub(start).normalize(),base=fixing(prev,corner,site,wx)
   const count=max(1,round(len/.67))
   // A few millimetres of slack between ties, perpendicular to the span.
   const pull=down.clone().addScaledVector(dir,dir.y).multiplyScalar(min(.005,len/count*.007))
   let last=start
   for(let j=0;j<=count;j++){
    const p=j===count?end:start.clone().lerp(end,(j+.5)/count)
    if(j<count)ties.push({p,dir,base})
    const sag=last.distanceTo(p)**2/(len/count)**2
    add(last.clone().lerp(p,.5).addScaledVector(pull,sag))
    add(p);last=p
   }
  }else if(len>1e-7)add(end)
  if(!r)continue
  start=corner.clone().lerp(next,r/next.distanceTo(corner))
  const steps=r>.02?6:3
  for(let k=1;k<=steps;k++){
   const t=k/steps
   const p=end.clone().lerp(corner,t).lerp(corner.clone().lerp(start,t),t)
   if(knots.at(-1).distanceToSquared(p)>1e-14)add(p)
  }
 }
 return {knots,ties}
}

// All jackets, paired DC leads, fittings and clips share one indexed mesh
// per route. Transport the cross-section with the tangent to avoid twisting.
function cableMesh({knots,ties,lay=0},index,yaw,cut,loose=false,branch,limit=Infinity,outlet){
 const ac=index===4,xyz=[],rgb=[],faces=[],tint=new T.Color()
 const point=V(),turn=new T.Quaternion(),side=V(),up=V()
 function ring(p,u,v,r,n,colour,connect=true){
  tint.setHex(colour)
  const base=xyz.length/3
  for(let k=0;k<n;k++){
   const a=2*PI*k/n
   point.copy(p).addScaledVector(u,r*cos(a)).addScaledVector(v,r*sin(a))
   xyz.push(point.x,point.y,point.z);rgb.push(tint.r,tint.g,tint.b)
   if(connect){
    const b=base+k,c=base+(k+1)%n
    faces.push(b-n,c-n,b,c-n,c,b)
   }
  }
 }
 // Avoid interpolating nearly opposite tube rings across a long
 // straight. Sample the relaxation zone only, without changing the route.
 if(branch?.collector||outlet){
  const reverse=!!branch?.collector
  const path=reverse?knots.slice().reverse():knots
  const sample=[path[0]]
  let travel=0
  for(let i=1;i<path.length;i++){
   const a=path[i-1],b=path[i],len=a.distanceTo(b)
   for(let s=.008;s<len-.001&&travel+s<.072;s+=.008)sample.push(a.clone().lerp(b,s/len))
   sample.push(b)
   travel+=len
   if(travel>=.072){sample.push(...path.slice(i+1));break}
  }
  knots=reverse?sample.reverse():sample
 }
 const last=knots.length-1
 const axis=outlet?.clone()||V(cos(yaw),0,-sin(yaw)),frame=[]
 let prev
 for(let i=0;i<=last;i++){
  const p=knots[i],q=knots[min(i+1,last)],a=knots[max(i-1,0)]
  const dir=q.clone().sub(a).normalize()
  if(dir.lengthSq()<.5)dir.copy(q).sub(p).normalize()
  if(prev)axis.applyQuaternion(turn.setFromUnitVectors(prev,dir))
  else{
   axis.addScaledVector(dir,-axis.dot(dir))
   if(axis.lengthSq()<.001)axis.crossVectors(abs(dir.y)>.9?V(1,0,0):down,dir)
   axis.normalize()
  }
  frame.push({p,u:axis.clone(),v:V().crossVectors(dir,axis)})
  prev=dir
 }
 // A loose DC end moves along the socket axis. The moulding translates as
 // one piece, while only the last few centimetres of both jackets flex.
 const offsets=[],travel=[],fan=[]
 if(loose||branch){
  let distance=0
  for(let i=last;i>0;i--){
   if(loose)travel[i]=1-T.MathUtils.smoothstep(distance,.042,.17)
   if(branch)fan[i]=1-T.MathUtils.smoothstep(distance,.007,.048)
   distance+=knots[i].distanceTo(knots[i-1])
   if(distance>=.17)break
  }
 }
 if(branch){
  // Keep the two jacket centres on their own sockets as the lead bends.
  const end=frame[last],angle=Math.atan2(end.v.dot(branch.up),end.u.dot(branch.up))
  for(let i=last;i>=0;i--){
   const {p,u,v}=frame[i],dist=p.distanceTo(end.p)
   if(dist>(lay?.18:.062))break
   // A paired lead can enter a tight turn on edge. Roll the two jackets
   // together ahead of the bend, returning to the exact plug orientation.
   const roll=lay*min(1,dist/.016)*(1-T.MathUtils.smoothstep(dist,.031,.18))
   const a=angle*(1-T.MathUtils.smoothstep(dist,.012,.062))+roll,old=u.clone()
   u.multiplyScalar(cos(a)).addScaledVector(v,sin(a))
   v.multiplyScalar(cos(a)).addScaledVector(old,-sin(a))
  }
 }
 for(const sign of ac?[0]:[-1,1]){
  let length=0,lastCentre
  for(let j=0;j<frame.length;j++){
   const {p,u,v}=frame[j]
   // Match the twin outlets of equipment.js at the panel end.
   const spread=outlet&&p.distanceTo(knots[0])<.062 ? .0042+.0078*(1-T.MathUtils.smoothstep(p.distanceTo(knots[0]),.008,.062)):
    fan[j]?.0042+((branch.pitch??.0085)-.0042)*fan[j]:
    .0042+.0033*max(0,1-p.distanceTo(knots[0])/.052)
   const centre=sign?p.clone().addScaledVector(u,sign*spread):p
   if(Number.isFinite(limit)){
    if(lastCentre)length+=lastCentre.distanceTo(centre)
    if(length>limit)return
    lastCentre=centre
   }
   if(travel[j])offsets.push([xyz.length,xyz.length+27,travel[j]])
   ring(centre,u,v,ac?.0078:.00395,ac?12:9,sign===1?0x282e34:0x161b22,j!==0)
  }
 }
 function profile(origin,dir,rings){
  side.crossVectors(abs(dir.y)>.9?V(1,0,0):down,dir).normalize()
  up.crossVectors(dir,side)
  const p=V()
  for(const [j,[z,r,shade]] of rings.entries())ring(p.copy(origin).addScaledVector(dir,z),side,up,r,12,shade,j!==0)
 }
 const seal=0x171b20,grip=0x373e45,steel=0x919ba2
 function connector(p,q,diameter,colour){
  const dir=q.clone().sub(p),length=min(.036,dir.length())
  if(length<.006)return
  dir.normalize()
  // Shoulder, identification band, ridged gland and tapered strain relief.
  const shape=[[0,.94,seal],[.08,1.04,grip],[.29,1,seal],[.30,1.02,colour],[.44,1.02,colour],
   [.45,.94,seal],[.52,.94,seal],[.55,1.05,grip],[.64,1.05,grip],[.66,.94,seal],
   [.71,1.04,grip],[.79,1.04,grip],[.82,.81,seal],[.96,.73,grip],[1,.44,seal]]
  profile(p,dir,shape.map(([z,r,c])=>[z*length,r*diameter*.5,c]))
 }
 if(ac){
  connector(knots[0],knots[1],.035,colours[index])
  connector(knots[last],knots[last-1],.031,steel)
 }else{
  const start=xyz.length
  if(!branch)connector(knots[last],knots[last-1],.026,colours[index])
  if(loose&&!branch){
   const axis=knots[last-1].clone().sub(knots[last]).normalize()
   profile(knots[last],axis,[[-.012,0,steel],[-.012,.0038,steel],[-.005,.004,steel],[-.005,.007,seal],[0,.012,seal]])
   offsets.push([start,xyz.length,1])
  }
  if(cut)profile(knots[0],down,[[-.012,0,seal],[-.009,.014,grip],[.059,.014,seal],[.061,.021,steel],[.068,.021,seal]])
 }
 for(const {p,dir,base,bundle} of ties){
  if(bundle){
   // A shallow strap around two or three adjacent DC pairs.
   side.crossVectors(down,dir).normalize()
   up.crossVectors(dir,side)
   for(const [z,r] of [[-.016,.012],[-.012,.013],[.012,.013],[.016,.012]]){
    side.setLength((r+.010*(bundle-1))/r)
    ring(p.clone().addScaledVector(dir,z),side,up,r,16,abs(z)>.014?grip:steel,z>-.016)
   }
   continue
  }
  if(!base&&ac)continue
  const l=base?.011:.005,r=base?.012:.009
  profile(p,dir,[[-l,.006,seal],[-l*.84,r,grip],[l*.84,r,base?steel:grip],[l,.006,seal]])
  if(base){
   const d=base.length()
   profile(p,base.clone().normalize(),[[.009,.006,grip],[d-.008,.005,steel],[d-.005,.014,steel],[d+.001,.014,grip]])
  }
 }
 const geometry=new T.BufferGeometry()
 geometry.setAttribute('position',new T.Float32BufferAttribute(xyz,3))
 if(loose){
  const delta=new Float32Array(xyz.length)
  const direction=branch?.shift??knots[last-1].clone().sub(knots[last]).setLength(.067)
  for(const [a,b,weight] of offsets)for(let k=a;k<b;k+=3){
   delta[k]=direction.x*weight
   delta[k+1]=direction.y*weight
   delta[k+2]=direction.z*weight
  }
  geometry.morphTargetsRelative=true
  geometry.morphAttributes.position=[new T.BufferAttribute(delta,3)]
 }
 geometry.setAttribute('color',new T.Float32BufferAttribute(rgb,3))
 geometry.setIndex(faces);geometry.computeVertexNormals();geometry.userData.transient=true
 geometry.userData.sections=knots.length
 const mesh=new T.Mesh(geometry,jacket)
 if(loose)mesh.morphTargetInfluences[0]=1
 mesh.castShadow=mesh.receiveShadow=true
 return mesh
}

// Use CSS pixel widths even on high-DPI phones. The solid inner trace is
// depth-tested. Behind a railing or façade only the dashed trace remains.
const guides=new Map()
function inks(index,style){
 const key=index+style
 if(guides.has(key))return guides.get(key)
 const width=style==='focus'?2.4:style==='all'?1.85:1.45
 const ink=(linewidth,options)=>new LineMaterial({color:colours[index],linewidth,
  transparent:true,depthWrite:false,depthTest:false,toneMapped:false,...options})
 const border=ink(width+1.85,{color:0x101f2a,opacity:.88})
 const hidden=ink(width,{dashed:true,dashSize:.66,gapSize:.34,dashOffset:.33,opacity:.91})
 const visible=ink(width,{depthTest:true})
 // Bias only depth by 18 mm to clear the jacket and collar. Moving the
 // vertices towards the camera would shift the trace off oblique corners.
 visible.onBeforeCompile=shader=>{
  shader.vertexShader=shader.vertexShader.replace('gl_Position = clip;',
    'clip.z += projectionMatrix[3][2] * .018 / max(.01,clip.w-.018); gl_Position = clip;')
 }
 const set=[border,hidden,visible]
 guides.set(key,set);return set
}
function guide(parent,knots,index,style){
 const geometry=new LineGeometry().setPositions(knots.flatMap(p=>p.toArray()))
 geometry.userData.transient=true
 const [border,hidden,visible]=inks(index,style)
 const dash=new Line2(geometry,hidden).computeLineDistances()
 // Align each dashed span to its ends. The short fillets are always lit
 // so a break in the trace cannot erase the bend behind a handrail.
 const {instanceDistanceStart:a,instanceDistanceEnd:b}=geometry.attributes
 for(let j=0;j<a.count;j++){
  a.setX(j,0);b.setX(j,round(knots[j].distanceTo(knots[j+1])/.135))
 }
 const order=style==='focus'?12:9
 const edge=new Line2(geometry,border),core=new Line2(geometry,visible)
 edge.renderOrder=order;dash.renderOrder=order+1;core.renderOrder=order+2
 parent.add(edge,dash,core)
}

// One depth-tested hairline for the entire garden. At a distance the
// two jackets project to less than a pixel and otherwise break into dots.
const thinJacket=new T.LineBasicMaterial({color:0x17212b,transparent:true,opacity:.66,depthWrite:false})
function traceGeometry(positions){
 const geometry=new T.BufferGeometry()
 geometry.setAttribute('position',new T.Float32BufferAttribute(positions,3))
 geometry.userData.transient=true
 return geometry
}
export function groundTrace(parent,positions){
 if(!positions?.length)return
 const lines=new T.LineSegments(traceGeometry(positions),thinJacket)
 parent.add(lines)
 return lines
}
function traceFloor(ground,path,{knots,raised,turned}){
 if(!ground||!path.groundStart)return
 const y=path.groundStart.y
 for(let i=1;i<knots.length;i++){
  const a=knots[i-1],b=knots[i]
  if(raised?.has(a)||raised?.has(b)||turned?.has(a)||turned?.has(b)||abs(a.y-y)<.008&&abs(b.y-y)<.008)ground.push(a.x,a.y,a.z,b.x,b.y,b.z)
 }
}
// A surveyed ground tee ends at its outlet. Its opposing inlets sit
// 79 mm farther away from some modules. Drop those module tails on a
// diagonal rather than adding an unbilled right-angle detour. Keep the
// outlet and inlet tangents intact, including in the wiring view.
function teeDrop(points,path){
 if(!path.trunk||path.trunk.exit||!path.groundStart||points.length!==4||path.pins?.length)return points
 const [out,foot,shoulder,tip]=points,d=out.distanceTo(foot),run=foot.distanceTo(shoulder)
 if(d<.05||run<.12||Math.abs(foot.y-shoulder.y)>.001||
    d+run+shoulder.distanceTo(tip)<path.meters-.01)return points
 const tail=out.clone().lerp(foot,.016/d)
 const approach=foot.clone().sub(shoulder).normalize()
 const side=Math.sign(path.branch.slot-(path.branch.kind-1)/2)
 const pair=path.branch.kind===2
 if(side&&approach.dot(path.branch.axis)<(pair?-.93:-.94)&&run>.45&&run<1.4){
  // An almost head-on return otherwise folds back through its own
  // gland. The wider two-way moulding has room for a flatter turn
  // outside its 20 mm sleeves, leaving both jackets within the cut.
  const guard=shoulder.clone().addScaledVector(approach,pair?.020:.017)
   .addScaledVector(path.branch.spread,side*(pair?.024:.021))
  guard.y+=pair?.004:.020
  return [out,tail.lerp(out,.65),guard,shoulder.clone().lerp(tip,.52),tip]
 }
 const landing=foot.clone().lerp(shoulder,min(.90,.48/run))
 return [out,tail,landing,shoulder,tip]
}
// HiBattery 4020 AC manual §§4.1–4.2. The short AC lead goes from
// the HMS to the off-grid socket. The home run leaves the adjacent MS
// socket. Splice only the drawn tail, preserving surveyed pins and cuts.
function hiACLeads(pts,{grid,offGrid,right,hmsAxis,wall}){
 const [hms,arm,drop]=pts
 const jumper=[hms,hms.clone().addScaledVector(hmsAxis,.067),offGrid.clone().addScaledVector(right,.066),offGrid]
 // An uncovered wall has a short vertical drop from the old HMS arm.
 // The lower battery already clears this drop. Keep the wall attachment.
 const skip=wall&&pts.length>3&&near(arm.x,drop.x)&&near(arm.z,drop.z)
 const home=[grid,grid.clone().addScaledVector(right,.062),...pts.slice(skip?3:2)]
 return {jumper,home}
}
export function drawCable(parent,path,id,{plan,wx,style,cut=false,loose=false,solo=false,ground,overview}){
 if(!path?.available||path.pts.length<2)return
 const index=id==='ac'?4:path.mppt?path.mppt-1:(path.string??id)%4
 // In a cutaway the front railing and its modules are hidden. Terminate
 // their tails at the deck clamp too, without trimming the saved route.
 const deck=cut&&wx&&!style&&index!==4?path.pts.findIndex(p=>near(p.y,wx.deckY+.07)&&p.z>=1.785):0
 const branch=path.mc4?mc4End(path.pts,path.mc4,path.pins):path.branch&&branchEnd(path.pts,path.branch)
 const hiAC=path.hiAC&&hiACLeads(path.pts,path.hiAC)
 let points=hiAC?hiAC.home:path.rack?rackLead(path,branch,id==='ac'):branch?.line||path.pts
 if(path.exit)points=[points[0],points[0].clone().addScaledVector(path.exit,.023),...points.slice(1)]
 const span=spine(deck>0?points.slice(deck):plan.id==='garden'?teeDrop(points,path):points,plan.id,wx)
 if(span.knots.length<2)return
 traceFloor(ground,path,span)
 const yaw=T.MathUtils.degToRad(plan.layout?.[id]?.yaw||0)
 const cable=cableMesh(span,index,yaw,deck>0,loose,branch,Infinity,path.outlet)
 if(overview)overview.links.push({id,path,points,span,index,yaw,branch,cable,wx})
 parent.add(cable)
 if(branch&&(path.mc4||solo&&!path.trunk||path.branch.slot===0))cable.setBranchGap=branch.mount(parent,loose)
 if(style)guide(parent,span.knots,index,style)
 if(hiAC){
  const link=spine(hiAC.jumper,plan.id,wx)
  const lead=cableMesh(link,index,0,false)
  lead.name='HMS · HiBattery AC'
  parent.add(lead)
  // Whole-floor hairlines must follow both jackets, including the elbows.
  cable.hiACPaths=[link.knots,span.knots]
  if(style)guide(parent,link.knots,index,style)
 }
 if(path.trunk&&path.branch.slot===0){
  const down=drawCable(parent,path.trunk,id,{plan,wx,style,cut,loose,ground,overview})
  if(loose&&down)return down
 }
 return cable
}

// Account against the surveyed cable, including the moulded plug. Keep
// the same endpoints and replace only the mesh of each installed jacket.
export function commissionRuns(game,pose,links,frames){
 if(!links?.length||game.plan.id==='garden'||game.plan.count>4||links.some(l=>l.path.trunk))return
 const cache=new Map()
 const render=(l,s,limit)=>cableMesh(s,l.index,l.yaw,false,false,l.branch,limit,l.path.outlet)
 function fits(link,span){
  const limit=link.path.meters-(link.path.mc4?.035:0)-.001
  const mesh=render(link,span,limit)
  if(!mesh)return false
  cache.set(link,{mesh,span})
  return true
 }
 for(const [link,span] of separateRuns(game,pose,links,frames,fits)){
  const saved=cache.get(link)
  const mesh=saved?.span===span?saved.mesh:render(link,span)
  link.cable.geometry.dispose()
  link.cable.geometry=mesh.geometry
  link.span=span
 }
}

// In the distant garden handover only, lace neighbouring runs to the same
// cabinet. Work inside the bare strip between the steps and the first row.
// Each run must cross that strip exactly once on a straight, level span.
function floorLane(link,hosts,lo,hi){
 const {points,path,id}=link
 if(!path.groundStart||path.pins?.length||!Number.isInteger(hosts[id]))return
 const k=points.findIndex(p=>p.z<lo-.08),a=points[k-1],b=points[k]
 if(!a||!near(a.y,.066)||!near(b.y,.066)||
    points.slice(0,k).some(p=>p.z<=hi+.08)||points.slice(k).some(p=>p.z>=lo-.08))return
 const m=(b.x-a.x)/(b.z-a.z)
 if(abs(m)>1.25)return
 // A later bend can double back toward the open strip. Keep the entire
 // terminal run, including its rounded corner, outside the raised section.
 const end=points.slice(k).reduce((z,p)=>max(z,p.z),b.z)
 return {link,host:hosts[id],m,x:z=>a.x+(z-a.z)*m,end}
}

function drawnLength(link,span){
 let length=link.path.mc4?.035:0
 for(let i=1;i<span.knots.length;i++)length+=span.knots[i].distanceTo(span.knots[i-1])
 return length
}

// Keep XZ and the surveyed endpoints. Only add knots along the existing
// straight span. A 20 mm level clears two 9 mm jacket/clip envelopes.
function overpass(run,bumps){
 const {link}=run,{knots,ties}=link.span
 const stops=[]
 for(const {z,r,w} of bumps)for(const d of [-1,1])for(let n=0;n<=3;n++)stops.push(z+d*(r+w*n/3))
 stops.sort((a,b)=>a-b)
 const raised=new Set(),out=[],moved=new Map()
 function add(p){
  let y=p.y
  for(const {z,r,w,level} of bumps){
   const t=1-T.MathUtils.smoothstep(abs(p.z-z),r,r+w)
   y=max(y,p.y+(.066+.020*level-p.y)*t)
  }
  if(y>p.y){const q=p.clone().setY(y);raised.add(q);moved.set(p,q);p=q}
  out.push(p)
 }
 for(let i=0;i<knots.length;i++){
  const p=knots[i],q=knots[i+1]
  add(p)
  while(stops.length&&q&&q.z<=stops.at(-1)){
   const z=stops.pop()
   if(out.at(-1).z-z>.0001&&z-q.z>.0001)add(p.clone().lerp(q,(p.z-z)/(p.z-q.z)))
  }
 }
 const clips=ties.map(t=>{
  const p=moved.get(t.p)
  if(!p)return t
  const i=out.indexOf(p),dir=out[i+1].clone().sub(out[i-1]).normalize()
  return {...t,p,dir}
 })
 return {knots:out,raised,ties:clips}
}

// Automatic straight garden runs only. Pick the fewest busy leads first.
// A second crossing between two raised leads uses a third height. Leave
// indeterminate cases, broad shallow crossings and tight runs untouched.
function crossovers(links,hosts,frames){
 const front=min(...frames.flatMap(f=>[-.5,.5].flatMap(x=>[-.5,.5].map(y=>f.at(x*f.w,y*f.h).z))))
 const hi=min(3.5,front-.15)
 if(hi<1.6)return
 const runs=links.map(l=>floorLane(l,hosts,1.35,hi))
 if(!runs.every(Boolean))return
 const edges=[]
 for(let i=0;i<runs.length;i++)for(let j=0;j<i;j++){
  const a=runs[i],b=runs[j],dm=a.m-b.m
  if(abs(dm)<.001)continue
  const z=(b.x(0)-a.x(0))/dm
  if(z>max(1.02,a.end+.09,b.end+.09)&&z<hi)edges.push({a,b,z})
 }
 const active=new Map()
 while(edges.length){
  let best,count=0,slack=0
  for(const q of runs){
   const n=edges.filter(e=>e.a===q||e.b===q).length
   const spare=q.link.path.meters-drawnLength(q.link,q.link.span)
   if(n>count||n===count&&spare>slack){best=q;count=n;slack=spare}
  }
  const crossings=[]
  for(let i=edges.length-1;i>=0;i--){
   const {a,b,z}=edges[i]
   if(a!==best&&b!==best)continue
   crossings.push({other:a===best?b:a,z})
   edges.splice(i,1)
  }
  active.set(best,crossings)
  if(active.size>2)return
 }
 const result=new Map()
 for(const [run,crossings] of active){
  const bumps=[]
  for(const {other,z} of crossings){
   const level=active.has(other)?2:1
   const r=.023*Math.hypot(1,other.m)/abs(run.m-other.m)
   const w=.108/Math.hypot(1,run.m)
   const start=z-r-w,end=z+r+w
   if(r>.18||start<max(.93,run.end+.08)||end>hi||
      start<1.16&&min(abs(run.x(start)),abs(run.x(min(end,1.16))))<1.15)return
   bumps.push({z,r,w,level})
  }
  const span=overpass(run,bumps)
  // Leave 20 mm for the two jacket offsets through the moulded ends.
  if(!(drawnLength(run.link,span)<=run.link.path.meters-.020))return
  result.set(run.link,span)
 }
 return result
}

function atZ(knots,z){
 const i=knots.findIndex(p=>p.z<z),a=knots[i-1],b=knots[i]
 if(!a||!b)return
 return {i,p:a.clone().lerp(b,(a.z-z)/(a.z-b.z)),dir:b.clone().sub(a).normalize()}
}
function belowModules(links,hosts,frames,result){
 const runs=links.map(l=>floorLane(l,hosts,1.35,1.65))
 if(!runs.every(Boolean))return
 for(const a of runs){
  const span=result.get(a.link)
  if(!span?.raised)continue
  for(const b of runs){
   if(b===a||result.get(b.link)?.raised)continue
   const dm=a.m-b.m
   if(abs(dm)<.20)continue
   const z=(b.x(0)-a.x(0))/dm,r=.023*Math.hypot(1,b.m)/abs(dm),w=.108/Math.hypot(1,a.m)
   if(z-r-w<2.8||[...span.raised].some(p=>p.z>=z-r-w)||
      z+r+w>min(a.link.path.groundStart.z,b.link.path.groundStart.z)-.10)continue
   // mountingHoles() places both feet at |x|=.700. The 230 mm stones
   // in ballastFrame() stay outboard of .585. Keep the whole bend in
   // the central 600 x 520 mm below the unturned 20-degree module.
   if(!frames.some(f=>!f.yaw&&f.w>1.8&&f.h>1.04&&f.center?.y>.275&&
       abs(z-f.center.z)+r+w<.26&&abs(a.x(z)-f.center.x)+(r+w)*abs(a.m)<.30))continue
   const lift=overpass({link:{span}},[{z,r,w,level:1}])
   for(const v of span.raised)lift.raised.add(v)
   if(drawnLength(a.link,lift)<=a.link.path.meters-.02)result.set(a.link,lift)
   break
  }
 }
}

// Each pair including its bands occupies up to 9 mm on either side.
// Check the proposed tails as capsules once, before replacing any mesh.
function tailsClear(result,edge){
 const paths=[...result.values()].map(s=>edge?s.knots.filter(v=>v.z>edge-.45):s.knots.slice(s.knots.findIndex(v=>v.z<1.30)-1))
 const ray=new T.Ray(),point=V(),leg=new T.Line3(),gap=.019
 for(const [i,a] of paths.entries())for(let j=0;j<i;j++){
  const b=paths[j]
  for(let k=1;k<a.length;k++){
   ray.origin.copy(a[k-1])
   ray.direction.subVectors(a[k],a[k-1])
   const length=ray.direction.length()
   if(length<1e-6)continue
   ray.direction.divideScalar(length)
   for(let h=1;h<b.length;h++){
    if(b[h].z>a[k-1].z+gap||b[h-1].z<a[k].z-gap)continue
    if(ray.distanceSqToSegment(b[h-1],b[h],point)>=gap*gap)continue
    if(point.distanceToSquared(ray.origin)<=length*length||
       leg.set(b[h-1],b[h]).closestPointToPoint(a[k],true,point).distanceToSquared(a[k])<gap*gap)return false
   }
  }
 }
 return true
}

// Only the standard duplex with a covered front-wall row. Other doorway
// profiles and custom dimensions keep the surveyed approach. The steps
// in art.house() have half-width 1.0225, front edges at Z=1.1355/.8175/
// .4995 and tread tops at Y=.1165/.1765/.2365. Allow 16-21 mm vertically
// plus a short run-out for each fillet. The other bays turn in front of
// the .298 m front bar in equipment.storageRack() before rising.
function wallFan(g,links,hosts,spans,frames){
 const p=g.plan
 if(!spans?.size||g.loc!==0||p.houseType!=='duplex'||p.houseWidth||p.houseDepth||
   p.tilt!==20||frames.some(f=>f.yaw)||!links.every(l=>l.path.rack?.side&&l.path.rack.cover))return
 const result=new Map(spans)
 belowModules(links,hosts,frames,result)
 for(const host of new Set(hosts)){
  const entries=[]
  for(const link of links)if(hosts[link.id]===host){
   const span=result.get(link)||link.span
   const arm=link.points.at(-2),tip=link.points.at(-1),step=arm.x<1.02
   const rack=link.path.rack
   const bay=rack.bays[host]
   // rackLead() leaves a 19 mm straight grip, 66 mm outboard of the case.
   if(!bay||bay.hub||!near(rack.center.x+bay.x-bay.w/2-arm.x,.066)||
      !rack.vertical||link.path.branch||!link.path.mc4||
      !near(rack.right.x,1)||arm.z<.055||arm.z>.081||!near(arm.x+.019,tip.x)||
      arm.y<.30||arm.y>.5||step&&arm.x>.91||!step&&arm.x<1.3)return
   const around=step&&link.points.some(q=>q.z>1.15&&q.z<1.21&&near(q.y,.066))
   // Stop before the lacing splice at 1.35 - .08. Pick up the outer
   // lead below its overpass, the others at the planter's back edge.
   const start=atZ(span.knots,around?1.267:step?1.045:.845)
   if(!start||start.p.y>.067||step&&(around?start.p.x<.88||start.p.x>1.08:start.p.x<1.15||start.p.x>1.48)||
      !step&&(start.p.x<1.17||abs(start.p.x-arm.x)>.95)||
      span.raised&&[...span.raised].some(v=>v.z<start.p.z+.015))return
   entries.push({link,span,arm,tip,step,around,start})
  }
  entries.sort((a,b)=>a.start.p.x-b.start.p.x)
  for(const [j,{link,span,arm,tip,step,around,start}] of entries.entries()){
   const x=arm.x+(step?j+1-entries.length:j-(entries.length-1)/2)*.034
   if(entries.length>4||step&&x<.77)return
   const route=[start.p]
   if(step){
    if(around)route.push(V(x+.10,.137,1.157),V(x,.138,.96))
    else route.push(V(1.075,.136,.97),V(x,.138,.895))
    route.push(V(x,.193,.843),V(x,.193,.607),V(x,.257,.525),V(x,.257,.332))
   }else route.push(V(x,.074,.353))
   route.push(V(arm.x,arm.y-.044,.099),arm,tip)
   const tail=spine(route,'garden',link.wx)
   tail.turned=new Set(tail.knots.filter(v=>v.z>=.32))
   tail.knots=[...span.knots.slice(0,start.i),...tail.knots]
   tail.ties=span.ties.map(t=>t.p.z>=start.p.z?t:{...t,...atZ(tail.knots,t.p.z)})
   if(span.raised)tail.raised=span.raised
   if(!(drawnLength(link,tail)<=link.path.meters-.020))return
   result.set(link,tail)
  }
 }
 if(tailsClear(result))return clearFrames(result,frames,links,hosts)||result
}

// Complete 20° Joly rows only. Coordinates relative to the tilt centre
// follow mountingHoles() and KSENG 55102 ballastFrame() in mounts.js.
// The stones occupy ±115 mm, Z -378…393 mm, top Y=.132 m including
// the patio. The feet extend ±49 mm at Z ±.392…535 m. Reserve a
// 12 mm envelope around each pair (9 mm bands plus clearance).
function clearFrames(result,frames,links,hosts){
 if(frames.some(f=>f.a?.id!=='joly'||!near(f.w,1.96)||!near(f.h,1.134)||!near(f.center?.y,.30202)))return
 // Stop under the leading panel, before the distant lace splice.
 const edge=min(...frames.map(f=>f.center.z))-.56
 if(edge<1.6)return
 const output=new Map(result),blocks=[]
 for(const f of frames)for(const d of [-.7,.7]){
  const x=f.center.x+d,z=f.center.z
  blocks.push(new T.Box3(V(x-.127,0,z-.405),V(x+.127,.144,z+.405)))
  for(const s of [-1,1])blocks.push(new T.Box3(V(x-.062,0,z+s*.47-.078),V(x+.062,.5,z+s*.47+.078)))
 }
 for(const link of links){
  const lane=floorLane(link,hosts,1.35,1.65),span=result.get(link)
  if(!lane||!span)return
  const {m,x}=lane
  // Only steer right-going runs. All others must also clear every box.
  if(m>=0)continue
  const stop=max(edge,...[...span.raised||[]].map(v=>v.z+.038))
  const top=link.path.groundStart.z-.075
  const stops=[],bumps=[]
  for(const f of frames)for(const sign of [-1,1]){
   const ox=f.center.x+sign*.700,oz=f.center.z
   if(oz+.50<stop||oz-.5>top||x(oz-.55)<ox-.185||x(oz+.55)>ox+.185)continue
   const d=(ox-x(oz))/m
   // If the straight line crosses near the middle of the foot,
   // rise to rest just over the ballast. Otherwise go around the end.
   const over=d>=-.48&&d<=.36
   if(over)bumps.push(oz)
   for(const e of [-1,1]){
    for(const [dz,r] of [[.552,.067],[.407,.137],[.37,.132],[.32,.132]]){
     const z=oz+e*dz
     if(z>=top||z<=stop)continue
     const side=over?-e:d<0?-1:1
     stops.push({z,side,q:ox+side*r})
    }
   }
  }
  if(!stops.length||top<=stop)continue
  // Intersect left and right limits at each station. Relax the
  // free sections toward the straight line between their neighbours.
  const side=[{z:top,x:x(top)}]
  for(const s of stops.sort((a,b)=>b.z-a.z)){
   if(side.at(-1).z!==s.z)side.push({z:s.z,x:x(s.z),lo:-Infinity,hi:Infinity})
   const q=side.at(-1)
   if(s.side>0)q.lo=max(q.lo,s.q);else q.hi=min(q.hi,s.q)
  }
  side.push({z:stop,x:x(stop)})
  for(let n=0;n<12;n++)for(let i=1;i<side.length-1;i++){
   const a=side[i-1],s=side[i],b=side[i+1]
   const goal=a.x+(b.x-a.x)*(a.z-s.z)/(a.z-b.z)
   if(s.lo>s.hi)return
   s.x=max(s.lo,min(s.hi,goal))
  }
  const out=[]
  const zs=new Set([...span.knots.map(v=>v.z),...side.map(s=>s.z)])
  for(const z of [...zs].sort((a,b)=>b-a)){
   if(z<=stop||z>=top)continue
   const i=side.findIndex(s=>s.z<z),a=side[i-1],b=side[i]
   const y=max(.066,...bumps.map(t=>.146-.080*T.MathUtils.smoothstep(abs(z-t),.316,.562)))
   const q=V(a.x+(b.x-a.x)*(a.z-z)/(a.z-b.z),y,z)
   const a0=out.at(-2),b0=out.at(-1)
   if(a0&&b0&&new T.Line3(a0,q).closestPointToPoint(b0,true,V()).distanceTo(b0)<.0008)out.pop()
   out.push(q)
  }
  const start=atZ(span.knots,top),end=atZ(span.knots,stop)
  if(!start||!end||start.p.y>.067||end.p.y>.067)return
  const turned=new Set([...span.turned,...out])
  const knots=[...span.knots.filter(v=>v.z>top),start.p,...out,end.p,...span.knots.filter(v=>v.z<stop)]
  const ties=span.ties.map(t=>t.p.z>top||t.p.z<stop?t:{...t,...atZ(knots,t.p.z)})
  const changed={...span,knots,ties,turned}
  if(!(drawnLength(link,changed)<=link.path.meters-.035))return
  output.set(link,changed)
 }
 const ray=new T.Ray(),hit=V()
 for(const {knots} of output.values())for(let i=1;i<knots.length;i++){
  const a=knots[i-1],b=knots[i]
  if(a.z<edge-.02)break
  // The underside is Y=.30202 - .015/cos(20°) - Z*tan(20°).
  // Bound both ends of each segment in the enlarged footprint.
  for(const f of frames){
   const z=f.center.z
   if(a.z<z-.548||b.z>z+.548)continue
   const high=min(a.z,z+.548),low=max(b.z,z-.548)
   for(const v of [high,low]){
    const y=a.z===b.z?max(a.y,b.y):a.y+(b.y-a.y)*(a.z-v)/(a.z-b.z)
    if(y>.273-.364*(v-z))return
   }
  }
  ray.origin.copy(a)
  ray.direction.subVectors(b,a).normalize()
  for(const box of blocks){
   if(a.z<box.min.z||b.z>box.max.z||a.x<box.min.x&&b.x<box.min.x||a.x>box.max.x&&b.x>box.max.x)continue
   if(box.containsPoint(a)||ray.intersectBox(box,hit)&&hit.distanceToSquared(a)<=a.distanceToSquared(b))return
  }
 }
 if(tailsClear(output,edge))return output
}

// Clip against the existing rounded run, leaving every original knot,
// small sag and clip outside the free section in place.
function joinSpan(link,lo,hi,inside){
 const {knots,ties}=link.span
 function cut(z){
  const i=knots.findIndex(p=>p.z<=z),a=knots[i-1],b=knots[i]
  return {i,p:a.clone().lerp(b,(z-a.z)/(b.z-a.z))}
 }
 const start=cut(hi+.08),end=cut(lo-.08)
 const span=spine([start.p,...inside,end.p],'garden',link.wx)
 span.turned=link.span.turned
 span.knots=[...knots.slice(0,start.i),...span.knots,...knots.slice(end.i)]
 span.ties.push(...ties.filter(t=>t.p.z>start.p.z||t.p.z<end.p.z))
 return span
}

function lace(lanes,lo,hi){
 const first=lanes[0],last=lanes.at(-1),n=lanes.length
 // Ease the steeper outside lead in over more distance. Keeps the
 // tightest (shallowest) run from borrowing any unpurchased cable.
 const weight=n===2?.5:abs(first.m)>abs(last.m)?.63:.37
 const centre=z=>first.x(z)*(1-weight)+last.x(z)*weight
 const slope=(centre(hi)-centre(lo))/(hi-lo),dir=V(-slope,0,-1).normalize()
 const enter=hi-min(.62,max(.27,(last.x(hi)-first.x(hi))*.65))
 const leave=lo+.20
 if(enter-leave<.30)return
 const lanesOut=[]
 for(const [j,{link,x}] of lanes.entries()){
  const offset=(j-(n-1)/2)*.020*Math.hypot(1,slope)
  const span=joinSpan(link,lo,hi,[V(x(hi),.066,hi),V(centre(enter)+offset,.066,enter),
   V(centre(leave)+offset,.066,leave),V(x(lo),.066,lo)])
  if(!(drawnLength(link,span)<=link.path.meters-.001))return
  if(!j)for(const z of [enter-.11,leave+.11])span.ties.push({bundle:n,p:V(centre(z),.066,z),dir})
  lanesOut.push([link,span])
 }
 return lanesOut
}

function gather(links,hosts,frontZ){
 const lo=1.35,hi=min(3.5,frontZ-.15),result=new Map()
 if(hi-lo<.8)return result
 const runs=links.map(link=>floorLane(link,hosts,lo,hi))
 if(!runs.every(Boolean))return result
 runs.sort((a,b)=>a.x(hi)-b.x(hi))
 // A foreign crossing can shorten the clear strip, never move the
 // crossing. If it cannot be isolated, retain the original wires.
 for(let i=0;i<runs.length;i++)for(const n of [3,2]){
  const set=runs.slice(i,i+n),a=set[0],b=set.at(-1)
  if(set.length<n||set.some(q=>q.link.span.raised||q.host!==a.host||a.m*q.m<0||abs(q.m-a.m)>.75))continue
  if(b.x(hi)-a.x(hi)>.61*(n-1))continue
  for(let z=lo;z<hi-.75;z+=.15){
   if(set.some((q,j)=>j&&min(q.x(z)-set[j-1].x(z),q.x(hi)-set[j-1].x(hi))<.035))continue
   if(runs.some((q,j)=>j<i?min(a.x(z)-q.x(z),a.x(hi)-q.x(hi))<.06:
      j>=i+n&&min(q.x(z)-b.x(z),q.x(hi)-b.x(hi))<.06))continue
   const spans=lace(set,z,hi)
   if(spans)for(const [link,span] of spans)result.set(link,span)
   break
  }
  if(result.has(a.link)){i+=n-1;break}
 }
 return result
}

// Preserve the original geometry for zoom, close-up inspection and return
// to operation. Only replace geometry on existing meshes, including the
// shared anti-alias trace. No scene nodes or draw calls are added.
export function gardenOverview(g,pose,installed=false){
 const p=g.plan,hosts=pose.rig?.hosts
 if(p.id!=='garden'||p.layout.some(s=>s.site&&s.site!=='garden'))return
 const lace=hosts&&p.count>=8&&!p.career&&!g.demo&&!p.scenery?.length&&pose.f.id==='wall'&&
    !g.tracks?.some(v=>v!=null)&&!g.bends?.some(a=>a?.length)&&g.acTrack==null&&!g.acBends?.length
 if(!installed&&!lace)return
 const links=[],changes=[]
 let far=false
 function swap(node,geometry){
  changes.push({node,original:node.geometry})
  node.geometry=geometry
 }
 function restore(){
  for(const {node,original} of changes){
   node.geometry.dispose()
   node.geometry=original
  }
  changes.length=0
  far=false
 }
 return {links,restore,commission(trace,frames,appliance,ac){
  this.trace=trace
  const trunks=new Set(links.map(l=>l.path.trunk).filter(Boolean))
  if(!trace||links.length!==p.count+trunks.size||frames.length!==p.count)return
  const original=lace&&!trunks.size?crossovers(links,hosts,frames):null
  const wall=original&&wallFan(g,links,hosts,original,frames)
  const checked=new Map()
  function fits(l,span){
   // Judge the longer of the two transported insulation centre-lines,
   // reserving the original MC4 and 1 mm for rounding at both ends.
   const limit=l.path.meters-(l.path.mc4?.035:0)-.001
   const mesh=cableMesh(span,l.index,l.yaw,false,false,l.branch,limit,l.path.outlet)
   if(!mesh)return false
   checked.set(l,{span,geometry:mesh.geometry})
   return true
  }
  // Only free-standing equipment reaches the garden-side route. An
  // indoor or wall-mounted assembly stays behind the paved strip.
  const stand=pose.f.id==='ground'?appliance:null
  const spans=avoidGardenFeet(g,links,frames,wall||original,stand,ac,fits)
  if(!spans?.size)return
  if(ac&&spans.has(ac)){
   ac.span=spans.get(ac)
   ac.cable.geometry.dispose()
   ac.cable.geometry=checked.get(ac).geometry
  }
  const floor=[]
  for(const link of links){
   const span=spans.get(link)
   if(span){
    link.span=span
    link.cable.geometry.dispose()
    const saved=checked.get(link)
    link.cable.geometry=saved?.span===span?saved.geometry:cableMesh(span,link.index,link.yaw,false,false,link.branch,Infinity,link.path.outlet).geometry
   }
   traceFloor(floor,link.path,link.span)
  }
  trace.geometry.dispose()
  trace.geometry=traceGeometry(floor)
 },update(camera,height,frontZ){
  // Stop when the individual twin jacket is resolvable in the view.
  const pixels=.016*height/(2*Math.tan(camera.fov*PI/360)*max(.01,camera.position.y))
  if(pixels>(far?2.65:2.45)){if(far)restore();return}
  if(!lace||far||!this.trace||links.length!==p.count||links.some(l=>l.span.rerouted))return
  far=true
  const lanes=gather(links,hosts,frontZ)
  if(!lanes.size)return
  const floor=[]
  for(const link of links){
   const span=lanes.get(link)
   if(span)swap(link.cable,cableMesh(span,link.index,link.yaw,false,false,link.branch,Infinity,link.path.outlet).geometry)
   traceFloor(floor,link.path,span||link.span)
  }
  swap(this.trace,traceGeometry(floor))
  return lanes
 }}
}
