import {eventControl} from './event-target.js'
import {settingsButton} from './settings-session.js'
import {outletId,outletOf,positionOutlet,outletSymbol,pointLabel} from './ac-outlet.js'
import {acPreview,acTrace} from './ac-preview.js'
import './house-studio.css'
import {ensureHouseDesign,houseDesignIssue,editHouse,resetHouseDesign,turnInPlan,GRID} from './house-design.js'
import {houseType} from './house-types.js'
import {wallLength,inRoom,placementIssue} from './room-plan.js'
import {measurements,changeLength,changeDistance} from './house-measures.js'
import {escapeText as esc,floorPlan,ghost,positionRoomNames} from './house-drawing.js'
import {localizeFragment} from './languages.js'
import {inspector,itemChoices} from './house-inspector.js'

const snap=n=>Math.round(n/GRID)*GRID
const clamp=(v,a,b)=>Math.max(a,Math.min(v,b))
const isHorizontal=w=>w.z1===w.z2
const tabs=[['plan','Grundriss','Map'],['items','Einrichten','House'],['inside','Innen','PanelTop'],['outside','Außen','Sun']]
const cues={
 outlet:'AC-Punkt antippen oder ziehen. In Wandnähe rastet er ein.',
 outletSelected:'AC-Anschluss ziehen oder für eine neue Position auf den Plan tippen.',
 wall:'Start und Ende antippen oder eine Wand ziehen.',
 door:'Auf eine Innenwand tippen, um eine Tür einzusetzen.',
 pan:'Den Plan ziehen, um den Ausschnitt zu verschieben.',
 item:'Ziehen oder Abstand antippen · 5-cm-Raster',
 doorSelected:'Die Tür entlang der Wand ziehen oder das Maß eingeben.',
 wallSelected:'Länge antippen oder die Endpunkte ziehen.',
 plan:'Wand oder Möbel antippen · 5-cm-Raster',
 items:'Möbel und Geräte antippen und im Plan verschieben.',
 outside:'Fassade, Fenster und Dach am Haus prüfen.',
 inside:'Wand und Boden für das ganze Haus auswählen.'
}
function selectedAt(state,id=state.selected){
 if(!id)return null
 const {p,level}=state, d=p.houseDesign
 if(id===outletId&&outletOf(d).level===level)return {kind:'outlet',object:outletOf(d)}
 const item=d.home.find(a=>a.level===level&&a.id===id)
 if(item)return {kind:'item',object:item}
 for(const wall of d.levels[level].walls){
  if(wall.id===id)return {kind:'wall',object:wall}
  const door=wall.doors.find(a=>a.id===id)
  if(door)return {kind:'door',object:door,wall}
 }
 return null
}
function nearestWall(walls,pt,tolerance){
 let choice=null,shortest=tolerance
 for(const w of walls){
  const u=clamp(pt.x,Math.min(w.x1,w.x2),Math.max(w.x1,w.x2))
  const v=clamp(pt.z,Math.min(w.z1,w.z2),Math.max(w.z1,w.z2))
  const dist=Math.hypot(u-pt.x,v-pt.z)
  if(dist<shortest){choice=w;shortest=dist}
 }
 return choice
}
function doorAt(w,point){
 const offset=isHorizontal(w)?(point.x-w.x1)*Math.sign(w.x2-w.x1):(point.z-w.z1)*Math.sign(w.z2-w.z1)
 return {kind:'door',wall:w.id,offset:clamp(snap(offset),55,wallLength(w)-55),width:90}
}
function move({kind,object:a,wall},x,z,end){
 if(kind==='item')return {...a,kind,x:a.x+x,z:a.z+z}
 if(kind==='door')return {...a,kind,wall:wall.id,offset:a.offset+x*Math.sign(wall.x2-wall.x1)+z*Math.sign(wall.z2-wall.z1)}
 if(end){
  const axis=isHorizontal(a)?'x':'z'
  return {...a,kind,[axis+end]:a[axis+end]+(axis==='x'?x:z)}
 }
 return {...a,kind,x1:a.x1+x,x2:a.x2+x,z1:a.z1+z,z2:a.z2+z}
}
function draw(a,b){
 return {kind:'wall',x1:a.x,z1:a.z,x2:Math.abs(b.x-a.x)>=Math.abs(b.z-a.z)?b.x:a.x,
  z2:Math.abs(b.x-a.x)>=Math.abs(b.z-a.z)?a.z:b.z}
}
function material(state){return state.tab==='outside'||state.tab==='inside'}
const viewOf=state=>material(state)?'3d':state.view==='split'&&innerWidth<1030?'plan':state.view

