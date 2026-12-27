import * as T from 'three'
import {V,Y,rad,group,box,soft,clean,pack,scenery,iron,alu,dark,rubber,rod,ball} from './art.js'
import {cradle} from './equipment.js'
import {shelterSize} from './device-shelter.js'
import {buildInstalled} from './retrofit-hardware.js'
import {installedDevice,installedPose,terminalPose,liveLayout} from './retrofit-layout.js'
import {device} from './rules.js'
import {footprint} from './layout.js'
import {houseView} from './house-camera.js'
import {makeHouseInterior} from './house-interior.js'
import {uv,rayHit,atGround,onRoof,pointOn,deviceAnchor,defaultAnchor,fixedAnchor,normalizeDevice,machinePose,surfaces,isWall,canTurn,equipmentFootprint,indoors,interiorPlan} from './surfaces.js'
import {props,sceneryFaces,objectAnchor,dimensions,verticalScale,objectIssue,placementIssue,findPlacement,isFixture,fixtureProfile} from './parcel.js'
const {abs,min,max}=Math,clamp=T.MathUtils.clamp
const tint=(color,opacity=1,overlay=false)=>new T.MeshBasicMaterial({color,toneMapped:false,
 transparent:opacity<1||overlay,opacity,depthTest:!overlay,depthWrite:false,side:T.DoubleSide})
