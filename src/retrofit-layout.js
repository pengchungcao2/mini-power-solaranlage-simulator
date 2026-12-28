// Spatial handoff and Web rendering must agree after a saved upgrade.
import {Vector3} from 'three'
import {housing,fixedAnchor,normalizeDevice,machinePose,defaultAnchor,equipmentFootprint,indoors,legacyFloorAnchor,surfaces} from './surfaces.js'
import {findPlacement,placementIssue} from './parcel.js'
import {footprint} from './layout.js'
import {device} from './rules.js'
import {retrofitTowers,retrofitParallel,retrofitInputs,initialTowerCount,bankGroups} from './retrofit-towers.js'
import {retrofitHub,packSpec} from './retrofit-parts.js'
import {maxMount,maxMountIssue} from './max-stand.js'

const vec=(...a)=>new Vector3(...a)
// Operation owns a separate, editable furniture list. The original plan
// remains the basis of the customer's initial paid installation.
export function liveLayout(g){
 const {plan:p,operation:s}=g
 return p.houseDesign&&Array.isArray(s?.home)&&s.home!==p.houseDesign.home?
  {...p,houseDesign:{...p.houseDesign,home:s.home}}:p
}
export const oldRoofSurvey=Symbol('oldRoofSurvey')
export function towerSpec(dev,packCount=0,packId){
 const d=typeof dev==='string'?device(dev):dev
 const body=housing(d),pack=packCount?packSpec(d,packId):null
 const feet=body.battery&&!body.rearPorts&&!body.sidePorts?.006:0
 const lift=(pack?.height||0)*packCount
 const size={width:Math.max(body.width,pack?.width||0),height:lift+body.height+feet,
  depth:Math.max(body.depth,pack?.depth||0)}
 const center=vec(0,lift+body.height/2+feet,(size.depth-body.depth)/2)
 const ac=body.ac.clone().add(center)
 const pv=Array.from({length:d.ports},(_,i)=>body.port(i).add(center))
 return {d,pack,packCount,size,center,ac,pv,feet,parallel:body.parallel?.clone().add(center),
  sidePorts:body.sidePorts,rearPorts:body.rearPorts}
}
// One row on both the service bench and the permanent support. Leave
// room for the hoist clamps, strain reliefs and two separate cable runs.
export function towerRow(sizes,box){
 let cursor=0,hubX
 const x=sizes.map(({width},i)=>{
  if(i===1&&box){
   hubX=cursor+.129+box.width/2
   cursor+=.258+box.width
  }else if(i)cursor+=box?.181:.079
  const centre=cursor+width/2
  cursor+=width
  return centre
 })
 return {width:cursor,x:x.map(c=>c-cursor/2),hubX:box?hubX-cursor/2:0}
}
// Keep placement checks, the support frame, the PV terminals and the camera
// on one envelope. Pending orders never alter the installed rig.
export function installedDevice(g,d=device(g.dev)){
 if(!d)return d
 const draft=g.swapLocation?.order
 if(g.phase==='deviceXY'&&draft?.extraPacks&&draft.dev===d.id)
  g={...g,retrofit:{history:[...g.retrofit?.history??[],draft]}}
 if(d.micros){
  const {ac,units,port}=housing(d)
  const towers=d.micros.map((id,i)=>Object.assign(towerSpec({...device(id),innerTail:units[i].innerTail}),units[i]))
  const [first,second]=towers,ports=Array.from({length:d.ports},(_,i)=>port(i))
  const hosts=(g.cables||[]).map(id=>id>second.offset?1:0)
  const localPorts=(g.cables||[]).map((id,i)=>id?id-towers[hosts[i]].offset:null)
  return {...d,rig:{microPair:true,bundled:true,first,second,towers,hub:null,ac,ports,hosts,localPorts}}
 }
 const bundled=initialTowerCount(g)>1
 if(!bundled&&!g.retrofit?.history?.length)return d
 const parallel=retrofitParallel(g),heads=retrofitTowers(g)
 if(!heads[0]?.packs&&!parallel)return d
 const towers=heads.map(({dev,packs,pack})=>towerSpec(dev,packs,pack))
 const [first,second,third]=towers
 const hub=parallel&&parallel.hub!=='cable'?retrofitHub(parallel.hub):null
 const box=hub?.userData.size
 const sizes=towers.map(t=>t.size)
 const {width,x,hubX}=towerRow(sizes,box)
 const height=Math.max(...sizes.map(s=>s.height),box?.height||0)-first.feet
 const depth=Math.max(...sizes.map(s=>s.depth),box?.depth||0)
 const pos=(size,x)=>vec(x,-height/2-first.feet,(depth-size.depth)/2)
 towers.forEach((unit,i)=>{unit.at=pos(unit.size,x[i]);unit.offset=4*i})
 if(hub)hub.position.copy(pos(box,hubX))
 const ac=hub?vec(...hub.userData.ac).add(hub.position):first.ac.clone().add(first.at)
 // One lead per series string, even when the customer picked sockets
 // out of order. A battery only lifts the head, it cannot add PV inputs.
 if(d.strings){
  const ports=first.pv.map(jack=>jack.clone().add(first.at))
  const localPorts=(g.cables||[]).slice()
  return {...d,size:[width,height,depth],rig:{first,towers,hub,ac,ports,hosts:localPorts.map(()=>0),localPorts,bundled}}
 }
 const inputs=retrofitInputs(g.cables||[],towers.length,bundled,bankGroups(g))
 const hosts=inputs.map(r=>r.tower),localPorts=inputs.map(r=>r.port)
 const ports=Array.from({length:4*towers.length},(_,i)=>{
  const input=bundled?{tower:Math.floor(i/4),port:1+i%4}:inputs.find(r=>r.cable===i+1)
  const unit=towers[input?.tower??i%towers.length]
  return unit.pv[input?.port?input.port-1:i%4].clone().add(unit.at)
 })
 return {...d,size:[width,height,depth],rig:{first,second,third,towers,hub,ac,ports,hosts,localPorts,bundled}}
}
export function terminalPose(m,d){
 if(!d.rig)return m
 const {ac,ports}=d.rig
 return {...m,rig:d.rig,ac:m.local(ac.clone()),port:i=>m.local(ports[i].clone())}
}
function freeAnchor(g,frames,d,requireFit=false){
 const p=g.plan
 if(!requireFit&&g.liveScenery?.anchor&&g.phase==='scenery')return g.liveScenery.anchor
 const history=g.retrofit?.history
 const latest=history?.findLast(o=>['pack','swap','parallel'].includes(o.kind))
 // Never let a later change to the plot snap a commissioned bank back
 // to an older wall. The player's original location remains in g.custom.
 if(latest?.installedAt&&frames[latest.installedAt.face])return {...latest.installedAt}
 if(latest?.kind==='swap'&&latest.tileSeat&&latest.anchor&&frames[latest.anchor.face])return {...latest.anchor}
 const prior=history?.findLast(o=>o.installedAt&&(o.kind==='pack'||o.kind==='parallel'))?.installedAt
 const old=!prior&&g.loc===3&&g.custom?.level==null&&frames[g.custom?.face]
 if(old&&indoors(old.id)&&(g.receipt||g.result?.ok)&&!requireFit)return legacyFloorAnchor(p,old,g.custom,d)
 const initial=prior||g.loc===3?normalizeDevice(p,frames,prior||g.custom,d):fixedAnchor(p,frames,[0,1,2].includes(g.loc)?g.loc:0,d)
 if(!latest)return initial
 const face=frames[initial.face]
 // The original wall or balcony may now be narrower than the bank. Search
 // that surface first. Keep the saved anchor unchanged for later editing.
 function fit(f,c){
  const pad=equipmentFootprint(f,d,c.yaw)
  if(2*pad.u>f.width||2*pad.v>f.height)return null
  const proposed=findPlacement(p,f,d,c,footprint,frames)
  return placementIssue(p,proposed,d,footprint,frames)?null:proposed
 }
 const placed=fit(face,initial)
 // Avoid hanging a stack over a doorway simply because there is a gap
 // between the upstairs windows. Keep deliberate high custom mounts.
 if(placed&&(g.loc===3||placed.face!=='wall'||placed.y-initial.y<.85))return placed
 const near=[frames.balcony,frames.ground,frames.yardRight,frames.yardLeft,frames.yardBack]
 for(const f of near){
  if(!f||face===f)continue
  const c=defaultAnchor(p,f,d)
  if(f===frames.ground&&initial.face==='wall')c.x=initial.x
  const candidate=fit(f,c)
  if(candidate)return candidate
 }
 return placed||(requireFit?null:initial)
}
// Price the complete, post-commissioning assembly. A parallel head may
// widen the rack while a pack on an existing head may raise the entire row.
export function expansionSite(g,order){
 const next={...g,retrofit:{history:[...g.retrofit?.history??[],order]}}
 return freeAnchor(next,surfaces(g.plan),installedDevice(next),true)
}
export function installedPose(g,frames,d=installedDevice(g)){
 const anchor=freeAnchor(g,frames,d)
 const pose=terminalPose(machinePose(frames[anchor.face],anchor,d,g[oldRoofSurvey]),d)
 return {anchor,pose}
}

// Inspect the paid site, including the original if this is a legacy
// installation. A proposed pack order already has a surveyed installedAt.
export function maxSiteMount(g,order){
 if(g.dev!=='sbmax')return null
 const view=order?{...g,retrofit:{history:[...g.retrofit?.history??[],order]}}:g
 return maxMount(installedPose(view,surfaces(g.plan)).pose)
}
export function maxSiteWarning(g){
 if(g.dev!=='sbmax'||!g.plan)return ''
 const pending=g.retrofit?.order?.kind==='pack'?g.retrofit.order:null
 const latest=pending??g.retrofit?.history?.findLast(o=>o.kind==='pack')
 if(latest?.siteVersion>=2||!latest&&g.loc!==3)return ''
 return maxMountIssue(maxSiteMount(g,pending))
}
