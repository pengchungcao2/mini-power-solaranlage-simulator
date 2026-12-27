// A separate AC appliance does not replace the PV converter. Its station
// has its own outlet and lead. The installed PV/DC runs remain unchanged.
import {Box3,Mesh,TubeGeometry} from 'three'
import {V,group,box,rod,soft,pack,paint,clean,iron,alu,dark} from './art.js'
import {workshop} from './lab-hardware-geometry.js'
import {batteryModel} from './lab-hardware-models.js'
import {cordCurve} from './retrofit-hardware.js'
import {floor,independentAC} from './retrofit-ac-layout.js'
export {independentAC,acLocation} from './retrofit-ac-layout.js'

const cache=new Map()
export function acCabinet(id){
 if(!independentAC(id))throw Error('Unknown AC storage '+id)
 if(!cache.has(id)){
  const s=workshop('AC'),packs=id==='sf2400ac'?['ab3000x']:[]
  batteryModel(s,{key:id,packs,spec:{id}})
  const unit=s.finish({id,packs})
  const {size,ports}=unit.userData
  unit.name='AC-Speicher · '+id
  unit.userData.size={width:size.x,height:size.y,depth:size.z}
  unit.userData.ac=ports.ac
  cache.set(id,unit)
 }
 return cache.get(id).clone()
}

export function acStand(stand,unit,{w,d}){
 const left=-w/2-.186,back=-d/2-.064
 soft(stand,-.09,.033,0,w+.341,.066,d+.217,0x939c9e)
 box(stand,-.09,.068,0,w+.323,.008,d+.20,0x555f63)
 box(stand,left,.226,back,.072,.317,.061,iron)
 box(stand,left,.094,back,.136,.047,.125,alu)
 soft(stand,left,.399,back,.139,.191,.102,0xd3dbda)
 soft(stand,left,.449,back+.052,.112,.045,.009,0x33474f)
 const grid=V(left,.372,back+.062)
 rod(stand,V(left,grid.y,back+.042),grid,.039,dark)
 rod(stand,V(left,grid.y,grid.z+.001),V(left,grid.y,grid.z+.003),.028,iron)
 const start=V(...unit.userData.ports.ac);start.y+=floor
 const rear=unit.userData.id==='streamac5000'
 const runX=-w/2-.078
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
 const bounds=new Box3(V(x+left-.114,y-floor,z+back-.086),V(x+w/2+.048,y+Math.max(.464,h)+.057,z+d/2+.146))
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
  return fit(frame,o.phase==='connect'?-23:-15,.39)
 }}
}