// The draft is isolated from both the running game and the planning screen.
// Each successful gesture adds exactly one snapshot, including a long drag.
export function openHouseStudio({ui,w,I,plan,close,outletOnly=false,proposal=null}){
 const p=structuredClone(plan)
 ensureHouseDesign(p)
 const state={p,level:0,tab:'plan',tool:'pick',view:'split',selected:'',room:'',group:'Möbel',query:'',preset:p.houseDesign.preset}
 state.outletOnly=outletOnly
 if(outletOnly)Object.assign(state,{selected:outletId,tool:'outlet',level:outletOf(p.houseDesign).level})
 const undo=[],redo=[],abort=new AbortController(),{signal}=abort
 let anchor,drag,frame,box,zoom=1,cx=0,cz=0,leaving=false,catalogueScroll=0
 const touches=new Map()
 const defaultSplit=.49
 let pinch,splitDrag,splitRatio=defaultSplit,splitHeight
 const d=()=>p.houseDesign
 const floor=()=>d().levels[state.level]
 const B=(key,label,icon='',cls='',title='',on=null,disabled=false)=>
  '<button type="button" class="'+cls+'" data-hd="'+key+'"'+(title?' aria-label="'+esc(title)+'" title="'+esc(title)+'"':'')+
  (on==null?'':' aria-pressed="'+on+'"')+(disabled?' disabled':'')+'>'+(icon==='Plus'?'<b>+</b>':I(icon))+label+'</button>'
 const tool=(name,label,icon,title)=>B('tool:'+name,label,icon,'',title,state.tool===name)
 const glyph=(key,symbol,title,disabled=false)=>B(key,symbol,'','hd-square',title,null,disabled)
 const renderPart=(node,html)=>{if(node.innerHTML!==html)node.innerHTML=html}
 document.body.classList.add('designing-house')
 ui.innerHTML='<div class="hd" role="region" aria-label="Haus gestalten">'+
  '<div class="hd-header">'+B('cancel','<span>Abbrechen</span>','ArrowLeft','hd-back','Abbrechen')+
  '<strong>'+(outletOnly?'AC-Anschluss':'Haus gestalten')+'<span>'+esc(houseType(p).name)+'</span></strong>'+
  '<div class="hd-actions">'+settingsButton()+B('undo','','Undo2','hd-square','Rückgängig')+B('redo','','Undo2','hd-square hd-redo','Wiederholen')+
  B('apply','Übernehmen','Check','hd-apply')+'</div></div>'+
  '<div class="hd-nav"><div class="hd-tabs" role="group" aria-label="Gestaltung"></div><div class="hd-bar"><div class="hd-levels" role="group" aria-label="Etage"></div><div class="hd-views" role="group" aria-label="Ansicht"></div></div></div>'+
  '<div class="hd-stage"><div class="hd-side"></div>'+
  '<div class="hd-board"><div class="hd-tools"></div><svg data-hd-map tabindex="0" role="application" aria-label="Grundriss bearbeiten"></svg></div>'+
  '<div class="hd-splitter" role="separator" aria-label="Größe der Ansicht ändern" tabindex="0"></div>'+
  '<div class="hd-preview"><div class="hd-cam">'+I('Rotate3d')+'Ansicht drehen · Zoomen</div></div></div>'+
  '<div class="hd-status" role="status" aria-live="polite"></div></div>'
 const root=ui.querySelector('.hd'),find=q=>root.querySelector(q),side=find('.hd-side'),map=find('[data-hd-map]'),preview=find('.hd-preview')
 root.classList.toggle('hd-ac-only',outletOnly)
 const status=find('.hd-status')
 const splitter=find('.hd-splitter'),stage=find('.hd-stage')
 const stacked=window.matchMedia('(max-width:710px) and (orientation:portrait)')
 function resizeSplit(delta=0){
  const vertical=!stacked.matches
  const available=vertical?stage.clientWidth-side.offsetWidth-splitter.offsetWidth:stage.clientHeight-splitter.offsetHeight
  if(available<=0)return
  const preset=find('.hd-catalogue') ? .46 : state.tab==='outside' ? .50 : .56
  const start=vertical?splitRatio:splitHeight??preset
  const lo=vertical?Math.max(.32,324/available):.34
  const hi=vertical?Math.min(.73,1-282/available):Math.min(.76,1-138/available)
  const ratio=clamp(start+delta/available,lo,hi)
  if(vertical){
   if(delta)splitRatio=ratio
   root.style.setProperty('--hd-share',ratio/(1-ratio)+'fr')
  }else{
   if(delta)splitHeight=ratio
   root.style.setProperty('--hd-rows',ratio*available+'px')
  }
  splitter.setAttribute('aria-orientation',vertical?'vertical':'horizontal')
  for(const [k,v] of [['min',lo],['max',hi],['now',ratio]])splitter.setAttribute('aria-value'+k,Math.round(v*100))
 }
 function moveSplit(delta){
  resizeSplit(delta)
  drawMeasures()
 }
 splitter.addEventListener('pointerdown',e=>{
  if(e.button!==0||!e.isPrimary)return
  splitDrag={key:stacked.matches?'clientY':'clientX',id:e.pointerId}
  splitDrag.last=e[splitDrag.key]
  splitter.setPointerCapture(e.pointerId)
  e.preventDefault()
 },{signal})
 splitter.addEventListener('pointermove',e=>{
  if(e.pointerId!==splitDrag?.id)return
  const point=e[splitDrag.key]
  moveSplit(point-splitDrag.last)
  splitDrag.last=point
 },{signal})
 splitter.addEventListener('lostpointercapture',()=>{splitDrag=null;camera()},{signal})
 splitter.addEventListener('dblclick',()=>{splitRatio=defaultSplit;splitHeight=undefined;moveSplit(0);camera()},{signal})
 function show(text,error=false){
  status.classList.toggle('hd-error',error)
  status.textContent=text
 }
 function cue(){
  const item=selectedAt(state)
  if(state.tool!=='pick')return anchor?'Endpunkt der Wand antippen.':cues[state.tool]
  if(item)return item.kind==='item'?cues.item:cues[item.kind+'Selected']
  return cues[state.tab]
 }
 function camera(){
  cancelAnimationFrame(frame)
  frame=requestAnimationFrame(()=>{
   const {left,top,right,bottom,width,height}=preview.getBoundingClientRect()
   if(!width||!height){w.previewHouse(null);return}
   const sel=selectedAt(state)
   const marker=sel?{kind:sel.kind,id:state.selected,wallId:sel.wall?.id}:null
   w.previewHouse(p,state.tab==='outside'?null:state.level,marker,[left/innerWidth,top/innerHeight,right/innerWidth,bottom/innerHeight])
  })
 }
 function frameMap(){
  const width=box[2]/zoom,height=box[3]/zoom
  cx=clamp(cx,-(box[2]-width)/2,(box[2]-width)/2)
  cz=clamp(cz,-(box[3]-height)/2,(box[3]-height)/2)
  map.setAttribute('viewBox',[cx-width/2,cz-height/2,width,height].join(' '))
 }
 function drawMeasures(op=null,issue=''){
  const layer=map.querySelector('[data-hd-dim]')
  if(!layer||!map.clientWidth)return
  const scale=map.getScreenCTM()?.a
  if(!(scale>0))return
  const outer=map.querySelector('.hd-dim'),original=Number(outer.getAttribute('font-size'))
  outer.style.fontSize=clamp(original*scale,9,16)/scale+'px'
  outer.style.visibility=original*scale<3.35?'hidden':'visible'
  const sel=op?{kind:op.kind,object:op,wall:drag?.sel?.wall}:selectedAt(state)
  map.classList.toggle('hd-blocked',!!issue)
  layer.innerHTML=sel?.kind==='outlet'?'':measurements(d(),sel,scale,!!op,state.level)
  const pin=map.querySelector('.hd-outlet')
  if(pin){
   const a=outletOf(d())
   pin.setAttribute('transform','translate('+a.x+' '+a.z+') scale('+clamp(.65/scale,.45,2.4)+')')
  }
  if(!op)positionRoomNames(map,floor().rooms)
 }
 function drawMap(){
  const {viewBox,body}=floorPlan(p,state.level,state.selected,state.room)
  box=viewBox;frameMap()
  map.innerHTML=body
  // Measure the localized text before placing it between walls and doors.
  localizeFragment(map.querySelector('.hd-rooms'))
  if(state.selected===outletId)map.querySelector('.hd-outlet')?.insertAdjacentHTML('beforebegin',acTrace(p,state.ac,state.level))
  if(anchor)map.querySelector('[data-hd-ghost]').innerHTML=ghost(draw(anchor,anchor))
  drawMeasures()
 }
 function drawSide(preserve){
  const scroll=side.scrollTop
  const html=inspector(state,selectedAt(state),B)
  if(preserve){
   // Blurring a number field may fire "change" between pointerdown and
   // click. Keep the next button or field mounted so the same tap reaches it.
   const next=document.createElement('template')
   next.innerHTML=html
   for(const child of next.content.children)localizeFragment(child)
   for(const node of next.content.querySelectorAll('[data-hd],[data-hd-field]')){
    const key=node.dataset.hd?'data-hd':'data-hd-field'
    const old=side.querySelector('['+key+'="'+CSS.escape(node.getAttribute(key))+'"]')
    if(!old||old.tagName!==node.tagName||node.tagName==='SELECT'&&old.innerHTML!==node.innerHTML)continue
    if(old.tagName==='INPUT'){
     if(old.type!==node.type)continue
     old.value=old.defaultValue=node.value
    }else if(old.outerHTML!==node.outerHTML)continue
    node.replaceWith(old)
   }
   side.replaceChildren(next.content)
  }else side.innerHTML=html
  side.scrollTop=preserve?scroll:0
 }
 function drawTools(){
  renderPart(find('.hd-tools'),'<div>'+(outletOnly?'':tool('pick','Auswahl','Move','Auswählen und verschieben')+
   tool('wall','Wand','','Wand zeichnen')+tool('door','Tür','','Tür einsetzen'))+
   tool('outlet','AC','PlugZap','AC-Anschluss platzieren')+'</div><div>'+
   (zoom>1?tool('pan','','Focus','Plan verschieben'):'')+glyph('zoomOut','−','Verkleinern',zoom<=1)+
   (zoom>1?B('fit','','Scan','hd-square','Ganzen Plan zeigen'):'')+glyph('zoomIn','+','Vergrößern',zoom>=4)+'</div>')
 }
 function render(error='',preserve=false){
  state.ac=state.selected===outletId?acPreview(p,proposal||p.design):null
  const issue=houseDesignIssue(p)||(outletOnly&&state.ac?.issue),view=viewOf(state)
  root.dataset.view=view;root.dataset.tab=state.tab;root.dataset.tool=state.tool
  find('[data-hd="undo"]').disabled=!undo.length
  find('[data-hd="redo"]').disabled=!redo.length
  find('[data-hd="apply"]').disabled=!!issue
  renderPart(find('.hd-tabs'),tabs.map(([key,label,icon])=>B('tab:'+key,label,icon,'','',key===state.tab)).join(''))
  renderPart(find('.hd-levels'),state.tab==='outside'?'':d().levels.map((f,i)=>B('floor:'+i,esc(f.label),'','','',i===state.level)).join(''))
  renderPart(find('.hd-views'),material(state)?'':[['plan','Plan'],['split','Plan + 3D'],['3d','3D']].map(([key,title])=>B('view:'+key,title,'','','',view===key)).join(''))
  drawTools()
  drawSide(preserve)
  show(error||issue||cue(),!!(error||issue))
  resizeSplit()
  drawMap()
  camera()
 }
 function snapshot(){return structuredClone({houseDesign:d(),facade:p.facade,selected:state.selected,level:state.level,tab:state.tab})}
 function remember(entry){undo.push(entry);if(undo.length>48)undo.shift();redo.length=0}
 function restore(from,to){
  if(!from.length)return
  to.push(snapshot())
  const {houseDesign,facade,selected,level,tab}=from.pop()
  Object.assign(p,{houseDesign,facade})
  ensureHouseDesign(p)
  Object.assign(state,{selected,level,tab,preset:d().preset,tool:outletOnly?'outlet':'pick',room:''})
  anchor=drag=null
  render()
 }
 function select(id){
  const choice=selectedAt(state,id)
  if(choice&&find('.hd-catalogue'))catalogueScroll=side.scrollTop
  state.selected=choice?id:''
  if(choice)state.tab=choice.kind==='item'?'items':'plan'
  if(outletOnly){
   state.tool='outlet';state.selected=outletId;anchor=null
   return
  }
  state.tool='pick';anchor=null
 }
 function placeAC(pt,level=state.level,wall=''){
  const a=positionOutlet(p,{height:outletOf(d()).height,...pt},level,wall)
  if(!a)return render('Kein freier Anschluss an dieser Wand.',true)
  return edit({kind:'outlet',...a},level)
 }
 function edit(op,level=state.level){
  const before=snapshot()
  if(outletOnly&&op.kind!=='outlet')return
  const result=editHouse(d(),level,op)
  if(!result.ok){render(result.reason,true);return}
  remember(before)
  state.level=level
  if(op.kind==='room')state.room=op.id
  else select(result.id)
  render('',!!state.selected&&before.selected===state.selected)
 }
 function exit(apply){
  if(leaving)return
  const invalid=apply&&side.querySelector('input:invalid')
  if(invalid){invalid.reportValidity();return}
  const error=apply&&(houseDesignIssue(p)||(outletOnly&&state.ac?.issue))
  if(error){show(error,true);return}
  leaving=true
  abort.abort();cancelAnimationFrame(frame)
  w.previewHouse(null)
  document.body.classList.remove('designing-house')
  close(apply?p:null)
 }
 function zoomMap(amount,at=null,from=at){
  const previous=zoom
  zoom=amount===0?1:clamp(zoom*amount,1,4)
  if(at){
   cx=from.x-(at.x-cx)*previous/zoom
   cz=from.z-(at.z-cz)*previous/zoom
  }
  if(zoom===1&&state.tool==='pan'){
   root.dataset.tool=state.tool='pick'
   show(cue())
  }
  // Zoom only changes the SVG crop. Leave the 3D cutaway and form intact.
  frameMap()
  drawTools()
  drawMeasures()
 }
 function action(value){
  const [key,arg,choice]=value.split(':'),current=selectedAt(state),id=state.selected
  if(key!=='tool')anchor=null
  switch(key){
   case 'apply':case 'cancel':return exit(key==='apply')
   case 'undo':return restore(undo,redo)
   case 'redo':return restore(redo,undo)
   case 'tab':
    select('');state.tab=arg
    if(state.view==='3d'&&!material(state))state.view='split'
    break
   case 'view':state.view=arg;state.tool=outletOnly?'outlet':'pick';break
   case 'floor':
    if(outletOnly)return placeAC(outletOf(d()),+arg)
    select('');state.level=+arg;state.room='';break
   case 'outletDefault':
    remember(snapshot());delete d().outlet;state.level=0;select(outletId);return render()
   case 'clear':{
    const back=state.tab==='items'&&state.selected
    select('');render()
    if(back)side.scrollTop=catalogueScroll
    return
   }
   case 'reset':
    remember(snapshot());resetHouseDesign(p,state.preset)
    select('');state.room='';break
   case 'tool':
    select('');state.tool=arg
    if(arg==='outlet'){
     state.tab='plan'
     if(outletOf(d()).level===state.level)state.selected=outletId
    }else if(arg==='wall'||arg==='door')state.tab='plan'
    break
   case 'zoomIn':return zoomMap(1.35)
   case 'zoomOut':return zoomMap(1/1.35)
   case 'fit':return zoomMap(0)
   case 'finish':
    remember(snapshot())
    if(arg==='facade')p.facade=choice
    else d().finish[arg]=choice
    return render('',true)
   case 'remove':if(current)return edit({kind:'remove',id});return
   case 'centerDoor':if(current?.kind==='wall')return edit({kind:'door',wall:id});return
   case 'add':return edit({kind:'item',type:arg,room:state.room})
   case 'rotate':if(current?.kind==='item'){
    const {turn,x,z}=turnInPlan(d(),current.object,arg==='left'?-1:1)
    return edit({kind:'item',id,turn,x,z})
   }return
   case 'copy':case 'copyFloor':if(current?.kind==='item'){
    const dest=key==='copy'?state.level:d().levels.findIndex((f,i)=>i!==state.level)
    return edit({kind:'copy',id,fromLevel:state.level},dest)
   }return
  }
  render()
 }
 function change(el){
  const key=el.dataset.hdField,value=el.value,current=selectedAt(state)
  if(!key||key==='query')return
  if(!el.checkValidity()){show('Bitte eine gültige Eingabe machen.',true);el.reportValidity();return}
  switch(key){
   case 'acFloor':return placeAC(outletOf(d()),+value)
   case 'acSide':return placeAC(outletOf(d()),state.level,value)
   case 'acX':case 'acZ':case 'acHeight':{
    const a=outletOf(d())
    a[({acX:'x',acZ:'z',acHeight:'height'})[key]]=+value
    return placeAC(a,state.level,a.side)
   }
   case 'category':state.group=value;state.query='';catalogueScroll=0;return drawSide(false)
   case 'destination':state.room=value;return drawMap()
   case 'room':state.room=value;drawMap();return drawSide(true)
   case 'label':return edit({kind:'room',id:(floor().rooms.find(q=>q.id===state.room)??floor().rooms[0]).id,label:value.trim()})
   case 'preset':state.preset=value;return
   case 'object':select(value);return render()
  }
  if(!current)return
  const {kind,object:a}=current,op={kind,id:a.id}
  if(key==='mode'){
   op.on=value==='on';op.program=value==='schedule'
  }else if(key==='from'||key==='to'){
   const [hours,minutes]=value.split(':').map(Number)
   op[key]=hours*60+minutes
  }else if(kind==='item'&&['left','right','back','front'].includes(key)){
   return edit(changeDistance(d(),a,key,+value))
  }else if(kind==='wall'){
   if(key==='length')return edit(changeLength(a,+value))
   const axis=isHorizontal(a)?'z':'x',along=axis==='z'?'x':'z'
   if(key==='axis')op[axis+'1']=op[axis+'2']=+value
   else op[along+(key==='begin'?1:2)]=+value
  }else op[key]=+value
  edit(op)
 }
 function point(e){
  const mat=map.getScreenCTM()
  const {x,y:z}=new DOMPoint(e.clientX,e.clientY).matrixTransform(mat.inverse())
  return {x,z,scale:mat.a}
 }
 function fingers(){
  const [a,b]=touches.values(),clientX=(a.clientX+b.clientX)/2,clientY=(a.clientY+b.clientY)/2
  return {center:point({clientX,clientY}),distance:Math.max(1,Math.hypot(a.clientX-b.clientX,a.clientY-b.clientY))}
 }
 function snapped(pt){
  const near=clamp(8/pt.scale,6,26)
  const axis=(coord,span,targets)=>{
   let best=clamp(snap(coord),-span/2,span/2),distance=near
   for(const at of [-span/2,span/2,...targets]){
    if(Math.abs(at-coord)<distance){distance=Math.abs(at-coord);best=at}
   }
   return best
  }
  const walls=floor().walls
  return {x:axis(pt.x,d().width,walls.flatMap(w=>[w.x1,w.x2])),z:axis(pt.z,d().depth,walls.flatMap(w=>[w.z1,w.z2]))}
 }
 function pointerStart(e){
  if(e.pointerType==='touch'){
   touches.set(e.pointerId,e)
   map.setPointerCapture(e.pointerId)
   if(touches.size===2){
    drag=null;anchor=null;drawMap();show(cue())
    pinch=fingers()
    return
   }
  }
  if(e.button!==0||drag||!e.isPrimary)return
  const target=eventControl(e,'[data-hd-measure]')?.dataset.hdMeasure
  if(target){
   const input=side.querySelector('[data-hd-field="'+target+'"]')
   input?.focus();input?.select()
   e.preventDefault()
   return
  }
  const el=eventControl(e,'[data-hd-id]'),pt=point(e)
  if(side.contains(document.activeElement))document.activeElement.blur()
  drag={id:e.pointerId,x:e.clientX,y:e.clientY,pt,cx,cz,last:e,turn:0,start:anchor||snapped(pt),sel:selectedAt(state,el?.dataset.hdId||''),end:el?.dataset.hdEnd}
  map.setPointerCapture(e.pointerId)
  e.preventDefault()
 }
 function pointerMove(e){
  if(touches.has(e.pointerId)){
   touches.set(e.pointerId,e)
   if(pinch&&touches.size===2){
    const now=fingers()
    zoomMap(now.distance/pinch.distance,now.center,pinch.center)
    pinch=fingers()
    return
   }
  }
  if(!drag||e.pointerId!==drag.id)return
  drag.last=e
  const dx=e.clientX-drag.x,dy=e.clientY-drag.y
  if(!drag.moved&&Math.hypot(dx,dy)<4)return
  drag.moved=true
  if(state.tool==='outlet'||state.tool==='pick'&&drag.sel?.kind==='outlet'){
   const a=positionOutlet(p,point(e),state.level)
   if(a){
    drag.op={kind:'outlet',...a}
    map.querySelector('[data-hd-ghost]').innerHTML=outletSymbol(a,true,.65/drag.pt.scale)
    show(pointLabel(a))
   }
   return
  }
  if(state.tool==='pan'||state.tool==='pick'&&!drag.sel&&zoom>1){
   cx=drag.cx-dx/drag.pt.scale;cz=drag.cz-dy/drag.pt.scale;frameMap()
   return
  }
  const {sel,pt,end}=drag
  if(state.tool==='wall')drag.op=draw(drag.start,snapped(point(e)))
  else if(state.tool==='pick'&&sel){
   const mx=snap(dx/pt.scale),mz=snap(dy/pt.scale)
   drag.op=move(sel,mx,mz,end)
   if(sel.kind==='item'&&drag.turn)drag.op=turnInPlan(d(),drag.op,drag.turn)
   if(sel.kind==='wall'&&!end){
    // A wall that spans the floor can slide along its normal even
    // when the pointer also drifts a few pixels along its length.
    const w=sel.object,horizontal=isHorizontal(w),axis=horizontal?'x':'z'
    const half=(horizontal?d().width:d().depth)/2
    const delta=clamp(horizontal?mx:mz,-half-Math.min(w[axis+'1'],w[axis+'2']),half-Math.max(w[axis+'1'],w[axis+'2']))
    for(const n of [1,2])drag.op[axis+n]=w[axis+n]+delta
   }
   if(sel.kind==='wall'&&end){
    const target=snapped(point(e))
    if(isHorizontal(sel.object))drag.op['x'+end]=target.x
    else drag.op['z'+end]=target.z
   }
  }
  const op=drag.op
  if(!op)return
  if(sel&&!map.querySelector('.hd-origin'))map.querySelector('[data-hd-id="'+CSS.escape(sel.object.id)+'"]')?.classList.add('hd-origin')
  const issue=op.kind==='item'?placementIssue(d().home,op):editHouse(structuredClone(d()),state.level,op).reason
  map.querySelector('[data-hd-ghost]').innerHTML=ghost(op,sel?.wall)
  drawMeasures(op,issue)
  show(issue||(op.kind==='item'?'X '+op.x+' cm · Z '+op.z+' cm':op.kind==='wall'?'Wand · '+wallLength(op)+' cm':'Türmitte · '+op.offset+' cm'),!!issue)
 }
 function pointerEnd(e){
  touches.delete(e.pointerId)
  if(touches.size<2)pinch=null
  if(!drag||e.pointerId!==drag.id)return
  pointerMove(e)
  const {sel,op,moved,pt,start}=drag
  drag=null
  if(op?.kind==='outlet')return edit(op)
  if(state.tool==='outlet'||(state.selected===outletId&&state.tool==='pick'&&!sel&&!moved)){
   if(sel?.kind==='outlet'){select(outletId);return render()}
   return placeAC(pt)
  }
  if(state.tool==='wall'){
   if(!moved&&!anchor){anchor=start;drawMap();show(cue());return}
   anchor=null
   return edit(op||draw(start,snapped(pt)))
  }
  if(state.tool==='door'){
   const wall=sel?.kind==='wall'?sel.object:nearestWall(floor().walls,pt,Math.max(14,18/pt.scale))
   if(!wall){show('Zum Einsetzen auf eine Innenwand tippen.',true);return}
   return edit(doorAt(wall,pt))
  }
  if(op){select(sel.object.id);return edit(op)}
  if(moved||state.tool==='pan')return
  select(sel?.object.id)
  if(!sel)state.room=floor().rooms.find(room=>inRoom(pt,room))?.id||''
  render()
 }
 function key(e){
  if(e.isComposing)return
  if(e.target===splitter&&e.code.startsWith('Arrow')){
   e.preventDefault()
   moveSplit(['ArrowLeft','ArrowUp'].includes(e.code)?-24:24);camera()
   return
  }
  if(e.code==='Escape'){
   e.preventDefault()
    if(!outletOnly&&(anchor||state.selected||state.tool!=='pick'||drag)){drag=null;return action('clear')}
   return exit(false)
  }
  if(e.target.matches('input,select,textarea')||e.altKey)return
  const code=e.code,command=e.ctrlKey||e.metaKey
  if(command&&['KeyY','KeyZ'].includes(code)){e.preventDefault();return action(code==='KeyY'||e.shiftKey?'redo':'undo')}
  if(code==='KeyR'&&!command&&drag){
   e.preventDefault()
   if(state.tool==='pick'&&drag.sel?.kind==='item'&&!e.repeat){
    drag.turn=(drag.turn+(e.shiftKey?3:1))%4
    drag.moved=true
    pointerMove(drag.last)
   }
   return
  }
  const sel=selectedAt(state)
  if(!sel)return
  if(sel.kind==='outlet'){
   const delta={ArrowUp:[0,-1],ArrowDown:[0,1],ArrowLeft:[-1,0],ArrowRight:[1,0]}[code]
   if(delta){
    e.preventDefault()
    const a=sel.object,step=e.shiftKey?1:GRID
    return placeAC({...a,x:a.x+delta[0]*step,z:a.z+delta[1]*step})
   }
   return
  }
  if(command&&code==='KeyD'){e.preventDefault();return action('copy')}
  if(command)return
  if(code==='Delete'||code==='Backspace'){e.preventDefault();return action('remove')}
  if(code==='KeyR'){e.preventDefault();if(!e.repeat)return action(e.shiftKey?'rotate:left':'rotate');return}
  const dir={ArrowUp:[0,-1],ArrowDown:[0,1],ArrowLeft:[-1,0],ArrowRight:[1,0]}[code]
  if(dir){
   e.preventDefault()
   const step=e.shiftKey?25:GRID
   edit(move(sel,dir[0]*step,dir[1]*step))
  }
 }
 root.addEventListener('click',e=>{
  const button=eventControl(e,'button[data-hd]')
  if(button&&!button.disabled){e.stopPropagation();action(button.dataset.hd)}
 },{signal})
 root.addEventListener('change',e=>{e.stopPropagation();change(e.target)},{signal})
 root.addEventListener('input',e=>{
  e.stopPropagation()
  if(e.target.dataset.hdField!=='query')return
  state.query=e.target.value
  find('.hd-catalogue').innerHTML=itemChoices(state,B)
 },{signal})
 map.addEventListener('pointerdown',pointerStart,{signal})
 map.addEventListener('pointermove',pointerMove,{signal})
 map.addEventListener('pointerup',pointerEnd,{signal})
 map.addEventListener('pointercancel',e=>{touches.delete(e.pointerId);pinch=drag=null;drawMap();show(cue())},{signal})
 map.addEventListener('wheel',e=>{e.preventDefault();if(!drag)zoomMap(e.deltaY<0?1.12:1/1.12,point(e))},{signal,passive:false})
 window.addEventListener('resize',()=>{
  if(root.dataset.view!==viewOf(state))render('',true)
  else{resizeSplit();drawMeasures();camera()}
 },{signal})
 window.addEventListener('mp-language-change',()=>drawMeasures(),{signal})
 render()
 find('[data-hd="cancel"]').focus({preventScroll:true})
 return {key}
}
