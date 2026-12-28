import {outletWorld} from './ac-outlet.js'
// Geometry only. Metres, Y up, street-facing façade at z=0. The solar
// azimuth is a separate compass heading, never applied twice to a panel.
import {Vector3} from 'three'
import {defaultPlan,mod,device as equipment} from './rules.js'
import {houseAt,houseType} from './house-types.js'
import {exteriorFinish} from './house-exterior.js'
import {shellMetrics,surfaces,boundary,deckWidth,deckDepth} from './surfaces.js'
import {installedDevice,installedPose} from './retrofit-layout.js'
import {acLocation,independentAC} from './retrofit-ac-layout.js'
import {bankGroups} from './retrofit-towers.js'
import {installedStacks} from './lab-installed.js'
import {maxBranches} from './bank-spec.js'
import {maxArray,maxPorts,maxStrings} from './solarbank-max-spec.js'
import {retrofitSurface} from './retrofit-surfaces.js'
import {panelSurface} from './shadows.js'
import {wiring} from './wiring.js'
import {dimensions,props} from './parcel.js'
import {neighbourMetrics} from './neighbour.js'

const sites=['balcony','pitch','flat','wall','garden','fence']
const homes=['family','bungalow','duplex','townhouse','apartment','villa']
const faces=['ground','roof','rearRoof','balcony','wall','left','right','back','rail','railIn','yardLeft','yardRight','yardBack','fence','floor0','floor1','floor2','floor3']
const kinds=['tree','fir','house','chimney','skylight']
const pick=(v,allowed,fallback)=>allowed.includes(v)?v:fallback
const bounded=(x,lo,hi,d=0)=>Number.isFinite(x)?Math.max(lo,Math.min(hi,x))||0:d
const list=(v,n)=>Array.isArray(v)?v.slice(0,n):[]
const rad=n=>n*Math.PI/180
const round=n=>Math.round(n*1e6)/1e6||0
const valid=v=>v&&[v.x,v.y,v.z].every(n=>Number.isFinite(n)&&Math.abs(n)<=150)
const point=v=>({x:round(v.x),y:round(v.y),z:round(v.z)})
const angle=x=>bounded(x,-360,360)
const box=(v,limit)=>({...point(v),w:bounded(v.w,.001,limit,.4),h:bounded(v.h,.001,limit,.4),d:bounded(v.d,.001,limit,.25),yaw:angle(v.yaw)})
const unit=v=>({...box(v,6),face:pick(v.face,faces,'ground'),tilt:bounded(v.tilt,-90,90)})
// Optional installed geometry only. Ignore unrelated purchase, budget and
// animation fields, and reject incompatible stacks before building meshes.
function installedInfo(r,n){
 if(r?.microPair===true){
  const {primary,secondary}=r,models=[primary,secondary]
  if(!models.includes('hms2000')||!models.every(x=>['hms','hms2000'].includes(x))||!valid(r.second))return {}
  const hosts=list(r.hosts,n),localPorts=list(r.localPorts,n)
  if(hosts.length!==n||localPorts.length!==n||!Array.from(hosts).every((v,i)=>
   (v===0||v===1)&&Number.isInteger(localPorts[i])&&localPorts[i]>=1&&localPorts[i]<=(models[v]==='hms'?2:4))||
   new Set(hosts.map((v,i)=>4*v+localPorts[i])).size!==n)return {}
  return {rig:{microPair:true,primary,secondary,second:unit(r.second),hosts,localPorts}}
 }
 const stacks=installedStacks(r)
 if(!stacks)return {}
 const [{dev:primary,pack,count},second,third]=stacks,hub=second?r.hub:null
 if(second&&(!valid(r.second)||hub!=='cable'&&!valid(r.box))||third&&!valid(r.third))return {}
 const hosts=Array.from({length:n},(_,i)=>{
  const host=r.hosts?.[i]
  return Number.isInteger(host)&&host>=0&&host<stacks.length?host:i%stacks.length
 })
 // A grouped input is shared by several branches behind an adapter.
 const ports=list(r.localPorts,n)
 const sockets=ports.map((v,i)=>4*hosts[i]+v)
 const grouped=primary!=='sbmax'&&r.grouped===true&&n>4&&n<=4*maxBranches(primary)&&new Set(sockets).size<=4&&
  sockets.every(k=>sockets.filter(t=>t===k).length<=maxBranches(primary))
 const assigned=ports.length===n&&(primary==='sbmax'?maxPorts(ports):
  Array.from(ports).every(v=>Number.isInteger(v)&&v>=1&&v<=4)&&(grouped||new Set(sockets).size===n))
 return {rig:{primary,pack,count,secondary:second?.dev??null,hub,
  ...(assigned?{localPorts:ports,...(grouped?{grouped:true}:{})}:{}),
  ...(second&&Number.isSafeInteger(r.linkCostCents)&&r.linkCostCents>0&&r.linkCostCents<=5000000?{linkCostCents:r.linkCostCents}:{}),
  ...(second?{secondaryPack:second.pack,secondaryCount:second.count}:{}),
  ...(third?{tertiary:third.dev,third:unit(r.third),tertiaryPack:third.pack,tertiaryCount:third.count}:{}),
  second:second?unit(r.second):null,box:second&&hub!=='cable'?unit(r.box):null,hosts}}
}
const modelFor=(v,site)=>mod(v?.model)||mod(({250:'flex',450:'ulica',480:'aiko',500:'joly'})[bounded(v?.wp,1,1500)]||(site==='fence'?'flex':'joly'))
function houseInfo(h){
 const height=bounded(h.height,2,40,5.56),width=bounded(h.width,1,80,9.9),depth=bounded(h.depth,1,80,7.7)
 const roof=h.roof==='flat'?'flat':'pitch',pitch=roof==='flat'?0:bounded(h.pitch,0,80,31)
 const finish=exteriorFinish(h.finish)
 return {type:pick(h.type,homes,'family'),width,depth,height,roof,pitch,...(finish?{finish}:{}),
  floors:Math.floor(bounded(h.floors,1,12,2)),facade:pick(h.facade,['putz','klinker','holz'],'putz'),
  roofWidth:bounded(h.roofWidth,1,90,width+.83),roofDepth:bounded(h.roofDepth,1,90,depth+1),
  peak:bounded(h.peak,height,90,height),flatY:bounded(h.flatY,0,45,height),
  deckY:bounded(h.deckY,0,40),deckWidth:bounded(h.deckWidth,0,60,4.88),deckDepth:bounded(h.deckDepth,0,12,1.86),
  railHeight:bounded(h.railHeight,.3,3,1.261)}
}
// Explicit allowlist for both JSON imports and in-memory handoffs. In
// particular never copy a game, account, renderer or arbitrary asset URL.
export function normalizeSpatial(s){
 if(!s||!sites.includes(s.site)||!s.house||!valid(s.device)||!valid(s.outlet))return null
 const panels=list(s.panels,48)
 if(!panels.length||!panels.every(v=>valid(v)&&Number.isFinite(v.w)&&Number.isFinite(v.h)&&v.w>0&&v.h>0))return null
 const wires=[]
 for(const w of list(s.wires,49)){
  if(!['ac','dc'].includes(w?.kind))continue
  let pts=w.points
  if(Array.isArray(w.mm)&&w.mm.length<=192&&w.mm.every(a=>Array.isArray(a)&&a.length===3&&a.every(Number.isInteger))){
   pts=w.mm.map(([x,y,z])=>({x:x/1000,y:y/1000,z:z/1000}))
  }
  if(!Array.isArray(pts)||pts.length<2||pts.length>192||!pts.every(valid))continue
  if(w.kind==='dc'&&(!Number.isInteger(w.index)||w.index<0||w.index>=panels.length))continue
  const link=w.kind==='dc'&&Number.isInteger(w.toPanel)&&w.toPanel>=0&&w.toPanel<panels.length&&w.index!==w.toPanel
  const grouped=!link&&w.kind==='dc'&&Number.isInteger(w.mppt)&&w.mppt>=1&&w.mppt<=4
  wires.push({kind:w.kind,index:w.kind==='ac'?-1:w.index,points:pts.map(point),estimated:w.estimated===true,
   ...(w.kind==='dc'&&Number.isFinite(w.metres)&&w.metres>0&&w.metres<=1000?{metres:w.metres}:{}),
   ...(grouped?{mppt:w.mppt,...(w.junction===true?{junction:true}:
    Number.isFinite(w.trunkMetres)&&w.trunkMetres>0&&w.trunkMetres<w.metres?{trunkMetres:w.trunkMetres}:{})}:{}),
   ...(link?{toPanel:w.toPanel}:{})})
 }
 return {site:s.site,azimuth:angle(s.azimuth),house:houseInfo(s.house),device:unit(s.device),...installedInfo(s.rig,panels.length),
  ...(valid(s.battery)?{battery:unit(s.battery)}:{}),outlet:point(s.outlet),wires,
  panels:panels.map(v=>({...point(v),w:bounded(v.w,.1,8),h:bounded(v.h,.1,8),yaw:angle(v.yaw),
   ...(sites.includes(v.site)?{site:v.site}:{}),
   tilt:bounded(v.tilt,0,90),model:modelFor(v,v.site??s.site).id,wp:bounded(v.wp,1,1500,500)})),
  objects:list(s.objects,40).filter(v=>valid(v)&&kinds.includes(v.kind)).map(v=>({...box(v,60),kind:v.kind,
   variant:Math.floor(bounded(v.variant,0,255)),tilt:bounded(v.tilt,-90,90)})),
  fences:list(s.fences,16).filter(valid).map(v=>box(v,100)),approximate:s.approximate===true}
}
// The first wire includes the common descent. Each other wire ends at
// its Y. Group by input rather than installation order (crossed leads).
function collectorRuns(wires){
 const ports=new Map()
 for(const w of wires){
  if(!w.mppt||w.toPanel!=null)return null
  if(!ports.has(w.mppt))ports.set(w.mppt,[])
  ports.get(w.mppt).push(w)
 }
 const runs=[]
 for(const [mppt,group] of ports){
  const [head,...others]=group,trunkMetres=head.trunkMetres||0
  if(group.length>3||head.junction||others.some(w=>w.trunkMetres||!!w.junction!==!!trunkMetres)||
     (trunkMetres&&!others.length))return null
  // An individually routed group can coexist with a roof-side Y.
  const branches=group.map(w=>({index:w.index,metres:w.metres-(w.trunkMetres||0)}))
  runs.push({mppt,branches,trunkMetres,metres:group.reduce((sum,w)=>sum+w.metres,0)})
 }
 return runs.sort((a,b)=>a.mppt-b.mppt)
}
// Split only for display. UE stores millimetre positions and Web uses
// metres. A common endpoint is unambiguous in either representation.
export function collectorPaths(wires){
 const result=[]
 for(const head of wires){
  if(!head.mppt||head.junction)continue
  const peers=wires.filter(w=>w.junction&&w.mppt===head.mppt)
  if(!peers.length||peers.length>2)continue
  const ends=peers.map(w=>w.points.at(-1))
  const k=head.points.findIndex((p,i)=>i>0&&i<head.points.length-1&&
   ends.every(q=>Math.hypot(p.x-q.x,p.y-q.y,p.z-q.z)<.002))
  if(k<1)continue
  result.push({trunk:{...head,points:head.points.slice(k)},
   leads:[{...head,points:head.points.slice(0,k+1)},...peers]})
 }
 return result
}
// In a UE survey, module number is its position on the roof. The cord
// points to its successor, which can be a lower number or on another row.
// No module can have two predecessors, belong to a cycle or go missing.
function seriesPaths(wires,count){
 if(wires.length!==count)return null
 const byIndex=new Array(count),incoming=new Set()
 for(const w of wires){
  const {index:i,toPanel:next}=w
  if(!Number.isInteger(i)||i<0||i>=count||byIndex[i]||w.junction||w.trunkMetres)return null
  byIndex[i]=w
  if(next==null)continue
  if(!Number.isInteger(next)||next<0||next>=count||incoming.has(next))return null
  incoming.add(next)
 }
 const runs=[]
 let reached=0
 for(let start=0;start<count;start++){
  if(incoming.has(start))continue
  const indices=[]
  let w=byIndex[start],metres=0
  for(;;){
   indices.push(w.index)
   reached++
   if(metres!=null)metres=!w.estimated&&w.metres>0?metres+w.metres:null
   if(w.toPanel==null)break
   w=byIndex[w.toPanel]
  }
  runs.push({start,end:w.index,indices,metres,...(w.mppt!=null?{mppt:w.mppt}:{})})
 }
 return reached===count?runs:null
}
// A measured length may have been edited without changing series wiring.
// Validate the wiring separately and keep the original per-panel indices.
export function maxSeries(spatial,count){
 if(!maxArray(count)||spatial?.panels?.length!==count||!Array.isArray(spatial.wires))return null
 const runs=seriesPaths(spatial.wires.filter(w=>w.kind==='dc'),count)
 const n=maxStrings(count)
 if(runs?.length!==n||runs.some(r=>r.indices.length<Math.floor(count/n)||r.indices.length>Math.ceil(count/n)))return null
 if(runs.some(r=>r.mppt!=null)){
  if(runs.some(r=>!Number.isInteger(r.mppt)||r.mppt<1||r.mppt>3)||new Set(runs.map(r=>r.mppt)).size!==n)return null
  runs.sort((a,b)=>a.mppt-b.mppt)
 }
 return runs
}
// Accept a complete survey only. Older unlabelled same-site files retain
// their original per-string estimate, including previously paid long leads.
export function surveyedRuns(spatial,count){
 if(spatial?.panels?.length!==count||!Array.isArray(spatial.wires))return null
 const wires=spatial.wires.filter(w=>w.kind==='dc').sort((a,b)=>a.index-b.index)
 if(wires.length!==count||wires.some((w,i)=>w.index!==i||!(w.metres>0)||w.estimated))return null
 if(wires.some(w=>w.junction||w.trunkMetres))return collectorRuns(wires)
 if(wires.some(w=>w.toPanel!=null)&&wires.some(w=>w.mppt))return maxSeries(spatial,count)
 if(!spatial.panels.some(v=>v.site&&v.site!==spatial.site))return null
 return seriesPaths(wires,count)
}
function shell(p,wx){
 const finish=exteriorFinish(p.houseDesign?.finish)
 return {type:wx.style,width:wx.bw,depth:wx.extent,height:wx.dh,floors:wx.floors,
  ...(finish?{finish}:{}),
  roof:wx.flat?'flat':'pitch',pitch:wx.al*180/Math.PI,peak:wx.peak,roofWidth:wx.w,
  roofDepth:wx.flat?wx.extent+.6:2*wx.run,deckY:wx.deckY,deckWidth:deckWidth(p),
  deckDepth:deckDepth(p),railHeight:1.261,flatY:wx.flatY,facade:p.facade||houseType(p).finish}
}
function garden(p){
 const {start,pitch,bays,z}=boundary,w=pitch*bays,free=p.street===false
 const fence=p.id==='fence'||p.layout?.some(v=>v.site==='fence')
 const fences=[]
 for(const side of [-1,1]){
  if(!free||fence)fences.push({x:side*(start+w/2),y:0,z,w,h:1.45,d:.12,yaw:0})
  if(!free)fences.push({x:side*10.4,y:0,z:1.5,w:16,h:1.78,d:.115,yaw:90})
 }
 return fences
}
function panel(p,slot,m){
 // panelSurface is the glass face. world.slot and the lab draw the centre.
 const v=panelSurface(p,slot,m),t=rad(p.tilt),a=rad(v.yaw),r=m.th/2
 return {x:v.x-r*Math.sin(a)*Math.sin(t),y:v.y-r*Math.cos(t),z:v.z-r*Math.cos(a)*Math.sin(t),
  w:v.w,h:v.h,yaw:v.yaw,tilt:p.tilt,model:m.id,wp:m.wp}
}
// Older UE snapshots retained module centres and shadow hulls. Their origin
// was the work surface, not the façade. Recover that frame from Build::house;
// named building styles, freestanding equipment and cable bends were not saved.
function legacyNative(p){
 const {site}=p,large=p.panels.length>4
 const first=p.panels[0].surface,t=rad(p.tilt)
 const [front,width,depth,roofDepth,pitch]={
  balcony:[4.98,13.92,7.42,8.1,29],wall:[3.436,12.9,6.3,6.9,34],
  pitch:[.15,12.2,large?21:12.5,large?21.3:12.8,p.tilt],
  flat:[.15,12.2,large?14.85:11.9,large?15.15:12.2,0],
  garden:[7.49,9.7,7.5,8.22,35],fence:[11.45,9.7,7.5,8.22,35]
 }[site]
 const balcony=site==='balcony',flat=site==='flat'
 const deckY=balcony?first.y-1.261+.642*Math.sin(t)-.042*Math.cos(t):0
 const height=balcony?deckY+5.58:site==='wall'?6.42:flat?first.y-.05-first.h/2*Math.sin(t)-.015*Math.cos(t):
  site==='pitch'?first.y+first.z*Math.tan(t)-.148/Math.cos(t):5.68
 const floors=balcony?3:height<4.5?1:2
 const house={type:balcony?'apartment':floors===1?'bungalow':'family',width,depth,height:round(height),floors,
  roof:flat?'flat':'pitch',pitch,peak:height+(flat?.234:roofDepth/2*Math.tan(rad(pitch))),roofWidth:width+.4,
  roofDepth,deckY,flatY:height,deckDepth:balcony?4.98:0,deckWidth:balcony?12.4:0,railHeight:1.261}
 const panels=p.panels.map(b=>({...point(b.surface),z:front+b.surface.z,w:b.surface.w,h:b.surface.h,model:b.model,wp:b.wp,
  tilt:p.tilt,yaw:b.angle}))
 const objects=[]
 for(const o of list(p.scenery,16)){
  if(!valid(o)||o.planes?.length!==6)continue
  const [a,b,c]=[o.planes[0][3],o.planes[2][3],o.planes[4][3]]
  if(![a,b,c].every(x=>Number.isFinite(x)&&x>0))continue
  const tree=o.opacity===.8
  // The legacy hull spans the crown only. Its top, not its bottom, is
  // also the top of the tree (see blockers in lab-project.js).
  const h=tree?b/.34:b*2
  objects.push({kind:tree?'tree':a>3?'house':'chimney',x:o.x,y:o.y+b-h,z:o.z+front,w:a*2,h,d:c*2})
 }
 return {site,azimuth:p.azimuth,house,panels,objects,wires:[],approximate:true,
  fences:site==='fence'?[{x:0,y:0,z:8,w:13.36,h:1.71,d:.06}]:[],
  device:{x:4.6,y:deckY+.08,z:balcony?.58:.32,face:balcony?'balcony':'ground'},
  outlet:{x:4.6,y:deckY+.8,z:0}}
}
const {sin,cos,abs,min,max}=Math
const heading=(p,i,fallback=0)=>bounded(p.panels?.[i]?.angle,-360,360,fallback)+(i%2?1:-1)*bounded(p.spread,0,180)
// Horizontal envelope in the plot's coordinate frame, including the
// feet and ballast of steep free-standing racks.
function envelope(v,site){
 const t=rad(v.tilt),a=rad(v.yaw),c=abs(cos(a)),s=abs(sin(a))
 const rack=site==='garden'||site==='flat'
 const depth=max(v.h*cos(t)+.04*sin(t),rack?.46:0)
 return {w:v.w*c+depth*s,d:v.w*s+depth*c,h:v.h*sin(t)+.04*cos(t)}
}
export const roofAt=(h,z)=>h.peak-abs(z+h.depth/2)*Math.tan(rad(h.pitch))
function remount(v,site,h,rail){
 const t=rad(v.tilt),a=rad(v.yaw),d=envelope(v,site).d
 if(site==='pitch'){
  const slope=rad(h.pitch),k=Math.tan(slope)
  // The maximum loss of clearance over four corners is the sum of
  // the projections of the two panel half-axes on the roof normal.
  const rise=(v.w*abs(sin(a)*k)+v.h*abs(sin(t)-cos(t)*cos(a)*k))/2
  v.y=roofAt(h,v.z)+.148/cos(slope)+rise
 }else if(site==='flat'||site==='garden'){
  const bottom=site==='flat'?h.flatY:.044
  v.y=bottom+max(.18,.05+(v.h*sin(t)+modelFor(v).th*cos(t))/2)
 }else if(site==='wall'){
  v.z=.08+d/2
 }else if(site==='fence'){
  v.z=rail+.066+d/2
 }else{
  const arm=v.h/2+.075
  v.y=rail-arm*sin(t)+.042*cos(t)
  v.z=h.deckDepth+max(arm*cos(t)+.042*sin(t),d/2+.022)
 }
}
function estimatedPlan(p,useSurfaces=true){
 const site=pick(p.site,sites,'balcony'),data=list(p.panels,48)
 if(!data.length)data.push({wp:500})
 if(useSurfaces&&p.origin==='UE5'&&p.site===site&&data.length===p.panels?.length&&data.every(b=>valid(b.surface)&&b.surface.w&&b.surface.h))return legacyNative(p)
 const plan=defaultPlan(site),pitch=site==='pitch',balcony=site==='balcony',fence=site==='fence'
 plan.houseType=houseAt(site)
 const tilt=bounded(p.tilt,0,90,plan.tilt)
 // A near-vertical panel is a rack setting, not a 90° gable.
 plan.tilt=pitch?bounded(tilt,15,45):tilt
 const models=data.map(v=>modelFor(v,site)),projection=cos(rad(plan.tilt))
 const sizes=models.map((m,i)=>envelope({w:pitch?m.h:m.l,h:pitch?m.l:m.h,yaw:heading(p,i),tilt},site))
 const step=max(...sizes.map(s=>s.w))+(fence?.04:pitch?.022:balcony&&tilt===90?.12:.02)
 const stride=site==='wall'||balcony?max(.38,...sizes.map(s=>s.h))+.07:
  (max(...sizes.map(s=>s.d))+(pitch?.022:.12))/(pitch?projection:1)
 const cols=balcony||fence?min(data.length,24):Math.ceil(Math.sqrt(data.length*(pitch?1.6:1)))
 const rows=Math.ceil(data.length/cols)
 plan.width=max(plan.width,cols*step+.12)
 plan.depth=max(plan.depth,rows*stride+.06)
 const wx=shellMetrics(plan),house=shell(plan,wx)
 if(balcony)house.railHeight+=(rows-1)*stride
 const fences=garden(plan)
 for(const f of fences){
  if(f.yaw===90){
   f.x=Math.sign(f.x)*max(abs(f.x),house.width/2+.48,plan.width/2+.48)
  }else if(fence){
   f.w=max(f.w,plan.width+.6);f.x=Math.sign(f.x)*(boundary.start+f.w/2)
  }else if(site==='garden')f.z=max(f.z,plan.depth+2.2)
 }
 const panels=data.map((v,i)=>{
  // Keep the equivalent angle inside the portable import range even when
  // individual yaw and east/west spread add up to more than a full turn.
  const model=models[i],yaw=heading(p,i)%360
  if(useSurfaces&&p.origin!=='UE5'&&valid(v.surface)){
   const surface=v.surface,t=rad(tilt),r=model.th/2,a=rad(yaw)
   return {x:surface.x-r*Math.sin(a)*Math.sin(t),y:surface.y-r*Math.cos(t),z:surface.z-r*Math.cos(a)*Math.sin(t),
    w:surface.w,h:surface.h,model:model.id,wp:v.wp,tilt,yaw}
  }
  const row=Math.floor(i/cols),used=min(cols,data.length-row*cols)
  const geom=panel(plan,{u:(i%cols-(used-1)/2)*step,v:fence?0:((rows-1)/2-row)*stride,yaw},model)
  if(fence&&row)geom.x=-geom.x
  geom.tilt=tilt
  remount(geom,site,house,fence?boundary.z:house.deckY+house.railHeight-row*stride)
  return {...geom,wp:v.wp}
 })
 const device={x:1.58,y:balcony?house.deckY+.08:.08,z:.3,w:.38,h:.28,d:.2,face:balcony?'balcony':'ground'}
 const outlet={x:1.11,y:1.09+(balcony?house.deckY:0),z:.25}
 return {site,azimuth:p.azimuth,house,panels,objects:[],device,outlet,fences,wires:[],approximate:true}
}
function glass(v,native){
 if(native)return v
 const a=rad(v.yaw),t=rad(v.tilt),r=modelFor(v).th/2
 return {x:v.x+r*Math.sin(t)*Math.sin(a),y:v.y+r*Math.cos(t),z:v.z+r*Math.sin(t)*Math.cos(a)}
}
// A legacy project may identify a rack site but carry no survey. Reuse
// the same inferred locations as the viewer, without writing them to disk.
// Files with no site normalize to a balcony and keep their original result.
export const estimatedRows=p=>(p.site==='garden'||p.site==='flat')&&p.panels.length>1&&
 (p.spatial?p.panels.some((a,i)=>!a.surface&&(!p.spatial.panels[i]||p.spatial.approximate)):
  p.panels.every(a=>!a.surface))
