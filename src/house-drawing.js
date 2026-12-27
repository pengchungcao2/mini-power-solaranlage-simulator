import {outletOf,outletId,outletSymbol} from './ac-outlet.js'
// Plan coordinates in centimetres, with the origin at the centre of the floor.
import {furniture,watts,wallLength,wallSegments,doorRect,size,namedRoom} from './room-plan.js'
import {interiorFinish} from './house-finishes.js'

export const escapeText=t=>String(t).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;')
export const number=(n,digits=2)=>n.toLocaleString('de-DE',{minimumFractionDigits:digits,maximumFractionDigits:digits})
const rect=([x,z,w,d],attrs='')=>'<rect x="'+(x-w/2)+'" y="'+(z-d/2)+'" width="'+w+'" height="'+d+'" '+attrs+'/>'
const line=(x,z,u,v,attrs='')=>'<path d="M'+x+' '+z+'L'+u+' '+v+'" '+attrs+'/>'
const text=(x,z,content,attrs='')=>'<text x="'+x+'" y="'+z+'" '+attrs+'>'+escapeText(content)+'</text>'
const cm=n=>number(n/100)+' m'
const hit=(kind,el)=>'data-hd-object="'+kind+'" data-hd-id="'+escapeText(el.id)+'"'
const itemFeatures={
 sofa:'<rect x="14" y="12" width="72" height="74" rx="4"/><path d="M14 66H86M38 12V66M62 12V66"/>',
 bed:'<rect x="8" y="6" width="39" height="20" rx="4"/><rect x="53" y="6" width="39" height="20" rx="4"/><path d="M0 32H100M0 39H100M24 39L0 62"/>',
 wardrobe:'<path d="M33 0V100M66 0V100M11 92H23M44 92H56M77 92H89"/>',
 book:'<path d="M20 0V100M40 0V100M60 0V100M80 0V100"/>',
 table:'<rect x="17" y="21" width="66" height="58" rx="6"/><path d="M22 21V4H45V21M55 21V4H78V21M22 79V96H45V79M55 79V96H78V79"/>',
 green:'<circle cx="50" cy="50" r="44"/><path d="M50 50Q64 0 89 36Q82 59 50 50Q95 76 63 89Q41 81 50 50Q31 94 12 70Q9 45 50 50Q8 23 43 12Q58 20 50 50"/>',
 tv:'<path d="M6 38H94V54H6ZM37 54V72H63V54"/>',
 pc:'<path d="M13 15H87V32H13ZM24 57H65V77H24Z"/><circle cx="78" cy="65" r="7"/>',
 fridge:'<path d="M0 77H100M10 88H36M5 8L95 69M95 8L5 69"/>',
 washer:'<circle cx="50" cy="58" r="31"/><circle cx="50" cy="58" r="24"/><path d="M0 20H100M12 10H40M78 10H88"/>',
 oven:'<circle cx="27" cy="27" r="17"/><circle cx="73" cy="30" r="14"/><circle cx="27" cy="73" r="12"/><circle cx="72" cy="72" r="19"/>',
 fan:'<circle cx="50" cy="50" r="43"/><circle cx="50" cy="50" r="8"/><path d="M9 49Q30 18 42 48M91 50Q70 81 58 52M50 9Q81 30 52 42M50 91Q19 70 48 58"/>',
 lamp:'<circle cx="50" cy="50" r="43"/><path d="M20 20L80 80M80 20L20 80"/>',
 side:'<rect x="8" y="9" width="84" height="82" rx="5"/>',
 sink:'<rect x="7" y="17" width="49" height="73" rx="8"/><circle cx="32" cy="58" r="4"/><path d="M32 6V32M64 20V87M72 20V87M80 20V87M88 20V87"/>',
 drawer:'<path d="M0 33H100M0 66H100M32 22H68M32 55H68M32 88H68"/>',
 counter:'<rect x="5" y="5" width="90" height="90" rx="3"/><path d="M12 17H50M32 25H69M70 84H89"/>',
 island:'<rect x="4" y="7" width="92" height="86" rx="3"/><path d="M4 62H96M35 62V93M65 62V93"/><rect x="10" y="17" width="25" height="34" rx="4"/>',
 diningChair:'<rect x="10" y="19" width="80" height="74" rx="7"/><path d="M5 8Q50 22 95 8M14 11V25M86 11V25"/>',
 armchair:'<rect x="19" y="29" width="62" height="64" rx="7"/><path d="M3 19H97M8 21V81M92 21V81"/>',
 rugTable:'<rect x="8" y="12" width="84" height="76" rx="12"/><path d="M57 30L80 35L77 73L54 68Z"/><circle cx="27" cy="58" r="9"/>',
 tvBench:'<rect x="5" y="16" width="90" height="68" rx="4"/><path d="M27 16V84M73 16V84M37 50H63"/>',
 sideboard:'<path d="M25 0V100M75 0V100M50 0V100M6 80H18M32 80H43M57 80H68M82 80H94"/>',
 coat:'<path d="M4 21H96M16 21V68M39 21V68M61 21V68M84 21V68"/><circle cx="16" cy="70" r="5"/><circle cx="39" cy="70" r="5"/><circle cx="61" cy="70" r="5"/><circle cx="84" cy="70" r="5"/>',
 singleBed:'<rect x="13" y="6" width="74" height="20" rx="5"/><path d="M0 32H100M0 39H100M40 39L0 59"/>',
 nightstand:'<rect x="8" y="8" width="84" height="70" rx="3"/><path d="M34 89H66"/><circle cx="35" cy="35" r="15"/>',
 dresser:'<path d="M50 0V100M0 50H100M16 35H34M65 35H83M16 85H34M65 85H83"/>',
 vanity:'<ellipse cx="50" cy="55" rx="36" ry="33"/><path d="M11 8H89M50 10V35"/><circle cx="50" cy="58" r="4"/>',
 shower:'<rect x="6" y="6" width="88" height="88" rx="3"/><path d="M6 6L43 43M94 6L57 43M6 94L43 57M94 94L57 57"/><circle cx="50" cy="50" r="8"/>',
 bath:'<rect x="5" y="12" width="90" height="76" rx="18"/><ellipse cx="78" cy="50" rx="3" ry="6"/><path d="M17 25Q7 49 17 75M85 50H98"/>',
 wc:'<rect x="7" y="4" width="86" height="22" rx="5"/><ellipse cx="50" cy="58" rx="41" ry="33"/><ellipse cx="50" cy="58" rx="28" ry="23"/>'
}
const shade=type=>furniture[type][1]?'#cae5ec':type==='green'?'#9cc690':['sink','vanity','shower','bath','wc'].includes(type)?'#e6f4f6':'#e6d3b6'
export function furnitureIcon(type){
 const [,,width,depth]=furniture[type]
 return '<svg class="hd-icon" aria-hidden="true" viewBox="-4 -4 '+(width+8)+' '+(depth+8)+'" stroke="#39607b" stroke-linejoin="round">'+
  '<rect width="'+width+'" height="'+depth+'" rx="'+(type==='green'?25:6)+'" fill="'+shade(type)+'"/>'+
  '<g fill="none" transform="scale('+width/100+' '+depth/100+')">'+itemFeatures[type]+'</g></svg>'
}
function piece(a,active=false){
 const [label,power,width,depth]=furniture[a.type]
 const color=shade(a.type)
 const drawing=itemFeatures[a.type]||(power?'<path d="M55 9L25 56H47L44 92L76 39H54Z" fill="#49839c"/>':'')
 return '<g '+hit('item',a)+' transform="translate('+a.x+' '+a.z+') rotate('+90*a.turn+')" class="hd-piece'+(active?' hd-selected':'')+'">'+
  '<title>'+escapeText(label)+(power?' · '+watts(a)+' W':'')+'</title>'+
  rect([0,0,width,depth],'rx="'+(a.type==='green'?25:6)+'" fill="'+color+'"')+
  '<g transform="translate('+(-width/2)+' '+(-depth/2)+') scale('+width/100+' '+depth/100+')" fill="none">'+drawing+'</g></g>'
}
function clear(box,obstacles){
 const [x,z,width,depth]=box
 return !obstacles.some(([u,v,a,b])=>2*Math.abs(x-u)<a+width+6&&2*Math.abs(z-v)<b+depth+6)
}
function doorSymbol(w,d,active,obstacles=[]){
 const [x,z]=doorRect(w,d),u=d.width/2
 const horizontal=w.z1===w.z2
 const swing=[1,-1].find(sign=>clear([x+(horizontal?0:u*sign),z-(horizontal?u*sign:0),d.width,d.width],obstacles))
 return '<g '+hit('door',d)+' class="hd-door'+(active?' hd-selected':'')+'" transform="translate('+x+' '+z+') rotate('+(horizontal?0:90)+') scale(1 '+(swing||1)+')">'+
  '<title>Türöffnung · '+d.width+' cm</title>'+
  (swing?'<path d="M'+(-u)+' 0v-'+d.width+'A'+d.width+' '+d.width+' 0 0 1 '+u+' 0" fill="none" stroke-dasharray="6 5"/>'+
  line(-u,0,-u,-d.width,'stroke-width="5"'):'')+
  rect([0,0,d.width,12],'fill="'+(active?'#ffbf3e':'#fdfbf4')+'"')+
  line(-u,0,u,0,'class="hd-hit"')+'</g>'
}
function wallSymbol(w,active){
 return '<g '+hit('wall',w)+' class="hd-wall'+(active?' hd-selected':'')+'"><title>Innenwand · '+cm(wallLength(w))+'</title>'+
  line(w.x1,w.z1,w.x2,w.z2,'class="hd-hit"')+wallSegments(w).map(seg=>rect(seg)).join('')+'</g>'
}
function handles(w){
 return [1,2].map(n=>{
  const c='<circle '+hit('wall',w)+' data-hd-end="'+n+'" cx="'+w['x'+n]+'" cy="'+w['z'+n]+'" r="13"'
  return c+' class="hd-handle"/>'+c+' class="hd-hit" fill="transparent"/>'
 }).join('')
}
function measure(span,edge,pad){
 return line(-span/2,edge-pad*.56,span/2,edge-pad*.56)+
  [-span/2,span/2].map(x=>line(x,edge-pad*.22,x,edge-pad*.7)).join('')+
  text(0,edge-pad*.56,cm(span))
}
// Check the centre first, then the edges of the available spaces.
// This also finds narrow bands between a wardrobe and a wall.
function freeLabel(bounds,w,h,obstacles){
 const [x,z,span,run]=bounds
 const dx=(span-w)/2,dz=(run-h)/2
 if(dx<0||dz<0)return null
 const boxes=obstacles.filter(([u,v,a,b])=>2*Math.abs(u-x)<a+span&&2*Math.abs(v-z)<b+run)
 const rows=[z,z-dz,z+dz,...boxes.flatMap(([,v,,b])=>[v-(b+h)/2,v+(b+h)/2])]
 rows.sort((a,b)=>Math.abs(a-z)-Math.abs(b-z))
 for(const y of rows){
  if(y<z-dz||y>z+dz)continue
  const occupied=boxes.filter(([,v,,b])=>2*Math.abs(y-v)<b+h-.01)
  let left=x,right=x
  for(const [u,,a] of occupied){
   const l=u-(a+w)/2,r=u+(a+w)/2
   if(l<right&&r>right)right=r
  }
  for(let i=occupied.length-1;i>=0;i--){
   const [u,,a]=occupied[i],l=u-(a+w)/2,r=u+(a+w)/2
   if(l<left&&r>left)left=l
  }
  const u=x-left<right-x?left:right
  if(Math.abs(x-u)<=dx)return [u,y]
 }
 return null
}
// Measurements have a fixed size in pixels. Refit the room names after
// a zoom or resize and keep the full name in the inspector if space runs out.
export function positionRoomNames(map,rooms){
 const mat=map.getScreenCTM()
 if(!mat?.a)return
 const scale=mat.a
 const obstacles=Array.from(map.querySelectorAll('.hd-piece,.hd-outlet,.hd-wall,.hd-door,.hd-handle,.hd-dimensions path,.hd-dimensions rect'),node=>{
  const {x,y,width,height}=node.getBoundingClientRect()
  return [(x+width/2-mat.e)/scale,(y+height/2-mat.f)/scale,(width+2)/scale,(height+2)/scale]
 }).sort(([x,,w],[u,,a])=>x-w/2-u+a/2)
 const nodes=[...map.querySelectorAll('.hd-rooms text')]
 const lengths=nodes.map(node=>node.getComputedTextLength()/parseFloat(node.getAttribute('font-size')))
 nodes.forEach((node,i)=>{
  const room=rooms[i]
  node.setAttribute('visibility','hidden')
  if(!(lengths[i]>0))return
  for(const bounds of room.parts??[room.bounds]){
   const fs=Math.min(Math.max(10/scale,24),15/scale,(bounds[2]-10/scale)/lengths[i])
   if(fs*scale<9.99)continue
   const at=freeLabel(bounds,lengths[i]*fs+5/scale,1.25*fs+1/scale,obstacles)
   if(!at)continue
   node.setAttribute('x',at[0])
   node.setAttribute('y',at[1])
   node.setAttribute('font-size',fs)
   node.setAttribute('visibility','visible')
   return
  }
 })
}
export function floorPlan(p,level,selected,roomId){
 const d=p.houseDesign,{width:w,depth:h}=d,{rooms,walls}=d.levels[level]
 const {floor,wall}=interiorFinish(p),pad=Math.max(w,h)*.085
 const items=d.home.filter(a=>a.level===level)
 const match=el=>el.id===selected
 const activeWall=walls.find(match),connection=outletOf(d)
 const viewBox=[-w/2-pad,-h/2-pad,w+2*pad,h+2*pad]
 const objects=items.map(a=>[a.x,a.z,...size(a)])
 const labels=rooms.map(r=>text(0,0,r.label,'font-size="100" visibility="hidden"'+(namedRoom(r)?' translate="no"':''))).join('')
 const focused=rooms.find(r=>r.id===roomId)
 const body='<defs><pattern id="hdSmall" width="10" height="10" patternUnits="userSpaceOnUse"><path d="M10 0H0V10" fill="none" stroke="#214963" stroke-opacity=".14" stroke-width=".5"/></pattern>'+
 '<pattern id="hdGrid" width="50" height="50" patternUnits="userSpaceOnUse"><rect width="50" height="50" fill="url(#hdSmall)"/><path d="M50 0H0V50" fill="none" stroke="#406582" stroke-opacity=".24" stroke-width="1"/></pattern></defs>'+
 rect([0,0,w+30,h+30],'fill="'+wall.color+'" stroke="#152e48" stroke-width="4"')+
 rect([0,0,w,h],'fill="#fffffc" stroke="#152e48" stroke-width="4"')+
 rect([0,0,w,h],'fill="'+floor.color+'" opacity=".29"')+rect([0,0,w,h],'fill="url(#hdGrid)"')+
 '<g class="hd-dim" font-size="'+pad*.32+'">'+measure(w,-h/2,pad)+'<g transform="rotate(-90)">'+measure(h,-w/2,pad)+'</g></g>'+
 (focused&&!selected?(focused.parts??[focused.bounds]).map(b=>rect(b,'fill="#25cc9b" opacity=".20"')).join(''):'')+
 '<g class="hd-rooms">'+labels+'</g>'+
 items.map(a=>piece(a,match(a))).join('')+
 walls.map(a=>wallSymbol(a,match(a))).join('')+
 walls.flatMap(w=>w.doors.map(a=>doorSymbol(w,a,match(a),objects))).join('')+
 (connection.level===level?outletSymbol(connection,selected===outletId):'')+(activeWall?handles(activeWall):'')+'<g data-hd-ghost pointer-events="none"></g><g class="hd-dimensions" data-hd-dim></g>'
 return {viewBox,body}
}
export function ghost(op,w){
 if(!op)return ''
 if(op.kind==='item')return piece(op,true)
 if(op.kind==='door')return doorSymbol(w,op,true)
 return line(op.x1,op.z1,op.x2,op.z2,'stroke="#08725d" stroke-width="11"')+
 '<circle cx="'+op.x1+'" cy="'+op.z1+'" r="11" fill="#075a4d"/>'
}
