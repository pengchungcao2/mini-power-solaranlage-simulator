import {outletWorld} from './ac-outlet.js'
import {frame,fitPoint,uv,atGround,onRoof,mm,canTurn,surfaces,shellMetrics,equipmentFootprint,wallObstacles,fenceAnchor,boundary,deckWidth,deckDepth,machinePose,indoors,interiorPlan,openings,housing,floorY} from './surfaces.js'
import {doorRect,wallSegments,size as itemSize,titleFor} from './room-plan.js'
import {Vector3} from 'three'
import {retrofitSurface} from './retrofit-surfaces.js'
import {neighbourMetrics} from './neighbour.js'
import {maxMount,maxMountIssue,maxShelfPacks,oldMaxSurvey,possibleMaxFloor} from './max-stand.js'
const {cos,sin,abs,min,max}=Math, rad=n=>n*Math.PI/180
const V=(...a)=>new Vector3(...a)
export const props={
 tree:{label:'Laubbaum',icon:'TreeDeciduous',size:[5,5,8],range:[.5,4],oldMin:.35},
 pine:{label:'Nadelbaum',icon:'TreePine',size:[3.8,3.8,9],range:[.5,4],oldMin:.4},
 house:{label:'Nachbarhaus',icon:'House',size:[8,8,neighbourMetrics().peak],range:[.5,2.5]},
 chimney:{label:'Kamin',icon:'Factory',size:[1,1.2,1.8],range:[.65,1.35],roof:true},
 skylight:{label:'Dachfenster',icon:'PanelTop',size:[1.2,1.6,.22],range:[.65,1.4],roof:true},
 zone:{label:'Sperrfläche',icon:'Scan',size:[1.5,1,0],range:[1,1],roof:true}
}
export const isTree=c=>['tree','pine'].includes(c.kind)
// At ground level allow 10 cm of trunk plus 25 cm of free space per side.
// The crown can extend beyond the lot, over a fence or into another crown.
export const trunkSpace=.7
export const neighbourhoodLimit=100
export const sceneryFaces=(p,faces=surfaces(p))=>{
 const {extent,bw}=shellMetrics(p)
 const long=p.id==='park'?max(33,p.depth*2+10):extent+29
 return {ground:frame('ground','Grundstück',V(0,0,p.id==='park'?1:-extent*.5),V(1,0,0),V(0,0,-1),max(38,bw+25),long),
  neighbourhood:frame('ground','Umgebung',V(0,0,0),V(1,0,0),V(0,0,-1),2*neighbourhoodLimit,2*neighbourhoodLimit),
  ...Object.fromEntries(Object.entries(faces).filter(([id])=>onRoof(id)||['wall','rail','fence'].includes(id)))}
}
export const zoneFaces=all=>Object.fromEntries(['roof','rearRoof','wall','ground','rail','fence'].filter(key=>all[key]).map(key=>[key,all[key]]))
export const zoneSize=f=>({w:Math.floor((f.width-.04)*100)/100,d:Math.floor((f.height-.04)*100)/100})
export const isFixture=c=>c?.kind==='skylight'||c?.kind==='chimney'
export const fixtureRange={min:.3,max:5}
// Only an edited axis overrides the old uniform factor. Length is measured
// on the roof surface, including the flashing, even on the rear slope.
export function fixtureSize(item){
 const [w,d]=props[item.kind].size,k=item.scale??1
 return {w:item.w??w*k,d:item.d??d*k}
}
// Relative factors for the mesh. The tall chimney stays plumb while the
// flashing follows the pitch. On a very long, steep opening, stop the
// masonry short of the point where the roof would pierce the cap.
export function fixtureProfile(item,slope){
 const [w,d]=props[item.kind].size,k=item.scale??1,size=fixtureSize(item)
 const x=size.w/(w*k),z=size.d/(d*k)
 const shaft=min(z,max(1,z*cos(slope)),max(1,1/(.391*abs(Math.tan(slope)))))
 return {x,z,shaft,flue:min(x,shaft)}
}
// Height is an absolute measurement from the ground to the crown or ridge.
// Old lots without this field retain their original uniform scaling.
export function heightRange(item){
 const def=props[item.kind],house=item.kind==='house'
 if(!def||def.roof)return null
 const low=house?2.5:1,high=house?35:30
 const height=Number.isFinite(item.height)?item.height:def.size[2]*(item.scale??1)
 return {min:low,max:high,step:.1,value:min(high,max(low,height))}
}
export function verticalScale(item){
 const range=heightRange(item)
 return range?range.value/props[item.kind].size[2]:item.scale
}
export function dimensions(item){
 const size=props[item.kind].size,angle=rad(item.yaw||0)
 const k=item.scale??1
 const {w,d:h}=isFixture(item)?fixtureSize(item):item.kind==='zone'?{w:item.w??size[0],d:item.d??size[1]}:{w:size[0]*k,d:size[1]*k}
 const t=heightRange(item)?.value??size[2]*k
 const u=abs(cos(angle))*w+abs(sin(angle))*h,v=abs(cos(angle))*h+abs(sin(angle))*w
 return {w,h,t,u,v}
}
export function objectAnchor(p,f,item,u,v){
 const yaw=f.tilt||item.kind==='zone'?0:(item.yaw||0)
 if(item.kind==='zone'){
  const limit=zoneSize(f)
  item={...item,scale:1,w:min(limit.w,max(.1,item.w??1.5)),d:min(limit.d,max(.1,item.d??1))}
 }
 if(item.kind==='house'){
  const limit=x=>mm(min(neighbourhoodLimit,max(-neighbourhoodLimit,x)))
  return {...item,x:limit(f.origin.x+u),y:0,z:limit(f.origin.z-v),face:'ground',yaw}
 }
 const d=isTree(item)?{u:trunkSpace,v:trunkSpace}:dimensions({...item,yaw})
 const {x,y,z,face}=fitPoint(p,f,u,v,d.u*.5+.02,d.v*.5+.02)
 return {...item,x,y:f.id==='ground'?0:y,z,face,yaw}
}
export function refreshObjects(p,keepRoofSide=false){
 const design=p.design
 if(!p.scenery?.length&&!design)return
 const mounts=surfaces(p),faces=sceneryFaces(p,mounts)
 // A former rear slope is part of the one flat roof. In the opposite
 // direction, keep a point behind the new ridge on the rear slope.
 function faceFor(c,all){
  if(onRoof(c.face)&&all.roof){
   const rear=all.rearRoof,ridge=rear&&(rear.origin.z+all.roof.origin.z)/2
   // A shorter gable roof must not move front-side reservations or
   // fixtures behind the ridge. Keep both slopes distinct on a resize.
   if(keepRoofSide&&rear)return all[c.face]
   return rear&&(c.face==='rearRoof'||c.z<ridge)?rear:all.roof
  }
  return all[c.face]
 }
 const verticalProject=(f,c)=>[(c.x-f.origin.x)*f.right.x,(c.z-f.origin.z)/f.up.z]
 if(p.scenery?.length)p.scenery=p.scenery.map(c=>{
  const f=faceFor(c,faces)||faces.roof||faces.ground
  return objectAnchor(p,f,c,...(f.up.z===0?uv(f,c):verticalProject(f,c)))
 })
 if(!design)return
 // Keep saved trial waypoints on their original walls and roofs. Moving
 // a point onto the lawn because its former roof no longer exists would
 // introduce a long detour. The wire solver still checks each route.
 function reattach(c){
  if(!c||!c.face||c.face==='ground')return c
  const f=faceFor(c,mounts)
  if(!f)return c
  const offsets=onRoof(f.id)?verticalProject(f,c):uv(f,c)
  return {...c,...fitPoint(p,f,...offsets)}
 }
 const next={...design}
 if(design.custom)next.custom=reattach(design.custom)
 if(design.bends)next.bends=design.bends.map(row=>row?.map(reattach))
 if(design.acBends)next.acBends=design.acBends.map(reattach)
 p.design=next
}
// Conservative projections in world X and Z. The tree trunk, house walls
// and flashed edges need a clear footprint.
function bound(p,item){
 let {u,v}=dimensions(item)
 if(['wall','rail','fence'].includes(item.face))return {x:item.x,z:item.y,w:u,h:v}
 if(isTree(item))u=v=trunkSpace
 if(onRoof(item.face))v*=cos(shellMetrics(p).al)
 return {x:item.x,z:item.z,w:u,h:v}
}
const rect=(x,z,w,h)=>({x,z,w,h})
const overlaps=(a,b,gap=.035)=>abs(a.x-b.x)<(a.w+b.w)/2+gap&&abs(a.z-b.z)<(a.h+b.h)/2+gap
// Check the axes of both rectangles. A rotated building can stand flush
// beside a protected wall even if their axis-aligned bounding boxes overlap.
function covers(item,zone){
 const {w,h,u,v}=dimensions(item),a=rad(item.yaw||0),c=cos(a),s=sin(a)
 const x=zone.x-item.x,z=zone.z-item.z
 return 2*abs(x)<u+zone.w-1e-6&&2*abs(z)<v+zone.h-1e-6&&
  2*abs(x*c-z*s)<w+zone.w*abs(c)+zone.h*abs(s)-1e-6&&
  2*abs(x*s+z*c)<h+zone.w*abs(s)+zone.h*abs(c)-1e-6
}
const hitsFence=box=>[-1,1].some(s=>{
 const {start,pitch,bays,z}=boundary
 return overlaps(box,rect(s*(start+pitch*bays/2),z,pitch*bays+.14,.26))
})
export function panelZone(p,m,s){
 if(p.id==='pitch'){
  const c=cos(rad(p.tilt))
  return rect(m.u,.5-(p.depth/2+.24+m.v)*c,s.u,s.h*c)
 }
 if(p.id==='flat')return rect(m.u,-.44-p.depth/2-m.v,s.u,s.h)
 if(p.id==='park'||p.id==='garden')return rect(m.u,(p.id==='park'?2:1.75+p.depth*.5)-m.v,s.u,s.h)
 if(p.id==='fence')return rect(fenceAnchor(p).x+m.u,fenceAnchor(p).z,s.u,.24)
}
// The same local metre coordinates drive the rooftop picker and the
// retrofit map. A reserved rectangle has no thickness or shadow.
const panelFace=id=>({pitch:'roof',flat:'roof',garden:'ground',wall:'wall',fence:'fence',balcony:'rail'})[id]
export function exclusionArea(p,item){
 const face=panelFace(p.id)
 if(!face||item.face!==face||!['zone','chimney','skylight'].includes(item.kind))return null
 const {u:w,v:h}=dimensions(item)
 if(face==='wall')return {u:item.x,v:item.y-shellMetrics(p).wallY-p.depth/2,w,h}
 if(face==='rail')return {u:item.x,v:item.y-shellMetrics(p).deckY-.63,w,h}
 if(face==='fence')return {u:item.x-fenceAnchor(p).x,v:item.y-.805,w,h}
 const origin=panelZone(p,{u:0,v:0},{u:0,h:0})
 return {u:item.x,v:(origin.z-item.z)/(p.id==='pitch'?cos(rad(p.tilt)):1),w,h}
}
function overlapsReserved(p,item,m,s){
 const area=exclusionArea(p,item)
 if(!area)return false
 const x=area.u-m.u,y=area.v-m.v
 if(abs(x)*2>=s.u+area.w||abs(y)*2>=s.h+area.h)return false
 if(!s.s)return true
 const a=abs(s.c),b=abs(s.s)
 return abs(x*s.c+y*s.s)*2<s.w+area.w*a+area.h*b&&abs(y*s.c-x*s.s)*2<s.v+area.h*a+area.w*b
}
export function blockingProp(p,m,s,objects=p.scenery){
 if(!objects?.length)return
 const panel=panelZone(p,m,s)
 if(!panel){
  if(p.id!=='balcony'&&p.id!=='wall')return
  const depth=abs(cos(rad(p.tilt)))*s.h+.18
  const zone=rect(m.u,(p.id==='balcony'?deckDepth(p):0)+depth/2,s.u,depth)
  return objects.find(item=>item.kind==='house'?covers(item,zone):item.kind==='zone'&&overlapsReserved(p,item,m,s))
 }
 const roof=p.id==='pitch'||p.id==='flat'
 return objects.find(item=>item.kind==='zone'?overlapsReserved(p,item,m,s):item.face===(roof?'roof':'ground')&&
  (item.kind==='house'?covers(item,panel):overlaps(panel,bound(p,item),.065)))
}
export function objectIssue(p,item,footprint,index=-1){
 const box=bound(p,item),a=p.scenery||[],{bw,extent}=shellMetrics(p)
 if(item.kind==='zone'){
  const face=zoneFaces(sceneryFaces(p))[item.face]
  if(!face)return 'Montagefläche prüfen.'
  const {w,d}=zoneSize(face)
  if(![item.w,item.d].every(Number.isFinite)||item.w<.1||item.d<.1||item.w>w||item.d>d)return 'Maße der Sperrfläche prüfen.'
 }else if(isFixture(item)){
  const face=onRoof(item.face)&&surfaces(p)[item.face]
  if(!face)return 'Dachfläche prüfen.'
  const {w,h,u,v}=dimensions(item),{min,max}=fixtureRange
  if(![w,h].every(n=>Number.isFinite(n)&&n>=min&&n<=max))return 'Maße für '+props[item.kind].label+' prüfen.'
  if(u>face.width-.04+1e-6||v>face.height-.04+1e-6)return props[item.kind].label+' ist zu groß für diese Dachfläche.'
 }else if(item.kind==='house'){
  if(abs(item.x)>neighbourhoodLimit||abs(item.z)>neighbourhoodLimit)return 'Der Mittelpunkt liegt außerhalb der Umgebung.'
  if(p.id!=='park'&&covers(item,rect(0,-extent/2,bw,extent)))return 'Hier steht das Haupthaus.'
  if(p.id==='balcony'&&covers(item,rect(0,deckDepth(p)/2,deckWidth(p),deckDepth(p))))return 'Hier ist der Balkon.'
 }else if(item.face==='ground'){
  const buffer=isTree(item)?.28:.86
  if(p.id!=='park'&&overlaps(box,rect(0,-extent/2,bw,extent),buffer))return 'Hier steht das Haupthaus.'
  if(p.id!=='park'&&overlaps(box,rect(0,3.9,2.1,7.8)))return 'Den Hauseingang und den Weg frei lassen.'
  if(p.flow&&p.id!=='park'&&overlaps(box,rect(0,11.35,3.6,7.1)))return 'Die Einfahrt frei lassen.'
  if(p.houseType==='duplex'&&p.id!=='park'&&overlaps(box,rect(bw*2/5.14,1.68,1.61,3.36)))return 'Zweiten Hauseingang frei halten.'
  if(p.id==='balcony'&&overlaps(box,rect(0,1.12,deckWidth(p),2.24)))return 'Hier ist der Balkon.'
  if((p.id==='fence'||p.layout?.some(m=>m.site==='fence'))&&hitsFence(box))return 'Der Zaun benötigt Platz.'
  if(p.id==='garden'&&overlaps(box,rect(0,1.75+p.depth*.5,p.width+.6,p.depth+.5)))return 'Bitte neben die Terrasse setzen.'
  if(p.id==='park'&&overlaps(box,rect(1.14,4,.85,.25)))return 'Übergabepunkt frei halten.'
  if(['wall','pitch','flat'].includes(p.id)&&[3.72,-3.35].some(x=>overlaps(box,rect(x,1.63,1.46,3.26))))return 'Der Materiallift und das Gerüst brauchen Platz.'
  if(overlaps(box,rect(-2.32,6.12,2.36,1.64)))return 'Das Materiallager braucht Platz.'
 }
 for(let i=0;i<a.length;i++){
  const other=a[i]
  if(index===i||item===other||item.face!==other.face||item.kind==='house'||other.kind==='house'||item.kind==='zone'||other.kind==='zone')continue
  const touching=isTree(item)&&isTree(other)?
   Math.hypot(item.x-other.x,item.z-other.z)<trunkSpace:overlaps(box,bound(p,other))
  if(touching)return 'Hier steht bereits ein Objekt.'
 }
 if(footprint)for(const m of p.layout||[]){
  const area=m.site&&m.site!==p.id?retrofitSurface(p,m.site):p
  if(area&&blockingProp(area,m,footprint(area,m),[item]))return 'Hier liegt ein Modul.'
 }
 return ''
}
// A resize may create a conflict away from the selected element. Check
// the whole site while keeping the user's positions available for editing.
export function firstConflict(p,fp){
 for(const [i,c] of (p.scenery||[]).entries()){
  const reason=objectIssue(p,c,fp,i)
  if(reason)return {i,reason,text:'Umgebung · '+(i+1)+' '+props[c.kind].label+' – '+reason}
 }
 return null
}
// Try a small nudge first, staying on the same roof or plot. A player must
// request this change. Preserve the exact variant, scale and orientation.
export function nearbySpace(p,index,fp,accept=()=>true){
 const c=p.scenery?.[index]
 if(!c)return null
 const f=sceneryFaces(p)[c.face]
 if(!f)return null
 const [u,v]=uv(f,c)
 const step=onRoof(c.face)?.05:.1
 for(let r=1;r<=45;r++){
  for(let i=0;i<24;i++){
   // Prefer a single-axis correction on an equally short move.
   const angle=(i%4)*Math.PI/2+Math.floor(i/4)*Math.PI/12
   const a=objectAnchor(p,f,c,u+r*step*cos(angle),v+r*step*sin(angle))
   if(abs(c.x-a.x)+abs(c.z-a.z)<.001)continue
   if(!objectIssue(p,a,fp,index)&&accept(a))return a
  }
 }
 return newObject(p,c.kind,fp,c,c.face,index,accept)
}