// Keep the shadow sampler and displayed module in the same orientation.
// Apply only the change in position: UE exports centres from a different
// datum, Web exports the front glass. Never round-trip untouched coordinates.
export function energyPanels(p){
 let before,after
 if(p.spatial||p.spatialBase){
  before=p.spatial?.panels||spatialPlan(p.spatialBase).panels
  if(before.length!==p.panels.length||before.some((a,i)=>a.tilt!==(p.panels[i].tilt??p.tilt)||a.yaw!==heading(p,i)))after=spatialPlan(p).panels
 }else if(estimatedRows(p))after=spatialPlan(p).panels
 return p.panels.map((a,i)=>{
  const yaw=heading(p,i),b={...a,azimuth:p.azimuth+yaw}
  if(!a.surface){
   // Older saves without scenery can still carry measured positions.
   const v=(after??before)?.[i]
   if(v){
    const {x,y,z}=glass(v,p.origin==='UE5'&&before?.[i])
    b.surface={x,y,z,w:v.w,h:v.h,yaw}
   }
   return b
  }
  if(yaw!==a.surface.yaw)b.surface={...a.surface,yaw}
  if(before?.[i]&&after?.[i]){
   const native=p.origin==='UE5',from=glass(before[i],native),to=glass(after[i],native)
   b.surface={...b.surface}
   for(const k of ['x','y','z'])b.surface[k]+=to[k]-from[k]
  }
  return b
 })
}
export function railAt(s,v){
 const distance=f=>max(0,abs(v.x-f.x)-f.w/2)+abs(v.z-f.z)
 return s.fences.filter(f=>abs(f.yaw)<1).sort((a,b)=>distance(a)-distance(b))[0]
}
// Leave installed modules and obstacles where they are. Try the old centre
// first, then the nearest clear edge if a wider projection needs room.
function refit(s,site,changed,native,installed){
 const {house:h}=s,pitch=site==='pitch',roof=pitch||site==='flat'
 const horizontal=roof||site==='garden'
 const rect=v=>{
  const {w,d,h}=envelope(v,site)
  return {x:v.x,z:horizontal?v.z:v.y,w,d:horizontal?d:h}
 }
 const blocked=s.panels.filter((v,i)=>(v.site??s.site)===site&&!changed.has(i)).map(rect)
 if(horizontal){
  for(const o of s.objects){
   if(roof!==['skylight','chimney'].includes(o.kind))continue
   const c=abs(cos(rad(o.yaw))),a=abs(sin(rad(o.yaw)))
   blocked.push({x:o.x,z:o.z,w:o.w*c+o.d*a,d:o.d*c+o.w*a})
  }
  for(const box of [s.device,s.battery,s.rig?.second,s.rig?.third,s.rig?.box])if(box?.face===(roof?'roof':'ground'))blocked.push(box)
 }
 for(const i of changed){
  const v=s.panels[i],f=site==='fence'?railAt(s,v):null
  // Extra rows have their own hanging height on the comparison railing.
  const rail=site==='balcony'&&i>=installed?v.y+(v.h/2+.075)*sin(rad(v.tilt))-.042*cos(rad(v.tilt)):
   f?.z??h.deckY+h.railHeight
  remount(v,site,h,rail)
  const {w,d,x,z}=rect(v)
  const half=f?f.w/2:site==='balcony'?h.deckWidth/2:site==='garden'?10.1:h.width/2
  const lo=pitch?-h.depth/2+.11:roof?-h.depth+.18:site==='wall'?2.63:1.55
  const hi=pitch?(h.roofDepth-h.depth)/2-.09:roof?-.18:site==='wall'?h.height-.26:boundary.z-.18
  const rows=horizontal||site==='wall'&&i>=installed?[bounded(z,lo+d/2,hi-d/2),...blocked.flatMap(b=>[b.z-(b.d+d)/2-.04,b.z+(b.d+d)/2+.04])
   .filter(t=>t>=lo+d/2&&t<=hi-d/2)]:[z]
  let score=Infinity
  for(const row of rows){
   if(abs(row-z)>score)continue
   const cut=blocked.filter(b=>abs(row-b.z)<(d+b.d)/2+.008)
   const center=f?.x||0,extent=max(0,half-w/2-.08)
   const xs=[x,bounded(x,center-extent,center+extent),...cut.flatMap(b=>[b.x-(b.w+w)/2-.02,b.x+(b.w+w)/2+.02])]
   for(const at of xs){
    if(f&&abs(center)>half&&Math.sign(center)*at-w/2<abs(center)-half)continue
    const excess=max(0,abs(at-center)+w/2+.08-half)
    const cost=Math.hypot(at-x,row-z)+excess*12
    if(cost>=score||cut.some(b=>abs(at-b.x)<(b.w+w)/2+.008))continue
    score=cost;v.x=at
    if(horizontal)v.z=row
    else if(site==='wall')v.y=row
   }
  }
  if(pitch)remount(v,site,h,rail)
  // Only provisional comparison geometry may need a longer support.
  const span=2*abs(v.x)+w+.16
  if(f){
   // Extend just the outer end of a boundary, leaving the driveway clear.
   const left=min(f.x-f.w/2,v.x-w/2-.05),right=max(f.x+f.w/2,v.x+w/2+.05)
   f.x=(left+right)/2;f.w=right-left
  }
  else if(site!=='garden'){
   if(site==='balcony')h.deckWidth=max(h.deckWidth,span)
   if(span>h.width){h.roofWidth+=span-h.width;h.width=span}
  }
  Object.assign(v,point(v))
  blocked.push(rect(v))
 }
 const terminal=i=>point(panelTerminal(s.panels[i],native,site))
 for(const wire of s.wires){
  if(wire.kind!=='dc')continue
  if(changed.has(wire.index))wire.points[0]=terminal(wire.index)
  if(changed.has(wire.toPanel))wire.points[wire.points.length-1]=terminal(wire.toPanel)
  if(changed.has(wire.index)||changed.has(wire.toPanel))wire.estimated=true
 }
 s.approximate=true
}
export function spatialPlan(p){
 const saved=normalizeSpatial(p.spatial)
 const count=p.panels?.length
 let s=saved?.site===p.site?saved:null
 if(!saved&&p.origin==='UE5'&&sites.includes(p.site)){
  // In pre-spatial native files added modules have no original survey.
  const old=p.spatialBase||p
  const firstNew=old.panels?.findIndex(b=>!valid(b?.surface)||!b.surface.w||!b.surface.h)
  if(firstNew>0)s=normalizeSpatial(legacyNative({...old,panels:old.panels.slice(0,firstNew)}))
 }
 const changed=new Set(),installed=s?.panels.length??count
 if(s&&count>0&&count<s.panels.length){
  s.panels.length=count
  s.wires=s.wires.filter(w=>w.index<count&&(w.toPanel===undefined||w.toPanel<count))
  s.approximate=true
 }
 if(s&&installed<count){
  // Extending a recorded installation must not discard the old cabinet,
  // custom scenery, installed strings or hand-placed modules.
  const extra=estimatedPlan(p,false),h=s.house
  if(s.site==='balcony')h.railHeight=max(h.railHeight,extra.house.railHeight)
  for(const v of extra.panels.slice(installed)){
   if(s.site==='balcony')v.y+=h.deckY-extra.house.deckY
   changed.add(s.panels.length)
   s.panels.push(v)
  }
 }
 // A legacy energy surface can be valid in its original frame and out of
 // range once translated. Never pass such coordinates on to the renderer.
 if(!s||s.panels.length!==count)s=normalizeSpatial(estimatedPlan(p.spatialBase||p,!saved))||normalizeSpatial(estimatedPlan(p,false))
 s.azimuth=angle(p.azimuth)
 s.panels.forEach((v,i)=>{
  const b=p.panels?.[i]||{}
  v.wp=bounded(b.wp,1,1500,v.wp)
  if(sites.includes(b.site))v.site=b.site
  const yaw=heading(p,i,v.yaw),tilt=bounded(b.tilt??p.tilt,0,90,v.tilt)
  if((yaw-v.yaw)%360!==0||tilt!==v.tilt)changed.add(i)
  v.yaw=yaw
  v.tilt=tilt
 })
 // Refitting the roof cannot move an unrelated row on the lawn or fence.
 if(changed.size){
  const bySite=new Map()
  for(const i of changed){
   const site=s.panels[i].site??s.site
   if(!bySite.has(site))bySite.set(site,new Set())
   bySite.get(site).add(i)
  }
  for(const [site,rows] of bySite)refit(s,site,rows,p.origin==='UE5',installed)
 }
 if(s.rig)s.rig=installedInfo(s.rig,count).rig
 return s
}
function propGeometry(plan,wx){
 const items=[]
 if(!plan.career||plan.flow||plan.liveScenery)for(const obj of list(plan.scenery,36)){
  if(!valid(obj)||obj.kind==='zone'||!Object.hasOwn(props,obj.kind))continue
  const scale=bounded(obj.scale,.1,props[obj.kind].range[1],1),size=dimensions({...obj,yaw:angle(obj.yaw),scale})
  const shape={kind:obj.kind==='pine'?'fir':obj.kind,...point(obj),w:size.w,h:size.t,d:size.h,
   yaw:angle(obj.yaw),variant:obj.variant,tilt:obj.face==='roof'?wx.al*180/Math.PI:obj.face==='rearRoof'?-wx.al*180/Math.PI:0}
  if(obj.kind==='house'){
   const n=neighbourMetrics(bounded(obj.variant,0,255))
   shape.w=n.width*scale;shape.d=n.depth*scale
  }
  items.push(shape)
 }
 if(plan.career&&!plan.flow){
  if(wx.flat)items.push({kind:'skylight',x:-wx.bw*.37,y:wx.flatY,z:1-wx.extent,w:1.2,h:.22,d:1.6})
  else items.push({kind:'chimney',x:-wx.bw*.355,y:wx.peak-.8*Math.tan(wx.al),z:.5-wx.run-.8,w:.85,h:1.42,d:.79})
 }
 return items
}
export function installedPanel(plan,slot,m){
 if(slot.site&&slot.site!==plan.id)plan=retrofitSurface(plan,slot.site)??plan
 const v=panel(plan,slot,m)
 if(plan.originalSite&&plan.id!==plan.originalSite)v.site=plan.id
 // The wall/rail offset is shared by the whole mounting structure, even
 // when the user chose different module sizes within the same row.
 const sample=mod(plan.model)
 if((plan.id==='wall'||plan.id==='balcony')&&sample&&sample!==m)v.z=panel(plan,slot,sample).z
 return v
}
export function panelTerminal(v,native,site){
 // world.slot(...).at(.05,-.2,-.032)
 // UE routes start on the rear normal through the module centre.
 const point=native?new Vector3(0,0,(v.site??site)==='fence'?-.01:-.05):new Vector3(.05,-.2,-.032)
 return point.applyAxisAngle(new Vector3(1,0,0),rad(v.tilt-90))
  .applyAxisAngle(new Vector3(0,1,0),rad(v.yaw)).add(v)
}
function equipmentBox(pose,d){
 const {width:w,height:h,depth:dth}=pose.size
 const place=(x,y,z,w,h,d)=>({...point(pose.local(new Vector3(x,y,z))),w,h,d,
  face:pose.f.id,yaw:Math.atan2(pose.facing.x,pose.facing.z)*180/Math.PI,
  tilt:Math.asin(bounded(pose.facing.y,-1,1))*180/Math.PI})
 if(d.rig){
  const {first,second,third,hub}=d.rig
  const at=(p,s)=>place(p.x,p.y,p.z,s.width,s.height,s.depth)
  if(d.rig.microPair)return {device:at(first.at,first.size),rig:{microPair:true,primary:first.d.id,
   secondary:second.d.id,second:at(second.at,second.size)}}
  const battery=at(first.at,first.size)
  const pack=t=>t.pack?.id==='stream5000ext'?'stream5000':t.pack?.id
  const rig={primary:d.id,pack:pack(first),
   count:first.packCount,secondary:second?.d.id,hub:hub?.userData.id||(second?'cable':null),
   ...(second?{secondaryPack:pack(second),secondaryCount:second.packCount}:{}),
   ...(third?{tertiary:third.d.id,third:at(third.at,third.size),tertiaryPack:pack(third),tertiaryCount:third.packCount}:{}),
   second:second&&at(second.at,second.size),box:hub&&at(hub.position,hub.userData.size)}
  if(d.acOnly){
   const head=first.at.clone().add(first.center),body=d.rig.first.d.size
   battery.h-=body[1]-.384
   return {device:place(head.x,head.y+body[1]*.314-.109,head.z+body[2]*.5-.0203,.331,.218,.0406),battery,rig}
  }
  return {device:{...battery},battery,rig}
 }
 if(d.map0){
  const inv=equipment(d.inverterId)
  return {device:place(0,h/2-inv.size[1],0,...inv.size),
   ...(d.batterySize?{battery:place(0,-h/2,0,...d.batterySize)}:{})}
 }
 if(d.brand==='Huawei')return {device:place(0,h/2-.46,0,.546,.46,.228),
  ...(d.kwh?{battery:place(0,-h/2,0,.59,.87,.255)}:{})}
 if(d.acOnly){
  // The HiBattery retrofit has its own enclosure below the four-port HMS.
  return {device:place(0,h*.314-.109,dth*.5-.0203,.331,.218,.0406),battery:place(0,-h/2,0,w,.384,dth)}
 }
 const device=place(0,-h/2,0,w,h,dth)
 return {device,...(d.kwh?{battery:{...device}}:{})}
}
function survey(g){
 const p=g?.plan,base=equipment(g?.dev)
 if(!base||!sites.includes(p?.id)||!Number.isFinite(p.width)||!Number.isFinite(p.depth)||
  !Array.isArray(p.layout)||!p.layout.length||p.layout.length!==g.built?.length||p.layout.length>48)return null
 const wx=shellMetrics(p),frames=surfaces(p,wx)
 const panels=[]
 for(const [i,slot] of p.layout.entries()){
  const m=mod(g.built[i]?.model||slot?.model)
  if(!m||!Number.isFinite(slot?.u)||!Number.isFinite(slot.v))return null
  panels.push(installedPanel(p,slot,m))
 }
 const d=installedDevice(g,base)
 const {anchor,pose}=installedPose(g,frames,d)
 const outlet=outletWorld(p,wx).point
 const loom=wiring(g,wx,panels.map(v=>panelTerminal(v,false,p.id)),outlet,pose,anchor,d)
 return {p,wx,panels,d,pose,frames,outlet,loom}
}
// Use the very same routes, including custom bends and the terminal
// elevation, for the upgrade estimate and the eventual lab handoff.
export function maxCableSurvey(g){
 return g.dev==='sbmax'?survey(g)?.loom.lengths():null
}
// Share the commissioned cable survey for the AC shop, live scenery edits
// and the comparison bench. Old partial fixtures can lack a plot entirely.
export function acSurvey(g){
 const s=survey(g)
 return s&&((id,packs)=>acLocation(g,id,s.pose,s.frames,s.loom,packs,true))
}
export function spatialFromGame(g){
 const s=survey(g)
 if(!s)return null
 const {p,wx,panels,d,pose,frames,outlet,loom}=s,wires=[]
 const routes=panels.map((v,i)=>g.cables?.[i]?loom.run(i):null)
 const collector=routes.some(r=>r?.trunk)
 routes.forEach((r,index)=>{
  if(!r?.available||r.pts.length<2)return
  const trunk=r.trunk&&r.branch.slot===0?r.trunk:null
  wires.push({kind:'dc',index,points:trunk?r.pts.concat(trunk.pts.slice(1)):r.pts,
   metres:r.meters+(trunk?.meters??0),...(collector?{mppt:r.mppt}:{}),
   ...(d.id==='sbmax'&&loom.terminal(index)?{mppt:g.cables[index]}:{}),
   ...(trunk?{trunkMetres:trunk.meters}:r.trunk?{junction:true}:{}),
   ...(!loom.terminal(index)?{toPanel:index+1}:{})})
 })
 if(g.ac||g.readyAC){
  const route=loom.run('ac')
  if(route.available&&route.pts.length>1)wires.push({kind:'ac',points:route.pts,estimated:!g.ac})
 }
 const units=equipmentBox(pose,d)
 if(independentAC(p.acStorage))units.battery=acLocation(g,p.acStorage,pose,frames,loom)
 if(units.rig){
  // The comparison keeps tower one intact. Include only commissioned
  // extra heads, their own packs and the hub paid with the first link.
  units.rig.hosts=d.rig.hosts
  units.rig.localPorts=d.rig.localPorts
  if(bankGroups(g))units.rig.grouped=true
  units.rig.linkCostCents=(g.retrofit?.history??[]).reduce((sum,x)=>
   x.kind==='parallel'||x.kind==='pack'&&x.tower>0?sum+x.cents:sum,g.receipt?.rig?.linkCostCents??0)
 }
 return normalizeSpatial({site:p.id,azimuth:p.azimuth,house:shell(p,wx),panels,objects:propGeometry(p,wx),
  ...units,outlet,wires,fences:garden(p),approximate:![0,1,2,3].includes(g.loc)||!g.ac||wires.length!==panels.length+1})
}
