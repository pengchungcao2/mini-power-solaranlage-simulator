import {eventControl} from './event-target.js'
import {outletName} from './ac-outlet.js'
import {device,initialRig} from './rules.js'
import {meterFor} from './smart-meter.js'
import {bothMicros} from './wiring.js'
import {maxPorts} from './solarbank-max-spec.js'

// A handover authorises the model interaction. It does not energise the AC side.
export function wiredForAC(g){
 const n=g.plan.count,d=device(g.dev)
 if(!d||g.planning||g.checked||g.result||!g.readyAC||g.loc==null||g.loosePort!=null)return false
 if(d.id==='sbmax'&&!maxPorts(g.cables))return false
 if(g.assemblyDevice&&g.bench&&g.bench.phase!==6)return false
 const limit=initialRig(g.plan,g.dev,g.receipt)?.ports??d.ports
 return g.cables?.length===n&&g.built?.length===n&&n>0&&g.built.every(Boolean)&&bothMicros(g)&&
  g.cables.every(port=>Number.isInteger(port)&&port>0&&port<=limit)
}
export function needsMeter(g,exercise){
 return !!(exercise&&meterFor(g.dev)&&g.receipt?.items?.some(item=>item.meter)&&g.smartPage!==4)
}
export function readyForAC(g,exercise){
 return g.phase==='check'&&g.gridApprovedFor===g.dev&&wiredForAC(g)&&!needsMeter(g,exercise)
}
export function restoreAC(g,exercise){
 if(g.phase!=='meter'&&g.phase!=='check')return
 if(g.checked&&g.result){g.phase='summary';return}
 // Before interactive docking, ac meant the operator had accepted the handover.
 if(!g.gridApprovedFor&&g.ac){g.gridApprovedFor=g.dev;g.ac=false}
 if(g.gridApprovedFor!==g.dev||!wiredForAC(g)){
  delete g.gridApprovedFor
  g.ac=false;g.phase='wire';return
 }
 if(needsMeter(g,exercise)){g.phase='meter';g.ac=false}
 else g.phase='check'
}
export function specialist(g){
 const d=device(g.dev)
 return !!(g.plan.id==='park'||d?.strings||d?.micros||g.receipt?.rig?.count>1)
}
const definitions='<defs>'+
 '<linearGradient id="ac-face" x1="0" x2=".6" y2="1"><stop stop-color="#fff"/><stop offset="1" stop-color="#b9ced9"/></linearGradient>'+
 '<linearGradient id="ac-body" x2="0" y2="1"><stop stop-color="#556a7c"/><stop offset=".18" stop-color="#344855"/><stop offset=".65" stop-color="#152a3a"/><stop offset="1" stop-color="#08121d"/></linearGradient>'+
 '<linearGradient id="ac-pin" x2="0" y2="1"><stop stop-color="#fffae9"/><stop offset=".3" stop-color="#ffe2a3"/><stop offset=".68" stop-color="#b89962"/><stop offset="1" stop-color="#7e6443"/></linearGradient>'+
 '<radialGradient id="ac-cup" cx=".62" cy=".66" r=".72"><stop stop-color="#f4fbfe"/><stop offset=".72" stop-color="#dee9ee"/><stop offset="1" stop-color="#93a7b3"/></radialGradient></defs>'
const socket='<rect x="-95" y="-99" width="207" height="208" rx="22" fill="#728b9f"/>'+
 '<rect x="-101" y="-105" width="205" height="207" rx="21" fill="url(#ac-face)" stroke="white" stroke-width="2"/>'+
 '<circle r="82" fill="#9baeba" stroke="#f8ffff" stroke-width="5"/><circle r="75" fill="url(#ac-cup)" stroke="#718591" stroke-width="3"/>'+
 '<path d="M-69 -20h13v40h-13M69 -20h-13v40h13" fill="#fcffff" stroke="#acbec7" stroke-width="2"/>'+
 '<path d="M-71 0h18m106 0h18" stroke="#849397" stroke-width="9"/><path d="M-71 -2h18m106 0h18" stroke="#d8e2de" stroke-width="4"/>'+
 [-26,26].map(y=>'<circle cy="'+y+'" r="13" fill="#f3f8f9" stroke="#9baeb8" stroke-width="2"/><circle cy="'+y+'" r="10" fill="#203443"/><circle cy="'+(y-2)+'" r="8" fill="#101d26"/>').join('')+
 '<circle r="7" stroke="#90a6b1" stroke-width="2" fill="#c6d6df"/><path d="M-4 0h8" stroke="#76858d" stroke-width="2"/>'
