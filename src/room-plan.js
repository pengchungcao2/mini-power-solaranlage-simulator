// Dimensions in cm, loads in W, local start/end as minutes after midnight.
// Gameplay estimates. A schedule replaces manual mode, never adds a second load.
import {additions} from './appliance-catalogue.js'
import {decor} from './decor-catalogue.js'
export {applianceGroups} from './appliance-catalogue.js'
export const furniture={
 tv:['Fernseher',80,194,56,18,22],
 pc:['Computer',150,158,147,9,17],
 fan:['Ventilator',40,66,54,14,18],
 fridge:['Kühlschrank',65,92,98,0,24],
 washer:['Waschmaschine',550,78,83,10,12],
 kettle:['Wasserkocher',1800,92,80,7,7.25],
 dish:['Geschirrspüler',630,76,80,12,14],
 dryer:['Trockner',485,78,83,11,13],
 lamp:['Stehleuchte',12,50,50,17,23],
 oven:['Backofen',1850,78,82,17.5,18.5],
 sofa:['Sofa',0,213,101],
 bed:['Bett',0,170,215],
 wardrobe:['Kleiderschrank',0,180,64],
 table:['Esstisch',0,158,150],
 book:['Bücherregal',0,107,39],
 green:['Zimmerpflanze',0,50,50],
 side:['Beistelltisch',0,82,64],
 ...additions,
 ...decor
}
// Games predating the house editor keep their original independent board.
export const width=1080,depth=810
export const maxDevices=24,maxItems=maxDevices+30,maxWatts=22000
export const levelCount=p=>['family','duplex','villa','townhouse'].includes(p.houseType??p.houseDesign?.houseType)?2:1
// The walls are stored once in plan.houseDesign, while the live appliance
// counters and poses live in operation.home. Reattach after JSON hydration.
const designs=new WeakMap()
// An occupied house has movable furniture, independent of the original
// plan. Keep installed equipment and paid cable runs fixed when it moves.
const installations=new WeakMap()
export function reserveInstallation(home,floors,pose,paths,rise){
 const boxes=[]
 function add(f,x,z,w,h,angle,reason){
  const c=Math.cos(angle),s=Math.sin(angle)
  boxes.push({level:f.level,x:100*(x-f.origin.x),z:100*(z-f.origin.z),a:w*50,b:h*50,c,s,reason})
 }
 for(const f of floors){
  if(pose?.f.id===f.id){
   const {center,size,right}=pose
   add(f,center.x,center.z,size.width+.10,size.depth+.16,Math.atan2(-right.z,right.x),'Gerät im Weg')
  }
  const inside=p=>Math.abs(p.x-f.origin.x)<=f.width/2+.001&&Math.abs(p.z-f.origin.z)<=f.height/2+.001&&
   p.y>=f.origin.y-.001&&p.y<f.origin.y+rise-.001
  for(const path of paths)for(let i=1;i<path.length;i++){
   const p=path[i-1],q=path[i]
   if(!inside(p)||!inside(q))continue
   const u=q.x-p.x,v=q.z-p.z
   add(f,(p.x+q.x)/2,(p.z+q.z)/2,Math.hypot(u,v)+.05,.05,Math.atan2(-v,u),'Leitung frei halten')
  }
 }
 installations.set(home,boxes)
}
export function bindFloorPlan(home,d){
 if(d&&home){
  designs.set(home,d)
  for(const a of home)if(a&&typeof a==='object')designs.set(a,d)
 }
 return home
}
const associated=(a,home)=>{
 const d=designs.get(home)
 if(d)designs.set(a,d)
 return a
}
export function floorSize(home){
 const d=designs.get(home)
 return d?[d.width,d.depth]:[width,depth]
}
const start=[
 ['tv',-215,-200],['pc',-415,-295],['fan',-460,22],['fridge',456,-326],
 ['washer',220,-326],['kettle',336,-326],['sofa',-216,152],['side',-397,143],
 ['table',321,-119],['bed',262,212],['wardrobe',468,220,3],['green',478,-71]
]
const upstairs=[
 ['bed',-272,-169],['wardrobe',-477,-187,1],['table',-274,238],['book',225,-370],
 ['side',245,-29],['sofa',245,116],['green',464,140]
]
function initialHome(p){
 const items=[]
 for(const [level,rows] of [start,upstairs].slice(0,levelCount(p)).entries()){
  for(const [type,x,z,turn=0] of rows){
   const id=items.some(a=>a.id===type)?type+'Upper':type
   items.push({...makeItem(type,x,z,level,id),turn})
  }
 }
 return items
}
export const titleFor=(a,all)=>furniture[a.type][0]+(all.filter(x=>x.type===a.type).length>1?' '+(all.filter(x=>x.type===a.type).indexOf(a)+1):'')
export const validWatts=n=>Number.isInteger(n)&&n>=1&&n<=maxWatts
export const watts=a=>furniture[a.type][1]&&validWatts(a.watts)?a.watts:furniture[a.type][1]
export function makeItem(type,x,z,level=0,id=type){
 const [,,,,from=0,to=0]=furniture[type]
 return {type,id,x,z,level,turn:0,program:false,from:Math.round(from*60),to:Math.round(to*60)%1440,energy:0}
}
export function enterHome(s,p){
 const d=p.houseDesign
 if(!s.home){
  if(d){
   s.home=d.home.map(a=>({...a,energy:0}))
   s.active=[...d.active]
  }else s.home=initialHome(p)
 }
 if(d)bindFloorPlan(s.home,d)
 if(!(s.level>=0&&s.level<levelCount(p)))s.level=0
 if(!s.home.some(a=>a.id===s.focus&&a.level===s.level))s.focus=s.home.find(a=>a.level===s.level)?.id||''
 if(!s.active)s.active=[]
 return s.home
}
export function isOn(s,a){
 if(!watts(a))return false
 if(!a.program)return s.active.includes(a.id)
 return a.from<a.to?s.minute>=a.from&&s.minute<a.to:s.minute>=a.from||s.minute<a.to
}
export function toggle(s,a){
 if(!a||!watts(a))return
 const before=isOn(s,a)
 a.program=false
 s.active=s.active.filter(x=>x!==a.id)
 if(!before)s.active.push(a.id)
}
export function size(a){
 const [,,w,d]=furniture[a.type]
 return a.turn%2?[d,w]:[w,d]
}
// The dining room and bedroom share a wall. Both have a doorway to the
// living room. On the upper floor the smaller rooms face the other side.
const halfW=width/2,halfD=depth/2
const split=[96,-32],cross=50
function rect(x1,z1,x2,z2){return [(x1+x2)/2,(z1+z2)/2,x2-x1,z2-z1]}
export const rooms=split.map((x,level)=>{
 const [left,right]=level?[-halfW,x]:[x,halfW]
 const lounge=level?rect(x,-halfD,halfW,halfD):rect(-halfW,-halfD,x,halfD)
 const rear=rect(left,-halfD,right,cross),front=rect(left,cross,right,halfD)
 return [
  {id:'living',label:'Wohnzimmer',bounds:lounge},
  {id:'dining',label:'Esszimmer',bounds:level?front:rear},
  {id:'bedroom',label:'Schlafzimmer',bounds:level?rear:front}
 ]
})
export const roomsFor=(home,level)=>designs.get(home)?.levels?.[level]?.rooms??rooms[level]??[]
export const inRoom=(a,r)=>(r.parts??[r.bounds]).some(([x,z,w,d])=>Math.abs(a.x-x)*2<=w&&Math.abs(a.z-z)*2<=d)
export const roomOf=(a,design=designs.get(a))=>(design?.levels?.[a.level]?.rooms??rooms[a.level])?.find(r=>inRoom(a,r))
export const wallThickness=10
export const wallLength=w=>Math.abs(w.x2-w.x1)+Math.abs(w.z2-w.z1)
function wallRect(w,start,end,thickness=wallThickness){
 const offset=(start+end)/2,length=end-start
 if(w.z1===w.z2)return [w.x1+Math.sign(w.x2-w.x1)*offset,w.z1,length,thickness]
 return [w.x1,w.z1+Math.sign(w.z2-w.z1)*offset,thickness,length]
}
// Offsets are measured along the wall from its first point to the centre
// of the door. Reversing the wall therefore reverses the local coordinate.
export function doorRect(w,door,thickness=wallThickness){
 return wallRect(w,door.offset-door.width/2,door.offset+door.width/2,thickness)
}
export function wallSegments(w){
 const pieces=[],length=wallLength(w)
 let offset=0
 for(const d of [...(w.doors??[])].sort((a,b)=>a.offset-b.offset)){
  const start=d.offset-d.width/2
  if(start>offset)pieces.push(wallRect(w,offset,start))
  offset=d.offset+d.width/2
 }
 if(length>offset)pieces.push(wallRect(w,offset,length))
 return pieces
}
export function doorways(home,level,thickness=wallThickness){
 const sketch=designs.get(home)?.levels?.[level]
 return sketch?sketch.walls.flatMap(w=>w.doors.map(d=>doorRect(w,d,thickness))):[]
}
const floorPlan=split.map((x,level)=>[
 rect(x-5,-halfD,x+5,-68),
 rect(x-5,42,x+5,205),
 rect(x-5,311,x+5,halfD),
 rect(level?-halfW:x,cross-5,level?x:halfW,cross+5)
])
function intersects(a,[x,z,w,d]){
 const [u,v]=size(a)
 return Math.abs(a.x-x)*2<w+u+4&&Math.abs(a.z-z)*2<d+v+4
}
// Centimetres from the same plan anchor as the visible socket. Include
// space for the straight plug and the bend leading down to the floor.
export function outletArea(a){
 if(a?.side==='floor')return [a.x,a.z+4,30,32]
 if(a?.side==='inside'){
  const dx=[0,1,0,-1][a.turn],dz=[1,0,-1,0][a.turn]
  return [a.x+22.5*dx,a.z+22.5*dz,dx?35:30,dx?30:35]
 }
}
export function dividers(home,level){
 const sketch=designs.get(home)?.levels?.[level]
 if(sketch)return sketch.walls.flatMap(wallSegments)
 // A pre-expansion save may have items crossing a new partition. Leave
 // only those spans open until the player moves the conflicting item.
 let walls=floorPlan[level]||[]
 for(const a of home){
  if(a.level!==level)continue
  const [u,v]=size(a)
  walls=walls.flatMap(seg=>{
   if(!intersects(a,seg))return [seg]
   const [x,z,w,d]=seg,l=x-w/2,r=x+w/2,t=z-d/2,b=z+d/2
   return (w<d?[rect(l,t,r,a.z-v/2-2),rect(l,a.z+v/2+2,r,b)]:
    [rect(l,t,a.x-u/2-2,b),rect(a.x+u/2+2,t,r,b)]).filter(s=>s[2]>=10&&s[3]>=10)
  })
 }
 return walls
}
export function placementIssue(home,a,walls=dividers(home,a.level),openings=doorways(home,a.level,80)){
 const [span,run]=floorSize(home)
 if(designs.has(home)&&!designs.get(home).levels[a.level])return 'Stockwerk nicht vorhanden'
 const [w,d]=size(a)
 if(!Number.isFinite(a.x+a.z)||Math.abs(a.x)*2+w>span-4||Math.abs(a.z)*2+d>run-4)return 'Außerhalb des Raums'
 if(walls.some(segment=>intersects(a,segment)))return 'Trennwand im Weg'
 if(openings.some(segment=>intersects(a,segment)))return 'Türöffnung frei halten'
 const socket=designs.get(home)?.outlet
 const area=socket?.level===a.level&&outletArea(socket)
 if(area&&intersects(a,area))return 'AC-Anschlusspunkt frei halten'
 for(const box of installations.get(home)||[]){
  if(box.level!==a.level)continue
  const {a:u,b:v,c,s}=box,x=a.x-box.x,z=a.z-box.z,C=Math.abs(c),S=Math.abs(s)
  if(Math.abs(x)<w/2+u*C+v*S&&Math.abs(z)<d/2+u*S+v*C&&
    Math.abs(c*x-s*z)<u+(w*C+d*S)/2&&Math.abs(s*x+c*z)<v+(w*S+d*C)/2)return box.reason
 }
 const occupied=home.find(b=>{
  if(b.id===a.id||b.level!==a.level)return false
  const [u,v]=size(b)
  return Math.abs(a.x-b.x)*2<w+u+4&&Math.abs(a.z-b.z)*2<d+v+4
 })
 return occupied?titleFor(occupied,home)+' im Weg':''
}
export const fits=(home,a)=>!placementIssue(home,a)
// Top view uses centimetres. The fine step keeps old saves, model
// dimensions and touch/keyboard adjustment on the same integral units.
export function placementTarget(item,point,free=false){
 const snap=n=>free?Math.round(n):Math.round(n/5)*5
 return associated({...item,x:snap(point.x),z:snap(point.z)},item)
}
export function rotatedPlacement(item,delta,home=item){
 const next={...item,turn:(item.turn+delta+4)%4}
 const [w,d]=size(next)
 const [span,run]=floorSize(home)
 // Rotate in place wherever possible. Near the outer edge only, shift
 // just enough to keep the back of the device within the same room.
 const inside=(x,limit)=>Math.sign(x)*Math.min(Math.abs(x),Math.floor(limit/2)-2)
 next.x=inside(next.x,span-w)
 next.z=inside(next.z,run-d)
 return associated(next,home)
}
export function emptyPlace(home,item,roomId){
 // Leave some space between devices before using close gaps. This keeps
 // controls readable without blocking a manually chosen, otherwise valid spot.
 const pos={...item},walls=dividers(home,item.level),openings=doorways(home,item.level,80)
 const room=roomsFor(home,item.level).find(r=>r.id===roomId)
 const [cx,cz,span,run]=room&&!room.parts?room.bounds:[0,0,...floorSize(home)]
 const occupied=home.filter(a=>a.level===pos.level&&a.id!==pos.id).map(a=>[a.x,a.z,...size(a)])
 for(const roomy of [true,false])for(const turn of [item.turn,(item.turn+1)%4]){
  pos.turn=turn
  const [w,d]=size(pos)
  for(pos.z=Math.ceil((2*cz-run+d+4)/10)*5;pos.z<=cz+(run-d-4)/2;pos.z+=10)
   for(pos.x=Math.ceil((2*cx-span+w+4)/10)*5;pos.x<=cx+(span-w-4)/2;pos.x+=10){
    if(room?.parts&&!inRoom(pos,room))continue
    if(roomy&&occupied.some(([x,z,u,v])=>Math.abs(pos.x-x)*2<w+u+60&&Math.abs(pos.z-z)*2<d+v+60))continue
    if(!placementIssue(home,pos,walls,openings))return associated(pos,home)
   }
 }
 return null
}
export function addItem(s,type,roomId){
 if(!Object.hasOwn(furniture,type)||s.home.length>=maxItems||furniture[type][1]&&s.home.filter(watts).length>=maxDevices)return null
 let serial=1
 while(s.home.some(a=>a.id===type+serial))++serial
 const next=emptyPlace(s.home,makeItem(type,0,0,s.level,type+serial),roomId)
 if(next){s.home.push(next);s.focus=next.id}
 return next
}
export function relocate(s,a,patch){
 if(!a)return false
 const next={...a,...patch}
 if(next.level!==a.level){
  const best=fits(s.home,next)?next:emptyPlace(s.home,next)
  if(!best)return false
  Object.assign(next,best)
 }
 if(!fits(s.home,next))return false
 Object.assign(a,next)
 s.level=a.level;s.focus=a.id
 return true
}
// Totals are bounded by the catalogue size. A new appliance may later
// reuse a room ID, so never put its previous owner's kWh on the new item.
export const emptyRemovalLog=()=>({complete:true,byType:{}})
export function removeItem(s,a,{discard=false}={}){
 if(!a||!s.home.includes(a))return
 if(!discard&&furniture[a.type]?.[1]>0){
  // An old save has no record of devices removed before this feature.
  const log=s.removedDevices??={complete:false,byType:{}}
  const row=log.byType[a.type]??={count:0,energy:0}
  row.count++
  if(Number.isFinite(a.energy)&&a.energy>=0)row.energy+=a.energy
  else row.missing=true
 }
 s.active=s.active.filter(id=>id!==a.id)
 s.home.splice(s.home.indexOf(a),1)
 s.focus=s.home.find(b=>b.level===s.level)?.id||''
}
// Old saves have no separate rename flag. Only the exact built-in name
// for this room ID is a translation key. All other names are player text.
const roomNames={living:'Wohnzimmer',dining:'Esszimmer',bedroom:'Schlafzimmer',office:'Arbeitszimmer'}
export function namedRoom(room){
 if(!room)return false
 const original=/^room\d+$/.test(room.id)?'Zimmer '+room.id.slice(4):roomNames[room.id]
 return room.label!==original
}
