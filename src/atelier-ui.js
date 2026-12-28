import {outletName} from './ac-outlet.js'
import {sourceText} from './languages.js'
import {routePrice} from './ac-preview.js'
import {maxWarning} from './solarbank-max-spec.js'
import {byID as $,device,mod,num,reward,config} from './rules.js'
import {footprint,problems,regular} from './layout.js'
import {uv,atGround,onRoof,canTurn,isWall,fixedAnchor} from './surfaces.js'
import {nearbySpace,newObject,objectAnchor,props,dimensions,firstConflict,placementIssue,heightRange,isTree,zoneFaces,zoneSize,isFixture,fixtureSize,fixtureRange} from './parcel.js'
import {runStudy} from './location.js'
import {installedDevice} from './retrofit-layout.js'
import {saveWires,snapshotDevice,attachInfo,isAC,stringRows,portLabel,groupedInputs} from './wiring.js'

const metres=v=>Number.isFinite(v)?num(v,2)+' m':'–'
const distanceSaved=(a,b)=>(Math.round(a*100)-Math.round(b*100))/100
const axes=['ChevronLeft','ChevronUp','ChevronDown','ChevronRight']
const labels=['Links','Hoch','Runter','Rechts']
const changeDegrees=a=>((a+540)%360+360)%360-180
const occupied=g=>g.plotReturn==='plan'&&!g.adjusting?null:footprint
const lineName=(g,i,c)=>i==='ac'?'AC · Übergabe':'Modul '+(i+1)+' → '+portLabel(g,c)
// An MPPT can collect non-adjacent module numbers. The cable model supplies
// the actual members, short leads and the one common run to each input.
function bankRows(state,ports=state.mppt){
 const groups=new Map()
 ports?.forEach((port,i)=>{
  if(!port)return
  if(!groups.has(port))groups.set(port,[])
  groups.get(port).push(i)
 })
 return [...groups].sort(([a],[b])=>a-b).map(([port,panels])=>{
  const junction=state.junctions?.find(j=>j.port===port)
  const dc=panels.reduce((total,i)=>total+(state.dc[i]??NaN),0)
  return {port,panels,junction,dc,modules:panels.map(i=>'M'+(i+1)).join(' + ')}
 })
}
function bankIcon(row){
 const path=row.junction?'M3 3v3l7 6 7-6V3M10 12v5'+(row.panels.length===3?'M10 3v9':''):'M10 3v14'
 return '<svg class="bankIcon" viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="'+path+'"/></svg>'
}
function bankLabel(row){
 return '<span class="bankPort">'+bankIcon(row)+'<span>MPPT '+row.port+'<small>'+row.modules+'</small></span></span>'
}
function bankTable(state,focus){
 const interactive=focus!==undefined
 const all=interactive?'<button type="button" class="bankAll" data-do="focusRun:all" aria-pressed="'+(focus===null)+'" aria-label="Alle Leitungen anzeigen">Alle</button>':'Module'
 return '<div class="bankTable"><div class="bankLine bankHead"><span>'+all+'</span><span>Zweige</span><span>Hauptweg</span></div>'+
  bankRows(state).map(row=>{
   const {port,panels,junction,dc}=row
   const label='MPPT '+port+' · '+row.modules+(junction?' · Y am Modul · '+metres(dc)+' Zweige · '+metres(junction.meters)+' Hauptleitung':' · '+metres(dc)+' direkt')
   const tag=interactive?'button':'div'
   return '<'+tag+' class="bankLine" data-mppt="'+port+'"'+(interactive?' type="button" data-do="focusRun:'+panels[0]+'" aria-pressed="'+panels.includes(focus)+'" aria-label="'+label+'"':'')+'>'+
    bankLabel(row)+'<span>'+(junction?metres(dc):'–')+'</span><b>'+metres(junction?junction.meters:dc)+'</b></'+tag+'>'
  }).join('')+(interactive?'<button class="bankLine" type="button" data-do="focusRun:ac" aria-pressed="'+(focus==='ac')+'"><span>AC · Übergabe</span><span></span><b>'+metres(state.net)+'</b></button>':'')+'</div>'
}
export function makeAtelierUI({current,w,B,I,H,go,ico,list,actionRow,points,phase,render,checkpoint,sound=()=>{},tell,closeMenu,ui}){
 const A=w.atelier
 let studyTimer=0,stopStudy=null
 function cancelStudy(){
  clearTimeout(studyTimer)
  stopStudy?.()
  stopStudy=null
 }
 function showLength(){
  const g=current(),el=$('predictedLength')
  if(!el||g.phase!=='deviceXY'||g.scanFace||!w.study||A.fieldIssue())return
  const projected=w.study.evaluate(g.custom)
  const before=g.studyPrevious?.total
  el.textContent=(before?metres(before)+' → ':'')+metres(projected?.total)
  if($('studyName'))$('studyName').textContent=before?'Vorschlag':'DC + AC'
  return projected
 }
 function optimizeLocation(){
  const g=current()
  if(g.phase!=='deviceXY'||g.scanFace||!w.study||A.fieldIssue())return
  cancelStudy()
  if(g.studyPrevious){
   g.custom=g.studyPrevious.anchor;g.studyPrevious=null
   phase('deviceXY',true);return
  }
  showLength()
  const display=id('findShort')
  display.disabled=true;display.querySelector('span').textContent='Suche …'
  const original=g.custom,study=w.study
  stopStudy=runStudy(study,original,result=>{
   stopStudy=null
   if(g!==current()||g.phase!=='deviceXY'||w.study!==study||g.custom!==original)return
   if(!result||result.saved!=null&&result.saved<.015){
    display.disabled=false
    display.querySelector('span').textContent='Kürzere Wege'
    tell(result?'Kein kürzerer Weg auf dieser Fläche gefunden.':'Kein freier Leitungsweg.')
    return
   }
   g.studyPrevious=result.first||{anchor:original,total:null}
   g.custom={...result.best.anchor}
   phase('deviceXY',true)
   const d=result.saved==null?null:distanceSaved(result.first.total,result.best.total)
   tell(d==null?'Erreichbarer Standort.':metres(d)+' kürzer auf derselben Fläche.',true)
  })
 }
 let suggestions=null
 function compareSurfaces(){
  const g=current(),study=w.study,card=$('surveyChoices')
  if(!study||!g.scanFace||g.phase!=='deviceXY'||!card)return
  cancelStudy()
  const origin=g.custom,blocked=!!A.fieldIssue()
  card.innerHTML='<div class="surveyHead"><h2>Leitungswege</h2><b id="searchCount" role="status">…</b></div>'+
   '<progress class="rankProgress" aria-label="Flächen vergleichen" id="rankProgress" value="0" max="'+Object.keys(A.faces).length+'"></progress>'
  const showProgress=(n,t)=>{
   if(!card.isConnected)return
   $('searchCount').textContent=n+' / '+t
   $('rankProgress').value=n
  }
  stopStudy=runStudy(study,origin,result=>{
   stopStudy=null
   if(!card.isConnected||current()!==g||!g.scanFace||g.phase!=='deviceXY'||w.study!==study||g.custom!==origin)return
   const {first,rows}=result
   suggestions={origin,blocked,first,rows,study}
   const chosen=first?'Hier · '+metres(first.total):'DC + AC'
   const buttons=rows.map(({face,label,best})=>{
    const distance=best?metres(best.total):'–'
    const pos=best?.anchor
    const info=pos?'X '+num(pos.x,2)+' · Y '+num(pos.y,2)+' · Z '+num(pos.z,2)+' m'+(canTurn(A.faces[face])?' · '+(pos.yaw||0)+'°':''):''
    const note=label+' · '+(best?distance+', '+info+', Standort ansehen':'kein freier Weg gefunden')
    return '<button class="faceChoice" data-do="rankFace:'+face+'" data-site="'+info+'" aria-label="'+note+'"'+(best?'':' disabled')+'><span>'+label+'</span><b>'+distance+'</b></button>'
   }).join('')
   card.innerHTML='<div class="surveyHead"><h2>Leitungswege</h2><b>'+chosen+'</b></div>'+
    '<small>'+rows.length+' Flächen · DC + AC geschätzt, keine Montagefreigabe</small>'+
    '<div class="rankList" role="group" aria-label="Leitungslänge je Fläche, aufsteigend">'+buttons+'</div>'
   card.querySelector('button:enabled')?.focus({preventScroll:true})
   for(const b of card.querySelectorAll('.faceChoice:enabled')){
    const reveal=()=>w.surveyHint(rows.find(r=>r.face===b.dataset.do.slice(9))?.best?.anchor,b.dataset.site)
    b.onpointerenter=e=>{if(e.pointerType==='mouse')reveal()}
    b.onfocus=()=>{if(b.matches(':focus-visible'))reveal()}
    b.onpointerleave=b.onblur=()=>w.surveyHint(null)
   }
  },showProgress)
 }
 function previewSurface(face){
  const g=current(),q=suggestions
  if(!q||!g.scanFace||g.phase!=='deviceXY'||w.study!==q.study||g.custom!==q.origin)return
  const best=q.rows.find(r=>r.face===face)?.best
  if(!best)return
  g.studyPrevious??=q.first||{anchor:q.origin,total:null,blocked:q.blocked}
  g.custom={...best.anchor}
  g.scanFace=g.orbitEdit=g.detailUnit=false
  phase('deviceXY',true)
 }
 function previewFace(face){
  const field=ui.querySelector('#surveyChoices [data-ui="face"]')
  if(field)field.value=face
 }
 function chooseSurface(anchor){
  const g=current()
  if(!anchor){tell('Auf Dach, Wand oder Boden tippen.');return}
  g.custom=anchor;g.studyPrevious=null;g.scanFace=g.orbitEdit=g.detailUnit=false
  phase('deviceXY',true)
 }
 const select=(key,label,values,selected)=>'<div class="form single"><label>'+label+
  '<select data-ui="'+key+'">'+list(values,selected)+'</select></label></div>'
 const faces=(key,active,elements=A.faces)=>select(key,'Fläche',Object.values(elements).map(f=>[f.id,f.label]),active)
 const stepper=action=>'<div class="row arrows">'+axes.map((ic,i)=>B(action+':'+i,'',ic,'',false,labels[i])).join('')+'</div>'
 const pair=(a,b)=>'<div class="trow taskmeta"><span>'+a+'</span><b>'+b+'</b></div>'
 const id=k=>ui.querySelector('[data-do="'+k+'"]')
 const lock=(k,on)=>{let b=id(k);if(b)b.disabled=!!on}
 function fields(f,turn=canTurn(f)){
  const field=(k,title)=>'<label>'+title+'<input type="number" step="'+(k==='yaw'?1:.1)+'" data-world="'+k+'"></label>'
  return '<div class="form xyz">'+field('u','Quer · cm')+field('v',isWall(f)?'Höhe · cm':onRoof(f.id)&&f.tilt?'Hang · cm':'Tiefe · cm')+
    (turn?field('yaw','Winkel · °'):'')+'</div>'
 }
 function populate(c,f){
  const [u,v]=uv(f,c)
  for(const field of ui.querySelectorAll('[data-world]')){
   const k=field.dataset.world
   if(document.activeElement!==field)field.value=k==='yaw'?c.yaw||0:Math.round((k==='u'?u:k==='v'&&isWall(f)?c.y:v)*1000)/10
  }
  if($('siteCoords'))$('siteCoords').textContent='X '+num(c.x,2)+'   ·   Y '+num(c.y,2)+'   ·   Z '+num(c.z,2)+' m'
 }
 function dragControl(g){
  return B('orbitEdit',g.orbitEdit?'Platzieren':'Drehen',g.orbitEdit?'Move':'Rotate3d',g.orbitEdit?'sel':'',false,g.orbitEdit?'Mit dem Finger platzieren':'Ansicht mit einem Finger drehen')
 }
 function plotCard(g){
  const p=g.plan,objects=p.scenery,idx=g.objectIndex,c=objects[idx],live=g.plotReturn==='operation'
  const planning=g.plotReturn==='plan',zone=c?.kind==='zone'
  const supply=Object.entries(props).filter(([k,a])=>!a.roof||p.id!=='park')
  if(planning)supply.sort((a,b)=>Number(!!b[1].roof)-Number(!!a[1].roof))
  const compact={tree:'Baum',pine:'Tanne',house:'Haus',chimney:'Kamin',skylight:'Fenster',zone:'Sperre'}
  const actions='<div class="catalog">'+supply.map(([k,a])=>B('addProp:'+k,'<b>'+a.label+'</b><i>'+compact[k]+'</i>',a.icon,'',false,a.label+' hinzufügen')).join('')+'</div>'
  const views=actionRow([B('plotView:street','3D','House',g.plotView==='street'?'sel':''),B('plotView:plan','Draufsicht','Scan',g.plotView==='plan'?'sel':''),c?B('plotView:detail','Detail','Focus',g.plotView==='detail'?'sel':''):'',c?dragControl(g):''])
  const end=planning?'<div class="plotActions">'+B('plotHouse','Hausmaße','ArrowLeft')+go('finishPlot','Module auswählen')+'</div>':
   live?'<div class="plotActions">'+B('cancelPlot','Abbrechen')+go('finishPlot','Übernehmen','Check')+'</div>':
   go('finishPlot',g.plotReturn==='summary'?'Zur Anlage':'Zu den Modulen','Check')
  const cladding=live?'<small class="aqua">Pausiert</small>':p.id==='park'?'':'<select class="cladding" aria-label="Fassade des Haupthauses" title="Fassade des Haupthauses" data-ui="facade">'+
   list([['putz','Putz'],['klinker','Klinker'],['holz','Holz']],p.facade||'putz')+'</select>'
  const title='<div class="trow titleRow">'+H(planning?'Dach & Umgebung':'Umgebung')+cladding+B('undoProp',cladding?'':'Zurück','Undo2','bare',!g.plotHistory?.length,'Änderung rückgängig machen')+'</div>'
  if(!c)return title+actions+views+'<p>'+(planning?'Setze Kamin und Dachfenster. Markiere freie Bereiche, die du von der Montage ausschließen möchtest.':live?'Füge einen Baum oder ein Haus hinzu. Änderungen beeinflussen den Schatten ab jetzt.':'Füge ein Objekt hinzu. Ziehe im Bild, um dich umzusehen.')+'</p>'+end
  const f=c.kind==='house'?A.grounds.neighbourhood:A.grounds[c.face],def=props[c.kind]
  const range=def.roof?null:heightRange(c)
  const sizeField=(key,label)=>{
   const min=zone?.1:fixtureRange.min,max=zone?zoneSize(f)[key]:fixtureRange.max
   const value=zone?c[key]:fixtureSize(c)[key]
   return '<label>'+label+' · m<input type="number" step=".01" min="'+min+'" max="'+max+'" data-'+(zone?'zone':'fixture')+'="'+key+'" value="'+value.toFixed(2)+'" inputmode="decimal"></label>'
  }
  const height=range?'<label class="conduit scaling"><span>Höhe <b id="objectHeight"></b></span><input type="range" min="'+range.min+'" max="'+range.max+'" step="'+range.step+'" value="'+range.value+'" data-ui="height"></label>':''
  return '<div class="withObject">'+title+actions+
   '<div class="objectRow">'+select('object','Objekt',objects.map((o,i)=>[i,(i+1)+' · '+props[o.kind].label]),idx)+
   (zone?'':ico('otherStyle','Repeat2','Variante wechseln'))+ico('copyProp','Copy','Duplizieren')+ico('deleteProp','Trash2','Entfernen')+'</div>'+
   (zone?faces('roofSide',c.face,zoneFaces(A.grounds)):onRoof(c.face)&&A.grounds.rearRoof?faces('roofSide',c.face,{roof:A.grounds.roof,rearRoof:A.grounds.rearRoof}):'')+
   (zone||isFixture(c)?'<div class="form xyz">'+sizeField('w','Breite')+sizeField('d',isWall(f)?'Höhe':!zone&&f.tilt?'Schräglänge':'Länge')+'</div>':
   '<label class="conduit scaling"><span>'+(isTree(c)?'Kronenbreite':height?'Grundfläche':'Größe')+' <b id="objectSize"></b></span><input type="range" min="'+Math.min(c.scale,def.range[0])+'" max="'+def.range[1]+'" step="0.05" value="'+c.scale+'" data-ui="scale"></label>'+height)+
   fields(f,!zone&&canTurn(f))+'<div class="plotViews">'+views+'</div>'+
   '<div id="objectIssue" class="editorMessage"></div></div>'+go('conflict','Konflikt zeigen','Focus')+go('freeSpot','Freien Platz suchen','Move')+
   (live?'<small class="control">Objekt ziehen oder Position eingeben. Schatten ab Übernahme neu berechnet.</small>'+end:
    end+'<small class="control">Ziehen zum Platzieren. Zwei Finger zum Zoomen. Maße ab Flächenmitte.</small>')
 }
 function plotRefresh(){
  const g=current(),c=g.plan.scenery?.[g.objectIndex]
  if(!c||!$('objectIssue'))return
  const f=c.kind==='house'?A.grounds.neighbourhood:A.grounds[c.face],issue=A.plotIssue(),{w,h,t}=dimensions(c)
  populate(c,f)
  if($('objectSize'))$('objectSize').textContent=num(w,2)+(isTree(c)?'':' × '+num(h,2))+($('objectHeight')?'':' × '+num(t,2))+' m'
  if($('objectHeight'))$('objectHeight').textContent=num(t,2)+' m'
  $('objectIssue').textContent=issue||(c.kind==='zone'?num(w*h,2)+' m² gesperrt · ohne Schattenwurf':'X '+num(c.x,2)+'  ·  Y '+num(c.y,2)+'  ·  Z '+num(c.z,2)+' m')
  $('objectIssue').className='editorMessage '+(issue?'warn':'aqua')
  const conflict=firstConflict(g.plan,occupied(g))
  if(id('conflict'))id('conflict').hidden=!(conflict&&!issue)
  if(id('freeSpot'))id('freeSpot').hidden=!issue
  if(id('finishPlot'))id('finishPlot').hidden=g.plotReturn!=='operation'&&!!(issue||conflict)
  if(conflict&&!issue){
   $('objectIssue').textContent=conflict.text
   $('objectIssue').className='editorMessage warn'
  }
  lock('finishPlot',issue||conflict);lock('undoProp',!g.plotHistory?.length)
  ui.querySelectorAll('[data-do^="addProp"],[data-do="copyProp"]').forEach(el=>el.disabled=!!issue)
 }
 function remember(){
  const g=current()
  const stack=g.plotHistory??=[]
  const state={facade:g.plan.facade,scenery:g.plan.scenery.map(o=>({...o})),index:g.objectIndex}
  if(!stack.length||JSON.stringify(stack.at(-1))!==JSON.stringify(state)){
   stack.push(state);if(stack.length>32)stack.shift()
  }
 }
 function pick(index,drag=false){
  const g=current()
  if(!g.plan.scenery[index])return
  g.objectIndex=index
  if(drag){render();return}
  phase('scenery',true)
 }
 function insert(g,kind,copy=false,face=null){
  const objects=g.plan.scenery,idx=g.objectIndex,original=objects[idx]
  if(!props[kind]||objects.length>=36&&!face)return tell('Bis zu 36 Objekte pro Grundstück.')
  const c=newObject(g.plan,kind,occupied(g),copy||face?original:null,face,face?idx:-1,a=>A.allowsObject(a,face?idx:-1))
  if(!c){sound('reject');tell('Kein freier Platz für dieses Objekt.');return render()}
  remember()
  if(face)objects[idx]=c
  else{g.objectIndex=objects.length;objects.push(c)}
  sound('seat')
  g.orbitEdit=false
  if(g.plotView!=='plan')g.plotView='street'
  phase('scenery',true)
 }
 function deviceCard(g){
  const f=A.faces[g.custom.face],d=device(g.dev)
  if(g.scanFace)return '<div id="surveyChoices">'+H('Montagefläche wählen','Gerät auf eine Fläche ziehen oder Ziel antippen. Daneben ziehen, um das Haus zu drehen.')+
   faces('face',g.custom.face)+(Object.keys(A.faces).length>1?B('compareFaces','Flächen vergleichen','Route','tertiary'):'')+
   '</div>'+B('scanFace','Zurück zur Position','ArrowLeft','bare')
  const shop='<div class="estimate"><div><small id="studyName">DC + AC</small><b id="predictedLength">–</b></div>'+
   B('findShort',g.studyPrevious?'Zurück':'Kürzere Wege',g.studyPrevious?'Undo2':'Route','tertiary',false,g.studyPrevious?'Letzten Gerätestandort wiederherstellen':'Position auf dieser Fläche für kürzere Leitungen optimieren')+'</div>'
  return '<div class="deviceChoose"><div class="deviceHead">'+H(d.short)+B('backPlace',g.swapLocation?'Abbrechen':'','ArrowLeft','bare',false,g.swapLocation?'Zurück zum Angebot':'Zur Standortwahl')+'</div>'+
   faces('face',g.custom.face)+'</div>'+fields(f)+stepper('dshift')+
   actionRow([B('scanFace','3D-Wahl','MapPin'),dragControl(g),B('detailUnit',g.detailUnit?'Übersicht':'Detail','Focus',g.detailUnit?'sel':'')])+
   '<div id="deviceCoords" class="editorMessage" role="status"></div>'+shop+
   go('useXY',g.swapLocation?'Angebot prüfen':g.studyPrevious?'Ort und Wege übernehmen':'Standort übernehmen','Check')+
   '<small class="control">Maße ab Mitte, Höhe ab Boden. Pfeile ändern 10 cm. Die Schätzung nutzt freie Kabelwege. Simulation ohne Montagefreigabe.</small>'
 }
 function deviceRefresh(){
  cancelStudy()
  const g=current(),c=g.custom
  if(!$('deviceCoords')||!c)return
  const f=A.faces[c.face],issue=A.fieldIssue()
  populate(c,f)
  $('deviceCoords').textContent=issue||'X '+num(c.x,2)+'  ·  Y '+num(c.y,2)+'  ·  Z '+num(c.z,2)+' m'
  $('deviceCoords').className='editorMessage '+(issue?'warn':'aqua')
  lock('useXY',issue);lock('findShort',issue)
  $('predictedLength').textContent=issue?'–':'…'
  $('studyName').textContent=issue?'Leitungsweg':'DC + AC'
  const button=id('findShort')
  const apply=id('useXY').querySelector('span'),txt=g.swapLocation?'Angebot prüfen':g.studyPrevious?'Ort und Wege übernehmen':'Standort übernehmen'
  if(sourceText(apply)!==txt)apply.textContent=txt
  const desired=g.studyPrevious?'Zurück':'Kürzere Wege'
  if(sourceText(button.querySelector('span'))!==desired)button.innerHTML=I(g.studyPrevious?'Undo2':'Route')+'<span>'+desired+'</span>'
  if(!issue)studyTimer=setTimeout(showLength,110)
 }
 function routeRefresh(){
  const g=current()
  if(!$('trackValue'))return
  $('trackValue').textContent=metres(g.lineMeters)
  const possible=g.autoMeters!=null&&(!Number.isFinite(g.lineMeters)||g.lineMeters>g.autoMeters+.005)
  if($('ptCount'))$('ptCount').textContent=g.routeBends.length+' / 8'
  if($('trackX'))$('trackX').textContent=g.routeX==null?'Auto':metres(g.routeX)
  if($('cutValue'))$('cutValue').textContent=possible?'Auf '+metres(g.autoMeters)+' kürzen':g.autoMeters!=null?'Kurzer Weg':'Keine Alternative'
  if($('routeIssue'))$('routeIssue').textContent=w.caseConflict?'Leitung kreuzt das Gehäuse. Punkt verschieben oder zurücknehmen.':g.lineMeters==null?'Weg nicht möglich. Punkt ändern oder zurücknehmen.':''
  lock('undoBend',!g.routeBends.length)
  lock('shorten',!possible)
  lock('commitCable',g.lineMeters==null)
 }
 function routeCard(g){
  const net=isAC(g)
  const active=g.activeCable
  const t=net?'AC · Gerät zur Übergabe':lineName(g,active,g.pendingPort)
  const selectTrack=net?'':'<label class="conduit">Seitliche Führung <b id="trackX"></b><input type="range" min="-'+numLimit(g)+'" max="'+numLimit(g)+'" step="0.05" value="'+(g.routeX??0)+'" data-ui="route"></label>'
  return H('Leitungsweg')+pair(t,'<span id="trackValue"></span>')+
   (g.floorView?faces('pinFace',g.pinFace||'ground')+
    pair('Punkte setzen oder ziehen','<span id="ptCount"></span>')+
    actionRow([B('viewLine','Übersicht','Focus','',false,'Übersicht'),B('undoBend','Zurück','Undo2','',!g.routeBends.length),dragControl(g)]):selectTrack+B('viewLine','Wegpunkte setzen','Move'))+
   '<div class="warn editorMessage" id="routeIssue" role="status"></div>'+
   B('shorten','<span id="cutValue"></span>','Scissors','tertiary')+
   go('commitCable','Leitung übernehmen','Check')+
   B('backPort',net?'Ohne Änderung zurück':'Eingang ändern','ArrowLeft','bare',false,net?'Ohne Änderung zurück':'Eingang ändern')
 }
 const numLimit=g=>Math.round(Math.max(4.45,g.plan.width/2)*20)/20
 function bankOverview(g,state){
  const editable=g.planning&&!g.receipt&&g.plan.id!=='park'
  const net='AC · '+outletName(g.plan)
  return '<div class="bankWire bankOverview">'+
   '<div class="bankTotal"><strong>'+metres(state.total)+'</strong><span>DC + AC</span><small>Y an den Modulen · je 1 Hauptweg</small></div>'+
   bankTable(state)+
   '<div class="bankActions">'+B('autoPlan','Wege prüfen','Route','tertiary')+go('spot:AC',g.planning?'Zum Einkauf':'Übergabe','PlugZap',!Number.isFinite(state.total))+'</div>'+
   '<div class="bankActions">'+B('reviewAC',net+' · '+routePrice(state.net),'PlugZap','wirelink')+
    (editable?B('planConnection','AC-Anschluss','','tertiary',false,'AC-Anschluss wählen oder ändern'):'')+'</div>'+
   '<div class="bankActions">'+(g.wireUndo?B('undoPlan','Zurück','Undo2','bare',false,'Vorherige Planung wiederherstellen'):'')+
    B('rewire','Gerät neu platzieren','MapPin','bare')+'</div></div>'
 }
 function branchCard(g,lead,pair,warning){
  const lengths=g.receipt.lengths,rows=bankRows(lengths,g.plan.design.cables)
  const item=rows.find(r=>r.port===lead.port)
  const trunk=item?.junction
  const title=!lead.prepared?'Y an den Modulen':lead.loose?'Stecker einrasten':trunk?'Hauptleitung verlegen':'Leitung verlegen'
  const action=!lead.prepared?go('branchLead:'+lead.branch,pair+' einsetzen','PlugZap'):
   lead.loose?go('spot:'+lead.port,'In MPPT '+lead.port+' einstecken','PlugZap'):go('attachLead',(trunk?'Hauptleitung':'Leitung')+' zu MPPT '+lead.port,'Route')
  return '<div class="bankWire bankInstall"><h2>'+title+'</h2><small>'+device(g.dev).name+'</small>'+
   '<div class="bankTable">'+rows.map(row=>{
    const active=row.port===lead.port,done=row.panels.every(i=>g.cables[i]===row.port)
    return '<div class="bankLine bankStep" data-mppt="'+row.port+'"'+(active?' aria-current="step"':'')+'>'+
     bankLabel(row)+'<span>'+(done?'✓':active?'→':'')+'</span><b>'+(done||active&&lead.prepared?row.junction?'1 × '+metres(row.junction.meters):metres(row.dc):row.junction?'Y '+row.panels.length+'→1':'Direkt')+'</b></div>'
   }).join('')+'</div>'+
   (trunk&&lead.prepared?'<small class="bankDetail">✓ Y am Modul · Zweige zusammen '+metres(item.dc)+'</small>':'')+
   (warning?'<p class="branchWarning">'+warning+'</p>':'')+action+'</div>'
 }
 function wiringCard(g){
  if(g.phase==='route')return routeCard(g)
  if(g.phase==='wirePlan')return proposal(g)
  const n=g.plan.count,free=!g.plan.career||g.planning,state=w.loom.lengths()
  const connection=g.planning&&!g.receipt&&g.plan.id!=='park'?
   B('planConnection','AC-Anschluss '+(g.plan.houseDesign?.outlet?'ändern':'wählen')+' · '+outletName(g.plan),'PlugZap','tertiary'):''
  const grouped=groupedInputs(g)
  if((grouped||device(g.dev).strings)&&g.activeCable==null){
   if(grouped&&g.readyAC&&state.junctions?.length)return bankOverview(g,state)
   const lines=stringRows(g.plan,g.dev)
   const actual=grouped?bankRows(state,g.cables):[]
   return H(grouped?'4 MPPT-Gruppen':'Strangplanung',n+' Module · '+(grouped?'Parallele Gruppen im Spiel':device(g.dev).short))+
    (g.dev==='sbmax'?'<small class="branchWarning">'+maxWarning+'</small>':'')+
    lines.map(({first,last,label},i)=>{
     if(!grouped)return pair(label,g.cables[last]?'PV '+g.cables[last]+' · '+metres(state.dc.slice(first,last+1).reduce((a,b)=>a+b,0)):'offen')
     const row=actual.find(r=>r.port===i+1)
     return pair('MPPT '+(i+1)+(row?' · '+row.modules:''),row?metres(row.dc+(row.junction?.meters??0)):'offen')
    }).join('')+
    (g.readyAC?pair('DC + AC',metres(state.total))+pair('AC · '+outletName(g.plan),routePrice(state.net))+go('spot:AC','Zum Einkauf','PlugZap',!Number.isFinite(state.total)):'')+
    connection+B('autoPlan',g.readyAC?'Kabelwege prüfen':'Alle Wege planen','Route',g.readyAC?'tertiary':'main')+
    (g.readyAC?B('reviewAC','AC · Übergabe · '+metres(state.net),'PlugZap','wirelink'):'')+
    (g.wireUndo?B('undoPlan','Vorherige Planung','Undo2','bare'):'')+
    B('rewire','Gerät neu platzieren','MapPin','bare')
  }
  if(g.activeCable!=null){
   const rig=A.installed?.rig
   const choices=rig?.bundled?rig.towers.map((tower,n)=>
    '<div class="row points"><b>'+(n+1)+'</b>'+tower.pv.map((_,j)=>{
     const id=tower.offset+j+1
     return B('spot:'+id,'PV '+(j+1),'','',g.cables.includes(id),portLabel(g,id))
    }).join('')+'</div>').join(''):points(device(g.dev).ports,'PV',Array.from({length:4},(_,i)=>g.cables.includes(i+1)))
   return H('Eingang wählen','Modul '+(g.activeCable+1)+' → '+device(g.dev).short)+choices+B('unpick','Modul wechseln','ArrowLeft','bare')
  }
  const body=g.readyAC&&g.planning?H('Kabelplanung','Prüfe die Wege und die Anschlussbelegung.'):g.readyAC?H('Netzseite übergeben','Eine Elektrofachkraft prüft den Anschluss im Spiel.'):
   H('Leitungen zuordnen','Wähle ein freies Modul und einen Eingang.')+points(n,'',g.cables)
  const links=g.cables.map((c,i)=>!c?'':'<div data-run="'+i+'">'+B('reviewDC:'+i,lineName(g,i,c)+' · '+metres(state.dc[i]),'','wirelink')+
    B('disconnect:'+i,'','X','',false,'Modul '+(i+1)+' trennen')+'</div>').join('')
  if(!free)return body+(g.readyAC?go('spot:AC','Übergabe bestätigen','PlugZap'):pair('Module verbunden',state.count+' / '+n))
  return body+(g.readyAC?pair('DC + AC',metres(state.total))+pair('AC · '+outletName(g.plan),routePrice(state.net)):pair('Module verbunden',state.count+' / '+n))+
   (g.readyAC?go('spot:AC',g.planning?'Zum Einkauf':'Übergabe bestätigen','PlugZap',!Number.isFinite(state.total)):'')+
   connection+B('autoPlan',g.readyAC?'Kabelwege optimieren':'Alle Wege planen','Route',g.readyAC?'tertiary':'tertiary nextWire')+
   (g.wireUndo?B('undoPlan',g.wireUndo.dev?(g.wireUndo.dev!==g.dev?'Vorheriges Gerät':'Voriger Standort'):'Vorherige Leitungen','Undo2','bare'):'')+
   '<div class="circuits">'+links+(g.readyAC?'<div>'+B('reviewAC','AC · Übergabe · '+metres(state.net),'PlugZap','wirelink')+'</div>':'')+'</div>'+
   B('rewire','Gerät neu platzieren','MapPin','bare')
 }
 function proposal(g){
  const a=w.proposal
  if(!a)return H('Route blockiert','Verschiebe das Gerät oder prüfe die Umgebung.')+B('backPlan','Zurück','ArrowLeft')
  const {was,after,plan,saved,changes}=a
  const before=was.complete?metres(was.total):was.count+' / '+g.plan.count+' PV'
  const focused=g.lineFocus??null
  const hasOld=!!was.count&&(focused==null||focused==='ac'||!!g.cables[focused])
  const showOld=g.priorView&&hasOld
  const headers='<button type="button" data-do="compareOld" aria-pressed="'+!!showOld+'"'+(hasOld?'':' disabled')+'>Bisher</button>'+
   '<button type="button" data-do="compareNew" aria-pressed="'+!showOld+'">Vorschlag</button>'
  const state=showOld?was:after
  const cut=saved==null?null:distanceSaved(was.total,after.total)
  const same=cut!=null&&cut<=0
  const difference=showOld&&!was.complete?'Noch unvollständig':saved==null?'Alle Module geplant':same?'Kein kürzerer Vorschlag':metres(cut)+(showOld?' länger':' kürzer')
  if(state.junctions?.length){
   const title=was.count?'<div class="bankSwitch">'+headers+'</div>':'<span><span class="bankOffer">Vorschlag · </span>DC + AC</span>'
   return '<div class="bankWire bankPlan"><div class="bankTotal"><strong>'+(showOld?before:metres(after.total))+'</strong>'+title+
    '<small>'+(was.count?'DC + AC · Y am Modul · '+(same?'Kein kürzerer Weg':difference):'Y an den Modulen<span class="bankOffer"> · je 1 Hauptweg</span>')+'</small></div>'+
    bankTable(state,focused)+
    '<div class="bankActions">'+(same?go('backPlan','Zurück zur Anlage','ArrowLeft'):B('backPlan','Zurück','ArrowLeft','bare')+go('applyPlan','Übernehmen','Check'))+'</div></div>'
  }
  const table='<div class="runRow"><button type="button" class="viewAll" aria-label="Alle Leitungen anzeigen" data-do="focusRun:all" aria-pressed="'+(focused===null)+'">Alle</button>'+headers+'</div>'+
   [...plan.cables,'ac'].map((port,j)=>{
    const ac=port==='ac',original=g.cables[j],idx=ac?'ac':j
    const old=ac?was.net:was.dc[j],fresh=ac?after.net:after.dc[j]
    const portText=id=>A.installed?.rig?.bundled?portLabel(g,id).replace('Gerät ',''):portLabel(g,id)
    const label=ac?'AC':'M'+(j+1)+(w.loom.terminal(j)?' · '+(original&&original!==port?portText(original)+' → ':'')+portText(port):' → M'+(j+2))
    const hint=(ac?'AC-Leitung':'Modul '+(j+1))+' einzeln ansehen'
    return '<button type="button" data-do="focusRun:'+idx+'" aria-pressed="'+(idx===focused)+'" title="'+hint+'" class="runRow"><span><i></i>'+label+'</span><span>'+metres(old)+'</span><b>'+metres(fresh)+'</b></button>'
   }).join('')
  return '<div class="cableTotal"><small>'+(showOld?'Bisher':'Vorschlag')+(showOld&&!was.complete?'':' · DC + AC')+'</small><strong>'+(showOld?before:metres(after.total))+'</strong><span>'+difference+'</span></div>'+
    '<div class="lengths'+(showOld?' old':'')+'">'+table+'</div>'+
    (same?go('backPlan','Zurück zur Anlage','ArrowLeft'):'<div class="actionsPlan">'+B('backPlan','Zurück','ArrowLeft','bare')+go('applyPlan','Vorschlag übernehmen','Check')+'</div>')+
    '<small class="control">Kürzere Wege können Eingänge und Wegpunkte ändern. Je Verbindung ein Weg, ohne Kabelreserve oder Rückleiter.</small>'
 }
 function controls(k,v){
  const g=current(),p=g.plan,c=p.scenery?.[g.objectIndex],f=A.activeFace
  if(p.career&&!p.flow&&k!=='unpick'&&g.plotReturn!=='operation')return false
  switch(k){
   case 'houseEdit':case 'scenery':
    closeMenu()
    g.plotReturn=g.phase==='plan'?'plan':g.phase==='summary'?'summary':'layout'
    p.scenery??=[];g.objectIndex=p.scenery.length?Math.max(0,Math.min(p.scenery.length-1,g.objectIndex||0)):-1
    g.objectIndex=firstConflict(p,occupied(g))?.i??g.objectIndex
    g.plotHistory=[];g.plotView=g.plotReturn==='plan'?'plan':'street';g.orbitEdit=false
    phase('scenery',true);break
   case 'addProp':insert(g,v);break
   case 'copyProp':if(c)insert(g,c.kind,true);break
   case 'undoProp':{
    const previous=g.plotHistory?.pop()
    if(previous){p.facade=previous.facade;p.scenery=previous.scenery;g.objectIndex=previous.index;phase('scenery',true)}
    break
   }
   case 'deleteProp':
    if(!c)break
    remember();p.scenery.splice(g.objectIndex,1)
    g.objectIndex=Math.min(g.objectIndex,p.scenery.length-1)
    if(!p.scenery.length)g.plotView='street'
    phase('scenery',true);break
   case 'plotView':g.plotView=v;phase('scenery',true);break
   case 'otherStyle':if(c){remember();c.variant=(c.variant+1)%3;phase('scenery',true)}break
   case 'orbitEdit':g.orbitEdit=!g.orbitEdit;render();break
   case 'conflict':pick(firstConflict(p,occupied(g))?.i);break
   case 'freeSpot':{
    if(!c||!A.plotIssue())break
    const index=g.objectIndex,spot=nearbySpace(p,index,occupied(g),a=>A.allowsObject(a,index))
    if(!spot){sound('reject');return tell('Kein freier Platz gefunden. Größe oder Position ändern.')}
    sound('seat')
    remember();p.scenery[index]=spot
    const moved=Math.hypot(c.x-spot.x,c.y-spot.y,c.z-spot.z)
    phase('scenery',true)
    tell(props[c.kind].label+' um '+metres(moved)+' verschoben.',true)
    break
   }
   case 'plotHouse':case 'finishPlot':
    if(k==='finishPlot'){
     const issue=firstConflict(p,occupied(g))
     if(issue)return pick(issue.i)
     if(A.plotIssue())return tell(A.plotIssue())
    }
    g.plotHistory=[];g.orbitEdit=false
    if(g.plotReturn==='plan'){
     if(!g.adjusting)p.layout=regular(p)
     g.specs=k==='finishPlot'
     delete g.plotReturn
     phase('plan',true)
    }else if(g.plotReturn==='summary'){
     // A scenery preview does not pay a second commissioning reward.
     g.result=reward(g.sandbox,g)
     if(g.sandbox)g.sandbox.park.config=config(g)
     phase('summary',true)
    }else phase('layout',true)
    break
   case 'findShort':optimizeLocation();break
   case 'compareFaces':compareSurfaces();break
   case 'rankFace':previewSurface(v);break
   case 'scanFace':g.scanFace=!g.scanFace;g.orbitEdit=false;phase('deviceXY',true);break
   case 'custom':
    g.scanFace=false;g.studyPrevious=null
    A.chooseFace(g.custom?.face||'ground')
    g.detailUnit=false;g.orbitEdit=false;phase('deviceXY',true);break
   case 'detailUnit':g.detailUnit=!g.detailUnit;phase('deviceXY',true);break
   case 'dshift':case 'objShift':{
    if(!f)break
    const unit=k==='dshift'
    if(!unit&&!c)break
    const [u,h]=uv(f,unit?g.custom:c)
    const x=u+[-.1,0,0,.1][+v],y=h+[0,.1,-.1,0][+v]
    if(unit&&g.scanFace)break
    if(unit)A.shiftDevice(x,y)
    else{remember();A.shiftObject(x,y)}
    w.follow();checkpoint();break
   }
   case 'useXY':
    if(A.fieldIssue()){sound('reject');return tell(A.fieldIssue())}
    sound('seat')
    g.wireUndo=g.moveFrom||null;g.moveFrom=null
    if(g.studyPrevious){
     const result=w.study.model(g.custom).optimize()
     if(result){
      if(!g.studyPrevious.blocked)g.wireUndo??={...snapshotDevice(g),loc:3,custom:{...g.studyPrevious.anchor}}
      attachInfo(g,result.plan)
     }
     g.studyPrevious=null
    }
    g.loc=3;g.orbitEdit=false;phase('wire',true);break
   case 'backPlace':g.loc=null;phase('place');break
   case 'backPort':
    if(isAC(g)||g.cables[g.activeCable])g.activeCable=null
    g.pendingPort=null;g.floorView=false;g.routeBends=[];phase('wire',true);break
   case 'viewLine':g.orbitEdit=false;g.floorView=!g.floorView;phase('route',true);break
   case 'undoBend':g.routeBends.pop();w.updateRoute();checkpoint();break
   case 'shorten':
    if(g.autoMeters!=null&&(g.lineMeters==null||g.autoMeters+.005<g.lineMeters)){
     const diff=distanceSaved(g.lineMeters||0,g.autoMeters)
     g.routeX=null;g.routeBends=[];g.floorView=false
     phase('route',true)
     tell(diff>0?metres(diff)+' kürzer.':'Neuer Verlauf.',true)
    }
    break
   case 'reviewAC':case 'reviewDC':{
    const ac=k==='reviewAC',i=ac?'ac':+v
    g.activeCable=i;g.pendingPort=ac?null:g.cables[i]
    g.routeX=(ac?g.acTrack:g.tracks?.[i])??null
    g.routeBends=((ac?g.acBends:g.bends?.[i])||[]).map(b=>({...b}))
    g.floorView=false;g.pinFace=ac?'wall':'ground';g.orbitEdit=false
    if(!A.faces[g.pinFace])g.pinFace='ground'
    phase('route',true);break
   }
   case 'autoPlan':g.priorView=false;g.lineFocus=null;phase('wirePlan',true);break
   case 'focusRun':case 'compareOld':case 'compareNew':{
    if(g.phase!=='wirePlan'||!w.proposal)break
    const scroll=ui.querySelector('.design').scrollTop
    const old=g.lineFocus??null
    if(k==='focusRun'){
     const idx=v==='all'?null:v==='ac'?'ac':Number(v)
     g.lineFocus=idx===old?null:idx
     if(g.lineFocus!=null&&g.lineFocus!=='ac'&&!g.cables[g.lineFocus])g.priorView=false
    }else g.priorView=k==='compareOld'
    w.compare(old!==(g.lineFocus??null))
    render();checkpoint()
    ui.querySelector('.design').scrollTop=scroll
    id(k+(v==null?'':':'+v))?.focus({preventScroll:true})
    break
   }
   case 'backPlan':phase('wire',true);break
   case 'applyPlan':{
    if(!w.proposal)break
    const {plan,saved,was,after}=w.proposal
    g.wireUndo=saveWires(g)
    attachInfo(g,plan);sound('plug');phase('wire',true)
    tell(saved==null?'Alle Eingänge zugeordnet.':metres(distanceSaved(was.total,after.total))+' kürzer.',true);break
   }
   case 'undoPlan':if(g.wireUndo){
    const prev=g.wireUndo
    if(prev.dev){
     const d=installedDevice({...g,...prev})
     const point=prev.loc===3?prev.custom:fixedAnchor(p,A.faces,prev.loc,d)
     const issue=point?placementIssue(p,point,d,footprint,A.faces):'Fläche erneut wählen.'
     if(issue){
      tell('Früherer Standort belegt. '+issue)
      break
     }
    }
    attachInfo(g,prev);g.wireUndo=null;phase('wire',true)
   }break
   default:return false
  }
  return true
 }
 function change(el){
  const g=current(),p=g.plan,c=p.scenery?.[g.objectIndex]
  const f=A.activeFace,field=el.dataset.world,what=el.dataset.ui
  const zone=c?.kind==='zone',key=zone?el.dataset.zone:el.dataset.fixture
  if((zone||isFixture(c))&&f&&(key==='w'||key==='d')){
   const current=zone?c[key]:fixtureSize(c)[key]
   if(!el.value||!el.checkValidity()){
    el.value=current.toFixed(2)
    return tell('Maß zwischen '+num(zone?.1:fixtureRange.min,2)+' und '+num(zone?zoneSize(f)[key]:fixtureRange.max,2)+' m wählen.')
   }
   if(Math.abs(el.valueAsNumber-current)<1e-8)return
   remember()
   c[key]=el.valueAsNumber
   el.value=c[key].toFixed(2)
   A.shiftObject(...uv(f,c))
   checkpoint()
   return
  }
  if(field&&f){
   const unit=g.phase==='deviceXY',pos=unit?g.custom:c
   if(!pos||!Number.isFinite(el.valueAsNumber))return render()
   const [u,v]=uv(f,pos),n=el.valueAsNumber,dx=field==='u'?n/100:u,dy=field==='v'?n/100-(isWall(f)?f.origin.y:0):v
   const yaw=field==='yaw'?changeDegrees(Math.round(n)):pos.yaw
   if(unit)A.shiftDevice(dx,dy,yaw)
   else {remember();c.yaw=yaw;A.shiftObject(dx,dy)}
   const z=unit?g.custom:p.scenery[g.objectIndex]
   const [a,b]=uv(f,z)
   el.value=field==='yaw'?z.yaw:Math.round((field==='u'?a:isWall(f)?z.y:b)*1000)/10
   w.follow();checkpoint();return
  }
  if(what==='facade'&&g.phase==='scenery'&&['putz','klinker','holz'].includes(el.value)){
   remember();p.facade=el.value
   w.cladding(p.facade)
   lock('undoProp',false);checkpoint()
  }
  if(what==='object')pick(+el.value)
  if(what==='roofSide'&&c)insert(g,c.kind,false,el.value)
  if(what==='face'){g.scanFace=false;g.studyPrevious=null;A.chooseFace(el.value);g.orbitEdit=false;phase('deviceXY',true)}
  if(what==='pinFace'){g.pinFace=el.value;g.orbitEdit=false;phase('route',true)}
  if((what==='scale'||what==='height')&&c){
   delete el.dataset.drag
   A.updatePlot()
   checkpoint()
  }
 }
 function input(el){
  const g=current()
  if(g.phase==='scenery'&&['scale','height'].includes(el.dataset.ui)){
   const c=g.plan.scenery?.[g.objectIndex]
   if(!c)return
   if(!el.dataset.drag){remember();el.dataset.drag='1'}
   if(el.dataset.ui==='height')c.height=el.valueAsNumber
   else{
    if(!props[c.kind].roof)c.height??=heightRange(c).value
    if(isTree(c))c.crownOnly=true
    c.scale=el.valueAsNumber
   }
   A.shiftObject(...uv(A.activeFace,c))
   checkpoint()
  }
 }
 // Keep the game-owned controls (including their data attributes and listeners).
 // Folding is local to this view and never writes an extra field to a save.
 function buildPanel(g){
  if(g.phase==='operation'||g.swapLocation||g.phase==='scenery'&&g.plotReturn!=='layout')return
  const panel=ui.querySelector(':scope > :is(.dock.task,.dock.quote,.dock.unload,.cinema,.dispatch,.cableStation,.meterGuide)')
  if(!panel)return
  panel.classList.add('buildHud')
  if(g.phase==='order'){
   const cart=panel.querySelector('.cartRows')
   const review=document.createElement('div')
   review.className='buildReview'
   const balance=panel.querySelector(':scope > .amount')
   while(panel.firstElementChild&&panel.firstElementChild!==balance)review.append(panel.firstElementChild)
   panel.prepend(review)
   cart.setAttribute('role','region')
   cart.setAttribute('aria-label','Material und Mengen')
   cart.tabIndex=0
   const heading=review.querySelector('h2'),row=document.createElement('div')
   row.className='buildReviewTitle'
   heading.replaceWith(row)
   row.append(heading)
   const jump=document.createElement('button')
   jump.type='button'
   jump.innerHTML='Zur Liste'+I('ChevronDown')
   jump.onclick=()=>{
    cart.focus({preventScroll:true})
    cart.scrollIntoView({block:'start'})
   }
   row.append(jump)
  }
  const meter=panel.querySelector('.meterChoice')
  if(g.phase==='place'&&meter)id('custom')?.after(meter)
  const layout=g.phase==='layout'
  if(!layout&&!(g.phase==='route'||g.phase==='wire'&&!g.assemblyDevice))return
  const title=panel.querySelector(':scope > h2')
  if(!title)return
  const head=document.createElement('div')
  head.className='buildTitle'
  title.replaceWith(head)
  head.append(title)
  if(layout){
   const watts=g.plan.layout.reduce((sum,m)=>sum+mod(m.model).wp,0)
   head.insertAdjacentHTML('beforeend','<strong>'+num(watts)+' <small>Wp</small></strong>')
   const tools=document.createElement('div'),status=$('layoutMsg')
   tools.className='buildTools'
   status.setAttribute('role','status')
   while(head.nextElementSibling&&head.nextElementSibling!==status)tools.append(head.nextElementSibling)
   head.after(tools)
   if(meter)tools.append(meter)
  }
  const fold=document.createElement('button')
  fold.type='button'
  fold.className='buildFold'
  fold.innerHTML=I('ChevronDown')
  const toggle=closed=>{
   panel.classList.toggle('buildFolded',closed)
   fold.setAttribute('aria-expanded',String(!closed))
   fold.setAttribute('aria-label',fold.title=closed?'Werkzeuge einblenden':'Werkzeuge ausblenden')
  }
  toggle(false)
  fold.onclick=()=>toggle(fold.getAttribute('aria-expanded')==='true')
  head.append(fold)
 }
 function update(g){
  cancelStudy();suggestions=null
  buildPanel(g)
  if(g.phase==='scenery'){
   g.refreshPlot=plotRefresh;g.pickObject=pick;g.rememberPlot=remember;plotRefresh()
  }
  if(g.phase==='deviceXY'){g.chooseSurface=chooseSurface;g.previewFace=previewFace;g.refreshField=deviceRefresh;deviceRefresh()}
  if(g.phase==='route'){g.refreshRoute=routeRefresh;routeRefresh()}
 }
 return {plotCard,deviceCard,wiringCard,branchCard,controls,change,input,update}
}
