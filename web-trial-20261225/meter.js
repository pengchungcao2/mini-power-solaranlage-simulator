import {meterFor,meterFixed,meterFamily,meters,meterOptions,meterMatch,meterIdOf,receiptMeter} from '../src/smart-meter.js'
import {chooseMeter} from '../src/purchase.js'
import {device} from '../src/rules.js'
export const meterName=meterFor
export function meterChoice(g,B){
 const model=g.dev||g.plan.design?.dev
 if(g.receipt||!meterFor(model))return ''
 const name=meterFor(model,g.plan.meterId)||meterFor(model)
 return B('meter:switch','<small>'+(meterFixed(model)?'Set-Zähler':'Zähler wählen')+' · Z</small><b>'+name+'</b>','Repeat2','meterChoice')
}
export function meterList(model,current,hub){
 const options=meterOptions(model,hub)
 if(!options.length)return ''
 const available=options.map(key=>{
  const {note}=meterMatch(model,key,hub)
  return '<button type="button" data-pick-meter="'+key+'" aria-pressed="'+(key===current)+'"><span>'+meters[key]+
   (note?'<small>'+note+'</small>':'')+'</span><b aria-hidden="true">'+(key===current?'✓':'')+'</b></button>'
 }).join('')
 const excluded=new Map()
 for(const key of Object.keys(meters)){
  const {status,note}=meterMatch(model,key,hub)
  if(status==='compatible')continue
  const title=({incompatible:'Nicht kompatibel',unknown:'Nicht bestätigt',fixed:'Im Set festgelegt'})[status]
  const group=title+' · '+note
  if(!excluded.has(group))excluded.set(group,[])
  excluded.get(group).push(meters[key])
 }
 if(model==='sxt500'||model==='sxt500pro')excluded.set('Nicht bestätigt · Der Hersteller nennt kein genaues Modell.',['bitShake'])
 return '<div class="meterAvailable">'+available+'</div><details><summary>Unpassende und ungeprüfte Zähler</summary>'+
  [...excluded].map(([reason,names])=>'<p><b>'+reason+'</b>'+names.join(' · ')+'</p>').join('')+'</details>'
}
export function openMeterChoice(g,refresh){
 const model=g.dev||g.plan.design?.dev
 if(g.receipt||!['layout','place','device','order'].includes(g.phase)||!meterFor(model)||document.querySelector('dialog[open]'))return
 const dialog=document.createElement('dialog')
 dialog.className='meterPicker'
 dialog.setAttribute('aria-labelledby','meterPickerHeading')
 const current=g.offer?.meterId&&g.phase==='order'?g.offer.meterId:g.plan.meterId??meterOptions(model)[0]
 dialog.innerHTML='<header><div><small>'+device(model).name+'</small><h2 id="meterPickerHeading">Smart Meter '+(meterFixed(model)?'im Set':'wählen')+'</h2></div>'+
  '<button type="button" aria-label="Schließen" data-dismiss>×</button></header>'+
  '<div class="meterScroll"><p>Ein Zähler pro System · im Spiel inklusive</p>'+meterList(model,current)+'</div>'
 dialog.addEventListener('keydown',e=>e.stopPropagation())
 dialog.addEventListener('close',()=>dialog.remove(),{once:true})
 dialog.addEventListener('click',e=>{
  if(e.target.closest('[data-dismiss]'))return dialog.close()
  const key=e.target.closest('[data-pick-meter]')?.dataset.pickMeter
  if(!key)return
  if(key===current)return dialog.close()
  if(model!==(g.dev||g.plan.design?.dev)||!chooseMeter(g,key))return
  dialog.close()
  refresh()
 })
 document.body.append(dialog)
 dialog.showModal()
 dialog.querySelector('[aria-pressed=true]')?.focus()
}
function gauge(family,on){
 if(family==='IR'||family==='P1')return '<path d="M34 66v9" stroke="#90a5b1" stroke-width="5"/>'+
  (family==='IR'?'<circle cx="34" cy="37" r="29" fill="#dce8f0"/><circle cx="34" cy="37" r="22" fill="#243f52"/>':
   '<rect x="14" y="8" width="40" height="58" rx="7" fill="#243f52" stroke="#dce8f0" stroke-width="3"/>')+
  '<circle cx="34" cy="25" r="4" fill="'+(on?'#63edc7':'#62768c')+'"/><text x="34" y="48" font-size="12">'+family+'</text>'
 if(family==='AE1X0')return '<path d="M28 4l16-4h9v24h-3v26h3v19l-16 5H23V56h-4V23h4V4z" fill="#171c22" stroke="#8ca4ae"/>'+
  '<path d="M23 4h14v19H23zM19 23h18l-3 5H19zM23 56h14v17H23z" fill="#44494e"/>'+
  '<rect x="20" y="28" width="14" height="27" rx="1" fill="#080d12"/><path d="M23 31h8m-7 2h6" stroke="#dce6ee"/>'+
  '<g fill="'+(on?'#55ccff':'#62686c')+'"><circle cx="30" cy="37" r="1.2"/><circle cx="30" cy="41" r="1.2"/><circle cx="30" cy="45" r="1.2"/></g>'+
  '<circle cx="27" cy="50" r="2.3" fill="#424a52"/><circle cx="30" cy="61" r="1.7" fill="#dfb251"/>'
 if(family==='DTSU666-H')return '<rect x="7" width="54" height="75" rx="2" fill="#d9e0e1"/>'+
  '<path d="M12 4h2m40 0h2M12 71h2m40 0h2" stroke="#34404c" stroke-width="2"/>'+
  '<rect x="6" y="20" width="56" height="35" rx="2" fill="#fafafa" stroke="#a9b5b9"/>'+
  '<path d="M9 22h50v2H23l-2 2H9z" fill="#19a9e3"/><rect x="19" y="29" width="37" height="12" rx="1" fill="#394637"/>'+
  (on?'<text x="37" y="38" font-size="8">kWh</text>':'')+
  '<path d="M19 47h2m5 0h7m3 0h7m3 0h7" stroke="#19a9e3" stroke-width="5"/>'
 return '<rect x="6" width="56" height="75" rx="4" fill="#dce5e7"/><path d="M14 8h2m17 0h2m17 0h2M14 67h2m17 0h2m17 0h2" stroke="#788c97" stroke-width="6"/>'+
  '<rect x="5" y="16" width="58" height="43" rx="3" fill="#eef2f1"/><rect x="12" y="23" width="44" height="14" rx="2" fill="#102536"/>'+
  '<text x="34" y="34" fill="#66e8c1" font-size="10">'+(on?'kWh':'–')+'</text><text x="34" y="49" fill="#27343a" font-size="8">'+family+'</text>'
}
function diagram(n,family){
 const instrument=(x,y,on)=>'<g data-meter="'+family+'" transform="translate('+x+' '+y+')">'+gauge(family,on)+'</g>'
 const cabinet='<g transform="translate(49 10)"><rect width="117" height="108" rx="8" fill="#152e41" stroke="#84aabd" stroke-width="3"/><rect x="10" y="9" width="96" height="90" rx="4" fill="#1e3d50"/><path d="M99 48v15" stroke="#adc4ce" stroke-width="4" stroke-linecap="round"/></g>'
 const wave='<path d="M128 66h87" stroke="#64edc4" stroke-width="4" stroke-dasharray="6 6"/>'
 const phone='<rect x="228" y="8" width="66" height="116" rx="12" fill="#102637" stroke="#92b9c9" stroke-width="3"/><path d="M251 17h20 M252 115h18" stroke="#84aabd" stroke-width="3" stroke-linecap="round"/><path d="M247 65h28 M261 51v28" stroke="#ffc143" stroke-width="4"/>'
 const roof='<path d="M143 55l37-31 37 31" fill="none" stroke="#64edc4" stroke-width="5"/><path d="M151 53h58v41h-58z" fill="#40627a"/><path d="M160 65h12v12h-12z" fill="#64edc4"/><path d="M184 65h15v29h-15z" fill="#0e2331"/>'
 const array='<path d="M27 29h79v60h-79z" fill="#234862" stroke="#9abece" stroke-width="2"/><path d="M54 29v60M80 29v60M27 44h79M27 59h79M27 74h79" stroke="#b9dbe6"/>'
 const art=[
  cabinet+instrument(219,25,false)+'<text x="106" y="139">Zählerschrank</text><text x="253" y="122" fill="#64edc4">Paket 03</text>',
  cabinet+instrument(71,26,true)+'<path d="M221 66l20 19 40-45" stroke="#ffc143" stroke-width="8" fill="none" stroke-linecap="round"/><text x="251" y="119">Geprüft</text>',
  instrument(61,27,true)+wave+phone,
  array+roof+instrument(262,22,true)+'<path d="M114 64h25l-8-7m8 7-8 7" stroke="#64edc4" fill="none" stroke-width="3"/><path d="M219 64h34" stroke="#ffc143" stroke-width="3"/><text fill="#64edc4" x="65" y="123">PV 300 W</text><text x="180" y="123">Haus 420 W</text><text fill="#ffc143" x="294" y="123">Netz ?</text>'
 ]
 return '<svg class="meterArt" viewBox="0 0 360 150" fill="#e1eff8" aria-hidden="true" font-size="14" font-weight="800" text-anchor="middle">'+art[n]+'</svg>'
}