export function newObject(p,kind,fp,source=null,face=null,skip=-1,accept=()=>true){
 const def=props[kind],faces=sceneryFaces(p),f=faces[face||source?.face||(kind==='zone'?panelFace(p.id):def.roof?'roof':'ground')]
 if(!f)return null
 const n=(p.scenery||[]).filter(o=>o.kind===kind).length
 const proposal=source?{...source}:{kind,scale:1,yaw:0,variant:n%3}
 if(isTree(proposal))proposal.crownOnly=true
 const s=n%2===0?1:-1,{bw,extent}=shellMetrics(p)
 const back=f.id==='rearRoof'
 let points=[]
 if(source){
  const [u,v]=uv(f,source)
  if(kind==='zone'&&skip===-1)points.push([u+source.w+.05,v],[u-source.w-.05,v])
  else points.push([u,v])
 }
 if(kind==='zone'){
  const u=f.id==='fence'?fenceAnchor(p).x-f.origin.x:0
  const v=f.id==='ground'?f.origin.z-(p.id==='garden'?1.75+p.depth/2:4):
   f.id==='wall'&&p.id==='wall'?shellMetrics(p).wallY+p.depth/2-f.origin.y:0
  points.push([u,v],[f.width*.25,0],[-f.width*.25,0])
 }else if(def.roof){
  const u=f.width*.35*(kind==='chimney'?-1:1)*s*(back?-1:1)
  points.push([u,f.height*(kind==='chimney'?.245:.022)],[-u,.93],[u,-.97])
 }else{
  const side=bw/2+6.6
  const raw=kind==='house'?[[side,-extent/2-1.6],[-side,-extent/2+1.3],[1.68,-extent-6.2],[11,8],[-11,7]]:
   kind==='pine'?[[6,-5],[-6,-3.1],[5,7.8],[8,1.4]]:
    [[-5.73,2.9],[5.3,5.46],[-4.7,7.8],[6.88,-1.46]]
  points.push(...raw.map(([x,z])=>[x*s,f.origin.z-z]))
 }
 const gap=def.roof?.3:kind==='house'?1.5:1
 for(let v=f.height*.37;v>=-f.height/2;v-=gap)
  for(let u=-f.width*.42;u<f.width/2;u+=gap)points.push([u*s,v])
 for(const pt of points){
  const a=objectAnchor(p,f,proposal,...pt)
  if(kind==='zone'&&skip===-1&&p.scenery?.some(q=>q.kind==='zone'&&q.face===f.id&&q.x===a.x&&q.y===a.y&&q.z===a.z))continue
  if(kind==='house'&&p.scenery?.some((q,i)=>i!==skip&&q.kind==='house'&&q.x===a.x&&q.z===a.z))continue
  if(!objectIssue(p,a,fp,skip)&&accept(a))return a
 }
 // A fully occupied railing must not prevent reserving a different face.
 if(kind==='zone'&&!source&&!face&&f.id!=='roof')return newObject(p,kind,fp,null,'roof',-1,accept)
 return null
}

