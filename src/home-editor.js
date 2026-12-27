import {eventControl} from './event-target.js'
import {sourceText} from './languages.js'
import './home-editor.css'
import {enterHome,dividers,doorways,roomsFor,roomOf,floorSize,addItem,removeItem,relocate,titleFor,isOn,levelCount,furniture,watts,size,maxDevices,maxItems,maxWatts,validWatts,placementTarget,placementIssue,rotatedPlacement} from './room-plan.js'
import {menuGroups as groups,groupOptions,choices} from './furniture-menu.js'
import {furnitureIcon,escapeText} from './house-drawing.js'
import {namedRoom} from './room-plan.js'
const pad=n=>String(n).padStart(2,'0')
const clock=m=>pad(Math.floor(m/60))+':'+pad(m%60)
const btn=(k,label,attr='')=>'<button type="button" class="bt roomAct" data-do="room:'+k+'" '+attr+'>'+label+'</button>'
const select=(key,caption,items,personal=false)=>'<label class="roomPick"><span'+(personal?' translate="no"':'')+'>'+caption+'</span><select data-home="'+key+'">'+items+'</select></label>'
const option=(id,txt,sel,personal=false)=>'<option value="'+id+'" '+(personal?'translate="no" ':'')+(sel?'selected':'')+'>'+txt+'</option>'
const sel=a=>'aria-pressed="'+!!a+'"'
const here=s=>s.home.find(a=>a.id===s.focus&&a.level===s.level)
const when=a=>a.from===a.to?'Ganztägig':clock(a.from)+' – '+clock(a.to)
const status=(a,on)=>on?watts(a)+' W':'Aus'
const energy=value=>value>0&&value<1?(value*1000).toLocaleString('de-DE',{maximumFractionDigits:2})+' Wh':
 value.toLocaleString('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})+' kWh'
// Keep editing state out of saves. Undo changes only the pose, never the
// clock, accumulated energy, schedules or switches of a working appliance.
const moves=new WeakMap()
const pose=({x,z,turn,level})=>({x,z,turn,level})
function begin(s,item,added=false){
 const state={item,start:pose(item),added,history:[],free:moves.get(s)?.free||false,issue:''}
 moves.set(s,state)
 return state
}
const session=(s,a)=>moves.get(s)?.item===a?moves.get(s):begin(s,a)
const coords=a=>size(a).join(' × ')+' cm · '+a.turn*90+'°'
const roomColor={living:'#302e2e',dining:'#22394c',bedroom:'#18403e',office:'#343053'}
const areaLabel=a=>roomOf(a)?.label??'Im Raum'
function planControls(s,item,all,more){
 const state=session(s,item)
 const [width,depth]=floorSize(all),halfW=width/2,halfD=depth/2
 const tile=a=>{
  const [w,d]=size(a),t=titleFor(a,all)
  return '<g><title>'+t+'</title><rect x="'+(width/2+a.x-w/2)+'" y="'+(depth/2+a.z-d/2)+'" width="'+w+'" height="'+d+'" rx="5" fill="'+(a===item?'#71e4cf':isOn(s,a)?'#66abc6':watts(a)?'#395571':'#7e7366')+'"/></g>'
 }
 const arrow=(action,icon,label,extra='')=>btn(action,icon,'aria-label="'+label+'" title="'+label+'" '+extra)
 const rect=([x,z,w,d],fill)=>'<rect x="'+(halfW+x-w/2)+'" y="'+(halfD+z-d/2)+'" width="'+w+'" height="'+d+'" fill="'+fill+'"/>'
 const zones=roomsFor(all,s.level).flatMap(r=>(r.parts??[r.bounds]).map(b=>rect(b,roomColor[r.id]??'#1b3242'))).join('')
 const divs=dividers(all,s.level).map(bounds=>rect(bounds,'#d7e2e6'))
 const doors=doorways(all,s.level,25).map(bounds=>rect(bounds,'#ffb95d'))
 const name=titleFor(item,all)
 const plan='<svg data-room-floor style="aspect-ratio:'+width+'/'+depth+'" viewBox="0 0 '+width+' '+depth+'" aria-label="Ziel im Grundriss antippen oder ziehen">'+
  '<defs><pattern id="roomGrid" width="50" height="50" patternUnits="userSpaceOnUse" x="'+halfW+'" y="'+halfD+'"><path d="M50 0H0V50" stroke="#7198af" stroke-width="2" fill="none"/></pattern></defs>'+
  zones+'<rect width="100%" height="100%" fill="url(#roomGrid)"/>'+divs.join('')+doors.join('')+all.filter(a=>a.level===s.level).map(tile).join('')+
  '<circle cx="'+(halfW+item.x)+'" cy="'+(halfD+item.z)+'" r="13" fill="#13273b"/>'+
  '<path transform="translate('+(halfW+item.x)+' '+(halfD+item.z)+') rotate('+(90*item.turn)+')" d="M-14 3L0 23L14 3" fill="#13273b"/>'+
  '<rect data-room-ghost width="0" height="0" rx="6" stroke-width="7" fill-opacity=".4"/></svg>'
 const buttons=arrow('undo','↶','Schritt zurück · Strg + Z',state.history.length?'':'disabled')+
  arrow('up','↑','Nach hinten')+arrow('snap',state.free?'Frei':'5 cm',state.free?'Frei · 1 cm':'Raster · 5 cm',sel(!state.free))+
  arrow('left','←','Nach links')+arrow('turn','↻','90° drehen · R')+arrow('right','→','Nach rechts')+
  arrow('turnBack','↺','90° zurückdrehen · Komma')+arrow('down','↓','Nach vorn')+
  (more?arrow('lift',s.level?'↓ EG':'↑ OG','Ins '+(s.level?'Erdgeschoss':'Obergeschoss')):'')
 return '<div class="roomTarget"><b>'+name+'</b><span>'+coords(item)+'</span></div>'+
  '<div class="roomMove">'+plan+'<div class="roomArrows">'+buttons+'</div></div>'+
  '<div class="roomHint" role="status" data-blocked="'+!!state.issue+'">'+(state.issue||hint(state))+'</div>'+
  '<div class="roomNav">'+btn('cancel','Abbrechen')+btn('done','Fertig')+'</div>'
}
const hint=state=>areaLabel(state.item)+' · Ziel antippen oder ziehen'
export function roomPreview(s,point){
 const item=here(s)
 if(!item||s.editor!=='move')return null
 const state=session(s,item)
 const next=point?placementTarget(item,point,point.free||state.free):null
 const issue=next?placementIssue(s.home,next):state.issue
 const ghost=document.querySelector('[data-room-ghost]'),live=document.querySelector('.roomHint')
 if(ghost){
  if(!next)ghost.setAttribute('width','0')
  else{
   const [w,d]=size(next)
   const [width,depth]=floorSize(s.home),halfW=width/2,halfD=depth/2
   const color=issue?'#ff785f':'#88f7d8'
   for(const [k,v] of Object.entries({x:halfW+next.x-w/2,y:halfD+next.z-d/2,width:w,height:d,fill:color,stroke:color}))ghost.setAttribute(k,v)
  }
 }
 if(live){
  live.dataset.blocked=String(!!issue)
  live.textContent=issue||(next?areaLabel(next)+' · '+next.x+' / '+next.z+' cm':hint(state))
 }
 return next?{next,issue}:null
}
function kindPreview(s){
 const item=furniture[s.kind],decor=item&&!item[1]
 return decor?'<div class="hd-furnish-preview">'+furnitureIcon(s.kind)+item[2]+' × '+item[3]+' cm</div>':
  '<small>'+s.home.filter(watts).length+'/'+maxDevices+' Geräte · Leistung im Betrieb geschätzt</small>'
}
function catalogue(s,all,economics){
 const current=Object.hasOwn(groups,s.roomGroup)?s.roomGroup:''
 const options=groupOptions(current,true)
 const entries=choices(current)
 const items=entries.map(([label,ids])=>'<optgroup label="'+label+'">'+ids.map(id=>{
  const [name,power]=furniture[id]
  return option(id,name+(power?' · '+power+' W':''),s.kind===id)
 }).join('')+'</optgroup>').join('')
 const destinations=option('','Freier Platz',!s.targetRoom)+roomsFor(all,s.level).map(r=>option(r.id,escapeText(r.label),s.targetRoom===r.id,namedRoom(r))).join('')
 const preview='<div id="roomKindPreview" data-kind="'+(Object.hasOwn(furniture,s.kind)?s.kind:'')+'">'+kindPreview(s)+'</div>'
 return select('targetRoom','Zimmer',destinations)+select('group','Bereich',options)+select('kind','Auswahl',items)+preview+
  economics+
  '<div class="roomNav">'+btn('okAdd','Aufstellen')+btn('done','Zurück')+'</div>'
}
export function panel(s,p,comparison=''){
 if(!['list','inside'].includes(s.view))return ''
 const economics='<div id="roomEconomics">'+comparison+'</div>'
 const all=enterHome(s,p),item=here(s),more=levelCount(p)>1
 if(s.view==='list'){
  return '<div class="runLoads">'+all.filter(watts).map(a=>{
   const on=isOn(s,a)
   return '<div><button type="button" class="bt" data-do="appliance:'+a.id+'" '+sel(on)+'><span>'+titleFor(a,all)+'<small>'+(a.program?when(a):'Manuell')+(more?(a.level?' · OG':' · EG'):'')+'</small></span><b data-watts="'+a.id+'">'+status(a,on)+'</b><i></i></button>'+btn('focus-'+a.id,'Details','aria-label="'+titleFor(a,all)+' einrichten"')+'</div>'
  }).join('')+'</div>'+btn('add','+ Gerät oder Möbel hinzufügen')
 }
 const [width,depth]=floorSize(all)
 const floorArea=(width*depth/10000).toLocaleString('de-DE',{maximumFractionDigits:1})+' m²'
 const nav=(more?'<div class="roomNav">'+btn('ground','Erdgeschoss',sel(!s.level))+btn('upper','Obergeschoss',sel(s.level))+'</div>':'')+
  '<small class="roomArea">'+(p.houseType==='apartment'?'Wohnung im 2. OG · ':'')+roomsFor(all,s.level).length+' Zimmer · '+floorArea+'</small>'
 const add=btn('add','+ Hinzufügen')
 const now=all.filter(a=>a.level===s.level)
 let controls=''
 if(s.editor==='add'){
  controls=catalogue(s,all,economics)
 }else if(!item)controls=add
 else {
  controls=select('focus',escapeText(areaLabel(item)),now.map(a=>option(a.id,titleFor(a,all),item.id===a.id)).join(''),namedRoom(roomOf(item)))
  if(s.editor==='move'){
   return '<div class="roomEditor placing">'+planControls(s,item,all,more)+'</div>'
  }else if(s.editor==='remove'){
   controls+='<div class="roomNav">'+btn('delete','Entfernen')+btn('done','Abbrechen')+'</div>'
  }else{
   if(watts(item)){
    const schedule=key=>'<label>'+(key==='from'?'Von':'Bis')+'<input type="time" required step="60" data-home="'+key+'" value="'+clock(item[key])+'"></label>'
    const standard=furniture[item.type][1]
    controls+='<div class="roomWatt"><label>Ø im Betrieb <input type="number" inputmode="numeric" min="1" max="'+maxWatts+'" step="1" required data-home="watts" value="'+watts(item)+'"> W</label>'+
     btn('defaultWatts','Vorgabe '+standard+' W','title="Schätzwert wiederherstellen"')+'</div>'
    const power=btn('switch',isOn(s,item)?'Ausschalten':'Einschalten',sel(isOn(s,item)))
    controls+='<div class="roomNav">'+btn('manual','Manuell',sel(!item.program))+btn('clock','Zeitplan',sel(item.program))+(item.program?'':power)+'</div>'
    if(item.program)controls+='<div class="roomTimes">'+schedule('from')+schedule('to')+'</div><small id="roomSchedule"></small>'
    controls+='<small id="roomLoad"></small>'+economics
   }
   controls+='<div class="roomNav">'+btn('move','Versetzen')+btn('remove','Entfernen')+add+'</div>'
  }
 }
 return '<div class="roomEditor">'+nav+controls+'</div>'
}
export function display(s,ratio){
 if(!s.home||s.phone||s.view==='outside')return
 // Changing the native model picker keeps it mounted while the meter repaints.
 if(s.editor==='add'){
  const preview=document.getElementById('roomKindPreview')
  if(preview&&preview.dataset.kind!==s.kind){
   preview.dataset.kind=s.kind
   preview.innerHTML=kindPreview(s)
  }
 }
 if(s.view==='list')for(const a of s.home){
  const n=document.querySelector('[data-watts="'+a.id+'"]')
  if(n){
   const on=isOn(s,a),draw=Math.round(watts(a)*ratio)
   const next=on&&ratio<.999?draw+' / '+watts(a)+' W':status(a,on)
   if(sourceText(n)!==next)n.textContent=next
   const control=n.closest('button')
   if(control.getAttribute('aria-pressed')!==String(on))control.setAttribute('aria-pressed',String(on))
  }
 }
 const a=here(s),spot=document.getElementById('roomLoad')
 if(spot&&a){
  const on=isOn(s,a),draw=on?Math.round(watts(a)*ratio):0
  const usage=(a.program?(a.from===a.to?'Ganztägig · ':a.to<a.from?'Über Nacht · ':''):'')+(on&&ratio<.999?'Versorgt mit '+draw+' von '+watts(a)+' W':status(a,on))+' · '+energy(a.energy)+' seit Start'
  if(sourceText(spot)!==usage)spot.textContent=usage
  const schedule=document.getElementById('roomSchedule')
  if(schedule&&a.program){
   const minutes=(a.to-a.from+1440)%1440||1440
   const text=minutes+' min · ca. '+energy(watts(a)*minutes/60000)+' pro Tag'
   if(sourceText(schedule)!==text)schedule.textContent=text
  }
 }
}
export function editHome(s,p,key,value,tell,sound){
 enterHome(s,p)
 const a=here(s)
 const blocked=()=>tell('Hier ist kein Platz. Wähle eine freie Fläche.')
 if(key==='add'){s.view='inside';s.editor='add';s.roomGroup='';s.targetRoom='';if(!Object.hasOwn(furniture,s.kind))s.kind='dish'}
 else if(key==='targetRoom'&&(!value||roomsFor(s.home,s.level).some(r=>r.id===value)))s.targetRoom=value
 else if(key==='group'&&(!value||Object.hasOwn(groups,value))){
  s.roomGroup=value
  if(value&&!groups[value].includes(s.kind))s.kind=groups[value][0]
 }
 else if(key==='kind'&&Object.hasOwn(furniture,value))s.kind=value
 else if(key==='okAdd'){
  const q=addItem(s,s.kind,s.targetRoom)
  sound?.(q?'seat':'reject')
  if(q){s.editor='move';begin(s,q,true).previous=a?.id}
  else if(s.home.length>=maxItems||s.home.filter(watts).length>=maxDevices&&furniture[s.kind][1])tell('Kein Platz mehr in der Liste. Entferne zuerst ein Gerät oder Möbelstück.')
  else blocked()
 }else if(key==='focus'||key.startsWith('focus-')){
  const target=s.home.find(b=>b.id===(value||key.slice(6)))
  if(target){s.view='inside';s.focus=target.id;s.level=target.level;s.editor=''}
 }else if(key==='upper'||key==='ground'){
  s.level=levelCount(p)>1&&key==='upper'?1:0
  s.editor='';enterHome(s,p)
 }else if(key==='done')s.editor=''
 else if(!a)return
 else if((key==='watts'||key==='defaultWatts')&&watts(a)){
  if(key==='defaultWatts')delete a.watts
  else if(validWatts(Number(value)))a.watts=Number(value)
  else{
   const input=globalThis.document?.querySelector('[data-home="watts"]')
   if(input)input.value=String(watts(a))
   tell('Bitte eine ganze Zahl zwischen 1 und '+maxWatts+' W eingeben.')
  }
 }
 else if(key==='manual'||key==='clock'){
  if(key==='manual'&&a.program){
   const on=isOn(s,a)
   s.active=s.active.filter(x=>x!==a.id)
   if(on)s.active.push(a.id)
  }
  a.program=key==='clock'
 }else if(key==='from'||key==='to'){
  const [h,m]=String(value).split(':').map(Number)
  if(Number.isInteger(h)&&Number.isInteger(m)&&h>=0&&h<24&&m>=0&&m<60)a[key]=60*h+m
 }else if(key==='move'||key==='remove'){
  s.editor=key
  if(key==='move')begin(s,a)
 }
 else if(key==='delete'&&s.editor==='remove'){removeItem(s,a);s.editor=''}
 else if(s.editor==='move'){
  const state=session(s,a),old=pose(a)
  state.issue=''
  if(key==='cancel'){
   if(state.added){
    s.level=state.start.level
    removeItem(s,a,{discard:true})
    if(state.previous)s.focus=state.previous
   }
   else{Object.assign(a,state.start);s.level=a.level}
   s.editor='';return
  }
  if(key==='undo'){
   if(state.history.length){Object.assign(a,state.history.pop());s.level=a.level}
   return
  }
  if(key==='snap'){state.free=!state.free;return}
  const step=state.free||value?.free?1:5
  let patch
  if(key==='turn'||key==='turnBack')patch=pose(rotatedPlacement(a,key==='turn'?1:-1))
  if(key==='lift'&&levelCount(p)>1)patch={level:1-s.level}
  if(key==='up'||key==='down')patch={z:a.z+(key==='up'?-step:step)}
  if(key==='left'||key==='right')patch={x:a.x+(key==='left'?-step:step)}
  if(key==='drop'&&value)patch=pose(placementTarget(a,value,state.free||value.free))
  if(!patch)return
  if(!relocate(s,a,patch)){
   state.issue=key==='lift'?'Kein Platz im anderen Stockwerk':placementIssue(s.home,{...a,...patch})
   if(key==='drop'||key==='lift')sound?.('reject')
   return
  }
  if(key==='drop'||key==='lift')sound?.('seat')
  if(Object.keys(old).some(k=>a[k]!==old[k]))state.history.push(old)
 }
}

// Keep the plan and the large room on the same drop path. Pointer move
// previews are disposable. No edit, save, or undo entry until release.
export function wireRoomEditor(ui,current,send){
 let drag
 const active=()=>{
  const s=current()
  return s?.view==='inside'&&s.editor==='move'?s:null
 }
 const point=(map,e)=>{
  const v=map.createSVGPoint()
  v.x=e.clientX;v.y=e.clientY
  const q=v.matrixTransform(map.getScreenCTM().inverse())
  const {width,height}=map.viewBox.baseVal
  return {x:q.x-width/2,z:q.y-height/2,free:e.altKey}
 }
 const stop=()=>{
  if(!drag)return
  roomPreview(drag.s,null)
  drag=null
 }
 ui.addEventListener('pointerdown',e=>{
  const map=eventControl(e,'[data-room-floor]'),s=map&&active()
  if(!s||e.button!==0)return
  if(drag||!e.isPrimary){stop();return}
  const a=here(s),q=point(map,e),[w,d]=size(a)
  const onItem=Math.abs(q.x-a.x)<w/2&&Math.abs(q.z-a.z)<d/2
  drag={map,s,id:e.pointerId,item:a,dx:onItem?q.x-a.x:0,dz:onItem?q.z-a.z:0}
  map.setPointerCapture(e.pointerId)
  update(e)
 })
 function update(e){
  if(!drag||drag.id!==e.pointerId)return
  const {s,map,item,dx,dz}=drag
  if(!map.isConnected||active()!==s||here(s)!==item){stop();return}
  const q=point(map,e)
  q.x-=dx;q.z-=dz
  roomPreview(s,q)
  return q
 }
 ui.addEventListener('pointermove',update)
 ui.addEventListener('pointerup',e=>{
  const q=update(e)
  if(!q)return
  drag=null
  send('drop',q)
 })
 ui.addEventListener('lostpointercapture',e=>{if(drag?.id===e.pointerId)stop()})
 ui.addEventListener('pointercancel',stop)
 window.addEventListener('blur',stop)
 ui.addEventListener('click',e=>{
  if(eventControl(e,'[data-room-floor]')&&e.detail)e.stopImmediatePropagation()
 },true)
 window.addEventListener('keydown',e=>{
  if(!active()||e.target.closest?.('input,select,textarea,[contenteditable=true]'))return
  const ctrl=e.ctrlKey||e.metaKey
  const k=ctrl?(e.code==='KeyZ'&&!e.shiftKey?'undo':null):({
   KeyR:e.shiftKey?'turnBack':'turn',Period:'turn',Comma:'turnBack',ArrowLeft:'left',ArrowRight:'right',
   ArrowUp:'up',ArrowDown:'down',Escape:'cancel',Enter:e.target.tagName==='BUTTON'?null:'done',KeyG:'snap'
  })[e.code]
  if(!k)return
  e.preventDefault();e.stopImmediatePropagation()
  if(e.repeat&&!e.code.startsWith('Arrow'))return
  if(drag){stop();if(k==='cancel')return}
  send(k,{free:e.altKey||e.shiftKey})
 },true)
}
