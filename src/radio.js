import t0 from './radio/Morgenlicht.mp3'
import t1 from './radio/Uferweg.mp3'
import t2 from './radio/Wolkenzug.mp3'
import t3 from './radio/Feierabend.mp3'
import t4 from './radio/Tautropfen.mp3'
import t5 from './radio/Sonnenhang.mp3'
import t6 from './radio/Nordfenster.mp3'
import t7 from './radio/Regengarten.mp3'
import t8 from './radio/Abendrot.mp3'
import t9 from './radio/Sternwarte.mp3'
const library=[['Morgenlicht',t0],['Uferweg',t1],['Wolkenzug',t2],['Feierabend',t3],['Tautropfen',t4],['Sonnenhang',t5],['Nordfenster',t6],['Regengarten',t7],['Abendrot',t8],['Sternwarte',t9]]
import './radio.css'
import {audioLevel,channelValue,setAudioOption} from './audio-settings.js'

// One player survives every DOM refresh and every simulation speed.
let player,bound=false,issue=false,track=0,request=0
try{
 const n=Number(localStorage.getItem('mp-track-2027'))
 if(Number.isInteger(n)&&library[n])track=n
}catch{}
const playing=()=>!!player&&!player.paused
const icon='<svg aria-hidden="true" viewBox="0 0 24 24" width="21" height="21" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M4 8 19 2M4 8H20Q22 8 22 10V19Q22 21 20 21H4Q2 21 2 19V10Q2 8 4 8Z"/><circle cx="8" cy="14.5" r="3"/><path d="M14 13h4M14 16h2"/></svg>'
function sync(){
 const active=playing(),level=channelValue('radio')
 if(player){
  const gain=audioLevel('radio')
  player.muted=gain===0
  player.volume=gain
 }
 for(const v of document.querySelectorAll('.mp-tuner select[data-song]'))v.value=String(track)
 for(const b of document.querySelectorAll('[data-radio="open"]'))b.classList.toggle('tuned',active)
 for(const b of document.querySelectorAll('[data-radio="play"]')){
  b.textContent=active?'Pause':'Abspielen';b.setAttribute('aria-pressed',String(active))
 }
 for(const v of document.querySelectorAll('.mp-tuner output'))v.textContent=issue?'Audio nicht verfügbar':Math.round(level)+' %'
 for(const v of document.querySelectorAll('.mp-tuner input'))v.value=level
}
const volume=v=>setAudioOption('radio',v)
async function toggle(next){
 const id=++request, select=Number.isInteger(next)
 if(select){
  track=(next+library.length)%library.length
  try{localStorage.setItem("mp-track-2027",String(track))}catch{}
 }
 issue=false
 if(!select&&player&&!player.paused){player.pause();return sync()}
 // A single-file build may show the menu while the last tracks are still
 // being parsed. Resolve only the requested track, retaining the latest tap.
 const audio=library[track][1]
 let src
 if(!player||select&&player.dataset.track!==String(track)){
  src=typeof audio==='function'?audio():audio
  if(!src&&typeof audio==='function'&&document.readyState==='loading'){
   await new Promise(done=>document.addEventListener('DOMContentLoaded',done,{once:true}))
   if(id!==request)return
   src=audio()
  }
  if(!src){issue=true;return sync()}
 }
 if(!player){
  player=new Audio(src)
  player.loop=true
  for(const type of ['playing','pause','error'])player.addEventListener(type,sync)
 }else if(select && player.dataset.track!==String(track)){
  player.pause()
  player.src=src
 }
 player.dataset.track=String(track)
 sync()
 try{await player.play()}catch(e){if(id===request)issue=e.name!=='AbortError'}
 sync()
}
function bind(){
 if(bound)return
 bound=true
 window.addEventListener('mp-audio-change',e=>{if(e.detail!=='effects')sync()})
 document.addEventListener('click',e=>{
  const k=e.target.closest?.('[data-radio]')?.dataset.radio
  if(k==='play')toggle()
  if(k==='open')sync()
 })
 document.addEventListener('change',e=>{
  if(e.target.matches('.mp-tuner select[data-song]'))toggle(+e.target.value)
 })
 document.addEventListener('input',e=>{if(e.target.matches('.mp-tuner input'))volume(e.target.value)})
 window.addEventListener('keydown',e=>{
  if(e.ctrlKey||e.altKey||e.metaKey||!['F3','F5','F6','F7','F8'].includes(e.code))return
  e.preventDefault()
  if(e.code==='F3'||e.code==='F5'){if(!e.repeat)toggle(track+(e.code==='F5'?1:-1));return}
  if(e.code==='F6'){if(!e.repeat)toggle()}else volume(channelValue('radio')+(e.code==='F7'?-10:10))
 },true)
}
export function radio(id){
 bind()
 const el='mp-tuner-'+id,level=channelValue('radio')
 return '<button type="button" class="mp-dial round'+(playing()?' tuned':'')+'" aria-label="Radio" title="Radio · F6" data-radio="open" popovertarget="'+el+'">'+icon+'</button>'+
 '<div class="mp-tuner" id="'+el+'" popover="auto" role="group" aria-label="Mini Power Radio">'+
 '<div><strong>Mini Power Radio</strong><button type="button" data-radio="play" aria-pressed="'+playing()+'">'+(playing()?'Pause':'Abspielen')+'</button></div>'+
 '<select data-song aria-label="Musiktitel">'+library.map(([name],i)=>'<option value="'+i+'"'+(i===track?' selected':'')+'>'+String(i+1).padStart(2,'0')+'　'+name+'</option>').join('')+'</select>'+
 '<label><span>Lautstärke</span><input aria-label="Lautstärke" type="range" min="0" max="100" step="1" value="'+level+'"><output>'+level+' %</output></label></div>'
}
