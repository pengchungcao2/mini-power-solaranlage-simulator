// A separate AC appliance does not replace the PV converter. Its station
// has its own outlet and lead. The installed PV/DC runs remain unchanged.
import {Box3,Mesh,TubeGeometry} from 'three'
import {V,group,box,rod,soft,pack,paint,clean,iron,alu,dark} from './art.js'
import {workshop} from './lab-hardware-geometry.js'
import {batteryModel} from './lab-hardware-models.js'
import {cordCurve} from './retrofit-hardware.js'
import {floor,independentAC,acMaxMount,acSlab} from './retrofit-ac-layout.js'
import {maxRestraint} from './max-restraint.js'
import {maxPitch} from './solarbank-max.js'
import {acStorage} from './ac-retrofit.js'
import {serviceMeter} from './meter-model.js'
import {openings} from './surfaces.js'
import {width as roomWidth,depth as roomDepth} from './room-plan.js'
export {independentAC,acLocation,acPaving} from './retrofit-ac-layout.js'

// AE1X0 (both variants) is IP20, indoors only. Show the commissioned
// house meter in its own open cabinet in the occupied floor cutaway.
// The AC post and the player's cable endpoint are separate equipment.
// https://support.ankersolix.com/s/articlemanual?pn=AE1X0
export function indoorMeterCabinet(parent,g,origin,wx){
 if(!g.checked||g.operation?.level||g.plan.id==='park')return null
 const plan=g.plan,home=plan.houseDesign
 const width=(home?.width??roomWidth)/100,depth=(home?.depth??roomDepth)/100
 const y=origin.y+1.48
 // The rear facade's local X is reversed in the interior.
 const windows=home?openings(plan,wx).back.filter(q=>Math.abs(q.y-y)<q.h/2+.18):[]
 let x=-width/2+.34
 while(x<width/2-.19&&windows.some(q=>Math.abs(q.x+x)<q.w/2+.19))x+=.1
 if(x>=width/2-.19)return null
 const cabinet=group(parent,origin.x+x,y,origin.z-depth/2)
 cabinet.name='Hausanschluss · Zählerschrank'
 const panel=group(cabinet,.038,0,.019)
 const rail=box(panel,-.038,0,.0029,.28,.0346,.0058,alu)
 serviceMeter(panel,rail)(g)
 if(!panel.visible){cabinet.removeFromParent();return null}
 const frame=group(cabinet),trim=0xe6eae9
 soft(frame,0,0,.009,.334,.328,.018,trim)
 box(frame,0,0,.0185,.307,.297,.001,0xabb7bb)
 for(const sign of [-1,1]){
  box(frame,sign*.159,0,.066,.016,.328,.108,trim)
  box(frame,0,sign*.156,.066,.302,.016,.108,trim)
  box(frame,0,sign*.111,.049,.297,.048,.045,0xd1dad9)
  box(frame,0,sign*.111,.072,.256,.013,.002,0xf5f6f0)
  box(frame,-.163,sign*.113,.122,.009,.037,.008,iron)
 }
 box(frame,.159,0,.125,.01,.054,.012,dark)
 if(rail.visible)for(const x of [-.12,-.101,-.082]){
  box(frame,x,0,.046,.018,.088,.045,trim)
  box(frame,x,0,.075,.0175,.045,.013,0xf6f7f3)
  box(frame,x,.005,.085,.014,.013,.012,0x33474f)
 }
 pack(frame)
 return cabinet
}

const cache=new Map()
export function acCabinet(id,count=0){
 if(!independentAC(id)||!acStorage(id,count))throw Error('Unknown AC storage '+id)
 const key=id+'/'+count
 if(!cache.has(key)){
  const s=workshop('AC'),packs=id==='sf2400ac'?['ab3000x']:Array(count).fill('bp7000')
  batteryModel(s,{key:id,packs,spec:{id}})
  const unit=s.finish({id,packs,...(count?{packCount:count,packPitch:maxPitch}:{})},id==='sbmaxac')
  const {size,ports}=unit.userData
  unit.name='AC-Speicher · '+id
  unit.userData.size={width:size.x,height:size.y,depth:size.z}
  unit.userData.ac=ports.ac
  cache.set(key,unit)
 }
 return cache.get(key).clone()
}

