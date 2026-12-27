import {eventControl} from './event-target.js'
// Solarwerk stores the angle west of south. The dial faces north, with
// bearings increasing clockwise, including in the keyboard control.
export const directions=[[0,'Süd'],[45,'Südwest'],[90,'West'],[135,'Nordwest'],[180,'Nord'],[-135,'Nordost'],[-90,'Ost'],[-45,'Südost']]
const wrap=n=>(n%360+360)%360
const bearing=az=>wrap(az+180)
const label=az=>directions[wrap(Math.round(az/45))%8][1]+' · '+bearing(az)+'°'
export function compass(az){
 return '<div class="compass" data-compass tabindex="0" role="slider" aria-label="Hausausrichtung" aria-valuemin="0" aria-valuemax="359" aria-valuenow="'+bearing(az)+'" aria-valuetext="'+label(az)+'">'+
  '<svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="48" fill="#0b1f2fea" stroke="#c0dfde9c"/>'+
  '<circle cx="50" cy="50" r="31" fill="none" stroke="#ccf0ee88" stroke-width="4" stroke-dasharray="1 3.058"/>'+
  '<text x="50" y="16" fill="#ffbf3e">N</text><text x="50" y="92">S</text><text x="10" y="54">W</text><text x="90" y="54">O</text>'+
  '<g class="needle" transform="rotate('+bearing(az)+' 50 50)"><path fill="#fcb943" d="M50 17L59 52L50 48L41 52Z"/><path fill="#a2c3c4" d="M50 82L58 52L50 48L42 52Z"/></g>'+
  '<circle cx="50" cy="50" r="4" fill="#fff"/></svg><span>'+label(az)+'</span></div>'
}
export function bindCompass(ui,rotate){
 let pointer
 function turn(dial,next){
  const deg=wrap(Math.round(next)),az=deg===0?180:deg-180
  dial.querySelector('.needle').setAttribute('transform','rotate('+deg+' 50 50)')
  dial.querySelector('span').textContent=label(az)
  dial.setAttribute('aria-valuenow',deg)
  dial.setAttribute('aria-valuetext',label(az))
  const field=ui.querySelector('[data-param="azimuth"]')
  field.querySelector('[data-bearing]')?.remove()
  if(!directions.some(([d])=>az===d)){
   const opt=new Option(label(az),az)
   opt.dataset.bearing='';field.add(opt)
  }
  field.value=az
  rotate(az,pointer?.start)
 }
 function drag(e){
  if(pointer?.id!==e.pointerId)return
  const dial=pointer.dial,r=dial.querySelector('svg').getBoundingClientRect()
  const x=e.clientX-r.left-r.width/2,y=e.clientY-r.top-r.height/2
  if(Math.hypot(x,y)>5)turn(dial,Math.atan2(x,-y)*180/Math.PI)
 }
 ui.addEventListener('pointerdown',e=>{
  const dial=eventControl(e,'[data-compass]')
  if(!dial||e.button!==0||!e.isPrimary)return
  e.preventDefault();dial.setPointerCapture(e.pointerId)
  pointer={id:e.pointerId,dial,start:e.timeStamp};drag(e)
 })
 ui.addEventListener('pointermove',drag)
 ui.addEventListener('lostpointercapture',e=>{if(pointer?.id===e.pointerId)pointer=null})
 ui.addEventListener('keydown',e=>{
  const dial=eventControl(e,'[data-compass]')
  if(!dial)return
  const step={ArrowLeft:-1,ArrowRight:1,ArrowDown:-1,ArrowUp:1,PageUp:45,PageDown:-45}[e.key]
  if(!step&&e.key!=='Home'&&e.key!=='End')return
  e.preventDefault()
  turn(dial,step?Number(dial.getAttribute('aria-valuenow'))+step:e.key==='Home'?0:359)
 })
}
