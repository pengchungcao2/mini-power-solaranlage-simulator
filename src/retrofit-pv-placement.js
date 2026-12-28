// The game keeps a single electrical order, but rail neighbours and clamps
// belong to one physical surface. Keep both indices on the surveyed frame.
import * as T from 'three'
import {V,group,box,clean,pack,gravel} from './art.js'
import {mod} from './rules.js'
import {mounting} from './assembly.js'
import {panel} from './equipment.js'
import {installedPanel} from './lab-spatial.js'
import {retrofitSurface} from './retrofit-surfaces.js'

const rad=T.MathUtils.degToRad
export function pvFrame(plan,i,k,makeRack,extra={}){
 const slot=plan.layout[i],id=slot.site??plan.id,a=mod(k||slot.model)
 const face=retrofitSurface(plan,id),members=[]
 plan.layout.forEach((s,j)=>{if((s.site??plan.id)===id)members.push(j)})
 const local=members.indexOf(i),unit=installedPanel(face,slot,a)
 const center=V().copy(unit),yaw=rad(slot.yaw||0),rot=rad(face.tilt-90)
 const Q=new T.Quaternion().setFromEuler(new T.Euler(rot,yaw,0,'YXZ'))
 const normal=V(0,0,1).applyQuaternion(Q)
 const at=(x=0,y=0,z=0)=>V(x,y,z).applyQuaternion(Q).add(center)
 const frame={a,center,Q,at,normal,w:unit.w,h:unit.h,rot,yaw,face,local,members}
 if(makeRack){
  const {w,h,options,site}=mounting(face,local,a.id)
  const b=makeRack(site,w,h,face.tilt,a.th,{...options,...extra})
  b.rotation.y=yaw
  frame.b=b
  frame.place=center.clone().sub(V(0,b.userData.centerY,0))
 }
 return frame
}

// A secondary garden has no patio in the base roof or wall scene.
export function addGarden(parent,plan,cut){
 const p=retrofitSurface(plan,'garden'),base=1.75+p.depth*.5
 const patio=group(parent),cols=Math.ceil(p.width/.856),rows=Math.ceil(p.depth/.668)
 patio.name='Nachrüstung · Garten'
 for(let i=0;i<cols;i++)for(let j=0;j<rows;j++){
  const x=(i-(cols-1)/2)*.856,z=base+(j-(rows-1)/2)*.668
  const pieces=cut?.(x,z,.849,.658)
  if(!pieces)box(patio,x,.004,z,.849,.076,.658,gravel)
  else for(const t of pieces)box(patio,t.x,.004,t.z,t.w,.076,t.d,gravel)
 }
 pack(patio)
}

