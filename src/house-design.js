import {outletValid,outletIssue,positionOutlet} from './ac-outlet.js'
// Floor plans use centimetres about the middle of the house. The PV
// proposal in plan.design has its own lifecycle, independent of this one.
import {houseSize,houseType} from './house-types.js'
import {bindFloorPlan,doorways,doorRect,dividers,wallLength,wallSegments,wallThickness,furniture,
 inRoom,levelCount,makeItem,maxDevices,maxItems,placementIssue,roomOf,size,validWatts,watts} from './room-plan.js'

export const GRID=5
export const housePresets=[
 {id:'default',label:'Zum Haustyp passend'},
 {id:'open',label:'Offener Wohnbereich'},
 {id:'studio',label:'Wohnen und Arbeiten'},
 {id:'empty',label:'Leerer Grundriss'}
]
const {abs,min,max,round}=Math
const snap=n=>round(n/GRID)*GRID
const within=(n,a,b)=>min(b,max(a,n))
const interval=(x,w)=>[x-w/2,x+w/2]
const overlap=([a,b],[c,d])=>max(0,min(b,d)-max(a,c))
const horizontal=w=>w.z1===w.z2
const axis=w=>horizontal(w)?w.z1:w.x1
const span=w=>horizontal(w)?[min(w.x1,w.x2),max(w.x1,w.x2)]:[min(w.z1,w.z2),max(w.z1,w.z2)]
const box=([left,top,right,bottom])=>[(left+right)/2,(top+bottom)/2,right-left,bottom-top]
const newId=(prefix,ids)=>{
 if(!ids.has(prefix))return prefix
 let n=1
 while(ids.has(prefix+n))n++
 return prefix+n
}
const materials={floor:'oak',wall:'ivory',exterior:'default',frame:'default',roof:'default'}
function envelope(p){
 const {width,depth}=houseSize(p)
 // Allow 20 cm per outside wall. Do not round the building itself to
 // the editing grid. Its outside measurements also determine cable runs.
 return {houseType:houseType(p).id,width:round(width*100)-40,depth:round(depth*100)-40}
}
const atEdge=(n,extent)=>abs(abs(n)-extent/2)<=GRID/2?Math.sign(n)*extent/2:snap(n)

