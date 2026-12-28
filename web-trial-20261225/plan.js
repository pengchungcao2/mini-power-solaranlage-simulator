// WebGL-free fallback. Project the same mounting planes, hardware targets and lines
// used by the game. Keep the HTML controls and all numerical calculations intact.
import {size,isOn,watts,furniture,dividers,roomsFor,floorSize,wallSegments,doorRect} from '../src/room-plan.js'
import {previewRoom} from '../src/house-interior.js'
import {interiorFinish} from '../src/house-finishes.js'
import {assemblyView} from './bench.js'
import {roofAssembly} from './roof-assembly.js'
import {batch} from '../src/assembly.js'
import {blockingProp,dimensions,exclusionArea} from '../src/parcel.js'
import {footprint} from '../src/layout.js'
import {neighbourMetrics} from '../src/neighbour.js'
import {ladderDimensions} from '../src/access.js'
import {roomOrigin} from '../src/living.js'
import {silhouette} from './room-silhouettes.js'
import {drawPark} from './park-drawing.js'
import {dayShadows} from './day-shadows.js'
import {diagramPanels} from './plan-frames.js'
import {indoors,interiorPlan,equipmentFootprint} from '../src/surfaces.js'
import {outletWorld} from '../src/ac-outlet.js'
import {PANELS} from '../src/rules.js'
import {acStorage} from '../src/ac-retrofit.js'
import {maxCase,maxPitch,maxPVSpread,maxTerminals} from '../src/solarbank-max.js'
import {maxMount,maxBraceGeometry} from '../src/max-stand.js'
import {acMaxMount} from '../src/retrofit-ac-layout.js'
import {localizeText} from '../src/languages.js'

// Match the four numbered MPPTs in the wiring list and their Y pins.
const inputInk=['#ffb248','#71edcd','#9ac4ff','#ef94a6']

// Stäubli 11014101 p.7 / MA273. One loose pair on a 68 × 82 mm insert,
// like delivery-mc4.js. The two silver contacts are separate from the shells.
function mc4Tray(c,point,q,w,h,qty){
 let cols=1,scale=0
 for(let n=1;n<=qty;n++){
  const k=Math.min(w/(68*n),h/(82*Math.ceil(qty/n)))
  if(k>scale){cols=n;scale=k}
 }
 const rows=Math.ceil(qty/cols),dark='#0b1014',body='#2c3238',edge='#545c63'
 const bar=(color,...coords)=>{c.fillStyle=color;c.fillRect(...coords)}
 for(let i=0;i<qty;i++){
  const row=Math.floor(i/cols),count=Math.min(cols,qty-row*cols)
  const x=(i%cols-(count-1)/2)*68*scale,y=(row-(rows-1)/2)*82*scale
  const p=point(q(x,y)),up=point(q(x,y-41*scale)),right=point(q(x+34*scale,y))
  if(!p||!up||!right)continue
  c.save()
  c.transform((up[0]-p[0])/41,(up[1]-p[1])/41,(right[0]-p[0])/34,(right[1]-p[1])/34,...p)
  bar('#e5e2d9',-39,-32,78,64)
  for(const s of [-1,1]){
   const socket=s>0,start=socket?26:0
   c.save();c.translate(-35.7,s*11.45)
   bar('#bdbbb2',-1,-10,73.4,20)
   if(socket){
    bar(body,4.3,-3.9,22,7.8);bar(edge,5,-2.5,17,1.3)
    bar(dark,22,-4.9,3,9.8)
   }else bar(body,0,-5.7,13,11.4)
   bar(body,start,-9.4,43.6-start,18.8)
   bar(edge,start+1,-2,36-start,2)
   for(const side of [-1,1]){
    c.save();c.scale(1,side)
    if(socket){
     c.fillStyle=body;c.beginPath();c.moveTo(15,7);c.lineTo(27,7)
     c.lineTo(27,8.7);c.lineTo(18,9.5);c.closePath();c.fill()
    }else bar('#bdbbb2',6,5.7,6,4)
    for(let j=socket?2:0;j<4;j++)bar(dark,13.4+j*6,3.8,4.4,4.2)
    c.restore()
   }
   bar(dark,40,-8,10,16)
   for(let j=0;j<4;j++)bar(edge,42+j*2,-8,1,16)
   c.fillStyle=body;c.beginPath();c.moveTo(49.5,-9.4);c.lineTo(64,-9.4)
   c.lineTo(71.4,-6.5);c.lineTo(71.4,6.5);c.lineTo(64,9.4);c.lineTo(49.5,9.4)
   c.closePath();c.fill()
   bar(edge,50,-7.2,2,12)
   for(let j=-2;j<=2;j++)bar(edge,53,j*3.5-.8,Math.abs(j)===2?11:17,1.6)
   // Slotted socket or narrower pin, each with a flared crimp end.
   c.translate(0,s*16)
   const tip=socket?19:17,r=socket?2.8:2
   bar('#737b7d',15,-5,42,10)
   bar('#ced5d8',tip,-r,38-tip,r*2);bar('#edf2f2',tip,-r,38-tip,1.4)
   if(socket)bar('#68777d',tip,0,10,.8)
   bar('#f5f8fa',34,-3.3,18,6.6);bar('#9ba8af',37,-2,5,4)
   bar('#edf2f2',44,-4,8,8)
   bar('#526069',44,-1.7,8,3.4)
   c.restore()
  }
  c.restore()
 }
}