const plug='<g data-ac-pins>'+[-26,26].map(y=>'<rect y="'+(y-7)+'" width="72" height="14" rx="7" fill="url(#ac-pin)" stroke="#937948" stroke-width="1.5"/>').join('')+'</g>'+
 '<path d="M-184 -17h75v34h-75q-6 -17 0 -34Z" fill="url(#ac-body)" stroke="#081925" stroke-width="2"/>'+
 '<path d="M-175 -15v30M-165 -15v30M-155 -15v30M-145 -15v30" stroke="#738896" stroke-width="4" opacity=".8"/>'+
 '<path d="M-132 -21q3 -16 29 -21l60 -10h33v104h-33l-60 -10q-26 -5 -29 -21Z" fill="url(#ac-body)" stroke="#091925" stroke-width="3"/>'+
 '<path d="M-98 -26v52m12 -54v56m12 -58v60m12 -62v64" stroke="#688196" stroke-width="6" stroke-linecap="round"/>'+
 '<rect x="-44" y="-55" width="16" height="110" rx="7" fill="#ffb535"/><rect x="-21" y="-54" width="23" height="108" rx="7" fill="url(#ac-body)" stroke="#102435" stroke-width="3"/>'
const cabinet='<rect x="-102" y="-106" width="204" height="212" rx="16" fill="url(#ac-face)" stroke="#fff" stroke-width="2"/>'+
 '<rect x="-88" y="-92" width="176" height="184" rx="10" fill="#293e54" stroke="#7e98a4" stroke-width="3"/>'+
 '<rect x="-70" y="-72" width="140" height="144" rx="8" fill="none" stroke="#85d7ff" stroke-width="3" stroke-dasharray="9 6"/>'+
 '<path d="M-18 0v-15a18 18 0 0 1 36 0v15" fill="none" stroke="#bbd0dc" stroke-width="8"/>'+
 '<rect x="-28" y="-6" width="56" height="40" rx="7" fill="#bbd0dc"/><circle cy="11" r="7" fill="#233a4d"/>'
const permit='<rect x="-64" y="-66" width="128" height="132" rx="11" stroke="#ceddeb" stroke-width="3" fill="url(#ac-body)"/>'+
 '<path d="M0 -49L37 -37v24q0 32 -37 45q-37 -13 -37 -45v-24Z" fill="#236d63" stroke="#8ff1d6" stroke-width="4"/>'+
 '<path d="M-15 -11l12 12 22 -24" stroke="white" stroke-width="7" stroke-linecap="round" stroke-linejoin="round" fill="none"/>'+
 '<text y="53" font-size="17" font-weight="800" text-anchor="middle" fill="#eff9ff">Freigabe</text>'