// Only cut the floor at wall coordinates. A flood through the resulting
// cells recognises corners and enclosed rooms, including a room surrounded
// on all sides by another room. A doorway does not merge its two rooms.
function regions(d,walls){
 const cuts=(extent,key)=>[...new Set([-extent/2,extent/2,...walls.flatMap(w=>[w[key+'1'],w[key+'2']])])].sort((a,b)=>a-b)
 const x=cuts(d.width,'x'),z=cuts(d.depth,'z'),cols=x.length-1,rows=z.length-1
 const ids=new Uint16Array(cols*rows)
 const left=new Uint8Array(ids.length),top=new Uint8Array(ids.length)
 for(const w of walls){
  const [a,b]=span(w)
  if(horizontal(w)){
   const offset=z.indexOf(w.z1)*cols
   top.fill(1,offset+x.indexOf(a),offset+x.indexOf(b))
  }else{
   const col=x.indexOf(w.x1),end=z.indexOf(b)
   for(let j=z.indexOf(a);j<end;j++)left[j*cols+col]=1
  }
 }
 const groups=[]
 for(let cell=0;cell<ids.length;cell++){
  if(ids[cell])continue
  const id=groups.push([]),queue=[]
  const visit=i=>{if(!ids[i]){ids[i]=id;queue.push(i)}}
  visit(cell)
  while(queue.length){
   const i=queue.pop()
   if(i%cols&&!left[i])visit(i-1)
   if((i+1)%cols&&!left[i+1])visit(i+1)
   if(i>=cols&&!top[i])visit(i-cols)
   if(i+cols<ids.length&&!top[i+cols])visit(i+cols)
  }
 }
 // Join adjacent cells into a small list of nonoverlapping rectangles.
 // The largest one anchors the label without placing it in a different room.
 for(let j=0;j<rows;j++){
  let a=0
  while(a<cols){
   const id=ids[j*cols+a],boxes=groups[id-1]
   let b=a+1
   while(b<cols&&ids[j*cols+b]===id)b++
   const previous=boxes.find(q=>q[0]===x[a]&&q[2]===x[b]&&q[3]===z[j])
   if(previous)previous[3]=z[j+1]
   else boxes.push([x[a],z[j],x[b],z[j+1]])
   a=b
  }
 }
 return groups.map(boxes=>{
  const parts=boxes.map(box).sort((a,b)=>b[2]*b[3]-a[2]*a[3])
  const bounds=parts[0]
  return parts.length===1?{bounds}:{bounds,parts,area:parts.reduce((sum,[,,w,h])=>sum+w*h,0)}
 })
}
function sharedArea(a,b){
 let area=0
 for(const [x,z,w,h] of a.parts??[a.bounds])for(const [u,v,m,n] of b.parts??[b.bounds])
  area+=overlap(interval(x,w),interval(u,m))*overlap(interval(z,h),interval(v,n))
 return area
}
function nameRooms(d,level,previous=[]){
 const floor=d.levels[level],geometry=regions(d,floor.walls)
 const used=new Set(previous.map(q=>q.id)),mirror=level?-1:1
 // Keep the label with the largest surviving part of a room after a cut.
 const labels=[['living','Wohnzimmer'],['dining','Esszimmer'],['bedroom','Schlafzimmer'],['office','Arbeitszimmer']]
 const order=({bounds:[x,z]})=>(x*mirror<=0?0:1)+(z*mirror>0?2:0)
 geometry.sort((a,b)=>order(a)-order(b))
 const assignments=new Map(),claimed=new Set(),pairs=[]
 for(const [i,shape] of geometry.entries())for(const prev of previous){
  const area=sharedArea(shape,prev)
  if(area>0)pairs.push({i,prev,area})
 }
 for(const {i,prev} of pairs.sort((a,b)=>b.area-a.area)){
  if(assignments.has(i)||claimed.has(prev))continue
  assignments.set(i,prev);claimed.add(prev)
 }
 floor.rooms=geometry.map((shape,i)=>{
  const best=assignments.get(i)
  let id,label
  if(best){
   id=best.id;label=best.label
  }else if(!previous.length&&labels[i]){
   ;[id,label]=labels[i]
  }else{
   let n=i+1
   while(used.has('room'+n))n++
   id='room'+n;label='Zimmer '+n
  }
  used.add(id)
  return {id,label,...shape}
 })
}
function floorTemplate(d,level){
 const upper=level===1,mirror=upper?-1:1
 const floor={label:d.houseType==='apartment'?'Wohnung · 2. OG':upper?'Obergeschoss':'Erdgeschoss',walls:[],rooms:[]}
 d.levels.push(floor)
 const w=d.width,h=d.depth
 const split=({duplex:.035,apartment:.065,bungalow:.11})[d.houseType]??.08
 const x=mirror*snap(w*(d.preset==='open'?.18:split))
 const z=mirror*snap(h*(d.houseType==='bungalow'?.09:.055))
 function wall(x1,z1,x2,z2,centres,width=90){
  const id='w'+level+'_'+floor.walls.length
  floor.walls.push({id,x1,z1,x2,z2,doors:centres.map((n,i)=>({id:id+'d'+i,offset:snap(n),width}))})
 }
 if(d.preset==='open')wall(x,-h/2,x,h/2,[h*.5],140)
 else if(d.preset!=='empty'){
  wall(x,-h/2,x,h/2,[(h/2+z)/2,h/2+(h/2+z)/2])
  wall(x,z,mirror*w/2,z,[])
  if(d.preset==='studio')wall(x,z,-mirror*w/2,z,[(w/2+abs(x))/2])
 }
 nameRooms(d,level)
 if(d.preset==='open')floor.rooms[1]={...floor.rooms[1],id:'bedroom',label:'Schlafzimmer'}
}

