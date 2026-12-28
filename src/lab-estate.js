// Three independent comparison plots use the same metre-based coordinate frame.
// No renderer, light or clock lives here. All simulation values belong to the caller.
import * as T from 'three'
import {group,box,rod,V,rad} from './art.js'
import {panel as gamePanel,maxCarrier} from './equipment.js'
import {importedTigoLead} from './tigo-model.js'
import {maxMount,maxStudyPose} from './max-stand.js'
import {maxRestraint} from './max-restraint.js'
import {PANELS} from './rules.js'
import {makeLabHardware} from './lab-hardware.js'
import {acStand} from './retrofit-ac-scene.js'
import {floor as acFloor,acStudyBay} from './retrofit-ac-layout.js'
import {mc4End} from './mc4.js'
import {sidePair,rightPV} from './storage-terminals.js'
import {branchEnd} from './pv-branches.js'
import {collectorFrame} from './pv-collector.js'
import {moduleFace} from './wiring.js'
import {maxArray,maxStrings} from './solarbank-max-spec.js'
import {retrofitHub} from './retrofit-parts.js'
import {installedIds,installedStacks} from './lab-installed.js'
import {spatialPlan,roofAt,railAt,panelTerminal,collectorPaths,maxSeries} from './lab-spatial.js'
import {grounds,building,room,batch,contact} from './lab-estate-building.js'

const {PI,min,max,cos,sin,abs}=Math, clamp=T.MathUtils.clamp
const xyz=p=>V(p.x,p.y,p.z)
const fixed=(n,a=0)=>Number.isFinite(n)?n:a
const signed=[-1,1]
const sideBank=id=>['sb3pro','sb4pro','sbmax','sxt500','sxt500pro','sf800pro2','sf2400pro'].includes(id)
const off=new T.Matrix4().makeScale(0,0,0)
const faceGeo=new T.PlaneGeometry()
const hitGeo=new T.BoxGeometry()
const hitMaterial=new T.MeshBasicMaterial({visible:false})
const dot=new T.SphereGeometry(1,8,6)
const faces=new Map()
const basicBlue=new T.MeshBasicMaterial({color:0x91f6ff,toneMapped:false})
const basicWarm=new T.MeshBasicMaterial({color:0xffbf55,toneMapped:false})
const body=0x19232b, metal=0x55646b, steel=0x9caab0