export function meterGuide(g,B){
 const n=g.smartPage||0,id=g.receipt.model
 const label=receiptMeter(g.receipt),key=meterIdOf(label)
 const name=key||/^Smart Meter · (Funk|LAN) · Spielmodell$/.test(label)?label:meterFor(id)
 const pairing=key&&meterMatch(id,key,g.receipt.rig?.hub)
 const heads=['Wo wird gemessen?','Einbau durch die Elektrofachkraft','In der Spiel-App verbinden','Was zeigt der Smart Meter an?']
 const steps=['Messort','Einbau','App','Messwert']
 const captions=['Bezug und Einspeisung','Schrank geschlossen lassen',key?'Zähler aus Paket 03':'Unabhängige Hausmessung','Beispiel mit ruhender Batterie']
 const body=[
 'Die Fachkraft prüft Gerät und Messort. Der Smart Meter erfasst den Austausch mit dem Stromnetz. Der vorhandene Stromzähler bleibt bestehen.',
 'Nur die Elektrofachkraft montiert und prüft das Gerät. Nach ihrer Freigabe übernimmst du die App.',
 key?'<span>'+(pairing.note||'Vergleiche den Namen des Messgeräts mit der Bestellung.')+'</span> <span>Die Kopplung wird nur simuliert.</span>':
 'Dieses ältere Spielmodell steuert den Wechselrichter nicht. Die Kopplung wird nur simuliert.',
 g.wrongReading?'Das Haus braucht 120 W mehr, als die Anlage liefert. Versuche es noch einmal.':'Die Anlage liefert 300 W. Das Haus braucht 420 W. Welche Leistung zeigt das Messgerät am Netzanschluss?'
 ]
 const actions=['Fachbetrieb beauftragen','Übergabe bestätigen','In der Spiel-App koppeln']
 const next=n===3?'<div class="meterAnswers">'+B('meter:1','1 · 120 W Netzbezug')+B('meter:2','2 · 120 W Einspeisung')+'</div>':B('meter:next',actions[n]+' · E','ArrowRight','main')
 return '<section class="meterGuide" data-meter-step="'+n+'" aria-label="Smart Meter"><div class="meterHead"><span class="micro">Smart Meter</span><b>'+name+'</b></div>'+
 '<div class="meterSteps">'+steps.map((s,i)=>'<span class="'+(i===n?'current':i<n?'passed':'')+'">'+s+'</span>').join('')+'</div>'+
 '<h2>'+heads[n]+'</h2><div class="meterScene">'+diagram(n,meterFamily(name))+'<div><b>'+captions[n]+'</b><p role="status" class="'+(g.wrongReading?'retry':'')+'">'+body[n]+'</p></div></div>'+
 '<div class="meterActions">'+(n?B('meter:back','Zurück','ArrowLeft'):'')+next+'</div>'+
 '<small>Simulation · Arbeiten im Zählerschrank nur durch eine Elektrofachkraft.</small></section>'
}
