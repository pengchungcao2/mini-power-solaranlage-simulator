import {eventControl} from './event-target.js'
import {settingsButton,settingsOpen} from './settings-session.js'
import {supplierLinks} from './material-list.js'
import {radio} from './radio.js'
import {products,evaluateProducts,fold,adopt,matching,screenShelf,batchCsv} from './lab-products.js'
import {previewController} from './lab-controllers.js'
import catalog,{lockedStorage,storageHint} from './lab-home-catalog.js'
import {labPass} from './lab-unlocks.js'
import {withPack} from './lab-expansion.js'
import {removeLoad,projectFor,copyThree} from './lab-variation.js'
import {normalize,fromGame,loadItem,workshopTrial,LockedModel} from './lab-project.js'
import {loadFromCsv,template} from './lab-profiles.js'
import {fieldRows,checkRoundTrip,roundTrip} from './lab-field.js'
import {compare,repeatWeather} from './lab-energy.js'
import {batchView,yearComparison,overview,practice,backupView,shopView,shopSelection,shopResults,systems,conditions,household,dayView,evidenceView,paintDay,esc,button,n,month,ink} from './lab-view.js'
import './lab.css'
import './lab-garage.css'
import {questions,prepareTrial,dishTest,compareCharging,eventTime} from './lab-mission.js'
import {changeGarage} from './lab-garage.js'
import {compareLink} from './lab-link-trial.js'
import {freshBench,syncBench,wireBench,candidate} from './lab-bench.js'
import './lab-bench.css'
import './lab-scene.css'
import {initialCamera,mountScene,disposeLabRenderer} from './lab-scene.js'
import {editStudy} from './lab-stage.js'
import {createLiveCompare} from './lab-live-compare.js'
import {liveView,wireLive,paintLive} from './lab-live-ui.js'
import {mountLiveScene} from './lab-live-scene.js'
import './lab-live.css'
import './lab-ac.css'
import './lab-load-panel.css'
import './weather-site-ui.css'
import {keepSiteMatch,weatherSite,weatherSource,wireSites} from './weather-site-ui.js'
const storageId='mp.solarwerk.test.1',draftId=storageId+'.auto'
const labels=['Vergleich','Technik','Standort','Haushalt','Tagesverlauf','Messdaten','Anlagen','Praxisfragen','Notstrom','Sortiment']
let current=null,session=null
const fromString=src=>normalize(JSON.parse(src),catalog)
// Preserve unsupported older entries on every write. Two copies can share a
// timestamp, so a delete also has to match the row chosen in the original list.
function archive(){
 const raw=localStorage.getItem(storageId)
 const rows=raw==null?[]:JSON.parse(raw)
 if(!Array.isArray(rows))throw Error('Kein lesbares Archiv')
 return {raw,rows}
}
function projectsRead(){
 const list=[],seen=new Set(),locked=new Set()
 let unavailable=0
 try{
  const {raw,rows}=archive()
  rows.forEach((v,pos)=>{
   try{
    const at=Number(v.at)
    if(!Number.isSafeInteger(at)||at<1||at>8640000000000000)return
    const plant=normalize(v.plant,catalog),id=seen.has(at)?-pos-1:at
    seen.add(at)
    list.push({pos,id,at,plant})
   }catch(e){
    if(e instanceof LockedModel){locked.add(e.message);unavailable++}
   }
  })
  return {list,raw,rows,locked:[...locked],hidden:rows.length-list.length-unavailable}
 }catch{return {list,blocked:true}}
}
function writeArchive(original,rows){
 if(localStorage.getItem(storageId)!==original)return false
 const next=JSON.stringify(rows)
 localStorage.setItem(storageId,next)
 return localStorage.getItem(storageId)===next
}
function remember(s){s.p.cursor={day:s.day,step:s.step,tempo:s.tempo,...(s.live?{live:true}:{})}}
function saveCopy(s){
 saveDraft(s)
 let old
 try{old=archive()}catch{return 'Archiv nicht lesbar. Keine Änderung. Bitte die Anlage als Datei speichern.'}
 const used=new Set(old.rows.map(v=>Number(v?.at)))
 let at=Date.now()
 while(used.has(at))at++
 old.rows.unshift({at,plant:s.p})
 try{
  return writeArchive(old.raw,old.rows)?'Anlage lokal gesichert.':'Archiv geändert. Bitte erneut öffnen.'
 }catch{return 'Kein freier Speicher. Bitte Datei herunterladen.'}
}
function saveDraft(s){
 // Workshop previews and locked drafts must never replace a player's
 // existing study. Saving an explicit archive copy is still available.
 if(s.trial||s.preview)return true
 // Only the live screen owns the active lane choices. In the advanced
 // editor the same live instance can still exist with an older selection.
 if(s.tab===-1&&s.liveTest)s.p.rigs=s.liveTest.editorRigs()
 remember(s)
 session=structuredClone(s.p)
 try{localStorage.setItem(draftId,JSON.stringify(session));return true}catch{return false}
}
function download(file,str,type){
 const a=document.createElement('a'),blob=new Blob([str],{type})
 a.href=URL.createObjectURL(blob);a.download=file
 document.body.append(a);a.click();a.remove()
 setTimeout(()=>URL.revokeObjectURL(a.href),30000)
}
function csv(s){
 const rows=[['Monat','Variante','Technik','Pfad','Speicher_kWh','Bedarf_kWh','PV_vor_Kabel_kWh','Aus_Netz_kWh','Direkt_kWh','Akku_Eingang_kWh','Akku_Abgabe_kWh','Speicherverlust_kWh','Einspeisung_kWh','Abregelung_kWh','Leitung_kWh','Umwandlung_kWh','Umwelt_kWh','Aenderung_Akku_kWh','Zusatzlast_kWh','Nicht_versorgt_kWh','Vorteil_EUR','Schaetzung']]
 if(s.p.ev.enabled)rows[0].push('Kosten_EUR','Auto_AC_kWh','Auto_PV_kWh','Auto_Netz_kWh','Auto_Ladeverlust_kWh','Auto_Fahrverbrauch_kWh','Auto_Unterdeckung_kWh','Auto_Start_kWh','Auto_Ende_kWh','Auto_Netz_EUR','Auto_Fahrten','Auto_unter_Ziel')
 for(const [i,r] of s.result.runs.entries())if(r.year){
  for(const [j,m] of [...r.months,r.year].entries())rows.push([month[j]||'Jahr','ABCD'[i],r.rig.label,r.rig.route,r.rig.cap,m.load,m.solar,m.grid,m.direct,m.charge,m.out,m.loss,m.feed,m.clipped,m.wire,m.converter,m.derate,m.change,m.idle,m.short,m.euros,'Ja',...(s.p.ev.enabled?[m.bill,m.evAc,m.evPv,m.evGrid,m.evLoss,m.evDrive,m.evUnmet,m.evInitial,m.evEnd,m.evCost,m.evDepartures,m.evShort]:[])])
 }
 const station=weatherSite(s.p.city)
 rows[0].push('Standort','Breitengrad','Laengengrad','Wetterdaten','Szenario')
 for(const row of rows.slice(1))row.push(station.name,station.lat,station.lon,weatherSource(s.p),s.p.weather)
 download('Mini-Power-Vergleich.csv','\ufeff'+rows.map(a=>a.map(v=>typeof v==='number'?v.toFixed(5).replace('.',','):'"'+String(v).replaceAll('"','""')+'"').join(';')).join('\r\n'),'text/csv;charset=utf-8')
}
function projects(s){
 const {list,raw,hidden,blocked,locked=[]}=projectsRead(),p=s.p
 s.archiveSnapshot=raw
 return '<h2>Meine Anlagen</h2><label class="l-field">Projektname<input type="text" maxlength="60" data-k="name" value="'+esc(p.name)+'"></label>'+
 '<div class="l-line">'+button('save','Kopie sichern','l-primary')+button('file','Datei herunterladen')+button('import','Datei öffnen')+button('new','Neuer Test')+'</div>'+
 '<p class="l-dim">Der letzte Entwurf bleibt in diesem Browser, sofern lokales Speichern erlaubt ist. Für einen anderen Rechner die Datei mitnehmen. Sie enthält die Testanlage, keine Karriere oder Spielmünzen.</p>'+
 (p.origin!=='Test'?'<p class="l-answer">Aus '+esc(p.origin)+(p.meter?' · '+esc(p.meter):'')+' · '+n(p.spent,2)+' € im Spiel bezahlt. Der Test verändert weder deinen Einkauf noch deinen Spielstand.</p>':'')+
 (blocked||hidden||locked.length?'<p class="l-warn">'+(blocked?'Das Archiv lässt sich nicht lesen und bleibt geschützt.':
  [...locked,hidden?hidden+' nicht lesbare Kopien bleiben im Archiv.':''].map(esc).join(' '))+' '+button('rawArchive','Archiv herunterladen','l-small')+'</p>':'')+
 list.map((o,i)=>'<div class="l-file"><div><h3 translate="no">'+esc(o.plant.name)+'</h3><span class="l-dim">'+esc(new Date(o.at).toLocaleString('de-DE'))+' · '+o.plant.panels.length+' Module · '+o.plant.rigs.length+' Varianten</span></div>'+
 button('load:'+o.id,'Öffnen')+button('delete:'+o.id,s.pending===o.id?'Löschen bestätigen':'Löschen','l-small')+'</div>').join('')
}
function navigation(tab){
 const primary=[0,1,2,3,4],other=[9,8,7,5,6]
 const choices=values=>values.map(i=>'<option value="'+i+'"'+(tab===i?' selected':'')+'>'+labels[i]+'</option>').join('')
 const selected=other.includes(tab)
 return '<nav aria-label="Testbereiche">'+primary.map(i=>button('tab:'+i,labels[i],tab===i?'l-sel':'',tab===i?'aria-current="page"':'')).join('')+
 '<select data-k="sectionTab" class="l-more" aria-label="Weitere Bereiche"'+(selected?' aria-current="page" data-act="tab:'+tab+'"':'')+'>'+
 '<option value="" disabled'+(!selected?' selected':'')+'>Mehr</option>'+choices(other)+'</select>'+
 '<select data-k="sectionSmall" class="l-jump" aria-label="Bereich wählen">'+choices([...primary,...other])+'</select></nav>'
}
function trialBar(s){
 return s.trial?'<div class="mp-trial"><b>Übung</b><span>'+esc(s.trial.q)+'</span>'+button('revertTrial','Zurück zum Entwurf','l-small')+'</div>':''
}
function summary(s){
 const p=s.p
 const back=s.inGame?'Zurück zur Anlage':'Zurück zum Spiel'
 const quick=s.liveTest&&!s.trial?button('liveTest','Live-Vergleich','l-small'):'<span class="l-est">Modelljahr · Schätzung</span>'
 return '<header><button class="l-exit" data-act="exit" aria-label="'+back+'" title="'+back+'">‹</button><div class="l-title"><b>'+(s.inGame?'Anlagentest':'Freier Test')+'</b><span'+(s.sampleName===p.name?'':' translate="no"')+'>'+esc(p.name)+'</span></div><div class="l-grow"></div>'+quick+settingsButton()+radio('lab')+button(s.trial?'keepTrial':'save',s.trial?'Übernehmen':'Sichern','l-primary')+'</header>'+
 navigation(s.tab)
}
const views=[overview,systems,conditions,household,dayView,evidenceView,projects,practice,backupView,shopView]
function redraw(root,s,top=false,focus=''){
 const el=root.querySelector('main'),old=top?0:el?.scrollTop||0,navX=root.querySelector('nav')?.scrollLeft||0
 const details=top?[]:[...root.querySelectorAll('details[open]')].map(a=>a.dataset.group).filter(Boolean)
 const tableX=top?[]:[...root.querySelectorAll('.l-scroll,.l-plot')].map(a=>a.scrollLeft)
 const addId=root.querySelector('#l-new')?.value
 const block=views[s.tab](s)
 const wp=s.p.panels.reduce((x,a)=>x+a.wp,0)
 const side='<aside><span class="l-dim">Jährlicher Vorteil · Schätzung</span><h2>'+n(wp/1000,2)+' kWp</h2>'+
 s.result.runs.map((r,j)=>'<button data-act="edit:'+j+'" style="--v:'+ink[j]+'"><span>'+'ABCD'[j]+' · '+esc(r.rig.label)+'</span><b>'+(r.error?'Prüfen':n(r.year.euros,2)+' €')+'</b>'+
 '<small>'+(r.year?n(r.autonomy*100,1)+' % autark · '+n(r.year.grid)+' kWh Bezug':'Daten ergänzen')+'</small></button>').join('')+
 button('tab:0','Zur Bilanz')+'</aside>'
 const wrap=s.tab===0||s.tab===4||s.tab>=7?'l-full':''
 root.innerHTML=summary(s)+'<main><div class="l-layout '+wrap+'"><article>'+trialBar(s)+block+'</article>'+(wrap?'':side)+'</div>'+(s.tab===0?'':supplierLinks)+'</main><output role="status" hidden></output>'
 if(addId&&root.querySelector('#l-new'))root.querySelector('#l-new').value=addId
 const navi=root.querySelector('nav'),a=navi.querySelector('[aria-current]')
 navi.scrollLeft=navX
 if(a.offsetLeft+a.offsetWidth>navi.clientWidth+navX||a.offsetLeft<navX)navi.scrollLeft=a.offsetLeft-16
 for(const d of root.querySelectorAll('details[data-group]'))if(details.includes(d.dataset.group))d.open=true
 root.querySelector('main').scrollTop=old
 if(s.tab===4)paintDay(root,s)
 if(s.tab===0)syncBench(root,s,true)
 root.querySelectorAll('.l-scroll,.l-plot').forEach((a,i)=>{if(tableX[i])a.scrollLeft=tableX[i]})
 if(focus)root.querySelector('[data-k="'+focus+'"]')?.focus({preventScroll:true})
}
// Refresh only derived readings. Tabbing to the next control or pressing a
// button must never lose a key, cancel a pointer event or resurrect an old row.
function refreshFigures(root,s,key){
 const scratch=document.createElement('div')
 redraw(scratch,s)
 const fields=where=>[...where.querySelectorAll('input[data-k]')]
 const one=selector=>scratch.querySelector(selector)
 if(key==='rig.capacity'){
  const kit=root.querySelector('#l-kit')
  if(kit)kit.replaceWith(one('#l-kit'))
  const price=root.querySelector('[data-act="useprice"]')
  if(price)price.disabled=!!s.p.rigs[s.index].capacity
 }
 if(key==='count'){
  const dest=root.querySelector('details[data-group="panels"]'),src=one('details[data-group="panels"]')
  while(dest.children.length>src.children.length)dest.lastElementChild.remove()
  while(dest.children.length<src.children.length)dest.append(src.children[dest.children.length].cloneNode(true))
 }
 for(const input of fields(root)){
  const copy=one('input[data-k="'+input.dataset.k+'"]')
  if(!copy||input===document.activeElement||!input.validity.valid)continue
  if(copy.value!==input.value)input.value=copy.value
  input.placeholder=copy.placeholder
  input.required=copy.required
 }
 for(const selector of ['.mp-mode-report','.ev-summary','.ev-results','.ev-guide','.ev-setting','.l-backup .l-scroll tbody','aside h2','aside button b','aside button small','.l-answer','.l-load .l-line span','article > p.l-dim']){
  const nodes=[...root.querySelectorAll(selector)]
  scratch.querySelectorAll(selector).forEach((el,i)=>{if(nodes[i])nodes[i].innerHTML=el.innerHTML})
 }
 if(s.tab===1){
  const messages='article > ul,article > .l-warn'
  root.querySelectorAll(messages).forEach(a=>a.remove())
  const w=one('article > .l-warn'),ul=one('article > ul')
  if(w)root.querySelector('article .l-two').after(w)
  if(ul)root.querySelector('article > .l-dim:last-of-type')?.before(ul)
 }
}
function announce(root,text){
 const out=root.querySelector('output')
 if(!out)return
 clearTimeout(root.hide)
 out.hidden=false;out.textContent=text
 root.hide=setTimeout(()=>out.hidden=true,4500)
}
export function labIsOpen(){return !!current}
export function openLab(game,cfg,raw=null,err='',force3D=false,compareSecond=false,upgrade=null,workshop=''){
 if(current)current.close()
 let initial=raw,preview=!!workshop||!!upgrade
 // Opening a commissioned installation or external handoff still creates
 // its own archive copy. Do not silently replace a separate free draft.
 if(!preview&&(game||raw)){
  try{preview=!!session||localStorage.getItem(draftId)!=null}catch{preview=true}
 }
 try{
  if(workshop){
   initial=workshopTrial(catalog,workshop)
   if(!initial)return
  }else if(upgrade)initial=upgrade.source
  else if(game)initial=fromGame(game,cfg,catalog)
  else if(!initial&&session)initial=normalize(session,catalog)
  else if(!initial&&localStorage.getItem(draftId))initial=fromString(localStorage.getItem(draftId))
 }catch(e){
  if(upgrade)throw e
  if(e instanceof LockedModel)preview=true
  err='Letzter Entwurf kann nicht geöffnet werden. '+e.message
 }
 const pass=labPass(workshop)
 const pairs=pass&&[...pass.pairs,...(pass.inverters||[])]
 const s={inGame:!!game,preview,pairs,sampleName:pass?.name,lesson:0,live:false,camera:initialCamera(),p:initial||freshBench(),tab:0,index:0,tempo:3600,step:144,day:165,metric:'euros',playing:false}
 const freshShop=()=>({find:'',stock:false,section:0,page:0,brand:'',choice:new Map()})
 s.shop=freshShop()
 const displayBatch=()=>{
  root.querySelector('#l-batch').innerHTML=batchView(s)
  root.querySelector('#l-results').hidden=!!s.batch
 }
 const cancelBatch=()=>{if(s.batch){s.batch=null;displayBatch()}}
 const runBatch=async()=>{
  const list=matching(s.shop).flat()
  if(!list.length){announce(root,'Keine Treffer für diese Filter.');return}
  const job=s.batch={size:list.length,page:0,order:'total'}
  const alive=()=>root.open&&s.batch===job&&s.tab===9
  displayBatch()
  try{
   const rows=await screenShelf(s.p,list,n=>{
    root.querySelector('#l-progress').value=n
    root.querySelector('#l-step').textContent=String(n)+' / '+String(list.length)
   },alive)
   if(!rows||!alive())return
   if(rows.every(r=>r.state!=='ok'))job.order=rows.some(r=>r.state==='check')?'check':'info'
   job.rows=rows
   displayBatch()
   root.querySelector('#l-batch').scrollIntoView({block:'start'})
  }catch(e){
   if(alive()){cancelBatch();announce(root,'Berechnung abgebrochen. Auswahl und Filter bleiben erhalten.')}
   console.error(e)
  }
 }
 const refreshShop=(show=false)=>{
  if(s.tab!==9)return
  const area=root.querySelector('#l-selection'),list=root.querySelector('#l-results')
  const target=s.batch?root.querySelector('#l-batch'):list
  const old=target.getBoundingClientRect().top
  area.innerHTML=shopSelection(s)
  list.innerHTML=shopResults(s)
  if(s.batch?.rows)displayBatch()
  const jump=root.querySelector('#l-jump-slot')
  if(jump)jump.innerHTML=s.p.picks.length?button('jumpPicks','Zur Auswahl · '+s.p.picks.length+' / 4','l-primary'):''
  if(show)area.scrollIntoView({block:'start'})
  else root.querySelector('main').scrollTop+=target.getBoundingClientRect().top-old
 }
 let fieldResult=null
 const rewind=()=>{Object.assign(s,s.p.cursor);s.camera=initialCamera();s.history=null;s.live=s.p.cursor?.live===true}
 rewind()
 if(force3D)s.live=true
 const root=document.createElement('dialog')
 root.id='solar-lab';root.setAttribute('aria-label','Freier Anlagentest')
 wireSites(root,()=>s.p)
 document.body.append(root)
 let timer=0
 const stop=()=>{clearInterval(timer);s.playing=false}
 const edit=(i,index=-1)=>{
  s.surface?.stop()
  editStudy(root,s,i,study=>{
   const old=structuredClone(s.p.rigs)
   s.p.rigs[i].study=study
   evaluate(false,'',old)
  },index)
 }
 const fail=err=>{
  console.warn('3D',err)
  s.live=false;s.surface=null;redraw(root,s)
  saveDraft(s)
  announce(root,'3D konnte nicht gestartet werden. Im Schaltbild kannst du weiter vergleichen.')
 }
 const set=(top=false,focus='')=>{
  s.surface?.dispose();s.surface=null
  redraw(root,s,top,focus)
  if(s.live&&s.tab===0){
   try{s.surface=mountScene(root,s,{fail,save:()=>saveDraft(s),edit})}catch(e){fail(e)}
  }
 }
 function evaluate(top=false,focus='',history=null){
  s.history=history
  s.weatherCheck=null;s.scored=null;s.batch=null
  s.mission=null;s.modeTest=null;s.linkTest=null
  s.p=keepSiteMatch(s.p,normalize(s.p,catalog))
  if(!s.p.ev.enabled&&s.camera.view==='garage')s.camera=initialCamera()
  s.p.picks=s.p.picks.filter(id=>products().has(id));s.index=Math.max(0,Math.min(s.index,s.p.rigs.length-1))
  s.result=compare(s.p,catalog)
  set(top,focus)
  if(!saveDraft(s)&&!s.warned){s.warned=true;announce(root,'Browser-Speicher gesperrt. Bitte unter Anlagen die Datei herunterladen.')}
 }
 function navigate(tab){
  stop();remember(s);s.batch=null;s.weatherCheck=null;s.pending=0;s.tab=tab;s.scored=null;set(true)
 }
 let previousDraft,liveCamera=initialCamera()
 if(workshop)liveCamera.view='battery'
 if(upgrade)liveCamera.view=['panel','tigo'].includes(upgrade.live.upgrade.kind)?'panels':'battery'
 const draft=()=>JSON.stringify({...s.p,cursor:null})
 function advanced(){
  if(s.liveTest?.playing)s.liveTest.toggle()
  liveCamera=s.camera
  root.classList.remove('lab-live')
  // The detailed editor receives a copy of the active choices. Never write
  // a replacement back to the game or erase a saved fourth variant.
  if(s.liveTest)s.p.rigs=s.liveTest.editorRigs()
  s.live=false;s.tab=s.index=0;s.camera=initialCamera()
  evaluate(true)
  previousDraft=draft()
 }
 function quickCompare(){
  stop();s.surface?.dispose();s.surface=null
  s.batch=null;s.weatherCheck=null
  const fallback=error=>{
   if(upgrade){
    if(!root.open)throw error
    root.querySelector('.v-grid')?.classList.add('lv-no-3d')
    announce(root,'Ansicht nicht verfügbar. Die Berechnung bleibt erhalten.')
    return
   }
   console.warn('Vergleich',error)
   advanced()
   announce(root,'Die 3D-Ansicht konnte nicht geladen werden. Der Vergleich bleibt verfügbar.')
  }
  try{
   const edited=!!workshop||previousDraft!=null&&previousDraft!==draft()
   if(!s.liveTest||edited){
    // Only a new free test and the first view of an installed system
    // start with identical lanes. Restored comparisons own their B/C.
    const variants=edited||(!game&&!!initial)
    s.liveTest=upgrade?.live??createLiveCompare(s.p,catalog,game,variants)
    if(!s.preview)s.liveTest.onRigChange=()=>saveDraft(s)
   }
   s.tab=-1;s.camera=liveCamera
   root.classList.add('lab-live')
   root.innerHTML=liveView(s)
    const display=mountLiveScene(root,s,paintLive,fallback,text=>announce(root,text))
   s.surface=display
   const controls=wireLive(root,s,display)
   s.surface={dispose(){controls.dispose();display.dispose()}}
  }catch(error){fallback(error)}
 }
 function update(e){
  const el=e.target,k=el.dataset.k
  if(el.id==='l-slider'){saveDraft(s);return}
  if(!k)return
  const p=s.p,[kind,a,b]=k.split('.')
  const invalid=root.querySelector('input:invalid')
  if(invalid&&(!el.validity.valid||el.tagName==='SELECT')){
    if(el.tagName==='SELECT'){
     const idx=[...el.options].findIndex(x=>x.defaultSelected)
     el.selectedIndex=idx<0?0:idx
    }
    invalid.closest('details')?.setAttribute('open','');invalid.reportValidity()
    return
  }
  let value=el.type==='number'?el.value===''?null:el.valueAsNumber:el.type==='time'?el.valueAsNumber/60000:el.value
  if(el.type==='number'&&value==null&&kind!=='rig'){set();return}
  if(k==='sectionTab'||k==='sectionSmall'){
   // An open numeric field may not yet have blurred when the browser changes area.
   if(document.activeElement?.matches('#solar-lab input'))document.activeElement.blur()
   navigate(+value);return
  }
  if(k==='orderBatch'&&s.batch){
   s.batch.page=0;s.batch.order=value;displayBatch();root.querySelector('[data-k="orderBatch"]')?.focus();return
  }
  if(kind==='filter'){
   cancelBatch()
   s.shop[a]=a==='section'?+value:value;s.shop.page=0
   root.querySelector('#l-results').innerHTML=shopResults(s);return
  }
  if(kind==='shop'){
   const item=products().get(value),card=el.closest('.l-stock')
   if(item&&card){
    s.shop.choice.set(item.handle,value)
    const temp=document.createElement('div')
    temp.innerHTML=shopResults(s)
    const i=[...root.querySelectorAll('#l-results .l-stock')].indexOf(card)
    const fresh=temp.querySelectorAll('.l-stock')[i]
    card.querySelector('.l-offer').replaceWith(fresh.querySelector('.l-offer'))
    card.querySelector('span.l-dim').replaceWith(fresh.querySelector('span.l-dim'))
   }
   return
  }
  if(kind==='backup'){
   p.backup[a]=value;saveDraft(s);refreshFigures(root,s,k);return
  }
  if(k==='lesson'){s.lesson=+value;set(false,k);return}
  if(k==='metric'||k==='signal'){s[k]=value;set(false,k);return}
  if(['day','month','tempo'].includes(k)){
   if(k==='month')s.day=s.result.runs.find(r=>r.days).days.findIndex(d=>d.m===+value)
   else s[k]=+value
   saveDraft(s);set(false,k);return
  }
  if(kind==='name'){
   p.name=value.trim()||'Meine Anlage';saveDraft(s)
   const title=root.querySelector('.l-title span')
   title.setAttribute('translate','no')
   title.textContent=p.name
   return
  }
  if(k==='profile'){p.profile=value;p.addHome=false}
  else if(k==='addHome')p.addHome=value==='true'
  else if(kind==='ev') p.ev=changeGarage(p,a,value)
  else if(kind==='rig'){
   const r=p.rigs[s.index]
   if((a==='bat'||a==='host')&&lockedStorage(value,r[a])){el.value=r[a];announce(root,storageHint(value));return}
   if(a==='pack'){
    const next=withPack(r,s.result.runs[s.index].rig,catalog,value)
    if(!next||next===r)return
    p.rigs[s.index]=next
   }
   if(['bat','kit','host','capacity'].includes(a)&&r[a]!==value){
    delete r.pack
    delete r.towerPacks
   }
   if(r.installed&&['bat','kit','host','inv','capacity','route'].includes(a)&&r[a]!==value){
    delete r.installed
    delete r.towerPacks
    if(a!=='capacity')r.capacity=0
   }
   if(['bat','kit','host','inv','capacity'].includes(a))delete r.offerVariant
   if(s.index===0&&['bat','inv','capacity','route','kit','host','pack'].includes(a)&&s.p.rigs.slice(1).some(b=>b.price!=null)){
    s.p.rigs.slice(1).forEach(b=>b.price=null)
    s.costReset=true
   }
   if(a==='bat'&&r.bat!==value)Object.assign(r,{group:undefined,kit:'',host:''},candidate(p,s.index,value))
   if(a==='kit'||a==='host')Object.assign(r,{route:'auto',capacity:0,charge:0,discharge:0,manual:0,price:null})
   if(a==='kit')r.group=products().get(value)?.m.multi?value:undefined
   if(a==='inv'&&r.inv!==value)r.price=null
   if(a==='route')Object.assign(r,{charge:0,discharge:0,manual:0,price:null})
   if(a==='capacity')r.price=null
   if(a!=='pack')r[a]=a==='margin'?Number(value):value
  }else if(kind==='load'){
   const x=p.home[+a]
   if(b==='mode'){x.on=value!=='off';x.manual=value!=='plan'}else x[b]=value
  }else if(kind==='panel'){
   if(!p.panels[+a])return
   p.panels[+a][b]=b==='shade'?value/100:value
   if(b==='wp')p.panels[+a].model=''
  }else if(k==='wp')for(const x of p.panels){x.wp=value;x.model=''}
  else if(k==='count'){
   const count=Math.floor(value),prior=p.panels.length
   if(count<prior)p.panels.length=count
   while(p.panels.length<count)p.panels.push({wp:p.panels[0].wp,shade:0,angle:0})
   if(p.strings===prior&&prior<=4&&count<=4)p.strings=count
   p.strings=Math.min(count,p.strings)
  }else p[k]=k==='flush'?value==='true':value
  if(k==='incident')s.day={snow:11,outage:318,heat:191,shade:165,wifi:165,none:165}[value]
  if(k==='incident')s.step=value==='outage'?228:value==='shade'?204:144
  // A blur may be followed by a button click. Keep the target alive until the click.
  if(el.type==='number'||el.type==='time'){
    s.mission=null;s.modeTest=null;s.linkTest=null;s.history=null;s.p=keepSiteMatch(p,normalize(p,catalog));s.result=compare(s.p,catalog);saveDraft(s)
    refreshFigures(root,s,k)
  }else evaluate(false,k)
  if(s.costReset){s.costReset=false;announce(root,'Referenz geändert. Mehrkosten für andere Varianten neu eintragen.')}
 }
 wireBench(root,s,evaluate,()=>saveDraft(s),msg=>announce(root,msg))
 root.addEventListener('change',update)
 root.addEventListener('input',e=>{
  if(e.target.id==='l-catalog'){
   cancelBatch();s.shop.find=e.target.value;s.shop.page=0
   root.querySelector('#l-results').innerHTML=shopResults(s);return
  }
  if(e.target.id==='l-inKwh'||e.target.id==='l-outKwh'){
   root.querySelector('#l-field-result').replaceChildren();fieldResult=null;return
  }
  if(e.target.id!=='l-find')return
  const list=root.querySelector('#l-found')
  const query=e.target.value.trim()
  const words=query.split(/\s+/).map(fold).filter(Boolean)
  const integrated=!root.querySelector('[data-k="rig.inv"]')
  const results=[]
  if(words.length)for(const [kind,items] of [['bat',catalog.batteries],['inv',catalog.inverters]]){
   for(const a of items){
    const value=fold([a.name,a.id,a.sku].join(' '))
    if(words.every(w=>value.includes(w)))results.push({a,kind})
   }
  }
  list.innerHTML=!words.length?'':results.slice(0,6).map(({a,kind})=>lockedStorage(a.id,s.p.rigs[s.index].bat)?
   button('locked','<span>'+esc(a.name)+'</span><small>'+storageHint(a.id)+'</small>','','disabled'):
   button('find'+kind+':'+a.id,'<span>'+esc(a.name)+'</span><small>'+(kind==='bat'?'Speicher':integrated?'Nur Wechselrichter':'Wechselrichter')+'</small>')).join('')+
   button('findshop',results.length?'Im Sortiment suchen':'Keine direkte Auswahl · Sortiment durchsuchen','l-small')
 })
 root.addEventListener('input',e=>{if(e.target.id==='l-slider'){s.step=+e.target.value;paintDay(root,s)}})
 root.addEventListener('click',e=>{
  const act=eventControl(e,'button')?.dataset.act
  if(!act)return
  const [k,v]=act.split(':'),j=+v,p=s.p
  if(k==='exit'){root.close();return}
  if(k==='controller'&&s.tab===9){previewController(root,products().get(v));return}
  if(k==='advanced'&&s.tab===-1){advanced();return}
  const invalid=root.querySelector('input:invalid')
  if(invalid){invalid.closest('details')?.setAttribute('open','');invalid.focus();invalid.reportValidity();return}
  if(k==='liveTest'&&!s.trial){quickCompare();return}
  remember(s)
  if(k==='dish'||k==='sample'||k==='enddish'){
   if(k==='dish'){s.mission=dishTest(p,catalog,j);s.dishDay??=s.day}
   if(k==='sample')s.dishDay=j
   if(k==='enddish'){s.mission=null;s.dishDay=null}
   set();root.querySelector('.mp-exercise')?.scrollIntoView({block:'nearest'});return
  }
  if(k==='try'&&questions[j]){
   stop()
   const q=questions[j],next=prepareTrial(s.trial?.p??p,q.action)
   s.trial??={p:structuredClone(p),index:s.index,day:s.day,step:s.step,live:s.live,camera:{...s.camera}}
   s.trial.q=q.q;s.p=next.plan;s.tab=next.tab
   if(next.day!=null){s.day=next.day;s.step=next.step;s.signal='ac'}
   evaluate(true)
   if(s.tab===3&&q.action!=='home')root.querySelector('.ev-garage').open=true
   return
  }
  if(k==='revertTrial'&&s.trial){
   stop();const {p:plan,index,day,step,live,camera}=s.trial
   s.trial=null;Object.assign(s,{p:plan,index,day,step,live,camera,tab:7});evaluate(true)
   announce(root,'Dein Entwurf ist wieder aktiv.');return
  }
  if(k==='keepTrial'&&s.trial){
   const old=s.trial
   s.trial=null
   if(!saveDraft(s)){s.trial=old;announce(root,'Bitte als Datei herunterladen.');return}
   set();announce(root,'Einstellungen in den Entwurf übernommen.');return
  }
  if(s.trial&&['new','load','upload','adopt','pairAC','pairDC','save','import'].includes(k)){
   announce(root,'Zuerst die Übung übernehmen oder zum Entwurf zurückkehren.');return
  }
  if(k==='evconfig'){navigate(3);root.querySelector('.ev-garage').open=true;return}
  if(k==='evday'){s.signal='evW';navigate(4);return}
  if(k==='linkTest'){
   s.linkTest=s.linkTest?null:compareLink(p,catalog)
   set()
   const target=root.querySelector('.l-link-report')||root.querySelector('[data-act="linkTest"]')
   target?.scrollIntoView({block:'nearest'});target?.focus({preventScroll:true});return
  }
  if(k==='modes'||k==='hideModes'){
   s.modeTest=k==='modes'?compareCharging(p,catalog):null;set()
   root.querySelector('.mp-mode-report')?.scrollIntoView({block:'nearest'});return
  }
  if(k==='evjump'){
   const when=eventTime(s.result.runs[0],s.day,s.step,v)
   if(!when){
    announce(root,v==='arrival'?'Keine Rückkehr im Fahrplan von A.':v==='pvcharge'?'A lädt in diesem Jahr keinen Solarstrom. Prüfe Abwesenheit und Mindestleistung.':'A lädt in diesem Jahr nicht. Prüfe Ladeziel und Leistungsgrenze.')
    return
   }
   Object.assign(s,when);s.live=true;s.camera={...initialCamera(),view:'garage'}
   navigate(0);saveDraft(s);return
  }
  if((k==='chooseMode'||k==='miss')&&s.modeTest){
   const row=s.modeTest.find(t=>t.mode===v)
   if(!row||row.error)return
   const info=s.modeTest
   p.ev=changeGarage(p,'mode',v)
   if(k==='miss'&&row.gap>=0){
    s.day=row.gap;s.step=Math.floor(p.ev.leave/5);s.tab=4;s.signal='evSoc';evaluate(true);return
   }
   evaluate();s.modeTest=info;set()
   root.querySelector('.mp-mode-report')?.scrollIntoView({block:'nearest'});return
  }
  if(k==='driveview'){
   s.live=true;s.camera={...initialCamera(),view:'garage'}
   navigate(0);saveDraft(s);return
  }
  if(k==='tab'){navigate(j);return}
  if(k==='spatial'){s.live=!s.live;set(true);saveDraft(s);return}
  if(k==='study'){edit(j);return}
  if(k==='triplicate'){
   const old=structuredClone(p.rigs)
   p.rigs=copyThree(old);evaluate(false,'',old)
   announce(root,'A wurde auf B und C kopiert. Du kannst jede Anlage einzeln ändern.');return
  }
  if(k==='reverse'&&s.history){
   p.rigs=s.history;evaluate();announce(root,'Vorherige Varianten wiederhergestellt.');return
  }
  if(k==='checkField'){
   const where=root.querySelector('#l-field-result')
   if(!where)return
   const ref=s.result.runs[s.index]
   const row=v==='own'?null:fieldRows(ref.rig)[j]
   const value=row?row.value:v==='own'&&ref.rig.route==='ac'?roundTrip(root.querySelector('#l-inKwh')?.value,root.querySelector('#l-outKwh')?.value):null
   const result=value&&checkRoundTrip(p,s.index,value,row)
   fieldResult=null
   if(!result?.year){
    where.innerHTML='<p class="l-warn">Beide Werte müssen positiv sein. Die Abgabe darf die Aufnahme nicht überschreiten. Bitte Zeitraum und Messstelle prüfen.</p>'
    return
   }
   fieldResult={where,rig:result.rigInput}
   const diff=result.year.euros-ref.year.euros
   const idle=projectFor(p,p.rigs[s.index]).standby,canCopy=p.rigs.length<4&&!idle
   where.innerHTML='<div class="l-answer"><b>'+esc(row?.source||'Eigene Eingabe')+' · '+n(value,2)+' %</b><br>'+n(result.year.euros,2)+' € Vorteil pro Jahr · '+(diff>=.005?'+':'')+n(diff,2)+' € zu '+('ABCD'[s.index])+
   '<br>'+n(result.year.grid)+' kWh Netzbezug · '+n(result.year.loss,1)+' kWh Speicherverlust</div>'+
   (canCopy?button('useField','Als weitere Variante vergleichen','l-small'):idle?'<p class="l-dim">Der Test enthält die Ruheverluste. Für eine Kopie zunächst die zusätzliche Standby-Leistung auf 0 W stellen.</p>':'<p class="l-dim">Alle vier Plätze sind belegt. Die bestehenden Varianten bleiben erhalten.</p>')
   where.scrollIntoView({block:'nearest'});return
  }
  if(k==='useField'&&fieldResult?.where===root.querySelector('#l-field-result')&&p.rigs.length<4&&!projectFor(p,p.rigs[s.index]).standby){
   p.rigs.push({...fieldResult.rig,price:s.index?fieldResult.rig.price:0})
   s.index=p.rigs.length-1;s.tab=0;fieldResult=null;evaluate(true);announce(root,'Kopie mit festem Wirkungsgrad. Die Ausgangsvariante bleibt unverändert.');return
  }
  if(k==='findshop'){
   Object.assign(s.shop,{find:root.querySelector('#l-find').value,stock:false,section:0,page:0,brand:''})
   navigate(9);return
  }
  if(k==='findbat'||k==='findinv'){
   const rig=p.rigs[s.index],what=k.slice(4)
   if(what==='inv'&&!root.querySelector('[data-k="rig.inv"]')){
    Object.assign(rig,{offerVariant:undefined,pack:undefined,towerPacks:undefined,group:undefined,bat:'',route:'auto',capacity:0,charge:0,discharge:0,manual:0,price:null,kit:'',host:'',inv:v})
    if(!s.index)p.rigs.slice(1).forEach(b=>b.price=null)
    evaluate(true);announce(root,'Wechselrichter ohne Speicher übernommen.');return
   }
   const el=root.querySelector('[data-k="rig.'+what+'"]')
   el.value=v;update({target:el});return
  }
  if(k==='weatherRepeat'||k==='weatherClear'){
   const job=s.weatherCheck=k==='weatherRepeat'?{}:null
   const dest=()=>root.querySelector('#l-extremes')
   dest().innerHTML=yearComparison(s)
   const active=()=>root.open&&s.tab===0&&s.weatherCheck===job
   if(job)repeatWeather(s.p,catalog,active).then(rows=>{
    if(!rows||!active())return
    job.rows=rows
    dest().innerHTML=yearComparison(s)
    dest().scrollIntoView({block:'nearest'})
   }).catch(()=>{if(active()){s.weatherCheck=null;dest().innerHTML=yearComparison(s);announce(root,'Wettervergleich nicht verfügbar.')}})
   return
  }
  if(k==='batch'){runBatch();return}
  if(k==='closeBatch'){cancelBatch();return}
  if(k==='batchCsv'&&s.batch?.rows){download('Mini-Power-Sortiment.csv',batchCsv(s.batch.rows),'text/csv;charset=utf-8');return}
  if(k==='cycleBatch'&&s.batch){
   s.batch.page+=j;displayBatch()
   root.querySelector('#l-batch').scrollIntoView({block:'start'});return
  }
  if(k==='stock'||k==='filters'){
   s.batch=null
   if(k==='filters')Object.assign(s.shop,{find:'',stock:false,section:0,brand:''})
   else s.shop.stock=!s.shop.stock
   s.shop.page=0;set();return
  }
  if(k==='list'){s.shop.page+=j;const list=root.querySelector('#l-results');list.innerHTML=shopResults(s);list.scrollIntoView({block:'start'});return}
  if(k==='pick'||k==='clearPicks'){
   if(k==='clearPicks')p.picks=[]
   else if(p.picks.includes(v))p.picks=p.picks.filter(x=>x!==v)
   else if(products().has(v)&&p.picks.length<4)p.picks.push(v)
   s.scored=null;saveDraft(s);refreshShop(k==='clearPicks'||p.picks.length===4)
   if(k==='pick'&&p.picks.includes(v))announce(root,p.picks.length+' / 4 ausgewählt')
   return
  }
  if(k==='adopt'||k==='pairAC'){
   const next=k==='adopt'?adopt(products().get(v),p):adopt(products().get('50888311865691'),p)
   if(!next)return
   if(saveCopy(s)!=='Anlage lokal gesichert.'){announce(root,'Kopie konnte nicht gesichert werden. Datei zuerst unter Anlagen sichern.');return}
   s.shop=freshShop();s.p=next;s.index=k==='pairAC'||products().get(v)?.inv?.id==='sf2400acinv'?1:0;s.tab=1
   evaluate(true);announce(root,'Vorherige Anlage gesichert. Eigener Test mit gleichem Haushalt und Standort.');return
  }
  if(k==='single'){
   delete p.rigs[s.index].installed
   Object.assign(p.rigs[s.index],{offerVariant:undefined,towerPacks:undefined,capacity:0,route:'auto',group:undefined,kit:'',price:null})
   if(!s.index)p.rigs.slice(1).forEach(b=>b.price=null)
   evaluate(true);return
  }
  if(k==='jumpPicks'){root.querySelector('#l-selection').scrollIntoView({block:'start'});return}
  if(k==='evaluatePicks'){s.scored=evaluateProducts(p);refreshShop(true);return}
  if(k==='backupRig'&&p.rigs[j]){
   s.index=j;set();root.querySelector('[data-act="backupRig:'+j+'"]')?.focus({preventScroll:true});return
  }
  if(k==='protect'){
   const sel=p.backup.loads
   p.backup.loads=sel.includes(j)?sel.filter(i=>i!==j):[...sel,j]
   set();saveDraft(s);root.querySelector('[data-act="protect:'+j+'"]')?.focus({preventScroll:true});return
  }
  if(k==='edit'||k==='source'){s.index=j;navigate(k==='edit'?1:5);return}
  if(k==='save'){const text=saveCopy(s);set();announce(root,text);return}
  if(k==='csv'){csv(s);return}
  if(k==='rawArchive'){
   try{download('Mini-Power-Archiv.json',localStorage.getItem(storageId)??'[]','application/json')}catch{announce(root,'Browser-Speicher nicht verfügbar.')}
   return
  }
  if(k==='file'){download('Mini-Power-Anlage.json',JSON.stringify(p,null,2),'application/json');return}
  if(k==='template'){download('Mini-Power-Viertelstunden.csv',template(),'text/csv;charset=utf-8');return}
  if(k==='meterfile'){
   const file=document.createElement('input');file.type='file';file.accept='.csv'
   file.onchange=async()=>{
    try{
     if(!file.files[0])return
     if(file.files[0].size>3000000)throw Error('Datei größer als 3 MB.')
     const readings=loadFromCsv(await file.files[0].text())
     if(!root.open)return
     Object.assign(s.p,{profile:'import',readings,addHome:false})
     evaluate(true);announce(root,'Jahr übernommen. Geplante Geräte sind zunächst ausgenommen.')
    }catch(e){announce(root,e.message)}
   }
   file.click();return
  }
  if(k==='import'){
   const file=document.createElement('input');file.type='file';file.accept='.json'
   file.onchange=async()=>{
    try{
     if(!file.files[0])return
     if(file.files[0].size>2000000)throw Error('Datei ist zu groß.')
     const next=fromString(await file.files[0].text())
     if(!root.open)return
     s.shop=freshShop();s.p=next;rewind();s.tab=s.index=0;evaluate(true);announce(root,'Testanlage geladen.')
    }catch(error){announce(root,error instanceof LockedModel?error.message:'Ungültige Testdatei. Bisherige Anlage bleibt bestehen.')}
   }
   file.click();return
  }
  if(k==='play'){
   if(s.playing){stop();saveDraft(s);set();return}
   s.playing=true;set()
   let prev=performance.now(),carry=0
   timer=setInterval(()=>{
    const ms=performance.now();carry+=document.hidden||settingsOpen()?0:Math.min(500,ms-prev)*s.tempo/300000;prev=ms
    if(carry<1)return
    s.step+=Math.floor(carry);carry%=1
    if(s.step>287){
     s.day+=Math.floor(s.step/288);s.step%=288
     if(s.day>=365){s.day=364;s.step=287;stop();saveDraft(s)}
     set()
    }else paintDay(root,s)
   },100);return
  }
  if(k==='new'){s.shop=freshShop();s.p=freshBench();rewind();s.index=0;s.tab=0}
  if(k==='load'||k==='delete'){
   const {list,raw,rows}=projectsRead(),chosen=list.find(x=>x.id===j)
   if(s.archiveSnapshot!==raw){s.pending=0;set();announce(root,'Archiv wurde geändert. Auswahl bitte prüfen.');return}
   if(!chosen){announce(root,'Diese Anlage ist hier nicht mehr vorhanden.');return}
   if(k==='delete'){
    if(j!==s.pending){s.pending=j;set();return}
    try{rows.splice(chosen.pos,1);const ok=writeArchive(raw,rows);s.pending=0;set();announce(root,ok?'Gesicherte Kopie entfernt.':'Archiv wurde geändert. Auswahl bitte prüfen.')}catch{announce(root,'Lokales Speichern gesperrt.')}
    return
   }
   s.shop=freshShop();s.p=chosen.plant;rewind();s.tab=s.index=0
  }
  if(k==='useprice'){
   const v=s.result.runs[s.index].rig
   const price=v.kit?.price??v.b?.price
   if(s.index&&price>0&&!v.extra&&!v.expansion&&!p.rigs[s.index].capacity)p.rigs[s.index].price=price
  }
  if(k==='clone'&&p.rigs.length<4){
   p.rigs.push({...p.rigs[j],price:null});s.index=p.rigs.length-1;s.tab=1
  }
  if(k==='remove'&&j>0){p.rigs.splice(j,1);s.index=Math.min(j,p.rigs.length-1)}
  if(k==='addload'){
   if(p.home.length>=60){announce(root,'Im Test sind bis zu 60 Verbraucher möglich.');return}
   p.home.push(loadItem(root.querySelector('#l-new').value))
  }
  if(k==='delload')removeLoad(p,j)
  evaluate(!['delload','addload'].includes(k))
  if(k==='addload')root.querySelector('.l-load:last-child')?.scrollIntoView({block:'nearest'})
 })
 for(const type of ['keydown','keyup','pointerdown','pointerup','wheel','touchstart','touchend'])root.addEventListener(type,e=>e.stopPropagation())
 root.addEventListener('close',()=>{stop();s.surface?.dispose();disposeLabRenderer();clearTimeout(root.hide);root.remove();if(current===root){if(!upgrade)saveDraft(s);current=null}},{once:true})
 current=root
 try{
  if(force3D||compareSecond||raw)evaluate(true)
  else quickCompare()
  root.showModal()
  if(compareSecond)root.querySelector('[data-act="linkTest"]')?.click()
  if(!upgrade&&(game||raw)){
   const message=saveCopy(s)
   if(s.tab!==-1||message!=='Anlage lokal gesichert.')announce(root,message)
  }
  if(err)announce(root,err)
 }catch(e){current=null;s.surface?.dispose();disposeLabRenderer();root.remove();throw e}
}
export function labHandoff(){
 const hash=location.hash
 if(!/^#labor(?:=|3d$|$)/.test(hash))return
 let p=null,msg=''
 if(hash.startsWith('#labor=')){
  try{
   if(hash.length>300000)throw Error()
   p=fromString(new TextDecoder().decode(Uint8Array.from(atob(hash.slice(7)),c=>c.charCodeAt(0))))
  }catch{msg='Übernahme fehlgeschlagen. Bitte unter Anlagen die JSON-Datei öffnen.'}
 }
 try{history.replaceState(null,'',location.pathname+location.search)}catch{}
 openLab(null,null,p,msg,hash==='#labor3d')
}
