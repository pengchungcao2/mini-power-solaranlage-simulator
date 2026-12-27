import {outletOf,outletId} from './ac-outlet.js'
import {routePrice} from './ac-preview.js'
import {housePresets,designEnergy} from './house-design.js'
import {wallDistances} from './house-measures.js'
import {furniture,maxWatts,watts,wallLength,titleFor,size,roomOf,namedRoom} from './room-plan.js'
import {floorFinishes,wallFinishes} from './house-finishes.js'
import {paintSwatches} from './house-exterior.js'
import {escapeText as esc,number,furnitureIcon} from './house-drawing.js'
import {groupOptions,choices} from './furniture-menu.js'

const facade=[
 {id:'putz',name:'Putz',color:'#e4ddcb'},
 {id:'klinker',name:'Klinker',color:'#ab6145'},
 {id:'holz',name:'Holz',color:'#a07148'}
]
const exteriorChips=(key,labels)=>Object.entries(labels).map(([id,name])=>({id,name,color:id==='default'?'transparent':'#'+paintSwatches[key][id].toString(16).padStart(6,'0')}))
const outside=[
 ['facade','Fassade',facade],
 ['exterior','Fassadenfarbe',exteriorChips('exterior',{default:'Original',sand:'Sand',stone:'Steingrau',ivory:'Elfenbein'})],
 ['frame','Fensterrahmen',exteriorChips('frame',{default:'Original',white:'Weiß',anthracite:'Anthrazit',oak:'Eiche'})],
 ['roof','Dachfarbe',exteriorChips('roof',{default:'Original',terracotta:'Terrakotta',slate:'Schiefergrau',brown:'Dunkelbraun'})]
]
const inside=[['wall','Wandfarbe',wallFinishes],['floor','Bodenbelag',floorFinishes]]
const toTime=t=>[Math.floor(t/60),t%60].map(n=>String(n).padStart(2,'0')).join(':')
const split=(a,b)=>'<div class="hd-pair">'+a+b+'</div>'
const note=t=>'<div class="hd-sub">'+esc(t)+'</div>'
const field=(key,title,val,props='type="number" step="5"')=>'<label>'+title+'<input '+props+' data-hd-field="'+key+'" value="'+esc(val)+'"'+(key==='query'?'':' required')+'></label>'
const select=(key,title,val,rows)=>'<label>'+title+'<select data-hd-field="'+key+'">'+rows.map(([v,t,personal])=>'<option value="'+esc(v)+'"'+(personal?' translate="no"':'')+(String(v)===String(val)?' selected':'')+'>'+esc(t)+'</option>').join('')+'</select></label>'
function finishes({p,tab}){
 const sections=tab==='outside'?outside:inside
 return sections.map(([key,title,colors])=>{
  const id=key==='facade'?p.facade:p.houseDesign.finish[key]
  return '<fieldset><legend>'+title+'</legend><div class="hd-swatches" style="--hd-count:'+colors.length+'">'+colors.map(c=>
   '<button type="button" class="hd-chip" data-hd="finish:'+key+':'+c.id+'" aria-pressed="'+(id===c.id)+'">'+
   '<i style="--hd-chip:'+c.color+'" class="hd-'+(c.id==='default'?'original':c.id)+'"></i>'+c.name+'</button>').join('')+
   '</div></fieldset>'
 }).join('')
}
export function itemChoices({group,query},B){
 const result=choices(group,query)
 return result.map(([name,ids])=>
  ((group==='Möbel'||query.trim())?'<div class="hd-group">'+esc(name)+'<span>'+ids.length+'</span></div>':'')+
  ids.map(type=>{
   const [label,power,width,depth]=furniture[type]
   if(power)return B('add:'+type,'<span>'+esc(label)+'<small>'+power+' W</small></span><b>+</b>')
   const title=esc(label).replace(/(Schubladen|Kleider|Esszimmer|Zimmer|Spülen|Arbeits|Küchen|Wasch|Bade)/,'$1<wbr>')
   return B('add:'+type,furnitureIcon(type)+'<span>'+title+'<small>'+width+' × '+depth+' cm</small></span><b>+</b>','','hd-furnish',esc(label)+' hinzufügen')
  }).join('')
 ).join('')||note('Kein Treffer. Andere Bezeichnung versuchen.')
}
function inventory(state,B){
 const {p,group,query,level,room}=state
 const floor=p.houseDesign.levels[level]
 return split('<label>Kategorie<select data-hd-field="category">'+groupOptions(group)+'</select></label>',select('destination','Zielraum',room,[['','Freier Platz'],...floor.rooms.map(r=>[r.id,r.label,namedRoom(r)])]))+
  field('query','Alle durchsuchen',query,'type="search" placeholder="Möbel oder Gerät" autocomplete="off"')+
  '<div class="hd-catalogue">'+itemChoices(state,B)+'</div>'
}
function roomPlan({p,level,room,preset},B){
 const {levels,width,depth}=p.houseDesign,floor=levels[level],current=floor.rooms.find(r=>r.id===room)??floor.rooms[0]
 const rows=floor.rooms.map(r=>[r.id,r.label+' · '+number((r.area??r.bounds[2]*r.bounds[3])/10000,1)+' m²',namedRoom(r)])
 return '<div class="hd-figure"><span><b>'+number(width*depth/10000,1)+'</b> m²</span><span><b>'+floor.rooms.length+'</b>'+(floor.rooms.length===1?' Raum':' Räume')+'</span></div>'+
  (current?select('room','Zimmer',current.id,rows)+field('label','Raumname',current.label,'type="text" maxlength="32"'):'')+
  '<div class="hd-divider"></div>'+select('preset','Vorlage für das ganze Haus',preset,housePresets.map(q=>[q.id,q.label]))+
  B('reset','Vorlage laden','Repeat2')+note('Ersetzt Wände und Einrichtung auf allen Etagen. Die Farben bleiben erhalten.')
}
function selectedPanel(state,current,B){
 const {kind,object:a,wall}=current,{p,level}=state,d=p.houseDesign
 const remove=B('remove','Löschen','Trash2','hd-remove')
 const close=B('clear','', 'X','hd-square','Auswahl schließen')
 const title=name=>'<div class="hd-pair hd-title"><strong>'+esc(name)+'</strong>'+close+'</div>'
 if(kind==='outlet'){
  const dest={wall:'Vorderseite',left:'Links',right:'Rechts',back:'Rückseite',inside:'Innenwand',floor:'Bodenanschluss'}
  const preview=state.ac
  return (state.outletOnly?'<strong>AC-Anschluss</strong>':title('AC-Anschluss'))+
   (preview?'<div class="hd-ac-quote">'+esc(preview.from)+'<b>'+esc(routePrice(preview.route.meters))+'</b></div>':note('Die Kabellänge erscheint nach der Gerätewahl.'))+
   (preview?.issue?note(preview.issue):'')+
   select('acFloor','Etage',a.level,d.levels.map((q,i)=>[i,q.label]))+
   select('acSide','Position',a.side,Object.entries(dest).filter(([side])=>side!=='inside'||d.levels[level].walls.length))+
   split(field('acX','X · cm',a.x,'type="number" step="0.5" inputmode="decimal"'),field('acZ','Z · cm',a.z,'type="number" step="0.5" inputmode="decimal"'))+
   field('acHeight','Höhe über Boden · cm',a.height,'type="number" step="1" min="20" max="200" inputmode="numeric"')+
   B('outletDefault','Standardposition','Undo2')+
   note('Ein AC-Kabel · 1 €/m, mindestens 1 m, auf 0,5 m aufgerundet.')
 }
 if(kind==='item'){
  const [w,h]=size(a),power=watts(a),other=d.levels.findIndex((l,i)=>i!==level),room=roomOf(a,d)
  return title(titleFor(a,d.home))+
   '<div class="hd-sub"'+(namedRoom(room)?' translate="no"':'')+'>'+esc([room?.label,w+' × '+h+' cm',a.turn*90+'°'].filter(Boolean).join(' · '))+'</div>'+
   '<div class="hd-pair hd-turn">'+B('rotate:left','↶','','hd-square','⇧ R · −90°')+
   B('rotate','<span aria-hidden="true">↷</span><span>Drehen</span>','','','R · 90° drehen')+
   B('copy','Kopieren','Copy')+'</div>'+
   '<fieldset class="hd-gaps"><legend>Wandabstand · cm</legend><div>'+wallDistances(d,a).map(({key,label,distance})=>
    field(key,label,distance,'type="number" step="0.5" min="0" inputmode="decimal"')).join('')+'</div></fieldset>'+
   split(field('x','X · cm',a.x),field('z','Z · cm',a.z))+
   (power?field('watts','Leistung · W',power,'type="number" min="1" max="'+maxWatts+'" step="1"')+
    select('mode','Beim Start',a.program?'schedule':d.active.includes(a.id)?'on':'off',[['off','Aus'],['on','Ein'],['schedule','Täglich nach Uhrzeit']])+
    (a.program?split(field('from','Von',toTime(a.from),'type="time"'),field('to','Bis',toTime(a.to),'type="time"'))+
    note(number(power*((a.to-a.from+1440)%1440||1440)/60000,3)+' kWh pro Tag'):''):'')+
   (other<0?'':B('copyFloor','Kopie ins '+esc(d.levels[other].label),'Copy'))+remove
 }
 if(kind==='door'){
  return title('Türöffnung')+note('Innenwand · '+number(wallLength(wall)/100)+' m')+
   field('width','Lichte Breite · cm',a.width,'type="number" min="70" max="160" step="5"')+
   field('offset','Türmitte ab Wandanfang · cm',a.offset)+remove
 }
 const horizontal=a.z1===a.z2
 return title('Innenwand')+note(number(wallLength(a)/100)+' m · '+(horizontal?'waagerecht':'senkrecht')+' · '+a.doors.length+(a.doors.length===1?' Tür':' Türen'))+
  split(field('length','Länge · cm',wallLength(a),'type="number" min="20" step="0.5"'),field('axis',horizontal?'Lage Z · cm':'Lage X · cm',horizontal?a.z1:a.x1))+
  split(field('begin',horizontal?'Anfang X · cm':'Anfang Z · cm',horizontal?a.x1:a.z1,'type="number" step="0.5"'),field('end',horizontal?'Ende X · cm':'Ende Z · cm',horizontal?a.x2:a.z2,'type="number" step="0.5"'))+
  B('centerDoor','Tür mittig einsetzen','Plus')+remove
}
export function inspector(state,current,B){
 const {p,tab,level,selected}=state,d=p.houseDesign,floor=d.levels[level]
 if(tab==='outside'||tab==='inside')return finishes(state)
 if(state.outletOnly)return selectedPanel(state,current,B)
 const names=[['','Keine Auswahl']]
 if(outletOf(d).level===level)names.push([outletId,'AC-Anschluss'])
 floor.walls.forEach((w,i)=>{
  names.push([w.id,'Wand '+(i+1)+' · '+number(wallLength(w)/100)+' m'])
  w.doors.forEach((q,j)=>names.push([q.id,'Wand '+(i+1)+' · Tür '+(j+1)]))
 })
 d.home.filter(a=>a.level===level).forEach(a=>names.push([a.id,titleFor(a,d.home)]))
 return (current?selectedPanel(state,current,B):tab==='items'?inventory(state,B):roomPlan(state,B))+
  (names.length>1?select('object','Objekte auf dieser Etage',selected,names):'')+
  (tab==='items'?note('Geräte im Haus · '+number(designEnergy(d),2)+' kWh pro Tag bei diesen Einstellungen'):'')
}
