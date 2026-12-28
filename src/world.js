import {outletWorld} from './ac-outlet.js'
import {grade,gradeCanvas,saveFrame} from './scene-grade.js'
import * as T from 'three'
import {makeRetrofitScene} from './retrofit-scene.js'
import {acCabinet,acLocation,acStation,independentAC,acPaving,indoorMeterCabinet} from './retrofit-ac-scene.js'
import {pvFrame,pvPreview,addGarden} from './retrofit-pv-placement.js'
import {makeDelivery} from './delivery.js'
import {deliveryLane} from './delivery-lane.js'
import {furnish,roomOrigin} from './living.js'
import {roomPreview} from './home-editor.js'
import {makeHouseInterior} from './house-interior.js'
import {houseView,housePreviewResolution} from './house-camera.js'
import {releaseBuffers} from './context-loss.js'
import {size as floorSize,width as roomWidth,depth as roomDepth,reserveInstallation} from './room-plan.js'
import {photoContact} from './contact.js'
import {sheetPlane,mirrorPass,street,streetPlane} from './glazing.js'
import {viewfinder,photoSun} from './photo.js'
import {gestures} from './view-controls.js'
import {runShot,runWindow} from './run-camera.js'
import {parkLayout} from './park-layout.js'
import {parkShot,makeParkScene} from './park-scene.js'
import {parkViewport} from './solar-park-ui.js'
import {makeAtelier,equipmentInstance,equipmentStorey,indoorSightline} from './atelier3d.js'
import {swapPreview,swapSurvey} from './retrofit-location.js'
import {installedPose,installedDevice,liveLayout} from './retrofit-layout.js'
import {wiring,portLabel,groupedInputs} from './wiring.js'
import {nextLead} from './lead-installation.js'
import {drawCable,groundTrace,gardenOverview,commissionRuns} from './cable-visual.js'
import {crossesCase} from './waypoint-clearance.js'
import {manualGardenConflict} from './garden-routing.js'
import {branchEnd} from './pv-branches.js'
import {mc4Frame} from './hms-terminals.js'
import {placementStudy,storeyRuns} from './location.js'
import {fixedAnchor,presetLabels,fenceAnchor,indoors,deckWidth,deckDepth} from './surfaces.js'
import {setSurroundings,balconyDetail} from './art.js'
import {makeSunClock} from './sunscene.js'
import {group,box,soft,ball,mat,post,rod,pack,clean,landscape,house,atmosphere,V,Y,PI,rad,cos,sin,abs,min,max,alu,iron,dark,amber,rubber,wood,gravel} from './art.js'
import {panel,mountedPanel,equipment,scaffold,tool,hand} from './equipment.js'
import {optimizerDetail,optimizerCamera} from './tigo-model.js'
import {installedDisplay} from './lab-hardware-geometry.js'
import {accessScene} from './access.js'
import {MOUNTS,createMount} from './mounts.js'
import {mod,device,byID,defaultPlan,retrofitCapacity} from './rules.js'
import {ensure,position,problems,pinned,rotatable,plane,footprint,bounds} from './layout.js'
import {ballast,preparation} from './construction.js'
import {hookMotion,animateHooks,roofWorkshop,roofHookPoints,hookView,hookSeconds,hookIntro} from './roof-hooks.js'
import {animateArray,arraySeconds} from './array-completion.js'
import {mounting,clips,batch,isFix,partName,byBack,installationPlan} from './assembly.js'
import {makeFastener} from './hardware.js'
import {driverContact,landingGuide} from './installation-visual.js'
const clamp=T.MathUtils.clamp
let M=new Map()
function rackTemplate(site,w,h,ang,t,opts={}){
 const key=JSON.stringify([site,w,h,ang,t,opts])
 if(!M.has(key))M.set(key,createMount(site,w,h,ang,t,opts))
 return M.get(key)
}
function rack(...args){return rackTemplate(...args).clone()}
const clipsMap=new Map()
function part(q){
 let k=JSON.stringify(q)
 if(!clipsMap.has(k))clipsMap.set(k,makeFastener(q))
 return clipsMap.get(k).clone()
}
const axisX=V(1,0,0),axisZ=V(0,0,1)
const roomWire=new T.LineBasicMaterial({color:0x27323a,transparent:true,opacity:.72,depthWrite:false})
const socketRing=new T.TorusGeometry(.0165,.0017,8,36)
const rot=(ax,a)=>new T.Quaternion().setFromAxisAngle(ax,a)
const point=(x,y,z)=>({x,y,z})
const level=v=>v
const roofId=id=>['pitch','flat'].includes(id)
// Reveal the actual selected storey in section. The edge, flooring and
// conduit share the same origin as the drag plane and the cable graph.
function showRoom(parent,face,floorOnly=false){
 const {width:w,height:h,origin:o}=face
 const room=group(parent,o.x,o.y,o.z)
 if(o.y>.3)box(room,0,-o.y/2-.1,0,w+.18,o.y-.2,h+.18,0xdedacc)
 const tile=.56,nx=Math.ceil(w/tile),nz=Math.ceil(h/tile)
 box(room,0,-.12,0,w+.27,.196,h+.27,0x676863)
 for(let i=0;i<nx;i++)for(let j=0;j<nz;j++){
  box(room,w*((i+.5)/nx-.5),-.011,h*((j+.5)/nz-.5),w/nx-.004,.022,h/nz-.004,((i*3+j)%7)?0xbeb9ac:0xc2bdb2)
 }
 if(floorOnly){pack(room);return}
 box(room,0,.91,-h/2-.07,w+.25,1.82,.14,0xe4dfd4)
 box(room,0,.065,-h/2+.011,w,.13,.022,0x787874)
 for(const s of [-1,1]){
  const x=s*(w/2+.06)
  box(room,x,.44,0,.12,.88,h,0xe5e2dc)
  box(room,x,.888,0,.128,.018,h,0x756556)
  box(room,s*(w/2-.01),.065,0,.022,.13,h,0x787874)
 }
 if(face.furnished!=null){pack(room);return}
 const rear=-h/2+.041,center=0
 for(const x of [center-.47,center+.47]){
  box(room,x,1.17,rear,.925,.93,.062,0xf5f2e7)
  box(room,x,1.17,rear+.035,.824,.83,.013,0x719398)
  box(room,x,1.17,rear+.045,.03,.83,.023,0xd5d4cb)
 }
 box(room,center,.661,rear,2,.07,.224,0x9c8c75)
 for(const x of [-1.66,-1.56]){
  rod(room,V(x,.02,rear),V(x,1.81,rear),.022,alu)
  for(const y of [.36,1.57])box(room,x,y,rear,.07,.041,.086,iron)
 }
 box(room,1.49,1.15,rear,.4,.55,.084,0xd6d9d4)
 box(room,1.49,1.2,rear+.048,.305,.154,.018,0x3e5554)
 pack(room)
}
export function makeWorld(canvas){
 const lastConflict=new WeakMap()
 let reportConflict
 const renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:false,powerPreference:'high-performance'})
 renderer.outputColorSpace=T.SRGBColorSpace;renderer.toneMapping=T.AgXToneMapping;renderer.toneMappingExposure=1.21
 renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFSoftShadowMap;renderer.shadowMap.autoUpdate=false
 const scene=new T.Scene(),camera=new T.PerspectiveCamera(42,1,.038,240)
 scene.background=new T.Color(0x9fcee0);scene.add(camera)
 const root=group(scene),stage=group(scene),kit=group(scene)
 const reflect=mirrorPass(renderer,scene,camera),reflectFront=mirrorPass(renderer,scene,camera,street)
 const contacts=photoContact(renderer,scene,camera)
 let still=null
 function releaseOptics(){
  clearTimeout(still)
  contacts.release();reflect(null,true);reflectFront(null,true)
 }
 let optics=null
 let sun,clock,stageCode='home',pose=V(),target=V(),look=V(),camPos=V(),tr=0,rotX=0,rotY=0,zoom=1,keys={},tap=null,built=[],mask=null,config=null,rail=null
 let panX=0,panY=0,width=1,height=1,game=null,home=true,viewH=0,viewV=0,shiftX=0,shiftY=0,fp=false,override=false,selectDot=()=>{},demand=true,spotDefs=[],renderTick=0,fx=null
 let focusRing,frameH,frameW,anglePos=0,holdProgress=0,activeTool=null,soundStep=0,roofWork
 const tapLayer=byID('hotspots'),laser=mat(0x4fe6db,{metalness:.1,emissive:0x129299}),dotMat=mat(0xffc539,{emissive:0xff9f03,emissiveIntensity:.3})
 const ghostMat=new T.MeshBasicMaterial({color:0x5de5eb,opacity:.23,transparent:true,side:T.DoubleSide,depthWrite:false})
 const v=V(),q=new T.Quaternion(),project=V()
 const atelier=makeAtelier({scene,camera,canvas,kit,setCam:(...a)=>setCam(...a),invalidate,onMeasure:()=>{tr=.33}})
 const ready=atmosphere(scene).then(ls=>{sun=ls;clock=makeSunClock(scene,sun,invalidate,renderer);landscape(scene);invalidate()})
 function invalidate(){renderer.shadowMap.needsUpdate=true;demand=true}
 function resize(){
  width=canvas.clientWidth;height=canvas.clientHeight;if(!width||!height)return
  camera.aspect=width/height;camera.fov=width<690?(height/width>1.6?55:48):41
  gradeCanvas(canvas,!renderer.diagram)
  renderer.setPixelRatio(Math.min(window.devicePixelRatio||1,innerWidth<700?1.65:1.55));renderer.setSize(width,height,false)
  camera.updateProjectionMatrix();invalidate()
  if(game&&fx?.truck)shipment(game.arrival,game.opening)
 }
 resize()
 function create(p,free){
  clean(root);clean(kit);config=p;let {id,tilt}=p
  const residence=group(root)
  const park=id==='park',roof=roofId(id),pitch=id==='pitch',wx=park?0:house(residence,p,{free}),flex=id==='fence'
  const high=roof?wx.flatY:id==='balcony'?wx.deckY:id==='wall'?wx.wallY:0,ladder=roof||id==='wall'
  let setup={residence,high,ladder,roof,pitch,site:id==='park'?'garden':id,X:3.72,liftX:-3.35,wx}
  let test=mod(p.model),dims=pitch?[test.h,test.l]:[test.l,test.h]
  let sample=rack(setup.site,...dims,tilt,test.th,{model:test.id,fasteners:false}).userData
  const space=id==='wall'?.02:.12
  const n=p.count,spacing=dims[0]+space
  frameW=spacing*n;frameH=dims[1];const span=deckWidth(p),depth=deckDepth(p),ss=group(root)
  const fence=fenceAnchor(p)
  let base={balcony:depth-sample.railZ,wall:.027-sample.wallZ,flat:-p.depth/2-.44,garden:1.75+p.depth/2,park:2,fence:fence.z,pitch:.5-(p.depth/2+.24)*cos(rad(tilt))}[id]
  if(id==='balcony'){
   setup.deck=ss
   const apartment=!!p.unitBalcony
   if(apartment){
    box(ss,0,high-.12,depth/2,span,.24,depth,0xabadac)
    for(let i=0;i<7;i++)for(let j=0;j<3;j++)
     box(ss,span*((i+.5)/7-.5),high-.012,depth*(j+.5)/3,span/7-.004,.032,depth/3-.004,0xc0bcb2)
    box(ss,0,high-.041,depth+.003,span,.064,.021,alu)
    for(const s of [-1,1])box(ss,s*(span*.5-.013),high-.04,depth/2,.027,.077,depth,alu)
   }else{
    box(ss,0,high-.12,1,span+.18,.24,2.1,wood)
    for(let i=0;i<16;i++)box(ss,0,high-.025,.1+i*.123,span,.058,.116,0xb59269)
   }
   let r=high+sample.railY
   if(!apartment)balconyDetail(ss,p,span,r)
   const bars=setup.bars=group(root)
   for(let x=-span/2;x<=span/2;x+=.112)box(bars,x,high+.61,base+sample.barsZ,.021,1.22,.021,dark)
   rod(bars,V(-span/2,r,depth),V(span/2,r,depth),.023,alu)
   pack(bars)
   for(let i of [-1,1]){
    let x=i*(span/2-(apartment?.036:0));post(ss,x,high+.61,depth-.02,.041,1.25,dark)
    const sideStart=high<1&&i<0?1.38:0
    rod(ss,V(x,r,depth),V(x,r,sideStart),.023,alu)
    for(let z=sideStart;z<depth-.02;z+=.112)box(ss,x,high+.61,z,.026,1.22,.026,dark)
    if(!apartment)box(ss,x,high*.5,1.77,.16,high,.16,wood)
   }
  }
  if(id==='garden'||park){
   setup.patio=ss
   const cols=Math.ceil(p.width/1.71),rows=Math.ceil(p.depth/1.335);for(let i=-cols;i<=cols;i++)for(let j=-rows;j<=rows;j++)box(ss,i*.856,.004,base+j*.668,.849,.076,.658,gravel)
  }
  pack(ss)
  if(ladder)setup.sc=scaffold(root,high,setup.X,setup.liftX)
  if(roof){let rail=group(root);setup.guard=rail
   const spacing=pitch?min(1.3,(wx.run-.3)/3):1.3
   for(let k of [-1,1]){
    let x=k*(wx.w/2-.23)
    for(let s=0;s<4;s++){let z=.35-s*spacing,y=pitch?wx.dh+(.5-z)*Math.tan(wx.al):high
     post(rail,x,y+.51,z,.026,1.1,amber)
     if(s>0)for(let y2 of [.62,1.02])rod(rail,V(x,y+y2,z),V(x,y+y2-(pitch?spacing*Math.tan(wx.al):0),z+spacing),.03,alu)}
   }pack(rail)
  }
  const y=pitch?wx.dh+(.5-base)*Math.tan(wx.al):id==='wall'?high+p.depth/2-sample.centerY:id==='garden'||park?.044:high
  setup.origin=V(flex?fence.x:0,y+sample.centerY,base)
  setup.base=V(flex?fence.x:0,y,base)
  setup.up=pitch?V(0,sin(wx.al),-cos(wx.al)):rotatable(p)?V(0,0,-1):V(0,1,0)
  setup.forward=axisX.clone().cross(setup.up)
  setup.grid=V(0,0,0)
  let staging=group(root,-2.32,0,6.12)
  for(let i=-1;i<2;i++)box(staging,.6*i,.071,0,.134,.131,1.23,wood)
  for(let i=-3;i<4;i++)box(staging,0,.155,.174*i,2,.041,.14,wood)
  setup.stock=[]
  for(let j=0;j<n;j++){let obj=panel(staging,mod(p.layout?.[j]?.model||p.model),pitch,false,true);setup.stock.push(obj);obj.position.y=.2+j*.051;obj.rotation.z=pitch?-PI/2:0;obj.rotation.x=-PI/2}
  let carry=group(staging,ladder?2.8:1.82,.12,ladder?-.65:.17);soft(carry,0,.02,0,.7,.28,.46,dark);box(carry,0,.1,0,.709,.054,.469,amber);soft(carry,0,.182,0,.23,.097,.022,iron)
  setup.toolCase=staging.position.clone().add(carry.position).add(V(0,.05,0))
  setup.staging=staging
  const outlet=outletWorld(p,wx)
  setup.ac=outlet.point
  const elec=setup.acSocket=group(root,...setup.ac.toArray())
  elec.rotation.y=outlet.heading
  if(park){
   box(elec,.03,.76-1.09,-.348,.85,1.55,.14,iron)
   box(elec,.03,.76-1.09,-.248,.76,1.3,.1,alu)
  }else if(outlet.side==='floor'){
   box(elec,0,-outlet.height/200,-.1,.10,outlet.height/100,.09,iron)
  }else box(elec,0,0,-.204,.226,.319,.092,iron)
  soft(elec,0,0,-.098,.245,.36,.15,dark)
  soft(elec,0,0,-.016,.18,.19,.021,0xd4e7e1)
  box(elec,0,.026,-.001,.14,.046,.014,0x344c50)
  rail=setup;invalidate()
 }
 const setCam=(pos,aim,h=0,y=0)=>{pose.copy(pos);target.copy(aim);viewH=h;viewV=y}
 const workViews=new Set(['safety','access','ladder','climb','slot','model','rack','install','lift','align','fix','wallAnchor','brace','balconyBase'])
 const workCamera=()=>!fp&&!home&&(stageCode==='unitFix'||workViews.has(stageCode)&&stageCode!=='climb')
 let alignView=false
 const reducedMotion=matchMedia('(prefers-reduced-motion: reduce)')
 let travelView=null,walkBlend=null
 // Bounds, cable ends and the diagram only need a transform. Never attach
 // or rotate the shared template, even while previewing a partially built rack.
 function slot(i,k,extra={},c=game.plan,frameOnly=false){
  const a=mod(k),pos=ensure(c)[i]
  if(c.layout.some(s=>s.site&&s.site!==c.id))return pvFrame(c,i,k,frameOnly?null:rack,extra)
  const {w,h,options}=mounting(c,i,k)
  const place=rail.base.clone().addScaledVector(rail.up,pos.v);place.x+=pos.u
  const yaw=rad(pos.yaw||0)
  const template=rackTemplate(rail.site,w,h,c.tilt,a.th,{...options,...extra})
  const center=place.clone().add(V(0,template.userData.centerY,0))
  const tilt=rad(c.tilt-90),Q=rot(Y,yaw).multiply(rot(axisX,tilt))
  const normal=axisZ.clone().applyQuaternion(Q),at=(x=0,y=0,z=0)=>V(x,y,z).applyQuaternion(Q).add(center)
  const b=frameOnly?null:template.clone()
  if(b)b.rotation.y=yaw
  return {a,place,w,h,b,center,rot:tilt,normal,at,Q,yaw}
 }
 const slotFrame=(i,k)=>slot(i,k,undefined,game.plan,true)
 function fit(dist=1){return width<690?dist*min(2.42,max(1.3,height/width*.96)):dist}
 function dayCamera(p){
  // Allocate the camera frustum to the free part of the window, including
  // phones in landscape. Fit all actual corners, not a nominal array width.
  const stacked=matchMedia('(max-width:780px) and (orientation:portrait)').matches||
    (width<690&&!(height<=590&&width/height>=1.2))
  const slim=height<=590&&width/height>=1.2
  const side=slim?(width<680?280:310)+15:width<=1150?329:344+clamp(width*.046,22,94)
  const left=stacked?0:side+6,right=width
  const top=stacked?min(height*.42,330):min(height*.25,106)
  const floor=stacked?height-min(height*.29,208)-10:height-(slim?58:86)
  const vertical=max(88,floor-top),horizontal=max(170,right-left)
  const centre=V(),corners=[]
  for(let i=0;i<p.count;i++){
   const f=slotFrame(i,p.layout[i].model);centre.add(f.center)
   for(const a of [-1,1])for(const b of [-1,1])corners.push(f.at(a*f.w*.5,b*f.h*.5))
  }
  centre.divideScalar(p.count)
  const facing=V(.17,rail.pitch?.32:rail.roof||p.id==='garden'||p.id==='park'?1.06:.25,1).normalize()
  const across=Y.clone().cross(facing).normalize(),up=facing.clone().cross(across)
  const focal=height*.5/Math.tan(rad(camera.fov*.5))
  let reach=stacked?3.4:3.85
  for(const q of corners){
   const delta=q.sub(centre)
   const d=max(abs(across.dot(delta))/(horizontal*(horizontal<490?.447:.38)),abs(up.dot(delta))/(vertical*.39))
   reach=max(reach,facing.dot(delta)+focal*d)
  }
  setCam(centre.clone().addScaledVector(facing,reach),centre,left/(width*2),.5-(floor+top)/(2*height))
 }
 function overview(menu=false){
  const bb=bounds(game.plan)
  let p=rail.origin.clone().addScaledVector(rail.up,bb.v),x=game.plan.id;p.x+=bb.u
  const summary=['summary','report','phone','day'].includes(stageCode)
  let d=max(4.05,bb.w*.99+(menu?3.5:1.12),bb.h*1.6),ym=rail.pitch?.6:rail.roof?.65:.29
  if(!menu&&width>=690){
   const t=Math.tan(rad(camera.fov*.5)),avail=width-(summary?clamp(.3*width,367,460):clamp(.28*width,330,408))-width*.12
   d=max(d,(bb.w+.36)/(2*t*max(.405,avail/height)))
  }
  if(menu&&x==='pitch'){p.y+=.36;p.z+=.36;d=max(10.2,bb.w+3.06)}
  if(menu&&x==='park')p.z-=3
  const z=fit(d*(width<690&&menu?.76:1))
  setCam(p.clone().add(V(z*(menu?.43:.24),z*(menu&&rail.pitch?.215:ym),z)),p,menu?.17:width<1030?.204:summary?.167:.143,menu?(width<690?.08:.04):0)
 }
 function surface(parent,f){
  const carrier=group(parent,...f.center.toArray());carrier.quaternion.copy(f.Q);return carrier
 }
 function mountPanel(parent,f,index){
  const portrait=f.face?f.face.id==='pitch':rail.pitch
  return mountedPanel(parent,f,portrait,game.built,index)
 }
 function build(shot,i,model,pan=true,view=game.plan){
  const task=game.pendingPanels?.[i],done=game.pendingHooks?.[i]
  const parts=task?.frame?{hookStage:'frame',skipProgress:task.fixed}:{}
  const f=slot(i,model,parts,view)
  if(task){
   f.pending={index:i,panel:group(shot)}
   if(task.frame)f.pending.frame=group(shot)
   if(task.fixed){
    const fixed=slot(i,model,{progress:task.fixed},view).b
    fixed.position.copy(f.place);shot.add(fixed)
   }
   if(done!=null){
    const next=slot(i,model,{hookStage:'hooks',skipHooks:done},view).b
    next.position.copy(f.place);shot.add(next)
    f.pending.motion=hookMotion(next,f.normal)
    f.pending.pin=V(...roofHookPoints(next)[0]).applyQuaternion(next.quaternion).add(f.place)
   }
  }
  f.b.position.copy(f.place)
  const frameRoot=f.pending?.frame||shot
  frameRoot.add(f.b)
  if(pan){
   if(f.pending)shot=f.pending.panel
   mountPanel(shot,f,i)
   const frame=surface(shot,f)
   const face=f.face||view,local=f.local??i
   for(let q of clips(face,local,null,model)){
    if(q.kind==='mid'&&!home){
     const next=mounting(face,local,model).neighbours.right
     if(!game.built[f.members?.[next]??next])continue
    }
    const mesh=part(q)
    frame.add(mesh)
    if(q.kind==='end'&&face.id==='pitch')(f.endClamps??=[]).push({side:q.side,mesh})
   }
  }
  return f
 }
 let loom,proposal,trackLine,study,caseConflict=false
 const runIndices=()=>[...game.plan.layout.map((_,i)=>i),'ac']
 function routeInk(parent,path,index,highlight=false,ground,overview){
  const all=stageCode==='wirePlan'&&game.lineFocus==null
  const handover=stageCode==='wire'&&!game.plan.career&&game.readyAC
  const style=highlight?(all?'all':'focus'):handover?'connected':null
  const cut=game.plan.id==='balcony'&&(stageCode==='check'||stageCode==='wire'&&game.activeCable!=null)&&
    ['balcony','wall'].includes(atelier.pose?.f.id)
  const solo=stageCode==='wirePlan'&&game.lineFocus!=null
  return drawCable(parent,path,index,{plan:game.plan,wx:rail?.wx,style,cut,solo,ground,overview})
 }
 function deviceLead(m,lead){
  const {port,first,last,loose,branch,prepared}=lead
  const socket=m.port(port-1)
  const mc4=mc4Frame(m,port-1)
  const axis=mc4?.axis||(m.size.pvRight?m.right:m.size.sidePorts?m.right.clone().negate():m.size.rearPorts?m.facing.clone().negate():m.facing)
  const members=lead.panels??Array.from({length:last-first+1},(_,k)=>first+k)
  const firstPath=branch&&loom.run(first,game.plan.design)
  if(firstPath?.trunk&&!loose){
   const junction=firstPath.pts.at(-1),node=firstPath.branch
   const aim=junction.clone().addScaledVector(node.axis,.04)
   const normal=V().crossVectors(node.axis,node.spread)
   if(normal.y<0||Math.abs(normal.y)<.2&&normal.z<0)normal.negate()
   atelier.frameCamera(aim,normal.addScaledVector(node.axis,-.43).addScaledVector(node.spread,1.08),.24,.17,.12)
   for(const i of members){
    const path=loom.run(i,game.plan.design)
    if(prepared)drawCable(stage,path,i,{plan:game.plan,wx:rail.wx})
    else if(i===first)branchEnd(path.pts,node).mount(stage)
   }
   fx={kind:'pv',socket:junction,axis:node.axis,port,branch,prepared}
   return
  }
  atelier.socketCamera(m,socket,axis,loose||!!branch)
  const ring=new T.Mesh(socketRing,gold)
  if(mc4||m.size.rearPorts||m.size.sidePorts)ring.scale.setScalar(m.size.sidePorts?1.6:1.47)
  ring.position.copy(socket).addScaledVector(axis,.001)
  ring.quaternion.setFromUnitVectors(axisZ,axis)
  stage.add(ring)
  const label=portLabel(game,port)
  fx={kind:'pv',socket,axis,port,label,branch,prepared}
  if(!loose&&!branch)return
  const leads=[]
  for(const i of branch&&!firstPath.trunk?members:[last]){
   const path=firstPath?.trunk||loom.run(i,game.plan.design)
   if(branch&&!prepared){
    if(path.branch&&path.available)branchEnd(path.pts,path.branch).mount(stage,true)
    return
   }
   const cable=drawCable(stage,path,i,{plan:game.plan,wx:rail.wx,loose:true})
   if(cable)leads.push(cable)
  }
  if(!loose)return
  const pin=dot(port,socket,'In '+label+' einstecken',true)
  pin.classList.add('pvSocket')
  pin.textContent=label
  fx={kind:'plug',socket,axis,port,branch,prepared,update(t){
   pin.style.visibility=t>0?'hidden':''
   fx.gap=1-T.MathUtils.smoothstep(t,0,.76)
   for(const cable of leads){
    cable.morphTargetInfluences[0]=fx.gap
    cable.setBranchGap?.(fx.gap)
   }
   ring.material=t>=.76?mint:gold
   invalidate()
  }}
 }
 function updateRoute(){
  if(!trackLine||game.phase!=='route')return
  clean(trackLine)
  const {current,auto}=loom.pending()
  caseConflict=false
  game.lineMeters=current.available?current.meters:null
  game.autoMeters=auto.available?auto.meters:null
  while(spotDefs.length>current.pins.length)spotDefs.pop().el.remove()
  if(current.available){
   const manual=current.pins.length&&atelier.pose?.size.battery?{links:[]}:null
   routeInk(trackLine,current,game.activeCable,true,null,manual)
   if(manual?.links.some(link=>crossesCase(atelier.pose,link.span.knots))){
    // Keep the waypoint handles editable, including after a reload.
    caseConflict=true
    game.lineMeters=null
    clean(trackLine)
   }
   for(const [i,pin] of current.pins.entries()){
    if(!spotDefs[i]){
     const el=document.createElement('span')
     el.textContent=i+1;el.setAttribute('aria-hidden','true')
     tapLayer.append(el);spotDefs.push({el})
    }
    const a=spotDefs[i],active=game.floorView&&(game.routeBends[i]?.face||'ground')===game.pinFace
    a.el.className=active?'waypoint current':'waypoint'
    a.location=pin
   }
  }else{
   while(spotDefs.length)spotDefs.pop().el.remove()
  }
  atelier.setPins(current.pins)
  game.refreshRoute?.();invalidate()
 }
 function routeScene(){
  if(game.floorView)atelier.waypointScene()
  else{
   const {current,auto}=loom.pending()
   const pts=(current.available?current:auto).pts
   if(pts.length)atelier.wiresCamera(pts)
   else overview()
  }
  trackLine=group(kit);game.rebuildRoute=updateRoute;updateRoute()
 }
 // Both switching columns and inspecting an individual run are view changes.
 // Keep the installed equipment, the optimizer and the player's orbit intact.
 function wirePlan(){
  proposal=loom.optimize()
  if(!proposal){overview();return}
  showRuns(true)
 }
 function showRuns(focusChanged=false){
  if(!proposal||stageCode!=='wirePlan')return
  const filter=game.lineFocus??null,record=game.priorView?game:proposal.plan
  const range=[]
  clean(kit);tapLayer.replaceChildren();spotDefs=[]
  function tag(location,label,end){
   const el=document.createElement('span')
   el.className='endpoint'+(end?' finish':'')
   el.textContent=label
   el.setAttribute('aria-hidden','true')
   tapLayer.append(el);spotDefs.push({el,location,end})
  }
  for(const i of runIndices()){
   if(filter!==null&&i!==filter&&!(i!=='ac'&&filter!=='ac'&&record.cables[i]&&
      record.cables[i]===record.cables[filter]&&loom.run(i,record).trunk))continue
   if(focusChanged){
    const include=path=>range.push(...path.pts,...(path.trunk?.pts??[]))
    include(loom.run(i,proposal.plan))
    if(i==='ac'||game.cables[i])include(loom.run(i,game))
   }
   if(i!=='ac'&&!record.cables[i])continue
   const route=loom.run(i,record)
   routeInk(kit,route,i,true)
   if(route.trunk&&!route.branch.slot){
    tag(route.pts.at(-1),'Y'+route.mppt,false)
    const marker=spotDefs.at(-1).el
    marker.classList.add('pvJunction')
    marker.dataset.junction=route.mppt
   }
   if(filter!==null&&route.available){
    tag(route.pts[0],i==='ac'?'AC':'M'+(i+1),false)
    if(!route.trunk||!route.branch.slot)tag((route.trunk??route).pts.at(-1),i==='ac'?'Ziel':loom.terminal(i)?portLabel(game,record.cables[i]):'M'+(i+2),true)
   }
  }
  if(focusChanged&&range.length)atelier.wiresCamera(range,filter==null)
  demand=true
 }
 function compare(focusChanged){
  if(stageCode!=='wirePlan'||!proposal)return
  showRuns(focusChanged)
  if(focusChanged)recenter()
 }
 let refreshRoom=null
 function dot(id,location,text,gold=false){
 const el=document.createElement('button');el.className='spot'+(gold?' good':'');el.type='button';el.dataset.spot=String(id);el.title=text;el.setAttribute('aria-label',text)
  if(stageCode==='operation'){
   el.classList.add('loadPin');el.textContent=text;el.setAttribute('aria-pressed',String(gold))
  }else el.textContent=id
  el.addEventListener('click',()=>selectDot(id));tapLayer.append(el);spotDefs.push({el,location});return el
 }
 const mint=new T.MeshBasicMaterial({color:0x5ffdda,toneMapped:false})
 const red=new T.MeshBasicMaterial({color:0xff604f,toneMapped:false})
 const gold=new T.MeshBasicMaterial({color:0xffbe37,toneMapped:false})
 const gridInk=new T.MeshBasicMaterial({color:0xe1ffff,transparent:true,opacity:.32,depthWrite:false})
 const paper=new T.MeshBasicMaterial({color:0x0b2637,transparent:true,opacity:.32,depthWrite:false})
 const xy=new T.Raycaster(),plane3=new T.Plane(),pnt=V()
 let layoutNodes=[],designOrigin,designNormal,designUp
 function projectFace(screenX,screenY){
  const rect=canvas.getBoundingClientRect()
  xy.setFromCamera(new T.Vector2((screenX-rect.x)*2/rect.width-1,1-(screenY-rect.y)*2/rect.height),camera)
  plane3.setFromNormalAndCoplanarPoint(designNormal,designOrigin)
  if(!xy.ray.intersectPlane(plane3,pnt))return null
  pnt.sub(designOrigin)
  return [pnt.x,pnt.dot(designUp)]
 }
 function rectangle(a,w,h,color,th=.017){
  const items=[]
  for(let sign of [1,-1]){
   items.push(box(a,sign*w/2,0,0,th,h+th,th,color),box(a,0,sign*h/2,0,w,th,th,color))
  }
  for(const s of items)s.castShadow=s.receiveShadow=false
  return items
 }
 function grid(centre,up,span,depth,step=.5){
  designOrigin=centre;designUp=up;designNormal=axisX.clone().cross(up)
  const base=group(kit,...centre.toArray());base.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(axisX,up,designNormal))
  rectangle(base,span,depth,mint,.021)
  const pad=box(base,0,0,-.015,span,depth,.003,paper);pad.castShadow=false
  for(let q=step;q<span;q+=step)box(base,q-span/2,0,-.004,.008,depth,.003,gridInk).castShadow=false
  for(let q=step;q<depth;q+=step)box(base,0,q-depth/2,-.004,span,.008,.003,gridInk).castShadow=false
  pack(base,false)
 }
 function updateLayout(){
  const p=game.plan,layout=ensure(p),fault=problems(p).bad
  for(const [i,m] of layout.entries()){
   const node=layoutNodes[i]
   if(!node)continue
   node.carrier.position.copy(designOrigin).addScaledVector(rail.up,m.v).add(V(m.u,0,0))
   node.carrier.rotation.y=rad(m.yaw)
   const selected=game.edit===i
   node.items.forEach(q=>{q.material=fault.has(i)?red:selected?gold:mint})
   node.handle.visible=selected
  }
  invalidate()
 }
 function editorScene(p,off){
  const narrow=width<690
  const centre=rail.origin.clone().addScaledVector(rail.forward,rotatable(p)?.09:.035)
  const sizeV=pinned(p)?min(p.depth,1.52):p.depth
  grid(centre,rail.up,p.width,sizeV)
  layoutNodes=[]
  for(let [i,m] of ensure(p).entries()){
   const f=slot(i,m.model),car=group(kit)
   const face=group(car);face.rotation.x=f.rot
   const vis=panel(face,f.a,rail.pitch)
   const pad=group(face,0,0,.029)
   const items=rectangle(pad,f.w+.008,f.h+.008,mint,.021)
   const handle=group(pad,0,-f.h/2,.006)
   box(handle,0,.052,0,.38,.07,.011,gold)
   if(rotatable(p)){
    for(let d of [-1,1])box(handle,d*.073,.116,.007,.026,.188,.012,gold).rotation.z=d*.84
   }
   layoutNodes.push({carrier:car,items,handle})
  }
  updateLayout()
  const t=Math.tan(rad(camera.fov*.5)),asp=width/height
  const d=max(p.width/(2*t*asp*(narrow?.89:width<1030?.49:.59)),sizeV/(2*t*(narrow?.40:.70)))+.52
  const spot=centre.clone().addScaledVector(rail.forward,d)
  // Straight-on planning view, with a small camera offset to keep the horizon stable.
  if(rotatable(p))spot.z+=d*.145
  setCam(spot,centre,width<1030?.211:.17,0)
 }
 function dragPanel(u,v,e){
  const p=game.plan,m=p.layout[game.edit]
  if(!tap.startPanel)tap.startPanel={...m}
  const fault=position(p,game.edit,u,v,game.snap&&!e.shiftKey)
  if(!fault.bad.has(game.edit))tap.goodPanel={...m}
  updateLayout();game.refreshEditor?.()
 }
 function pointerStart(e){
  const p=game.plan,s=projectFace(e.clientX,e.clientY)
  if(!s)return
  let [u,v]=s
  const list=ensure(p)
  for(const i of [game.edit,...list.map((_,j)=>j).filter(j=>j!==game.edit)]){
   const a=list[i],d=footprint(p,a),x=u-a.u,y=v-a.v
   if(abs(x*d.c+y*d.s)<=d.w/2+.03&&abs(y*d.c-x*d.s)<=d.v/2+.07){
    game.edit=i;tap.layout=true;tap.du=x;tap.dv=y
    game.dragStart?.();updateLayout();game.refreshEditor?.();return
   }
  }
  if(abs(u)<=p.width/2&&abs(v)<=p.depth/2){
   tap.layout=true;tap.du=tap.dv=0;game.dragStart?.();dragPanel(u,v,e)
  }
 }
 function fixScene(g,off){
  const ph=g.phase,p=g.plan,wall=p.id==='wall',flat=ballast(p),work=ph==='fix'&&(g.legacyBack||byBack(p)||flat&&g.bolt!=null)
  const tasks=batch(g),at=g.bolt==null?null:tasks[g.bolt],orient=at?.axis||-1
  const hooks=p.id==='balcony'&&byBack(p),lower=ph==='balconyBase'
  const hookMask=hooks?tasks.reduce((mask,q,i)=>g.fixed.includes(i)||i===g.bolt?mask|(q.side<0?1:2):mask,0):0
  const f=slot(g.pick,g.pickModel,wall?{braced:ph==='brace',anchored:ph==='brace',braceHeads:false,anchorView:ph==='wallAnchor',preassembly:ph==='fix'}:
   hooks?{balconyStage:lower?'base':'hooks',hookMask}:{})
  let frame
  if(work){
   // A real, independent preassembly trestle. Rotate the whole assembly together,
   // so that the tool meets the underside of the flange before it is lifted.
   const aim=flat&&!g.legacyBack?f.place.clone().add(V(0,1.52,.38)):V(0,1.52,8.48),stand=group(stage,...aim.toArray())
   stand.rotation.y=orient===1?0:PI
   stand.rotateX(orient===1?-.22:.22)
   const brackets=group(stand);brackets.rotation.x=-f.rot
   f.b.position.set(0,-f.b.userData.centerY,0);f.b.rotation.y=0;brackets.add(f.b)
   panel(stand,f.a,rail.pitch)
   frame=stand
   if(!flat||g.legacyBack)for(let s of [-1,1]){
    let x=s*f.w*.225
    rod(stage,V(x,.025,7.94),V(x,1,8.51),.052,iron)
    rod(stage,V(x,.025,8.98),V(x,1,8.51),.052,iron)
    box(stage,x,.96,8.54,.18,.042,.27,rubber)
   }
   if(!flat||g.legacyBack)box(stage,0,.91,8.51,f.w*.63,.067,.135,amber)
   const t=Math.tan(rad(camera.fov*.5)),asp=width/height
   const reach=max((f.w+.24)/(2*t*asp*(width<690?.91:width<1030?.49:.57)),(f.h+.3)/(2*t*(width<690?.43:.71)))+.22
   setCam(aim.clone().addScaledVector(V(.12,.22,1),reach),aim,width<1030?.20:.155)
  }else{
   f.b.position.copy(f.place);stage.add(f.b)
   frame=surface(stage,f)
   if(lower){
    for(const q of clips(p,g.pick,g.built,g.pickModel))if(q.kind!=='end')frame.add(part(q))
    // Reveal the rail pivots through the lower glass on inclined mounts.
    const cutaway=p.tilt!==90
    panel(frame,f.a,false,cutaway)
    if(cutaway){
     const pane=box(frame,0,0,.011,f.w-.026,f.h-.026,.006,ghostMat)
     pane.castShadow=false
    }
   }else if(wall){
    // Isolate the previously fitted module in a cutaway while accessing its wall leg.
    if(g.bolt==null){
     const xray=box(frame,0,0,0,f.w,f.h,f.a.th,ghostMat);xray.castShadow=false
     rectangle(frame,f.w,f.h,gold,.013)
    }
     if(g.bolt==null)for(const k of clips(p,g.pick,g.built,g.pickModel))frame.add(part(k))
   }else if(flat){
    // Cut through the glazing for the four mounting holes. The frame, ballast
    // and supports stay in place until the rear connection is inspected.
    panel(frame,f.a,false,true)
    const pane=box(frame,0,0,.011,f.w-.026,f.h-.026,.006,ghostMat);pane.castShadow=false
   }else mountPanel(stage,f)
   const gaze=f.normal.clone().add(V(wall?.58:.19,wall?.04:.14,.12)).normalize()
   const reach=fit(rail.pitch?3.29:flat?2.79:wall?2.45:2.08)
   setCam(f.center.clone().addScaledVector(gaze,reach),f.center,off)
  }
  frame.updateWorldMatrix(true,false)
  let bolt
  tasks.forEach((q,i)=>{
   const atPoint=frame.localToWorld(V(q.x,q.y,q.z))
   if(i===g.bolt&&['end','mid'].includes(q.kind)&&g.fitting!==q.kind)return
   if(g.fixed.includes(i)||i===g.bolt){
    let o=part(q);frame.add(o)
    if(i===g.bolt)bolt=o
   }else if(!at)dot(i+1,atPoint,partName(q)+' · '+(i+1),true)
  })
  if(!at)return
  const Q=frame.getWorldQuaternion(new T.Quaternion())
  const tip=frame.localToWorld(V(at.x,at.y,at.z))
  const axis=V(...(at.direction||[0,0,1])).applyQuaternion(Q).normalize()
  const isBand=at.kind==='strap',near=at.kind==='end'||at.kind==='mid'
  // Look across the flange, with the bit at the axis of the screw. No panel face fasteners.
  const away=at.rail?V(at.side*.85,.29,.45):at.kind==='brace'?V(at.side*.56,.28,.81):axis.clone().multiplyScalar(.69).add(wall?V(at.side*.30,.65,.18):V(at.side*.71,.28,.18)).normalize()
  const reach=fit(isBand?.41:near?.43:.51)*(width<690&&!near?1.13:1)
  let aim=tip.clone().addScaledVector(axis,.009)
  setCam(tip.clone().addScaledVector(away,reach),aim,off)
  if(near&&g.fitting!==at.kind){
   // First show the open joint. The bridge and screw appear only after choosing the correct clamp.
   let marker=new T.Mesh(new T.TorusGeometry(.033,.0017,8,36),gold)
   marker.geometry.userData.transient=true;marker.position.copy(tip);marker.quaternion.copy(Q);stage.add(marker)
   return
  }
  activeTool=isBand?hand(stage,1):tool(stage,at.kind==='anchor')
  activeTool.quaternion.setFromUnitVectors(axisZ,axis)
  activeTool.rotateZ(at.side<0?.29:-.32)
  activeTool.scale.setScalar(isBand?.98:.84)
  if(isBand){
   const pinch=activeTool.getObjectByName('pinch').position.clone().multiplyScalar(.98)
   const pull=axis.clone().addScaledVector(axisX,.81).normalize()
   const tail=box(stage,0,0,0,.009,.0016,1,iron)
   tail.quaternion.setFromUnitVectors(axisZ,pull)
   fx={kind:'strap',pinch,tip,pull,tail,initialTool:activeTool.quaternion.clone()}
  }else fx={kind:'fix',drive:driverContact(stage,activeTool,bolt,at.kind,tip,axis)}
 }
 function prepareScene(g,off){
  const a=preparation(g),p=g.plan,k=a.q,fields=new Map()
  const near=g.prep.focus,driver=k.kind==='joints'&&!k.splice&&near
  for(const i of a.slots){
   const f=slot(i,p.layout[i].model,{progress:a.done[i]})
   f.b.position.copy(f.place);stage.add(f.b);fields.set(i,f)
  }
  const f=fields.get(k.i),piece=group(stage,...f.place.toArray())
  const seats=[],motions=[]
  for(const item of a.remainingHooks??(k.mate?[k,k.mate]:[k])){
   const at=fields.get(item.i),mesh=slot(item.i,at.a.id,{only:{kind:item.kind,index:item.index},looseHead:driver}).b
   mesh.position.subVectors(at.place,f.place);piece.add(mesh)
   if(a.remainingHooks)motions.push(hookMotion(mesh,at.normal))
   for(const seat of item.seats||[])seats.push(V(...seat).applyAxisAngle(Y,at.yaw).add(at.place))
  }
  const pin=V(k.x,k.y,k.z).applyAxisAngle(Y,f.yaw).add(f.place)
  if(k.mate){
   const end=fields.get(k.mate.i)
   pin.lerp(V(k.mate.x,k.mate.y,k.mate.z).applyAxisAngle(Y,end.yaw).add(end.place),.5)
  }
  const axis=rail.pitch?f.normal:Y.clone()
  const big=['rails','stands'].includes(k.kind),stone=k.kind==='stones'
  const liftHeight=k.kind==='joints'?.095:big?.37:stone?.29:k.kind==='leads'?0:.217
  const side=V(f.yaw?-.17:.15,0,.065).applyAxisAngle(Y,f.yaw)
  const ring=new T.Mesh(new T.TorusGeometry(big?.068:.043,.0035,8,36),gold)
  ring.geometry.userData.transient=true;ring.position.copy(pin).addScaledVector(axis,.009)
  ring.quaternion.setFromUnitVectors(axisZ,axis);stage.add(ring)
  dot(1,pin.clone().addScaledVector(axis,-.005),a.verb,true)
  const tag=spotDefs.at(-1).el
  tag.textContent='↓';tag.classList.add('landmark')
  if(!near)tag.classList.add('offsetTarget')
  if(near&&stone)spotDefs.at(-1).location.copy(pin).addScaledVector(axis,liftHeight).add(side)
  const gaze=near?pin.clone().addScaledVector(axis,liftHeight*.5):fields.get(a.slots[0]).center.clone().lerp(fields.get(a.slots.at(-1)).center,.5)
  if(near&&motions.length)gaze.addScaledVector(rail.up,.134).addScaledVector(axis,-.047)
  let dir=rail.pitch?V(.16,.76,.76):V(.72,.86,.92).applyAxisAngle(Y,f.yaw)
  if(near&&!motions.length)dir=rail.pitch?V(.62,.44,.74):V(.45,.68,.77).applyAxisAngle(Y,f.yaw)
  const span=a.slots.reduce((r,i)=>r+fields.get(i).w,0)
  const asp=width/height,aperture=2*Math.tan(rad(camera.fov*.5))
  const dist=max((span+.53)/(asp*aperture*(width<690?.91:width<1030?.49:.56)),(f.h+.38)/(aperture*(width<690?.45:.76)))+.36
  if(near&&stone)dir=V(.07,.87,.82).applyAxisAngle(Y,f.yaw)
  const reach=near?fit(k.mate?3.53:big?2.29:k.kind==='leads'?1.45:motions.length?1.33:stone?.93:.83):dist
  const distance=near&&motions.length&&width<690?min(reach,2.1):reach
  if(near&&motions.length)dir=hookView(axis,gaze,atelier.props,distance)
  setCam(gaze.clone().addScaledVector(dir.normalize(),distance),gaze,width<690?0:width<1030?.205:.157)
  const grips=[],guides=seats.map(seat=>landingGuide(stage,seat,axis))
  let drive
  if(driver){
   activeTool=tool(stage)
   activeTool.quaternion.setFromUnitVectors(axisZ,axis);activeTool.rotateZ(-.32)
   activeTool.scale.setScalar(.87)
   const bolt=makeFastener({site:'pitch',id:'adapter',kind:'bolt',axis:1,direction:[0,0,1],gauge:.004},{atOrigin:true})
   bolt.quaternion.setFromUnitVectors(axisZ,axis);stage.add(bolt)
   drive=driverContact(stage,activeTool,bolt,'bolt',pin,axis)
  }
  if(stone&&near){
   for(const sign of [-1,1]){
    const grip=hand(piece,sign,true)
    grip.rotation.order='YXZ';grip.rotation.y=f.yaw;grip.rotation.x=-1.16
    grip.position.copy(pin).sub(f.place).add(V(sign*.156,.024,.067).applyAxisAngle(Y,f.yaw))
    grips.push({grip,sign,rest:grip.position.clone(),yaw:f.yaw})
   }
  }
  // Pay the cable out on its actual route instead of sliding a rigid
  // loop through the lower rail. Only the moving pair gets a cut plane.
  let payout
  if(k.kind==='leads'){
   const clip=new T.Plane(V(0,1,0).applyQuaternion(f.Q))
   const mats=[]
   renderer.localClippingEnabled=true
   piece.traverse(obj=>{
    if(!obj.isMesh)return
    obj.material=obj.material.clone();mats.push(obj.material)
    obj.material.clippingPlanes=[clip];obj.material.clipShadows=true
   })
   payout={clip,mats,f}
   side.set(0,0,0)
  }
  fx={kind:'part',piece,origin:f.place,axis,side:side.multiplyScalar(k.kind==='joints'?.2:1),height:liftHeight,ring,tag,stone,pin,drive,grips,payout,guides,shift:V(),motions}
 }
 function shipment(t,opened){
  if(!fx?.truck)return
  let viewport
  if(t>.9){
   const card=document.querySelector('#ui .unload')?.getBoundingClientRect()
   const header=document.querySelector('#ui header')?.getBoundingClientRect()
   const stacked=card?card.width>width*.69:width<690&&height>width
   const inset=stacked?0:card?.right??min(width*.52,max(332,width*.327))
   const edge=stacked?card?.top??height*.55:height
   viewport=[(inset+14)/width,((header?.bottom??66)+13)/height,1-14/width,(edge-14)/height]
  }
  const shot=fx.truck.pose(t,opened,camera.aspect,camera.fov,viewport)
  const a=shot.target
  pose.copy(shot.eye)
  target.copy(a)
  viewH=shot.shiftX??0;viewV=shot.shiftY??(width<690?.062:.026)
  if(t<1||!fx.inspection||reducedMotion.matches){
   camPos.copy(pose);look.copy(target)
   shiftX=viewH;shiftY=viewV;tr=0
  }else tr=.8
  fx.inspection=t===1
  sun.target.position.copy(a);sun.position.copy(fx.light).sub(fx.focus).add(a)
  invalidate()
 }
 function optimizerFrame(){
  const card=document.querySelector('#ui .dock.run.tigo')
  if(fx.card===card)return
  fx.card=card
  setCam(...optimizerCamera(fx.detail,width,height,camera.fov,card?.getBoundingClientRect(),
   document.querySelector('#ui header')?.getBoundingClientRect().bottom))
  camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV;tr=0;demand=true
 }
 function retrofitFrame(){
  if(!fx?.retrofit)return
  const order=game.retrofit?.order
  if(!order)return
  const card=document.querySelector('#ui .rt-work, #ui .ac-station[data-retrofit-screen]')
  if(card!==fx.card||fx.step!==order.phase||fx.width!==width||fx.height!==height){
   fx.card=card;fx.step=order.phase;fx.width=width;fx.height=height
   const bounds=card?.getBoundingClientRect(),ac=!!card?.hasAttribute('data-ac')
   const aside=ac&&bounds.left>width*.32&&bounds.right>width*.9
   const centered=ac&&!aside&&bounds.bottom<height*.91
   const bottom=aside?height:centered?height*.8:bounds?.top??height*.8
   const top=document.querySelector('#ui header')?.getBoundingClientRect().bottom??64
   const y0=Math.min(.33,(top+9)/height)
   fx.safe=[.025,y0,aside?(bounds.left-14)/width:.975,Math.max(ac?y0+.14:.43,(bottom-12)/height)]
  }
  const dx=fx.lane.apply(order.phase,fx.retrofit.root)
  const shot=fx.retrofit.update(game,camera.aspect,camera.fov,fx.safe)
  pose.copy(shot.eye);target.copy(shot.target)
  pose.x+=dx;target.x+=dx
  camPos.copy(pose);look.copy(target)
  shiftX=viewH=shot.shiftX??0;shiftY=viewV=shot.shiftY??0
  tr=0
  sun.target.position.copy(target);sun.position.copy(fx.light).sub(fx.focus).add(target)
  invalidate()
 }
 let planning=null,deviceDisplay=null,operatingPlant=null,indoorWork=null,yardLoom=null
 function devicePreview(m,change){
  const proposal=change?swapPreview(game,change):null
  const installed=game.retrofitScreen==='done'
  const deviceModel=proposal&&installedDevice(proposal)
  if(proposal)m=installedPose(proposal,atelier.faces,deviceModel).pose
  const face=m.f.id,inside=indoors(face)
  const cut=inside||face==='railIn'||face==='balcony'||face==='wall'&&rail.bars
  const hidden=[]
  function hide(node){if(node?.visible){hidden.push(node);node.visible=false}}
  let room,preview
  if(proposal){
   hide(operatingPlant)
   if(renderer.diagram&&change.kind==='pack')stage.userData.maxPreview=m
   else preview=equipmentInstance(stage,m,deviceModel,proposal.loc===0)
  }
  if(inside||face==='railIn')hide(rail.residence)
  if(inside){
   hide(rail.deck)
   hide(rail.acSocket)
   hide(atelier.scenery)
   room=group(stage)
   equipmentStorey(room,game.plan,atelier.faces[face],game.operation)
   indoorWork=indoorSightline(room)
  }
  if(cut){
   if(face==='wall')hide(rail.deck)
   hide(rail.bars)
   hide(stage.getObjectByName('Anlage · Module'))
  }
  const target=m.center.clone()
  // Keep the display in sight when the player turns a cabinet indoors.
  // For an outdoor MAX quote show the service side and rear supports.
  const side=inside?.13:change?.kind==='pack'?1.42:.43
  const back=m.facing.clone().multiplyScalar(inside?.48:1)
   .addScaledVector(m.right,side).addScaledVector(m.up,inside?1:.39).normalize()
  const {width:w,height:h,depth:d}=m.size
  return {update(_,selected,[x0,y0,x1,y1],camera){
   const half=Math.tan(rad(camera.fov*.5))
   const margin=installed?.49:.16
   const span=max((w+.46*d+margin)/max(.08,(x1-x0)*camera.aspect),(h+.42*d+margin)/max(.08,y1-y0))
   const eye=target.clone().addScaledVector(back,span*.63/half+.54*d)
   return {eye,target,shiftX:(x0+x1-1)/2,shiftY:(1-y0-y1)/2}
  },dispose(){
   for(const node of hidden)node.visible=true
   if(stage?.userData.maxPreview===m)delete stage.userData.maxPreview
   if(preview){preview.removeFromParent();clean(preview)}
   if(room){indoorWork=null;room.removeFromParent();clean(room)}
  }}
 }
 let storageBay=null,balconyDC=null
 function storagePreview(id,packs){
  const temp=!storageBay||game.plan.acPacks!==packs,unit=acCabinet(id,packs)
  const location=acLocation(game,id,atelier.pose,atelier.faces,loom,packs)
  if(!location)return devicePreview(atelier.pose)
  const station=temp?acStation(stage,unit,location):storageBay
  if(temp)station.show(1,0)
  const hidden=[]
  if(temp&&storageBay?.work.visible){hidden.push(storageBay.work);storageBay.work.visible=false}
  if(location.face==='balcony')for(const node of [rail.bars,stage.getObjectByName('Anlage · Module'),balconyDC]){
   if(node?.visible){hidden.push(node);node.visible=false}
  }
  const focus=station.bounds.getCenter(V()),extent=station.bounds.getSize(V())
  return {update(_,selected,[x0,y0,x1,y1],camera){
   const span=max((extent.x+.39*extent.z)/max(.08,(x1-x0)*camera.aspect),(extent.y+.30*extent.z)/max(.08,y1-y0))
   const eye=focus.clone().addScaledVector(V(id==='sbmaxac'?.47:-.47,.36,1).normalize(),span*.57/Math.tan(rad(camera.fov*.5))+.42*extent.z)
   return {eye,target:focus,shiftX:(x0+x1-1)/2,shiftY:(1-y0-y1)/2}
  },dispose(){
   for(const node of hidden)node.visible=true
   if(temp)station.dispose()
  }}
 }
 function retrofitEquipment(viewport){
  const q=game?.retrofitChoice
  const swap=game?.retrofitScreen==='review'&&q?.kind==='swap'&&q.ok&&q.anchor?q:null
  const maxPack=game?.retrofitScreen==='review'&&q?.kind==='pack'&&q.dev==='sbmax'&&q.ok&&q.installedAt?q:null
  const storage=game?.retrofitScreen==='review'&&q?.kind==='ac'?q.acStorage:game?.retrofitScreen==='done'&&game.retrofit?.history?.at(-1)?.kind==='ac'?game.plan.acStorage:null
  const acPacks=game?.retrofitScreen==='review'?q?.acPacks:game?.plan.acPacks
  if(viewport&&atelier.pose)retrofitPreview({equipment:true,swap,maxPack,storage,acPacks},0,viewport)
  else if(planning?.equipment)retrofitPreview(null)
 }
 function retrofitPreview(draft,selected=draft?.selected??0,viewport=[.03,.12,.97,.78]){
  const key=draft?.completed?'installed/'+draft.site:draft?.storage?'ac/'+draft.storage+'/'+(draft.acPacks??0):
   draft?.maxPack?['max',draft.maxPack.quantity,draft.maxPack.location].join('/'):
   draft?.swap?['swap',draft.swap.id,draft.swap.location,draft.swap.extraPack,draft.swap.extraPacks].join('/'):draft?.equipment?'equipment':draft?.slots?.length?[draft.site,draft.model,draft.slots.length].join('/'):null
  if(planning&&key!==planning.key){
   const saved=planning
   planning=null
   yardLoom?.restore()
   saved.rig.dispose()
   if(saved.fence)saved.fence.visible=saved.visible
   pose.copy(saved.eye);target.copy(saved.focus)
   viewH=saved.x;viewV=saved.y
   ;[rotX,rotY,panX,panY,zoom]=saved.orbit
   tr=.55;invalidate()
  }
  if(!key||!game||stageCode!=='operation'||refreshRoom||fx?.retrofit)return
  if(!planning){
   const fence=scene.getObjectByName('streetFence')
   const rig=draft.storage?storagePreview(draft.storage,draft.acPacks):draft.equipment?devicePreview(atelier.pose,draft.swap||draft.maxPack):pvPreview(stage,game.plan,draft,acPaving(game))
   planning={key,rig,equipment:!!draft.equipment,eye:pose.clone(),focus:target.clone(),
     x:viewH,y:viewV,orbit:[rotX,rotY,panX,panY,zoom],fence,visible:fence?.visible}
   if(fence&&draft.site==='fence')fence.visible=true
   rotX=rotY=panX=panY=0;zoom=1
  }
  const view=planning.rig.update(draft,selected,viewport,camera,height)
  if(draft.completed&&draft.site==='garden')planning.frontZ=view.frontZ
  pose.copy(view.eye);target.copy(view.target)
  camPos.copy(pose);look.copy(target)
  viewH=shiftX=view.shiftX;viewV=shiftY=view.shiftY
  tr=0
  travelView=null;fp=false
  invalidate()
 }
 // The editor previews a draft. Reuse the assembled façade while keeping
 // the cutaway, camera and all temporary visibility changes out of the game.
 let houseEdit=null
 const houseResolution=housePreviewResolution(renderer,()=>{demand=true})
 function previewHouse(p,floor,index,viewport){
  if(houseEdit){
   for(const node of houseEdit.hidden)node.visible=true
   houseEdit.hidden.length=0
   scene.background=houseEdit.background
   clean(houseEdit.room)
  }
  if(!p||!rail?.wx){
   if(!houseEdit)return
   const saved=houseEdit
   houseEdit=null
   houseResolution.reset()
   saved.room.removeFromParent()
   delete stage.userData.housePreview
   rail?.wx?.cladding(game.plan.facade,game.plan.houseDesign?.finish)
   setCam(saved.eye,saved.focus,saved.x,saved.y)
   ;[rotX,rotY,panX,panY,zoom]=saved.orbit
   camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV
   tr=0;invalidate()
   return
  }
  if(!houseEdit)houseEdit={room:group(scene),background:scene.background,hidden:[],
   eye:pose.clone(),focus:target.clone(),x:viewH,y:viewV,orbit:[rotX,rotY,panX,panY,zoom]}
  const level=Number.isInteger(floor)&&floor>=0?floor:-1
  const hide=node=>{if(node?.visible){houseEdit.hidden.push(node);node.visible=false}}
  let inside=null
  if(level>=0){
   for(const node of scene.children)if(node!==houseEdit.room&&(node.isGroup||node.isMesh))hide(node)
   scene.background=new T.Color(0x293f4d)
   inside=makeHouseInterior(houseEdit.room,p,level,index)
  }else{
   hide(kit);hide(stage)
   for(const name of ['villageBelt','gardenTrees','streetFence','gardenBoundary'])hide(scene.getObjectByName(name))
   rail.wx.cladding(p.facade,p.houseDesign?.finish)
  }
  if(level!==stage.userData.housePreview?.floor){rotX=rotY=panX=panY=0;zoom=1;houseResolution.motion()}
  stage.userData.housePreview={p,floor:level,index,viewport,room:houseEdit.room}
  const view=houseView(rail.wx,inside,viewport,camera,p.id==='balcony'?deckDepth(p):0)
  setCam(view.eye,view.center,view.x,view.y)
  camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV
  tr=0;travelView=null;fp=false;invalidate()
 }
 let outdoor=null
 const freeOrbit=()=>!!outdoor&&!planning&&!game.retrofitScreen&&!game.operation.phone
 function runCamera(key){
  if(!freeOrbit())return
  if(key==='pan'){outdoor.pan=!outdoor.pan;return}
  if(key==='in'||key==='out'){
   scale(key==='in'?.8:1.25,width/2-(camera.view?.offsetX||0),height/2-(camera.view?.offsetY||0),0,0)
   return
  }
  if(!['overview','top','panels'].includes(key))return
  const shot=key==='overview'?outdoor.overview:runShot(key,outdoor.frames,rail.wx,runWindow(width,height,camera.fov))
  if(!shot)return
  outdoor.view=key
  setCam(...shot)
  recenter()
 }
 let parkModel=null
 function parkFrame(){
  const layout=stage.userData.park
  if(!layout)return
  if(layout.view!==(game.parkView||0)){
   layout.view=game.parkView||0
   rotX=rotY=panX=panY=0;zoom=1
  }
  layout.viewport=parkViewport(game)
  setCam(...parkShot(layout,layout.viewport,camera))
  camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV;tr=0
  demand=true
 }
 function updateSurroundings(p,ph,r,customLot){
  const neighbourhood=p.scenery?.some(item=>item.kind==='house'&&(ph==='scenery'||Math.hypot(item.x,item.z)+6*item.scale>42))
  scene.getObjectByName('rollingFields')?.userData.expand(neighbourhood)
  setSurroundings(scene,{free:p.street===false&&ph!=='delivery',park:p.id==='park',fence:p.id==='fence'||p.layout.some(s=>s.site==='fence'),houseDepth:r.wx?.extent||0,custom:customLot})
 }
 function setPhase(g,mode='play',snap=false){
  if(game!==g||stageCode!=='align'||g.phase!=='align'||mode!=='play')alignView=false
  walkBlend=null
  if(houseEdit)previewHouse(null)
  if(planning)retrofitPreview(null)
  const farm=mode==='play'&&g.phase==='park'&&g.plan.id==='park'&&g.farm
  const nextPark=farm&&parkLayout(farm,mod(g.plan.model),g.plan.tilt,g.parkView||0)
  const priorPark=stage.userData.park
  if(priorPark&&nextPark?.key===priorPark.key&&game===g){
   parkFrame()
   return
  }
  if(priorPark){
   parkModel?.dispose();parkModel=null;delete stage.userData.park
   root.visible=true
   const land=scene.getObjectByName('rollingFields')?.parent
   if(land)land.visible=true
  }
  const previous=game===g?outdoor:null
  const orbit=previous?[rotX,rotY,panX*width/previous.width,panY*height/previous.height,zoom]:null
  outdoor=null
  // The cutaway already switches between delivery and installation. Avoid
  // rebuilding the truck, house, materials and wire curves at every step.
  if(game===g&&mode==='play'&&g.phase==='operation'&&!g.recreate&&fx?.retrofit&&
     fx.order===g.retrofit?.order&&fx.step!==fx.order.phase&&fx.order.phase!=='unread'){
   retrofitFrame()
   return
  }
  const moving=game===g&&!fp&&!home&&mode==='play'&&!reducedMotion.matches&&
   workViews.has(stageCode)&&workViews.has(g.phase)
  travelView=null
  if(moving&&camera.view){
   camPos.copy(camera.position)
   shiftX=-camera.view.offsetX/width;shiftY=camera.view.offsetY/height
  }
  clearTimeout(still)
  if(tap?.survey)tap=null
  if(stageCode==='photo'&&g.phase!=='photo')releaseOptics()
  const wasDelivering=stageCode==='delivery'
  const upgrade=g.phase==='operation'&&g.retrofit?.order&&g.retrofit.order.phase!=='unread'
  const addingPV=upgrade&&g.retrofit.order.kind==='panel'
  const addingAC=upgrade&&g.retrofit.order.kind==='ac'
  const swapping=upgrade&&g.retrofit.order.kind==='swap'
  const addedSite=addingPV&&(g.retrofit.order.site??g.retrofit.order.slots?.[0]?.site)
  const unloading=upgrade||g.phase==='delivery'
  if(fx?.retrofit){
   fx.lane.restore()
   fx.retrofit.dispose()
   sun.position.copy(fx.light);sun.target.position.copy(fx.focus)
  }
  game=g;stageCode=g.phase;home=mode!=='play';const p=g.plan,ph=g.phase;ensure(p)
  const living=!upgrade&&ph==='operation'&&g.operation.view==='inside'
  deviceDisplay?.(null)
  deviceDisplay=null
  operatingPlant=null
  storageBay=null
  balconyDC=null
  yardLoom=null
  indoorWork=null
  if(living&&refreshRoom)override=true
  refreshRoom=null
  const livePlot=ph==='scenery'&&g.plotReturn==='operation'
  if(home||living||upgrade||!livePlot&&!['day','photo','operation'].includes(ph))clock?.reset()
  else clock?.reframe()
  if(wasDelivering&&sun&&fx?.light) {
   sun.position.copy(fx.light);sun.target.position.copy(fx.focus)
  }
  fx?.truck?.dispose?.()
  const free=(!p.career||p.flow)&&!g.demo&&!['home','menu'].includes(ph)
  // Unloading only changes visibility below. Keep the house and staged parts alive.
  const shape=[free,p.houseType,p.houseHeight,p.houseWidth,p.houseDepth,p.houseRoof,p.housePitch,p.facade,p.unitBalcony,!!p.houseDesign,
   p.street,p.id,JSON.stringify(p.houseDesign?.outlet??null),p.width,p.depth,p.tilt,p.count,p.model,...p.layout.map(x=>(x.site||p.id)+'/'+x.model)].join('|')
  if(config!==shape||g.recreate){
   roofWork?.dispose();roofWork=null
   create(p,free);config=shape;g.recreate=false
  }
  if(fx?.payout){
   for(const material of fx.payout.mats)material.dispose()
   renderer.localClippingEnabled=false
  }
  clean(stage);clean(kit);fx=null;activeTool=null;holdProgress=0;spotDefs=[];tapLayer.replaceChildren();if(!override){rotX=rotY=panX=panY=0;zoom=1}override=false
  fp=false;let r=rail
  if(roofWork)roofWork.invalidate()
  else if(r.pitch||addedSite==='pitch'||p.layout.some(e=>e.site==='pitch'))roofWork=roofWorkshop(r.residence,stage,wood)
  const customLot=livePlot||ph==='operation'&&!living&&p.scenery?.some(item=>item.face==='ground')
  updateSurroundings(p,ph,r,customLot)
  if(r.wx)r.wx.cladding(p.facade,p.houseDesign?.finish)
  if(r.patio)r.patio.visible=!unloading||addingPV||addingAC
  if(!living&&p.id!=='garden'&&(addedSite==='garden'||p.layout.some(x=>x.site==='garden')))addGarden(stage,p,acPaving(g))
  if(addedSite==='fence'){
   const fence=scene.getObjectByName('streetFence')
   if(fence)fence.visible=true
  }
  atelier.prepare(g,r,!farm&&(free||livePlot||p.liveScenery===true)&&(!unloading||addingPV||addingAC||swapping)&&!living)
  loom=null;trackLine=null;proposal=null;study=null
  if(farm){
   root.visible=false
   const land=scene.getObjectByName('rollingFields')?.parent
   if(land)land.visible=false
   optics=null
   stage.userData.park=nextPark
   if(!renderer.diagram)parkModel=makeParkScene(stage,nextPark)
   parkFrame();invalidate()
   return
  }
  if(ph==='deviceXY'){
   const starts=p.layout.map((e,i)=>slotFrame(i,g.built[i]?.model||e.model).at(.05,-.2,-.032))
   study=placementStudy(g.swapLocation?liveLayout(g):p,atelier.faces,atelier.installed,r.wx,starts,r.ac.clone(),swapSurvey(g,atelier.faces))
  }
  const idx=g.index||0,slotId=g.pick??0,off=width<690?0:width<1030?.197:.123
  let showAccess=!home&&['access','ladder','climb','slot','model','rack','lift','align','install','fix','wallAnchor','brace'].includes(ph)&&r.ladder
  if(r.sc){
   r.sc.a.visible=showAccess
   r.sc.l.visible=showAccess&&ph!=='access'&&(ph!=='ladder'||g.ladder===3)
  }
  if(r.guard)r.guard.visible=showAccess
  r.staging.visible=!home&&['climb','safety','access','ladder','slot','model','rack','install','lift'].includes(ph)
  r.stock.forEach((v,i)=>{v.visible=i<p.count-g.built.filter(Boolean).length-(['align','fix','lift'].includes(ph)?1:0)})
  const modules=group(stage),glazing=[],floorPanels=[],installedPlan=installationPlan(g)
  modules.name='Anlage · Module'
  if(ph!=='layout'&&!living&&!(ph==='scenery'&&g.plotReturn==='plan'&&!g.adjusting))for(let i=0;i<p.count;i++)if(home&&!(ph==='plan'&&!g.specs)||ph==='scenery'||ph==='photo'||g.built[i]){
   if(upgrade&&['garden','park'].includes(p.layout[i].site??p.id))floorPanels[i]={node:group(modules),also:[]}
   glazing.push(build(floorPanels[i]?.node||modules,i,g.built[i]?.model||p.layout[i].model,true,installedPlan))
  }
  const blockers=floorPanels.filter(Boolean)
  optics=!home&&(ph==='photo'||ph==='summary')&&!(p.id==='park'&&g.rows>1)?sheetPlane(glazing):null
  if(!home&&rail.pitch&&!['layout','scenery','photo'].includes(ph)){
   for(let j=0;j<p.count;j++){
    if(g.built[j]||j===g.pick&&ph!=='rack')continue
    if(g.railReady?.[j])build(stage,j,p.layout[j].model,false)
   }
  }
  const m=atelier.pose,dpos=m?.center
  r.wx?.clearBorder?.(living?null:m)
  let retrofitUnit=null
  const oldStrings=addingPV&&g.retrofit.order.cablesAfter?group(stage):null
  const wiringDevice=ph==='wire'&&g.assemblyDevice&&!g.readyAC
  if(m&&!home&&(!upgrade||addingPV||addingAC)&&ph!=='deviceXY'&&!living){
   const d=atelier.installed
   const ground=(addingPV||addingAC)&&m.f.id==='ground'
   const plant=ph==='operation'&&!upgrade?(operatingPlant=group(stage)):ground?group(stage):stage
   const body=ground?group(plant):plant
   // Only the initial terminal close-up cuts away the mounting hardware.
   // New panel runs use a highlighted wire and keep the installed support.
   const support=wiringDevice&&(m.size.rearPorts||m.size.sidePorts||m.size.mc4)?group(body):null
   if(support)support.visible=false
   const appliance=equipmentInstance(body,m,d,g.loc===0,support)
   if(addingPV)retrofitUnit=appliance
   if(ground)blockers.push({node:plant,body,also:oldStrings?[oldStrings]:[]})
   if(ph==='operation'&&g.operation)deviceDisplay=installedDisplay(appliance,retrofitCapacity(g))
   const start=p.layout.map((e,i)=>(glazing.length===p.count?glazing[i]:slotFrame(i,g.built[i]?.model||e.model)).at(.05,-.2,-.032))
   loom=wiring(g,r.wx,start,r.ac.clone(),m,{face:m.f.id},d)
   if(ph!=='wirePlan'){
    const yard=ph==='operation'&&!upgrade&&p.id==='garden'?[]:null
    const installed=ph==='operation'&&!upgrade&&!renderer.diagram&&
     ['pitch','flat','balcony'].includes(p.id)&&p.count<=4&&m.size.battery?{links:[]}:null
    if(yard&&!renderer.diagram)yardLoom=gardenOverview(g,m,true)
    // Hide the same foreground layer as the panels during an AC close-up.
    // Both the grid lead and the installed inverter remain visible.
    if(ph==='operation'&&p.id==='balcony'&&(addingAC||!upgrade))balconyDC=group(plant)
    const dc=balconyDC||oldStrings||plant
    for(let i=0;i<p.count;i++)if(g.cables?.[i]&&(ph!=='route'||i!==g.activeCable)){
     const panel=floorPanels[i],parent=panel?group(dc):dc
     if(panel)panel.also.push(parent)
     routeInk(parent,loom.run(i),i,false,yard,installed||yardLoom)
    }
    const trace=groundTrace(plant,yard)
    const grid=installed||(yardLoom?{links:[]}:null)
    if(g.ac||g.readyAC&&['wire','order'].includes(ph))routeInk(plant,loom.run('ac'),'ac',!g.ac,null,grid)
    if(installed)commissionRuns(g,m,installed.links,glazing)
    if(yardLoom){
     yardLoom.commission(trace,glazing,appliance,grid.links[0])
     if(reportConflict){
      const notice=manualGardenConflict(g,yardLoom.links,glazing,grid.links[0])
      if(notice&&lastConflict.get(g)!==notice)reportConflict(notice)
      if(notice)lastConflict.set(g,notice)
      else lastConflict.delete(g)
     }
    }
   }
  }
  if(m&&!home&&ph==='operation'&&!living&&!addingAC&&independentAC(p.acStorage)){
   const unit=acCabinet(p.acStorage,p.acPacks)
   const location=acLocation(g,p.acStorage,m,atelier.faces,loom)
   if(location){
    storageBay=acStation(stage,unit,location)
    storageBay.show()
    deviceDisplay=installedDisplay(unit,retrofitCapacity(g))
    if(upgrade)blockers.push({node:storageBay.work})
   }
  }
  const optimizer=!home&&!upgrade&&optimizerDetail(g,glazing)
  if(optimizer){
   fx={kind:'optimizer',detail:optimizer,optimizer:optimizer.scene,inspection:true}
   optimizerFrame()
  }else if(upgrade){
   const site=addingPV||swapping||addingAC?{slot,frames:glazing,outlet:r.ac.clone(),wx:r.wx,oldStrings,retrofitUnit,roofWork,props:atelier.props}:null
   if(addingAC){
    site.acPosition=acLocation(g,g.retrofit.order.acStorage,m,atelier.faces,loom,g.retrofit.order.acPacks)
    site.cutAC=()=>{
     if(site.acPosition.face==='balcony'){
      if(r.bars)r.bars.visible=false
      modules.visible=false
      if(balconyDC)balconyDC.visible=false
     }
    }
   }
   if(swapping){
    let activeFloor,room
    site.cut=(face,rear,approaching)=>{
     const inside=indoors(face)
     atelier.scenery.visible=!inside
     r.acSocket.visible=!inside
     if(activeFloor!==face){
      if(room){indoorWork=null;room.removeFromParent();clean(room);room=null}
      activeFloor=face
      if(inside){
       room=group(stage)
       equipmentStorey(room,p,atelier.faces[face],g.operation)
       indoorWork=indoorSightline(room)
      }
     }
     r.residence.visible=!inside&&!rear&&face!=='railIn'
     if(r.deck)r.deck.visible=!inside
     if(r.bars)r.bars.visible=!!approaching&&!inside
     if(r.patio)r.patio.visible=!inside
     modules.visible=!!approaching&&!inside
    }
   }
   fx={kind:'upgrade',order:g.retrofit.order,retrofit:makeRetrofitScene(stage,g,site),light:sun.position.clone(),focus:sun.target.position.clone()}
   fx.lane=deliveryLane(fx.order,atelier.props,blockers)
   retrofitFrame()
  }else if(living&&p.houseDesign){
   const {center,span,run,refresh,interior}=makeHouseInterior(stage,p,g.operation.level,null,g.operation,(...args)=>dot(...args))
   const floors=Object.values(atelier.faces).filter(f=>indoors(f.id)),paths=[]
   const floor=floors.find(f=>f.level===g.operation.level)
   const unitHere=m&&floor&&m.f.id===floor.id
   if(unitHere){
    const unit=equipmentInstance(interior,m,atelier.installed)
    deviceDisplay=installedDisplay(unit,retrofitCapacity(g))
   }
   if(m&&floor&&(indoors(m.f.id)||indoors(outletWorld(p,r.wx).face))){
    const starts=p.layout.map((s,i)=>pvFrame(p,i,g.built[i]?.model||s.model).at(.05,-.2,-.032))
    const circuit=wiring(g,r.wx,starts,r.ac.clone(),m,{face:m.f.id},atelier.installed)
    for(const i of runIndices()){
     if(i==='ac'?!g.ac:!indoors(m.f.id)||!g.cables?.[i])continue
     const link=circuit.run(i)
     if(link.trunk&&link.branch.slot)continue
     if((link.trunk??link).available)paths.push((link.trunk??link).pts)
     for(const run of storeyRuns(link.trunk??link,floor,r.wx.floorRise)){
      const cable=routeInk(interior,run,i)
      // On a whole-floor view the physical sleeve can be subpixel.
      // Preserve a continuous trace behind furniture and walls via depth testing.
      if(!renderer.diagram)for(const points of cable?.hiACPaths||[run.pts]){
       const geometry=new T.BufferGeometry().setFromPoints(points)
       geometry.userData.transient=true
       interior.add(new T.Line(geometry,roomWire))
      }
     }
    }
   }
   reserveInstallation(g.operation.home,floors,m,paths,r.wx.floorRise)
   refreshRoom=refresh
   atelier.frameCamera(center,V(.035,1,.62),span+.78,run*.86+2.09,run*.29)
  }else if(living){
   const origin=roomOrigin(p,r,g.operation)
   const span=roomWidth/100,run=roomDepth/100
   showRoom(stage,{width:span,height:run,origin,furnished:g.operation.level??0})
   refreshRoom=furnish(stage,origin,g.operation,(...args)=>g.operation.phone?null:dot(...args),p)
   refreshRoom(1)
   atelier.frameCamera(origin.clone().add(V(0,.72,0)),V(.032,1,.68),span+.78,run*.84+1.55,run*.29)
  }else if(ph==='delivery'){
   fx={kind:'delivery',truck:makeDelivery(stage,g),light:sun.position.clone(),focus:sun.target.position.clone()}
   shipment(g.arrival||0,g.opening||0)
  }else if(customLot&&ph==='operation'){
   atelier.lotCamera(null,g.wide)
  }else if((ph==='plan'&&!g.specs||ph==='dispatch'||ph==='operation')&&r.wx){
   const h=r.wx.dh,d=fit(Math.max(17,r.wx.w*1.6,h*1.95))*(g.wide?1.57:1)
   if(p.houseWidth||p.houseDepth||p.housePitch||p.houseRoof||r.wx.extent>13){
    // The azimuth dial turns the complete plot around this point. Include
    // the ridge and the back of a long house even in a side-on view.
    const {w,extent,peak}=r.wx
    const front=p.id==='fence'?12.4:p.id==='garden'?p.depth+2:p.id==='balcony'?2.4:.8
    const span=Math.hypot(w,extent+front),scale=g.wide?1.48:1
    const aim=V(0,peak*.46,(front-extent)/2)
    atelier.frameCamera(aim,V(g.wide?-.58:.46,.38,.86),span*scale,(peak+.36*span)*scale,span*.28)
   }else if(p.id==='fence')setCam(V(g.wide?-12:8.2,7.6,24),V(2,h*.46,5.1),width<690?0:width<1030?.203:.16,width<690?.22:0)
   else setCam(V(d*(g.wide?-.58:.46),h*.6+d*.38,d*.86),V(0,h*.48,-2.14),width<690?0:width<1030?.203:.16,width<690?.22:0)
  }else if(ph==='arrayShot'){
   // Fit the completed surfaces as one group, including rotated slots.
   const shot=runShot('panels',glazing,r.wx,{width,height,fov:camera.fov,left:0,right:width,top:0,bottom:height})
   if(shot)setCam(...shot)
   const arrivals=glazing.filter(f=>f.pending)
   fx={kind:'arrayShot',age:0,arrivals,focus:arrivals.find(f=>f.pending.motion)}
  }else if((ph==='unitFix'||ph==='cableBench')&&m){
   atelier.closeUnit(m,2.1)
  }else if(ph==='photo'){
   setCam(...viewfinder(g,r,slotFrame,camera,width,height));expose()
  }else if(ph==='layout'){
   editorScene(p,off)
  }else if(ph==='deviceXY'){
   atelier.deviceField()
   if(g.scanFace){
    const el=document.createElement('span')
    el.className='endpoint dragZone'
    el.setAttribute('aria-hidden','true')
    tapLayer.append(el);spotDefs.push({el,location:g.custom})
   }
  }else if(ph==='scenery'){
   atelier.plotScene()
  }else if(ph==='wirePlan'){
   wirePlan()
  }else if(ph==='install'){
   prepareScene(g,off)
  }else if(isFix(ph)){
   fixScene(g,off)
  }else if(ph==='day'&&!home){
   dayCamera(p)
   for(let j=0;j<p.count;j++){
    const f=slotFrame(j,g.built[j].model)
    const el=document.createElement('span')
    el.className='powerPin'+(p.count>12?' compact':'');el.innerHTML='<i>'+(j+1)+'</i><strong id="wpin'+j+'"></strong>'
    tapLayer.append(el);spotDefs.push({el,location:f.at(0,0,.072)})
   }
  }else if(home||['summary','phone','park','report'].includes(ph)){
   overview(home)
   if(ph==='park'||p.id==='park'&&home)setCam(V(10,9,16),V(0,.49,-1),off)
  }else if((ph==='safety'||ph==='access'||ph==='ladder')&&r.ladder){
   fx=accessScene(stage,g,r,dot,width,height)
   setCam(...fx.update(0),off)
  }else if(ph==='safety'){
   setCam(V(7.4,3.8,14),V(0,2.84,.81),off)
  }else if(ph==='climb'){
   let n=min(1,g.step/8),y=.62+n*(r.high-.21),x=r.X
   let l=hand(stage,-1,true),rr=hand(stage,1,true)
   fx={kind:'stairs',l,rr,n}
   for(let [i,h] of [l,rr].entries()){
    const k=min(r.sc.rungs,Math.round((y+.47)/(r.high/r.sc.rungs))+((i+g.step)%2))
    h.rotation.x=.57
    h.position.set(x+(i?.166:-.166),k*r.high/r.sc.rungs-.096,2.932-k*.55/r.sc.rungs);h.scale.setScalar(1.16)}
   setCam(V(x,y+.14,3.86-n*.53),V(x,y+.75,2.31-n*.55),0,.05)
  }else if(['slot','model'].includes(ph)){
   for(let i=0;i<p.count;i++)if(!g.built[i]){
    const f=slotFrame(i,p.layout[i].model);box(stage,...f.center.toArray(),f.w,f.h,.038,ghostMat).quaternion.copy(f.Q)
    if(ph==='slot')dot(i+1,f.at(0,0,.11),'Platz '+(i+1),i===0?false:true)
   }
   overview()
  }else if(['align','lift','rack'].includes(ph)){
   const hooks=p.id==='balcony'&&byBack(p)
   let f=slot(slotId,g.pickModel||p.layout[slotId].model,p.id==='wall'?{anchored:false,braced:false}:hooks?{balconyStage:'carry'}:{})
   let reach=max(f.w,f.h)*1.3,facing=f.normal.clone().multiplyScalar(.78).add(V(.29,.46,.54)).normalize()
   let d=fit(reach)*(width<690?.97:1.22)
   // Keep the near corners of the tilted panel above the bottom controls.
   if(ph==='align'&&rail.pitch&&width>=690)d*=1.17
   if(ph==='rack')facing=V(.65,.39,.66)
   if(rail.site==='wall'||rail.site==='balcony'||rail.site==='fence')facing=V(.52,.21,1)
   setCam(f.center.clone().addScaledVector(facing,d),f.center,off,-.01)
   const preassembled=g.legacyBack||byBack(p)
   if(hooks&&ph!=='rack'){
    const base=slot(slotId,f.a.id,{balconyStage:'rails'})
    base.b.position.copy(base.place);stage.add(base.b)
   }
   if((ph==='lift'||ph==='align')&&preassembled){}else if(ph!=='rack'||g.tool&&!r.pitch){
    f.b.position.copy(f.place);stage.add(f.b)
   }else{box(stage,...f.center.toArray(),f.w,f.h,.027,ghostMat).quaternion.copy(f.Q)}
   if(ph==='lift'){
    const from=hooks?V(0,1.52,8.48):r.ladder?V(r.liftX,.85,4.2):V(-2.32,.42,6.12)
    const panelLift=group(stage,...from.toArray());panel(panelLift,f.a,rail.pitch)
    if(preassembled){const rackHold=group(panelLift);rackHold.rotation.x=-f.rot;f.b.position.set(0,-f.b.userData.centerY,0);f.b.rotation.y=0;rackHold.add(f.b)}
    if(preassembled)for(let q of clips(p,slotId,g.built,f.a.id))if(!hooks||q.kind!=='end')panelLift.add(part(q))
    const height=r.ladder?r.high+1.29:f.center.y+1.45
    let to=r.ladder?V(r.liftX,height,1.37):V(f.center.x+.08,height,f.center.z+.56)
    let sling=group(stage);box(sling,0,-f.h/2,.006,f.w+.038,.079,.13,amber)
    for(let s of [-1,1])box(sling,s*f.w*.38,0,.046,.064,f.h+.064,.035,amber)
    fx={kind:'lift',panelLift,from,to,sling,f,hooks}
    setCam(r.ladder?V(-6.75,r.high*.6+1.2,10.42):V(-4.37,2.7,9.86),r.ladder?V(r.liftX,r.high*.54+1,2.42):V(-.9,1.43,4.45),off)
    if(p.id==='fence')setCam(V(1,5.3,18.3),V(f.center.x*.36,1.25,9.3),off)
    if(hooks)atelier.frameCamera(from.clone().lerp(f.center,.5),V(.96,.39,.62),8.35,Math.abs(from.y-f.center.y)+3.55,1.45)
   }
   if(ph==='align'){
    const m=mountPanel(stage,f)
    if(preassembled){
     const assembly=group(m);assembly.rotation.x=-f.rot;f.b.position.set(0,-f.b.userData.centerY,0);f.b.rotation.y=0;assembly.add(f.b)
     for(let q of clips(p,slotId,g.built,f.a.id))if(!hooks||q.kind!=='end')m.add(part(q))
    }
    const marker=group(stage,...f.at(0,0,.043).toArray());marker.quaternion.copy(f.Q)
    for(let a of [-1,1])for(let b of [-1,1]){box(marker,a*(f.w/2-.112),b*f.h/2,0,.225,.02,.018,laser);box(marker,a*f.w/2,b*(f.h/2-.106),0,.018,.213,.019,laser)}
    if(hooks){
     marker.position.y+=.16
     atelier.frameCamera(f.center.clone().add(V(0,.24,0)),V(.46,.29,1),f.w+.67,f.h+.59,.44)
    }
    fx={kind:'align',m,f,hooks}
   }
  }else if(ph==='device'||ph==='place'){
    setCam(V(3.37,2.44,10),V(0,1.34,.83),off)
    if(ph==='place'){
     if(p.id==='park')atelier.frameCamera(V(.2,.45,Math.max(4.75,2+p.depth*.5+.52)),V(.2,.65,1),6.8,3.41,.7)
     else atelier.frameCamera(V(1.02,1.14,1.32),V(.23,.29,1),8.52,4.18,2.12)
     for(let i=0;i<3;i++){
      if(atelier.quickIssue(i))continue
      const d=atelier.installed,c=fixedAnchor(p,atelier.faces,i,d),pose=atelier.getPose(c)
      const a=box(stage,...pose.center.toArray(),pose.size.width,pose.size.height,pose.size.depth,ghostMat)
      a.quaternion.copy(pose.q);dot(i+1,pose.local(V(0,.22,.11)),presetLabels(p)[i],i===0)
     }
    }
  }else if(ph==='route'){
    routeScene()
  }else if(ph==='wire'||ph==='check'){
    const wide=!g.activeCable&&g.activeCable!==0
    const lead=ph==='wire'&&m&&nextLead(g)
    if(lead){
     deviceLead(m,lead)
    }else if(ph==='wire'&&!g.readyAC&&wide){
     overview()
     if(!g.assemblyDevice&&!device(g.dev).strings&&!groupedInputs(g))g.built.forEach((v,i)=>{if(!g.cables[i])dot(i+1,slotFrame(i,v.model).at(0,-.12,.075),'Modul '+(i+1))})
    }else{
     if(ph==='check'||g.readyAC){
      if(ph==='check')atelier.closeUnit(m,1.7)
      else atelier.wiresCamera(loom.run('ac').pts)
      if(ph==='wire'){
       const movable=g.planning&&!g.receipt&&p.id!=='park'
       dot('AC',r.ac.clone().add(V(0,.13,0)),movable?'AC-Anschluss verschieben':'Übergabepunkt')
      }
     }else{
      atelier.closeUnit(m)
      const d=device(g.dev),units=m.rig?.bundled?m.rig.towers:null
      // Socket picking remains accessible on touch screens, even when
      // a side or rear face is hidden. Leads use the physical terminals.
      const selector=m.size.rearPorts||m.size.sidePorts
      for(const [n,unit] of (units||[null]).entries()){
       const span=Math.min(.306,(unit?.size.width||m.size.width)-.088)
       const centre=unit?unit.at.clone().add(unit.center):V(0,m.size.portY,0)
       const at=(x,y,z)=>m.local(V(centre.x+x,centre.y+y,m.size.front+z))
       for(let j=0;j<(unit?.pv.length??d.ports);j++){
        const id=1+j+(unit?.offset??0)
        const pt=m.rig?.microPair?m.port(id-1):unit?at((j%2-.5)*span*.9,j<2?.093:-.093,.043):
         selector?at((j/(d.ports-1)-.5)*span,0,.043):m.port(j)
        const label=(unit?'Gerät '+(n+1)+' · ':'')+'PV '+(j+1)
        const pin=dot(id,pt,label,!g.cables.includes(id))
        if(unit){
         pin.textContent=j+1
         pin.style.width=pin.style.height=width<690?'22px':'28px'
         pin.style.fontSize=width<690?'12px':'14px'
        }
       }
      }
     }
    }
  }else if(ph==='fault'){
    if(g.fault==='shadow'){
     let f=slot(0,g.built[0].model);box(stage,...f.at(.06,-.01,.04).toArray(),f.w*.34,f.h*.68,.008,0x66552c).quaternion.copy(f.Q)
     setCam(f.at(.57,.32,fit(2.64)),f.center,off);dot('!',f.at(0,0,.131),'Schatten')
    }else{
     atelier.closeUnit(m,1.75)
     const first=m.rig?.first,face=first?first.at.clone().add(first.center):V()
     const h=first?first.size.height-(first.pack?.height||0)*first.packCount:m.size.height
     const status=m.local(V(face.x+(m.size.rearPorts?.109:.065),face.y+
      (m.size.rearPorts?h/2-.032:g.dev==='solix4'?h*.316:g.dev==='solix'?h*.075:.04),m.size.front+.01))
     ball(stage,...status.toArray(),.031,.031,.031,dotMat)
     dot('!',status,'Gerätestatus')
    }
  }else overview()
  // Temporarily lift out the foreground railing in wall and floor edits.
  // Never slice the grass, façade or roof to get the camera through a mesh.
  const cut=atelier.section
  const inside=indoors(cut)?cut:null
  const clearPanels=wiringDevice||ph==='cableBench'||ph==='check'&&g.assemblyDevice
  r.residence.visible=!inside&&!living&&cut!=='railIn'&&!(wiringDevice&&m?.size.rearPorts)
  // Full storeys own their AC symbol. The exterior model must not hang
  // in space when cutting away an upper floor or the entire facade.
  const storeyView=inside&&(ph==='deviceXY'||ph==='route'&&g.floorView)
  r.acSocket.visible=!living&&(!inside||!storeyView&&outletWorld(p,r.wx).face===inside)
  if(living&&!home)indoorMeterCabinet(stage,g,roomOrigin(p,r,g.operation),r.wx)
  const includeModules=inside&&['route','wirePlan','wire'].includes(ph)&&!atelier.closeFocus
  if(inside){
   // The editable floor uses the same cutaway, walls and furniture as
   // the house editor. Keep connector close-ups clear of foreground walls.
   atelier.scenery.visible=false
   const face=atelier.faces[inside]
   if(storeyView)equipmentStorey(stage,p,face,g.operation)
   else showRoom(stage,face,wiringDevice)
   modules.visible=!!includeModules
  }
  if(r.deck)r.deck.visible=!inside&&!living
  if(r.bars){
   const hideFront=!!inside||living||cut==='wall'||cut==='balcony'||clearPanels
   r.bars.visible=!hideFront
   modules.visible=!!includeModules||!hideFront
  }
  if(clearPanels)modules.visible=false
  if((swapping||addingAC)&&!['delivery','collect'].includes(g.retrofit.order.phase))retrofitFrame()
  if(!home&&!upgrade&&ph==='operation'&&g.operation.view==='outside'){
   outdoor={view:previous?.view||'overview',pan:previous?.pan||false,frames:glazing,width,height,
    overview:[pose.clone(),target.clone(),viewH,viewV]}
   if(outdoor.view!=='overview'){
    const shot=runShot(outdoor.view,glazing,r.wx,runWindow(width,height,camera.fov))
    if(shot)setCam(...shot)
   }
   if(orbit)[rotX,rotY,panX,panY,zoom]=orbit
  }
  if(moving){
   // Keep the horizon level and orbit the working point. A straight line
   // between two opposing sights could cut through the frame or tool.
   const from=new T.Spherical().setFromVector3(v.copy(camPos).sub(look))
   const to=new T.Spherical().setFromVector3(v.copy(pose).sub(target))
   const turn=to.theta-from.theta
   to.theta=from.theta+Math.atan2(sin(turn),cos(turn))
   const duration=clamp(.36+.032*camPos.distanceTo(pose),.36,.62)
   travelView={from,to,aim:look.clone(),h:shiftX,y:shiftY,duration};tr=duration
  }else if(snap||camPos.length()<.1){camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV;tr=0}else tr=1
  roofWork?.scan()
  update(0);invalidate()
 }
 function update(progress,allHooks=false){
  holdProgress=progress;if(!fx)return
  let t=clamp(progress,0,1)
  if(fx.kind==='plug')return fx.update(t)
  // A fast tap on a slower device must not finish the fastening off camera.
  // Aim along the same turn; never reset the user's pan, zoom or orbit here.
  if(t>0&&travelView&&tr>.12)tr=.12
  if(fx.kind==='arrayShot'&&fx.arrivals.length){
   const elapsed=t*arraySeconds(game)
   animateArray(fx.arrivals,elapsed,game.pendingHooks,reducedMotion.matches)
   if(fx.focus&&!reducedMotion.matches){
    const {pending:{pin},normal}=fx.focus,pull=T.MathUtils.smoothstep(elapsed,hookSeconds,hookIntro)
    look.copy(pin).addScaledVector(normal,.15).addScaledVector(rail.up,.13)
    fx.hookDirection??=hookView(normal,look,atelier.props,fit(1.48))
    camPos.copy(look).addScaledVector(fx.hookDirection,fit(1.48)).lerp(pose,pull)
    look.lerp(target,pull)
   }
   invalidate()
  }
  if(fx.kind==='access'){
   const [eye,aim]=fx.update(t)
   // A blur or pause cancels a carry. Return the view to the same step
   // as the ladder, while leaving a stationary player's orbit alone.
   if(t>0||fx.moving){
    fx.moving=t>0
    travelView=null;tr=0;rotX=rotY=panX=panY=0;zoom=1
    camPos.copy(eye);look.copy(aim);shiftX=viewH;shiftY=viewV
    if(!fx.moving||++renderTick%3===0)invalidate()
   }
  }
  if(fx.kind==='part'){
   const {piece,origin,axis,side,height,ring,tag,stone,drive,grips,guides,shift}=fx
   if(fx.motions.length){
    animateHooks(fx.motions,t,allHooks)
    ring.visible=t===0;tag.style.opacity=t>0?'0':'1'
    // A shadow from the lifted pan must not linger over the closed joint.
    invalidate()
    return
   }
   // First swing into line, then lower the plate vertically into its seat.
   const settle=clamp(drive?t*2.65:stone?t*1.24:t,0,1)
   const slide=1-T.MathUtils.smoothstep(settle,0,.49),h=1-T.MathUtils.smoothstep(settle,.12,.96)
   shift.copy(axis).multiplyScalar(height*h).addScaledVector(side,slide)
   piece.position.copy(origin).add(shift)
   for(const guide of guides)guide(shift)
   ring.visible=!guides.length&&settle<.68;tag.style.opacity=t>0?'0':'1'
   if(fx.payout){
    const {clip,f}=fx.payout
    clip.constant=-clip.normal.dot(f.at(0,-.31-(f.h*.5-.3)*t,0))
   }
   if(drive)drive(clamp((t-.36)/.90,0,.70),shift)
   for(const {grip,sign,rest,yaw} of grips){
    const u=T.MathUtils.smoothstep(t,.8,1)
    grip.position.copy(rest).add(V(sign*u*.1,u*.082,u*.095).applyAxisAngle(Y,yaw))
   }
   if(++renderTick%3===0)invalidate()
  }
  if(fx.kind==='lift'){
   if(++renderTick%3===0)invalidate()
   const {panelLift:m,from,to,sling,f}=fx,asc=min(1,t/.78),land=max(0,(t-.78)/.22)
   if(fx.hooks){
    const s=T.MathUtils.smoothstep,carry=s(t,0,.82)
    m.position.lerpVectors(from,f.center,carry)
    m.position.y=from.y+(f.center.y+.76-from.y)*s(t,0,.73)-.66*s(t,.82,1)
    m.position.x+=.12*carry
    m.position.z+=.24*(1-s(t,.70,.97))
    m.quaternion.copy(f.Q)
   }else{
    m.position.copy(from).lerp(to,asc);m.position.lerp(f.at(0,0,.29),land)
    m.rotation.x=rail.ladder?-.4:-PI*.49+asc*1.27
    m.rotation.order='YXZ';m.rotation.x+=(f.rot-m.rotation.x)*land;m.rotation.y=f.yaw*land;m.rotation.z=sin(t*16)*.021*(1-land)
   }
   sling.position.copy(m.position);sling.rotation.copy(m.rotation);sling.visible=land<.6
  }
  if(fx.kind==='align'){
   if(fx.hooks){
    fx.m.position.copy(fx.f.center)
    fx.m.position.x+=game.dx;fx.m.position.y+=max(.095,.16+game.dy)
    fx.m.position.z+=max(0,-game.dy-.06)
   }else fx.m.position.copy(fx.f.at(game.dx,game.dy,.026))
   invalidate()
  }
  if(fx.kind==='fix'){
   fx.drive(t)
   if(++renderTick%3===0)invalidate()
  }
  if(fx.kind==='strap'){
   const u=T.MathUtils.smoothstep(t,.025,.59),length=.012+.058*u
   activeTool.quaternion.copy(fx.initialTool);activeTool.rotateZ(-.21*u)
   activeTool.position.copy(fx.tip).addScaledVector(fx.pull,length).sub(v.copy(fx.pinch).applyQuaternion(activeTool.quaternion))
   fx.tail.scale.z=length+.024
   fx.tail.position.copy(fx.tip).addScaledVector(fx.pull,fx.tail.scale.z*.5)
  }
  demand=true
 }
 function expose(){
  if(stageCode==='photo')clock?.set(photoSun(game),game.plan.azimuth,'normal')
 }
 function capture(){
  return new Promise(resolve=>{
   demand=true;draw(0,true)
   saveFrame(canvas,resolve)
  })
 }
 function daylight(data,weather,preview){
  if(renderer.diagram&&stage){
   if(stage.userData.weatherView?.kind!==preview?.kind)demand=true
   stage.userData.weatherView=preview
  }
  if(stageCode==='operation'){
   if(game.operation.view!=='inside')clock.set(data,game.plan.azimuth,weather,preview)
   return
  }
  if(stageCode!=='day')return
  clock.set(data,game.plan.azimuth,weather,preview)
  for(const [j,w] of data.panels.entries()){
   const el=byID('wpin'+j)
   if(el){
    const value=Math.round(w)+' W'
    if(value!==el.textContent)el.textContent=value
    el.parentElement.classList.toggle('dormant',w<.5)
   }
  }
 }
 function recenter(){
  alignView=false
  walkBlend=null
  travelView=null
  if(!fp&&camera.view&&!reducedMotion.matches){
   // Start at the rendered pose, including any previous orbit and pan.
   camPos.copy(camera.position)
   shiftX=-camera.view.offsetX/width;shiftY=camera.view.offsetY/height
  }
  rotX=rotY=panX=panY=0;zoom=1;fp=false;override=false;tr=1;demand=true
  if(reducedMotion.matches){camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV;tr=0}
 }
 function walk(){
  alignView=false
  // Use the last rendered camera, including a player's head turn, rather
  // than the fixed point that was in front of the gate on entry.
  walkBlend=reducedMotion.matches?null:{eye:camera.position.clone(),q:camera.quaternion.clone(),
   x:camera.view?.offsetX||0,y:camera.view?.offsetY||0,time:0}
  fp=!fp
  tr=0;travelView=null;rotX=rotY=panX=panY=0;zoom=1;override=false
  if(fp){
   camPos.set(.42,1.68,8.35);look.copy(camPos).add(V(0,0,-1))
  }else{
   camPos.copy(pose);look.copy(target);shiftX=viewH;shiftY=viewV
  }
  demand=true
 }
 // In the close-up photo, keep curtains of leaves out of the lens. The
 // geometry is still present in the reflection and the panel shadow model.
 const lensRay=new T.Ray(),hit=V()
 function renderView(final){
  const shoot=()=>{
   // The inspection scene shares a camera parented to the main site.
   if(fx?.optimizer)camera.updateMatrixWorld()
   renderer.render(fx?.optimizer||scene,camera)
   if(final&&stageCode==='photo')contacts.run()
  }
  if(!['photo','summary'].includes(stageCode)||!atelier.props.length)return shoot()
  const hidden=[]
  const detail=stageCode==='photo'&&game.shot==='array'||stageCode==='summary'
  const dist=camera.position.distanceTo(look)
  lensRay.origin.copy(camera.position)
  lensRay.direction.copy(look).sub(camera.position).normalize()
  for(const {node,collider} of atelier.props){
   if(!node.visible||!collider)continue
   if(collider.distanceToPoint(camera.position)<.2||
     (detail&&lensRay.intersectBox(collider,hit)&&hit.distanceTo(camera.position)<dist-.21)){
    node.visible=false;hidden.push(node)
   }
  }
  try{shoot()}finally{for(const n of hidden)n.visible=true}
 }
 // Keep moving shadows from terminating halfway across a neighbouring
 // roof. Only widen the map for wide views, retaining detail on the clips.
 function frameShadows(){
  if(!sun)return
  const wide=['plan','layout','scenery','summary','photo','day','place','menu','home'].includes(stageCode)||game?.scanFace||stageCode==='operation'&&!planning&&!refreshRoom&&!fx?.retrofit
  const sites=atelier.props
  let half=12
  if(wide&&rail?.wx){
   const {w,extent,peak}=rail.wx
   if(extent>10||peak>11)half=max(half,Math.ceil(Math.hypot(w/2,extent+.6,peak-2)/2)*2)
  }
  if(wide&&sites.length)for(const {collider:b} of sites){
   if(!b)continue
   const x=max(abs(b.min.x),abs(b.max.x)),z=max(abs(b.min.z),abs(b.max.z))
   half=max(half,min(48,Math.ceil((Math.hypot(x,z,b.max.y)+3)/4)*4))
  }
  const lens=sun.shadow.camera
  if(lens.right!==half){
   Object.assign(lens,{left:-half,right:half,bottom:-half,top:half,far:max(90,half*2+8)})
   lens.updateProjectionMatrix();sun.shadow.needsUpdate=true
  }
  if(half>12){
   const t=sun.target.position
   sun.position.sub(t).setLength(max(44,half+3)).add(t)
  }
 }
 function draw(delta,final=false){
  if(fx?.optimizer&&!fp)optimizerFrame()
  if(clock?.tick(delta))demand=true
  if(fp){
   let z=(keys.KeyS?1:0)-(keys.KeyW?1:0),x=(keys.KeyD?1:0)-(keys.KeyA?1:0)
   if(!demand&&!x&&!z&&!final)return
   // Keep diagonal travel at walking speed and cap displacement after a stall.
   let dir=V(x,0,z).normalize().applyAxisAngle(Y,rotX).multiplyScalar(Math.min(delta,.11)*3)
   camPos.add(dir);camPos.x=clamp(camPos.x,-7.2,7.2);camPos.z=clamp(camPos.z,rail?.ladder?4.92:2.55,11.5)
   camera.position.copy(camPos);camera.rotation.order='YXZ';camera.rotation.set(rotY,rotX,0);shiftX=shiftY=0;demand=true
  }else{
   if(tr>0&&travelView){
    const {from,to,aim,h,y,duration}=travelView
    tr=max(0,tr-delta)
    const t=T.MathUtils.smoothstep(1-tr/duration,0,1),lerp=T.MathUtils.lerp
    look.lerpVectors(aim,target,t)
    camPos.setFromSphericalCoords(lerp(from.radius,to.radius,t),lerp(from.phi,to.phi,t),lerp(from.theta,to.theta,t)).add(look)
    shiftX=lerp(h,viewH,t);shiftY=lerp(y,viewV,t);demand=true
    if(!tr)travelView=null
   }else if(tr>0){
    const u=delta>=tr?1:1-Math.exp(-delta*10)
    if(fx?.inspection){
     const from=new T.Spherical().setFromVector3(v.copy(camPos).sub(look))
     const to=new T.Spherical().setFromVector3(v.copy(pose).sub(target))
     const turn=to.theta-from.theta
     from.theta+=Math.atan2(sin(turn),cos(turn))*u
     from.phi+=(to.phi-from.phi)*u;from.radius+=(to.radius-from.radius)*u
     look.lerp(target,u);camPos.setFromSpherical(from).add(look)
    }else{
     camPos.lerp(pose,u);look.lerp(target,u)
    }
    shiftX+=(viewH-shiftX)*u;shiftY+=(viewV-shiftY)*u;tr-=delta;demand=true
   }
   if(fx?.kind==='arrayShot'&&!reducedMotion.matches&&fx.age<1.17){
    fx.age+=clamp(delta,0,.1)
    const entering=1-T.MathUtils.smoothstep(fx.age,0,1.17)
    zoom=1-.12*entering
    rotX=-.065*entering
    demand=true
   }
   if(!demand)return
   v.copy(camPos).sub(look)
   const topView=stageCode==='scenery'&&game.plotView==='plan'
   let sph=new T.Spherical().setFromVector3(v);sph.theta+=rotX-(!houseEdit&&stageCode==='plan'&&!game.specs?rad(game.plan.azimuth):0);sph.phi=clamp(sph.phi+rotY,topView?.01:.13,stageCode==='climb'?2.65:stageCode==='photo'?1.87:1.58);sph.radius*=zoom
   if(houseEdit&&stage.userData.housePreview?.floor>=0)sph.phi=clamp(sph.phi,.13,1.05)
   if(stageCode==='deviceXY'&&indoors(atelier.section))sph.phi=clamp(sph.phi,.025,1.005)
   if(refreshRoom)sph.phi=clamp(sph.phi,.13,1.005)
   if(fx?.inspection){
    sph.phi=clamp(sph.phi,.075,.94)
    sph.radius=max(.203,sph.radius)
   }
   if(!travelView&&workViews.has(stageCode)&&stageCode!=='climb'){
    const close=isFix(stageCode)&&game.bolt!=null||stageCode==='install'&&game.prep?.focus
    // Keep the camera on the accessible side of a joint and above the
    // ground plane. The authored close-up itself is left untouched.
    const neutral=new T.Spherical().setFromVector3(v.copy(pose).sub(target))
    const limit=close?1.02:rail?.pitch||rail?.roof?1.35:1.55
    const yaw=sph.theta-neutral.theta
    sph.theta=neutral.theta+clamp(Math.atan2(sin(yaw),cos(yaw)),-limit,limit)
    sph.phi=clamp(sph.phi,.13,max(neutral.phi,close||rail?.roof?1.32:1.54))
    sph.radius=max(close?.23:.49,sph.radius)
   }
   camera.position.copy(v.setFromSpherical(sph).add(look))
   camera.position.y=max(.17,camera.position.y);camera.lookAt(look)
  }
  const blend=walkBlend
  const remaining=blend?1-T.MathUtils.smoothstep(blend.time,0,.46):0
  if(blend){
   camera.position.lerp(blend.eye,remaining)
   camera.quaternion.slerp(blend.q,remaining)
   blend.time+=Math.min(.10,delta)
   if(!remaining)walkBlend=null
  }
  // Wide phone views can be beyond the next building. Slice only foreground scenery, not the working face.
  const distance=camera.position.distanceTo(look)
  const park=stage.userData.park
  if(parkModel)parkModel.update(camera.position)
  camera.far=park?max(360,distance+Math.hypot(park.width,park.depth)+110):stageCode==='scenery'?max(240,distance+180):240
  camera.near=fp?.038:clamp(distance*.025,.038,min(max(.038,camera.position.y*.5),2))
  // Portrait framing can put the lens beside a streetlight across the
  // road. Clip the immediate foreground only for a distant house portrait.
  if(stageCode==='photo'&&game.shot==='street'&&width<height)
   camera.near=max(camera.near,clamp((distance-18)*.42,0,3.2))
  // Keep the house legible when portrait framing moves the camera two streets away.
  if(scene.fog)scene.fog.density=grade.fog*(min(.014,.215/max(1,distance))+(clock?.mist||0)*min(1,14/max(1,distance)))
  const atelierView=!!planning||!!fx?.retrofit||['delivery','photo','place','scenery','deviceXY','route','wirePlan','cableBench','check','fault'].includes(stageCode)||stageCode==='wire'&&(game.assemblyDevice||game.activeCable!=null||game.readyAC)||stageCode==='operation'&&game.operation.view==='inside'
  if(stageCode==='scenery')camera.near=clamp(distance*.002,.085,2)
  if(!fp&&atelier.closeFocus)camera.near=max(.038,distance-.54)
  const portrait=stageCode!=='arrayShot'&&!park&&!houseEdit&&!fx?.optimizer&&width<690&&stageCode!=='day'&&!atelierView&&(!outdoor||outdoor.view==='overview')
  let vx=-width*(portrait?0:shiftX)-panX,vy=height*(portrait?(stageCode==='layout'?.168:home?.189:.145):shiftY)-panY
  if(blend){vx+=(blend.x-vx)*remaining;vy+=(blend.y-vy)*remaining}
  camera.setViewOffset(width,height,vx,vy,width,height)
  if(yardLoom&&planning?.frontZ!=null)yardLoom.update(camera,height,planning.frontZ)
  if(fx?.kind==='access')fx.sync(camera)
  if(houseEdit)houseResolution.prepare(width,height,!!tap)
  atelier.visibility(look,spotDefs.map(x=>x.location),!!planning||!!fx?.retrofit||!!refreshRoom,fx?.lane?.concealed)
  indoorWork?.(camera.position,look)
  frameShadows()
  // Use the sky probe while moving. Only a settled photo or an export
  // warrants re-rendering the house for both mirror views and contact depth.
  const detailed=stageCode==='photo'&&!renderer.economy&&!renderer.diagram
  reflectFront(null)
  reflect(final&&detailed?optics:null)
  if(final&&detailed&&game.plan.id!=='park'&&game.shot!=='array')reflectFront(streetPlane)
  deviceDisplay?.(game.operation?.stored)
  renderView(final&&detailed)
  if(detailed){
   clearTimeout(still)
   if(!final&&tr<=0&&!walkBlend)still=setTimeout(()=>{
    if(stageCode==='photo'&&!demand){demand=true;draw(0,true)}
   },215)
  }
  const visible=[]
  const compare=stageCode==='wirePlan'&&spotDefs.length?document.querySelector('#ui .dock')?.getBoundingClientRect():null
  const groupedPins=compare&&spotDefs.some(({el})=>el.classList.contains('pvJunction'))
  const obstacles=groupedPins?[compare,...Array.from(document.querySelectorAll('#ui header,#ui .lens button'),el=>el.getBoundingClientRect())]:null
  const roomDock=refreshRoom?document.querySelector('.dock.run')?.getBoundingClientRect():null
  const headY=refreshRoom?document.querySelector('#ui header')?.getBoundingClientRect().bottom||52:0
  const roomSteps=refreshRoom&&spotDefs.length>12?[0,-1,1,-2,2,-3,3,-4,4,-5,5,-6,6,-7,7,-8,8]:[0,-1,1,-2,2,-3,3]
  for(let {el,location,end} of spotDefs){
   let c=project.copy(location).project(camera)
   let px=(c.x+1)*width/2,py=(1-c.y)*height/2
   el.hidden=c.z>1||c.z< -1||fp
   if(groupedPins){
    // Keep each tag beside its real branch even when several anchors project
    // onto the same few pixels. Never shift a tag onto the controls.
    const x=px,y=py
    let best=Infinity
    if(!el.hidden&&x>=0&&x<=width&&y>=0&&y<=height){
     const hw=el.offsetWidth/2+2,hh=el.offsetHeight/2+2
     for(const side of [1,-1,3,-3,5,-5]){
      const cy=y+(end?1:-1)*side*(hh+2)
      if(cy<hh||cy>height-hh)continue
      for(const shift of [0,-1,1,-2,2,-3,3]){
       const cx=clamp(x+shift*hw,hw,width-hw)
       const cost=(cx-x)**2+(cy-y)**2+(side<0?300:0)
       if(cost>=best||obstacles.some(r=>cx+hw>r.left&&cx-hw<r.right&&cy+hh>r.top&&cy-hh<r.bottom))continue
       if(visible.some(([u,v,r,s])=>abs(cx-u)<hw+r&&abs(cy-v)<hh+s))continue
       px=cx;py=cy;best=cost
      }
     }
     if(Number.isFinite(best))visible.push([px,py,hw,hh])
    }
    el.hidden=!Number.isFinite(best)
    if(!el.hidden){
     if(!el.stem){
      el.stem=document.createElement('i')
      el.stem.className='junctionStem'
      el.stem.setAttribute('aria-hidden','true')
      tapLayer.prepend(el.stem)
     }
     el.stem.style.width=Math.hypot(px-x,py-y)+'px'
     el.stem.style.transform='translate('+x+'px,'+y+'px) rotate('+Math.atan2(py-y,px-x)+'rad)'
    }
    if(el.stem)el.stem.hidden=el.hidden
   }else if(compare&&!el.hidden){
    // Put the second tag above its connector when the touch panel sits below it.
    const bottom=px>compare.left-25&&px<compare.right+25&&compare.top>height*.36?compare.top:height
    const down=(end||py<32)&&py+33<=bottom
    el.classList.toggle('finish',down)
    if(down)visible.push([px,py+18])
    else{
     if(visible.some(([x,y])=>abs(px-x)<45&&abs(py-18-y)<26))px+=px<width/2?46:-46
     visible.push([px,py-18])
    }
   }
   if(stageCode==='operation'&&!el.hidden){
    const pad=el.offsetWidth*.5+3,step=el.offsetHeight+5
    const base=px,anchorY=py
    let fit=false
    // Prefer the actual device to a floating label. Keep controls, menu and
    // overlapping nameplates clear when the house is rotated or zoomed in.
    if(px>=-10&&px<width+10&&py>-10&&py<height+10){
     let best=Infinity,chosenX=px,chosenY=py
     for(const sx of roomSteps){
      const x=clamp(base+sx*pad,pad,width-pad)
      if((x-base)**2>=best)continue
      for(const sy of roomSteps){
       const dy=sy*step
       const y=py+dy
       if((x-base)**2+dy**2>=best)break
       if(y<headY+step/2||y>height-step/2)continue
       if(roomDock&&x+pad>roomDock.left&&x-pad<roomDock.right&&y+step/2>roomDock.top&&y-step/2<roomDock.bottom)continue
       const d=(x-base)**2+dy**2
       if(visible.some(([u,v,r])=>abs(x-u)<pad+r&&abs(y-v)<step-1))continue
       chosenX=x;chosenY=y;fit=true;best=d
       break
      }
     }
     if(fit){px=chosenX;py=chosenY;visible.push([px,py,pad])}
    }
    el.hidden=!fit
    const lead=Math.hypot(base-px,anchorY-py)
    if(fit&&lead>step*.53){
     if(!el.guide){
      const line=document.createElement('i')
      line.className='applianceLine'
      line.setAttribute('aria-hidden','true')
      tapLayer.prepend(line);el.guide=line
     }
     el.guide.hidden=false
     el.guide.style.width=lead+'px'
     el.guide.style.transform='translate('+base+'px,'+anchorY+'px) rotate('+Math.atan2(py-anchorY,px-base)+'rad)'
    }else if(el.guide)el.guide.hidden=true
   }else if(el.guide)el.guide.hidden=true
   if(stageCode==='day'&&!el.hidden){
    const compact=el.classList.contains('compact')
    const sw=compact?(width<690?37:61):width<690?60:width<=1160?70:84
    const sh=compact?(width<690?17:24):width<690?25:width<=1160?30:37
    let placed=false
    for(const dy of [0,-sh,sh,-2*sh,2*sh]){
     if(!visible.some(([x,y])=>abs(px-x)<sw&&abs(py+dy-y)<sh-1)){py+=dy;placed=true;break}
    }
    if(!placed&&compact)el.hidden=true
    else visible.push([px,py])
   }
   el.style.left=px+'px';el.style.top=py+'px'
  }
  demand=!!walkBlend
 }
 const canPan=()=>workCamera()||!fp&&!home&&(freeOrbit()||!!planning||refreshRoom||fx?.inspection||['park','layout','scenery','deviceXY','route','wirePlan','wire','summary','day','photo'].includes(stageCode))
 function scale(factor,px,py,dx,dy){
  if(houseEdit)houseResolution.motion()
  if(fx?.truck&&!fx.inspection)return
  const pan=canPan(),work=workCamera()
  const next=clamp(zoom*factor,refreshRoom?.42:fx?.inspection?.34:pan&&!work?.21:.48,refreshRoom?1.45:fx?.inspection?1.7:pan&&!work?2.3:1.67)
  if(pan&&camera.view){
   const x0=.5*width-camera.view.offsetX,y0=.5*height-camera.view.offsetY
   const ratio=1-zoom/next
   const mx=width*(work?.24:max(.29,.64/next)),my=height*(work?.19:max(.29,.64/next))
   panX=clamp(panX+dx+(px-x0-dx)*ratio,-mx,mx)
   panY=clamp(panY+dy+(py-y0-dy)*ratio,-my,my)
  }
  zoom=next;demand=true
 }
 // Project the same rectangular footprint in WebGL and the fallback plan.
 // No object state changes while dragging. A second touch cancels placement.
 function roomPoint(e){
  const rect=canvas.getBoundingClientRect(),origin=roomOrigin(game.plan,rail,game.operation)
  xy.setFromCamera(new T.Vector2((e.clientX-rect.x)*2/rect.width-1,1-(e.clientY-rect.y)*2/rect.height),camera)
  plane3.setFromNormalAndCoplanarPoint(Y,origin)
  const hit=xy.ray.intersectPlane(plane3,pnt)
  if(!hit)return null
  return {x:(hit.x-origin.x)*100,z:(hit.z-origin.z)*100,free:e.altKey}
 }
 function roomDrag(e){
  const s=game.operation
  if(stageCode!=='operation'||s!==tap.room||s.view!=='inside'||s.editor!=='move'||s.phone||s.focus!==tap.focus){
   tap.outline?.remove();tap=null;return
  }
  const point=roomPoint(e)
  if(point){point.x-=tap.du;point.z-=tap.dv}
  tap.drop=point
  const preview=roomPreview(s,point)
  if(!preview){tap.outline?.remove();return}
  const {next,issue}=preview,origin=roomOrigin(game.plan,rail,s),[w,d]=floorSize(next)
  const corner=(u,v)=>{
   const pos=V((next.x+w*u/2)/100,.04,(next.z+d*v/2)/100).add(origin).project(camera)
   return (pos.x+1)*width/2+','+(1-pos.y)*height/2
  }
  if(!tap.outline){
   const svg=tap.outline=document.createElementNS('http://www.w3.org/2000/svg','svg')
   svg.style.cssText='position:absolute;inset:0;width:100%;height:100%;pointer-events:none'
   svg.setAttribute('aria-hidden','true')
   svg.innerHTML='<polygon fill-opacity=".29" stroke-width="2.5" stroke-linejoin="round"/>'
  }
  if(!tap.outline.isConnected)tapLayer.append(tap.outline)
  const poly=tap.outline.firstChild,tone=issue?'#ff785f':'#65f7cc'
  poly.setAttribute('points',[corner(-1,-1),corner(1,-1),corner(1,1),corner(-1,1)].join(' '))
  poly.setAttribute('fill',tone);poly.setAttribute('stroke',tone)
 }
 function begin(e){
  tap={x:e.clientX,y:e.clientY}
  if(freeOrbit())tap.pan=outdoor.pan||e.button===2||e.shiftKey
  else if(workCamera())tap.pan=e.button===2
  if(fp||e.button!==0||e.shiftKey&&stageCode!=='layout')return
  // Choose the target once per gesture so changing Shift mid-drag cannot move a module.
  if(fx?.kind==='align'&&!alignView)tap.align={dx:game.dx,dy:game.dy}
  if(demand)draw(0)
  if(stageCode==='operation'&&game.operation.view==='inside'&&game.operation.editor==='move'&&!game.operation.phone){
   const s=game.operation,a=s.home.find(b=>b.id===s.focus&&b.level===s.level)
   if(!a)return
   const q=roomPoint(e),[w,d]=floorSize(a)
   const grab=q&&abs(q.x-a.x)<w/2&&abs(q.z-a.z)<d/2
   Object.assign(tap,{room:s,focus:s.focus,du:grab?q.x-a.x:0,dv:grab?q.z-a.z:0})
   roomDrag(e)
   return
  }
  if(stageCode==='layout')pointerStart(e)
  else if(['deviceXY','scenery'].includes(stageCode)||stageCode==='route'&&game.floorView)atelier.pointerStart(e,tap)
 }
 function move(e){if(tap){
  if(tap.room){roomDrag(e);return}
  if(fx?.truck&&!fx.inspection)return
  if(tap.holdChoice)return
  if(tap.survey&&!tap.label&&Math.hypot(e.clientX-tap.x,e.clientY-tap.y)<5)return
  if(tap.survey&&tap.start&&stageCode==='deviceXY'&&game.scanFace){
   tap.label??=spotDefs[0]
   atelier.carryTo(tap,e.clientX,e.clientY);return
  }
  if(tap.plot||tap.equip||tap.anchor!=null){atelier.pointerMove(e,tap);return}
  if(tap.layout){
   const u=projectFace(e.clientX,e.clientY)
   if(!u)return
   dragPanel(u[0]-tap.du,u[1]-tap.dv,e)
   return
  }
  let x=e.clientX-tap.x,y=e.clientY-tap.y
  if(workCamera()&&(tap.pan||tap.align)){
   tap.x=e.clientX;tap.y=e.clientY
   if(tap.pan){scale(1,e.clientX,e.clientY,x,y);return}
   if(fx?.kind==='align'){
    game.dx=clamp(game.dx+x*.0024,-.54,.54);game.dy=clamp(game.dy-y*.0024,-.46,.46)
    update(0);game.alignUI?.()
   }
   return
  }
  if(freeOrbit()){
   tap.x=e.clientX;tap.y=e.clientY
   if(tap.pan){scale(1,e.clientX,e.clientY,x,y);return}
   const base=Math.acos(clamp((pose.y-target.y)/max(.001,pose.distanceTo(target)),-1,1))
   rotX=(rotX-x*.006)%(2*PI)
   rotY=clamp(rotY-y*.0047,.13-base,1.56-base)
   demand=true;return
  }
  tap={x:e.clientX,y:e.clientY}
  if(fx?.inspection){
   rotX=(rotX-x*.008)%(2*PI)
   const base=Math.acos(clamp((camPos.y-look.y)/max(.001,camPos.distanceTo(look)),-1,1))
   rotY=clamp(rotY-y*.006,.13-base,.94-base)
   demand=true;return
  }
  if(!fp&&workViews.has(stageCode)&&stageCode!=='climb'){
   const close=isFix(stageCode)&&game.bolt!=null||stageCode==='install'&&game.prep?.focus
   const limit=close?1.02:rail?.pitch||rail?.roof?1.35:1.55
   const base=Math.acos(clamp((pose.y-target.y)/max(.001,pose.distanceTo(target)),-1,1))
   rotX=clamp(rotX-x*.006,-limit,limit)
   rotY=clamp(rotY-y*.0047,.13-base,max(0,(close||rail?.roof?1.32:1.54)-base))
   demand=true;return
  }
  rotX=clamp(rotX-x*.006,fp||!game.plan.career?-20:-1.36,fp||!game.plan.career?20:1.36)
  rotY=clamp(rotY-y*.0047,fp?-1.27:-1,fp?1.24:.64);demand=true}}
 function release(done){
  if(houseEdit){tap=null;demand=true;return}
  if(!done&&tap?.align&&fx?.kind==='align'){
   // A second finger can join after the first has already moved.
   Object.assign(game,tap.align);update(0);game.alignUI?.()
  }
  if(tap?.layout&&tap.startPanel&&stageCode==='layout'){
   Object.assign(game.plan.layout[game.edit],done&&tap.goodPanel||tap.startPanel)
   updateLayout();game.refreshEditor?.()
  }
  if(tap?.room){
   const {room,outline,drop,focus}=tap
   tap=null
   outline?.remove()
   if(stageCode==='operation'&&game.operation===room&&room.view==='inside'&&room.editor==='move'&&!room.phone&&room.focus===focus){
    roomPreview(room,null)
    if(done&&drop)selectDot({drop})
   }
   return
  }
  if(tap?.label)atelier.endCarry(tap,done)
  else if(done&&tap?.survey&&stageCode==='deviceXY'&&game.scanFace)game.chooseSurface?.(tap.start||atelier.pickSurface(tap.x,tap.y))
  if(done&&tap&&(tap.equip&&game.detailUnit||tap.plot&&game.plotView==='detail'))follow()
  tap=null
 }
 function follow(){
  if(!game)return
  let c
  if(stageCode==='deviceXY'&&game.detailUnit)c=atelier.getPose(game.custom).center
  if(stageCode==='scenery'&&game.plotView==='detail'){
   const elem=game.plan.scenery[game.objectIndex]
   if(elem)c=V(elem.x,target.y,elem.z)
  }
  if(!c||target.distanceTo(c)<.1)return
  const delta=c.clone().sub(target)
  target.add(delta);pose.add(delta)
  panX=panY=0;tr=.55;demand=true
 }
 const controls={begin,move,release,scale,canPan}
 let resetPointers=gestures(canvas,controls)
 function replaceCanvas(next){
  releaseOptics()
  if(canvas===next){resize();return}
  releaseBuffers(scene)
  resetPointers()
  window.removeEventListener('blur',resetPointers)
  houseResolution.reset()
  canvas=next
  atelier.useCanvas(next)
  resetPointers=gestures(canvas,controls)
  resize()
  if(renderer.diagram)return
  // The software view skips the neighbourhood and some wiring models.
  // Create them on demand without restarting the current game or workflow.
  if(!scene.getObjectByName('rollingFields'))landscape(scene)
  if(!game||document.body.dataset.screen==='home')return
  // Both views use the same truck, packages and inspection pose. resize()
  // already refit them. Only the newly added background needs updating.
  if(fx?.truck&&game.phase==='delivery'&&!home){
   updateSurroundings(game.plan,'delivery',rail,false)
   invalidate()
   return
  }
  if(houseEdit){
   const {p,floor,index,viewport}=stage.userData.housePreview
   previewHouse(p,floor,index,viewport)
  }else if(!planning&&!fp){
   if(stage.userData.park&&!parkModel)delete stage.userData.park
   setPhase(game,home?'menu':'play',true)
  }
 }
 // Canvas labels and the delivery textures are outside the DOM translator.
 addEventListener('mp-language-change',()=>{if(renderer.diagram||stageCode==='delivery'||fx?.retrofit)demand=true})
 addEventListener('resize',()=>{
  if(houseEdit)houseResolution.reset()
  resize()
  if(houseEdit){
   const {p,floor,index,viewport}=stage.userData.housePreview
   previewHouse(p,floor,index,viewport);return
  }
  // resize() has already refit the truck and the inspection camera.
  if(game&&!fp&&!(fx?.truck&&game.phase==='delivery'&&!home))setPhase(game,home?'menu':'play',true)
 })
 function surveyHint(anchor,caption){
  if(stageCode!=='deviceXY'||!game.scanFace||!spotDefs[0])return
  let pin=spotDefs.find(x=>x.hint)
  if(!anchor){
   if(pin){pin.el.remove();spotDefs.splice(spotDefs.indexOf(pin),1);demand=true}
   return
  }
  if(!pin){
   const el=document.createElement('span')
   el.className='endpoint surveyHint'
   el.setAttribute('aria-hidden','true')
   pin={el,hint:true}
   tapLayer.append(el);spotDefs.push(pin)
  }
  pin.location=anchor;pin.el.textContent=caption;demand=true
 }
 function cladding(style){
  if(rail?.wx){rail.wx.cladding(style);roofWork?.rebuild();invalidate()}
 }
 return {ready,shipment,replaceCanvas,previewHouse,parkFrame,runCamera,get runView(){return outdoor?.view},get runPan(){return outdoor?.pan},
  get alignView(){return alignView},toggleAlignView(){if(stageCode==='align'&&!fp)alignView=!alignView},
  get caseConflict(){return caseConflict},
  onGardenConflict:fn=>{reportConflict=fn},
  retrofitFrame,retrofitPreview,retrofitEquipment,roomPower:ratio=>{if(refreshRoom?.(ratio))demand=true},get shipmentSeconds(){return fx?.truck?.duration||26},capture,expose,cladding,surveyHint,compare,follow,setPhase,daylight,update,updateLayout,atelier,get study(){return study},get loom(){return loom},get proposal(){return proposal},updateRoute,draw,walk,recenter,keys,get walkActive(){return fp},onDot:f=>selectDot=f,invalidate,orbit:(x,y)=>{rotX+=x;rotY+=y;demand=true},zoom:b=>{zoom=clamp(zoom*b,.48,1.67);demand=true}}
}