function laminate(spec){
 if(faces.has(spec.id))return faces.get(spec.id)
 // Reuse the game's actual unbroken black laminate, not a cropped product photo.
 // Its high-detail connectors are omitted in this smaller three-panel display.
 let map=null,layout
 if(typeof document!=='undefined'){
  const model=gamePanel(null,spec)
  model.traverse(o=>{
   if(o.material?.userData.pv&&!o.material.userData.pv.back){
    map=o.material.map;layout=o.material.userData.pv
   }
  })
 }
 // Near noon, normal incidence aligns the default camera with the sun.
 // Limit the broad reflection so an entire black module cannot turn white.
 const m=new T.MeshPhongMaterial({map,color:map?0xf8fcff:0x17232f,
   specular:new T.Color(.0026,.0032,.0042),shininess:39})
 if(layout)m.userData.pv=layout
 faces.set(spec.id,m)
 return m
}
function moduleType(p){
 const id=String(p.model||'').toLowerCase()
 return PANELS.find(a=>a.id===id||a.model.toLowerCase()===id)
  ||PANELS.find(a=>a.wp===p.wp)||PANELS.find(a=>a.id==='joly')
}
function pvArray(parent,plan,project){
 const {house:h}=plan
 const structure=group(parent),proxies=group(parent),panels=[],bounds=new T.Box3()
 const skin=new Map()
 const panelXY=(p,x,y,z=0)=>p.position.clone().add(V(x,y,z).applyQuaternion(p.quaternion))
 const bars=[]
 for(const [index,item] of plan.panels.entries()){
  const site=item.site??plan.site
  const {w,h:height}=item,spec=moduleType(item),flex=spec.id==='flex',th=spec.th
  const portrait=height>w
  const p=group(proxies,item.x,item.y,item.z)
  p.rotation.set(rad(item.tilt-90),rad(item.yaw||0),0,'YXZ')
  p.userData.panelIndex=index;p.userData.model=item.model;p.userData.wp=item.wp
  p.name='PV '+(index+1)
  const hit=new T.Mesh(hitGeo,hitMaterial)
  hit.scale.set(w,height,max(th,.008));hit.userData.panelIndex=index;p.add(hit)
  panels.push(p)
  for(const a of signed)for(const b of signed)bounds.expandByPoint(panelXY(p,a*w/2,b*height/2))
  const frame=group(structure,item.x,item.y,item.z);frame.quaternion.copy(p.quaternion)
  const face=group(frame,0,0,th/2+.001)
  if(portrait)face.rotation.z=PI/2
  face.scale.set(portrait?height:w,portrait?w:height,1)
  const m=laminate(spec)
  if(!skin.has(m))skin.set(m,[])
  face.updateMatrix();frame.updateMatrix()
  skin.get(m).push({index,matrix:frame.matrix.clone().multiply(face.matrix)})
  const optimized=!flex&&project.panels?.[index]?.tigo===true
  if(optimized){
   // The solid proxy would bury the clips and both module leads.
   // Keep the instanced active skin and fit the same open frame underneath.
   const fitted=gamePanel(parent,{...spec,tigo:true},portrait,true)
   fitted.position.copy(frame.position);fitted.quaternion.copy(frame.quaternion)
   fitted.userData.panelIndex=index
   if(project.origin==='UE5')importedTigoLead(fitted)
   box(frame,0,0,th/2-.002,w-.004,height-.004,.005,body)
  }else box(frame,0,0,-.001,w,height,th,body)
  for(const s of signed){
   if(!flex&&!optimized){
    // Black anodised extrusion and shallow inner lip, with no central white seam.
    box(frame,s*(w/2-.011),0,.003,.022,height,th+.004,0x293138)
    box(frame,0,s*(height/2-.011),.003,w-.044,.022,th+.004,0x252f35)
   }
   if(site==='pitch'||site==='wall'||site==='balcony'){
    box(frame,s*w*.31,0,-.045,.042,height*.98,.045,metal)
    for(const t of signed)box(frame,s*w*.31,t*(height/2-.006),0,.055,.036,.06,steel)
   }
  }
  if(site==='pitch'){
   for(const s of signed){
    box(frame,0,s*height*.3,-.069,w+.014,.049,.043,steel)
    for(const t of signed){
     const top=panelXY(p,t*w*.31,s*height*.3,-.069)
     const foot=V(top.x,roofAt(h,top.z),top.z)
     if(top.y>foot.y)rod(structure,foot,top,.024,metal)
    }
   }
  }else if(site==='garden'||site==='flat'){
   const floor=site==='flat'?h.flatY:0
   const rack=group(structure,item.x,0,item.z);rack.rotation.y=rad(item.yaw||0)
   const c=cos(rad(item.tilt)),r=sin(rad(item.tilt)),z=height*c*.416
   for(const s of signed){
    const x=s*w*.33
    box(rack,x,floor+.034,0,.065,.068,max(.42,z*2+.1),metal)
    box(frame,x,0,-.049,.045,height*.98,.057,metal)
    for(const t of signed){
     const tip=V(x,item.y+t*height*r*.416-.049*c,-t*z-.049*r)
     rod(rack,V(x,floor+.047,-t*max(.16,z)),tip,.023,metal)
     box(frame,x,t*(height/2-.004),0,.04,.031,.061,steel)
    }
    box(rack,x,floor+.092,-max(.108,z*.46),.265,.065,.18,0x928e84)
   }
  }else if(site==='balcony'||site==='wall'||site==='fence'){
   const fence=site==='fence'?railAt(plan,item):null
   const tied=site==='balcony'&&item.model==='flex'&&h.type==='apartment'&&h.deckDepth===1.8
   const rail=site==='balcony'?h.deckDepth:fence?.z||0
   for(const s of signed){
    const x=s*w*.31
    for(const t of signed){
     const top=panelXY(p,x,t*height*.452,fence||tied?-.014:-.04)
     const back=V(top.x,top.y,rail+.019)
     if(site==='balcony'){
      const hanger=item.y+(height/2+.075)*sin(rad(item.tilt))-.042*cos(rad(item.tilt))
      back.y=clamp(!tied&&t>0?hanger:top.y,h.deckY+.1,h.deckY+h.railHeight)
      back.x=.138*Math.round((top.x+h.deckWidth/2-.054)/.138)-h.deckWidth/2+.054
      if(tied)box(frame,x,t*height*.452,-.014,.023,.082,.065,body)
     }else if(fence){
      const pitch=fence.w/Math.ceil(fence.w/.12)
      back.x=fence.x-fence.w/2+(Math.floor((top.x-fence.x+fence.w/2)/pitch)+.5)*pitch
      back.y=clamp(top.y,fence.y+.07,fence.y+fence.h-.07)
      box(frame,x,t*height*.452,-.014,.023,.082,.065,body)
     }
     if(top.distanceTo(back)>.015)rod(structure,top,back,.017,metal)
     box(structure,back.x,back.y,back.z-.026,.062,.068,.096,steel)
    }
   }
  }
  // Slim output lamps belong on the rail, never on a PV cell.
  const led=group(frame,0,-height*.5-.014,.008)
  led.updateMatrix()
  bars.push(frame.matrix.clone().multiply(led.matrix).scale(V(min(w*.28,.34),.018,.024)))
 }
 const layers=[]
 for(const [material,items] of skin){
  const front=new T.InstancedMesh(faceGeo,material,items.length)
  front.receiveShadow=true
  items.forEach(({matrix},i)=>{front.setMatrixAt(i,matrix);front.setColorAt(i,new T.Color())})
  parent.add(front);layers.push({front,items})
 }
 const lamps=new T.InstancedMesh(hitGeo,basicBlue,bars.length)
 bars.forEach((m,i)=>lamps.setMatrixAt(i,m))
 lamps.frustumCulled=false;parent.add(lamps)
 batch(structure)
 const color=new T.Color(),lamp=new T.Matrix4(),scale=V()
 const update=({perPanel=[]})=>{
  let changed=false
  for(const {front,items} of layers){
   let dirty=false
   for(let j=0;j<items.length;j++){
    const i=items[j].index, power=max(0,fixed(perPanel[i])),p=panels[i]
    if(p.userData.watts===power)continue
    dirty=true;changed=true
    p.userData.watts=power
    const ratio=clamp(power/(p.userData.wp||500),0,1.12)
    front.setColorAt(j,color.setRGB(.75+.33*ratio,.87+.51*ratio,1.04+.75*ratio))
    lamps.setMatrixAt(i,power>.1?lamp.copy(bars[i]).scale(scale.set(.2+.8*min(1,ratio),1,1)):off)
   }
   if(dirty)front.instanceColor.needsUpdate=true
  }
  if(changed)lamps.instanceMatrix.needsUpdate=true
 }
 return {panels,update,bounds}
}