export function acStation(g,swap=false){
 const id=swap?g.retrofit.order.dev:g.dev,pro=!swap&&specialist(g)
 const label=pro?'Freigabe':'AC-Stecker',target=pro?'Übergabepunkt':'Steckdose'
 const meter=swap||meterFor(id)&&g.smartPage===4
 const title=pro?'Netzfreigabe zuordnen':'AC-Stecker einstecken'
 const note=pro?'Symbolische Übergabe im Spiel. Der Fachbetrieb übernimmt den Netzanschluss.':
  'Nur im Spiel startet danach der Selbsttest. Anschluss und Start hängen vom Gerät und der Fachplanung ab.'
 return '<section class="dock task ac-station" data-ac="'+(pro?'professional':'house')+'" data-ac-state="idle" '+
  (swap?'data-retrofit-screen="work" ':'')+'aria-label="Netzanschluss">'+
  '<div class="ac-top"><span class="micro">'+(swap?'Gerätetausch':'09 · Netzanschluss · '+outletName(g.plan))+'</span><b>'+device(id).short+'</b></div>'+
  '<h2>'+title+'</h2><div class="ac-release">Freigabe durch den Fachbetrieb im Spiel'+(meter?' · Smart Meter geprüft':'')+'</div>'+
  '<svg data-ac-map viewBox="0 0 640 242" role="group" aria-label="'+label+' und '+target+'">'+definitions+
  '<g data-ac-socket transform="translate(488 119)" tabindex="0" role="button" aria-label="'+target+'" aria-disabled="true">'+
   '<rect class="ac-halo" x="-112" y="-113" width="232" height="230" rx="26"/>'+(pro?cabinet:socket)+'</g>'+
  '<g data-ac-arrow fill="none" stroke="#83d8ff" stroke-width="6" stroke-linecap="round" stroke-linejoin="round">'+
   '<path d="M303 119h47m-18 -18 18 18-18 18"/><path d="M351 101l18 18-18 18" opacity=".6"/></g>'+
  (pro?'':'<g data-ac-cable fill="none" stroke-linecap="round"><path stroke="#091823" stroke-width="25"/><path stroke="#354d5e" stroke-width="13"/></g>')+
  '<g data-ac-plug tabindex="0" role="button" aria-label="'+label+' aufnehmen" aria-pressed="false">'+
   (pro?'<rect class="ac-halo" x="-74" y="-76" width="148" height="152" rx="22"/>'+permit:
    '<rect class="ac-halo" x="-199" y="-69" width="284" height="138" rx="26"/>'+plug)+'</g></svg>'+
  '<div class="ac-controls"><div class="ac-live" role="status" aria-live="polite"></div><kbd>2 × Enter</kbd></div>'+
  '<progress data-ac-progress aria-label="Selbsttest" value="0" max="1" hidden></progress>'+
  '<small>'+note+'</small></section>'
}