export function acStand(stand,unit,{w,d}){
 // Mount the outlet on the same side as the cabinet socket so even
 // the tallest stack keeps its whole cord clear of the battery cases.
 const side=unit.userData.id==='sbmaxac'?1:-1
 const left=side*(w/2+.186),back=-d/2-.064
 const base=acSlab(unit.userData.id,w,d)
 soft(stand,base.x,.033,0,base.w,.066,base.d,0x939c9e)
 box(stand,base.x,.068,0,w+.323,.008,d+.20,0x555f63)
 if(unit.userData.id==='sbmaxac'){
  // The comparison may change its stack without changing the saved bay.
  const packs=unit.userData.units?.bp7000??unit.userData.packCount??0
  if(packs)maxRestraint(group(stand,0,floor,0),acMaxMount(packs))
 }
 box(stand,left,.226,back,.072,.317,.061,iron)
 box(stand,left,.094,back,.136,.047,.125,alu)
 soft(stand,left,.399,back,.139,.191,.102,0xd3dbda)
 soft(stand,left,.449,back+.052,.112,.045,.009,0x33474f)
 const grid=V(left,.372,back+.062)
 rod(stand,V(left,grid.y,back+.042),grid,.039,dark)
 rod(stand,V(left,grid.y,grid.z+.001),V(left,grid.y,grid.z+.003),.028,iron)
 const start=V(...unit.userData.ports.ac);start.y+=floor
 const rear=unit.userData.id==='streamac5000'
 const runX=side*(w/2+.078)
 const lead=rear?[start,V(start.x,start.y,back),V(runX,start.y,back)]:[start,V(runX,start.y,start.z)]
 lead.push(V(runX,.168,lead.at(-1).z),V(runX,.14,.12),V(left,.176,.153),V(left,grid.y,grid.z+.069),grid)
 return {left,back,lead}
}
export function acStation(parent,unit,location){
 const {w,h,d,x,y,z}=location
 const work=group(parent,x,y-floor,z),stand=group(work)
 work.name='AC · Speicherplatz'
 const {left,back,lead}=acStand(stand,unit,location)
 pack(stand)
 const path=cordCurve(lead),tube=new TubeGeometry(path,72,.006,8,false)
 tube.userData.transient=true
 const cable=new Mesh(tube,paint(0x18272e))
 cable.name='AC · Speicherleitung'
 cable.castShadow=true;work.add(cable)
 const plug=group(work)
 rod(plug,V(0,0,-.061),V(0,0,0),.019,dark)
 rod(plug,V(0,0,-.026),V(0,0,-.016),.021,0x2caa95)
 const forward=V(0,0,1)
 const bounds=new Box3(V(x+Math.min(left-.114,-w/2-.048),y-floor,z+back-.086),
  V(x+Math.max(left+.114,w/2+.048),y+Math.max(.464,h)+.057,z+d/2+.146))
 function show(install=1,connected=1){
  if(unit.parent!==work)work.add(unit)
  unit.visible=true
  unit.position.set(0,floor,(1-install)*.084)
  plug.visible=cable.visible=connected>0
  if(!connected)return
  tube.setDrawRange(0,48*Math.round(72*connected))
  path.getPointAt(connected,plug.position)
  plug.quaternion.setFromUnitVectors(forward,path.getTangentAt(connected))
 }
 function dispose(){work.removeFromParent();clean(work)}
 return {work,bounds,show,dispose}
}
export function acInstallation(parent,unit,site,incoming,fit){
 const bay=acStation(parent,unit,site.acPosition)
 return {work:bay.work,pose(o,t){
  const at=o.phase==='place'?t:o.phase==='isolate'?0:1
  const charge=o.phase==='connect'?t:o.phase==='test'?1:0
  const ease=a=>a*a*(3-2*a)
  bay.show(ease(at),ease(charge))
  incoming.set(o.phase==='test'?ease(t):0)
  site.cutAC(true)
  const frame=bay.bounds.clone()
  frame.max.z+=(1-at)*.084
  const side=unit.userData.id==='sbmaxac'?1:-1
  return fit(frame,side*(o.phase==='connect'?23:15),.39)
 }}
}

