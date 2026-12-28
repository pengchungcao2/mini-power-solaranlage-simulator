import {panel as roomPanel,editHome,display as showStatus} from './home-editor.js'
import {sourceText} from './languages.js'
import {installedActions} from './material-list.js'
import {maxSiteWarning} from './retrofit-layout.js'
import {enterHome} from './room-plan.js'
import {liveMeter,newOperation,toggleAppliance,operationYear,resetOperation} from './operation.js'
import {eventAction,eventControls,labels} from './run-events.js'
import {operationApp,backupText,backupSocketHint} from './operation-app.js'
import './operation-app.css'
import {byID as $,config,num} from './rules.js'
import './monitor.css'
import {investmentCents,operationEconomics} from './economics.js'
import {applianceFigures,operationFigures,paintOperation} from './economics-ui.js'
import './weather-view.css'
import {weatherPreview} from './weather-view.js'
import {trialRemaining,weatherTrial} from './weather-scenarios.js'
import {startMonth,stopMonth,runMonthFrame} from './run-month.js'
import {runControls} from './run-camera.js'
import {downloadReport} from './operation-report.js'
import {tigoCard,tigoAction} from './tigo-ui.js'
import './tigo.css'
const cleared={hail:'Hagel vorbei · Diesmal keine Schäden.',snow:'Schnee geschmolzen · Leistung wieder normal.',fog:'Nebel verzogen · Leistung wieder normal.',shade:'Schatten gewichen · Leistung wieder normal.'}
const two=n=>String(n).padStart(2,'0')
const time=m=>two(Math.floor(m/60))+':'+two(m%60)
const value=(id,n)=>{const el=$(id);if(el&&sourceText(el)!==n)el.textContent=n}
const energy=v=>num(v,2)+' kWh',power=v=>num(v)+' W'
// The household meter advances in simulated minutes per real second.
const speeds=[[1,'1 min/s'],[30,'30 min/s'],[90,'90 min/s'],[180,'10.800×'],[360,'6 h/s'],[600,'36.000×'],
 [1440,'1 Tag/s'],[1800,'108.000×'],[6000,'360.000×'],[10080,'7 Tage/s'],[180000,'10.800.000×']]