const ink=tint(0xffc15a,1,true),error=tint(0xff7357,1,true)
const edge=tint(0xa6eae1,.81),line=tint(0xdefff9,.26)
const ringMat=tint(0xffffff,.8,true)
// A two-dimensional planning overlay, never a shadow caster.
const reserved=tint(0xf8564a,.39),border=tint(0xff9880,.94)
function exclusion(parent){
 const o=group(parent)
 stroke(o,0,0,1,1,.002,reserved)
 for(const sign of [-1,1]){
  stroke(o,.493*sign,0,.014,1,.003,border)
  stroke(o,0,.493*sign,1,.014,.003,border)
  stroke(o,0,0,1.39,.012,.003,border).rotation.z=sign*Math.PI/4
 }
 return o
}
function stroke(g,x,y,w,h,t,m){
 const obj=box(g,x,y,0,w,h,t,m)
 obj.castShadow=obj.receiveShadow=false;obj.renderOrder=m===ink||m===error?18:14
 return obj
}
function corners(parent,w,h,t,mat,fill=.18){
 const list=[]
 const a=min(w,h)*fill
 for(const x of [-1,1])for(const y of [-1,1]){
  list.push(stroke(parent,x*(w-a)/2,y*h/2,a+t,t,t,mat),
            stroke(parent,x*w/2,y*(h-a)/2,t,a,t,mat))
 }
 return list
}
function planeMarks(root,f,full=false){
 const width=f.width,height=f.height,t=clamp(width/860,.006,.034)
 const m=group(root,...pointOn(f,0,0,onRoof(f.id)&&f.tilt?.079:f.id==='ground'?.063:.019).toArray())
 m.quaternion.copy(f.q)
 corners(m,width,height,t*1.65,edge,.077)
 if(full){
  const step=width>=100?5:width>20?2:width>6?1:.5
  for(let i=0;i<width*.5;i+=step)for(const d of (i?[-1,1]:[1]))stroke(m,i*d,0,t*.66,height,t,line)
  for(let i=0;i<height*.5;i+=step)for(const d of (i?[-1,1]:[1]))stroke(m,0,i*d,width,t*.66,t,line)
  for(const s of [-1,1]){
   stroke(m,width*.5*s,0,t,height,t,edge)
   stroke(m,0,height*.5*s,width,t,t,edge)
  }
 }
 pack(m,false)
 return m
}
function mark(parent,f,c,w,h,scaleHint=1,measured=false){
 const g=group(parent),len=clamp(min(w,h)*.039*scaleHint,.012,.09)
 const strokes=corners(g,w,h,len,ink,.24)
 const fixture=isFixture(c)
 let ruler,cap,x=1,y=1
 if(measured){
  cap=group(g)
  ruler=stroke(g,w/2,-h/2,len*.52,len*.52,1,ink)
  strokes.push(ruler,...corners(cap,w,h,len*.7,ink,.12))
 }
 const update=(next,invalid)=>{
  g.position.copy(next).addScaledVector(f.normal,f.tilt?.13:.052)
  g.quaternion.copy(f.q)
  if(canTurn(f)&&next.yaw)g.rotateZ(rad(next.yaw))
  if(fixture){
   const size=dimensions(next)
   x=(size.w+.2)/w;y=(size.h+.2)/h
  }else if(measured){
   const size=dimensions(next)
   x=size.w/w;y=size.h/h
   cap.position.z=ruler.scale.z=size.t
   ruler.position.z=size.t/2
  }
  for(const m of strokes)m.material=invalid?error:ink
 }
 // Keep the grab brackets legible on a phone. This changes only the
 // overlay, never the device envelope or the hit plane.
 update.fit=(camera,canvas)=>{
  if(measured){g.scale.set(x,y,1);return}
  const pixel=2*Math.tan(rad(camera.fov*.5))*camera.position.distanceTo(g.position)/max(canvas.clientHeight,1)
  const k=clamp((canvas.clientWidth<700?34:27)*pixel/min(w*x,h*y),1,15)
  g.scale.set(k*x,k*y,k)
 }
 return update
}
function rayAt(screenX,screenY,camera,canvas){
 const rect=canvas.getBoundingClientRect(),ray=new T.Raycaster()
 ray.setFromCamera(new T.Vector2((screenX-rect.x)*2/rect.width-1,1-(screenY-rect.y)*2/rect.height),camera)
 return ray
}
function drilledCover(canopy,{width,front,back,peak,eave,inlet,entries},slope){
 const mid=(front+back)/2
 const a=width/2,b=(front-back-.001)/(2*Math.cos(slope))
 const outline=new T.Shape()
 outline.moveTo(-a,-b).lineTo(-a,b).lineTo(a,b).lineTo(a,-b).closePath()
 const holes=inlet?[inlet,...entries]:entries
 for(const {x,z,r} of holes){
  const hole=new T.Path()
  hole.absarc(x,(z-mid)/Math.cos(slope),r,0,Math.PI*2,false)
  outline.holes.push(hole)
 }
 const sheet=new T.ExtrudeGeometry(outline,{depth:.007,bevelEnabled:false,curveSegments:12})
 sheet.translate(0,0,-.0035).rotateX(Math.PI/2+slope)
 const panel=new T.Mesh(sheet,iron)
 panel.position.set(0,(peak+eave)/2,mid)
 panel.geometry.userData.transient=true
 for(const mesh of [panel,...holes.map(hole=>cableSeal(hole,back,peak,slope))]){
  mesh.castShadow=mesh.receiveShadow=true
  canopy.add(mesh)
 }
}
// Share the two seal profiles. pack(canopy) can instance the DC set.
const seals=new Map()
function cableSeal({x,z,r,i},back,peak,slope){
 // Two rubber flanges grip the sheet. Leave a real bore for the AC jacket.
 if(!seals.has(r)){
  const profile=[[r-.005,-.009],[r+.003,-.009],[r+.005,-.007],[r+.005,-.0035],
   [r,-.0035],[r,.0035],[r+.005,.0035],[r+.005,.007],[r+.003,.009],[r-.005,.009],[r-.005,-.009]]
  seals.set(r,new T.LatheGeometry(profile.map(p=>new T.Vector2(...p)),24))
 }
 const seal=new T.Mesh(seals.get(r),rubber)
 seal.name=i==null?'Kabeldurchführung':'PV · Durchführung '+(i+1)
 seal.position.set(x,peak-(z-back)*Math.tan(slope),z)
 seal.rotation.x=slope
 return seal
}
function shelter(parent,m){
 const canopy=group(parent)
 canopy.name='Wetterschutz'
 const size=shelterSize(m),{back,front,eave,peak,width}=size
 const depth=front-back,slope=Math.atan2(peak-eave,depth)
 // Folded sheet with a shallow drip edge and a continuous wall flashing.
 if(size.inlet||size.entries.length)drilledCover(canopy,size,slope)
 else box(canopy,0,(peak+eave)/2,(front+back)/2,width,.007,(depth-.001)/Math.cos(slope),iron).rotation.x=slope
 box(canopy,0,eave-.008,front,width,.019,.005,dark)
 box(canopy,0,peak-.013,back+.005,width,.042,.01,dark)
 for(const sign of [-1,1]){
  const x=sign*(width/2-.034),z=back+.009
  const low=m.vertical?m.size.height/2+.012:-m.size.height/2-m.base
  box(canopy,x,(peak+low)/2,z,.028,peak-low,.018,dark)
  box(canopy,x,(peak+eave)/2-.009,(front+back)/2,.022,.012,depth-.008,iron).rotation.x=slope
  rod(canopy,V(x,peak-.091,z+.006),V(x,eave-.009,front-.022),.007,alu)
  if(m.vertical){
   for(const y of [peak-.032,low+.013])rod(canopy,V(x,y,back+.016),V(x,y,back+.023),.007,alu)
  }else box(canopy,x,low+.004,z,.064,.008,.062,iron)
 }
 pack(canopy)
}
export function equipmentInstance(parent,m,d,roof=false,support=null){
 // During a swap the appliance moves independently from its fixed shelter.
 const appliance=group(parent),root=support??appliance
 buildInstalled(appliance,d)
 cradle(root,m)
 if(roof)shelter(root,m)
 root.quaternion.copy(m.q);root.position.copy(m.center)
 if(support){appliance.quaternion.copy(m.q);appliance.position.copy(m.center)}
 return appliance
}
// Draw a non-interactive copy of the selected storey. The apartment is
// floor2 in the building but level 0 in the owner's plan.
export function equipmentStorey(parent,plan,face,operation){
 const design=interiorPlan(plan)
 const p=plan.houseDesign?plan:{...plan,houseDesign:design}
 const level=face.level
 const state={level,editor:'preview',minute:operation?.minute??720,
  active:operation?.active??design.active,home:operation?.home??design.home}
 return makeHouseInterior(parent,p,level,null,state)
}
// A close-up of the terminals can sit behind a partition or an appliance.
// Hide only the obstruction between the current camera and the work point.
export function indoorSightline(room){
 const ray=new T.Raycaster(),hidden=new Set(),hits=[],direction=V()
 room.updateMatrixWorld(true)
 return (eye,aim)=>{
  for(const node of hidden)node.visible=true
  hidden.clear()
  direction.copy(aim).sub(eye)
  ray.far=direction.length()-.025
  if(ray.far<=0)return
  ray.set(eye,direction.normalize())
  hits.length=0
  ray.intersectObject(room,true,hits)
  for(const hit of hits){
   let node=hit.object
   if(node.name.startsWith('Boden · '))continue
   for(let p=node.parent;p&&p!==room;p=p.parent){
    if(p.userData.furnishing){node=p;break}
   }
   if(node.visible){node.visible=false;hidden.add(node)}
  }
 }
}
export function makeAtelier({scene,camera,canvas,kit,setCam,invalidate,onMeasure}){
 const plot=group(scene),builtProps=[]
 let g,p,r,free,faces,grounds,markFocus,deviceGhost,d,activeFace,viewKind=''
 let section=null,closeFocus=false,resolvedPins=[],guides=[]
 let circuitData=null,deviceLayer=null,deviceFace=null,hoverSite=null
 const state=()=>p.scenery||[]
 function prepare(state,rail,mode,ports){
  g=state;p=g.phase==='deviceXY'&&g.swapLocation?liveLayout(g):g.plan;r=rail;free=mode;d=installedDevice(g,device(g.dev))
  faces=surfaces(p,r.wx);grounds=sceneryFaces(p,faces)
  section=null;closeFocus=false;resolvedPins=[];guides=[];markFocus=null;deviceGhost=null;activeFace=null;viewKind=''
  plot.visible=true
  deviceLayer=deviceFace=hoverSite=null
  syncProps()
  if(g.phase==='deviceXY'&&d)g.custom=normalizeDevice(p,faces,g.custom,d)
  circuitData=d&&g.loc!=null?getPose():null
 }
 function getPose(c=null){
  if(!c)return installedPose(g,faces,d).pose
  return terminalPose(machinePose(faces[c.face],c,d),d)
 }
 function syncProps(){
  const arr=free?state():[]
  while(builtProps.length>arr.length){
   const {node}=builtProps.pop();clean(node);node.removeFromParent()
  }
  arr.forEach((c,i)=>{
   const f=grounds[c.face],fixture=isFixture(c)?fixtureProfile(c,rad(f.tilt)):null
   const key=c.kind+'/'+c.variant+'/'+f.tilt+(fixture?'/'+fixture.x+'/'+fixture.z:'')
   let item=builtProps[i]
   if(!item||item.key!==key){
    if(item){clean(item.node);item.node.removeFromParent()}
    const node=c.kind==='zone'?exclusion(plot):scenery(plot,c.kind,{variant:c.variant,tilt:f.tilt,fixture})
    item=builtProps[i]={node,key}
   }
   const a=item.node
   if(c.kind==='zone'){
    a.visible=['layout','scenery','plan','deviceXY','place'].includes(g.phase)||g.retrofitScreen==='plan'
    a.position.copy(c).addScaledVector(f.normal,f.tilt?.103:f.id==='ground'?.082:.057)
    a.quaternion.copy(f.q)
    a.scale.set(c.w,c.d,1)
    a.updateMatrixWorld(true)
    item.collider=null
    return
   }
   a.visible=true;a.position.copy(c);a.rotation.y=rad(c.yaw||0)
   a.scale.set(c.scale,verticalScale(c),c.scale)
   a.userData.resizeCrown?.(c.scale)
   a.updateMatrixWorld(true)
   const {u,v,t}=dimensions(c)
   const house=c.kind==='house',tree=c.kind==='tree'||c.kind==='pine'
   if(house||tree){
    const rx=u*(house?.495:.425),rz=v*(house?.495:.425)
    item.collider=new T.Box3(V(c.x-rx,c.y+(tree?t*.275:0),c.z-rz),V(c.x+rx,c.y+t*(house?.91:.94),c.z+rz))
   }else item.collider=null
  })
 }
 // Clear foreground objects only when they occlude the work. They remain
 // part of placement, routing and the energy simulation at all times.
 const sightLine=new T.Ray(),hitPosition=V(),vector=V()
 function visibility(aim,extras=[],inspection=false,concealed=null){
  markFocus?.fit(camera,canvas)
  if(!builtProps.length||!free)return
  const working=g.phase==='operation'?inspection:!['summary','scenery','day','report','phone','photo','park'].includes(g.phase)
  const subjects=[aim,...guides,...extras]
  if(viewKind==='deviceXY'&&g.custom)subjects.push(hoverSite||g.custom)
  let changed=false
  for(const [i,{node,collider}] of builtProps.entries()){
   if(!collider)continue
   const occluded=concealed?.has(node)||working&&subjects.some(pt=>{
    vector.copy(pt).sub(camera.position)
    const length=vector.length()
    if(length<.01)return false
    sightLine.set(camera.position,vector.divideScalar(length))
    if(collider.containsPoint(camera.position))return true
    if(!sightLine.intersectBox(collider,hitPosition))return false
    return hitPosition.distanceTo(camera.position)<length-.18
   })
   if(node.visible===occluded){node.visible=!occluded;changed=true}
  }
  if(changed)invalidate()
 }
 function bounds(){
  const vw=canvas.clientWidth,vh=canvas.clientHeight,land=vh<=590&&vw/vh>=1.2
  const portrait=vw<690&&!land
  let left=portrait?8:land?(vw<690?min(295,vw*.45):320)+22:vw<=1150?clamp(vw*.046,22,94)+329:clamp(vw*.046,22,94)+clamp(vw*.28,330,408)+14
  const right=portrait?vw-8:vw-14
  const top=portrait?min(106,vh*.19):min(111,vh*.235)
  const bottom=portrait?vh*.52-8:vh-(land?46:69)
  const focal=vh/(2*Math.tan(rad(camera.fov*.5)))
  return {x:(left+right)/(2*vw)-.5,y:.5-(top+bottom)/(2*vh),focal,w:max(right-left,110),h:max(76,bottom-top)}
 }
 function frameCamera(aim,direction,w,h,depth=0,limit=0){
  const a=bounds(),reach=max(w/a.w,h/a.h)*a.focal+depth
  const cam=aim.clone().addScaledVector(direction.clone().normalize(),limit?min(limit,reach):reach)
  setCam(cam,aim,a.x,a.y)
 }
 function faceCamera(f,centre=null,focus=false,route=false){
  const aim=centre||f.origin,dir=f.normal.clone()
  if(isWall(f)){
   dir.addScaledVector(f.right,.064).addScaledVector(Y,.088)
  }else if(f.tilt){
   dir.addScaledVector(f.right,.11).addScaledVector(f.up,-.26)
  }else{
   dir.addScaledVector(f.up,-(route?.12:.49)).addScaledVector(f.right,.049)
  }
  const width=focus?1.52:f.width*1.08,height=focus?1.17:f.height*1.05
  if(f.id==='railIn')dir.set(.035,.21,-1)
  if(f.id==='balcony')dir.set(.026,1,.39)
  if(indoors(f.id)){
   section=f.id
   plot.visible=false
   // Fit the whole floor between the controls, including the rear wall.
   // Steep viewing angle keeps the wall tops clear of small floor devices.
   if(!focus){
    const b=bounds(),dx=b.w/(2*canvas.clientWidth),dy=b.h/(2*canvas.clientHeight)
    const x=.5+b.x,y=.5-b.y,center=aim.clone().add(V(0,.72,0))
    const floor={center,eye:center.clone().add(V(0,1,.26)),span:f.width+.4,run:f.height+.4}
    const shot=houseView(r.wx,floor,[x-dx,y-dy,x+dx,y+dy],camera)
    return setCam(shot.eye,shot.center,shot.x,shot.y)
   }
   dir.set(0,1,.43)
  }
  if(f.id==='wall'&&p.id==='balcony')dir.set(.025,.056,1)
  section=f.id
  frameCamera(aim,dir,width,height,focus?.29:min(height*.17,1.2))
 }
 function lotCamera(c,reverse=false){
  const behind=c&&p.id!=='park'&&c.z< -r.wx.extent
  const side=c?.x<0||reverse?-1:1
  const dir=V(.53*side,.93,behind?-1:1).normalize()
  const right=Y.clone().cross(dir).normalize(),up=dir.clone().cross(right)
  const points=[]
  function include(x,y,z,w,h,d){
   for(const a of [-1,1])for(const b of [0,1])for(const k of [-1,1])
    points.push(V(x+a*w/2,y+b*h,z+k*d/2))
  }
  if(r.wx)include(0,0,-r.wx.extent/2,r.wx.bw,r.wx.peak,r.wx.extent)
  include(0,0,3.8,max(7,p.width),2,8.5)
  for(const item of state()){
   if(item.kind==='house'&&item!==c&&max(abs(item.x),abs(item.z))>32)continue
   const {u,v,t}=dimensions(item)
   include(item.x,item.y,item.z,u,t,v)
  }
  const aim=new T.Box3().setFromPoints(points).getCenter(V())
  const area=bounds()
  let distance=0
  for(const pt of points){
   const d=pt.sub(aim)
   const extent=max(abs(d.dot(right))/area.w,abs(d.dot(up))/area.h)
   distance=max(distance,d.dot(dir)+extent*area.focal*2.15)
  }
  setCam(aim.clone().addScaledVector(dir,distance),aim,area.x,area.y)
 }
 function plotCamera(f,c){
  // When the object is behind the house, start on its own side of the
  // plot. Holding a drag never changes the direction midway.
  const behind=c&&p.id!=='park'&&c.z<-r.wx.extent-.12
  const side=c&&c.x< -r.wx.bw*.45?-1:1
  if(g.plotView==='detail'&&c){
   const size=dimensions(c)
   const aim=V().copy(c).add(V(0,size.t*.4,0))
   const dir=onRoof(c.face)?V(.56,.94,c.face==='rearRoof'?-1:1):V(.52*side,.56,behind?-1:1)
   frameCamera(aim,dir,max(3.2,size.w*1.48),max(2.4,size.t*1.25+size.h*.53),size.h*.5)
  }else if(g.plotView==='plan'){
   const aim=f.origin.clone()
   const rise=max(5,r.wx?.peak||0,...state().map(o=>dimensions(o).t+o.y))
   // Start near the property. Zooming out reaches the full 200 m map.
   const span=c?.kind==='house'?max(90,2*abs(c.x)+dimensions(c).u,2*abs(c.z)+dimensions(c).v):0
   frameCamera(aim, f.id==='ground'?V(0,1,.01):f.normal, (span||f.width)*1.04,(span||f.height)*1.04,f.id==='ground'?rise:1)
  }else if(f.id==='ground'&&(g.plotReturn==='operation'||c?.kind==='house')){
   lotCamera(c)
  }else if(f.id==='ground'){
   const aim=f.origin.clone()
   aim.y=2.7
   if(c){aim.x=c.x*.27;aim.z=aim.z*.65+c.z*.35}
   frameCamera(aim,V(.425*side,.73,behind?-1:1),c?max(23,abs(c.x)*1.58):18,c?15:11,4.6)
  }else{
   const aim=f.origin.clone()
   frameCamera(aim,V(.29,.83,f.id==='rearRoof'?-1:1),f.width*1.1,f.height*1.3,1.65)
  }
 }
 let measured=null
 function plotScene(focus=true){
  const c=state()[g.objectIndex]
  const f=activeFace=c?.kind==='house'?grounds.neighbourhood:grounds[c?.face]||(g.plotReturn==='plan'&&grounds.roof)||grounds.ground
  viewKind='scenery'
  measured=null
  if(g.plotView==='plan'||onRoof(f.id))planeMarks(kit,f,g.plotView==='plan')
  if(c){
   const {w,h}=dimensions(c)
   const tree=['tree','pine'].includes(c.kind)
   markFocus=c.kind==='zone'||f.id==='ground'&&g.plotReturn==='operation'?mark(kit,f,c,w,h,1,true):
    mark(kit,f,c,tree?1.7:w+.2,tree?1.7:h+.2,tree?1.4:1)
   updatePlot()
  }
  if(focus)plotCamera(f,c)
 }
 function plotIssue(){
  const c=state()[g.objectIndex]
  const conflict=c&&objectIssue(p,c,g.plotReturn==='plan'&&!g.adjusting?null:footprint,g.objectIndex)
  if(conflict)return conflict
  if(g.dev&&g.loc!=null){
   const spot=g.liveScenery?.anchor??(g.loc===3?g.custom:fixedAnchor(p,faces,g.loc,d))
   const problem=placementIssue(p,spot,d,footprint,faces)
   if(problem)return 'Abstand zum Gerät einhalten.'
  }
  return ''
 }
 function updatePlot(){
  const c=state()[g.objectIndex]
  syncProps()
  if(c&&g.plotReturn==='operation'&&c.face==='ground'){
   const next=dimensions(c)
   if(measured&&(measured.w!==next.w||measured.t!==next.t)){
    plotCamera(activeFace,c)
    onMeasure?.()
   }
   measured=next
  }
  if(c&&markFocus)markFocus(c,!!plotIssue())
  g.refreshPlot?.();invalidate()
 }
 function fieldIssue(){
  return placementIssue(p,g.custom,d,footprint,faces)
 }
 function allowsObject(item,index=-1){
  if(g.loc==null||!d)return true
  const pos=g.liveScenery?.anchor??(g.loc===3?g.custom:fixedAnchor(p,faces,g.loc,d))
  const scenery=state().slice()
  if(index<0)scenery.push(item)
  else scenery[index]=item
  return !placementIssue({...p,scenery},pos,d,footprint,faces)
 }
 function quickIssue(index){
  if(p.career&&!p.flow)return ''
  return placementIssue(p,fixedAnchor(p,faces,index,d),d,footprint,faces)
 }
 function survey(){
  const {bw,extent,peak}=r.wx
  const id=g.custom.face,front=!['rearRoof','back','yardBack'].includes(id)
  const side=id==='left'||id==='yardLeft'?-1:1,park=p.id==='park'
  const aim=park?faces.ground.origin.clone():V(0,peak*.38,-extent*.39)
  frameCamera(aim,park?V(.22,1,.6):V(.48*side,.53,front?1:-1),
   park?p.width+3:bw*1.14+extent*.45,park?p.depth+3:peak*.9+extent*.42,3.8)
 }
 function pickSurface(x,y){
  const ray=rayAt(x,y,camera,canvas).ray
  const hits=Object.values(faces).filter(f=>indoors(section)?f.id===section:!indoors(f.id)).map(f=>rayHit(ray,f)).filter(h=>h?.inside).sort((a,b)=>a.t-b.t)
  if(!hits.length)return null
  const {f,u,v}=hits[0]
  return deviceAnchor(p,f,d,u,v,g.custom.face===f.id?g.custom.yaw:0)
 }
 function deviceField(){
  const c=g.custom,f=activeFace=faces[c.face]
  viewKind='deviceXY'
  deviceLayer=group(kit)
  if(!g.scanFace||indoors(f.id))planeMarks(kit,f,!g.detailUnit)
  refreshField()
  if(g.scanFace&&!indoors(f.id))survey()
  else faceCamera(f,g.detailUnit?getPose(c).center:null,g.detailUnit)
 }
 // A survey drag borrows the equipment mesh. Rebuild only its cradle
 // when the surface changes. Leaving the canvas never commits a location.
 function displayDevice(c){
  if(!deviceLayer)return
  const m=getPose(c),f=m.f
  if(!deviceGhost||deviceFace!==f){
   clean(deviceLayer)
   deviceGhost=equipmentInstance(deviceLayer,m,d)
   const {w,h}=equipmentFootprint(f,d)
   markFocus=mark(deviceLayer,f,c,w+.1,h+.14,g.detailUnit?.62:1.55)
   deviceFace=f
  }
  const problem=placementIssue(p,c,d,footprint,faces)
  deviceGhost.position.copy(m.center);deviceGhost.quaternion.copy(m.q)
  markFocus(c,!!problem);invalidate()
  return problem
 }
 function refreshField(){
  if(!deviceLayer)return
  displayDevice(g.custom)
  g.refreshField?.()
 }
 function carryTo(tap,x,y){
  if(viewKind!=='deviceXY'||!g.scanFace||tap.start!==g.custom)return
  const candidate=pickSurface(x,y)
  const issue=displayDevice(candidate||g.custom)
  hoverSite=candidate
  if(tap.drop?.face!==candidate?.face)g.previewFace?.(candidate?.face||g.custom.face)
  tap.drop=candidate
  tap.label.location=candidate||g.custom
  tap.label.el.textContent=!candidate?'Außerhalb':faces[candidate.face].label+(issue?' · belegt':'')
  tap.label.el.classList.toggle('blocked',!candidate||!!issue)
 }
 function endCarry(tap,done){
  hoverSite=null
  if(viewKind!=='deviceXY'||!g.scanFace||tap.start!==g.custom)return
  if(done&&tap.drop){g.chooseSurface?.(tap.drop);return}
  tap.label.el.textContent=''
  g.previewFace?.(g.custom.face)
  displayDevice(g.custom)
 }
 function chooseFace(id){
  const f=faces[id]
  if(!f)return
  const seed=g.custom?.face===id?normalizeDevice(p,faces,g.custom,d):defaultAnchor(p,f,d)
  g.custom=findPlacement(p,f,d,seed,footprint,faces)
 }
 function shiftDevice(u,v,yaw){
  g.studyPrevious=null
  g.custom=deviceAnchor(p,activeFace,d,u,v,yaw??g.custom.yaw)
  refreshField()
 }
 function shiftObject(u,v){
  const i=g.objectIndex,c=state()[i]
  p.scenery[i]=objectAnchor(p,activeFace,c,u,v)
  updatePlot()
 }
 function hitObject(ray){
  let index=-1,near=Infinity,point
  for(const [i,{node}] of builtProps.entries()){
   const hit=ray.intersectObject(node,true)[0]
   if(hit&&hit.distance<near){index=i;near=hit.distance;point=hit.point}
  }
  return {index,point}
 }
 function pointerStart(e,tap){
  if(viewKind==='deviceXY'&&g.scanFace){
   const rect=canvas.getBoundingClientRect()
   const p=V().copy(g.custom).project(camera)
   const dx=e.clientX-rect.x-(p.x+1)*rect.width/2,dy=e.clientY-rect.y-(1-p.y)*rect.height/2
   tap.survey=true
   if(Math.hypot(dx,dy)<(e.pointerType==='touch'?24:17)||rayAt(e.clientX,e.clientY,camera,canvas).intersectObject(deviceGhost,true).length)tap.start=g.custom
   return
  }
  if(!activeFace||g.orbitEdit)return
  const picker=rayAt(e.clientX,e.clientY,camera,canvas)
  let hit=rayHit(picker.ray,activeFace)
  if(viewKind==='scenery'){
   const {index,point}=hitObject(picker)
   if(index!==-1&&index!==g.objectIndex){
    if(g.plotReturn!=='operation'){tap.holdChoice=true;g.pickObject?.(index);return}
    clean(kit)
    g.objectIndex=index
    plotScene(false)
    g.pickObject?.(index,true)
    hit=rayHit(picker.ray,activeFace)
   }
   // Keep the grabbed branch or roof point under the cursor. Projecting
   // every drag onto the ground makes tall objects overshoot the pointer.
   if(point&&activeFace.id==='ground'&&(g.plotReturn==='operation'||state()[index]?.kind==='house')){
    const origin=activeFace.origin.clone();origin.y=point.y
    tap.plotFace={...activeFace,origin}
    hit=rayHit(picker.ray,tap.plotFace)
   }
   const c=state()[g.objectIndex]
   if(!c||!hit)return
   const [u,v]=uv(activeFace,c)
   if(index===g.objectIndex||hit.inside){
    g.rememberPlot?.()
    const move=index===g.objectIndex
    tap.plot=true;tap.du=move?hit.u-u:0;tap.dv=move?hit.v-v:0
    if(!move)shiftObject(hit.u,hit.v)
   }
  }else if(viewKind==='deviceXY'){
   if(!hit)return
   const inside=hit.inside
   const [u,v]=uv(activeFace,g.custom)
   const grab=picker.intersectObject(deviceGhost,true).length||Math.hypot(u-hit.u,v-hit.v)<.19
   if(inside||grab){
    tap.equip=true;tap.du=grab?hit.u-u:0;tap.dv=grab?hit.v-v:0
    if(!grab)shiftDevice(hit.u,hit.v)
   }
  }else if(viewKind==='waypoint'&&hit){
   const f=activeFace,arr=g.routeBends,rect=canvas.getBoundingClientRect()
   let n=-1,nearest=e.pointerType==='touch'?26:16
   for(const [i,c] of arr.entries()){
    if((c.face||'ground')!==f.id)continue
    const xyz=resolvedPins[i]||c
    const q=V(xyz.x,xyz.y??.067,xyz.z).project(camera)
    const dist=Math.hypot((q.x+1)*rect.width/2+rect.x-e.clientX,(1-q.y)*rect.height/2+rect.y-e.clientY)
    if(dist<nearest){n=i;nearest=dist}
   }
   if(n<0&&(arr.length>=8||!hit.inside))return
   tap.anchor=n===-1?arr.length:n
   if(n===-1)setPin(tap.anchor,hit)
  }
 }
 function setPin(i,hit){
  const f=activeFace
  const point=pointOn(f,clamp(hit.u,-f.width/2,f.width/2),clamp(hit.v,-f.height/2,f.height/2))
  const round=v=>Math.round(v*1000)/1000
  g.routeBends[i]={face:f.id,x:round(point.x),y:round(point.y),z:round(point.z)}
  g.rebuildRoute?.()
 }
 function pointerMove(e,tap){
  const picker=rayAt(e.clientX,e.clientY,camera,canvas),hit=activeFace&&rayHit(picker.ray,tap.plotFace||activeFace)
  if(!hit)return
  if(tap.plot)shiftObject(hit.u-tap.du,hit.v-tap.dv)
  if(tap.equip)shiftDevice(hit.u-tap.du,hit.v-tap.dv)
  if(tap.anchor!=null)setPin(tap.anchor,hit)
 }
 function waypointScene(){
  const f=activeFace=faces[g.pinFace]||faces.ground
  viewKind='waypoint'
  planeMarks(kit,f,true)
  faceCamera(f,null,false,true)
 }
 function closeUnit(m,reach=1){
  const scale=m.size.width+(m.size.mc4 ? .175 : 0)
  const aim=m.center.clone().addScaledVector(m.facing,m.size.front*.77)
  const dir=m.facing.clone().addScaledVector(m.right,.16).addScaledVector(m.up,.19)
  section=m.f.id
  // During assembly the foreground railing is already hidden. Look in
  // from the open edge instead of slicing the deck under a rotated unit.
  if(section==='balcony'&&['unitFix','cableBench','check'].includes(g.phase)){
   return frameCamera(m.center,V(-Math.sign(m.at.x)*.18,.67,1),
    max(.59,scale*1.72)*reach,max(.43,m.size.height*1.82)*reach,.12)
  }
  closeFocus=m.f.id==='railIn'||m.f.id==='balcony'||p.id==='balcony'&&m.f.id==='wall'||m.f.id==='ground'&&m.at.z<.8
  frameCamera(aim,dir,max(.59,scale*1.72)*reach,max(.43,m.size.height*1.82)*reach,.12)
 }
 function socketCamera(m,socket,axis,loose){
  section=m.f.id
  closeFocus=true
  if(m.size.mc4){
   const dir=m.facing.clone().addScaledVector(m.up,.19)
   if(axis.dot(m.facing)>.94)dir.addScaledVector(m.right,.93)
   else dir.addScaledVector(axis,.23)
   const aim=socket.clone().addScaledVector(axis,loose?.019:-.011)
   return frameCamera(aim,dir,loose?.232:.391,loose?.164:.27,.044)
  }
  // Look across the gap, never straight down the connector barrel. A
  // side-mounted bank needs the opposite yaw to a front-mounted inverter.
  const across=m.size.sidePorts?m.facing:m.right
  const gap=m.rig?.bundled&&m.size.sidePorts
  const dir=axis.clone().addScaledVector(across,gap?2.54:.94).addScaledVector(m.up,gap?.94:.39)
  const aim=socket.clone().addScaledVector(axis,loose?.038:.015)
  if(m.size.rearPorts){
   const offset=m.center.clone().sub(socket).dot(m.right)
   if(!m.rig?.second)aim.addScaledVector(m.right,offset)
   aim.addScaledVector(m.up,.041).addScaledVector(axis,-.104)
   const rear=axis.clone().addScaledVector(m.right,.67).addScaledVector(m.up,.23)
   return frameCamera(aim,rear,.513,.382,.078)
  }
  frameCamera(aim,dir,loose?.32:.52,loose?.23:.36,.046)
 }
 function wiresCamera(path,all=false,detail=false){
  const bbox=new T.Box3().setFromPoints(path)
  if(bbox.isEmpty())return
  const size=bbox.getSize(V()),aim=bbox.getCenter(V())
  guides=path.filter((_,i)=>!(i%3)||i===path.length-1)
  const dir=V(.51,.52,1),dest=circuitData?.f
  if(indoors(dest?.id))section=dest.id
  const fromBack=dest&&(dest.id==='back'||dest.id==='yardBack'||dest.id==='rearRoof')
  const long=fromBack||size.z>(size.x+size.y)*.79
  if(long)dir.set(1,.95,.52)
  if(fromBack&&!all&&size.z<5)dir.set(-.35,.93,-1)
  if(dest?.id==='left'||dest?.id==='yardLeft')dir.x=-1.24
  if(dest?.id==='right'||dest?.id==='yardRight')dir.x=1.24
  if(size.y<1.6&&!fromBack)dir.y=1.68
  // Look over the balustrade when the storage is on the balcony floor.
  if(!all&&p.id==='balcony'&&dest&&['railIn','balcony'].includes(dest.id))dir.set(1,1.18,.075)
  const ref=dir.clone().normalize(),right=Y.clone().cross(ref).normalize(),up=ref.clone().cross(right)
  const b=bounds()
  let reach=1.38
  for(const point of path){
   const rel=point.clone().sub(aim)
   const lateral=2*(abs(rel.dot(right))+.31)/b.w,vertical=2*(abs(rel.dot(up))+.32)/b.h
   reach=max(reach,ref.dot(rel)+max(lateral,vertical)*b.focal*1.08)
  }
  setCam(aim.clone().addScaledVector(ref,reach),aim,b.x,b.y)
 }
 return {prepare,visibility,allowsObject,lotCamera,plotScene,plotIssue,quickIssue,updatePlot,deviceField,fieldIssue,chooseFace,refreshField,
  useCanvas(next){canvas=next},
  pickSurface,carryTo,endCarry,shiftDevice,shiftObject,pointerStart,pointerMove,waypointScene,closeUnit,socketCamera,wiresCamera,faceCamera,frameCamera,
  get section(){return section},get closeFocus(){return closeFocus},setPins(pts){resolvedPins=pts},
  get faces(){return faces},get grounds(){return grounds},get activeFace(){return activeFace},get hoverSite(){return hoverSite},
  get pose(){return circuitData},get installed(){return d},getPose,get props(){return builtProps},get scenery(){return plot}}
}
