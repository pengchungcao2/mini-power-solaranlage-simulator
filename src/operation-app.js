import {eventControl} from './event-target.js'
import {sourceText} from './languages.js'
import {device,num} from './rules.js'
import {operationYear,operationYearDays,backupTarget,operatingReserve,backupEstimate} from './operation.js'
import {operationEconomics} from './economics.js'
import {readToday,readPeriod,yieldChange} from './operation-today.js'
import {incidentTypes,labels,startEvent,reportIncident} from './run-events.js'

const two=x=>String(x).padStart(2,'0')
const clock=t=>two(Math.floor(t/60)%24)+':'+two(t%60)
const kwh=x=>num(x,2)+' kWh',watts=x=>num(x)+' W'
const tabs=[['overview','Übersicht','House'],['day','Verlauf','ChartNoAxesColumn'],['device','Geräte','Settings2'],['service','Meldungen','Wrench']]
const modes=[
 ['auto','Eigenverbrauch','Überschüsse speichern und später nutzen.'],
 ['backup','Notstromreserve','Energie für einen Netzausfall zurückhalten.'],
 ['direct','Speicher pausieren','Nur Solarstrom und Netzstrom nutzen.']
]
const remote=s=>s.issues.find(k=>k!=='outage')
const act=name=>' data-do="monitor:solar-'+name+'"'
const val=key=>'<b data-solar-value="'+key+'"></b>'
const row=(label,key)=>'<div class="oa-row"><span>'+label+'</span>'+val(key)+'</div>'
const backupLabels={absent:'kein Speicher',paused:'Speicher pausiert',unknown:'–',idle:'Keine Last',
 overload:'0 min · Last zu hoch',reserve:'0 min · Schutzgrenze'}
export const backupSocketHint='Nur Geräte am Notstromanschluss · 3.500 W im Spiel'
export function backupText({runtime,backupReason}){
 if(backupReason)return backupLabels[backupReason]
 const mins=Math.floor(runtime*60)
 return mins?Math.floor(mins/60)+' h '+two(mins%60)+' min':'< 1 min'
}

