import {collectorMap,arrayJunction,collectorKey,previousWiring} from './pv-collector.js'
import {outletWorld} from './ac-outlet.js'
// Both the drawing and the comparison panel consume the same polyline.
// Values below are single route lengths, not a cable bill of materials.
import {cableRoute,bestPorts} from './cable.js'
import {wireFace} from './surfaces.js'
import {initialTowerCount,bankGroups} from './retrofit-towers.js'
import {isBankMPPT,device,seriesCount} from './rules.js'
import {mc4Frame} from './hms-terminals.js'
import {sidePair} from './storage-terminals.js'
import {shelterLead,cableRack} from './device-shelter.js'
export const groupedInputs=bankGroups
const splitAt=d=>d?.micros?device(d.micros[0]).ports:0
export function bothMicros(g){
 const d=device(g.dev),split=splitAt(d)
 return !split||g.cables.some(id=>id>0&&id<=split)&&g.cables.some(id=>id>split&&id<=d.ports)
}
export function portLabel(g,id){
 const split=splitAt(device(g.dev))
 if(split)return 'Gerät '+(id>split?2:1)+' · PV '+(id>split?id-split:id)
 if(groupedInputs(g)||g.dev==='sbmax')return 'MPPT '+id
 return initialTowerCount(g)>1?'Gerät '+(1+Math.floor((id-1)/4))+' · PV '+(1+(id-1)%4):'PV '+id
}
export const isAC=g=>g.activeCable==='ac'
export const moduleFace=p=>({pitch:'roof',flat:'roof',balcony:'rail',wall:'wall',fence:'fence'})[p.id]||'ground'
export const metres=n=>Number.isFinite(n)?n:0
export const savedRun=(g,i)=>i==='ac'?{track:g.acTrack,bends:g.acBends}:{track:g.tracks?.[i],bends:g.bends?.[i]}
// The index-only map is also used to interpret legacy invoices.
// Only the string inverter links neighbouring modules in series.
export function stringMap(n,id){
 const count=isBankMPPT(id)?Math.min(4,n):seriesCount(n,id)
 return Array.from({length:n},(_,i)=>Math.floor(i*count/n))
}
export function stringRows(p,id){
 const map=stringMap(p.count,id)
 return Array.from({length:map.at(-1)+1},(_,i)=>{
  const first=map.indexOf(i),last=map.lastIndexOf(i)
  return {first,last,size:last-first+1,label:(isBankMPPT(id)?'MPPT ':'Strang ')+(i+1)+' · M'+(first+1)+(first===last?'':'–'+(last+1))}
 })
}
export function saveWires(g){
 return {cables:[...g.cables],tracks:[...g.tracks||[]],bends:(g.bends||[]).map(b=>b?.map(p=>({...p}))||[]),
  acBends:(g.acBends||[]).map(b=>({...b})),acTrack:g.acTrack??null}
}
export function snapshotDevice(g){
 return {dev:g.dev,loc:g.loc,custom:g.custom&&{...g.custom},...saveWires(g)}
}
export function attachInfo(g,plan){
 Object.assign(g,plan)
 g.activeCable=null;g.pendingPort=null;g.floorView=false;g.readyAC=g.cables.every(Boolean)
}
export function setWire(g,index,port,track,bends){
 if(index==='ac'){
  g.acTrack=track;g.acBends=bends
 }else{
  g.cables[index]=port
  ;(g.tracks??=[])[index]=track
  ;(g.bends??=[])[index]=bends
 }
 g.wireUndo=null;g.floorView=false;g.routeBends=[];g.pendingPort=null;g.activeCable=null
 g.readyAC=g.cables.every(Boolean)
}
// A per-frame bundle: terminal coordinates are resolved once, even when
// checking every combination of four inputs. Rebuild when the device moves.
export function wiring(g,wx,points,ac,pose,anchor,d){
 const plan=g.plan,face=wireFace(anchor.face),cache=new Map()
 const source=i=>moduleFace({id:plan.layout?.[i]?.site??plan.id})
 const strings=d.strings?stringMap(points.length,d.id):null
 const groups=!d.rig?.bundled&&groupedInputs(g.dev?g:{...g,dev:d.id})?stringMap(points.length,d.id):null
 const legacyEntry=previousWiring(g)
 const socket=outletWorld(plan,wx)
 // Leave the faceplate along the actual plug axis before dropping to
 // the floor. Keep legacy surveys and ordinary exterior outlets intact.
 const socketAxis=!legacyEntry&&(socket.side==='inside'||socket.side==='floor')?
  socket.point.clone().set(Math.sin(socket.heading),0,Math.cos(socket.heading)):undefined
 const collectors=new Map()
 const side=pose.size?.sidePorts,reverse=pose.size?.pvRight
 const right=reverse?pose.right.clone().negate():pose.right
 const pvDirection=side?right.clone().negate():pose.size?.rearPorts?pose.facing.clone().negate():pose.facing
 const plug=()=>({axis:pvDirection,...(side?sidePair(d.id,pose.up,pose.facing):{up:pose.right,pitch:.012})})
 const gridDirection=pose.size?.acAxis?.clone().applyQuaternion(pose.q)||
  (d.rig?.hub?pose.facing:side?right:pvDirection)
 const terminal=i=>!strings||strings[i]!==strings[i+1]
 let rack
 function line(i,port,run={}){
  const acLine=i==='ac'
  const {track=null,bends=[]}=run
  const key=JSON.stringify([i,port,track,bends])
  if(cache.has(key))return cache.get(key)
  // Sparse saved bend lists contain null after a JSON round trip.
  const opt={plan,wx,legacyEntry,preview:!!g.demo,index:acLine?4:i,track,bends:(bends??[]).map(b=>({...b,face:wireFace(b.face||'ground')}))}
  const mc4=acLine?null:reverse||d.id==='sbmax'&&terminal(i)?plug():mc4Frame(pose,port-1)
  const endpoints=acLine?{
   start:pose.ac,startDir:gridDirection,from:face,end:ac,endDir:socketAxis,to:socket.face
  }:!terminal(i)?{
   start:points[i],from:source(i),end:points[i+1],to:source(i+1)
  }:{
   start:points[i],from:source(i),end:pose.port(port-1),endDir:mc4?.axis||pvDirection,to:face
  }
  const route=cableRoute({...opt,...endpoints,equipment:true})
  if(acLine&&g.loc===0)shelterLead(route,pose)
  if(acLine&&route.available&&pose.size?.hiAC){
   const {grid,offGrid}=pose.size.hiAC
   route.hiAC={grid:pose.local(grid.clone()),offGrid:pose.local(offGrid.clone()),
    right:pose.right,hmsAxis:gridDirection,wall:pose.vertical}
  }
  if(pose.size?.sidePorts||pose.size?.rearPorts){
   route.rack=rack??=cableRack(pose,g.loc===0)
   if(!acLine)route.lane=(d.rig?.localPorts?.[i]||port||1)-1
  }
  if(mc4)route.mc4=mc4
  if(strings&&!acLine)route.string=strings[i]
  if(groups&&!acLine)route.mppt=port
  if(cache.size>256)cache.clear()
  cache.set(key,route)
  return route
 }
 function run(i,record=g){
  const port=i==='ac'?0:record.cables[i]
  if(groups&&port&&!legacyEntry){
   const slots=record.cables.flatMap((v,k)=>v===port?[k]:[])
   if(slots.length===2||slots.length===3){
    const key=collectorKey(record,port)
    if(!collectors.has(key)){
     const mc4=plug()
     const mount=(side||pose.size?.rearPorts)?(rack??=cableRack(pose,g.loc===0)):null
     collectors.set(key,arrayJunction({record,slots,points,source,plan,wx,preview:!!g.demo,port,to:wireFace(anchor.face),
      end:pose.port(port-1),endDir:pvDirection,mc4,rack:mount,lane:(d.rig?.localPorts?.[i]||port)-1}))
    }
    const paths=collectors.get(key)
    if(paths)return paths[slots.indexOf(i)]
   }
  }
  const route=line(i,port,savedRun(record,i))
  if(!port||!isBankMPPT(d.id))return route
  if(groups){
   const slots=[]
   record.cables.forEach((value,k)=>{if(value===port)slots.push(k)})
   if(slots.length===2||slots.length===3){
    // The outlet end of a Y shares the 129 mm gap to the Power Dock.
    // Limit only the loose plug's travel, keeping its seated depth.
    const nearDock=side&&d.rig?.hub&&d.rig.hosts[i]===1
    return {...route,branch:{kind:slots.length,slot:slots.indexOf(i),
     axis:pvDirection,side,xt:d.id.startsWith('sxt'),spread:side?pose.facing:pose.up,travel:nearDock?.010:undefined}}
   }
  }
  // Only the visible end changes. A direct lead follows the two recesses
  // of the physical jack, diagonal on Solarbank and horizontal on STREAM.
  return {...route,mc4:plug()}
 }
 function pending(){
  const index=g.activeCable,port=g.pendingPort||0
  return {current:line(index,port,{track:g.routeX,bends:g.routeBends}),auto:line(index,port)}
 }
 function lengths(record=g){
  const junctions=[]
  const dc=record.cables.map((port,i)=>{
   if(!port)return null
   const route=run(i,record)
   if(route.trunk&&!route.branch.slot)junctions.push({port,panels:record.cables.flatMap((v,k)=>v===port?[k]:[]),meters:route.trunk.meters})
   return route.meters
  })
  const net=run('ac',record).meters
  const pv=dc.reduce((s,n)=>s+(n||0),0)+junctions.reduce((s,j)=>s+j.meters,0)
  return {dc,pv,net,total:pv+net,complete:dc.every(n=>n!==null),count:dc.filter(n=>n!==null).length,
   ...(!legacyEntry?{entryVersion:2}:{}),...(junctions.length?{junctions}:{}),
   ...(groups||d.id==='sbmax'?{mppt:[...record.cables]}:{})}
 }
 function optimize(){
  const was=lengths(),ends=points.map((_,i)=>i).filter(terminal)
  if(groups&&!legacyEntry){
   const plan=saveWires(g)
   // Honour an explicit socket permutation and pinned paths. Otherwise
   // resolve the pairs from physical module positions exactly once.
   if(!was.complete)plan.cables=collectorMap(g.plan,points,groups).map(k=>k+1)
   if(line('ac',0).meters+.0001<was.net){plan.acTrack=null;plan.acBends=[]}
   const after=lengths(plan)
   if(!Number.isFinite(after.total))return null
   return {was,after,plan,saved:was.complete?Math.max(0,was.total-after.total):null,
    changes:plan.cables.filter((port,i)=>g.cables[i]!==port).length}
  }
  const ports=d.rig?.ports?.length??d.ports
  const keepDC=ends.map(i=>Array.from({length:ports},(_,j)=>{
   if(groups&&j!==groups[i])return false
   const cost=line(i,j+1).meters
   return j===g.cables[i]-1&&was.dc[i]<=cost+.0001
  }))
  const ids=groups||bestPorts(keepDC.map((row,k)=>row.map((keep,j)=>keep?was.dc[ends[k]]:line(ends[k],j+1).meters)),splitAt(d))
  if(!ids)return null
  const plan=saveWires(g)
  const savedAC=was.net<=line('ac',0).meters+.0001
  if(!savedAC){plan.acTrack=null;plan.acBends=[]}
  points.forEach((_,i)=>{
   const k=strings?strings[i]:i,j=ids[k]
   plan.cables[i]=j+1
   if(!keepDC[k][j]){plan.tracks[i]=null;plan.bends[i]=[]}
  })
  const after=lengths(plan)
  if(!Number.isFinite(after.total))return null
  const saved=was.complete&&Number.isFinite(was.total)?Math.max(0,was.total-after.total):null
  return {was,after,plan,saved,changes:plan.cables.filter((port,i)=>g.cables[i]!==port).length}
 }
 return {run,pending,lengths,optimize,terminal}
}