// Floor plans use centimetres around the centre of the building. A device
// has a world-space anchor, and its rotation need not follow the room grid.
function floorObstacles(p,f,wx){
 const {levels,home}=interiorPlan(p),floor=levels[f.level],boxes=[]
 const add=([x,z,w,h],reason)=>boxes.push({...rect(f.origin.x+x/100,f.origin.z+z/100,w/100,h/100),reason})
 const outlet=outletWorld(p,wx)
 if(outlet.face===f.id){
  // From the back of the socket or post to 20 cm beyond the plug.
  const {point,heading}=outlet,dx=sin(heading),dz=cos(heading)
  const back=outlet.side==='inside'?.30:.20,offset=(.20-back)/2
  const w=.30,h=back+.20,side=abs(dx)>.5
  boxes.push({...rect(point.x+offset*dx,point.z+offset*dz,side?h:w,side?w:h),reason:'AC-Anschlusspunkt frei halten.'})
 }
 for(const wall of floor.walls){
  for(const door of wall.doors)add(doorRect(wall,door,80),'Türöffnung frei halten.')
  for(const segment of wallSegments(wall))add(segment,'Trennwand im Weg.')
 }
 // Match the visible thresholds of the outer walls. Leave 80 cm of
 // passage into the room, including a duplex's second front door.
 const threshold=(x,w,side,reason)=>boxes.push({...rect(x,f.origin.z+side*(f.height/2-.4),w,.8),reason})
 if(f.origin.y<.3)threshold(0,1.42,1,'Eingang frei halten.')
 const view=openings(p,wx)
 for(const side of [1,-1])for(const door of side>0?view.wall:view.back){
  if(door.patio&&door.y>f.origin.y&&door.y<f.origin.y+wx.floorRise-.2)
   threshold(side*door.x,door.w,side,door.entry?'Eingang frei halten.':side<0?'Terrassentür frei halten.':'Balkontür frei halten.')
 }
 for(const a of home)if(a.level===f.level)add([a.x,a.z,...itemSize(a)],titleFor(a,home)+' im Weg.')
 return boxes
}
// The housing dimensions omit the flexible tails. In a furnished room
// the plug and the first straight part of each lead also need to fit.
function floorPad(f,d,yaw=0){
 let {w,h}=equipmentFootprint(f,d,yaw)
 const body=housing(d)
 function lead(tip,axis,reach){
  const dx=axis?.x??(body.sidePorts?Math.sign(tip.x):0)
  const dz=axis?.z??(body.sidePorts?0:body.rearPorts?-1:1)
  w=max(w,2*abs(tip.x+reach*dx)+.04)
  h=max(h,2*abs(tip.z+reach*dz)+.04)
 }
 lead(body.ac,body.acAxis,.057)
 for(let i=0;i<d.ports;i++)lead(body.port(i),body.mc4?.[i],body.mc4?.075:.057)
 const c=abs(cos(rad(yaw))),s=abs(sin(rad(yaw)))
 return {w,h,u:(w*c+h*s)*.5+.02,v:(h*c+w*s)*.5+.02}
}
function floorIssue(f,c,pad,boxes){
 const x=c.x-f.origin.x,z=c.z-f.origin.z
 // fitPoint rounds to the nearest millimetre.
 if(!Number.isFinite(x+z+c.y)||abs(c.y-f.origin.y)>.001||
    abs(x)+pad.u>f.width/2+.000501||abs(z)+pad.v>f.height/2+.000501)return 'Innerhalb des Stockwerks aufstellen.'
 const angle=rad(c.yaw||0),co=cos(angle),si=sin(angle)
 for(const b of boxes){
  const dx=b.x-c.x,dz=b.z-c.z
  if(abs(dx)>=pad.u+b.w/2||abs(dz)>=pad.v+b.h/2)continue
  if(2*abs(dx*co-dz*si)<pad.w+.04+b.w*abs(co)+b.h*abs(si)&&
     2*abs(dx*si+dz*co)<pad.h+.04+b.w*abs(si)+b.h*abs(co))return b.reason
 }
 return ''
}

