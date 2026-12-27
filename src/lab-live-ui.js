import {eventControl} from './event-target.js'
import {settingsButton} from './settings-session.js'
import {supplierLinks} from './material-list.js'
import {sourceText} from './languages.js'
import {upgradeOverview,upgradeLabel,upgradeHeadline} from './lab-upgrade.js'
import {labSpeeds} from './lab-project.js'
import {weatherOptions} from './weather-scenarios.js'
import {siteSelect,sitePicker,siteDetails} from './weather-site-ui.js'
import {observedWeatherFor} from './lab-weather.js'
import {acButton,wireAC} from './lab-ac-panel.js'
import {loadButton,wireLoads} from './lab-load-panel.js'
// The simulation owns the clock and the three variants. Updating a reading
// leaves both the shared canvas and native selection controls in place.
const esc=x=>String(x??'').replace(/[<>"'&]/g,k=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[k]))
const formats=[0,1,2,3].map(d=>new Intl.NumberFormat('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}))
const n=(x,d=0)=>Number.isFinite(x)?formats[d].format(x):'–'
const two=x=>String(x).padStart(2,'0')
const localStart=({year,month,date,minute})=>year+'-'+two(month)+'-'+two(date)+'T'+two(Math.floor(minute/60))+':'+two(minute%60)
const ink=['#82cfff','#ffcf52','#69edc6']
const daySteps=[[1,'1 Tag'],[3,'3 Tage'],[5,'5 Tage'],[7,'7 Tage']]
const jumps=[...daySteps,['month','1 Monat'],['year','1 Jahr']]
const periods=[...daySteps,[30,'30 Tage'],[365,'1 Jahr']]
const shortDate=({year,month,date})=>two(date)+'.'+two(month)+'.'+year
const cameras=[['installation','Anlage'],['house','Haus'],['panels','Module'],['battery','Technik'],['home','Innen']]
const devices=[['inv','Wechselrichter'],['bat','Batterie'],['pack','Zusatzakku']]
const ids='ABC'
const write=(node,x)=>{if(sourceText(node)!==x)node.textContent=x}
const path={
 play:'M7 4L20 12 7 20Z',pause:'M7 5V19M17 5V19',
 reset:'M3 5v6h6M3 11a9 9 0 1 1 2 7',
 finish:'M4 5l11 7-11 7ZM19 5v14',back:'M14 5l-7 7 7 7',
 advanced:'M3 7h3m5 0h10M3 17h10m5 0h3M6 4v6h5V4ZM13 14v6h5v-6Z'
}
const icon=key=>'<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="'+path[key]+'"/></svg>'
function optionList(live,i,key){
 const current=key==='pack'?live.lanes[i].pack.value:live.lanes[i].rig[key]??''
 const groups=new Map()
 for(const {id,name,disabled,group} of live.options(i,key)){
  if(!groups.has(group))groups.set(group,[])
  groups.get(group).push('<option value="'+esc(id)+'"'+(id===current?' selected':'')+(disabled?' disabled':'')+'>'+esc(name)+'</option>')
 }
 return [...groups].map(([label,rows])=>label?'<optgroup label="'+esc(label)+'">'+rows.join('')+'</optgroup>':rows.join('')).join('')
}
function towerControls(panel,menu,i,index=0){
 if(!panel)return
 panel.hidden=!menu.towers
 if(panel.hidden){panel.open=false;panel.replaceChildren();return}
 if(!menu.towers[index])index=0
 const tower=menu.towers[index],label='Anlage '+ids[i]+', Turm '
 panel.dataset.active=index
 panel.innerHTML='<summary><span>Zusatzakkus · '+menu.count+'</span><b>'+esc(menu.total)+'</b></summary>'+
  '<div class="lv-tower-tabs" role="group" aria-label="Turm wählen · '+ids[i]+'">'+
  menu.towers.map((t,j)=>'<button type="button" data-tower="'+j+'" aria-pressed="'+(j===index)+'" aria-label="'+
   label+(j+1)+' · '+esc(t.name)+' · '+esc(t.capacity)+'">'+(j+1)+'</button>').join('')+'</div>'+
  '<div class="lv-head"><b>Turm '+(index+1)+' · '+esc(tower.name)+'</b><span>'+esc(tower.capacity)+'</span></div>'+
  tower.rows.map(row=>'<label>'+esc(row.name)+'<select data-pack-model="'+row.id+'" aria-label="'+label+(index+1)+', '+esc(row.name)+'"'+
   (row.items.length===1?' disabled':'')+'>'+row.items.map(({id,name})=>
    '<option value="'+id+'"'+(id===row.value?' selected':'')+'>'+name+'</option>').join('')+'</select></label>').join('')+
  (menu.changed?'<button type="button" data-tower-reset aria-label="Zusatzakkus in Anlage '+ids[i]+' zurücksetzen">Wie zuvor</button>':'')
}
// Short labels distinguish families on a phone. Opening the native chooser
// always reveals the full model names, including the manufacturer's suffix.
const compact=name=>name.replace(/ \([^)]*\)$/,'')
 .replace(/^Integriert · CONOW /,'Int. ')
 .replace(/^Integriert · Indevolt SolidFlex 3000 Hybrid Pro$/,'Int. SolidFlex 3000 Pro')
 .replace(/^Indevolt SolidFlex 3000 Hybrid Pro$/,'Indevolt 3000 Pro')
 .replace(/^Integriert · Jackery HomePower 2000 Ultra$/,'Int. HP 2000 Ultra')
 .replace(/^Jackery HomePower 2000 Ultra$/,'Jackery 2000 Ultra')
 .replace(/^Integriert · priwatt Avocado Orbit M · Fox ESS$/,'Int. Orbit M')
 .replace(/^priwatt Avocado Orbit M · Fox ESS$/,'priwatt Orbit M')
 .replace(/^Integriert · Anker SOLIX Solarbank /,'Integriert SB ')
 .replace(/^Integriert · EcoFlow STREAM /,'Int. STREAM ')
 .replace(/^Hoymiles (HiFlow (Pro )?)?/,'')
 .replace(/^Anker SOLIX Solarbank /,'Anker SB ')
 .replace(/ E[0-9]+ Pro/,' Pro')
 .replace(/^EcoFlow STREAM /,'STREAM ')
 .replace(/^Zendure SolarFlow /,'SolarFlow ')
function reserveLabel(lane){
 if(!lane.capacity||lane.error)return 'Ladestand'
 return lane.p.storageMode==='direct'?'Pausiert':'Reserve '+n(lane.locked,2)+' kWh'
}
const basis=live=>live.operating?(live.civil?'Dauerbetrieb · Minutenwerte':'Dauerbetrieb · 365-Tage-Zyklus'):'Labor · 5-Minuten-Werte'
function laneView(live,i){
 const change=live.upgrade?'':devices.map(([key,label])=>'<label>'+label+'<span class="lv-picker"><span class="lv-selected" aria-hidden="true"></span>'+
  '<select data-live-rig="'+key+'" aria-label="'+label+' '+ids[i]+'">'+optionList(live,i,key)+'</select></span></label>').join('')
 return '<section class="v-cell" data-slot="'+i+'" style="--v:'+ink[i]+'" aria-label="Anlage '+ids[i]+'">'+
  '<div class="v-field" tabindex="0" role="group" aria-label="3D-Ansicht '+ids[i]+'"><div class="v-pins"></div>'+
   '<b class="lv-letter">'+(live.upgrade?(i?'Nach Ausbau':'Vorher'):ids[i])+'</b></div>'+
   (live.upgrade?upgradeLabel(live.lanes[i],i,esc):acButton+'<div class="lv-spec">'+change+'</div><details class="lv-towers" hidden></details>')+
  '<div class="lv-error" role="alert" hidden></div>'+
  '<div class="lv-energy"><div>Leistung<b data-val="watts"></b></div><div>Erzeugt<b data-val="kWh"></b></div>'+
   (live.upgrade?'':'<div>Verbrauch<b data-val="load"></b></div>')+'</div>'+
  '<div class="lv-battery"><div><span data-val="reserve">'+reserveLabel(live.lanes[i])+'</span><strong data-val="soc"></strong></div>'+
   '<meter data-val="level" aria-label="Ladestand '+ids[i]+'" min="0" max="100" value="0"></meter>'+
   '<small data-val="stored"></small></div>'+
  '<div class="lv-money"><span data-val="savingLabel">Ersparnis</span><strong data-val="euros"></strong></div>'+
  '<div class="lv-difference"><span>'+(live.upgrade?(i?'Mehrersparnis':'Zeitraum'):i?'Gegenüber A':'Referenz A')+'</span><b data-val="difference"></b></div></section>'
}
const weatherItems=(city,weather)=>[...weatherOptions,...observedWeatherFor(city)].map(([key,title])=>
 '<option value="'+key+'"'+(key===weather?' selected':'')+'>'+(key.startsWith('dwd')?'DWD '+key.slice(3):title)+'</option>').join('')
export function liveView(s){
 const live=s.liveTest,p=s.p,panels=p.panels
 const back=live.upgrade?'Zurück zum Angebot':s.inGame?'Zurück zur Anlage':'Zurück zum Spiel'
 const name=esc(p.name.replace(/\s*·\s*\d+ Module?\s*$/i,''))
 const project=(s.sampleName===p.name?name:'<bdi translate="no">'+name+'</bdi>')+' · '+panels.length+(panels.length===1?' Modul':' Module')+' · '+n(panels.reduce((a,b)=>a+b.wp,0)/1000,2)+' kWp'
 return '<header><button type="button" class="l-exit" data-act="exit" aria-label="'+back+'" title="'+back+'">'+icon('back')+'</button>'+
  '<div class="l-title"><b>'+(live.upgrade?upgradeHeadline(live.upgrade):s.inGame?'Anlagentest':'Freier Test')+'</b><span>'+project+'</span></div>'+
  settingsButton()+(live.upgrade?'<button type="button" data-act="exit" class="l-primary">Zum Angebot</button>':'<button type="button" data-act="advanced">'+icon('advanced')+'Erweitert</button>')+'</header>'+
  '<main><div class="lv-run'+(live.upgrade?' lv-upgrade':'')+'">'+
   '<div class="lv-tools"><div class="lv-jumps" role="group" aria-label="Alle Anlagen vorspulen">'+
   jumps.map(([step,t])=>'<button type="button" data-live-jump="'+step+'" title="'+t.replace('Monat','Kalendermonat').replace('Jahr','Kalenderjahr')+' vorspulen">+'+t+'</button>').join('')+'</div>'+
   '<div class="lv-playback">'+
    '<button type="button" data-live="play" class="l-primary">'+icon('play')+'<span>Start</span></button>'+
    '<select data-live="speed" aria-label="Zeitfaktor">'+labSpeeds.map(x=>'<option value="'+x+'"'+(x===live.speed?' selected':'')+'>'+n(x)+' ×</option>').join('')+'</select>'+
    '<button type="button" data-live="finish" title="Bis zum Ende vorspulen" aria-label="Bis zum Ende vorspulen">'+icon('finish')+'<span>Zum Ende</span></button>'+
    '<button type="button" data-live="reset" title="Zeit zurücksetzen" aria-label="Zeit zurücksetzen">'+icon('reset')+'<span>Zurücksetzen</span></button></div>'+
   '<div class="lv-clock"><b data-live-clock></b><small data-live-date></small></div></div>'+
   '<div class="lv-timeline"><button type="button" data-live="editStart" aria-expanded="false" aria-controls="lv-start">Startzeit<span> ändern</span></button>'+
    '<label class="lv-timer"><span>Timer</span><select data-live="period" aria-label="Testdauer ab Startzeit" title="Eine andere Testdauer startet die Messung neu.">'+
    periods.map(([days,t])=>'<option value="'+days+'"'+(days===live.period?' selected':'')+'>'+t+'</option>').join('')+'</select></label>'+
    '<label class="lv-timer lv-weather"><span>Wetter</span><select data-live="weather" aria-label="Wetter für alle Anlagen" title="Neu ab Startzeit. Regen wie bewölkt, Schnee mit 15 % Verlust durch leichte Schneedecke.">'+
    weatherItems(p.city,live.weather)+'</select></label>'+
    (live.upgrade?'':loadButton)+
    '<progress aria-label="Fortschritt im gemeinsamen Testzeitraum" value="0" max="1"></progress><span data-live-time></span><span data-live-end></span></div>'+
   '<div id="lv-start" hidden><label>Startzeit<input type="datetime-local" data-live="start" min="1900-01-01T00:00" max="9998-12-31T23:59" value="'+localStart(live.start)+'" step="60" required></label>'+
    '<button type="button" data-live="applyStart" class="l-primary">Ab hier neu testen</button>'+
    '<button type="button" data-live="cancelStart">Abbrechen</button></div>'+
   (live.upgrade?'<div class="lv-summary"></div>':'')+
   (s.pairs?'<div class="lv-presets"><label class="lv-timer">B + C<select data-live="pair" aria-label="Vergleichsgeräte für B und C">'+
    '<option value="-1" disabled>Eigene Auswahl</option>'+s.pairs.map(({name},i)=>'<option value="'+i+'">'+esc(name)+'</option>').join('')+'</select></label>':'')+
   (live.upgrade?'':'<div class="lv-location"><div class="lv-place">'+siteSelect(p.city,'data-live="city"')+sitePicker(p)+'</div>')+
   '<div class="lv-camera" role="group" aria-label="Gemeinsame Ansicht">'+cameras.map(([key,t])=>
    '<button type="button" data-live-view="'+key+'" aria-pressed="'+(s.camera.view===key)+'">'+t+'</button>').join('')+'</div>'+
   (live.upgrade?'':'</div>')+(s.pairs?'</div>':'')+
   '<div class="v-grid">'+live.lanes.map((_,i)=>laneView(live,i)).join('')+'</div>'+
   '<div class="lv-footer"><div class="lv-note">'+(p.storageMode==='direct'?'Speicher pausiert · Keine Ladung oder Entladung. ':'')+
    '<span data-live-basis>'+basis(live)+'</span> · Erzeugung einschließlich Speicherladung. Ersparnis ohne Anschaffungskosten.</div>'+supplierLinks+'</div>'+
  '</div></main><output role="status" hidden></output>'
}

const cache=new WeakMap()
function refs(root){
 const board=root.querySelector('.lv-run')
 if(!board)return null
 const previous=cache.get(root)
 if(previous?.board===board)return previous
 const pick=q=>board.querySelector(q),all=q=>[...board.querySelectorAll(q)]
 const lanes=all('.v-cell').map(el=>({
  towers:el.querySelector('.lv-towers'),
  nodes:Object.fromEntries([...el.querySelectorAll('[data-val]')].map(a=>[a.dataset.val,a])),
  error:el.querySelector('.lv-error'),selects:[...el.querySelectorAll('[data-live-rig]')]
 }))
 const result={board,lanes,basis:pick('[data-live-basis]'),clock:pick('[data-live-clock]'),date:pick('[data-live-date]'),time:pick('[data-live-time]'),
  progress:pick('progress'),period:pick('[data-live=period]'),end:pick('[data-live-end]'),views:all('[data-live-view]'),
  play:pick('[data-live="play"]'),finish:pick('[data-live="finish"]'),speed:pick('[data-live="speed"]')}
 cache.set(root,result)
 return result
}
function pressed(list,key,active){
 for(const b of list){
  const selected=String(b.dataset[key]===String(active))
  if(b.getAttribute('aria-pressed')!==selected)b.setAttribute('aria-pressed',selected)
 }
}
export function paintLive(root,s){
 const ui=refs(root),live=s.liveTest
 if(!ui||!live)return
 const {minute,playing,elapsed,period,days,duration,ended,speed}=live
 if(live.upgrade&&ui.summary!==live.returnYear){
  ui.summary=live.returnYear
  ui.board.querySelector('.lv-summary').innerHTML=upgradeOverview(live)
 }
 const annual=ended&&period===365&&days<=366
 write(ui.basis,basis(live))
 write(ui.clock,two(Math.floor(minute/60))+':'+two(minute%60))
 write(ui.date,shortDate(live))
 write(ui.time,ended?'Test beendet':'Tag '+(Math.floor(elapsed/1440)+1)+' von '+days)
 write(ui.end,'Ende '+shortDate(live.end))
 const ratio=Math.max(0,Math.min(1,elapsed/duration))
 if(ui.progress.value!==ratio)ui.progress.value=ratio
 if(ui.speed.value!==String(speed))ui.speed.value=String(speed)
 const label=playing?'Pause':ended?'Neustart':elapsed?'Weiter':'Start'
 if(ui.play.dataset.label!==label){
  ui.play.innerHTML=icon(playing?'pause':'play')+'<span>'+label+'</span>'
  ui.play.dataset.label=label
 }
 ui.finish.disabled=ended
 if(ui.period.value!==String(period))ui.period.value=String(period)
 pressed(ui.views,'liveView',s.camera.view)
 live.lanes.forEach((lane,i)=>{
  const {nodes,error}=ui.lanes[i],ok=!lane.error,bat=ok&&lane.capacity>0
  error.hidden=ok
  write(error,lane.error||'')
  write(nodes.watts,ok?n(lane.watts)+' W':'–')
  write(nodes.kWh,ok?n(lane.kWh,2)+' kWh':'–')
  if(nodes.load)write(nodes.load,ok?n(lane.frame.load,2)+' kWh':'–')
  write(nodes.euros,ok?n(lane.euros,2)+' €':'–')
  // Compare the visible cent amounts, so A + difference always matches B or C.
  const delta=(Math.round(lane.euros*100)-Math.round(live.lanes[0].euros*100))/100
  write(nodes.savingLabel,annual?'Ersparnis/Jahr':'Ersparnis')
  write(nodes.difference,!i?annual?'1 Jahr':'Seit Start':
   !ok||live.lanes[0].error?'–':(delta>0?'+':'')+n(delta,2)+' €')
  write(nodes.reserve,reserveLabel(lane))
  const hint=bat?(lane.p.storageMode==='direct'?'Speicher pausiert':'Reserve '+n(lane.p.reserve)+' %')+
   ' · '+n(lane.locked,2)+' kWh gesperrt · '+n(lane.stored-lane.locked,2)+' kWh verfügbar':''
  if((sourceText(nodes.reserve,'title')||'')!==hint)nodes.reserve.title=hint
  write(nodes.soc,bat?n(lane.soc)+' %':'–')
  nodes.level.hidden=!bat
  if(bat&&nodes.level.value!==lane.soc)nodes.level.value=lane.soc
  write(nodes.stored,bat?n(lane.stored,2)+' / '+n(lane.capacity,2)+' kWh':ok?'Ohne Speicher':'–')
 })
}

export function wireLive(root,s,{refresh,paint,scene}){
 const ui=refs(root),live=s.liveTest,bindings=new AbortController()
 const notice=root.querySelector('output')
 let timer,subtitleTimer
 const subtitle=root.querySelector('header .l-title span'),project=subtitle.textContent
 subtitle.setAttribute('aria-live','polite')
 const notify=text=>{
  clearTimeout(timer)
  notice.hidden=false;notice.textContent=text
  timer=setTimeout(()=>{notice.hidden=true},3800)
 }
 const announceChange=text=>{
  clearTimeout(subtitleTimer)
  notice.hidden=true
  subtitle.textContent=text
  subtitleTimer=setTimeout(()=>{subtitle.textContent=project},3800)
 }
 const on=(key,fn)=>ui.board.addEventListener(key,fn,{signal:bindings.signal})
 const syncAC=wireAC(ui.board,live,paint,announceChange,bindings.signal)
 wireLoads(ui.board,live,paint,announceChange,bindings.signal)
 const editor=ui.board.querySelector('#lv-start'),input=editor.querySelector('input')
 const edit=ui.board.querySelector('[data-live="editStart"]')
 const editStart=open=>{
  if(open)input.value=localStart(live.start)
  input.setCustomValidity('')
  editor.hidden=!open
  edit.setAttribute('aria-expanded',String(open))
  const field=open?input:edit
  field.focus({preventScroll:true})
 }
 const applyStart=()=>{
  if(!input.reportValidity())return
  const [year,month,date,hour,minute]=input.value.split(/[-T:]/).map(Number)
  if(!live.setStart(year,month,date,hour*60+minute)){
   input.setCustomValidity('Bitte Datum und Uhrzeit prüfen.')
   input.reportValidity();return
  }
  editStart(false);paint()
 }
 on('input',event=>{if(event.target===input)input.setCustomValidity('')})
 on('keydown',event=>{
  if(editor.hidden||!editor.contains(event.target))return
  if(event.key==='Escape'){event.preventDefault();editStart(false)}
  if(event.key==='Enter'&&event.target===input){event.preventDefault();applyStart()}
 })
 const presets=ui.board.querySelector('[data-live=pair]')
 const choices=(i,update=false,previous=0)=>{
  if(presets)presets.value=String(s.pairs.findIndex(pair=>pair.models.every((id,j)=>{
   const r=live.lanes[j+1].rig
   return pair.inv?!r.bat&&r.inv===id:r.bat===id
  })))
  if(update){
   syncAC(i)
   if(previous>800&&live.lanes[i].acWatts<=800)announceChange(ids[i]+' · AC auf '+live.lanes[i].acWatts+' W zurückgesetzt')
  }
  const {towers}=ui.lanes[i],menu=live.lanes[i].pack
  if(towers)towerControls(towers,menu,i,Number(towers.dataset.active)||0)
  for(const field of ui.lanes[i].selects){
   const key=field.dataset.liveRig
   if(update)field.innerHTML=optionList(live,i,key)
   if(key==='pack'){
    field.closest('label').hidden=!!menu.towers
    field.closest('label').title=menu.reason||''
    field.disabled=menu.disabled||!!menu.towers
   }
   field.title=field.selectedOptions[0]?sourceText(field.selectedOptions[0]):''
   field.parentElement.dataset.label=field.title.replace(/ \([^)]*\)$/,'')
    .replace(/^Hoymiles HiFlow (Pro )?/,'Hoymiles ')
    .replace(/^Integriert · Anker SOLIX Solarbank /,'Integriert · SB ')
    .replace(/^Anker SOLIX Solarbank /,'Anker Solarbank ')
   write(field.previousElementSibling,key==='pack'?field.title.replace(' × ','×').replace(' · ','\n').replace(' kWh','\u00a0kWh'):compact(field.title))
  }
 }
 ui.lanes.forEach(({towers},i)=>{
  choices(i)
  towers?.addEventListener('toggle',()=>{
   if(towers.open&&!towers.hidden)towers.scrollIntoView({block:'nearest',inline:'nearest'})
  },{signal:bindings.signal})
 })
 on('click',event=>{
  const b=eventControl(event,'button')
  if(!b||b.disabled)return
  if(b.hasAttribute('data-tower')||b.hasAttribute('data-tower-reset')){
   const i=+b.closest('[data-slot]').dataset.slot,panel=ui.lanes[i].towers
   const previous=live.lanes[i].acWatts
   if(b.hasAttribute('data-tower')){
    towerControls(panel,live.lanes[i].pack,i,Number(b.dataset.tower))
    panel.querySelector('[aria-pressed=true]')?.focus({preventScroll:true})
   }else if(live.change(i,'pack','tower:reset')){
    choices(i,true,previous);refresh(i)
    panel.querySelector('summary')?.focus({preventScroll:true})
   }
   return
  }
  const {liveJump,liveView,live:key}=b.dataset
  if(key==='editStart'){editStart(editor.hidden);return}
  if(key==='cancelStart'){editStart(false);return}
  if(key==='applyStart'){applyStart();return}
  if(liveView){scene(liveView);return}
  if(liveJump){
   if(!live.jump(Number(liveJump)||liveJump))notify('Dieses Datum liegt außerhalb des Testzeitraums.')
  }else if(key==='play')live.toggle()
  else if(key==='reset')live.reset()
  else if(key==='finish')live.finish()
  else return
  paint()
 })
 on('change',event=>{
  const field=event.target
  if(field===presets){
   const pair=s.pairs[field.value]
   if(!pair)return
   // Keep A, the shared clock and weather. Microinverter comparisons
   // run without storage, using the same rating checks as manual edits.
   pair.models.forEach((id,j)=>{
    const i=j+1,previous=live.lanes[i].acWatts
    if(live.change(i,pair.inv?'inv':'bat',id,true))refresh(i)
    else notify('Anlage '+ids[i]+' bleibt unverändert. Bitte die Kombination prüfen.')
    choices(i,true,previous)
   })
   return
  }
  if(field.dataset.live==='city'){
   if(live.setCity(field.value)){
    s.p.city=live.city
    s.p.weather=live.weather
    s.camera.weatherFX='auto'
    ui.board.querySelector('[data-live=weather]').innerHTML=weatherItems(s.p.city,live.weather)
    ui.board.querySelector('[data-site-details]').innerHTML=siteDetails(s.p)
    announceChange('Ab Startzeit neu berechnet')
    paint()
   }else field.value=s.p.city
   return
  }
  if(field.dataset.live==='weather'){
   if(live.setWeather(field.value)){
    s.p.weather=live.weather
    const info=ui.board.querySelector('[data-site-details]')
    if(info)info.innerHTML=siteDetails(s.p)
    s.camera.weatherFX='auto'
    announceChange(live.weather==='snow'?'Leichte Schneedecke · −15 %':
     live.weather==='rain'?'Regen · wie bewölkt':'Ab Startzeit neu berechnet')
    paint()
   }else field.value=live.weather
   return
  }
  if(field.dataset.live==='period'){
   live.setPeriod(+field.value)
   paint();return
  }
  if(field.dataset.live==='speed'){
   live.setSpeed(+field.value)
   paint();return
  }
  const model=field.dataset.packModel,key=model?'pack':field.dataset.liveRig
  if(!key)return
  const i=+field.closest('[data-slot]').dataset.slot
  const previousBattery=live.lanes[i].rig.bat
  const previous=live.lanes[i].acWatts
  notice.hidden=true
  const changed=live.change(i,key,field.value)
  choices(i,true,previous)
  if(model)ui.lanes[i].towers?.querySelector('[data-pack-model="'+model+'"]')?.focus({preventScroll:true})
  if(changed){
   if(key==='inv'&&previousBattery&&!live.lanes[i].rig.bat)
    notify('Anlage '+ids[i]+' läuft mit diesem Wechselrichter ohne den bisherigen Speicher.')
   refresh(i)
  }else{
   notify('Diese Kombination lässt sich im Modell nicht berechnen. Anlage '+ids[i]+' bleibt unverändert.')
   paint()
  }
 })
 paintLive(root,s)
 return {dispose(){clearTimeout(timer);clearTimeout(subtitleTimer);bindings.abort();cache.delete(root)}}
}