function originalHardware(v,r){
 if(r.microPair){
  const units=v.microPair.map((i,n)=>makeLabHardware({i,innerTail:n?-1:1}))
  // Keep the two PV hosts at indices 0 and 1. The AC cabinet has no DC inputs.
  const bank=v.acStorage&&v.b?makeLabHardware({...v,i:null,integrated:true,plant:null}):null
  return {...units[0],battery:bank?.battery||null,towers:units.map(u=>u.inverter),
   update(state){for(const u of units)u.update(state);bank?.update(state)},
   dispose(){for(const u of units)u.dispose();bank?.dispose()}}
 }
 // One disposable model per saved pose. Identical heads can have different
 // modules, positions and wiring. Their displayed SOC is the fleet estimate.
 const units=installedStacks(r).map(({dev,pack,count},index)=>{
  const id=installedIds[dev],ac=dev==='hiAC'
  // Keep the surveyed head pose, but take the test lane's own exact pack
  // sequence. A zero-length list explicitly removes the original modules.
  const tower=v.plant?.towers?.[index]
  const override=tower?.key===id&&Array.isArray(tower.packs)
  const unit=makeLabHardware({b:{id},integrated:!ac,i:ac?{id:'hms16004wb',kind:'micro',brand:'Hoymiles',mppt:4}:null,
   ...(override?{installed:true,plant:{towers:[tower]}}:{}),
   units:count?{[pack==='stream5000'?'stream5000ext':pack]:count}:{},usable:v.usable??v.cap})
  unit.battery.userData.towerIndex=index
  unit.battery.userData.restacked=override&&(tower.packs.length!==count||
   tower.packs.some(p=>p!==(pack==='stream5000'?'stream5000ext':pack)))
  return unit
 })
 const hub=r.box?retrofitHub(r.hub):null
 if(hub){
  const {width:x,height:y,depth:z}=hub.userData.size
  hub.userData.size={x,y,z}
 }
 return {...units[0],towers:units.map(u=>u.battery),aux:units[1]?.battery,hub,
  update(state){for(const unit of units)unit.update(state)},
  dispose(){for(const unit of units)unit.dispose();hub?.removeFromParent()}}
}
const lawnY=-.0175 // lab-estate-building.grounds, top of the turf
// Lab hardware is bottom-centred. Use the actual modules in this lane
// and the surveyed base, even after a comparison changes the tower height.
function maxSupport(stand,obj,location,plan,floor){
 const {id,units}=obj.userData
 if(id!=='sbmax')return false
 const packs=units?.bp7000??0
 const battery={...location,...obj.position}
 const pose=maxStudyPose({...plan,battery},packs,id)
 const {house:h}=plan
 if(!pose.vertical){
  if(h.roof!=='flat'&&['roof','rearRoof'].includes(battery.face)){
   pose.f.tilt=h.pitch
   floor=roofAt(h,battery.z)
  }else if(!floor)floor=lawnY
  pose.base=max(0,battery.y-floor)
  // A low reference platform has no room for adjustable legs.
  if(pose.base<.024){
   if(pose.base)box(stand,0,-pose.base/2,0,pose.size.width+.02,pose.base,pose.size.depth+.19,metal)
   pose.base=0
   maxRestraint(stand,maxMount(pose,packs,id))
   return true
  }
 }
 const fixing=maxMount(pose,packs,id)
 if(!fixing.supported)return false
 maxCarrier(group(stand,0,pose.size.height/2,0),pose,fixing)
 return true
}
function equipment(parent,v,plan){
 const rig=v.installed&&!!v.microPair===!!plan.rig?.microPair&&plan.rig
 const hardware=rig?originalHardware(v,rig):makeLabHardware(v), {battery,inverter,aux,hub}=hardware
 const towers=hardware.towers||[battery,aux].filter(Boolean)
 const d=plan.device, h=plan.house, balcony=plan.site==='balcony'
 const coords=d?xyz(d):V(1.5,balcony?h.deckY:0,.32)
 const size=g=>g?.userData.size||{x:.57,y:.52,z:.26}
 const mount=(obj,pos,yaw,tilt)=>{
  if(!obj)return
  obj.position.copy(pos);obj.rotation.set(-rad(tilt||0),rad(yaw||0),0,'YXZ')
  parent.add(obj)
 }
 const maxAC=battery?.userData.id==='sbmaxac'
 const storage=maxAC?acStudyBay(plan,battery.userData.units?.bp7000,v.acStorage==='sbmaxac'):plan.battery||d
 const origin=storage?xyz(storage):coords.clone()
 const yaw=storage?.yaw||0
 const axis=V(cos(rad(yaw)),0,-sin(rad(yaw)))
 const clearance=(size(inverter).x+size(battery).x)*.5+(inverter?.userData.mc4?.165:.13)
 if(rig?.primary==='hiAC'&&battery?.userData.restacked&&inverter)
  coords.y=origin.y+size(battery).y+.07
 const surveyed=maxAC||v.acStorage&&plan.battery
 const stacked=!surveyed&&plan.battery&&d&&coords.y-origin.y>=size(battery).y-.01
 if(!surveyed&&battery&&inverter&&!stacked&&origin.distanceTo(coords)<clearance){
   origin.addScaledVector(axis,coords.x>0?-clearance:clearance)
 }
 mount(inverter,coords,d?.yaw,d?.tilt)
 mount(battery,origin,yaw,storage?.tilt)
 const poses=[storage,rig?.second,rig?.third]
 if(rig)for(let i=1;i<towers.length;i++){
  const pos=poses[i]
  mount(towers[i],xyz(pos),pos.yaw,pos.tilt)
 }
 if(aux&&!rig)mount(aux,origin.clone().addScaledVector(axis,(coords.x>0?-1:1)*((size(battery).x+size(aux).x)*.5+.1)),yaw,storage?.tilt)
 if(hub)mount(hub,xyz(rig.box),rig.box.yaw,rig.box.tilt)
 const main=inverter||battery||aux, models=[...new Set([...towers,inverter,battery,hub].filter(Boolean))]
 let acLead
 const bounds=new T.Box3(),supports=group(parent)
 const utility=battery?storage:d,loc=battery?origin:coords
 const indoors=/^floor\d$/.test(utility?.face)||loc.z<-.1&&loc.z>-h.depth&&abs(loc.x)<h.width*.5&&loc.y<h.height-.03
 const rise=(h.height-.04)/h.floors
 const level=indoors&&h.type!=='apartment'?clamp(/^floor\d$/.test(utility?.face)?
  Number(utility.face.at(-1)):Math.round((loc.y-.24)/rise),0,1):0
 for(const obj of models){
  const pos=obj.position,{x:w,z:depth}=size(obj)
  const mountFace=obj===hub?rig.box:obj===inverter?d:rig?.microPair&&obj===towers[1]?rig.second:poses[obj.userData.towerIndex??0]
  const stand=group(supports,...pos.toArray())
  stand.quaternion.copy(obj.quaternion)
  let floor=0
  if(indoors)floor=h.type==='apartment'?h.deckY:.24+level*rise
  else if(balcony&&pos.z>=0&&pos.y>=h.deckY-.2)floor=h.deckY
  else if(pos.y>=h.height-.05&&h.roof==='flat')floor=h.flatY
  const onFloor=pos.y-floor>=-.06&&pos.y-floor<.24
  if(surveyed&&obj===battery){
   const base=group(stand,0,-acFloor,0)
   // The comparison lawn is 17.5 mm below zero. Keep the saved slab
   // and its wiring fixed, extending only the footing to the visual grade.
   if(maxAC&&storage.face!=='balcony'){
    const gap=storage.y-acFloor-lawnY
    if(gap>0)box(base,.09,-gap/2,0,storage.w+.32,gap,storage.d+.20,metal)
   }
   const {lead}=acStand(base,obj,storage)
   acLead=lead.map(point=>base.localToWorld(point)).reverse()
   contact(stand,maxAC?.09:-.09,-acFloor+.008,0,(w+.34)*1.32,(depth+.21)*1.36)
  }else if(obj===battery&&maxSupport(stand,obj,mountFace,plan,floor)){
   if(onFloor)contact(stand,0,floor-pos.y+.009,0,w*1.52,depth*1.85)
  }else if(obj.userData.mc4&&['wall','left','right','back','rail','railIn','fence'].includes(mountFace?.face)){
   // The upper plate hangs from the rail. A shelf through the two
   // bottom glands would foul the descending PV leads.
   const H=size(obj).y,z=-depth/2
   const pad=mountFace.face==='wall'?max(.001,pos.z+z-.017):.017
   box(stand,0,H+.024,z-.006,w+.055,.029,.012,0x69717a)
   box(stand,0,H+.038,z-.005,w+.055,.003,.014,0xb4bbb9)
   for(const sign of signed){
    const x=w*.291*sign
    box(stand,x,H+.024,z-.012-pad*.5,.035,.038,pad,0x596068)
    rod(stand,V(x,H+.021,z),V(x,H+.021,z+.014),.0085,0xb9c2c6)
    rod(stand,V(x,H+.021,z+.014),V(x,H+.021,z+.016),.003,0x31383e)
    box(stand,sign*w*.328,.015,z-.012,.028,.022,.024,0x38414b)
   }
  }else if(rig&&stacked&&obj===inverter){
   // The independent HMS is above the HiBattery on two vertical supports.
   const gap=max(0,pos.y-origin.y-size(battery).y)
   for(const sign of signed)box(stand,sign*.138,(.18-gap)/2,-depth/2-.006,.016,gap+.18,.018,metal)
  }else if(rig&&h.roof!=='flat'&&['roof','rearRoof'].includes(mountFace?.face)){
   box(stand,0,-.008,0,w+.022,.016,depth+.025,metal)
   for(const sign of signed)for(const edge of signed){
    const x=sign*w*.39,z=edge*depth*.38
    const foot=stand.localToWorld(V(x,0,z))
    const leg=max(.012,pos.y-roofAt(h,foot.z))
    box(stand,x,-leg/2,z,.022,leg,.022,metal)
   }
  }else if(rig&&['wall','left','right','back','rail','railIn','fence'].includes(mountFace?.face)){
   const offset=mountFace.face==='wall'?pos.z:mountFace.face==='back'?-h.depth-pos.z:
    mountFace.face==='left'||mountFace.face==='right'?abs(pos.x)-h.width/2:depth/2+.033
   box(stand,0,-.01,0,w+.028,.02,depth+.035,metal)
   for(const sign of signed)box(stand,sign*w*.35,-.033,-offset/2,.031,.048,max(.06,offset),metal)
  }else if(obj===hub&&rig&&pos.y>floor+.025){
   // A free-standing junction enclosure shares the utility plinth.
   // Native exports supply the base of the housing, not a wall anchor.
   const run=pos.y-floor,post=-depth*.5-.014
   box(stand,0,-run+.012,post+.03,max(.22,w*.75),.024,depth+.13,metal)
   box(stand,0,(.18-run)*.5,post,.049,run+.18,.042,0x535e66)
   box(stand,0,-.013,0,w*.85,.026,depth+.034,metal)
   for(const side of signed)rod(stand,V(0,-run+.018,post),V(side*w*.27,-.015,depth*.23),.009,metal)
   contact(stand,0,-run+.009,0,w*1.35,depth*2.35)
  }else if(onFloor){
    if(pos.y-floor>.012)box(stand,0,(floor-pos.y)/2,0,w*.95,pos.y-floor,depth*.96,0x4b5155)
    contact(stand,0,floor-pos.y+.009,0,w*1.52,depth*1.85)
  }else if(pos.z>0&&pos.z<1.8&&!(stacked&&obj===inverter)){
    box(stand,0,-.025,0,w+.065,.045,depth+.07,metal)
    for(const sign of signed)box(stand,sign*w*.35,-.061,-pos.z*.5,.042,.058,max(.06,pos.z),metal)
  }
  obj.updateMatrixWorld(true)
  bounds.expandByObject(obj)
 }
 if(bounds.isEmpty())bounds.setFromCenterAndSize(coords,V(1,.8,.55))
 const port=(obj,id)=>{
   const ports=obj?.userData.ports
   const p=ports?.[id]||ports?.ac||ports?.pv
   if(!obj)return coords.clone()
   return obj.localToWorld(Array.isArray(p)?V(...p):V(-size(obj).x*.48,size(obj).y*.55,size(obj).z*.15))
 }
 if(plan.outlet&&!indoors){
  const outlet=group(supports,...xyz(plan.outlet).toArray())
  box(outlet,0,0,0,.142,.206,.084,0xd1d2c8)
  box(outlet,0,.066,.048,.118,.053,.019,0x557268)
  rod(outlet,V(0,-.029,.026),V(0,-.029,.084),.044,body)
 }
 batch(supports)
 return {hardware,battery,inverter,aux,towers,hub,rig,main,port,bounds,acLead,inside:indoors,level,blocked:!!v.errors?.length,acCoupled:(rig?.primary==='hiAC'||v.route==='ac'||!!v.acStorage)&&!!inverter&&!!battery}
}