// A nearest free centre lies on the grid beside an obstacle, near the
// requested centre or at the boundary. Test those positions before giving
// up. This keeps placement deterministic on a large floor or a narrow one.
function nearest(home,item,bounds,room){
 const [x,z,w,h]=bounds,[a,b]=size(item),level=item.level
 const walls=dividers(home,level),doors=doorways(home,level,80)
 const occupied=[...walls,...doors,...home.filter(q=>q.id!==item.id&&q.level===level).map(q=>[q.x,q.z,...size(q)])]
 function candidates(axis,centre,run,extent,target){
  const lo=Math.ceil((centre-run/2+extent/2+2)/GRID)*GRID,hi=Math.floor((centre+run/2-extent/2-2)/GRID)*GRID
  if(lo>hi)return []
  const choices=new Set([lo,hi,within(snap(target),lo,hi)])
  for(const rect of occupied){
   const offset=(rect[axis+2]+extent)/2+2
   for(const v of [Math.floor((rect[axis]-offset)/GRID)*GRID,Math.ceil((rect[axis]+offset)/GRID)*GRID])
    if(v>=lo&&v<=hi)choices.add(v)
  }
  return [...choices].sort((a,b)=>abs(a-target)-abs(b-target))
 }
 const xs=candidates(0,x,w,a,item.x),zs=candidates(1,z,h,b,item.z)
 let best=null,dist=Infinity
 for(const x of xs)for(const z of zs){
  const delta=(item.x-x)**2+(item.z-z)**2
  if(delta>=dist)break
  const next={...item,x,z}
  if((!room||inRoom(next,room))&&!placementIssue(home,next,walls,doors)){best=next;dist=delta}
 }
 return best
}
function freeSpot(d,item,bounds){
 const all=[0,0,d.width,d.depth]
 return (bounds&&nearest(d.home,item,bounds))||nearest(d.home,item,all)
}
// A turn in the planner must still land on the 5 cm grid. Keep the old
// pivot inside the result so a blocked item cannot jump across a wall.
export function turnInPlan(d,item,delta){
 const next={...item,turn:(item.turn+delta+4)%4}
 if(!placementIssue(d.home,next))return next
 const [w,h]=size(next)
 const spot=nearest(d.home,next,[0,0,d.width,d.depth])
 return spot&&abs(item.x-spot.x)<=w/2&&abs(item.z-spot.z)<=h/2?spot:next
}
function fitRoom(d,item,room){
 const bounds=room&&!room.parts?room.bounds:[0,0,d.width,d.depth]
 return nearest(d.home,item,bounds,room)
}
function furnish(d,level){
 if(d.preset==='empty')return
 const mirror=level?-1:1,rooms=d.levels[level].rooms
 function put(type,room,u,v,turn=0){
  const bounds=(rooms.find(q=>q.id===room)??rooms[0]).bounds
  const [x,z,w,h]=bounds
  const item={...makeItem(type,0,0,level,type+(level?'Upper':'')),turn}
  const [a,b]=size(item)
  item.x=snap(x+mirror*u*(w-a)/2)
  item.z=snap(z+mirror*v*(h-b)/2)
  const spot=freeSpot(d,item,bounds)
  if(spot)d.home.push(spot)
 }
 put('bed','bedroom',-.44,.12)
 put('wardrobe','bedroom',.90,.12,3)
 put('sofa','living',.12,.65)
 put('table','dining',-.2,.70)
 if(!level){
  put('fridge','dining',.91,-.9)
  put('washer','dining',-.91,-.9)
  put('kettle','dining',.06,-.9)
  put('tv','living',.35,-.73)
  put('pc','office',-.89,-.82)
  put('fan','living',-.91,.06)
 }else put('book','office',.70,-.82)
 put('side','living',-.72,.65)
 put('green','dining',.87,.55)
}
export function resetHouseDesign(p,preset='default'){
 const d={version:1,...envelope(p),levels:[],home:[],active:[],custom:false,
  preset:housePresets.some(q=>q.id===preset)?preset:'default',finish:{...materials,...p.houseDesign?.finish}}
 bindFloorPlan(d.home,d)
 for(let i=0;i<levelCount(d);i++){floorTemplate(d,i);furnish(d,i)}
 // Preserve the familiar appliance order and the initially focused TV.
 const order=['tv','pc','fan','fridge','washer','kettle','sofa','side','table','bed','wardrobe','green']
 d.home.sort((a,b)=>a.level-b.level||order.indexOf(a.type)-order.indexOf(b.type))
 bindFloorPlan(d.home,d)
 p.houseDesign=d
 return d
}

