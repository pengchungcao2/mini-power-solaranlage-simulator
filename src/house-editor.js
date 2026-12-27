import {houseType,houseRange,houseSizeRange,houseRoof,setHouseSize} from './house-types.js'
import {MOUNTS} from './mounts.js'
import {shellMetrics} from './surfaces.js'
import {houseDesignIssue,ensureHouseDesign} from './house-design.js'
import {firstConflict,refreshObjects} from './parcel.js'
import {position,regular} from './layout.js'

const metres=new Intl.NumberFormat('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})
const m=v=>metres.format(v)
const shapeKeys=['houseWidth','houseDepth','houseHeight','houseRoof','housePitch']
export function copyShape(p,previous){
 if(p.houseType!==previous.houseType)return
 if(previous.houseDesign)p.houseDesign=structuredClone(previous.houseDesign)
 for(const key of shapeKeys)if(previous[key]!=null)p[key]=previous[key]
 if(p.id==='pitch'&&Number.isFinite(p.housePitch)){
  const diff=a=>Math.abs(a-p.housePitch)
  p.tilt=MOUNTS.pitch.angles.reduce((a,b)=>diff(b)<diff(a)?b:a)
 }
}
export function resetShape(p){
 for(const key of shapeKeys)delete p[key]
 p.houseHeight=houseRange(p).value
 if(p.id==='pitch')p.tilt=MOUNTS.pitch.angle
}
export function updateShape(p,key,value){
 if(key==='houseWidth'||key==='houseDepth')setHouseSize(p,key==='houseWidth'?'width':'depth',value)
 else if(key==='houseHeight')p.houseHeight=houseRange({...p,houseHeight:value}).value
 else if(key==='houseRoof'&&houseRoof(p).editable&&['pitch','flat'].includes(value))p.houseRoof=value
 else if(key==='housePitch'&&houseRoof(p).editable&&Number.isInteger(value)&&value>=15&&value<=45)p.housePitch=value
 else if(key==='tilt'&&p.id==='pitch'&&MOUNTS.pitch.angles.includes(value))p.tilt=p.housePitch=value
}
// A resize can move several walls, appliances, roof fixtures and saved cable
// bends at once. Keep the original values together. The stack is deliberately
// local to this planning session and is never part of a paid game or save.
const shapeHistory=new WeakMap()
const affected=[...shapeKeys,'azimuth','tilt','width','depth','houseDesign','scenery','design','layout']
const snapshot=p=>Object.fromEntries(affected.filter(k=>Object.hasOwn(p,k)).map(k=>[k,p[k]]))
const signature=p=>JSON.stringify([p.id,p.houseType,p.count,p.model,snapshot(p)])
function previous(p){
 const log=shapeHistory.get(p)
 // Editing the interior, site objects or module plan separately supersedes
 // this undo stack. Never replace those newer edits with an older snapshot.
 if(log&&log.signature===signature(p))return log
 shapeHistory.delete(p)
}
export const canUndoShape=p=>!!previous(p)?.steps.length
export function undoShape(p){
 const log=previous(p),before=log?.steps.pop()
 if(!before)return false
 for(const key of affected){
  if(Object.hasOwn(before,key))p[key]=before[key]
  else delete p[key]
 }
 if(p.houseDesign)ensureHouseDesign(p)
 log.signature=signature(p)
 log.gesture=undefined
 return true
}
export function changeShape(p,key,value,manual=false,gesture){
 if(key==='azimuth'&&p.azimuth===value)return ''
 const log=previous(p)??{steps:[]}
 const action=gesture!=null&&log.gesture===gesture
 const before=action?null:structuredClone(snapshot(p))
 if(key==='azimuth')p.azimuth=value
 else{
  const next={...p,...structuredClone(snapshot(p))}
  if(key==='reset')resetShape(next)
  else if(key==='width'||key==='depth'||key==='tilt'&&p.id!=='pitch')next[key]=value
  else updateShape(next,key,value)
  if(next.houseDesign){
   ensureHouseDesign(next)
   if(houseDesignIssue(next))return 'Zu wenig Platz für den Grundriss. Wände oder Möbel zuerst in „Haus gestalten“ anpassen.'
  }
  refreshObjects(next,houseRoof(p).roof==='pitch')
  if(next.scenery?.some((q,i)=>q.kind==='zone'&&(q.w<p.scenery[i].w||q.d<p.scenery[i].d)))
   return 'Die Sperrfläche passt nicht mehr. Zuerst ihre Maße anpassen.'
  const conflict=firstConflict(next)
  if(conflict&&!firstConflict(p))return conflict.text
  if(!manual)next.layout=regular(next)
  else if(key==='width'||key==='depth'||key==='tilt')next.layout?.forEach((m,i)=>position(next,i,m.u,m.v,false))
  if(signature(p)===signature(next))return ''
  for(const name of affected)if(!Object.hasOwn(next,name))delete p[name]
  Object.assign(p,snapshot(next))
 }
 if(before)log.steps.push(before)
 if(log.steps.length>20)log.steps.shift()
 log.gesture=gesture
 log.signature=signature(p)
 shapeHistory.set(p,log)
 return ''
}
// The roof or wall can temporarily require a larger envelope. Keep the entered
// dimensions so reducing the mounting area restores the measured house.
export function shapeNotice(p){
 const ranges=houseSizeRange(p),h=houseRange(p)
 const changed=[['Breite',p.houseWidth,ranges.width],['Tiefe',p.houseDepth,ranges.depth],['Traufhöhe',p.houseHeight,h]]
  .filter(([,request,r])=>Number.isFinite(request)&&request!==r.value)
  .map(([name,request,r])=>name+' '+m(request)+' → '+m(r.value)+' m')
 if(p.id==='pitch'&&Number.isFinite(p.housePitch)&&p.tilt!==p.housePitch)changed.push('Dachneigung '+p.housePitch+'° → '+p.tilt+'°')
 if(!changed.length)return ''
 return '<p class="shapeNotice" role="status">Für die Montagefläche angepasst · '+changed.join(' · ')+'</p>'
}

// Project the same outside walls, eaves and ridge as the full 3D scene.
function drawing(p){
 const {bw:w,extent:d,dh:h,peak,flat,floors}=shellMetrics(p)
 const point=(x,z,y)=>[x*.85+z*.55,x*.28-z*.42-y]
 const front=point(0,0,0),right=point(w,0,0),back=point(w,d,0)
 const a=point(0,0,h),b=point(w,0,h),c=point(w,d,h)
 const ridge=point(0,d/2,peak),end=point(w,d/2,peak)
 const roof=flat?[a,b,c,point(0,d,h)]:[a,b,end,ridge]
 const side=flat?[right,back,c,b]:[right,back,c,end,b]
 const top=Math.min(...[...roof,...side].map(q=>q[1]))
 const poly=(points,color)=>'<polygon points="'+points.join(' ')+'" fill="'+color+'"/>'
 const line=points=>'<polyline points="'+points.join(' ')+'"/>'
 let levels=''
 for(let i=1;i<floors;i++){
  const y=h*i/floors
  levels+=line([point(0,0,y),point(w,0,y),point(w,d,y)])
 }
 const measure=(key,u,v,x,y)=>{
  const move=(q,t)=>[q[0]+x*t,q[1]+y*t]
  return '<g class="dim-'+key+'">'+line([move(u,.6),move(u,1.4)])+line([move(u,1),move(v,1)])+line([move(v,.6),move(v,1.4)])+'</g>'
 }
 return '<svg viewBox="-1.7 '+(top-.6)+' '+(back[0]+3)+' '+(right[1]-top+2.6)+'" fill="none" stroke="#d6e8ed" stroke-linejoin="round" aria-hidden="true">'+
  poly([front,right,b,a],'#305064')+poly(side,'#1c3443')+poly(roof,'#28685d')+
  '<g stroke-dasharray=".32 .22" opacity=".75">'+levels+'</g>'+
  measure('houseWidth',front,right,-.24,1)+measure('houseDepth',right,back,.56,.95)+measure('houseHeight',front,a,-.95,0)+'</svg>'
}
const rangeFor=p=>{
 const size=houseSizeRange(p)
 return {houseWidth:size.width,houseDepth:size.depth,houseHeight:houseRange(p)}
}
function field(key,title,r){
 return '<label>'+title+'<input type="number" inputmode="decimal" data-param="'+key+'" min="'+r.min+'" max="'+r.max+'" step="'+r.step+'" value="'+r.value+'" required><span>m</span></label>'
}
function roofFields(p){
 const {roof,pitch,editable}=houseRoof(p)
 const picker=editable?'<select data-param="houseRoof"><option value="pitch"'+(roof==='pitch'?' selected':'')+'>Satteldach</option><option value="flat"'+(roof==='flat'?' selected':'')+'>Flachdach</option></select>':
  '<span>'+(roof==='flat'?'Flachdach':'Satteldach')+'</span>'
 const angle=p.id==='pitch'?'<select data-param="tilt">'+MOUNTS.pitch.angles.map(a=>'<option value="'+a+'"'+(pitch===a?' selected':'')+'>'+a+'°</option>').join('')+'</select>':
  '<input type="number" inputmode="numeric" data-param="housePitch" min="15" max="45" step="1" value="'+houseRoof({...p,houseRoof:'pitch'}).pitch+'" required>'
 return '<div class="form houseRoof"><label>Dachform'+picker+'</label>'+
  (editable||p.id==='pitch'?'<label data-roof-angle'+(roof==='flat'?' hidden':'')+'>Dachneigung'+(editable?' · °':'')+angle+'</label>':'')+'</div>'
}
const area=p=>{const {bw,extent}=shellMetrics(p);return m(bw*extent)+' m²'}
const summary=p=>{const {width,depth}=houseSizeRange(p);return m(width.value)+' × '+m(depth.value)+' m'}
export function houseEditor(p,open){
 const r=rangeFor(p),levels=houseType(p).floors
 return '<details class="houseEditor"'+(open?' open':'')+'><summary>Hausmaße &amp; Dach<output>'+summary(p)+'</output></summary>'+
  '<div class="houseBody"><div class="houseDrawing"><div>'+drawing(p)+'</div><output aria-label="Grundfläche">'+area(p)+'</output></div>'+
  '<div class="houseMeasures">'+field('houseWidth','Breite',r.houseWidth)+field('houseDepth','Tiefe',r.houseDepth)+field('houseHeight','Traufhöhe',r.houseHeight)+'</div></div>'+
  '<div class="houseFoot">'+roofFields(p)+'<div>'+levels+(levels===1?' Geschoss':' Geschosse')+
  '<button class="bt bare" type="button" data-do="undoShape" title="Letzte Änderung an Haus oder Ausrichtung rückgängig machen"'+(canUndoShape(p)?'':' disabled')+'>↶ Rückgängig</button>'+
  '<button class="bt bare" type="button" data-do="resetShape" title="Hausmaße und Dach zurücksetzen">Zurücksetzen</button></div></div>'+
  '<div class="houseLimits">'+shapeNotice(p)+'</div></details>'
}
export function syncShape(editor,p,preview=false){
 editor.querySelector('.houseDrawing div').innerHTML=drawing(p)
 editor.querySelector('.houseDrawing output').textContent=area(p)
 editor.querySelector('summary output').textContent=summary(p)
 if(preview)return
 for(const [key,r] of Object.entries(rangeFor(p))){
  const node=editor.querySelector('[data-param="'+key+'"]')
  node.min=r.min;node.max=r.max;node.defaultValue=node.value=r.value
 }
 const panel=editor.querySelector('[data-roof-angle]')
 if(panel)panel.hidden=houseRoof(p).roof==='flat'
 const undo=editor.querySelector('[data-do="undoShape"]')
 if(undo)undo.disabled=!canUndoShape(p)
 for(const select of editor.querySelectorAll('.houseRoof select')){
  select.value=select.dataset.param==='houseRoof'?houseRoof(p).roof:p.tilt
 }
 const angle=panel?.querySelector('input')
 if(angle)angle.defaultValue=angle.value=houseRoof({...p,houseRoof:'pitch'}).pitch
 editor.querySelector('.houseLimits').innerHTML=shapeNotice(p)
}
