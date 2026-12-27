import {eventControl} from './event-target.js'
import {ArrowDown,ArrowLeft,ArrowRight,ArrowUp,RotateCw} from 'lucide'
import {mod,site} from './rules.js'
import {footprint,pinned,position,problems,rotatable} from './layout.js'
import {exclusionArea,props} from './parcel.js'
import {retrofitSites,retrofitSurface,startPanelPlan,movePanel} from './retrofit.js'

// The drawing uses the same local metres as the layout editor. Existing
// modules participate in snapping and collisions but are never selectable.
const metres=new Intl.NumberFormat('de-DE',{maximumFractionDigits:2})
const moves={left:[-.1,0],right:[.1,0],up:[0,.1],down:[0,-.1]}
function surface(g){
 const {site,slots}=g.retrofitPlan
 const area=retrofitSurface(g.plan,site)
 const layout=[...area.layout,...slots.map(s=>({...s}))]
 return {...area,layout,count:layout.length}
}
function place(g,u,v,yaw,snap){
 const d=g.retrofitPlan,p=surface(g),i=p.count-d.slots.length+d.selected
 const s=p.layout[i]
 if(!s||![u,v,yaw].every(Number.isFinite))return
 s.yaw=yaw
 position(p,i,u,v,snap)
 movePanel(g,d.selected,s.u,s.v,s.yaw)
}
export function editPanelPlan(g,verb,id){
 const d=g.retrofitPlan
 if(!d||g.retrofitScreen!=='plan')return
 if(verb==='site'&&id!==d.site&&retrofitSites(g).includes(id))startPanelPlan(g,id,d.qty)
 else if(verb==='auto')startPanelPlan(g,d.site,d.qty)
 else if(verb==='panel'&&/^[0-7]$/.test(id)&&d.slots[+id])d.selected=+id
 else{
  const s=d.slots[d.selected]
  if(!s)return
  if(verb==='move'&&Object.hasOwn(moves,id)){
   const [u,v]=moves[id]
   place(g,s.u+u,s.v+v,s.yaw||0,false)
  }else if(verb==='turn'&&['15','90'].includes(id)&&rotatable({id:d.site})){
   place(g,s.u,s.v,((s.yaw||0)+Number(id))%360,false)
  }
 }
}

function mapData(g,p){
 const d=g.retrofitPlan,offset=p.count-d.slots.length
 const {bad,msg}=problems(p)
 const pieces=p.layout.map((s,i)=>{
  const n=i-offset,a=footprint(p,s)
  const attr=n<0?'class="rt-existing"':'data-rt-piece="'+n+'" data-u="'+s.u+'" data-v="'+s.v+'" data-yaw="'+(s.yaw||0)+
   '" class="rt-new'+(n===d.selected?' chosen':'')+(bad.has(i)?' clash':'')+'"'
  const size=Math.min(.57*Math.min(a.w,a.v),Math.max(p.width,p.depth*1.6)*.052)
  return '<g '+attr+' transform="translate('+(p.width/2+s.u)+' '+(p.depth/2-s.v)+')">'+
   '<g transform="rotate('+(-s.yaw||0)+')"><rect x="'+(-a.w/2)+'" y="'+(-a.v/2)+'" width="'+a.w+'" height="'+a.v+'" rx=".025"/>'+
   '<path d="M'+(-a.w/2)+' 0H'+a.w/2+' M'+(-a.w/4)+' '+(-a.v/2)+'v'+a.v+' M'+a.w/4+' '+(-a.v/2)+'v'+a.v+'"/></g>'+
   (n<0?'':'<text font-size="'+size+'" text-anchor="middle" dominant-baseline="central">'+(n+1)+'</text>')+'</g>'
 })
 // Draw the selected panel last so it stays draggable during an overlap.
 const chosen=pieces.splice(offset+d.selected,1)[0]||''
 const s=d.slots[d.selected]
 const coordinates=s?'X '+metres.format(s.u)+' m · Y '+metres.format(s.v)+' m'+(rotatable(p)?' · '+(s.yaw||0)+'°':''):''
 return {pieces:pieces.join('')+chosen,coordinates,error:bad.size?msg:''}
}