// No "power" action is exposed to the generic game router. The same two
// endpoints work with drag/drop, consecutive taps, and keyboard focus.
export function bindAC(root,{active,seated,connect,finished}){
 const station=root.querySelector('[data-ac]')
 if(!station)return null
 const q=s=>station.querySelector(s),map=q('[data-ac-map]'),source=q('[data-ac-plug]'),sink=q('[data-ac-socket]')
 const pro=station.dataset.ac==='professional',arrow=q('[data-ac-arrow]'),cable=q('[data-ac-cable]'),pins=q('[data-ac-pins]')
 const live=q('.ac-live'),progress=q('[data-ac-progress]'),title=q('h2')
 const initial={x:pro?145:210,y:138},target={x:pro?488:503,y:119}
 let point=initial,drag=null,mode='',start=null,elapsed=0,last=null
 const state=name=>{mode=station.dataset.acState=name}
 const place=(p,insert=0)=>{
  point=p
  source.setAttribute('transform','translate('+p.x+' '+p.y+')')
  if(cable){
   const x=p.x-175,y=p.y
   const curve='M-14 186 C'+(x*.42)+' 214 '+(x-60)+' '+y+' '+x+' '+y
   for(const path of cable.children)path.setAttribute('d',curve)
   pins.setAttribute('transform','scale('+Math.max(.001,1-insert)+' 1)')
  }
 }
 const available=()=>active()&&station.isConnected&&['idle','picked'].includes(mode)
 function reset(message){
  state('idle')
  drag=null
  place(initial)
  arrow.style.visibility='visible'
  source.setAttribute('aria-pressed','false')
  sink.setAttribute('aria-disabled','true')
  live.textContent=message||(pro?'Freigabe auf das Schrank-Symbol ziehen oder beide nacheinander antippen.':
   'Stecker zur Steckdose ziehen oder beide nacheinander antippen.')
 }
 function grab(keyboard=false){
  if(!available())return
  state('picked')
  source.setAttribute('aria-pressed','true')
  sink.setAttribute('aria-disabled','false')
  live.textContent=(pro?'Schrank-Symbol':'Steckdose')+' antippen oder mit Enter bestätigen.'
  if(keyboard)sink.focus({preventScroll:true})
 }
 function seat(){
  if(!available())return
  if(mode!=='picked'){reset(pro?'Zuerst die Freigabe auswählen.':'Zuerst den Stecker auswählen.');return}
  state('seating')
  start=point;elapsed=0;last=null;drag=null
  arrow.style.visibility='hidden'
  source.setAttribute('aria-disabled','true')
  sink.setAttribute('aria-disabled','true')
  live.textContent=pro?'Freigabe wird zugeordnet …':'Stecker rastet ein …'
 }
 function test(){
  state('testing')
  place(target,1)
  arrow.style.visibility='hidden'
  progress.hidden=false
  live.textContent=pro?'Übergabe bestätigt · Selbsttest läuft …':'AC verbunden · Selbsttest läuft …'
  title.textContent='Automatischer Systemtest'
  elapsed=0
 }
 const local=e=>{
  const p=new DOMPoint(e.clientX,e.clientY).matrixTransform(map.getScreenCTM().inverse())
  return {x:p.x,y:p.y}
 }
 map.addEventListener('pointerdown',e=>{
  if(!e.isPrimary||e.button!==0||!available()||drag)return
  const part=eventControl(e,'[data-ac-plug],[data-ac-socket]')
  if(!part)return
  e.preventDefault()
  const origin=local(e)
  drag={id:e.pointerId,part,origin,base:point,moved:false,x:e.clientX,y:e.clientY}
  if(part===source)grab()
  map.setPointerCapture(e.pointerId)
 })
 function move(e){
  if(!drag||drag.part!==source||drag.id!==e.pointerId||!available())return
  const p=local(e),dx=p.x-drag.origin.x,dy=p.y-drag.origin.y
  if(!drag.moved&&Math.hypot(e.clientX-drag.x,e.clientY-drag.y)<6)return
  drag.moved=true
  arrow.style.visibility='hidden'
  const x=Math.min(target.x,Math.max(pro?78:194,drag.base.x+dx)),y=Math.min(170,Math.max(74,drag.base.y+dy))
  place({x,y},pro?0:Math.min(1,Math.max(0,(x+72-target.x)/72)))
 }
 map.addEventListener('pointermove',move)
 map.addEventListener('pointerup',e=>{
  if(!drag||drag.id!==e.pointerId)return
  if(!available()){drag=null;return}
  move(e)
  const {part,moved}=drag,p=local(e)
  drag=null
  const over=Math.abs(p.x-target.x)<=113&&Math.abs(p.y-target.y)<=113
  if(part===sink){if(over)seat();return}
  if(!moved)return
  if(over||Math.hypot(point.x-target.x,point.y-target.y)<85)seat()
  else reset(pro?'Das Schrank-Symbol ist rechts.':'Noch nicht verbunden. Bis zur Steckdose ziehen.')
 })
 map.addEventListener('pointercancel',()=>{if(drag)reset()})
 map.addEventListener('click',e=>{
  if(e.detail!==0||!available())return
  if(source.contains(e.target))grab(true)
  else if(sink.contains(e.target))seat()
 })
 function key(e){
  if(!available())return false
  if(e.code==='Escape'&&mode==='picked'){e.preventDefault();reset();source.focus({preventScroll:true});return true}
  if(!['Enter','Space','NumpadEnter'].includes(e.code)||e.target.closest?.('button,a,select,input'))return false
  e.preventDefault()
  if(e.repeat||drag)return true
  if(e.target===sink||mode==='picked'&&e.target!==source)seat()
  else grab(true)
  return true
 }
 function tick(ms){
  if(mode!=='seating'&&mode!=='testing')return
  if(!active()||!station.isConnected){last=null;return}
  elapsed+=last==null?0:Math.min(350,Math.max(0,ms-last))
  last=ms
  if(mode==='seating'){
   const t=Math.min(1,elapsed/450),f=t*t*(3-2*t)
   const x=start.x+(target.x-start.x)*f
   place({x,y:start.y+(target.y-start.y)*Math.min(1,2*f)},Math.max(0,(x+72-target.x)/72))
   if(t<1)return
   if(!connect()){reset();return}
   // A replacement continues in its normal, serialised retrofit test phase.
   if(!station.isConnected)return
   test()
  }else{
   progress.value=Math.min(1,elapsed/1750)
   if(elapsed>=1750){state('finished');finished()}
  }
 }
 reset()
 if(seated)test()
 else source.focus({preventScroll:true})
 return {key,tick}
}