// Original isometric symbols. The arrows run in the actual direction of
// each non-zero flow, with the grid and battery changing direction in place.
const art={
 pv:'<path d="M18 45h28M30 30v13" stroke="#7999b4" stroke-width="4"/><path d="M14 7h43l-8 30H5z" fill="#326aa2" stroke="#e0f6ff" stroke-width="2"/><path d="M25 7l-9 30m20-30-9 30M47 7l-9 30M11 17h43M8 27h43" fill="none" stroke="#83d7ff" stroke-width="1.5"/><path d="M6 38h43" stroke="#658bae" stroke-width="3"/>',
 bat:'<path d="M8 9L46 4l10 5v31L17 46l-9-5Z" fill="#8597a8"/><path d="M8 9L46 4l10 5-39 6Z" fill="#e6f4fb"/><path d="M17 15l39-6v31L17 46Z" fill="#b9d1df"/><path d="M24 20l25-4v17l-25 4Z" fill="#17344c"/><path d="M29 24v8m5-9v8m5-9v8" stroke="#63f2c5" stroke-width="3"/>',
 home:'<path d="M7 25l19-17 18 14v20l-18 5-19-5Z" fill="#d7edf0"/><path d="M27 27l28-6v19l-28 7Z" fill="#8faebc"/><path d="M2 26L21 6l24-3 15 18-33 7L19 15 7 28Z" fill="#5588b0"/><path d="M20 6l25-3 15 18-33 7-8-13Z" fill="#32526d"/><path d="M12 43V31l8 1v13" fill="#366081"/><path d="M33 31l7-1v8l-7 1Zm10-2 7-1v8l-7 1Z" fill="#ffda79"/>',
 grid:'<path d="M11 46h42M19 46l7-29 6-14 6 14 7 29M14 15h36l-16-5m-4 0-16 5m-4 9h44l-18-5m-8 0-18 5m13 4 19 14m-1-14L22 42m5-26 11 8m-1-8-11 8" stroke="#bed7f0" stroke-width="2.6" stroke-linejoin="round" fill="none"/><path d="M15 16v5m34-5v5M11 25v6m42-6v6" stroke="#97b1cb" stroke-width="3"/>'
}
function flow(storage,I){
 const node=(key,label,target)=>'<button class="oa-node oa-'+key+'"'+act(target)+'><svg viewBox="0 0 64 50" aria-hidden="true">'+art[key]+'</svg>'+
   '<span data-solar-value="'+key+'Title">'+label+'</span>'+val(key)+'</button>'
 const line=(key,d,x,y,rotation)=>'<g data-solar-line="'+key+'"><path d="'+d+'"/><path class="oa-stream" d="'+d+'"/>'+
  '<g transform="translate('+x+' '+y+') rotate('+rotation+')"><path class="oa-arrow" d="M-5-5L2 0l-7 5"/></g></g>'
 return '<div class="oa-flow'+(storage?'':' oa-direct')+'">'+
  '<svg class="oa-wires" viewBox="0 0 300 236" preserveAspectRatio="none" fill="none" aria-hidden="true">'+
   line('pv',storage?'M68 84V90Q68 106 86 106H137':'M150 80V103',storage?105:150,storage?106:91,storage?0:90)+
   (storage?line('bat','M163 106H214Q232 106 232 90V84',195,106,0):'')+
   line('home','M137 130H86Q68 130 68 146V153',105,130,180)+line('grid','M232 153V146Q232 130 214 130H163',195,130,180)+'</svg>'+
   '<span class="oa-hub">'+I('Zap')+'</span>'+
   node('pv','Solar','day')+(storage?node('bat','Speicher','adjust'):'')+
   node('home','Haus','day')+node('grid','Netz','day')+'</div>'
}
function offline(s,I){
 const cached=s.lastRemote?.[remote(s)]
 return '<div class="oa-gap">'+I('Link')+'<strong>'+labels[remote(s)]+'</strong>'+
  (cached?'<span>Letzter Abruf · Tag '+(Math.floor(cached.at/1440)+1)+' · '+clock(cached.at)+'</span><strong>'+watts(cached.watts)+' Solar</strong>':'')+
  '<p>Keine aktuellen App-Daten. Der lokale Zähler läuft weiter.</p><button class="oa-action"'+act('service')+'>Meldungen öffnen '+I('ArrowRight')+'</button></div>'
}
function overview(c,s,I){
 const battery=c.kwh>0
 return '<button class="oa-summary"'+act('day')+'><span>Solar heute'+val('today')+'</span><span>Ersparnis heute'+val('savings')+'</span>'+I('ChevronRight')+'</button>'+
  '<div class="oa-label"><strong>Energiefluss</strong>'+val('sample')+'</div>'+flow(battery,I)+
  (battery?'<button class="oa-storage"'+act('adjust')+'><span class="oa-row">'+I('BatteryCharging')+'<span>Ladestand</span>'+val('soc')+I('ChevronRight')+'</span>'+
   '<span class="oa-track"><span data-solar-fill></span></span><span class="oa-row">'+val('stored')+val('mode')+'</span></button>':'')+
  '<button class="oa-model"'+act('device')+'>'+I('Settings2')+'<span>'+device(c.id).short+'<small>'+c.panels.length+(c.panels.length===1?' Modul':' Module')+' · '+num(c.panels.reduce((a,p)=>a+p.wp,0))+' Wp</small></span>'+I('ChevronRight')+'</button>'
}
const ranges={today:'Heute',week:'7 Tage',month:'30 Tage',total:'Seit Start'}
const bins=period=>period==='week'?7:period==='month'?30:24
// Pointer capture can survive a rotation. Accept a deliberate move inside
// the relocated control, never a release carrying its old coordinates.
function touchFrame(element,drag,e){
 const rect=element.getBoundingClientRect()
 if(rect.left!==drag.frame.left||rect.width!==drag.frame.width){
  if(e.type!=='pointermove'||e.clientX<rect.left||e.clientX>rect.right||
     e.clientY<rect.top||e.clientY>rect.bottom)return null
  drag.frame=rect
  drag.offset=0
 }
 return rect
}
function wireChart(dialog,scrub,select){
 const bars=dialog.querySelector('.oa-bars'),cells=bars.querySelectorAll('[data-hour]'),last=cells.length-1
 const back=dialog.querySelector('[data-solar-back]'),next=dialog.querySelector('[data-solar-next]')
 back.onclick=()=>select(Math.max(0,scrub.valueAsNumber-1))
 next.onclick=()=>select(Math.min(last,scrub.valueAsNumber+1))
 dialog.querySelector('[data-solar-clear]').onclick=()=>select(null)
 scrub.oninput=()=>select(scrub.valueAsNumber)
 // A native range maps to the travel of its thumb, which does not match
 // narrow date columns. Sample the real column centres for taps and drags.
 let drag
 const center=el=>{const r=el.getBoundingClientRect();return r.left+r.width/2}
 function pick(e){
  if(!touchFrame(bars,drag,e)){drag=null;return}
  const first=center(cells[0]),pitch=(center(cells[last])-first)/last
  const index=Math.max(0,Math.min(last,Math.round((e.clientX-first)/pitch)))
  if(drag.index!==index){drag.index=index;select(index)}
 }
 bars.onpointerdown=e=>{
  if(!e.isPrimary||e.button!==0)return
  drag={id:e.pointerId,x:e.clientX,y:e.clientY,frame:bars.getBoundingClientRect()}
  bars.setPointerCapture(e.pointerId)
  if(e.pointerType==='mouse')pick(e)
 }
 bars.onpointermove=e=>{
  if(!drag||drag.id!==e.pointerId)return
  if(drag.index==null&&Math.abs(e.clientX-drag.x)<Math.max(4,Math.abs(e.clientY-drag.y)))return
  pick(e)
 }
 bars.onpointerup=e=>{
  if(!drag||drag.id!==e.pointerId)return
  if(drag.index!=null||Math.abs(e.clientY-drag.y)<9)pick(e)
  drag=null
 }
 bars.onpointercancel=bars.onlostpointercapture=()=>{drag=null}
}
function history(period,I){
 const length=bins(period),hourly=period==='today'
 const unit=hourly?'Stunde':'Tag'
 const chart='<div class="oa-label"><strong>Solarertrag · '+ranges[period]+'</strong>'+val('dayPV')+'</div>'+
  '<div class="oa-chart"><div class="oa-picker">'+
   '<button data-solar-back aria-label="'+unit+' zurück">'+I('ChevronLeft')+'</button>'+
   '<div>'+val('slot')+val('slotPV')+'</div>'+
   '<button data-solar-next aria-label="'+unit+' vor">'+I('ChevronRight')+'</button></div>'+
  '<div class="oa-bars" style="--bins:'+length+'">'+Array.from({length},(_,i)=>'<i data-hour="'+i+'"></i>').join('')+
  '<input type="range" min="0" max="'+(length-1)+'" value="0" data-solar-hour aria-label="'+(hourly?'Stunde im Tagesverlauf':'Tag im Zeitraum')+'"></div>'+
  '<div class="oa-axis">'+(hourly?'<span>0</span><span>6</span><span>12</span><span>18</span><span>24 h</span>':'<span>Vor '+(length-1)+' Tagen</span><span>Heute</span>')+'</div>'+
  '<div class="oa-delta" hidden><span data-solar-value="changeName"></span>'+val('change')+'</div></div>'
 return '<div class="oa-period">'+Object.entries(ranges).map(([id,name])=>'<button'+act(id)+' aria-pressed="'+(period===id)+'">'+name+'</button>').join('')+'</div>'+
  (period==='total'?'<div class="oa-label"><strong>Solarertrag</strong>'+val('dayPV')+'</div>':chart)+
  '<div class="oa-period-label"><small data-solar-value="interval"></small><button data-solar-clear hidden>Alle '+length+' Tage</button></div>'+
  '<div class="oa-ledger">'+row('Verbrauch','load')+row('Selbst gedeckt','used')+row('Netzbezug','buy')+
   row('Einspeisung','feed')+row('Stromkosten','bill')+row('Ersparnis','saved')+'</div>'
}
const reserveHint=(c,pct)=>c.mode==='backup'?
 'Bei Netzbetrieb bleiben '+num(Math.max(c.reserve*100,pct))+' %, bei Ausfall '+num(c.reserve*100)+' % reserviert.':
 'Begrenzt die Entladung. Der Ladestand ändert sich erst im Betrieb.'