const active=0xffb348,proposed=0x5fffe3
function marker(root,j,frame,resources){
 const {a,w,h,face}=frame,holder=group(root)
 const sheet=panel(holder,a,face.id==='pitch')
 sheet.name='Vorschau · Modul '+(j+1)
 const ink=new T.MeshBasicMaterial({toneMapped:false,depthTest:false,depthWrite:false,transparent:true})
 const wash=ink.clone()
 const overlay=group(holder,0,0,a.th*.5+.012)
 const tint=box(overlay,0,0,0,w,h,.001,wash),edges=[]
 for(const sign of [-1,1]){
  edges.push(box(overlay,sign*(w/2-.014),0,.003,.028,h,.004,ink))
  edges.push(box(overlay,0,sign*(h/2-.014),.003,w,.028,.004,ink))
 }
 for(const m of [tint,...edges]){
  m.castShadow=m.receiveShadow=false
  m.renderOrder=m===tint?20:21
 }
 const tag=document.createElement('canvas')
 tag.width=tag.height=96
 const ctx=tag.getContext('2d')
 ctx.fillStyle='#153531';ctx.beginPath();ctx.arc(48,48,47,0,Math.PI*2);ctx.fill()
 ctx.fillStyle='#fff';ctx.beginPath();ctx.arc(48,48,42,0,Math.PI*2);ctx.fill()
 ctx.font='bold 62px Arial';ctx.textAlign='center';ctx.textBaseline='middle'
 ctx.fillStyle='#152e2c';ctx.fillText(String(j+1),48,51)
 const map=new T.CanvasTexture(tag);map.colorSpace=T.SRGBColorSpace
 const material=new T.SpriteMaterial({map,toneMapped:false,depthTest:false,depthWrite:false})
 const badge=new T.Sprite(material)
 badge.renderOrder=23;badge.position.z=.036;holder.add(badge)
 resources.push(ink,wash,map,material)
 return {update(f,on){
  holder.position.copy(f.center);holder.quaternion.copy(f.Q)
  holder.userData.selected=on
  ink.color.setHex(on?active:proposed);wash.color.copy(ink.color);material.color.copy(ink.color)
  wash.opacity=on?.33:.15
  ink.opacity=on?1:.86
  for(const [i,m] of edges.entries())m.scale[i%2?'y':'x']=on?.045:.026
 },size(eye,px){
  const diameter=holder.userData.selected?26:21
  badge.scale.setScalar(Math.min(Math.min(w,h)*.61,diameter*px*eye.distanceTo(holder.position)))
 }}
}

// Dragging in the plan changes only transforms. Never rebuild a house,
// regenerate all cables or mutate the live array for a pointer move.
export function pvPreview(parent,p,draft,cut){
 const root=group(parent),children=[],resources=[]
 const id=draft.site,marks=[],pitch=id==='pitch'
 root.name='Nachrüstung · Positionen'
 if(id==='garden'&&p.id!=='garden'&&!p.layout.some(x=>x.site==='garden'))addGarden(root,p,cut)
 for(let i=0;i<p.count;i++)if((p.layout[i].site??p.id)===id)children.push(pvFrame(p,i))
 const points=[]
 function add(f){
  for(const x of [-1,1])for(const y of [-1,1])points.push(f.at(x*f.w*.5,y*f.h*.5))
 }
 function update(draft,selected,viewport,camera,height){
  const plan={...p,layout:[...p.layout,...draft.slots],count:p.count+draft.slots.length}
  points.length=0
  children.forEach(add)
  for(const [j] of draft.slots.entries()){
   const f=pvFrame(plan,p.count+j)
   marks[j]??=marker(root,j,f,resources)
   marks[j].update(f,j===selected)
   add(f)
  }
  const [x0,y0,x1,y1]=viewport
  const area=new T.Box3().setFromPoints(points),target=area.getCenter(V())
  // At handover frame just this mounting surface, including its original
  // modules. A lower oblique view leaves the stands and house in context.
  const rise=pitch?1.08:['garden','flat','park'].includes(id)?(draft.completed?1.19:2.16):.24
  const yaw=draft.completed?.16:.07
  const back=V(yaw,rise,1).normalize(),right=V(1,0,-yaw).normalize(),up=back.clone().cross(right)
  const half=Math.tan(rad(camera.fov*.5))
  const tx=Math.max(.08,x1-x0)*camera.aspect*half,ty=Math.max(.08,y1-y0)*half
  let distance=2.3
  for(const pt of points){
   const v=pt.sub(target)
   distance=Math.max(distance,v.dot(back)+Math.max((Math.abs(v.dot(right))+.15)/tx,(Math.abs(v.dot(up))+.15)/ty))
  }
  const eye=target.clone().addScaledVector(back,distance*(draft.completed?1.12:1.065))
  for(const mark of marks)mark.size(eye,2*half/Math.max(1,height))
  return {eye,target,frontZ:area.min.z,shiftX:(x0+x1-1)/2,shiftY:(1-y0-y1)/2}
 }
 return {update,dispose(){
  root.removeFromParent();clean(root)
  for(const r of resources)r.dispose()
 }}
}