// The roof plane is the top of the roof, not the clear height underneath.
// Match art.tiledRoof's soffit and the exposed rafter ends near the eaves.
function eaveIssue(c,pad,body,wx){
 if(wx.flat)return false
 const side=c.face==='left'||c.face==='right'
 const front=body.depth+(body.rearPorts?.1:body.battery?.031:.046)+.028
 const run=side?.5+wx.extent/2-abs(c.z+wx.extent/2)-pad.u:.5-front
 const depth=run<.82?.276:.207
 return c.y+body.height/2+.015>wx.dh+run*Math.tan(wx.al)-depth/cos(wx.al)
}

// Sills, guards and outlets protrude beyond the wall. A tall bank in a
// side yard or on a landing can touch them without being wall-mounted.
function nearFacade(p,c,box,body,wx){
 const top=c.y+body.height+(body.battery?.039:.094)
 const side=c.face==='yardLeft'||c.face==='yardRight'
 const face=side?(c.face==='yardLeft'?'left':'right'):c.face==='balcony'?'wall':'back'
 const clearance=side?abs(c.x)-box.w/2-wx.bw/2:(face==='back'?-c.z-wx.extent:c.z)-box.h/2
 if(clearance>.42)return ''
 const view=rect(side?c.z:c.x,(c.y+top)/2,side?box.h:box.w,top-c.y)
 const ac=outletWorld(p,wx)
 if(ac.face===face&&overlaps(view,rect(side?ac.point.z:ac.point.x,ac.point.y,.25,.36)))return 'Übergabepunkt frei halten.'
 for(const w of wallObstacles(p,wx)[face]){
  if(clearance>(w.guard?.2:w.patio?.3:.11)||!overlaps(view,rect(w.x,w.y,w.w+.08,w.h+.08),0))continue
  return w.patio?'Türschwelle frei halten.':'Fensterbank frei halten.'
 }
 return ''
}