// Touch browsers can discard short movements on a range. Keep a single
// preview gesture under the finger and commit once when it is released.
function wireReserve(slider){
 let drag
 const min=Number(slider.min),max=Number(slider.max)
 const cancel=e=>{
  if(drag?.id!==e.pointerId)return
  slider.value=drag.value
  drag=null;slider.oninput()
 }
 const move=e=>{
  if(drag?.id!==e.pointerId)return
  const rect=touchFrame(slider,drag,e)
  if(!rect||rect.width<=16)return cancel(e)
  const t=(e.clientX-rect.left-8-drag.offset)/(rect.width-16)
  const next=Math.round(min+(max-min)*Math.max(0,Math.min(1,t)))
  if(next!==slider.valueAsNumber){slider.value=next;slider.oninput()}
 }
 slider.onpointerdown=e=>{
  if(e.pointerType!=='touch'||!e.isPrimary||drag)return
  e.preventDefault()
  slider.setPointerCapture(e.pointerId)
  const rect=slider.getBoundingClientRect(),width=rect.width-16,left=rect.left+8
  const value=slider.valueAsNumber,dx=e.clientX-left-width*(value-min)/(max-min)
  drag={id:e.pointerId,value,frame:rect,offset:Math.abs(dx)<9?dx:0}
  move(e)
 }
 slider.onpointermove=move
 slider.onpointerup=e=>{
  if(drag?.id!==e.pointerId)return
  move(e)
  if(!drag)return
  const changed=drag.value!==slider.valueAsNumber
  drag=null
  if(changed)slider.onchange()
 }
 slider.onpointercancel=slider.onlostpointercapture=cancel
}
function apparatus(c,s,I){
 const has=c.kwh>0,backup=c.mode==='backup',percent=Math.round(100*(backup?backupTarget(c):c.reserve))
 const slider=backup?'Notstromreserve':'Mindestreserve'
 return '<div class="oa-label"><strong>Anlage</strong><span>'+num(c.watts)+' W AC</span></div>'+
  '<div class="oa-ledger"><strong>'+c.model+'</strong>'+row('Solarmodule','moduleTotal')+row('Wechselrichter','status')+
  (has?'<div class="oa-row oa-charge"><span>Ladestand</span><span>'+val('soc')+' · '+val('stored')+'</span></div>'+
   row(s.fault==='outage'?'Restlaufzeit':'Bei Netzausfall','backup')+
   '<small data-solar-value="backupBasis"></small>'+
   (c.backupLimitW>0?'<small>'+backupSocketHint+'</small>':''):'')+'</div>'+
  (has?'<div class="oa-label"><strong>Speicherbetrieb</strong></div><div class="oa-modes">'+
   modes.map(([key,title,desc])=>'<button'+act('mode-'+key)+' aria-pressed="'+(key===c.mode)+'"><span>'+title+'<small>'+desc+'</small></span>'+(key===c.mode?I('Check'):'')+'</button>').join('')+'</div>'+
   (c.mode==='direct'?'':'<div class="oa-reserve"><span class="oa-row">'+slider+'<output data-solar-pct>'+percent+' %</output></span>'+
    '<div class="oa-slider"><button data-solar-minus aria-label="'+slider+' um einen Prozentpunkt senken">−</button>'+
    '<input aria-label="'+slider+'" type="range" data-solar-reserve min="'+(backup?10:0)+'" max="'+(backup?90:100)+'" step="1" value="'+percent+'">'+
    '<button data-solar-plus aria-label="'+slider+' um einen Prozentpunkt erhöhen">+</button></div>'+
    '<small data-solar-hint>'+reserveHint(c,percent)+'</small></div>')+
   '<div class="oa-annual" data-solar-estimate role="status"><div><strong>Geschätzte Jahresersparnis</strong>'+
    '<small data-solar-comparison></small></div><b data-solar-annual></b></div>':'')
}
function messages(s,checked,I){
 const caseRows=s.issues.map(key=>{
  const c=incidentTypes[key],tested=checked===key
  return '<div class="oa-incident"><strong>'+c.title+'</strong><p>'+(tested?c.finding:c.symptom)+'</p>'+
   '<button class="oa-action"'+act((tested?'resolve-':'check-')+key)+'>'+(tested?c.action:c.check)+I(tested?'Check':'Scan')+'</button></div>'
 }).join('')
 const demo=Object.entries(incidentTypes).filter(([id])=>!s.issues.includes(id))
 return (caseRows||'<div class="oa-ok">'+I('ShieldCheck')+'<strong>Keine offenen Störungen</strong></div>')+
  (demo.length?'<details class="oa-exercise"><summary>Störung simulieren</summary><div>'+demo.map(([id,c])=>'<button'+act('issue-'+id)+'>'+c.name+'</button>').join('')+'</div></details>':'')+
  '<div class="oa-label"><strong>Verlauf</strong><span>'+s.resolved+' behoben</span></div>'+
  (s.events.length?'<div class="oa-ledger">'+s.events.slice().reverse().map(e=>'<div class="oa-row"><span>'+labels[e.key]+'</span><span>Tag '+e.day+'</span></div>').join('')+'</div>':'<small>Keine Einträge</small>')
}