function conductors(parent,plan,devices,native){
 const {panels}=plan
 const {main,port,battery,aux,towers,hub,rig,acCoupled}=devices
 if(!main||devices.blocked)return ()=>{}
 const ac=hub?port(hub,'grid'):port(main,'ac')
 const loom=group(parent),strings=group(parent),tips=group(parent),flows=[]
 const coupled=new Map(),collectors=new Map()
 const saved=new Map((plan.wires||[]).map(w=>[w.kind==='ac'?-1:w.index,w]))
 // A comparison can switch a parallel bank to a Max. Keep matching
 // surveys and crossed sockets, but never render Y adapters on AE111.
 const series=main.userData.id==='sbmax'&&maxArray(panels.length)?maxStrings(panels.length):0
 const inSeries=i=>Math.floor(i*series/panels.length)
 if(series&&!maxSeries(plan,panels.length))for(let i=0;i<panels.length;i++)saved.delete(i)
 // The furnished comparison floor has planks and a tile layer above the
 // survey datum. Keep the insulation clear of both, in particular on CPU
 // depth buffers where a 4 mm wire can otherwise disappear into a tile.
 const floor=devices.inside?(plan.house.type==='apartment'?plan.house.deckY:
  .24+devices.level*(plan.house.height-.04)/plan.house.floors):null
 function aboveFloor(points,index){
  if(floor==null)return points
  for(const p of points)if(p.y>=floor-.018&&p.y<floor+.016&&p.z<0)
   p.y=floor+(index<0?.023:.014)
  return points
 }
 function segment(points,index,source=false,members){
  // Ease tight display bends without changing a customer's recorded path.
  if(source&&(!saved.has(index)||main.userData.mc4||sideBank(main.userData.id))){
   const curved=[points[0]]
   for(let j=1;j<points.length-1;j++){
    const a=points[j-1],b=points[j],c=points[j+1]
    const before=b.distanceTo(a),after=b.distanceTo(c)
    const gap=min(.035,before*.39,after*.39)
    if(gap<.009){curved.push(b);continue}
    const u=b.clone().lerp(a,gap/before),v=b.clone().lerp(c,gap/after)
    curved.push(u,u.clone().lerp(v,.5).lerp(b,.5),v)
   }
   points=curved.concat(points.at(-1))
  }
  const coords=[],steps=[]
  let total=0
  for(const p of points){
   const prev=coords[coords.length-1]
   if(prev){
    const len=prev.distanceTo(p)
    if(len<.002)continue
    total+=len
    const radius=source?.0057:.004
    rod(source?loom:strings,prev,p,radius,source?0x232e36:0x151b20)
   }
   coords.push(p);steps.push(total)
  }
  if(total>.01)flows.push({coords,steps,total,index,source,members})
 }
 function wiring(i,start,end){
  const route=saved.get(i),original=route?.points&&aboveFloor(route.points.map(xyz),i)
  if(original?.length){
   // A saved daisy-chain ends at the next module, not at the inverter.
   if(Number.isInteger(route.toPanel)&&panels[route.toPanel])end=terminal(panels[route.toPanel])
   const backward=original.at(-1).distanceTo(start)+original[0].distanceTo(end)<
    original[0].distanceTo(start)+original.at(-1).distanceTo(end)
   if(backward)original.reverse()
   // Match recorded side (Solarbank) and rear (STREAM) terminals on the
   // assigned head, including crossed leads. Older Web exports put enlarged
   // interaction targets on the front and need an extra bend around the box.
   const unit=i>=0?assigned(i):hub||main
   if(i<0&&unit.userData.mc4&&unit.userData.leadAxes?.ac){
    // Keep an upward AC feed clear of the two lower PV glands. Leave
    // the saved route, lengths and costs untouched outside the close-up.
    const axis=V(...unit.userData.leadAxes.ac).applyQuaternion(unit.quaternion)
    const crown=ac.clone().addScaledVector(axis,.055)
    const local=unit.worldToLocal(end.clone())
    if(local.y>unit.userData.size.y+.05&&end.distanceTo(ac)<.78&&original.length<=6){
     const up=V(0,1,0).applyQuaternion(unit.quaternion)
     const guide=crown.clone().addScaledVector(up,.17)
     const arc=new T.CubicBezierCurve3(ac,crown,guide,guide.clone().lerp(end,.55))
     return [...arc.getPoints(8),end]
    }
   }
   if(unit.userData.restacked&&!Number.isInteger(route.toPanel)){
    // The exported wire still terminates at the old elevation. Carry its
    // final segment up the side/rear of this head, clear of the new stack.
    const point=i>=0?end:start
    const a=unit.worldToLocal(point.clone()),{x:w,z:d}=unit.userData.size
    const tail=unit.worldToLocal((i>=0?original.at(-1):original[0]).clone())
    if(abs(a.x)>=w*.45)a.x=Math.sign(a.x)*(w*.5+.039)
    else a.z=-d*.5-.036
    const edge=unit.localToWorld(a.clone()),rise=unit.localToWorld(a.setY(tail.y))
    return i>=0?[start,...original,rise,edge,end]:[start,edge,rise,...original,end]
   }
   if(unit.userData.ports?.pv0&&!Number.isInteger(route.toPanel)){
    const tail=i>=0?original.at(-1):original[0]
    const local=unit.worldToLocal(tail.clone())
    if(i>=0&&(rig?.localPorts?.[i]||route.mppt))return [start,...original,end]
    // HMS leads hang clear of the case. Match either side of the bracket
    // directly, including exports in which a curved lead finishes forward.
    if(unit.userData.mc4||local.z<0){
     if(i<0)return [ac,...original,end]
     const ports=[0,1,2,3].filter(n=>unit.userData.ports['pv'+n]).map(n=>port(unit,'pv'+n))
     return [start,...original,ports.sort((a,b)=>a.distanceTo(tail)-b.distanceTo(tail))[0]]
    }
    if(i>=0)return [start,...original,...front(unit,'pv').reverse()]
    return [...front(unit,'ac'),...original,end]
   }
   // The game enlarges touch targets on the front. Lead from there around
   // the actual case to the detailed model's side or rear sockets.
   if(rig&&!Number.isInteger(route.toPanel)){
    if(i>=0)return [start,...original,...front(assigned(i),'pv').reverse()]
    if(!hub)return [...front(main,'ac'),...original,end]
   }
   return [start,...original,end]
  }
  // With no installed route, show a schematic cable that follows the rack,
  // then the eaves and a vertical conduit. It never sets the simulated losses.
  const h=plan.house,site=panels[i]?.site??plan.site,way=[start]
  if(site==='balcony'){
   const z=h.deckDepth-.06
   const lane=h.deckY+.038+.019*(i%3)
   way.push(V(start.x,start.y-.08,z),V(start.x,lane,z),V(end.x,lane,z),V(end.x,lane,end.z+.08))
  }else if(site==='pitch'||site==='flat'){
   const z=max(.1,(h.roofDepth-h.depth)*.5+.044)
   const top=site==='flat'?h.flatY+.056:h.height+.07
   way.push(V(start.x,top,z),V(end.x,top,z))
  }else if(site==='wall')way.push(V(start.x,start.y,.107),V(end.x,start.y,.107))
  else way.push(V(start.x,.025,start.z),V(end.x,.025,start.z))
  const last=way.at(-1)
  way.push(V(end.x,end.y,last.z),end)
  return way
 }
 const assigned=i=>rig?.hosts[i]>0?towers[rig.hosts[i]]||main:main
 function front(obj,key){
  const origin=port(obj,key),p=obj.worldToLocal(origin.clone())
  const {x:w,z:d}=obj.userData.size
  const side=hub&&obj.userData.id==='stream5000'?(obj===main?1:-1):(p.x<0?-1:1)
  const x=side*(w/2+.018),z=d/2+.04
  const path=[]
  if(p.z<d*.45){
   if(p.z<0&&abs(p.x)<w*.45)path.push(V(p.x,p.y,-d*.5-.013),V(x,p.y,-d*.5-.013))
   else path.push(V(x,p.y,p.z))
   path.push(V(x,p.y,z))
  }else path.push(V(p.x,p.y,z))
  return [origin,...path.map(q=>obj.localToWorld(q))]
 }
 const terminal=p=>panelTerminal(p,native,plan.site)
 const usedInputs=new Map()
 for(const {trunk,leads} of series?[]:collectorPaths(plan.wires||[])){
  const joint=xyz(trunk.points[0])
  const from=moduleFace({id:panels[trunk.index].site||plan.site})
  const slope=from==='roof'&&plan.house.roof!=='flat'?rad(plan.house.pitch):0
  const frame=collectorFrame(from,slope,joint,xyz(trunk.points[1]),xyz(leads[0].points[0]),xyz(leads.at(-1).points[0]))
  for(const [slot,w] of leads.entries()){
   const points=w.points.slice(0,-1).map(xyz)
   const end=branchEnd([terminal(panels[w.index]),...points,joint],
    {...frame,kind:leads.length,slot,side:false,collector:true})
   if(!slot)end.mount(tips)
   segment(end.line,w.index)
  }
  saved.set(trunk.index,trunk)
  collectors.set(trunk.index,{joint,members:leads.map(w=>w.index)})
 }
 for(const [i,p] of panels.entries()){
   const wire=saved.get(i)
   if(series&&!wire&&inSeries(i)===inSeries(i+1)){
    segment([terminal(p),terminal(panels[i+1])],i)
    continue
   }
   if(wire?.junction)continue
   const collector=collectors.get(i),startAt=collector?.joint??terminal(p)
   const unit=assigned(i),input=usedInputs.get(unit)||0
   if(!Number.isInteger(wire?.toPanel))usedInputs.set(unit,input+1)
   const mapped=series?wire?.mppt||(rig?.primary==='sbmax'&&rig.localPorts?.[i]):rig?.localPorts?.[i]||wire?.mppt
   let socket=mapped?mapped-1:input
   const route=wire?.points
   if(route?.length&&!mapped&&(unit.userData.mc4||sideBank(unit.userData.id))){
    // A customer can cross the two leads. Match a recorded mating plane
    // before falling back to catalogue order for older schematic routes.
    let nearest=.014
    for(let n=0;n<4;n++)if(unit.userData.ports?.['pv'+n]){
     const outlet=port(unit,'pv'+n)
     const delta=min(outlet.distanceTo(route[0]),outlet.distanceTo(route.at(-1)))
     if(delta<nearest){nearest=delta;socket=n}
    }
   }
   const key=unit.userData.ports?.['pv'+socket]?'pv'+socket:'pv'
   const point=port(unit,key)
   const axis=unit.userData.leadAxes?.[key]
   const bank=sideBank(unit.userData.id)&&key!=='pv'
   if((axis||bank)&&!Number.isInteger(saved.get(i)?.toPanel)){
    const circuit=unit.id+'/'+key
    const path=wiring(i,startAt,point)
    // Keep a long wall descent on its surveyed line. Removing a bend
    // close to the gland must not turn the entire descent into a plug arc.
    while(path.length>1&&path.at(-1).distanceTo(point)<.14){
     const tail=path.pop(),previous=path.at(-1),length=tail.distanceTo(previous)
     if(length>.24){
      path.push(tail.clone().lerp(previous,.14/length))
      break
     }
    }
    if(coupled.has(circuit)){
     // Keep every module lead in a shared input group. Only the mated
     // connector at the cabinet is common to the group.
     segment([...path,coupled.get(circuit)],i,false,collector?.members)
     continue
    }
    const out=(axis?V(...axis):V(rightPV(unit.userData.id)?1:-1,0,0)).applyQuaternion(unit.quaternion)
    const {up,pitch:gap}=bank?sidePair(unit.userData.id,V(0,1,0),V(0,0,1)):{up:V(0,1,0),pitch:.011}
    up.applyQuaternion(unit.quaternion)
    const end=mc4End([point,point],{axis:out,up,pitch:gap})
    end.mount(tips,false)
    // Both jackets leave each housing parallel to the gland and return
    // to the surveyed route at its last unobstructed bend.
    const start=path.at(-1),length=bank?.081:.097
    const tangent=point.clone().addScaledVector(out,length)
    const tip=point.clone().addScaledVector(out,.035)
    const bend=tangent.clone().lerp(start,.22)
    if(bank)bend.addScaledVector(out,.024)
    const sweep=new T.CubicBezierCurve3(start,bend,tangent,tip).getPoints(9)
    coupled.set(circuit,start)
    for(const s of signed){
     const tail=sweep.map((v,k)=>v.clone().addScaledVector(up,s*(.003+(gap-.003)*k/9)))
     for(let j=1;j<tail.length;j++)rod(strings,tail[j-1],tail[j],.0035,s<0?0x171c22:0x43252a)
    }
    segment(path,i,false,collector?.members)
   }else segment(wiring(i,startAt,point),i,false,collector?.members)
 }
 // Local bends keep the model face clear even for a rotated cabinet.
 // These are schematic leads; they never change a saved run or its losses.
 const backDepth=Math.max(...[main,...towers].map(o=>o.userData.size.z/2))+.031
 function lead(obj,key){
  const origin=port(obj,key),portAt=obj.worldToLocal(origin.clone())
  const {x:w}=obj.userData.size
  const dc=key==='dc'&&obj.userData.id
  // The top recesses open upward. A downward first bend would cross the lid.
  if(dc&&/^(fla48206wg1eu|fla48230eu|fla48280eu|hbp50|hbp80)$/.test(dc)){
   const y=max(obj.userData.size.y,portAt.y)
   return [origin,...[V(portAt.x,y+.019,portAt.z),V(portAt.x,y+.035,portAt.z-.016),
    V(portAt.x,y+.035,-backDepth)].map(a=>obj.localToWorld(a))]
  }
  if(dc==='fla48280tg2eu'||dc==='fla48460tg2eu'||dc==='ths102')
   return [origin,obj.localToWorld(V(portAt.x,portAt.y,-backDepth))]
  const side=dc==='tbat58v2'||Math.abs(portAt.x)>.35*w
  const shape=portAt.clone()
  if(side)shape.x=Math.sign(portAt.x)*max(abs(portAt.x)+.016,w*.5+(hub?.021:.039))
  else shape.y-=.024
  const corner=shape.clone()
  if(side)corner.x+=Math.sign(shape.x)*.014
  else corner.y-=.016
  corner.z-=.015
  const back=corner.clone();back.z=-backDepth
  return [origin,...[shape,corner,back].map(a=>obj.localToWorld(a))]
 }
 function branch(obj,offset){
   const path=lead(obj,'ac'),rear=path.at(-1)
   const bus=xyz(plan.outlet),target=obj.worldToLocal(bus.clone())
   const post=obj.worldToLocal(rear.clone())
   const gap=target.y>post.y?-.075:.075
   const lane=.018+offset*.19
   const drop=V(post.x,lane,post.z)
   const bend=V(target.x+offset,lane,post.z)
   const rise=V(target.x+offset,target.y+gap,post.z)
   return path.concat(obj.localToWorld(drop),obj.localToWorld(bend),obj.localToWorld(rise),bus)
 }
 if(plan.outlet){
  const path=saved.has(-1)?wiring(-1,ac,xyz(plan.outlet)):hub?[ac,xyz(plan.outlet)]:branch(main,.021)
  segment(path,-1,true)
 }
 if(hub){
  // Carry all three leads behind the bank. Skipping the middle cabinet
  // with a straight line would pierce it when tower three is installed.
  const leads=towers.map(obj=>lead(obj,'ac'))
  const backs=leads.map(path=>hub.worldToLocal(path.at(-1).clone()))
  const rear=min(-hub.userData.size.z/2-.022,...backs.map(p=>p.z))
  for(const [i,path] of leads.entries()){
   const [x,y,z]=hub.userData.pv[i],back=backs[i]
   const edge=Math.sign(back.x)*(hub.userData.size.x/2+.021+i*.011)
   const lane=y-.023+i*.021,depth=rear-i*.014,frontZ=z+.04+i*.017
   const bends=[V(back.x,back.y,depth),V(back.x,lane,depth),V(edge,lane,depth),
    V(edge,lane,frontZ),V(x,y,frontZ),V(x,y,z)]
   segment([...path,...bends.map(p=>hub.localToWorld(p))],-4,true)
  }
 }else if(rig?.microPair){
  if(plan.outlet)segment(branch(towers[1],-.018),-4,true)
 }else if(rig&&towers[1])segment([...lead(towers[1],'parallel'),...lead(main,'parallel').reverse()],-4,true)
 for(const obj of [battery,aux]){
  if(!obj||obj===main||rig&&obj===aux)continue
  if(obj===battery&&devices.acLead){segment(devices.acLead,-2,true);continue}
  // AC retrofits branch at the household AC connection. Separate DC
  // storage in the comparison is shown on the hybrid inverter side.
  const shared=obj===aux||acCoupled
  const path=shared&&plan.outlet?branch(obj,obj===aux?-.046:-.017).reverse():
   lead(main,shared?'ac':'pv').concat(lead(obj,shared?'ac':obj.userData.ports?.dc?'dc':'pv').reverse())
  segment(path,obj===aux?-3:-2,true)
 }
 batch(loom);batch(strings)
 const maxPulses=flows.length*4
 const particles=[basicBlue,basicWarm].map(m=>{
  const mesh=new T.InstancedMesh(dot,m,maxPulses)
  mesh.frustumCulled=false;mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
  parent.add(mesh);return mesh
 })
 const work=V(),matrix=new T.Matrix4()
 return ({t=0,perPanel=[],trace={},view})=>{
  const counters=[0,0]
  const companion=fixed(trace.ain)-fixed(trace.aout)
  const storage=fixed(trace.charge)-fixed(trace.out)-companion
  const primary=acCoupled?fixed(trace.pvAC,fixed(trace.ac)-fixed(trace.out)):fixed(trace.ac)-fixed(trace.aout)
  const used=trace.short>0?0:fixed(trace.available,trace.w)-fixed(trace.cable)-fixed(trace.curtailed)
  for(const path of flows){
   const {coords,steps,total,index,source}=path
   if((view==='battery'&&index>=0)||view==='home')continue
   const power=index>=0?(used<=0?0:path.members?path.members.reduce((s,j)=>s+fixed(perPanel[j]),0):perPanel[index]):
    index===-1||index===-4&&hub?primary:index===-3?companion:storage
   if(!Number.isFinite(power)||abs(power)<.5)continue
   const cls=power<0?1:0,n=clamp(Math.round(total/2.5),1,4)
   const speed=.77+min(1.2,abs(power)*.001)
   for(let j=0;j<n;j++){
    const distance=((t*speed/total+j/n)%1)*(power<0?-total:total)+(power<0?total:0)
    let k=1
    while(k<coords.length-1&&steps[k]<distance)k++
    work.lerpVectors(coords[k-1],coords[k],(distance-steps[k-1])/(steps[k]-steps[k-1]))
    const radius=view==='battery'?.011:source?.023:.019
    matrix.makeScale(radius,radius,radius).setPosition(work)
    particles[cls].setMatrixAt(counters[cls]++,matrix)
   }
  }
  for(const [index,m] of particles.entries()){
   m.count=counters[index];m.visible=m.count>0
   if(m.count)m.instanceMatrix.needsUpdate=true
  }
 }
}
function target(bounds,margin=1,minimum=.5){
 const sphere=bounds.getBoundingSphere(new T.Sphere())
 return {center:sphere.center,radius:max(minimum,sphere.radius*margin)}
}