export function makeMonitor({current,w,B,I,ico,H,badge,phase,render,save,tell,sound}){
 const preview=weatherPreview()
 const app=operationApp(I)
 let economics=null
 let g,s,base,meter,elapsed=0,moduleScroll=0,railScroll=0,editStart=false
 function load(){
  app.reset()
  g=current();base={...config(g),...g.settings}
  s=g.operation??=newOperation(base,'civil')
  enterHome(s,g.plan)
  meter=liveMeter(base,s,investmentCents(g));elapsed=0;editStart=false
 }
 function card(){
  if(current()!==g)load()
  if(app.isOpen())return app.card(g,base)
  if(editStart){
   const start=operationYear(s)+'-'+two(s.month+1)+'-'+two(s.date)+'T'+time(s.minute)
   return '<section class="dock run runStart">'+H('Startzeit ändern')+
    '<label>Datum und Uhrzeit<input type="datetime-local" id="runStartTime" min="1900-01-01T00:00" max="9998-12-31T23:59" value="'+start+'" step="60" required></label>'+
    (s.calendar==='civil'?'':'<small>Dieser ältere Spielstand rechnet mit 365 Tagen pro Jahr ohne den 29. Februar.</small>')+
    '<p>Alle Zähler und Ereignisse starten bei null. Anlage, Akkustand und Zeitpläne bleiben erhalten.</p>'+
    '<small role="alert" id="runStartError" hidden></small>'+
    B('monitor:applyStart','Ab hier neu starten','Repeat2','main')+
    B('monitor:cancelStart','Abbrechen','ArrowLeft','bare')+'</section>'
  }
  if(s.view==='modules')return tigoCard(g,meter.read().sample,{B,H,ico})
  const live='<div class="runLive"><span title="PV einschließlich direkter Speicherladung. Das AC-Limit gilt am Hausnetz.">PV '+(s.issues.length?'lokal ':'')+'<b id="runPV"></b></span><span>Last <b id="runLoad"></b></span>'+
   (base.kwh>0?'<span>Akku <b id="runBatteryPower"><span id="runDirection"></span><span id="runWatts"></span></b></span></div>'+
    '<div class="runStorage"><b id="runBattery"></b><meter id="runBatteryBar" aria-label="Akkustand" min="0" max="100" value="0"></meter>'+
    '<span id="runStored"></span></div>':'</div>')
  const events=eventControls(s,B)
  const weatherNote=s.notice?'<div class="runNotice">'+labels[s.notice.key]+' <b id="runSnow"></b></div>':''
  const phone=B('monitor:solar-app','Solar-App','Smartphone','oa-open')
  const links=(s.eventOpen?phone+events:'<div class="oa-links">'+phone+events+'</div>')+weatherNote
  const backup=s.fault==='outage'?'<div class="runNotice">'+(s.outageEnd?'Netzrückkehr nach 6 Spielstunden':'Manueller Netzausfall')+' · Restlaufzeit <b id="runTimeLeft"></b>'+
   (base.backupLimitW>0?'<small>'+backupSocketHint+'</small>':'')+
   '<small>Schätzung bei aktueller Last ohne Sonne. Fehlende Energie <b id="runLack"></b></small></div>':''
  if(s.monthRun){
   const run=s.monthRun
   return '<section class="dock run monthRun">'+H('Bis '+two(run.date)+'.'+two(run.month+1)+'. vorspulen')+
    '<div class="trow"><b id="runDate"></b><b id="runTime"></b></div>'+
    '<progress aria-label="Monat vorspulen" id="runProgress" max="'+(run.end-run.start)+'" value="0"></progress>'+
    live+backup+events+weatherNote+
    B('monitor:stopMonth','Hier anhalten','Pause')+'</section>'
  }
  const clock='<b id="runTime"></b><small id="runDate"></small>'
  const controls='<div class="runClock">'+ico('monitor:play',s.paused?'Play':'Pause',s.paused?'Fortsetzen':'Anhalten')+
   (s.view==='outside'?B('monitor:editStart',clock,'CalendarDays','runEdit',false,'Startzeit ändern'):'<div>'+clock+'</div>')+
   '<select aria-label="Tempo" data-run="speed">'+speeds.map(([n,v])=>'<option value="'+n+'" '+(n===s.speed?'selected':'')+'>'+v+'</option>').join('')+'</select></div>'
  const stat=(label,id)=>'<div><small>'+label+'</small><b id="run'+id+'"></b></div>'
  const grid='<div class="runReadings">'+stat('Selbst gedeckt','Used')+stat('Ersparnis bisher','Cash')+
   stat('Erzeugung','Ac')+stat('Netzbezug','Grid')+'</div>'
  const pick=(key,label,icon)=>B('monitor:'+key,label,icon,s.view===key?'sel':'')
   .replace('data-do=', 'aria-pressed="'+(s.view===key)+'" data-do=')
  const views='<div class="row runViews" role="group" aria-label="Ansicht">'+pick('outside','Anlage','PanelTop')+pick('inside','Haus','House')+pick('list','Geräte','Settings2')+(s.view==='inside'?ico('recenter','Focus','Raum zentrieren · F'):'')+'</div>'
  const devices=roomPanel(s,g.plan,applianceFigures(g))
  const outside=s.view==='outside'&&!g.demo&&!g.trial&&g.receipt
  economics=outside?operationEconomics(g):null
  const array=outside?'<small id="runArray">'+base.panels.length+(base.panels.length===1?' Modul':' Module')+' · '+num(base.panels.reduce((sum,p)=>sum+p.wp,0))+' Wp</small>':''
  const upgrade=outside&&s.fault!=='outage'?B('retrofit:open','Module &amp; Speicher nachrüsten','PanelTop','main',!!g.retrofit?.invalid).replace('data-do=', 'data-retrofit-open data-do='):''
  const project=s.view==='outside'?B('monitor:month','1 Monat vorspulen','CalendarDays'):''
  const tools=s.view==='outside'?'<div class="row runTools">'+B('monitor:modules','Module','PanelTop')+
   B('scenery','Umgebung','Trees','tertiary')+'</div>':''
  const warning=maxSiteWarning(g)
  return '<section class="dock run runDesk'+(s.view==='inside'?' indoor':'')+'">'+
   '<div class="trow runTop"><div>'+H('Dauerbetrieb')+array+'<small>Schätzung ab Start · Keine Messdaten</small></div>'+ico('monitor:exit','X',g.demo?'Zum Hauptmenü':'Zur Bilanz')+'</div>'+
   (warning?'<div class="runNotice" role="alert"><b>Alter Spielstand · Montage prüfen</b><small>'+warning+'</small></div>':'')+
   controls+live+backup+views+links+upgrade+tools+project+
   (s.view==='outside'?grid+operationFigures(economics)+installedActions(g)+preview.controls(g,'monitor'):'')+devices+
   (s.view==='outside'&&!g.demo?'<div class="row">'+B('labor','Testen','ChartNoAxesColumn','tertiary')+B('saves','Spielstände','Copy','tertiary')+'</div>':'')+
   (s.view==='outside'?B('monitor:report','Energiebericht als PDF','Download','tertiary'):'')+
   '<small>Strompreis im Spiel · '+num(base.rate*100,2)+' ct/kWh</small></section>'+
   (s.view==='outside'?runControls(w,B):'')
 }
 function paint(){
  if(!meter||!g||g.phase!=='operation')return
  const reading=meter.read(),{sample,net,factor}=reading
  const experiment=weatherTrial(s)
  w.daylight(sample,experiment?.weather??s.weather,preview.read(s,base.city))
  if(experiment){
   value('runWeatherTime',time(trialRemaining(s))+' h')
   value('runWeatherPv',power(net.pv))
  }
  if(s.view!=='outside'){
   const fraction=net.demand>0?Math.max(0,1-net.shortfall/net.demand):0
   showStatus(s,fraction)
   if(s.view==='inside')w.roomPower(fraction)
  }
  if(app.isOpen())return app.paint(g,base,net,v=>action('monitor','solar-'+v))
  value('runDate','Tag '+(s.days+1)+' · '+two(s.date)+'.'+two(s.month+1)+'.'+operationYear(s))
  if(s.monthRun&&$('runProgress'))$('runProgress').value=s.days*1440+s.minute-s.monthRun.start
  value('runTime',time(s.minute))
  value('runUsed',energy(s.used));value('runCash',num(s.used*base.rate,2)+' €')
  if(economics)paintOperation(economics,s,base.rate,value)
  value('runGrid',energy(s.grid));value('runAc',energy(s.ac))
  value('runLoad',power(net.demand))
  value('runPV',power(net.pv))
  if(base.kwh>0){
   const online=Number.isFinite(s.stored)
   const stored=Math.max(0,Math.min(base.kwh,s.stored)),soc=100*stored/base.kwh
   const flow=Math.round(net.charge-net.discharge),bar=$('runBatteryBar')
   value('runDirection',online?(flow>0?'lädt ':flow<0?'entlädt ':''):'')
   value('runWatts',online?power(Math.abs(flow)):'–')
   value('runBattery',online?num(soc)+' %':'–')
   value('runStored',(online?num(stored,3):'–')+' / '+num(base.kwh,3)+' kWh')
   if(bar){
    bar.style.visibility=online?'':'hidden'
    if(online&&bar.value!==soc)bar.value=soc
   }
  }
  if(s.fault==='outage'){
   value('runTimeLeft',backupText(reading))
   value('runLack',energy(s.shortfall))
  }
  value('runSnow',factor<1?'· '+num((1-factor)*100,1)+' % weniger':'')
 }
 function tick(dt){
  if(editStart)return
  if(meter&&s.monthRun){
   const day=s.days,last=s.events.at(-1),fault=s.fault,notice=s.notice
   runMonthFrame(s,meter)
   if(!s.monthRun||fault!==s.fault||notice!==s.notice||last!==s.events.at(-1)){render();save()}
   else{
    paint()
    if(day!==s.days&&s.days%7===0)save()
   }
   return
  }
  if(!meter||s.paused)return
  elapsed+=dt*s.speed
  if(elapsed<1)return
  const previous=s.days,oldHour=Math.floor(s.minute/60),testing=weatherTrial(s)
  const {updated,remaining}=meter.advanceFrame(elapsed)
  elapsed=remaining
  if(updated){
   render()
   // A shower can pass between two frames at seven simulated days per second.
   // Keep its outcome readable without slowing or pausing the clock.
   if(testing&&!weatherTrial(s))tell('24-Stunden-Test beendet. Das normale Wetter ist wieder aktiv.',true)
   else if(!s.notice&&s.events.length){
    const summary=cleared[s.events[s.events.length-1].key]
    if(summary)tell(summary,true)
   }
  }else paint()
  const due=s.speed>=6000?Math.floor(previous/3)!==Math.floor(s.days/3):previous!==s.days||oldHour!==Math.floor(s.minute/60)
  if(updated||due)save()
 }
 function action(k,v,n){
  if(k==='monitor'&&v==='start'){
   load();phase('operation',true);return
  }
  if(current()!==g||g.phase!=='operation')return
  if(k==='monitor'&&v?.startsWith('solar-')){
   if(editStart||s.monthRun||s.retrofitting||g.retrofit?.order||g.retrofitScreen||s.view==='modules')return
   const effect=app.action(v.slice(6),g,base,meter)
   if(!effect)return
   // The live meter reads both reserve thresholds on each balance. Keep the
   // current solar curves and input focus while the player adjusts a slider.
   if(effect==='settings'&&v.startsWith('solar-reserve-')){
    Object.assign(base,g.settings)
    save()
    return
   }
   if(effect==='settings'){
    base={...config(g),...g.settings}
    meter=liveMeter(base,s,investmentCents(g))
   }
   if(effect==='play')elapsed%=1
   render()
   if(effect==='close')document.querySelector('[data-do="monitor:solar-app"]')?.focus({preventScroll:true})
   if(effect!=='render')save()
   return
  }
  if(app.isOpen())return
  if(editStart){
   if(k!=='monitor')return
   if(v==='cancelStart'){editStart=false;render();return}
   if(v==='applyStart'){
    const field=$('runStartTime')
    if(!field?.reportValidity())return
    const [year,month,date,hour,minute]=field.value.split(/[-T:]/).map(Number)
    if(!resetOperation(g,year,month,date,hour*60+minute)){
     const error=$('runStartError')
     error.hidden=false
     error.textContent=month===2&&date===29?'Bitte wähle den 28. Februar oder den 1. März.':'Bitte Datum und Uhrzeit prüfen.'
     return
    }
    load();render();save()
    tell('Zähler zurückgesetzt. Mit ▶ fortsetzen.',true)
   }
   return
  }
  if(k==='monitor'&&v==='editStart'){
   if(s.view==='outside'&&!s.phone&&!s.monthRun&&!s.retrofitting&&!g.retrofit?.order){
    editStart=true;render()
   }
   return
  }
  if(k==='monitor'&&v==='report'){
   if(s.view!=='outside'||s.phone||s.monthRun||g.retrofitScreen||g.retrofit?.order)return
   try{downloadReport(g);tell('Energiebericht als PDF erstellt.',true)}
   catch(error){console.error(error);tell('PDF konnte nicht erstellt werden. Bitte prüfe den Spielstand.')}
   return
  }
  if(k==='monitor'&&v?.startsWith('camera-')){
   if(s.view!=='outside'||s.phone||s.monthRun||g.retrofitScreen||g.retrofit?.order)return
   w.runCamera(v.slice(7))
   for(const btn of document.querySelectorAll('.runCamera [aria-pressed]')){
    btn.setAttribute('aria-pressed',String(btn.dataset.camera==='pan'?w.runPan:w.runView===btn.dataset.camera))
   }
   return
  }
  if(k==='monitor'&&v==='month'){
   if(startMonth(s)){elapsed=0;render();save()}
   return
  }
  if(k==='monitor'&&v==='stopMonth'){
   stopMonth(s);render();save();return
  }
  if(eventAction(s,k,v,()=>meter.read().net.pv)){
   const scroll=document.querySelector('.dock.run')?.scrollTop||0
   render();save()
   const rail=document.querySelector('.dock.run')
   if(rail)rail.scrollTop=scroll
   if(k==='service')tell(labels[v]+' · behoben',true)
   return
  }
  if(s.monthRun||k==='service')return
  if(k==='monitor'&&v==='modules'&&s.view==='outside'&&!s.phone&&!s.monthRun){
   moduleScroll=railScroll=0
   s.beforeModules=s.paused;s.paused=true;s.view='modules'
   return phase('operation',true)
  }
  if(s.view==='modules'){
   if(k!=='tigo')return
   if(!g.tigoReview){
    moduleScroll=document.querySelector('.tg-scroll')?.scrollTop||0
    railScroll=document.querySelector('.dock.run.tigo')?.scrollTop||0
   }
   const result=tigoAction(g,n||'tigo:'+v)
   if(result==='close'){
    s.paused=!!s.beforeModules;s.view='outside';delete s.beforeModules
    return phase('operation',true)
   }
   if(result==='installed'){load();phase('operation',true)}
   else render()
   const panel=document.querySelector('.dock.run.tigo'),rows=panel?.querySelector('.tg-scroll')
   if(g.tigoReview)panel?.querySelector('[data-do="tigo:install"]')?.scrollIntoView({block:'nearest'})
   else if(rows){rows.scrollTop=moduleScroll;panel.scrollTop=railScroll}
   return
  }
  if(k==='room'){
   if(s.phone)return
   if(v==='switch')toggleAppliance(s,s.focus)
   else{
    editHome(s,g.plan,v,n,tell,sound)
    // Keep native controls focused while tabbing between watts, hours and minutes.
    if(v==='from'||v==='to'||v==='kind'||v==='watts'){
     const target=$('roomEconomics')
     if(target)target.innerHTML=applianceFigures(g)
     paint();save();return
    }
    if(!['manual','clock','remove'].includes(v)){
     const sc=document.querySelector('.dock.run')?.scrollTop||0
     phase('operation',true)
     const rail=document.querySelector('.dock.run')
     if(rail)rail.scrollTop=sc
     return
    }
   }
  }else if(k==='appliance'){
   if(s.phone)return
   toggleAppliance(s,v)
   if(s.view==='inside'){s.focus=v;s.editor=''}
  }else if(k==='monitor'){
   const wasTesting=weatherTrial(s)
   if(preview.change(v)){
    const scroll=document.querySelector('.dock.run')?.scrollTop||0
    if(wasTesting!==weatherTrial(s))elapsed%=1
    render()
    const panel=document.querySelector('.dock.run')
    if(panel)panel.scrollTop=scroll
    panel?.querySelector('.weatherSwitch')?.scrollIntoView({block:'nearest'})
    return
   }
   if(v==='play'||v==='weather-start'&&wasTesting&&s.paused){s.paused=!s.paused;elapsed%=1}
   else if(v==='speed'&&speeds.some(([n0])=>n===n0)){s.speed=n;elapsed%=1}
   else if(['outside','inside','list'].includes(v)){
    s.view=v;s.editor='';return phase('operation',true)
   }
  }
  const scroll=document.querySelector('.dock.run')?.scrollTop||0
  render();save()
  const panel=document.querySelector('.dock.run')
  if(panel)panel.scrollTop=scroll
 }
 return {card,paint,tick,action,load}
}