export function operationApp(I){
 let tab='',hour=null,period='today',checked='',root=null,focus='',scroll=0
 let baseline=null,pending,adjust=false,selectionDay=null,currentLoad
 // Only storage controls can change a projection within one open session.
 // The model's own cache also handles unchanged inputs across sessions.
 const quotes=new Map()
 const reset=()=>{
  clearTimeout(pending);quotes.clear();baseline=null;adjust=false;selectionDay=null
  tab='';hour=null;period='today';checked='';root=null;focus='';scroll=0
 }
 const isOpen=()=>!!tab
 function card(g,config){
  const c={...config,id:g.dev},s=g.operation
  const body=tab==='service'?messages(s,checked,I):remote(s)?offline(s,I):
   tab==='overview'?overview(c,s,I):tab==='day'?history(period,I):apparatus(c,s,I)
  const alert=remote(s)||s.fault||s.notice?.key
  return '<dialog id="runSolar" data-solar-tab="'+tab+'" aria-label="Solar-App"><div class="oa-frame">'+
   '<div class="oa-head"><div><strong>Solar-App</strong><small>Mini Power · Simulation</small></div>'+
   '<button'+act('play')+' aria-label="'+(s.paused?'Fortsetzen':'Anhalten')+'">'+I(s.paused?'Play':'Pause')+'</button>'+
   '<button'+act('close')+' aria-label="App schließen">'+I('X')+'</button></div>'+
   '<div class="oa-state"><span data-solar-value="date"></span><span class="'+(alert?'oa-warning':'')+'">'+(remote(s)?'Offline':s.fault==='outage'?'Netzausfall':s.paused?'Pausiert':'Verbunden')+'</span></div>'+
   '<div class="oa-scroll">'+(alert&&tab!=='service'&&!remote(s)?'<button class="oa-banner"'+act('service')+'>'+labels[alert]+I('ChevronRight')+'</button>':'')+body+'</div>'+
   '<nav aria-label="Solar-App">'+tabs.map(([id,name,icon])=>'<button'+act(id)+' aria-pressed="'+(id===tab)+'">'+I(icon)+name+
   (id==='service'&&s.issues.length?'<b>'+s.issues.length+'</b>':'')+'</button>').join('')+'</nav></div></dialog>'
 }
 function action(v,g,c,meter){
  const s=g.operation
  if(v==='app'){
   if(!tab){
    reset();tab='overview'
    baseline={mode:c.mode,reserve:c.reserve,backupReserve:backupTarget(c)}
   }
   return 'render'
  }
  if(!tab)return
  if(v==='close'){reset();return 'close'}
  if(v==='adjust'){tab='device';adjust=true;return 'render'}
  const [key,id]=v.split('-')
  if(tabs.some(([id])=>id===v)){
   tab=v
   if(v==='day'){period='today';hour=null}
   checked=''
   return 'render'
  }
  if(Object.hasOwn(ranges,v)){period=v;hour=null;return 'render'}
  scroll=root?.querySelector('.oa-scroll')?.scrollTop||0
  if(v==='play'){s.paused=!s.paused;return 'play'}
  if(tab==='device'&&!remote(s)&&c.kwh>0){
   if(key==='mode'&&modes.some(([name])=>name===id)){
    g.settings={...g.settings,mode:id}
    adjust=true
   }
   else if(key==='reserve'&&c.mode!=='direct'&&/^([0-9]{1,2}|100)$/.test(id)){
    const backup=c.mode==='backup'
    if(backup&&(Number(id)<10||Number(id)>90))return
    g.settings={...g.settings,[backup?'backupReserve':'reserve']:Number(id)/100}
   }
   else return
   if(key==='mode')focus='[data-do="monitor:solar-'+v+'"]'
   return 'settings'
  }
  if(tab==='service'&&Object.hasOwn(incidentTypes,id)){
   if(key==='issue'&&startEvent(s,id,false,meter.read().net.pv)){checked='';scroll=0;return 'save'}
   if(!s.issues.includes(id))return
   if(key==='check'){checked=id;return 'render'}
   if(key==='resolve'&&checked===id&&reportIncident(s,id)){checked='';return 'save'}
  }
 }
 function estimate(dialog,g,c,pct){
  clearTimeout(pending)
  const amount=dialog.querySelector('[data-solar-annual]'),detail=dialog.querySelector('[data-solar-comparison]')
  if(!amount||!baseline)return
  const settings={mode:c.mode,reserve:c.reserve,backupReserve:backupTarget(c)}
  if(pct!=null)settings[c.mode==='backup'?'backupReserve':'reserve']=pct/100
  const key=x=>x.mode+'-'+operatingReserve(x)
  const quote=x=>{
   const id=key(x)
   if(!quotes.has(id)){
    const annual=operationEconomics({...g,settings:{...g.settings,...x}})?.annual
    quotes.set(id,Number.isFinite(annual)?Math.round(annual*100):null)
   }
   return quotes.get(id)
  }
  const update=()=>{
   if(!dialog.isConnected||root!==dialog||tab!=='device'||remote(g.operation))return
   const initial=quote(baseline),price=quote(settings)
   amount.textContent=price==null?'–':num(price/100,2)+' €'
   if(price==null)detail.textContent='Prognose nicht verfügbar'
   else if(g.operation.fault==='outage')detail.textContent='Modelljahr ohne Netzausfall'
   else if(initial==null||key(settings)===key(baseline))detail.textContent=operationYearDays({...g.operation.start,calendar:g.operation.calendar})+' Tage mit dieser Einstellung'
   else detail.textContent=(price>initial?'+':'')+num((price-initial)/100,2)+' € gegenüber App-Start'
  }
  if(quotes.has(key(settings))&&quotes.has(key(baseline)))return update()
  amount.textContent='…'
  detail.textContent='Wird berechnet'
  pending=setTimeout(update,160)
 }
 function paint(g,c,net,dispatch){
  const dialog=document.getElementById('runSolar')
  if(!dialog)return
  const s=g.operation
  currentLoad=net.demand
  function showBackup(slider){
   // A preview of the minimum reserve changes usable energy. Moving the
   // backup target alone cannot add charge to the battery.
   const minimum=c.mode==='auto'&&slider?slider.valueAsNumber/100:c.reserve
   text('backup',backupText(backupEstimate(c,s.stored,currentLoad,minimum)))
   text('backupBasis',Number.isFinite(currentLoad)?'Spielschätzung · Last jetzt '+watts(currentLoad)+', ohne PV':'Keine aktuellen Lastdaten')
  }
  if(root!==dialog){
   clearTimeout(pending)
   root=dialog
   root.addEventListener('keydown',e=>e.stopPropagation())
   root.addEventListener('cancel',e=>{e.preventDefault();dispatch('close')})
   root.addEventListener('click',e=>{if(e.target===dialog)dispatch('close')})
   const slider=root.querySelector('[data-solar-reserve]')
   if(tab==='device'&&!remote(s)&&c.kwh>0)estimate(dialog,g,c)
   if(slider){
    const minus=dialog.querySelector('[data-solar-minus]'),plus=dialog.querySelector('[data-solar-plus]')
    function limits(){
     minus.disabled=slider.valueAsNumber<=Number(slider.min)
     plus.disabled=slider.valueAsNumber>=Number(slider.max)
     slider.setAttribute('aria-valuetext',slider.value+' %')
    }
    limits()
    minus.onclick=()=>{slider.stepDown();slider.onchange()}
    plus.onclick=()=>{slider.stepUp();slider.onchange()}
    slider.oninput=()=>{
     limits()
     dialog.querySelector('[data-solar-pct]').textContent=slider.value+' %'
     dialog.querySelector('[data-solar-hint]').textContent=reserveHint(c,slider.valueAsNumber)
     showBackup(slider)
     estimate(dialog,g,c,slider.valueAsNumber)
    }
    slider.onchange=()=>{
     dispatch('reserve-'+slider.value)
     slider.oninput()
     const estimate=dialog.querySelector('[data-solar-estimate]')
     if(estimate.getBoundingClientRect().bottom>sheet.getBoundingClientRect().bottom)estimate.scrollIntoView({block:'nearest'})
    }
    wireReserve(slider)
   }
   const scrub=root.querySelector('[data-solar-hour]')
   if(scrub)wireChart(dialog,scrub,index=>{hour=index;selectionDay=s.days;historyValues()})
   let swipe
   const sheet=root.querySelector('.oa-scroll')
   sheet.addEventListener('touchstart',e=>{
    swipe=e.touches.length===1&&!eventControl(e,'input,label,.oa-chart,.oa-reserve')?e.touches[0]:null
   },{passive:true})
   sheet.addEventListener('touchend',e=>{
    if(!swipe)return
    const finger=e.changedTouches[0],dx=finger.clientX-swipe.clientX,dy=finger.clientY-swipe.clientY
    swipe=null
    if(Math.abs(dx)<55||Math.abs(dx)<Math.abs(dy)*1.6)return
    const next=tabs[tabs.findIndex(([id])=>tab===id)-Math.sign(dx)]
    if(next)dispatch(next[0])
   },{passive:true})
   root.showModal()
   const restore=focus&&root.querySelector(focus)
   if(restore)restore.focus({preventScroll:true})
   focus='';sheet.scrollTop=scroll;scroll=0
  }
  function text(key,value){
   const el=dialog.querySelector('[data-solar-value="'+key+'"]')
   if(el&&sourceText(el)!==value)el.textContent=value
  }
  function interval(d){return d.from?'Erfasst seit '+clock(d.from):'Seit Mitternacht'}
  function historyValues(){
   const all=period==='total',hourly=period==='today',length=bins(period)
   const d=all?s:hourly?readToday(s):readPeriod(s,length)
   const measured=all||d.measured||d.from===0
   // A selected date stays on that date while the live clock crosses midnight.
   if(hour!=null&&selectionDay!==s.days){
    hour=hourly?null:hour+selectionDay-s.days
    if(hour<0||hour>=length)hour=null
    selectionDay=s.days
   }
   const chosen=!hourly&&!all&&hour!=null
   const ledger=chosen?d.history[hour]:measured?d:null
   const stamp=day=>two(day.date)+'.'+two(day.month+1)+'.'
   text('interval',chosen?(ledger?'Bilanz · '+stamp(ledger)+(ledger.from?' ab '+clock(ledger.from):''):'Kein Eintrag'):
    all?'Seit Simulationsbeginn · Tag '+(s.days+1):hourly?'Heute · '+interval(d):
    'Erfasst an '+d.days+' von '+length+' Tagen'+(d.partial?' · teilweise':''))
   dialog.querySelector('[data-solar-clear]').hidden=!chosen
   text('dayPV',measured?kwh(d.ac):'–')
   for(const [key,field] of [['load','load'],['used','used'],['buy','grid'],['feed','feed']])text(key,ledger?kwh(ledger[field]):'–')
   text('bill',ledger?num(ledger.grid*c.rate,2)+' €':'–')
   text('saved',ledger?num(ledger.used*c.rate,2)+' €':'–')
   if(all)return
   const selected=hour??(hourly?Math.floor(Math.max(0,s.minute-1)/60):length-1)
   const values=hourly?d.hours:d.history.map(row=>row?.ac??0)
   const max=Math.max(.001,...values)
   const bars=dialog.querySelectorAll('[data-hour]')
   for(let i=0;i<bars.length;i++){
    const gap=hourly?(i*60>=s.minute||(i+1)*60<=d.from):!d.history[i]
    bars[i].className=(gap?'oa-blank':'')+(selected===i?' oa-now':'')
    bars[i].style.setProperty('--pv',100*values[i]/max+'%')
   }
   const a=Math.max(selected*60,d.from),b=Math.min((selected+1)*60,s.minute)
   const day=!hourly&&d.history[selected]
   const range=hourly?(a<b?clock(a)+' – '+clock(b):two(selected)+':00'):
    day?two(day.date)+'.'+two(day.month+1)+'.'+(day.from?' ab '+clock(day.from):''):selected===length-1?'Heute':selected===length-2?'Gestern':'Vor '+(length-1-selected)+' Tagen'
   const detail=(hourly?a<b:day)?num(values[selected],3)+' kWh':'Keine Daten'
   text('slot',range);text('slotPV',detail)
   dialog.querySelector('[data-solar-back]').disabled=selected===0
   dialog.querySelector('[data-solar-next]').disabled=selected===length-1
   const weekly=period==='week'&&!chosen
   const change=chosen?(ledger?yieldChange(s,1,ledger.day):null):period==='month'?null:yieldChange(s,weekly?7:1)
   const delta=dialog.querySelector('.oa-delta')
   delta.hidden=!change
   if(change){
    const diff=Math.round(change.difference*100)/100
    text('changeName',weekly?'7 Tage bis gestern zur Vorwoche':(chosen?stamp(ledger):'Gestern')+' zum Vortag')
    text('change',(diff>0?'+':'')+kwh(diff||0))
   }
   const scrub=dialog.querySelector('[data-solar-hour]')
   scrub.value=selected;scrub.setAttribute('aria-valuetext',range+' · '+detail)
  }
  text('date',two(s.date)+'.'+two(s.month+1)+'.'+operationYear(s)+' · '+clock(s.minute))
  if(remote(s)||tab==='service')return
  if(tab==='day')return historyValues()
  const battery=net.charge-net.discharge,grid=net.grid-net.feed
  if(c.kwh>0){
   const pct=Math.min(100,Math.max(0,s.stored*100/c.kwh))
   text('stored',num(s.stored,3)+' / '+num(c.kwh,3)+' kWh')
   text('soc',num(pct)+' %')
   const fill=root.querySelector('[data-solar-fill]')
   if(fill)fill.style.width=pct+'%'
  }
  if(tab==='device'){
   if(c.kwh>0)showBackup(dialog.querySelector('[data-solar-reserve]'))
   text('moduleTotal',c.panels.length+' · '+num(c.panels.reduce((sum,p)=>sum+p.wp,0))+' Wp')
   text('status',s.fault==='outage'?'Netzausfall':net.pv>0?'In Betrieb':'Bereit')
   // The live load and duration can wrap. Scroll only after those rows have
   // their final height so the estimate stays above the navigation.
   if(adjust){
    adjust=false
    const sheet=dialog.querySelector('.oa-scroll'),amount=dialog.querySelector('[data-solar-estimate]')
    if(amount&&amount.getBoundingClientRect().bottom>sheet.getBoundingClientRect().bottom)sheet.scrollTop=sheet.scrollHeight
   }
   return
  }
  const d=readToday(s),measured=d.measured||d.from===0
  text('today',measured?kwh(d.ac):'–');text('savings',measured?num(d.used*c.rate,2)+' €':'–')
  text('sample',interval(d))
  text('mode',modes.find(([id])=>id===c.mode)?.[1]||'')
  text('batTitle',battery>.5?'Laden':battery<-.5?'Entladen':'Speicher')
  text('homeTitle',net.shortfall>.5?'Versorgt':'Haus')
  text('gridTitle',s.fault==='outage'?'Netz aus':grid>.5?'Netzbezug':grid<-.5?'Einspeisung':'Netz')
  for(const [key,n] of [['pv',net.pv],['home',net.demand-net.shortfall],['grid',grid],['bat',battery]]){
   const line=root.querySelector('[data-solar-line="'+key+'"]')
   if(!line)continue
   text(key,watts(Math.abs(n)))
   const dir=Math.abs(n)<.5?'idle':n<0?'back':'on'
   if(line.dataset.dir!==dir)line.dataset.dir=dir
  }
 }
 return {card,action,paint,isOpen,reset}
}