export function panelPlanner(g,{button,icon,esc}){
 const d=g.retrofitPlan,p=surface(g),map=mapData(g,p)
 const sites=retrofitSites(g).map(id=>button('site:'+id,esc(site(id).name),'rt-site',
  'aria-pressed="'+(d.site===id)+'"')).join('')
 const selectors=d.slots.map((_,i)=>button('panel:'+i,i+1,'rt-pick','aria-label="Modul '+(i+1)+' wählen" data-rt-pick="'+i+'" aria-pressed="'+(d.selected===i)+'"')).join('')
 const steps=[['left',ArrowLeft,'links'],['right',ArrowRight,'rechts'],['up',ArrowUp,'oben'],['down',ArrowDown,'unten']]
  .filter(([id])=>!pinned(p)||id==='left'||id==='right')
  .map(([id,symbol,label])=>button('move:'+id,icon(symbol),'rt-shift','aria-label="10 cm nach '+label+'" title="10 cm nach '+label+'"')).join('')
 const turns=rotatable(p)?[15,90].map(angle=>button('turn:'+angle,icon(RotateCw)+angle+'°','rt-shift','aria-label="Um '+angle+' Grad drehen"')).join(''):''
 const model=mod(d.model)
 const exclusions=(p.scenery||[]).map(item=>{
  const box=exclusionArea(p,item)
  if(!box)return ''
  const {w,h,u,v}=box,x=p.width/2+u-w/2,y=p.depth/2-v-h/2
  if(x+w<=0||x>=p.width||y+h<=0||y>=p.depth)return ''
  return '<g transform="translate('+x+' '+y+')" pointer-events="none" stroke="#ff9682" stroke-width=".023">'+
   '<title>'+props[item.kind].label+'</title><rect width="'+w+'" height="'+h+'" fill="#ff665a" fill-opacity=".29"/>'+
   '<path d="M0 0L'+w+' '+h+' M0 '+h+'L'+w+' 0"/></g>'
 }).join('')
 return '<div class="rt-sites" role="group" aria-label="Montagefläche">'+sites+'</div>'+
  '<div class="rt-map-head"><b>'+d.qty+' × '+esc(model.name)+' '+model.wp+' Wp</b><small>'+metres.format(p.width)+' × '+metres.format(p.depth)+' m</small></div>'+
  '<div class="rt-map-frame"><svg data-rt-map data-site="'+d.site+'" viewBox="0 0 '+p.width+' '+p.depth+'" style="--ratio:'+p.width/p.depth+
   '" aria-label="Montageplan '+esc(site(d.site).name)+'" role="img">'+
   '<defs><pattern id="rt-grid" patternUnits="userSpaceOnUse" width="1" height="1" x="'+p.width/2+'" y="'+p.depth/2+'"><path d="M0 1V0H1"/></pattern></defs>'+
   '<rect width="100%" height="100%" fill="url(#rt-grid)"/>'+exclusions+'<g data-rt-pieces>'+map.pieces+'</g></svg></div>'+
  '<div class="rt-map-head"><small>Modul ziehen oder Ziel antippen</small>'+(p.count>d.slots.length?'<small class="rt-old-key">Bestand</small>':'')+'</div>'+
  '<div class="rt-picks" role="group" aria-label="Neue Module">'+selectors+'</div>'+
  '<div class="rt-shifts">'+steps+turns+button('auto','Auto','rt-shift','title="Neu anordnen" aria-label="Automatisch neu anordnen"')+'</div>'+
  '<small class="rt-coordinates" data-rt-coordinates>'+map.coordinates+'</small>'+
  '<small class="rt-issue" data-rt-issue role="status">'+esc(map.error)+'</small>'
}

// Keep the SVG itself mounted through pointer capture. Only its actual
// geometry and readouts change while the player drags a module.
export function wirePanelMap(root,current,changed){
 let drag
 function update(e,first){
  const g=current(),d=g?.retrofitPlan
  if(!drag||drag.pointer!==e.pointerId||d!==drag.draft||!drag.svg.isConnected)return
  const {svg}=drag,m=svg.getScreenCTM()
  if(!m)return
  const point=new DOMPoint(e.clientX,e.clientY).matrixTransform(m.inverse())
  const {width,height}=svg.viewBox.baseVal
  const u=point.x-width/2,v=height/2-point.y
  const s=d.slots[d.selected]
  if(!s)return
  if(first&&drag.onPiece){drag.du=s.u-u;drag.dv=s.v-v}
  else place(g,u+drag.du,v+drag.dv,s.yaw||0,true)
  const data=mapData(g,surface(g))
  svg.querySelector('[data-rt-pieces]').innerHTML=data.pieces
  root.querySelector('[data-rt-coordinates]').textContent=data.coordinates
  root.querySelector('[data-rt-issue]').textContent=data.error
  for(const pick of root.querySelectorAll('[data-rt-pick]'))pick.setAttribute('aria-pressed',String(+pick.dataset.rtPick===d.selected))
  changed(false)
 }
 root.addEventListener('pointerdown',e=>{
  const svg=eventControl(e,'[data-rt-map]'),g=current(),d=g?.retrofitPlan
  if(!svg||!d||!e.isPrimary||e.button!==0)return
  e.preventDefault()
  const piece=eventControl(e,'[data-rt-piece]')
  if(piece)d.selected=+piece.dataset.rtPiece
  drag={svg,pointer:e.pointerId,draft:d,onPiece:!!piece,du:0,dv:0}
  svg.setPointerCapture(e.pointerId)
  update(e,true)
 })
 root.addEventListener('pointermove',e=>{if(drag)update(e,false)})
 root.addEventListener('lostpointercapture',e=>{
  if(drag?.pointer===e.pointerId){drag=null;changed(true)}
 })
}