function roofIssue(p,c,box,wx){
 // The rounded ridge cap projects 152 mm past the structural ridge on
 // both pitches. Reserve its full width for the upper pads and hanger.
 if(!wx.flat&&abs(c.z+wx.extent/2)<box.h/2+.16)return 'Dachfirst frei halten.'
 // Free plans carry fixtures as scenery. Career houses draw an additional
 // permanent rear chimney or a skylight and a pair of roof vents.
 if(p.career&&!p.flow){
  if(wx.flat){
   const z=1-wx.extent
   if(overlaps(box,rect(-wx.bw*.37,z,1.2,1.6)))return 'Dachfenster im Weg.'
   if([.22,.265].some(dx=>overlaps(box,rect(wx.bw*dx,z,.328,.328))))return 'Dachlüfter im Weg.'
  }else if(overlaps(box,rect(-wx.bw*.355,.5-wx.run-.8,1,1.2*cos(wx.al))))return 'Kamin im Weg.'
 }
 // A tall shaft remains vertical even on a steep slope. Its cap can
 // extend past the flashing or across the ridge onto the opposite face.
 if(!wx.flat)for(const item of p.scenery||[])if(item.kind==='chimney'){
  const {shaft}=fixtureProfile(item,wx.al),k=item.scale??1
  if(overlaps(box,rect(item.x,item.z,.851*fixtureSize(item).w,.79*shaft*k)))return 'Kamin im Weg.'
 }
 return ''
}