const validId=id=>typeof id==='string'&&/^[a-zA-Z][a-zA-Z0-9_-]{0,47}$/.test(id)
const validLabel=s=>typeof s==='string'&&/^[\p{L}\p{M}\p{N} ·.\/,'’&+()_–-]{1,40}$/u.test(s)&&!!s.trim()
const onGrid=(n,extent)=>Number.isFinite(n)&&abs(n)<=extent/2&&(n%GRID===0||abs(n)===extent/2)
function wallIssue(d,walls,ids){
 if(!Array.isArray(walls)||walls.length>48)return 'Maximal 48 Wände pro Stockwerk.'
 for(const w of walls){
  if(!w||!validId(w.id)||ids.has(w.id))return 'Wand nicht eindeutig.'
  ids.add(w.id)
  if(![w.x1,w.x2].every(n=>onGrid(n,d.width))||![w.z1,w.z2].every(n=>onGrid(n,d.depth)))return 'Wand im Grundriss und auf dem Raster platzieren.'
  if(w.x1!==w.x2&&w.z1!==w.z2)return 'Wand waagerecht oder senkrecht zeichnen.'
  if(wallLength(w)<20)return 'Wand mindestens 20 cm lang zeichnen.'
  if(abs(axis(w))+wallThickness/2>(horizontal(w)?d.depth:d.width)/2)return 'Wand liegt auf der Außenkante.'
  if(!Array.isArray(w.doors)||w.doors.length>12)return 'Türöffnungen prüfen.'
  let end=0
  for(const door of [...w.doors].sort((a,b)=>a?.offset-b?.offset)){
   if(!door||!validId(door.id)||ids.has(door.id))return 'Tür nicht eindeutig.'
   ids.add(door.id)
   if(!Number.isInteger(door.width)||door.width<70||door.width>160||door.width%GRID)return 'Türbreite zwischen 70 und 160 cm wählen.'
   if(!Number.isInteger(door.offset)||door.offset%GRID||door.offset-door.width/2<end+10||
      door.offset+door.width/2>wallLength(w)-10)return 'Mindestens 10 cm Abstand zu Wandenden und Türen lassen.'
   end=door.offset+door.width/2
  }
 }
 const pieces=walls.map(wallSegments)
 for(const w of walls){
  const doors=w.doors.map(a=>doorRect(w,a,80))
  for(const [i,other] of walls.entries()){
   if(w===other)continue
   if(horizontal(w)===horizontal(other)&&abs(axis(w)-axis(other))<wallThickness&&overlap(span(w),span(other))>0)
    return 'Wände überlappen sich.'
   for(const [x,z,width,depth] of doors){
    if(pieces[i].some(([u,v,m,n])=>abs(u-x)*2<width+m&&abs(v-z)*2<depth+n))
     return 'Türöffnung an der Wandkreuzung frei halten.'
   }
  }
 }
 return ''
}
const clock=n=>Number.isInteger(n)&&n>=0&&n<1440
export function homeIssue(d,home,active,planning=false){
 if(!Array.isArray(home)||home.length>maxItems||!Array.isArray(active))return 'Einrichtung prüfen.'
 const ids=new Set(),loads=new Set()
 for(const a of home){
  if(!a||typeof a.type!=='string'||!Object.hasOwn(furniture,a.type)||!validId(a.id)||ids.has(a.id))return 'Einrichtung nicht eindeutig.'
  ids.add(a.id)
  if(!Number.isInteger(a.level)||!d.levels[a.level]||!Number.isInteger(a.turn)||a.turn<0||a.turn>3||
     ![a.x,a.z].every(n=>Number.isInteger(n)&&(!planning||n%GRID===0)))return 'Position und Drehung prüfen.'
  if(!Number.isFinite(a.energy)||a.energy<0||planning&&a.energy!==0)return 'Gerätezähler prüfen.'
  if(typeof a.program!=='boolean'||!clock(a.from)||!clock(a.to))return 'Schaltzeiten prüfen.'
  if(watts(a)){
   if(a.watts!=null&&!validWatts(a.watts))return 'Leistung zwischen 1 und 22.000 W wählen.'
   loads.add(a.id)
  }else if(a.program||a.watts||a.energy)return 'Ein Möbelstück verbraucht keinen Strom.'
 }
 if(loads.size>maxDevices)return 'Maximal '+maxDevices+' elektrische Geräte pro Haus.'
 if(new Set(active).size!==active.length||active.some(id=>!loads.has(id)))return 'Geräteschalter prüfen.'
 bindFloorPlan(home,d)
 const walls=d.levels.map((_,i)=>dividers(home,i)),doors=d.levels.map((_,i)=>doorways(home,i,80))
 for(const a of home){
  const reason=placementIssue(home,a,walls[a.level],doors[a.level])
  if(reason)return furniture[a.type][0]+' · '+reason
 }
 return ''
}
export function designIssue(d){
 if(d?.version!==1||d.houseType!==houseType(d).id||!Number.isInteger(d.width)||!Number.isInteger(d.depth)||d.width<100||d.depth<100||
    d.width>3000||d.depth>3000||!Array.isArray(d.levels)||d.levels.length!==levelCount(d))return 'Hausmaße und Stockwerke prüfen.'
 if(!outletValid(d,d.outlet))return 'AC-Anschlusspunkt prüfen.'
 if(!housePresets.some(p=>p.id===d.preset)||!d.finish||!Object.keys(materials).every(k=>validId(d.finish[k])))return 'Hausvorlage prüfen.'
 const ids=new Set()
 for(const floor of d.levels){
  if(!validLabel(floor?.label))return 'Stockwerk prüfen.'
  const issue=wallIssue(d,floor.walls,ids)
  if(issue)return issue
  const cells=regions(d,floor.walls)
  if(!Array.isArray(floor.rooms)||cells.length!==floor.rooms.length)return 'Raumaufteilung prüfen.'
  const labels=new Set()
  for(const room of floor.rooms){
   if(!room||!validLabel(room.label)||!validId(room.id)||labels.has(room.id)||
      !Array.isArray(room.bounds)||room.bounds.length!==4)return 'Zimmer prüfen.'
   labels.add(room.id)
   const index=cells.findIndex(cell=>cell.bounds.every((x,k)=>x===room.bounds[k]))
   if(index<0)return 'Zimmergrenzen prüfen.'
   const {parts,area}=cells[index]
   if(room.area!==area||parts?.length!==room.parts?.length||
      parts&&(!Array.isArray(room.parts)||!parts.every((r,i)=>r.every((v,k)=>v===room.parts[i]?.[k])))||
      !parts&&room.parts!=null)return 'Zimmerflächen prüfen.'
   cells.splice(index,1)
  }
 }
 const issue=outletIssue(d)||homeIssue(d,d.home,d.active,true)
 if(issue)return issue
 return d.home.some(a=>ids.has(a.id))?'Kennung doppelt vergeben.':''
}
export function houseDesignIssue(p){
 const d=p.houseDesign
 if(d==null)return ''
 const shape=envelope(p)
 if(shape.width!==d.width||shape.depth!==d.depth||shape.houseType!==d.houseType)
  return 'Der Grundriss passt nicht mehr ins Haus. Maße anpassen oder eine Vorlage neu laden.'
 return designIssue(d)
}

// Scale anchors, not appliance dimensions or door widths. If an edited
// layout cannot fit the new envelope, retain it intact for correction.
function fitDesign(before,shape,p){
 const d={...structuredClone(before),...shape,home:[]}
 const sx=d.width/before.width,sz=d.depth/before.depth
 if(d.outlet){
  d.outlet.x=Math.round(d.outlet.x*sx*2)/2
  d.outlet.z=Math.round(d.outlet.z*sz*2)/2
 }
 for(const [i,floor] of d.levels.entries()){
  for(const w of floor.walls){
   const length=wallLength(w)
   for(const k of ['x1','x2'])w[k]=atEdge(w[k]*sx,d.width)
   for(const k of ['z1','z2'])w[k]=atEdge(w[k]*sz,d.depth)
   for(const door of w.doors)door.offset=snap(door.offset*wallLength(w)/length)
  }
  if(wallIssue(d,floor.walls,new Set()))return null
  const scale=([x,z,w,h])=>[x*sx,z*sz,w*sx,h*sz]
  const prior=floor.rooms.map(room=>({...room,bounds:scale(room.bounds),parts:room.parts?.map(scale)}))
  nameRooms(d,i,prior)
 }
 if(d.outlet){
  const o=d.outlet,plan={...p,houseDesign:d}
  d.outlet=positionOutlet(plan,o,o.level,o.side)||positionOutlet(plan,o,o.level)
 }
 bindFloorPlan(d.home,d)
 for(const a of before.home){
  const former=roomOf(a,before)
  const room=d.levels[a.level].rooms.find(r=>r.id===former?.id)
  if(!room)return null
  const next=fitRoom(d,{...a,x:snap(a.x*sx),z:snap(a.z*sz)},room)
  if(!next)return null
  d.home.push(next)
 }
 return designIssue(d)?null:d
}
export function ensureHouseDesign(p){
 const old=p.houseDesign,shape=envelope(p)
 if(!old||old.houseType!==shape.houseType)return resetHouseDesign(p)
 if(old.width!==shape.width||old.depth!==shape.depth){
  if(!old.custom)return resetHouseDesign(p,old.preset)
  if(!designIssue(old)){
   const resized=fitDesign(old,shape,p)
   if(resized)Object.assign(old,resized)
  }
 }
 bindFloorPlan(old.home,old)
 return old
}

const reject=reason=>({ok:false,reason,id:null})
const locate=(floor,id)=>floor.walls.find(w=>w.doors.some(d=>d.id===id))
// Transactional edits let both the pointer preview and the form use the
// exact same rejection rules. Failed operations never partially move a door.
export function editHouse(d,level,op){
 if(!Number.isInteger(level)||!d?.levels?.[level]||!op)return reject('Stockwerk wählen.')
 const next=structuredClone(d),floor=next.levels[level]
 bindFloorPlan(next.home,next)
 const ids=new Set(next.home.map(a=>a.id))
 for(const story of next.levels)for(const w of story.walls){
  ids.add(w.id)
  for(const door of w.doors)ids.add(door.id)
 }
 const owner=locate(floor,op.id),wall=floor.walls.find(w=>w.id===op.id)
 const old=next.home.find(a=>a.id===op.id)
 let id=op.id
 if(op.kind==='outlet'){
  id='ac.home'
  const {x,z,turn,height,side}=op
  next.outlet={x,z,level,turn,height,side}
 }else if(op.kind==='room'){
  const room=floor.rooms.find(r=>r.id===id)
  if(!room)return reject('Zimmer auswählen.')
  if(!validLabel(op.label))return reject('Raumnamen mit 1 bis 40 Zeichen eingeben.')
  room.label=op.label.trim()
 }else if(op.kind==='wall'){
  if(id&&!wall)return reject('Wand auswählen.')
  id=wall?.id??newId('wall',ids)
  const updated={id,doors:wall?.doors??[]}
  for(const key of ['x1','z1','x2','z2']){
   const n=op[key]??wall?.[key]
   if(!Number.isFinite(n))return reject('Anfang und Ende der Wand wählen.')
   updated[key]=atEdge(n,key[0]==='x'?d.width:d.depth)
  }
  if(wall)Object.assign(wall,updated)
  else floor.walls.push(updated)
 }else if(op.kind==='door'){
  if(id&&!owner)return reject('Tür auswählen.')
  const target=op.wall?floor.walls.find(w=>w.id===op.wall):owner
  if(!target)return reject('Zuerst eine Wand wählen.')
  const existing=owner?.doors.find(t=>t.id===id)
  const offset=op.offset??existing?.offset??wallLength(target)/2,width=op.width??existing?.width??90
  if(![offset,width].every(Number.isFinite))return reject('Türposition und Breite prüfen.')
  if(width<70||width>160)return reject('Türbreite zwischen 70 und 160 cm wählen.')
  id=existing?.id??newId('door',ids)
  const updated={id,offset:snap(offset),width:snap(width)}
  // The door's position in this wall's list is its displayed number.
  if(owner===target)Object.assign(existing,updated)
  else{
   if(owner)owner.doors=owner.doors.filter(t=>t!==existing)
   target.doors.push(updated)
  }
 }else if(op.kind==='item'||op.kind==='copy'){
  const copy=op.kind==='copy',type=old?.type??op.type
  if((id||copy)&&!old||!Object.hasOwn(furniture,type))return reject('Gerät oder Möbelstück wählen.')
  if(old&&op.type&&op.type!==old.type)return reject('Für einen anderen Typ ein neues Objekt anlegen.')
  if(!old||copy)id=newId(type,ids)
  let item=old?{...old,id,level}:makeItem(type,0,0,level,id)
  for(const key of ['turn','watts','program','from','to'])if(op[key]!=null)item[key]=op[key]
  if(op.watts===null)delete item.watts
  if(op.x!=null||op.z!=null){
   const x=op.x??item.x,z=op.z??item.z
   if(![x,z].every(Number.isFinite))return reject('Position prüfen.')
   item.x=snap(x);item.z=snap(z)
  }else if(!old||copy){
   const room=floor.rooms.find(r=>r.id===op.room)
   const placed=fitRoom(next,item,room)
   item=!placed&&!old&&op.turn==null?fitRoom(next,{...item,turn:1},room):placed
   if(!item)return reject(room?'Kein freier Platz in diesem Zimmer.':'Kein freier Platz auf diesem Stockwerk.')
  }
  if(old&&!copy)Object.assign(old,item)
  else next.home.push(item)
  const on=op.on??next.active.includes(old?.id)
  next.active=next.active.filter(a=>a!==id)
  if(on&&!item.program)next.active.push(id)
 }else if(op.kind==='remove'){
  if(wall)floor.walls.splice(floor.walls.indexOf(wall),1)
  else if(owner)owner.doors=owner.doors.filter(t=>t.id!==id)
  else if(old&&old.level===level){
   next.home.splice(next.home.indexOf(old),1)
   next.active=next.active.filter(a=>a!==id)
  }else return reject('Objekt auswählen.')
 }else return reject('Unbekannte Änderung.')
 if(op.kind==='wall'||op.kind==='remove'&&wall){
  const issue=wallIssue(next,floor.walls,new Set())
  if(issue)return reject(issue)
  nameRooms(next,level,floor.rooms)
 }
 const reason=designIssue(next)
 if(reason)return reject(reason)
 Object.assign(d,next,{custom:true})
 bindFloorPlan(d.home,d)
 return {ok:true,reason:'',id}
}

// Daily scheduled energy in kWh. This is additional to the background
// profile and excludes unserved outage demand, which only the meter knows.
export function designEnergy(d,level=null,room=null){
 let total=0
 for(const a of d.home){
  if(level!=null&&a.level!==level)continue
  if(room!=null&&roomOf(a,d)?.id!==room)continue
  const minutes=a.program?((a.to-a.from+1440)%1440||1440):d.active.includes(a.id)?1440:0
  total+=watts(a)*minutes/60000
 }
 return total
}