export function buildEstate(p,v,plan=spatialPlan(p)){
 const root=group(),outdoor=group(root),houseRoot=group(outdoor),homeRoot=group(root)
 const panelRoot=group(outdoor),cabinet=group(root),wires=group(root)
 const garden=group(outdoor),rail=group(houseRoot)
 const h=plan.house, balcony=plan.site==='balcony'
 const plot=grounds(garden,plan)
 const facade=building(houseRoot,rail,plan)
 const pv=pvArray(panelRoot,plan,p)
 const devices=equipment(cabinet,v,plan),{hardware,battery,inverter,main,inside}=devices
 const flow=conductors(wires,plan,devices,p.origin==='UE5')
 const interior=room(homeRoot,p,plan,inside?devices.bounds:null,devices.level)
 const bounds=new T.Box3(V(-h.width*.5,0,-h.depth),V(h.width*.5,h.peak,0))
 bounds.union(pv.bounds).union(devices.bounds)
 const whole=target(bounds,1.02)
 const close=pv.bounds.clone()
 if(balcony){
  close.expandByPoint(V(-h.deckWidth*.5,h.deckY-.14,.03))
  close.expandByPoint(V(h.deckWidth*.5,h.deckY+2.42,h.deckDepth))
  if(!inside&&devices.bounds.distanceToPoint(close.getCenter(V()))<4)close.union(devices.bounds)
 }
 const zoom=devices.bounds.clone().expandByScalar(.18)
 const focus={
  house:whole,panels:target(pv.bounds,1.08,1.18),
  installation:target(close,1.05,1.9),
  battery:target(zoom,1.2,.72),home:target(interior.bounds,1.01,2.1),
  levels:interior.levelBounds.map(b=>target(b,1.01,2.1))
 }
 root.name='Mini Power · '+plan.site
 root.updateMatrixWorld(true)
 let disposed=false
 function update(state={}){
  if(disposed)return
  const view=state.view||'house'
  const cut=view==='home'||view==='battery'&&inside
  homeRoot.visible=cut
  outdoor.visible=!cut
  const level=view==='battery'?devices.level:state.level
  cabinet.visible=!cut||inside&&(!Number.isInteger(level)||level===devices.level)
  panelRoot.visible=view!=='battery'
  rail.visible=view!=='battery'
  if(cut)interior.update(level===state.level?state:{...state,level})
  else{
   if(panelRoot.visible)pv.update(state)
   facade.update(state)
  }
  if(cabinet.visible)hardware.update?.(state)
  wires.visible=!cut||view==='battery'
  if(wires.visible)flow(state)
 }
 function dispose(){
  if(disposed)return
  disposed=true
  hardware.dispose?.()
  root.traverse(o=>{if(o.isInstancedMesh)o.dispose()})
  for(const layer of [plot,facade,interior])layer.dispose?.()
  root.removeFromParent();root.clear()
 }
 update()
 return {root,panels:pv.panels,panelRoot,battery,inverter,towers:devices.towers,hub:devices.hub,device:main,homeRoot,
  appliances:interior.appliances,levels:focus.levels.length,
  center:whole.center,radius:whole.radius,focus,update,dispose}
}
