import {Settings,X,Volume2,Monitor,Check} from 'lucide'
import {settingsOpen,settingsIcon as icon} from './settings-session.js'
import {audioOptions,setAudioOption} from './audio-settings.js'
import {languagePicker} from './languages.js'
import {displayOptions,setDisplayOption} from './display-settings.js'
import './game-settings.css'

function audioRow({key,label}){
 return '<label class="mp-volume"><span>'+label+'</span>'+
  '<input type="range" min="0" max="100" step="1" data-audio="'+key+'" aria-label="'+label+'">'+
  '<output aria-hidden="true"></output></label>'
}
function displayRow({key,label,options}){
 const dimensions=key==='resolution'?'<small data-buffer-size translate="no"></small>':''
 return '<div class="mp-video"><span id="mp-title-'+key+'"><span>'+label+'</span>'+dimensions+'</span>'+
  '<div class="mp-picks" role="radiogroup" aria-labelledby="mp-title-'+key+'">'+
  options.map(({value,label})=>'<label><input type="radio" name="'+key+'" value="'+value+'"><span>'+label+'</span></label>').join('')+
  '</div></div>'
}

// A modal above the active screen (including native lab dialogs). Keep
// the previous screen mounted so its scroll position and edits survive.
export function bindSettings({pause,resume,preview}){
 const panel=document.createElement('dialog')
 panel.id='mp-settings'
 panel.setAttribute('aria-labelledby','mp-settings-title')
 document.body.append(panel)
 let opened,previous,popover,returning=false
 function syncAudio(){
  for(const {key,value} of audioOptions()){
   const el=panel.querySelector('[data-audio="'+key+'"]')
   if(!el)continue
   el.value=value
   el.style.setProperty('--level',value+'%')
   el.setAttribute('aria-valuetext',value+' Prozent')
   el.nextElementSibling.value=value+' %'
  }
 }
 function syncDisplay(){
  for(const {key,value} of displayOptions()){
   for(const input of panel.querySelectorAll('input[name="'+key+'"]'))input.checked=input.value===value
  }
  // Show the actual 3D allocation, including automatic scaling and hard
  // device limits. A multi-camera lab shares a single drawing surface.
  const canvas=document.querySelector('dialog[open] .v-grid canvas.v-image')||
   (document.body.dataset.screen!=='home'&&document.getElementById('world'))
  const gl=canvas?.dataset?.quality&&canvas.dataset.quality!=='plan'&&canvas.getContext('webgl2')
  const size=panel.querySelector('[data-buffer-size]')
  size.textContent=gl&&gl.drawingBufferWidth>1?' '+gl.drawingBufferWidth+' × '+gl.drawingBufferHeight+' px':''
 }
 function status(message=''){
  const field=panel.querySelector('[role=status]')
  field.textContent=message
  field.hidden=!message
 }
 let info=false,direct=false
 function information(){
  info=true
  panel.innerHTML=`<div class="mp-settings-shell">
   <div class="mp-settings-heading"><h2 id="mp-settings-title">Spielhinweise</h2>
    <button type="button" autofocus data-settings-close aria-label="Schließen">${icon(X)}</button></div>
   <div class="mp-settings-body mp-info" tabindex="0">
    <section><h3>Sicher spielen</h3>
     <p>Geld, Bestellungen und Freigaben gelten nur im Spiel. Erträge, Preise und Einsparungen sind Modellwerte. Sie können von der Realität abweichen.</p>
     <p>Das Spiel und die Berichte sind keine Montageanleitung. Lass reale Anlagen von einer Elektrofachkraft prüfen.</p></section>
    <section><h3>Datenschutz</h3>
     <p>Diese Offline-Version speichert Einstellungen, Fortschritt und Spielstände lokal im Browser. Du brauchst kein Konto. Verwende Spielnamen ohne persönliche Angaben.</p>
     <p>Zum Entfernen der lokalen Daten die Website-Daten des Spiels im Browser löschen. Sichere wichtige Spielstände vorher. Exportierte Dateien und Berichte bleiben separat auf deinem Gerät. Prüfe sie, bevor du sie weitergibst.</p></section>
    <section><h3>Impressum</h3>
     <p>Mini Power · New Power GmbH<br>Aschauer Straße 32, 81549 München, Deutschland<br>Geschäftsführer Yun Zhou</p>
     <p>Amtsgericht München · HRB 229456<br>USt-IdNr. DE310927020</p>
     <p>info@miniminipower.com · +49 89 940056911</p></section>
   </div><div class="mp-settings-actions"><div translate="no">Mini Power · 1.001</div><button type="button" data-settings-close>${icon(Check)}Verstanden</button></div></div>`
  if(panel.open)panel.querySelector('[data-settings-close]').focus()
 }
 function open(showInfo=false){
  if(settingsOpen())return
  previous=document.activeElement
  popover='showPopover' in HTMLElement.prototype&&document.querySelector('.mp-tuner:popover-open')
  direct=showInfo
  if(showInfo)information()
  else settings()
  opened=performance.now()
  panel.showModal()
  pause()
 }
 function settings(){
  info=false
  panel.innerHTML='<div class="mp-settings-shell">'+
   '<div class="mp-settings-heading">'+icon(Settings)+'<h2 id="mp-settings-title">Einstellungen</h2>'+languagePicker()+
   '<button type="button" autofocus data-settings-close aria-label="Schließen">'+icon(X)+'</button></div>'+
   '<div class="mp-settings-body">'+
   '<section><h3>'+icon(Volume2)+'Audio</h3>'+audioOptions().map(audioRow).join('')+'</section>'+
   '<section><h3>'+icon(Monitor)+'Grafik</h3>'+displayOptions().map(displayRow).join('')+
   '<span class="mp-adapt">Bei Hoch und Maximal passt Auto die 3D-Auflösung an die Leistung an. Menüs bleiben scharf.</span></section>'+
   '</div>'+
   '<div class="mp-settings-actions"><div><button type="button" data-settings-info aria-label="Spielhinweise, Impressum und Datenschutz">Spielhinweise</button>'+
   '<span role="status" hidden></span></div><button type="button" data-settings-close>'+icon(Check)+'Fertig</button></div></div>'
  syncAudio();syncDisplay()
  if(panel.open)panel.querySelector('[data-settings-info]').focus()
 }
 function close(){
  if(!panel.open)return
  if(info&&!direct){settings();return}
  info=false
  panel.close()
  resume(performance.now()-opened)
  if(popover?.isConnected&&!popover.matches(':popover-open'))popover.showPopover()
  if(previous?.isConnected)previous.focus({preventScroll:true})
  previous=popover=null
 }
 panel.addEventListener('cancel',e=>{e.preventDefault();close()})
 panel.addEventListener('click',e=>{
  if(e.target.closest?.('[data-settings-close]'))close()
  else if(e.target.closest?.('[data-settings-info]'))information()
 })
 panel.addEventListener('input',e=>{
  const key=e.target.dataset.audio
  if(!key)return
  const saved=setAudioOption(key,e.target.valueAsNumber)
  syncAudio()
  status(saved?'':'Ton nur für diese Sitzung geändert.')
 })
 panel.addEventListener('change',e=>{
  const el=e.target
  if(el.type==='radio'){
   const ok=setDisplayOption(el.name,el.value)
   syncDisplay()
   status(ok?'':'Grafikmodus nicht verfügbar. Aktive Auswahl wird angezeigt.')
  }else if(['master','effects'].includes(el.dataset.audio))preview()
 })
 window.addEventListener('mp-audio-change',()=>{if(panel.open&&!info)syncAudio()})
 window.addEventListener('resize',()=>{if(panel.open&&!info)requestAnimationFrame(()=>{
  if(panel.open&&!info)syncDisplay()
 })})
 // Capture F10 before the room editor, the phone and the lab. Stop
 // game shortcuts while still letting the browser drive sliders and Tab.
 window.addEventListener('keydown',e=>{
  const shortcut=e.key==='F10'&&!e.altKey&&!e.ctrlKey&&!e.metaKey&&!e.shiftKey
  if(e.key==='Escape'&&returning&&e.repeat){
   e.preventDefault();e.stopImmediatePropagation();return
  }
  if(shortcut||panel.open&&e.key==='Escape'){
   e.preventDefault();e.stopImmediatePropagation()
   returning=e.key==='Escape'
   if(!e.repeat)panel.open?close():open()
  }else if(panel.open&&e.key==='Tab'){
   const first=panel.querySelector('[data-settings-close]'),last=panel.querySelector('.mp-settings-actions [data-settings-close]')
   if(e.target===(e.shiftKey?first:last)){
    e.preventDefault();(e.shiftKey?last:first).focus({preventScroll:true})
   }
  }else if(panel.open&&(!panel.contains(e.target)||/^F[35678]$/.test(e.key))){
   e.preventDefault();e.stopImmediatePropagation()
  }
 },true)
 window.addEventListener('keyup',e=>{if(e.key==='Escape')returning=false},true)
 window.addEventListener('click',e=>{
  if(panel.open)return
  const about=!!e.target.closest?.('[data-settings-info]')
  if(!about&&!e.target.closest?.('[data-settings-open]'))return
  e.preventDefault();e.stopImmediatePropagation();open(about)
 },true)
 for(const event of ['click','pointerdown','pointerup','pointercancel','wheel','touchstart','touchend','keydown','keyup','input','change']){
  panel.addEventListener(event,e=>e.stopPropagation())
 }
 return {open,close}
}