// Check the complete support footprint, including towers higher or wider
// than the entire selected face. fitPoint alone centres oversize devices.
export function placementIssue(p,c,d,fp,faces=surfaces(p)){
 if(!d||!c||!Object.hasOwn(faces,c.face)||!faces[c.face])return 'Fläche erneut wählen.'
 const f=faces[c.face],pad=equipmentFootprint(f,d,c.yaw),{u,v}=pad,wx=shellMetrics(p),{bw,flat,deckY,wallY}=wx
 if(indoors(c.face)){
  if(c.level!=null&&c.level!==f.level||!Number.isFinite(c.yaw??0))return 'Stockwerk und Drehung prüfen.'
  const {size,base}=machinePose(f,c,d)
  if(size.height+base>wx.floorRise-.2)return 'Gerät zu hoch für dieses Stockwerk.'
  if(c.level===null)return floorIssue(f,c,pad,[])
  return floorIssue(f,c,floorPad(f,d,c.yaw),floorObstacles(p,f,wx))
 }
 const [dx,dy]=uv(f,c)
 const height=atGround(c.face)?c.y-floorY(p,c.x,c.z):V().copy(c).sub(f.origin).dot(f.normal)
 if(!Number.isFinite(dx+dy+height+u+v)||abs(height)>.001||abs(dx)+u>f.width/2+.001||
    abs(dy)+v>f.height/2+.001||!canTurn(f)&&c.yaw)return 'Gerät und Halterung passen nicht auf die Fläche.'
 if(d.id==='sbmax'&&f.normal.y<.001&&!p[oldMaxSurvey]){
  const issue=maxMountIssue(maxMount(machinePose(f,c,d),d.rig?.first.packCount??0))
  if(issue)return issue
 }
 const span=deckWidth(p)
 const side=c.face==='left'||c.face==='right'
 if(p.scenery?.some(item=>item.kind==='house')){
  const {size,center,right,up,facing}=machinePose(f,c,d)
  const extent=k=>abs(right[k])*size.width+abs(up[k])*size.height+abs(facing[k])*size.depth
  const zone=rect(center.x,center.z,extent('x'),extent('z'))
  if(p.scenery.some(item=>item.kind==='house'&&center.y-extent('y')/2<dimensions(item).t&&covers(item,zone)))
   return 'Nachbarhaus im Weg.'
 }
 if(side||c.face==='wall'||c.face==='back'){
  const point=rect(side?c.z:c.x,c.y,2*u,2*v)
  const outlet=outletWorld(p)
  if(outlet.face===c.face&&overlaps(point,rect(side?outlet.point.z:outlet.point.x,outlet.point.y,.25,.36)))return 'Übergabepunkt frei halten.'
  if(p.scenery?.some(item=>item.kind==='zone'&&item.face===c.face&&overlaps(point,bound(p,item),0)))return 'Sperrfläche im Weg.'
  for(const win of wallObstacles(p,wx)[c.face]){
   if(overlaps(point,rect(win.x,win.y,win.w,win.h)))return win.entry?'Haustür frei halten.':win.patio?(c.face==='wall'?'Balkontür frei halten.':'Terrassentür frei halten.'):win.shutter?'Fenster und Läden frei halten.':'Fenster frei halten.'
  }
  if((c.face==='wall'||c.face==='back'&&!flat)&&abs(c.x)+u>bw*.5-.225)return 'Fallrohr frei halten.'
  if(eaveIssue(c,pad,housing(d),wx))return 'Dachüberstand frei halten.'
 }
 if(onRoof(c.face)||atGround(c.face)){
  const box=rect(c.x,c.z,(side||f.right.z?v:u)*2,(f.right.z?u:v)*2*cos(rad(f.tilt)))
  for(const item of p.scenery||[]){
   if(item.kind==='house')continue
   if((c.face===item.face||atGround(c.face)&&item.face==='ground')&&overlaps(box,bound(p,item)))return props[item.kind].label+' im Weg.'
  }
  if(onRoof(c.face)){
   const issue=roofIssue(p,c,box,wx)
   if(issue)return issue
  }else{
   if(c.face!=='ground'){
    const issue=nearFacade(p,c,box,housing(d),wx)
    if(issue)return issue
   }
   if(p.id!=='park'&&c.face==='ground'){
    if(p.id==='balcony'&&deckY<1&&(overlaps(box,rect(0,1.03,span+.18,2.1))||overlaps(box,rect(-span/2-.27,.74,.41,1.231))))return 'Hier ist die Veranda.'
    if(p.houseType==='duplex'&&overlaps(box,rect(bw*2/5.14,1.68,1.61,3.36)))return 'Zweiten Hauseingang frei halten.'
    if(overlaps(box,rect(0,.57,2.14,1.14)))return 'Hier ist die Eingangstreppe.'
    if(Math.abs(c.x)<bw/2+box.w*.5&&c.z-box.h*.5<.902)return 'Beet am Haus frei halten.'
    if(overlaps(box,rect(0,4.36,2.07,6.65))&&Math.abs(c.x)+box.w*.5>1.085)return 'Auf eine ebene Fläche setzen.'
   }
   if(p.id==='park'&&overlaps(box,rect(1.14,4.05,.86,.27)))return 'Übergabepunkt frei halten.'
   if((p.id==='fence'||p.layout?.some(m=>m.site==='fence'))&&hitsFence(box))return 'Hier verläuft der Zaun.'
   if(p.id==='balcony'&&[-1,1].some(s=>overlaps(box,rect(s*span/2,deckDepth(p)-.09,.294,.292))))return 'Balkonstütze im Weg.'
  }
  for(const m of p.layout||[]){
   const area=m.site&&m.site!==p.id?retrofitSurface(p,m.site):p
   if(!area)continue
   const zone=panelZone(area,m,fp(area,m))
   if(!zone)continue
   const roof=area.id==='pitch'||area.id==='flat'
   if((roof?c.face==='roof':atGround(c.face))&&overlaps(box,zone,.02))return 'Hier liegt ein Modul.'
  }
 }else if(c.face==='wall'){
  const box=rect(c.x,c.y,2*u,2*v)
  if(overlaps(box,rect(0,1.25,1.68,2.52)))return 'Eingang frei halten.'
  if(p.id==='balcony'){
   if(overlaps(box,rect(0,deckY-.13,span+.18,.27)))return 'Die Balkonplatte ist im Weg.'
   if(!p.unitBalcony&&deckY>1&&abs(c.y-deckY+.273)<v+.056){
    const bays=Math.ceil(span/.72)
    const x=span*(Math.round((c.x/span+.5)*bays)/bays-.5)
    if(abs(x)<=span/2&&abs(x-c.x)<u+.05)return 'Balkonträger frei halten.'
   }
   if([-1,1].some(sign=>overlaps(box,rect(sign*span/2,deckY+.62,.07,1.27))))return 'Brüstung frei halten.'
  }
  const scale=p.id==='wall'?.91:1
  if(overlaps(box,rect(-1.05,1.46*scale,.45,1.03*scale)))return 'Briefkasten und Wandleuchte frei halten.'
  if(overlaps(box,rect(.96,1.55*scale,.32,.71*scale)))return 'Klingel und Hausnummer frei halten.'
  for(const m of p.layout||[])if((m.site??p.id)==='wall'){
   const area=p.id==='wall'?p:retrofitSurface(p,'wall')
   if(overlaps(box,rect(m.u,wallY+area.depth*.5+m.v,fp(area,m).u,fp(area,m).h)))return 'Hier liegt ein Modul.'
  }
 }else if(c.face==='balcony'){
  if(c.z-v<.22&&abs(c.x)<(deckY<1?.83:1.26)+u)return 'Türschwelle frei halten.'
  const issue=nearFacade(p,c,rect(c.x,c.z,2*u,2*v),housing(d),wx)
  if(issue)return issue
 }else if(c.face==='rail'||c.face==='fence'){
  if(p.scenery?.some(item=>item.kind==='zone'&&item.face===c.face&&overlaps(rect(c.x,c.y,2*u,2*v),bound(p,item),0)))return 'Sperrfläche im Weg.'
  const origin=c.face==='fence'?fenceAnchor(p).x:0
  for(const m of p.layout||[])if((m.site??p.id)===p.id&&abs(origin+m.u-c.x)<fp(p,m).u*.5+u)return 'Modul vor der Halterung.'
 }
 return ''
}
// A 15 cm raster misses narrow gaps between furniture. Try each clear
// edge and the requested coordinate, nearest first. Diagonal units can
// also sit flush at a corner, so retain intermediate samples for them.
function nearbyFloor(p,f,d,anchor){
 const boxes=floorObstacles(p,f,shellMetrics(p)),yaw=anchor.yaw||0,pad=floorPad(f,d,yaw)
 if(!floorIssue(f,anchor,pad,boxes))return anchor
 function axis(key,span,extent,margin){
  const start=anchor[key],low=f.origin[key]-extent/2+margin,high=f.origin[key]+extent/2-margin
  const coords=new Set([low,high,start])
  for(const b of boxes){
   const gap=b[span]/2+margin+.001
   coords.add(b[key]-gap);coords.add(b[key]+gap)
  }
  if(yaw%90)for(let a=low;a<high;a+=.15)coords.add(a)
  return [...coords].filter(x=>x>=low-.00051&&x<=high+.00051).sort((a,b)=>abs(a-start)-abs(b-start))
 }
 const xs=axis('x','w',f.width,pad.u),zs=axis('z','h',f.height,pad.v)
 let best=anchor,dist=Infinity
 for(const x of xs){
  const dx=(x-anchor.x)**2
  if(dx>=dist)break
  for(const z of zs){
   const delta=dx+(z-anchor.z)**2
   if(delta>=dist)break
   const c={...fitPoint(p,f,x-f.origin.x,f.origin.z-z,pad.u,pad.v),yaw,level:f.level}
   if(!floorIssue(f,c,pad,boxes)){best=c;dist=delta;break}
  }
 }
 return best
}
export function findPlacement(p,f,d,anchor,fp,faces){
 if(indoors(f.id))return nearbyFloor(p,f,d,anchor)
 if(!placementIssue(p,anchor,d,fp,faces))return anchor
 const [x,y]=uv(f,anchor),pad=equipmentFootprint(f,d,0)
 const choices=[]
 const needsFloor=d.id==='sbmax'&&d.rig?.first.packCount>maxShelfPacks&&f.normal.y<.001&&!p[oldMaxSurvey]
 for(let v=-f.height*.5+pad.v;v<=f.height*.5-pad.v;v+=.15){
  if(needsFloor&&!possibleMaxFloor(f,f.origin.y+v*f.up.y-d.size[1]/2))continue
  for(let u=-f.width*.5+pad.u;u<=f.width*.5-pad.u;u+=.15)
   choices.push([u,v,(u-x)**2+(v-y)**2])
 }
 choices.sort((a,b)=>a[2]-b[2])
 for(const [u,v] of choices){
  const c={...fitPoint(p,f,u,v,pad.u,pad.v),yaw:0}
  if(!placementIssue(p,c,d,fp,faces))return c
 }
 return anchor
}