// The software depth pass drops triangles that cross the camera. A single
// two-triangle pane can therefore vanish beside a shared clamp. Split only
// the 2D copy along cell boundaries, keeping the baked pose and both UV axes.
const closePanes=new WeakMap()
function clampPane(T,obj){
 const pv=obj.material?.userData?.pv
 if(!pv||obj.geometry.attributes.position.count!==6)return obj
 let grid=closePanes.get(obj.geometry)
 if(!grid){
  const corners=obj.geometry.attributes.position
  const vertex=i=>new T.Vector3().fromBufferAttribute(corners,i)
  // Baked PlaneGeometry starts with top left, bottom left, top right.
  const origin=vertex(0),across=vertex(2).sub(origin),down=vertex(1).sub(origin)
  grid=new T.PlaneGeometry(1,1,pv.cols,pv.rows)
  const {position,uv}=grid.attributes,v=new T.Vector3()
  for(let i=0;i<position.count;i++){
   v.copy(origin).addScaledVector(across,uv.getX(i)).addScaledVector(down,1-uv.getY(i))
   position.setXYZ(i,v.x,v.y,v.z)
  }
  closePanes.set(obj.geometry,grid)
 }
 return Object.assign(Object.create(obj),{geometry:grid})
}
import {drawResidence} from './house-drawing.js'
import {drawWeather} from '../src/weather-canvas.js'
export function drawPlan(c,T,state,camera){
 const W=c.canvas.width,H=c.canvas.height
 const {game:g,rail:r,slot,stageCode:phase,atelier:A,fx,loom,light}=state
 const park=state.stage?.userData?.park
 if(phase==='park'&&park)return drawPark(c,T,camera,park,g.farm)
 state.housePreview=state.stage?.userData?.housePreview
 const p=state.housePreview?.p||g.plan,night=light<.5
 const V=(...a)=>new T.Vector3(...a),gold='#ffc13c',blue='#6bc9ef',mint='#66e9c6'
 const gradient=c.createLinearGradient(0,0,0,H)
 gradient.addColorStop(0,night?'#07182c':'#1b4962')
 gradient.addColorStop(1,night?'#030f1f':'#0e2939')
 c.fillStyle=gradient;c.fillRect(0,0,W,H)
 c.lineWidth=1;c.strokeStyle='#8de7ff10';c.beginPath()
 for(let x=0;x<W;x+=36){c.moveTo(x,0);c.lineTo(x,H)}
 for(let y=0;y<H;y+=36){c.moveTo(0,y);c.lineTo(W,y)}
 c.stroke()
 const point=v=>{
  const q=V().copy(v).project(camera)
  return q.z>1||q.z< -1?null:[(1+q.x)*W*.5,(1-q.y)*H*.5]
 }
 function path(pts,fill,stroke='#7cc4da',size=1.3){
  const pp=pts.map(point)
  if(!pp.length||pp.some(t=>!t))return
  c.beginPath();pp.forEach((v,i)=>i?c.lineTo(...v):c.moveTo(...v))
  if(fill){c.closePath();c.fillStyle=fill;c.fill()}
  if(stroke){c.lineWidth=size;c.strokeStyle=stroke;c.stroke()}
 }
 const line=(a,b,color,width)=>path([a,b],null,color,width)
 const rect=(at,w,h,color,ink,thick)=>path([at(-w/2,-h/2),at(w/2,-h/2),at(w/2,h/2),at(-w/2,h/2)],color,ink,thick)
 const marker=(v,source,color=mint,clearance=Infinity)=>{
  const center=point(v)
  if(!center)return
  const [x,y]=center
  c.font='bold 14px Manrope, sans-serif';c.textAlign='center'
  const text=localizeText(source),w=c.measureText(text).width+18
  if(w+11>=clearance)return
  c.fillStyle='#061d2b';c.strokeStyle=color;c.lineWidth=1.5
  c.fillRect(x-w/2,y-14,w,28);c.strokeRect(x-w/2,y-14,w,28)
  c.fillStyle=color;c.fillText(text,x,y+5)
 }
 // The screen and brushed cap are part of the head, not the BP7000s.
 // Use the same proportions on the unpacking tray and at the final site.
 function maxFace(at,w,h,edge,stroke=1){
  rect(at,w,h,'#4e4d53',edge,stroke)
  rect((x,y)=>at(x,y+h*.332),w*.994,h*.33,'#949599',null)
  rect((x,y)=>at(x,y+h*.087),w*.994,h*.156,'#bfc4c8',null)
  rect((x,y)=>at(x,y+h*.087),w*.69,h*.15,'#0c1016',null)
  line(at(-.22*w,h*.05),at(.22*w,h*.05),mint,1.5)
  const l=point(at(-w*.5,0)),r=point(at(w*.5,0))
  if(!l||!r)return
  const span=Math.hypot(l[0]-r[0],l[1]-r[1])
  if(span<78)return
  if(span>=96)for(const sign of [-1,1]){
   rect((x,y)=>at(x+sign*w*.29,y+h*.087),w*.017,h*.032,'#ced4da',null)
   for(let i=0;i<3;i++)rect((x,y)=>at(x+sign*w*(.052+i*.008),y+h*.087),w*.003,h*(.05-i*.009),'#c3edf1',null)
  }
  const label=point(at(0,h*.335))
  if(!label)return
  c.save()
  c.translate(...label);c.rotate(Math.atan2(r[1]-l[1],r[0]-l[0]))
  c.font='800 '+Math.max(8,Math.min(18,span*.061))+'px Manrope, sans-serif';c.textAlign='center'
  c.textBaseline='middle';c.fillStyle='#fff';c.fillText('ANKER',0,0)
  c.restore()
 }
 function maxBraces(at,mount){
  if(!mount.supported||!mount.anchors.length)return
  const {face,span,top,upright,rear}=maxBraceGeometry(mount)
  const posts=mount.wallGap==null
  if(posts)for(const y of [.042,...mount.anchors.map(h=>h+.044)])
   rect((u,v)=>at(u,y+v,upright),span*2,.029,'#3b454e','#868f96',1)
  for(const x of [-span,span]){
   if(posts)rect((u,v)=>at(x+u,top/2+v,upright),.046,top,'#3b454e','#868f96',1)
   for(const y of mount.anchors){
    line(at(x,y,rear+.105),at(x,y,face),'#9aaab7',2)
    rect((u,v)=>at(x+u,y+.037+v,face),.044,.069,'#bac2c8','#6a757f',1)
   }
  }
 }
 // Keep the handle recess, rear service strip and valve aligned with
 // the 3D cabinet. At house scale only the silhouette is discernible.
 function maxSide(at,id,sign,base,head){
  const [w,,depth]=maxCase[id],[,h,d]=head?maxCase[id]:maxCase.bp7000
  const side=(z,y)=>at(sign*w/2,base+y,depth/2-d+z)
  const face=(z,y,b,a,fill,ink=null)=>rect((u,v)=>side(z+u,y+v),b,a,fill,ink,.7)
  face(d/2,h/2,d,h,'#393b41','#98aab5')
  const left=point(side(0,h/2)),right=point(side(d,h/2))
  if(!left||!right||Math.hypot(right[0]-left[0],right[1]-left[1])<10)return
  const seam=head?.098:.078,grip=d-seam-(head?.02:.001)
  face(seam/2,h/2,seam-.008,h-.039,'#262b34','#596472')
  face(seam+grip/2,h-(head?.070:.045),grip-.008,.043,'#10151f','#707c87')
  if(sign<0)return
  const round=(z,y,r)=>path(Array.from({length:10},(_,i)=>side(z+r*Math.cos(i*Math.PI/5),y+r*Math.sin(i*Math.PI/5))),'#161c25','#66727e',.7)
  if(!head)return round(d/2-.104,h-.058,.020)
  const [,y,z]=maxTerminals(id).ac,rear=z+d/2
  round(rear,y,.019)
  round(rear,.091,.025)
  for(const [v,a] of [[.243,.039],[.174,.054]])face(rear,v,a,a,'#10151f','#555e68')
 }
 function maxCabinet(m){
  const [w,h,d]=maxCase.sbmax,packs=m.rig?.first.packCount??0
  const at=(x,y,z)=>m.local(V(x,y-m.size.height/2,z))
  const eye=camera.position.clone().sub(m.center)
  const side=Math.sign(eye.dot(m.right)),front=eye.dot(m.facing)>0
  const mount=maxMount(m,packs),{stand}=mount
  if(stand){
   const {feet,top,plinth,floor}=stand,sign=front?1:-1
   if(!plinth)rect((u,v)=>at(u,floor-top-v*Math.tan(stand.angle),v),w+.10,d+.10,'#030d17a3',null)
   if(plinth){
    const level=floor-top+plinth
    rect((u,v)=>at(u,level,v),w+.03,d+.022,'#969997','#c1c6c6',1)
    rect((u,v)=>at(u,level-plinth/2+v,sign*(d+.022)/2),w+.03,plinth,'#757c81','#9da6ac',1)
   }
   for(const {x,y,z} of feet){
    const foot=y-top
    rect((u,v)=>at(x+u,foot/2+v,z),.036,-foot,'#394958','#9cabb8',1)
    rect((u,v)=>at(x+u,foot+.004+v,z),.060,.008,'#192531','#758088',1)
   }
   rect((u,v)=>at(u,-.009+v,sign*d/2),w,.018,'#444f58','#909ea9',1)
  }else{
   const back=-d/2-.031
   for(const x of [-.272,.272]){
    rect((u,v)=>at(x+u,.105+v,back),.066,.26,'#394958','#7a8998',1)
    rect((u,v)=>at(x+u,-.009,v-.0155),.1,d+.031,'#58636b','#909ea9',1)
   }
   rect((u,v)=>at(u,-.009+v,d/2),w,.018,'#444f58','#909ea9',1)
  }
  if(front)maxBraces(at,mount)
  for(let i=0;i<=packs;i++){
   const head=i===packs,base=i*maxPitch,H=head?h:maxPitch,D=head?d:maxCase.bp7000[2]
   const z=d/2-D/2,y=base+H/2
   maxSide(at,'sbmax',side,base,head)
   rect((u,v)=>at(u,base+H,z+v),w,D,'#747781','#98aab5',1)
   if(!front){
    rect((u,v)=>at(u,y+v,d/2-D),w,H,'#343940','#859398',1)
    continue
   }
   const face=(u,v)=>at(u,y+v,d/2)
   if(head)maxFace(face,w,H,'#b2c2ce')
   else rect(face,w,H,'#595960','#a9b0ba',1)
  }
  if(!front)maxBraces(at,mount)
  if(side<0)for(let i=0;i<3;i++){
   const port=m.port(i)
   line(port,port.clone().addScaledVector(m.right,.012),inputInk[i],3)
  }
  if(side>0)line(m.ac,m.ac.clone().addScaledVector(m.right,-.018),blue,3)
 }
 // The close-up uses the storage station's own camera. Project the same
 // cabinet and AC cord, without overlaying the distant PV mounting plane.
 if(phase==='operation'&&g.retrofitScreen){
  const order=g.retrofit?.order
  // The truck and lifting table are away from the original mounting site.
  // The exterior plan alone would show an empty plot during these steps.
  if(g.dev==='sbmax'&&fx?.retrofit?.root&&order&&
     (order.kind==='pack'||order.kind==='panel'&&['delivery','unpack','isolate'].includes(order.phase)))
   return assemblyView(c,T,fx.retrofit.root,camera)
  const item=g.retrofitScreen==='review'?g.retrofitChoice:g.retrofitScreen==='done'?g.retrofit?.history?.at(-1):order
  const ac=item?.kind==='ac'&&acStorage(item.acStorage,item.acPacks)
  // During an expansion preview the paid cabinet is still in the scene,
  // hidden behind the proposed stack. Project only the visible station.
  const cabinet=ac&&state.stage?.getObjectsByProperty('name','AC-Speicher · '+ac.id)
   .find(unit=>unit.parent?.visible&&unit.parent.name==='AC · Speicherplatz')
  const bay=cabinet?.parent
  if(bay?.name==='AC · Speicherplatz'){
   const {width:w,height:h,depth:d}=cabinet.userData.size
   const at=(x,y,z)=>V(x,y,z).applyMatrix4(cabinet.matrixWorld)
   const fixed=(x,y,z)=>V(x,y,z).applyMatrix4(bay.matrixWorld)
   const sign=ac.id==='sbmaxac'?1:-1
   const ink='#81ddff',side=sign*(w/2+.186),rear=-d/2-.064
   rect((x,z)=>fixed(x+sign*.09,.07,z),w+.34,d+.22,'#425f71','#7090a4')
   line(fixed(side,.07,rear),fixed(side,.40,rear),'#a2bcca',6)
   rect((x,y)=>fixed(side+x,.40+y,rear+.05),.14,.19,'#cfdee5','#557b94')
   marker(fixed(side,.4,rear+.06),'AC',ink)
   const face=(x,y)=>at(x,y+h/2,d/2)
   if(ac.id==='sbmaxac'){
    const [width,height,depth]=maxCase.sbmaxac,packs=ac.packs??0
    maxBraces(at,acMaxMount(packs))
    for(let n=0;n<=packs;n++){
     const head=n===packs,H=head?height:maxPitch
     const center=n*maxPitch+H/2
     maxSide(at,'sbmaxac',1,n*maxPitch,head)
     const front=(x,y)=>at(x,center+y,depth/2)
     if(head)maxFace(front,width,H,'#b2c2ce')
     else rect(front,width,H,'#595960','#a9b0ba')
    }
    rect((x,z)=>at(x,h,z),width,depth,'#747781','#98aab5')
    const [sx,sy,sz]=cabinet.userData.ac
    line(at(width/2,sy,sz),at(sx,sy,sz),'#12181e',7)
   }else{
    for(const x of [-w/2,w/2])rect((z,y)=>at(x,y+h/2,z),d,h,'#416075',ink)
    rect((x,z)=>at(x,h,z),w,d,'#88a4b8',ink)
    rect(face,w,h,'#163549',ink,2)
    if(ac.id==='sf2400ac')line(face(-w/2,h*.2),face(w/2,h*.2),ink,2)
    line(face(-w*.26,h*.34),face(w*.26,h*.34),order&&order.phase!=='test'?ink:mint,3)
   }
   const cord=bay.getObjectByName('AC · Speicherleitung')
   const curve=cord?.geometry.parameters?.path
   if(cord?.visible&&curve){
    const fill=order?.phase==='connect'?order.progress:1
    const pts=Array.from({length:25},(_,i)=>curve.getPointAt(fill*i/24).applyMatrix4(cord.matrixWorld))
    path(pts,null,'#071b29',6);path(pts,null,mint,2.4)
   }
   const labelY=ac.id==='sbmaxac'&&!ac.packs ? -h*.22 : -h*.075
   marker(face(0,labelY),(ac.wh/1000).toLocaleString('de-DE')+' kWh',ink)
   return
  }
 }
 if(state.housePreview?.floor===-1&&r.wx){
  drawResidence(p,r.wx,camera,{V,path,line},night,true)
  return
 }
 if(fx?.optimizer)return assemblyView(c,T,fx.optimizer,camera)
 if(roofAssembly(c,T,state,camera))return
 if(['install','fix','wallAnchor','brace','balconyBase'].includes(phase)){
  if(phase==='wallAnchor'||phase==='brace'||p.id==='pitch'||phase==='install'){
   // Keep the contact surface in shot. Clip the background tiles against the
   // eye before projecting so a zoomed-in camera never loses an entire row.
   const wall=phase==='wallAnchor'||phase==='brace',pitch=p.id==='pitch'
   const w=wall?.62:pitch?.298:.856,h=wall?.25:pitch?.352:.668
   const shades=wall?['#c6b8a2','#c0b49f','#c4b8a4']:pitch?['#945340','#945646','#8e503e']:['#536673','#576977','#5a6d78']
   const x0=wall?-r.wx.bw*.5:-p.width*.5-.35
   const y0=wall?0:-p.depth*.5-.22
   const lx=wall?r.wx.bw:p.width+.70,ly=wall?r.wx.dh:p.depth+.44
   const at=wall?(x,y)=>V(x,y,.012):(x,y)=>r.base.clone().addScaledVector(r.up,y).add(V(x,-.004,0))
   const forward=V();camera.getWorldDirection(forward)
   const tile=(x,y,n)=>{
    const l=Math.max(x,x0),rt=Math.min(x+w,x0+lx),bt=Math.min(y+h,y0+ly)
    if(rt<=l||bt<=y)return
    const corners=[at(l,y),at(rt,y),at(rt,bt),at(l,bt)]
    const cornersZ=corners.map(v=>v.clone().sub(camera.position).dot(forward)-camera.near*1.02)
    const poly=[]
    for(let i=0;i<4;i++){
     const j=(i+1)%4,a=cornersZ[i],b=cornersZ[j]
     if(a>0)poly.push(corners[i])
     if((a>0)!==(b>0))poly.push(corners[i].clone().lerp(corners[j],a/(a-b)))
    }
    if(poly.length>=3)path(poly,shades[n],wall?'#b3a68e':pitch?'#6c4235':'#3e505e',pitch?1.9:1)
   }
   for(let j=0;j*h<ly;j++)for(let i=0;i*w<lx+w;i++)tile(x0+i*w-(wall&&j%2?w*.5:0),y0+j*h,(7*i+11*j+i*j)%3)
  }
  if(phase==='fix'&&p.id==='pitch'&&g.bolt!=null&&batch(g)[g.bolt]?.kind==='mid'){
   return assemblyView(c,T,{traverseVisible(f){state.stage.traverseVisible(obj=>f(clampPane(T,obj)))}},camera)
  }
  return assemblyView(c,T,state.stage,camera)
 }
 const placing=phase==='deviceXY'&&indoors(A.section)?A.faces[A.section]:null
 if(placing||state.housePreview?.floor>=0||phase==='operation'&&g.operation?.view==='inside'){
  const preview=state.housePreview,index=preview?.index
  const cut=!placing&&(preview?.room??state.stage)?.children.find(o=>o.userData.houseInterior)
  // The cutaway is built once on edit. Reuse its packed meshes and depth
  // buffer while orbiting. The editable SVG map stays at native resolution.
  if(cut)return assemblyView(c,T,{isScene:true,roomDetail:state.roomDetail,traverseVisible:f=>cut.traverseVisible(f)},camera)
  // Draw on the same storey as the pointer ray. The apartment's physical
  // second floor is level zero in its editable plan.
  const design=placing?interiorPlan(p):p.houseDesign
  const s=placing?{level:placing.level,home:g.operation?.home??design.home,
   active:g.operation?.active??design.active,minute:g.operation?.minute??720}:
   preview?previewRoom(p,preview.floor,index):g.operation
  const o=placing?.origin??roomOrigin(p,r,s)
  const at=(x,z)=>o.clone().add(V(x,.03,z))
  const [floorWidth,floorDepth]=floorSize(s.home)
  const halfW=placing?placing.width/2:floorWidth/200,halfD=placing?placing.height/2:floorDepth/200
  const floor=design?.levels[s.level],finish=interiorFinish(p)
  if(floor){
   rect(at,halfW*2+.4,halfD*2+.4,finish.wall.color,'#394852',2)
   rect(at,halfW*2,halfD*2,finish.floor.color,'#35424c',1)
  }else for(const {id,bounds:[x,z,w,d]} of roomsFor(s.home,s.level)){
   rect((u,v)=>at(x/100+u,z/100+v),w/100,d/100,{living:'#302e2e',dining:'#22394c',bedroom:'#18403e'}[id]??'#28424b','#4e8096',2)
  }
  for(let i=Math.ceil(-halfW);i<=halfW;i++)line(at(i,-halfD),at(i,halfD),'#96aac428',1)
  for(let j=Math.ceil(-halfD);j<=halfD;j++)line(at(-halfW,j),at(halfW,j),'#96aac428',1)
  if(floor)for(const wall of floor.walls){
   const selected=index?.kind==='wall'&&index.id===wall.id
   for(const [x,z,w,d] of wallSegments(wall))
    rect((u,v)=>at(x/100+u,z/100+v),w/100,d/100,selected?gold:finish.wall.color,selected?'#ff8b22':'#293644',selected?3:1.3)
   for(const door of wall.doors){
    const [x,z,w,d]=doorRect(wall,door,17)
    const hot=index?.kind==='door'&&index.id===door.id
    rect((u,v)=>at(x/100+u,z/100+v),w/100,d/100,hot?gold:'#73cbb8',hot?'#ff8b22':'#29565f',hot?3:1)
   }
  }else for(const [x,z,w,d] of dividers(s.home,s.level)){
   rect((u,v)=>at(x/100+u,z/100+v),w/100,d/100,'#b1c7d4','#c3d8e6',1)
  }
  for(const a of s.home){
   if(a.level!==s.level)continue
   const [w,d]=size(a),x=a.x/100,z=a.z/100,on=isOn(s,a)
   const focus=a.id===(preview?s.selected:s.focus)
   const ink=focus?gold:on?mint:watts(a)?blue:'#9c8c79'
   rect((u,v)=>at(x+u,z+v),w/100,d/100,on?'#2d8574':watts(a)?'#1c4d6c':'#594b45',ink,focus?3:1.3)
   silhouette(path,at,a,on,ink)
   if(placing||preview||!watts(a)||s.editor==='move'){
    const loc=point(at(x,z))
    if(loc){
     const u=point(at(x+w/200,z)),v=point(at(x,z+d/200))
     if(!u||!v)continue
     const roomWidth=Math.hypot(u[0]-loc[0],u[1]-loc[1])*2
     const roomDepth=Math.hypot(v[0]-loc[0],v[1]-loc[1])*2
     // Keep a full-size, readable name in the selection control. Small
     // appliances on the floor plan use a short mark inside their footprint.
     c.font='bold 11px Manrope, sans-serif';c.textAlign='center';c.fillStyle='#ffecc6'
     const caption=furniture[a.type][0]
     const title=a.id===s.focus&&s.editor==='move'?'✚':localizeText(caption)
     const clear=Math.min(roomWidth,roomDepth)-3
     const short={tv:'TV',pc:'PC',washer:'WM',kettle:'WK',fridge:'K',fan:'V',dish:'GS',dryer:'T',lamp:'L',oven:'O'}
     if(clear>12){
      // German abbreviations such as GS are meaningless next to a
      // translated label. On small items use the translated initial.
      const label=c.measureText(title).width>clear?(title===caption&&short[a.type]||title.slice(0,1)):title
      c.strokeStyle='#071929';c.lineWidth=2.2
      c.strokeText(label,loc[0],loc[1]+3,clear)
      c.fillText(label,loc[0],loc[1]+3,clear)
     }
    }
   }
  }
  if(placing){
   // Follow the drag candidate without committing it to the saved plan.
   const m=A.getPose(A.hoverSite||g.custom),{w,h}=equipmentFootprint(placing,A.installed)
   const device=(u,v)=>m.at.clone().addScaledVector(m.right,u).addScaledVector(m.facing,v)
   const where=point(m.at),outlet=outletWorld(p,r.wx)
   if(outlet.level===placing.level){
    const plug=point(r.ac||outlet.point)
    if(plug){
     const [x,y]=plug,close=where&&Math.abs(where[0]-x)<37&&Math.abs(where[1]-y)<28
     const label=close?x+(where[0]>x?-1:1)*40:x
     c.save()
     c.lineWidth=2;c.strokeStyle='#fff';c.fillStyle='#00796c'
     if(close){
      c.beginPath();c.moveTo(x,y);c.lineTo(label,y);c.stroke()
      c.beginPath();c.arc(x,y,3,0,Math.PI*2);c.fill();c.stroke()
     }
     c.fillRect(label-13,y-9,26,18);c.strokeRect(label-13,y-9,26,18)
     c.font='bold 11px Manrope, sans-serif';c.fillStyle='#fff';c.textAlign='center'
     c.fillText('AC',label,y+4);c.restore()
    }
   }
   const ink=A.hoverSite?gold:A.fieldIssue()?'#ff604c':mint
   rect(device,w,h,'#122c3b','#183047',5)
   rect(device,w,h,'#122c3b',ink,2.4)
   rect(device,m.size.width,m.size.depth,'#506c80','#d1e6e9',1)
   line(device(-w*.26,h*.26),device(w*.26,h*.26),ink,2.3)
   // A screen-sized outline stays easy to locate around a small inverter.
   if(where){
    const corner=point(device(w/2,h/2))
    if(corner&&Math.hypot(corner[0]-where[0],corner[1]-where[1])<21){
     c.beginPath();c.arc(...where,22,0,Math.PI*2)
     c.strokeStyle='#163246';c.lineWidth=4;c.stroke()
     c.strokeStyle=ink;c.lineWidth=2;c.stroke()
    }
   }
  }
  return
 }
 if(phase==='delivery'){
  if(g.arrival===1&&fx?.truck){
   // Use the very same unpacked geometry and camera as WebGL. A tick on
   // a closed carton would hide the contents from low-power devices.
   const card=(bounds,height=0)=>{
    const center=bounds.getCenter(V()),size=bounds.getSize(V())
    return {w:size.z,h:size.x,at:(u,v)=>V(center.x+v,center.y+height,center.z-u)}
   }
   for(let id=1;id<=4;id++){
    const region=fx.truck.parcel(id,g.opening)
    const {w,h,at}=card(region)
    const opened=g.opening>=id
    rect(at,w+.018,h+.018,opened?'#c2af8a':'#d5a467','#ffdfae',2)
    if(!opened){
     for(const sign of [-1,1])line(at(sign*w*.297,-h*.5),at(sign*w*.297,h*.5),'#25695a',4)
     marker(at(0,0),String(id),gold)
     continue
    }
    if(id===1){
     // Keep a single full-size face on the pallet, matching the selected
     // invoice row in WebGL. Only the exposed edges repeat with quantity.
     const layers=fx.truck.parts.filter(part=>part.kind==='panel')
     const face=layers.find(part=>part.index===g.freightRow)??layers.at(-1)
     if(!face)continue
     const panel=PANELS.find(model=>model.model===face.node.name)
     // moveLoad turns the pallet by 90°, putting its long side along z.
     const a=panel?.l??w,b=panel?.h??h,flex=panel?.id==='flex'
     const depth=region.max.y-region.min.y
     const q=card(region,depth/2).at
     const edge=(x,f)=>q(x,b/2).add(V(0,(f-1)*depth,0))
     path([edge(-a/2,0),edge(a/2,0),edge(a/2,1),edge(-a/2,1)],'#475764','#aab9bf')
     for(let j=1;j<layers.length;j++)line(edge(-a/2,j/layers.length),edge(a/2,j/layers.length),'#142432',.85)
     const selected=g.freightRow>=0&&face.index===g.freightRow
     rect(q,a,b,'#182633',selected?gold:'#c4d2da',selected?3:1.6)
     const across=flex?6:18,along=flex?10:6
     const innerW=a-(flex?.052:.04),innerH=b-(flex?.092:.04)
     rect(q,innerW,innerH,'#112843','#607b8b',1)
     for(let j=1;j<across;j++){
      const x=(j/across-.5)*innerW,split=!flex&&j===9
      line(q(x,-innerH/2),q(x,innerH/2),split?'#adc0c8':'#557591',split?1.7:.9)
     }
     for(let j=1;j<along;j++){
      const y=(j/along-.5)*innerH
      line(q(-innerW/2,y),q(innerW/2,y),'#557591',.9)
     }
     continue
    }
    for(const piece of fx.truck.parts){
     if(piece.id!==id)continue
     const {w:a,h:b,at:q}=card(piece.bounds),kind=piece.kind
     const selected=g.freightRow===piece.index
     const outline=selected?gold:'#f1e4c9'
     if(kind==='battery'&&g.receipt.model==='sbmax'){
      maxFace((u,v)=>q(u-.026*a,-v),a*.91,b*.97,outline,selected?3:1.3)
      continue
     }
     rect(q,a*.97,b*.97,kind==='meter'?'#edf1ee':'#455965',outline,selected?3:1.3)
     if(['meter','device','battery'].includes(kind)){
      rect((u,v)=>q(u,v-.12*b),a*.67,b*.3,'#0c2232',mint)
      line(q(-a*.16,-b*.12),q(a*.16,-b*.12),mint,2)
     }else if(kind==='branch'){
      const {branch,qty}=g.receipt.items[piece.index],rows=Math.min(2,qty),cols=Math.ceil(qty/rows)
      for(let j=0;j<qty;j++){
       const place=(x,z)=>q(((Math.floor(j/rows)+.5+x)/cols-.5)*a,((j%rows+.5+z)/rows-.5)*b)
       for(const side of [-1,1]){
        const color=side>0?'#ff8b67':'#e0e6ea',y=side*.216
        line(place(-.35,y),place(-.05,y),color,2)
        for(let arm=0;arm<branch;arm++){
         const tip=y+.14*(arm-(branch-1)/2)
         line(place(-.05,y),place(.18,tip),color,2)
         line(place(.18,tip),place(.37,tip),color,2)
        }
       }
      }
     }else if(kind==='plug'){
      mc4Tray(c,point,q,a*.94,b*.94,g.receipt.items[piece.index]?.qty||1)
     }else if(kind==='ac'||kind==='dc'){
      for(const r of [.30,.39])path(Array.from({length:33},(_,j)=>q(r*a*Math.cos(j*Math.PI/16),r*b*Math.sin(j*Math.PI/16))),
       null,kind==='dc'&&r<.35?'#ed694b':'#07171e',3)
     }else{
      const count=g.receipt.items[piece.index]?.qty||1,cols=Math.ceil(Math.sqrt(count))
      const rows=Math.ceil(count/cols)
      for(let j=0;j<count;j++){
       const x=((j%cols+.5)/cols-.5)*a,z=((Math.floor(j/cols)+.5)/rows-.5)*b
       line(q(x-a*.33/cols,z),q(x+a*.33/cols,z),'#b9d1da',2)
      }
     }
    }
   }
   return
  }
  const x=W*(W/H<1?.5:.66),y=H*(W/H<1?.3:.48)
  const scale=Math.min(W*.75,H*.65)/480
  c.save();c.translate(x,y);c.scale(scale,scale)
  c.fillStyle='#54768a';c.fillRect(-308,104,616,4)
  if(g.arrival<1){
   c.translate((g.arrival-1)*300,0)
   c.fillStyle='#e2f1f4';c.fillRect(-202,-98,294,171)
   c.fillStyle=gold;c.fillRect(97,-53,94,126)
   c.fillStyle='#11344b';c.fillRect(109,-40,69,55)
   c.font='800 24px Manrope, sans-serif';c.textAlign='center';c.fillText('MINI POWER',-55,0)
   for(const a of [-145,137]){
    c.fillStyle='#061829';c.beginPath();c.arc(a,75,31,0,2*Math.PI);c.fill()
    c.fillStyle='#b2c4cd';c.beginPath();c.arc(a,75,13,0,2*Math.PI);c.fill()
   }
  }
  c.restore();return
 }
 const a=r.wx
 if(a&&r.residence.visible&&p.houseDesign){
  drawResidence(p,a,camera,{V,path,line},night,phase==='plan')
 }else if(a&&r.residence.visible){
  const w=a.bw/2,z=-a.extent,h=a.dh,mid=z/2
  const face='#264d61',side='#244357',roof='#44647a'
  for(const s of [-1,1])path([V(s*w,0,z),V(s*w,h,z),V(s*w,a.peak,mid),V(s*w,h,0),V(s*w,0,0)],side)
  for(const d of [z,0]){
   rect((x,y)=>V(x,h/2+y,d),2*w,h,face)
   if(d===0){
    for(let i=0;i<a.floors;i++)for(const q of [-1,0,1]){
     const x=q*w*.61,y=i*a.floorRise+1.52
     rect((u,v)=>V(x+u,y+v,d),1.26,1.52,'#13354a','#7fabbf')
     line(V(x,y-.76,d),V(x,y+.76,d),'#8fbad1',1)
    }
   }
  }
  if(a.flat)rect((x,y)=>V(x,a.flatY,mid+y),2*w,-z,roof)
  else for(const d of [z,0])path([V(-w,h,d),V(w,h,d),V(w,a.peak,mid),V(-w,a.peak,mid)],roof)
 }
 for(const [index,item] of (p.scenery||[]).entries()){
  if(item.kind==='zone'||item.kind==='skylight'||item.kind==='chimney'){
   const face=A.grounds[item.face],reserved=item.kind==='zone'
   if(!face||reserved&&!['plan','layout','scenery','deviceXY','place'].includes(phase)&&g.retrofitScreen!=='plan')continue
   const {w,h}=dimensions(item),angle=(item.yaw||0)*Math.PI/180
   const co=Math.cos(angle),si=Math.sin(angle)
   const at=(x,y)=>V().copy(item).addScaledVector(face.right,co*x-si*y).addScaledVector(face.up,si*x+co*y)
   const active=phase==='scenery'&&index===g.objectIndex
   const color=active?A.plotIssue()?'#ff785f':gold:reserved?'#ff9983':blue
   rect(at,w,h,reserved?'#ed4e455c':item.kind==='skylight'?'#417db0':'#995f4a',color,2)
   if(reserved)for(const side of [-1,1])line(at(-w/2,-side*h/2),at(w/2,side*h/2),color,1.5)
   if(active){
    const text=reserved?'Sperrfläche':item.kind==='skylight'?'Fenster':'Kamin'
    // At a distance the selection outline is enough. An opaque badge would
    // hide the very window or chimney the player is moving.
    const edges=[at(-w/2,0),at(w/2,0),at(0,-h/2),at(0,h/2)].map(point)
    if(edges.every(Boolean)){
     const [a,b,d,e]=edges
     if(Math.abs(e[1]-d[1])>38)marker(at(0,0),text,color,Math.abs(b[0]-a[0]))
    }
   }
   continue
  }
  if(item.face==='ground'&&['scenery','operation'].includes(phase)){
   const {w,h,t}=dimensions(item),angle=(item.yaw||0)*Math.PI/180
   const co=Math.cos(angle),si=Math.sin(angle)
   const at=(x,y,z)=>V(item.x+x*co+z*si,item.y+y,item.z+z*co-x*si)
   const active=phase==='scenery'&&index===g.objectIndex,color=active?A.plotIssue()?'#ff785f':gold:mint
   if(item.kind==='house'){
    const data=neighbourMetrics(item.variant)
    const x=data.width*item.scale/2,z=data.depth*item.scale/2,y=t*data.h/data.peak
    for(const s of [-1,1]){
     path([at(-x,0,s*z),at(x,0,s*z),at(x,y,s*z),at(-x,y,s*z)],'#406376')
     path([at(s*x,0,-z),at(s*x,0,z),at(s*x,y,z),at(s*x,t,0),at(s*x,y,-z)],'#294e63')
    }
    for(const s of [-1,1])path([at(-x,y,s*z),at(x,y,s*z),at(x,t,0),at(-x,t,0)],s>0?'#ab7155':'#794937',color)
   }else{
    const pine=item.kind==='pine',bottom=pine?.10:.29
    const ring=(y,k)=>Array.from({length:16},(_,i)=>at(w*k*Math.cos(i*Math.PI/8),y*t,h*k*Math.sin(i*Math.PI/8)))
    line(at(0,0,0),at(0,t*.84,0),'#977250',4)
    const lower=ring(pine?bottom:.45,.48),upper=ring(pine?.92:.81,pine?.09:.38)
    for(let i=0;i<16;i++){
     const next=(i+1)%16
     path([lower[i],lower[next],upper[next],upper[i]],pine?'#236655':'#40855a','#427858',.7)
    }
    path(upper,pine?'#337962':'#68a866',color)
    line(at(0,t*.9,0),at(0,t,0),'#74b97b',3)
   }
   if(active){
    rect((x,z)=>at(x,0,z),w,h,null,color,2)
    line(at(w/2,0,h/2),at(w/2,t,h/2),color,2)
    marker(at(w/2,t,h/2),t.toFixed(1).replace('.',',')+' m',color)
   }
   continue
  }
  if(Number.isFinite(item.x))marker(V(item.x,item.y||0,item.z),{tree:'Baum',house:'Haus',pine:'Tanne',skylight:'Fenster',chimney:'Kamin'}[item.kind]||'Objekt')
 }
 if(fx?.kind==='access'||phase==='climb'){
  const {foot,head,direction,spans}=fx?.dim||ladderDimensions(r)
  const placed=phase==='climb'||fx.step===3
  const rail=(a,b,color,width)=>{
   line(a,b,'#08182285',width+3)
   line(a,b,color,width)
  }
  if(phase!=='safety'){
   for(const side of [-1,1]){
    const x=r.X+side*.43
    line(V(x,0,2.06),V(x,r.high+1.06,2.06),'#7594a6',4)
    line(V(x,r.high+.99,2.06),V(x+.8*side,r.high+.99,2.06),gold,4)
   }
   if(!placed&&fx.outline.visible){
    for(const side of [-1,1]){
     const shift=V(.275*side,0,0)
     rail(foot.clone().add(shift),head.clone().add(shift),'#63ffd0ac',7)
    }
    for(const span of spans){
     const end=foot.clone().addScaledVector(direction,span)
     line(end.clone().add(V(-.275,0,0)),end.clone().add(V(.275,0,0)),'#63ffd087',3)
    }
   }
  }
  if(phase!=='climb'){
   rect((x,y)=>fx.caseAt.clone().add(V(x,y,0)),.7,.32,'#172a36',gold,3)
   line(fx.caseAt.clone().add(V(-.12,.18,0)),fx.caseAt.clone().add(V(.12,.18,0)),'#d8e6e9',4)
  }
  // Only solid geometry enters the depth pass. Hands, sleeves and rungs
  // then occlude each other just as they do during the assembly close-ups.
  assemblyView(c,T,{traverseVisible(f){r.sc.l.traverseVisible(f);state.stage.traverseVisible(f)}},camera)
  if(phase==='climb')marker(V(r.X,.94+g.step*(r.high-.21)/8,2.6),'↑ '+g.step+' / 8',gold)
  return
 }
 if(phase==='wire'&&(fx?.kind==='plug'||fx?.kind==='pv')){
  const {socket,axis,gap}=fx,pose=A.pose
  const design=g.plan.design
  const first=fx.branch&&design?.cables?design.cables.indexOf(fx.port):-1
  const pair=first>=0?loom?.run(first,design):null
  if(pair?.trunk&&fx.kind==='pv'){
   // The Y is at the array. Show the paired mouldings side by side
   // in the plane of this junction, even if the device is indoors.
   const {spread,kind}=pair.branch
   const at=(x,z)=>socket.clone().addScaledVector(spread,x).addScaledVector(axis,z)
   const q=point(socket),tip=point(at(0,.079))
   if(!q||!tip)return
   const scale=Math.max(.6,Math.hypot(q[0]-tip[0],q[1]-tip[1])/79)
   c.lineCap='butt'
   for(const side of [-1,1]){
    const root=side*.044,band=side>0?'#f0684c':'#afc2d1',hub=at(root,.036)
    if(fx.prepared)line(at(side*.008,-.074),at(root,0),'#101722',7*scale)
    line(at(root,0),hub,'#0c1820',14*scale)
    line(at(root,.009),at(root,.014),band,15*scale)
    for(let i=0;i<kind;i++){
     const x=root+(i-(kind-1)/2)*(kind===3?.024:.033)
     if(fx.prepared)line(at(x,.079),at(x*1.35,.157),'#101722',7*scale)
     line(hub,at(x,.059),'#0c1820',11*scale)
     line(at(x,.056),at(x,.079),'#273944',13*scale)
     line(at(x,.069),at(x,.073),band,14*scale)
    }
   }
   marker(at(0,-.038),'Y'+fx.port,inputInk[fx.port-1])
   return
  }
  const across=pose.size.sidePorts?pose.facing:pose.right
  const at=(x,y,z=0)=>socket.clone().addScaledVector(across,x).addScaledVector(pose.up,y).addScaledVector(axis,z)
  if(g.dev==='sbmax'){
   // Each of the three independent inputs is a pair on the left side.
   // Place the hotspot between the two matching contacts, as in 3D.
   const [w,h,d]=maxCase.sbmax
   const shell=pose.center.clone().sub(socket)
   const x=shell.dot(across),y=shell.dot(pose.up),wall=shell.dot(axis)+w/2
   const plate=(u,v)=>at(x+u,y+v,wall)
   rect(plate,d,h,'#57595e','#adb7bf',1.8)
   rect((u,v)=>plate(u-d/2+.049,v),.098,h,'#36383e','#868b94')
   rect((u,v)=>plate(u+.039,v+h/2-.07),.218,.042,'#15171a','#777e85')
   const a=point(socket),b=point(at(0,.01,0))
   if(!a||!b)return
   const scale=Math.max(.6,Math.hypot(a[0]-b[0],a[1]-b[1])/10)
   c.lineCap='butt'
   for(let i=2;i>=0;i--){
    const active=i+1===fx.port,live=g.cables.includes(i+1)
    const level=pose.port(i).sub(socket).dot(pose.up)
    for(const sign of [-1,1]){
     const u=sign*maxPVSpread,band=sign>0?'#eb785c':'#bdc9d1'
     const barrel=(start,end,size,ink)=>line(at(u,level,start),at(u,level,end),ink,size*scale)
     barrel(wall,0,15,'#0c1017')
     barrel(wall,-.008,17,active?gold:live?mint:'#626972')
     barrel(-.004,0,15,band)
     if(!live&&!(active&&fx.kind==='plug'))continue
     const z=live?0:.067*(gap??1)
     const turn=live&&level>0?1:-1
     const tail=[at(u,level,z+.04),at(u,level,z+.055),at(u,level+turn*.012,z+.078),at(u*1.1,level+turn*.36,z+.135)]
     path(tail,null,'#090d14',6*scale)
     barrel(z-.007,z,7,'#c9d2d7')
     barrel(z,z+.046,14,'#111a22')
     barrel(z+.004,z+.008,15,band)
     for(let j=0;j<3;j++)barrel(z+.028+j*.005,z+.03+j*.005,15,'#41515c')
    }
   }
   if(fx.kind==='pv')marker(at(0,.023),fx.label,gold)
   return
  }
  const face=(x,y)=>at(x,y,-.035)
  rect(face,.42,.3,'#334958','#8ca7b7',2)
  const sleeve=(a,b,width,color)=>line(at(0,0,a),at(0,0,b),color,width)
  const scale=Math.min(W,H)/470
  c.lineCap='butt'
  sleeve(-.035,0,31*scale,'#0c1820')
  sleeve(-.028,-.02,32*scale,'#7f929e')
  sleeve(-.006,0,32*scale,gap===0?mint:gold)
  // Only legacy or individually routed branches attach at the device.
  if(fx.branch&&!pair?.trunk){
   const z=.052*(gap??1)
   for(const side of [-1,1]){
    const root=side*.009,band=side>0?'#f0684c':'#afc2d1',y=side*.023
    const hub=at(0,y,z+.035)
    line(at(0,root,z),hub,'#0c1820',13*scale)
    line(at(0,root,z),at(0,root,z+.006),band,12*scale)
    for(let i=0;i<fx.branch;i++){
     const v=y+.014*(i-(fx.branch-1)/2)
     const tip=at(0,v,z+.079),bend=at(0,v,z+.055)
     if(fx.prepared)path([tip,at(0,v,z+.09),at(0,v*2,z+.15),at(0,v*4-.04,z+.26)],null,'#101722',6*scale)
     line(hub,bend,'#0a161d',10*scale)
     line(bend,tip,'#101d27',12*scale)
     line(at(0,v,z+.068),at(0,v,z+.073),band,13*scale)
    }
   }
   if(fx.kind!=='plug')marker(at(0,.062),fx.label,gold)
  }else if(fx.kind==='plug'){
   const z=.067*gap
   path([at(0,-.22,.08),at(0,-.062,.07+z),at(0,0,z+.04)],null,'#101722',12*scale)
   sleeve(z-.012,z,9*scale,'#cbd2d5')
   sleeve(z,z+.045,23*scale,'#0c1820')
   sleeve(z+.011,z+.018,24*scale,gold)
   for(let j=0;j<3;j++)sleeve(z+.023+j*.006,z+.026+j*.006,25*scale,'#465966')
  }else marker(at(0,.062),fx.label,gold)
  return
 }
 if(phase==='scenery'&&g.plotReturn==='plan'&&!g.adjusting||phase==='plan'&&!g.specs)return
 const coords=(x,y)=>r.origin.clone().addScaledVector(r.up,y).add(V(x,0,0))
 if(!['deviceXY','wire','place','route','check','operation'].includes(phase)){
  rect(coords,p.width,p.depth,'#345e724f','#92bbcf',1.8)
  for(let i=1;i<Math.floor(p.width*2);i++)line(coords(i*.5-p.width/2,p.depth/2),coords(i*.5-p.width/2,-p.depth/2),'#8bdbff42',1)
 }
 const sunlight=phase==='day'&&g.sunview?dayShadows(c,g,r,V,point,state.stage?.userData?.weatherView):null
 sunlight?.ground(coords)
 const draft=phase==='operation'&&['plan','review'].includes(g.retrofitScreen)&&g.retrofitPlan
 const maxPreview=phase==='operation'&&g.retrofitScreen==='review'&&state.stage?.userData?.maxPreview
 const order=phase==='operation'&&g.retrofit?.order
 const upgrade=order?.kind==='panel'&&fx?.retrofit?.panels
 const connecting=upgrade&&['connect','test'].includes(order.phase)
 const focusPanel=connecting&&order.phase==='connect'?upgrade.first+order.connected:-1
 function routes(behind){
  if(maxPreview||!loom&&!connecting)return
  const compare=phase==='wirePlan'
  const record=compare&&!g.priorView&&state.proposal?state.proposal.plan:g
  const focus=compare?g.lineFocus:null
  const joins=[]
  c.save()
  c.lineJoin='round'
  for(const id of [...(connecting?upgrade.plan:p).layout.keys(),'ac']){
   const next=connecting&&id!=='ac'
   if(id==='ac'){
    if(!loom||!compare&&!g.readyAC&&!g.ac)continue
   }else if(next?focusPanel>=0&&id>focusPanel:!record.cables?.[id])continue
   const sibling=focus!=null&&focus!==id
   if(sibling&&(id==='ac'||focus==='ac'||record.cables[id]!==record.cables[focus]))continue
   const route=next?upgrade.loom.run(id):loom.run(id,record)
   if(!route?.pts?.length||sibling&&!route.trunk)continue
   const mppt=g.dev==='sbmax'?(next?order.cablesAfter:record.cables)?.[id]:route.mppt
   const ink=behind?'#7ea5b47a':id==='ac'?blue:inputInk[mppt-1]??gold
   path(route.pts,null,id===focusPanel?mint:ink,id===focusPanel?4:behind?1.5:3)
   // The first branch owns the common run, including when a different
   // module in that group has focus. Older point-to-point saves have none.
   if(route.trunk&&!route.branch.slot){
    path(route.trunk.pts,null,ink,behind?1.5:3)
    if(!behind)joins.push([route.trunk.pts[0],ink])
   }
  }
  // Wire-plan labels come from the same HTML pins as in the 3D view.
  for(const [v,ink] of joins){
   const q=point(v)
   if(!q)continue
   c.beginPath();c.arc(q[0],q[1],5,0,Math.PI*2)
   c.fillStyle='#061d2b';c.fill()
   c.strokeStyle=ink;c.lineWidth=2;c.stroke()
  }
  c.restore()
 }
 if(sunlight)routes(true)
 // A reserved patch is on the supporting surface, below the opaque cells.
 // Project just the blocked part onto the module, including rotated arrays.
 const zones=['plan','layout','scenery'].includes(phase)?p.scenery?.filter(o=>o.kind==='zone'):null
 function hatch(at,f,piece,s,area){
  const project=(x,y)=>{
   const u=area.u-piece.u+x,v=area.v-piece.v+y
   return at(u*s.c+v*s.s,(v*s.c-u*s.s)*f.h/s.v)
  }
  const corners=(fn,w,h)=>[fn(-w/2,-h/2),fn(w/2,-h/2),fn(w/2,h/2),fn(-w/2,h/2)].map(point)
  const panel=corners(at,f.w,f.h),block=corners(project,area.w,area.h)
  if(panel.includes(null)||block.includes(null))return
  const trace=pts=>{
   c.beginPath();c.moveTo(...pts[0])
   for(let j=1;j<4;j++)c.lineTo(...pts[j])
   c.closePath()
  }
  c.save()
  trace(panel);c.clip()
  trace(block);c.fillStyle='#ed4e45ac';c.fill()
  c.strokeStyle='#ff9983';c.lineWidth=2;c.stroke();c.clip()
  const xs=panel.map(a=>a[0]),ys=panel.map(a=>a[1])
  const top=Math.max(0,Math.min(...ys)),bottom=Math.min(H,Math.max(...ys))
  const left=Math.max(0,Math.min(...xs)),right=Math.min(W,Math.max(...xs))
  c.beginPath();c.strokeStyle='#ffe4b9';c.lineWidth=2
  for(let x=left-(bottom-top);x<right;x+=11){c.moveTo(x,bottom);c.lineTo(x+bottom-top,top)}
  c.stroke();c.restore()
 }
 const panes=connecting?upgrade.frames:sunlight?.panes??diagramPanels(r,p,slot,draft?.slots)
 const assembly=phase==='arrayShot'?new Map(fx.arrivals.map(f=>[f.pending.index,f.pending.panel])):null
 for(const [i,f] of panes.entries()){
  const arriving=assembly?.get(i)
  if(arriving&&!arriving.visible)continue
  const piece=p.layout[i],proposed=draft&&i>=p.count
  const active=proposed?draft.selected===i-p.count:i===focusPanel||i===g.pick,edit=i===g.edit&&phase==='layout'
  const ink=edit||active?gold:mint
  let at=arriving?(x,y)=>f.at(x,y,.035).add(arriving.position):(x,y)=>f.at(x,y,.035)
  if(active&&phase==='align'){
   rect(at,f.w,f.h,'#548d8d77',mint,2.4)
   at=fx?.hooks?(x,y)=>fx.m.localToWorld(V(x,y,.046)):(x,y)=>f.at(x+g.dx,y+g.dy,.046)
  }else if(active&&fx?.kind==='lift')at=(x,y)=>fx.panelLift.localToWorld(V(x,y,0))
  const ghost=!g.built[i]&&!active&&['rack','slot','safety','access'].includes(phase)
  rect(at,f.w,f.h,proposed?'#125d70be':ghost?'#16496299':sunlight?.color??'#08263f',ghost?blue:ink,edit||active?3:2)
  for(let j=1;j<8;j++){
   const k=j/8-.5
   line(at(k*f.w,-f.h/2),at(k*f.w,f.h/2),'#5094bf99',.9)
   line(at(-f.w/2,k*f.h),at(f.w/2,k*f.h),'#5094bf99',.9)
  }
  sunlight?.paint(f)
  let warning
  if(zones?.length){
   const s=footprint(p,piece)
   for(const zone of zones)if(blockingProp(p,piece,s,[zone])){
    const area=exclusionArea(p,zone)
    hatch(at,f,piece,s,area)
    // Keep the module number away from small blocked areas.
    const x=area.u-piece.u,y=area.v-piece.v
    warning??=at((x*s.c+y*s.s>0?-.34:.34)*f.w,(y*s.c-x*s.s>0?-.30:.30)*f.h)
   }
  }
  if((phase==='layout'||phase==='plan')&&p.count<=12)marker(warning??at(0,0),'M'+(i+1),warning?'#ff9983':ink)
  if(proposed)marker(at(0,0),String(i-p.count+1),ink)
 }
 if(upgrade&&order.phase==='place')assemblyView(c,T,fx.retrofit.root,camera)
 if(!sunlight)routes(false)
 if(phase==='route'&&loom){
  const route=loom.pending().current
  if(route?.pts?.length)path(route.pts,null,mint,3)
 }
 const mounted=phase==='deviceXY'&&g.custom?A.getPose(g.custom):maxPreview||A.pose
 if(mounted?.center){
  if(mounted.rig?.towers.length>1){
   const {towers,hub}=mounted.rig
   function cabinet(at,size,label){
    const {width:w,depth:d,height:h}=size
    const atWorld=(x,y,z)=>mounted.local(at.clone().add(V(x,y,z)))
    rect((x,z)=>atWorld(x,h,z),w,d,'#5e7d8f',blue)
    rect((x,y)=>atWorld(x,h/2+y,d/2),w,h,'#233d4c',mint)
    const l=point(atWorld(-w/2,h/2,0)),r=point(atWorld(w/2,h/2,0))
    if(l&&r&&Math.hypot(l[0]-r[0],l[1]-r[1])>32)marker(atWorld(0,h/2,d/2),label,gold)
   }
   for(const [i,tower] of towers.entries())cabinet(tower.at,tower.size,String(i+1))
   if(hub)cabinet(hub.position,hub.userData.size,'AC')
  }else if(g.dev==='sbmax')maxCabinet(mounted)
  else if(phase!=='wirePlan'||g.lineFocus==null)marker(mounted.center,'PV',gold)
  if(!(phase==='operation'&&g.dev==='sbmax'&&g.retrofitScreen)&&(phase!=='wirePlan'||g.lineFocus==null))marker(r.ac,'AC',blue)
 }
 const wx=state.stage?.userData?.weatherView
 if(wx&&(phase==='day'||phase==='operation'&&g.operation?.view==='outside')){
  const seconds=matchMedia('(prefers-reduced-motion: reduce)').matches?0:performance.now()/1000
  drawWeather(c,wx.kind,seconds,wx.fall)
 }
}
