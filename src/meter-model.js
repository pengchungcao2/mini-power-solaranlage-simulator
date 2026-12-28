import {workshop} from './lab-hardware-geometry.js'
import {installedMeter,meterFamily,meterIdOf,receiptMeter} from './smart-meter.js'

// Local dimensions in mm, front +Z, bottom at Y = 0. Only casing envelopes
// are surveyed. Recesses and lens colours are for visual identification.
const casts=new Map()
const graphite=0x303134,carbon=0x16181a,ivory=0xe6e6e3,blue=0x119ad7
function mould(s){
 return {
  box:(x,y,z,w,h,d,c,r=0,f)=>s.box(x*.001,y*.001,z*.001,w*.001,h*.001,d*.001,c,r*.001,f),
  pin:(x,y,z,r,h,c,f)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'z',f,r>=12?48:20),
  stem:(x,y,z,r,h,c,f)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'y',f,20),
  side:(x,y,z,r,h,c)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'x','body',16),
  mark:(t,x,y,z,w,h,c,yaw)=>s.label(t,x*.001,y*.001,z*.001,w*.001,h*.001,c,0,0,{fit:true,yaw}),
  text:(t,x,y,z,w,h,c)=>s.label(t,x*.001,y*.001,z*.001,w*.001,h*.001,c,0,0,{fit:true})
 }
}
function usbC(s,x,z){
 const {box}=mould(s)
 box(x,.19,z,9.7,.45,3.8,0x787e81,.2)
 box(x,.044,z,8.6,.24,2.9,0x090b0c,.11)
 box(x,-.03,z,6.6,.18,.6,0xc0c7ca)
}
function rj12(s,x,end,z){
 const {box}=mould(s)
 s.anchor('seat',x*.001,end*.001,z*.001)
 box(x,end-7.5,z,9.7,15,7.2,0xa9b6bd,.53)
 box(x,end-14,z,10.1,2.4,8.2,0xc1c7cb,.45)
 box(x,end-4,z-4.1,4.2,3.2,1.3,0x808689,.35)
 // Spring latch and the paired rails of the strain relief.
 const point=(a,b,c)=>[(x+a)*.001,(end+b)*.001,(z+c)*.001]
 s.facet(point(-1.83,-13,-6.4),point(-1.83,-4,-4.75),point(1.83,-4,-4.75),point(1.83,-13,-6.4),0xaebbc0)
 box(x,end-13,z-6.38,4.7,1.12,.8,0xb7c2c6,.35)
 for(const a of [-1,1])box(x+a*3.1,end-10.55,z+3.68,1.2,4.4,.36,0x829398)
 for(let i=0;i<6;i++)box(x+(i-2.5)*1.25,end-3.5,z+3.68,.7,6,.22,0xd0a250)
}
// A raised rim and a keyed contact well on an end face. The count is
// optional when the manufacturer only shows the opening.
function socket(s,x,y,z,w,d,top,count=0){
 const {box}=mould(s),sign=top?1:-1
 box(x,y-sign*.25,z,w,.58,d,0x454a50,.26)
 box(x,y+sign*.037,z,w-1.12,.122,d-1.2,0x0b0d10)
 box(x,y+sign*.065,z-d*.42,w*.45,.09,d*.13,0x111419)
 for(let i=0;i<count;i++)box(x+(i-(count-1)/2)*1.1,y+sign*.11,z+d*.22,.54,.11,d*.21,0xc7a158)
}

// Strokes avoid missing power, radio and status symbols on offline fonts.
function symbol(s,kind,x,y,z,r,colour=0xc7cfd5){
 const pt=(u,v)=>[(x+r*u)*.001,(y+r*v)*.001,z*.001]
 const line=(u,v,a,b)=>{
  const k=.118/Math.hypot(u-a,v-b),dx=(b-v)*k,dy=(u-a)*k
  s.facet(pt(u+dx,v+dy),pt(a+dx,b+dy),pt(a-dx,b-dy),pt(u-dx,v-dy),colour)
 }
 const arc=(cx,cy,radius,start,end,n)=>{
  const p=(j,d)=>pt(cx+d*Math.cos(start+(end-start)*j/n),cy+d*Math.sin(start+(end-start)*j/n))
  for(let i=0;i<n;i++)s.facet(p(i,radius-.115),p(i,radius+.115),p(i+1,radius+.115),p(i+1,radius-.115),colour)
 }
 if(kind==='power'){
  arc(0,-.08,.82,2.1,7.32,20)
  line(0,0,0,1.05)
 }else if(kind==='radio'){
  for(const a of [-1,1])for(const d of [.65,1.24]){
   const angle=a===1?0:Math.PI
   arc(0,.14,d,angle-.73,angle+.73,6)
  }
  line(0,-1.15,0,.4)
 }else if(kind==='wifi'){
  for(const d of [.71,1.23,1.75])arc(0,-.89,d,.71,2.43,8)
  line(0,-.97,0,-.69)
 }else if(kind==='powerBolt'){
  line(.16,1.14,-.64,-.18)
  line(-.7,-.15,.22,-.15)
  line(.15,-.15,-.07,-1.17)
  line(-.07,-1.17,.69,.15)
  line(-.21,.15,.74,.15)
  line(-.14,.15,.16,1.14)
 }else if(kind==='zenLink'){
  const wave=[[-1,0],[-.65,0],[-.36,-.45],[-.11,.61],[.28,-.48],[.64,0],[1,0]]
  for(let i=1;i<wave.length;i++)line(...wave[i-1],...wave[i])
 }
}

// AE1X0, 105 × 19 × 66.7. https://www.ankersolix.com/de/products/ae1x0311
function solix(s){
 const {box,pin,text,mark}=mould(s)
 // The rail channel is open across the back between the two catches.
 box(0,52.5,-4,18.86,104.4,47,graphite,1.1)
 for(const y of [16.5,88.5])box(0,y,-30.1,18.9,33,6.5,graphite,.55)
 box(0,71.5,-28.3,18.4,2.4,1.7,carbon)
 box(0,32.2,-28.4,18.4,2.6,1.9,carbon)
 box(0,89.3,20,17.1,29.8,1.8,0x414347,.45)
 // Three-phase AE1X0311, p.3. Rear to front: CT (PV/ESS), CT (GRID), RS485.
 // https://bilder.obi.at/bbaa181d-70f4-4308-804e-a2cbc49cdf11/document.pdf
 for(const [i,z] of [-22.15,-7.95].entries()){
  box(0,104.72,z,13.2,.33,12.1,0x56595d)
  box(0,104.84,z,12.4,.12,11.2,0x080a0c)
  box(0,104.91,z-5.22,4.6,.12,1.13,0x626568)
  for(const x of [-3.3,0,3.3])for(const a of [-1,1])box(x,104.916,z+a*2.2,.92,.11,.96,0xafbdc4)
  mark(i?'CT (GRID)':'CT (PV/ESS)',9.49,96.8,z,11.5,2.1,'#e1e3e5',Math.PI/2)
 }
 mark('A   B',9.49,100.8,4.55,7.3,2.6,'#edeeef',Math.PI/2)
 mark('RS485',9.49,96.8,4.55,7.3,2.1,'#e1e3e5',Math.PI/2)
 box(0,104.72,4.55,11.8,.33,8.2,0x53595c)
 for(const a of [-1,1]){
  const z=4.55+a*1.9
  box(0,104.915,z,7.8,.12,2.8,0x080a0c)
  box(-4.42,104.89,z,2.21,.2,2.84,0x428d34)
 }
 // Side drawings and the two green spring releases are visible in
 // Anker's AE1X0311_01 product photo on the German product page.
 for(const [z,d] of [[-22.15,11.8],[-7.95,11.8],[4.55,9.3],[-11.25,28.8]]){
  const lower=d>20,y=lower?5.9:101.22,h=lower?5.97:4.71
  for(const a of [-1,1]){
   box(9.46,y+a*h*.5,z,.08,.22,d,0x72787a)
   box(9.46,y,z+a*d*.5,.08,h,.22,0x72787a)
  }
  if(!lower&&z<0)for(const a of [-1,1])for(let i=-1;i<=1;i++)
   box(9.46,y+.97*a,z+i*2.35,.08,.54,.48,0x989d9e)
 }
 // The lower edge carries the four AC contacts L1, L2, L3 and N.
 box(0,.345,-11.25,11.8,.34,29.6,0x545a5d)
 mark('AC INPUT',9.49,10.6,-11.25,12.7,2.3,'#e1e3e5',Math.PI/2)
 for(let j=0;j<4;j++){
  const z=-22.05+7.2*j
  box(0,.168,z,8.6,.16,5.8,0x080a0c)
  box(0,.074,z,3.8,.11,1.66,0xb89758)
  mark(['N','L3','L2','L1'][j],9.49,5.9,z,3.3,2.72,'#e1e3e5',Math.PI/2)
 }
 for(const x of [-8.45,8.45])box(x,13.2,21.7,1.8,26.4,5.1,graphite,.5)
 pin(0,20.7,20.4,2.52,2.25,0xc79539,'alloy')
 pin(0,20.7,21.6,1.56,.36,0xecc769,'alloy')
 pin(0,20.7,21.81,.71,.22,0x41321e)
 // Protruding instrument pod, sloped brow and inset black fascia.
 box(0,50.2,24.5,19,45.8,11,graphite,.9)
 box(0,47.5,30.6,18.4,39.6,3.8,0x1e2022,.8)
 s.facet([-.009,.067,.03245],[.009,.067,.03245],[.009,.073,.0299],[-.009,.073,.0299],0x414347)
 box(0,47.5,32.48,16.3,37.2,.38,0x080b10,.18,'glass')
 text('ANKER',0,61.55,32.76,12.3,3.15,'#edeeef')
 text('S O L I X',0,58.4,32.76,11,2.15,'#dee2e7')
 // In its carton the meter is unpowered. Only the smoked lens catches light.
 for(const [i,t] of ['power','radio','485'].entries()){
  const y=54.1-i*4.85
  box(3.1,y,32.74,2.13,2.13,.19,0x2a2e32,.09)
  box(3.1,y,32.88,1.68,1.68,.16,0x62686c,.08,'glass')
  if(i===2)text(t,-1.7,y,32.82,4.8,1.9,'#c7cfd5')
  else symbol(s,t,-1.7,y,32.82,1.21)
 }
 pin(0,39.4,32.74,3.42,.34,0x090b0f)
 pin(0,39.4,33,2.86,.7,0x34363a)
 pin(0,39.4,33.3,1.9,.05,0x222326)
}

// AE1X0311 three-phase set. Keep the meter's measured size independent of
// the accessories. The coiled cable and insert are illustrative.
let solixTray
export function gen2Accessories(){
 if(!solixTray){
  const s=workshop('SOLIX · CT + Antenne'),{box}=mould(s)
  const lead=(points,r=1.38)=>s.lead(points.map(p=>p.map(v=>v*.001)),r*.001)
  const stem=(x,y,z,r,h,c)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'y',undefined,14)
  box(0,0,-36.4,184,113,6,0xcac9c3,2)
  // Open split-core frames, latches and a single bundled connector.
  const clamps=[-35,0,35]
  for(const y of clamps){
   for(const side of [-1,1]){
    box(40,y+side*10.4,-23.7,32.5,9.8,19.4,carbon,1.3)
    box(40+side*11.55,y,-23.7,9.4,11.3,19.4,graphite,.78)
   }
   box(28.45,y,-13.7,6.1,17,.75,ivory)
   box(51.5,y,-13.6,4.6,11,.95,0x696d72)
   box(57.2,y,-29.4,3.8,5,6.3,graphite)
   lead([[58,y,-29],[62,y,-31],[66,y*.81,-31],[67,y*.12,-30]])
  }
  box(68,0,-28.3,10.6,13,10,graphite,1)
  lead([[72,0,-29],[80,-2,-30],[81,-13,-31],[81,-29,-29]],2)
  box(81,-34,-28.3,10.6,14.4,10,carbon,1)
  box(81,-34,-22.9,5.6,5.8,1,0x686e70)
  // Loose rod antenna with circular foot, bundled coax and brass plug.
  stem(-77.5,-43,-22.6,10.8,6.8,carbon)
  stem(-77.5,-33,-22.6,5.05,15.7,graphite)
  stem(-77.5,10,-22.6,2.7,72,carbon)
  box(-77.5,36,-29.25,10,5.5,8,ivory)
  lead([[-68,-43,-23],[-57,-43,-30],[-48,-30,-31],[-40,-21,-30]])
  for(const radius of [18.5,21.5,24.5]){
   lead(Array.from({length:17},(_,j)=>[-41+radius*Math.sin(j*Math.PI/8),radius*Math.cos(j*Math.PI/8),-31.7]))
  }
  for(const x of [-62.5,-19.5])box(x,0,-31,10,5,5,ivory)
  lead([[-41,22,-31],[-39,32,-31],[-32,41,-31],[-25,43,-31]])
  box(-23,43,-30.8,8,4.6,5.2,0xc89942,.65)
  solixTray=s.finish({ct:clamps.length,antenna:1},true)
  solixTray.position.y=-.0565
 }
 return solixTray.clone()
}

// DTSU666-H 100 A cover, including the square pulse window and end recesses.
// https://solar.huawei.com/dam/asset/view/1f277281dfcc49658a6912d5abe6c78a.png
// https://solar.huawei.com/en/products/dtsu666-h-100a/specs/
function huawei(s){
 const {box,text}=mould(s)
 box(0,50,-6,71.8,100,41,0xe1e0df,1.05)
 for(const sign of [-1,1]){
  // Keep the 100 mm outside span and leave a 35 mm rail opening.
  box(0,50+sign*33.75,-29.4,71,32.5,6.7,0xd1d2cd,.6)
  box(0,50+sign*36,16,71,27.8,5.5,ivory,.85)
  for(const x of [-28.85,28.85])box(x,50+sign*36,18.85,12.7,27.3,.77,ivory,.38)
  box(0,50+sign*35.37,18.86,45.2,15.85,.76,ivory,.37)
  box(0,50+sign*24.4,19.5,44.9,3.8,1.4,0xd8d9d4,.3)
  for(const x of [-29.1,29.1]){
   box(x,50+46.1*sign,19.25,2.45,2.2,.28,0x424440)
   box(x,50+46.1*sign,19.4,1.85,1.6,.19,carbon)
  }
 }
 box(0,49.5,23,72,46.6,17.6,ivory,1.1)
 box(0,49.5,31.8,70.2,44.9,.34,0xf6f6f3,.17)
 box(0,69,32.1,67.1,3,.32,blue)
 box(-26.05,67.9,32.1,15,2.3,.32,blue)
 s.facet([-.0186,.06675,.03226],[-.0144,.069,.03226],[-.0186,.069,.03226],[-.0186,.069,.03226],blue)
 text('DTSU666-H',-26,67.98,32.35,13.2,2.5,'white')
 text('Smart Power Sensor',18.7,63.15,32.1,23.3,2.65,'#21272d')
 // Unpowered LCD and tactile keys below it.
 box(4.5,52.55,32.12,49.1,16.15,.42,0xa6adaa,.2)
 box(4.5,52.55,32.38,48.2,15.4,.15,0x42503a,.07,'glass')
 for(const [i,t] of ['SET','ESC','➜'].entries()){
  const x=-1.95+12.45*i
  box(x,37.65,32.17,9.95,7.65,.46,0xbcc9c9,.2)
  box(x,37.65,32.26,9.35,7,.84,blue,.42)
  if(i<2)text(t,x,37.65,32.75,5.7,2.65,'white')
  else arrow(s,x,37.65,32.75)
 }
 box(-11.5,36.3,32.16,2.12,2.12,.4,blue,.19)
 box(-11.5,36.3,32.42,1.16,1.16,.15,graphite)
 for(const a of [-1,1]){
  box(-11.5+a*.55,39.46,32.12,.25,1.34,.13,graphite)
  box(-11.5+a*1.04,38.85,32.12,1.1,.25,.13,graphite)
 }
 box(-11.5,40.01,32.12,1.23,.25,.13,graphite)
 text('100A/40mA',-27.5,52.4,32.1,10.8,2,'#30363a')
 text('50/60Hz',-27.5,46.5,32.1,8.5,2,'#30363a')
}
// Use geometry for the directional keys. Font fallback can drop the
// arrow and return glyphs on small labels in the offline edition.
function arrow(s,x,y,z,kind='right'){
 const c=kind==='right'?0xfafafa:0x144886
 const pt=(a,b)=>[(x+a)*.001,(y+b)*.001,z*.001]
 if(kind==='return'){
  const arc=(i,r)=>pt(r*Math.cos(i*Math.PI/12),r*Math.sin(i*Math.PI/12))
  for(let i=-6;i<12;i++)s.facet(arc(i,1.18),arc(i,1.64),arc(i+1,1.64),arc(i+1,1.18),c)
  s.facet(pt(-2.41,.4),pt(-1.41,-1.13),pt(-.37,.4),pt(-.37,.4),c)
 }else{
  const base=kind==='right'?.54:-.97
  const tip=pt(kind==='right'?2.14:1.55,0)
  if(kind==='right')s.facet(pt(-2.14,-.47),pt(base,-.47),pt(base,.47),pt(-2.14,.47),c)
  s.facet(pt(base,-1.44),tip,pt(base,1.44),pt(base,1.44),c)
 }
}

// The three Pro sets differ primarily in the included CTs. Same 19 mm
// instrument housing. The current 3EM product photo shows two narrow
// light pipes whereas the older single-window guide only shows one.
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em-400
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em-3ct63
// https://kb.shelly.cloud/knowledge-base/shelly-3em
// SunEnergyXT version notes identify its EM-50 as the Pro meter.
// https://apps.apple.com/de/app/sunenergyxt/id6444396114
// https://kb.shelly.cloud/knowledge-base/shelly-pro-em-50
function originalShelly(s){
 const {box,pin,side,stem,mark}=mould(s)
 // Rounded shoulder mouldings run along the full depth. The screws
 // are accessed from the broad side, the wire entries from the end.
 box(0,36.5,-.05,22,51.4,44.9,ivory,.62)
 for(const a of [-1,1]){
  pin(0,36.5+a*25.4,-.07,10.96,44.86,ivory)
  // The rounded rear feet stop at the rail, behind the full shoulders.
  box(0,36.5+a*21.75,-25.31,20.5,8.5,6.38,ivory,1)
  pin(0,36.5+a*27.02,-25.23,9,6.38,ivory)
  pin(0,36.5+a*12.7,25,10.1,6.55,ivory)
  box(0,36.5+a*15.1,28.28,5.9,1.9,.26,0x858980)
  box(0,36.5+a*15.1,28.43,4.87,1.24,.14,a>0?0x32473b:0x432725,0,'glass')
 }
 box(0,36.5,24.8,20.2,25.44,6.95,ivory)
 box(0,36.5,28.34,.22,44.3,.12,0xc2c3bd)
 for(const [i,t] of ['N','VA','VB','VC','I','O'].entries()){
  const z=16.95-i*6.92
  side(-10.68,62.12,z,2.63,.56,0xa5aaa0)
  side(-10.86,62.12,z,2.34,.26,0x216440)
  side(-10.97,62.12,z,1.67,.06,0x929999)
  box(-10.988,62.12,z,.024,.4,2.62,graphite)
  mark(t,-11,66.8,z,2.93,2.25,'#868985',-Math.PI/2)
  stem(0,72.77,z,2.21,.46,0x172b22)
 }
 for(let i=0;i<4;i++){
  const z=15.45-9.36*i
  mark(['IA','IB','IC','IN'][i],-11,9.3,z,3.8,2.34,'#828681',-Math.PI/2)
  box(0,1.25,z,10.8,2.41,7.88,0x43524d,.32)
  for(const a of [-1,1]){
   box(a*2.35,.17,z,3.68,.34,5.31,0x0a1112)
   box(a*2.35,-.021,z+1,.91,.092,1.25,0xad9263)
  }
 }
}
function shelly(s,key){
 if(key==='shelly')return originalShelly(s)
 const {box,pin,text,mark}=mould(s)
 const em=key==='em50'
 const [w,h,d]=[19,94,69]
 const m=h/2,z=d/2,back=-z+6,ledge=z-14
 s.anchor('seat',0,m*.001,0)
 box(0,m,(back+ledge)/2,w,h,ledge-back,ivory,.9)
 for(const sign of [-1,1]){
  const y=m+sign*(m+17.5)/2
  box(0,y,-z+3.2,w-.6,m-17.5,6.4,0xd4d7d4,.5)
  box(0,m+sign*20,-z+4.1,w-2,2,2.4,0x9ba5a6,.35)
 }
 box(0,m,z-7.5,w,44.5,14,0xf6f7f6,.7)
 box(0,m,z-.53,w-1.6,42,.28,ivory,.14)
 // https://eu.ecoflow.com/products/ecoflow-shelly-smart-meter
 // https://media.hornbach.de/hb/datasheet/as.187451623.pdf
 // 400 A, 3CT63 and EcoFlow are kit identifiers, not front printing.
 text('Shelly',0,m-3,z-.29,w*.68,4.1,'#303a3e')
 const lights=em?['Power','Wi-Fi','LAN','Out','Count']:['Power','Wi-Fi','LAN','Count']
 for(const [j,label] of lights.entries()){
  const y=m+17.1-j*4.06-(!em&&j===3?3.11:0)
  pin(5,y,z-.31,1.04,.2,0xa0a5a9)
  pin(5,y,z-.18,.79,.16,0x707678,'glass')
  text(label,-2.1,y,z-.29,7.8,2.27,'#415157')
 }
 pin(0,m-13.1,z-.3,2.94,.27,0x808689)
 pin(0,m-13.1,z-.15,2.45,.3,0xe2e5e6)
 text('Reset',0,m-18.2,z-.29,8.2,2.45,'#353a3d')
 for(let row=0;row<2;row++){
  const y=h-5.3-row*11.3,v=ledge+1+row*7
  if(em&&row){
   box(0,y,ledge+.4,16.3,8.3,.96,0xc0c4c6)
   for(const a of [-1,1])box(a*8.15,y,ledge+4,1.44,9.4,8.6,ivory,.45)
   box(0,y-4.1,ledge+4,16.8,1.25,8.6,ivory,.45)
  }else box(0,y,(v+ledge)/2,w-1.12,9.3,v-ledge+.34,0x3f8156,.35)
  box(0,h-y,(v+ledge)/2,w-1.1,9.3,v-ledge+.34,em&&!row?0x2a7196:graphite,.35)
  for(const a of [-1,1]){
   const x=a*4.3
   if(!em||!row){
    text(em?a<0?'O':'I':row?a<0?'A':'B':a<0?'C':'N',x,y-3.49,v+.24,1.94,1.72,'#e3f2ea')
    pin(x,y,v+.21,2.19,.33,carbon)
    pin(x,y,v+.44,1.83,.21,0x9ea5a8,'alloy')
    box(x,y,v+.59,2.65,.43,.13,carbon)
   }
   if(em&&!row){
    text(a<0?'N':'L',x,h-y+3.46,v+.24,2.05,1.74,'#e6f4f6')
    pin(x,h-y,v+.21,2.19,.33,carbon)
    pin(x,h-y,v+.44,1.83,.21,0x9ea5a8,'alloy')
    box(x,h-y,v+.59,2.65,.43,.13,carbon)
    continue
   }
   box(x,h-y-.77,v+.31,7.3,6.27,.51,0x090b0f,.2)
   for(const j of [-1,1])box(x+j*1.6,h-y-1,v+.62,.72,1.58,.18,0xaf996e)
   text(row?a<0?'IA':'IB':a<0?'IC':'IN',x,h-y+3.41,v+.26,3.64,1.91,'#dadcd7')
  }
 }
 // Side connection key. No installation diagram or inferred wiring.
 for(const a of [-1,1]){
  box(9.46,m+a*23,0,.08,.23,29.3,0x707776)
  box(9.46,m,a*14.64,.08,46,.23,0x707776)
 }
 const sideMark=(t,y,width)=>mark(t,9.53,y,0,width,3.26,'#4e585b',Math.PI/2)
 sideMark(em?'O       I':'C       N',m+18,18)
 if(!em)sideMark('A       B',m+11,18)
 sideMark('Shelly',m,14)
 sideMark('IA     IB',m-11,19)
 sideMark(em?'N       L':'IC     IN',m-18,19)
 sideMark('LAN',5,9)
 // The RJ45 is a separate end jack. Its offset is illustrative.
 box(0,.15,-13,15.2,.37,12.5,0xa7aaaa)
 box(0,-.045,-13,13.4,.09,10.6,carbon)
 for(let i=0;i<8;i++)box((i-3.5)*1.12,-.115,-10,.55,.09,2,0xc39949)
}
// Bare reader housings, without external USB leads.
// https://everhome.cloud/res/files/EcoTracker_IR_Quick_Guide_de.pdf
// https://everhome.cloud/res/files/EcoTracker_P1_Quick_Guide_en.pdf
// https://www.offgridtec.com/media/product_attachements/everHome_EcoTracker_Information.pdf
// https://d4o2fvgnpv65m.cloudfront.net/media-library/product/7308/EcoTracker_P1_Information.pdf
function ecoTracker(s,key){
 const {box,pin,mark}=mould(s)
 const ir=key==='ir',y=ir?17.5:26.5
 if(ir){
  // https://everhome.cloud/res/img/ecotracker_ir.png
  box(0,y,-1.48,35,35,19.04,0x242529,2.1)
  pin(0,y,9.17,16.15,2.46,0x333437)
  const p=(j,r,z)=>[.001*r*Math.cos(j*Math.PI/24),.001*(y+r*Math.sin(j*Math.PI/24)),.001*z]
  for(let j=0;j<48;j++){
   const strip=(r,z,u,v,c)=>s.facet(p(j,r,z),p(j,u,v),p(j+1,u,v),p(j+1,r,z),c)
   strip(8.27,10.4,8.57,11,0x232326)
   strip(8.57,11,15.87,11,0x333437)
   strip(15.87,11,16.15,10.4,0x303135)
  }
  for(const sign of [-1,1]){
   pin(sign*3.17,y,10.43,1.98,.11,0x212327)
   pin(sign*3.17,y,10.52,1.56,.14,0x070b0d,'glass')
  }
 }else{
  box(0,25.32,-8.6,50,50.64,4.8,0x212226,2.1)
  box(0,25.32,.37,50,50.64,13.08,0x303135,2.2)
  box(0,25.32,7.51,21,50.64,4.11,0x37383a,.8)
  // Raised rhombi on the centre spine and both lower shoulders.
  for(const x of [-17,0,17]){
   const z=x?6.91:9.565,u=x?6.56:10.4
   for(let j=0;j<4;j++){
    const v=1.36+j*12
    const point=(a,b,c)=>[(x+a)*.001,(v+b)*.001,(z+c)*.001]
    const p=[point(-u,0,0),point(u,0,0),point(u,12,0),point(-u,12,0)]
    const apex=point(0,6,1.435)
    for(let i=0;i<4;i++)s.facet(p[i],p[(i+1)%4],apex,apex,[0x303135,0x393a3d,0x3e3f42,0x333438][i])
   }
  }
  // The RJ12 is on the narrow end of the raised centre spine.
  box(0,50.94,-.36,21,3.85,20.76,0x26272a,.85)
  box(0,52.84,.6,16.45,.14,14.77,0x47474a)
  box(0,52.95,1.4,12.25,.1,8.8,0x080a0b)
  box(0,52.95,-4.04,8.38,.1,2.31,0x080a0b)
  box(0,52.95,-5.55,5.97,.1,1.4,0x080a0b)
  for(let i=0;i<6;i++)box((i-2.5)*1.24,53.026,3.6,.67,.082,2,0xab844b)
  s.anchor('seat',0,.053067,.0014)
 }
 usbC(s,0,-1)
 // The marking faces away from the sensor or the textured cover.
 mark('everHome',0,y+3,-11.01,17,3.4,'#a5aaaa',Math.PI)
 mark(ir?'EcoTracker IR':'EcoTracker P1',0,y-7,-11.01,ir?21:28,ir?2.3:3.6,'#a5aaaa',Math.PI)
}

// Shared rail moulding, H×W×D per product sheet. Front positions are
// illustrative, with unlit indicators and no live values or terminal wiring.
function rail(s,h,w,d,dark=false){
 const {box,pin,text}=mould(s)
 const m=h/2,z=d/2,step=z-Math.min(14,d*.31),back=-z+6
 s.anchor('seat',0,m*.001,0)
 const shell=dark?0x282b30:0xe9e9e6
 box(0,m,(back+step)/2,w,h,step-back,shell,1.1)
 for(const a of [-1,1]){
  box(0,m+a*(m+17.5)/2,-z+3.2,w-.6,m-17.5,6.4,dark?carbon:0xc2c4c6,.7)
  box(0,m+a*23,step+.35,w-1.6,1.2,1.7,dark?carbon:0xbfc6c9,.44)
 }
 box(0,m,(step+z-1.2)/2,w,45,z-step-.6,shell,1.1)
 box(0,m,z-.68,w-1.4,43,.52,dark?0x141619:0xf9faf9,.26)
 const screw=(x,y,r=2.8)=>{
  pin(x,y,step+.18,r,.52,0x424447)
  pin(x,y,step+.53,r*.747,.32,0xc0bfb7,'alloy')
  box(x,y,step+.75,r*.91,.42,.18,0x424446)
 }
 const lens=(x,y,r=1.46)=>{
  pin(x,y,z-.32,r,.28,dark?0x474b4c:0x999e9e)
  pin(x,y,z-.14,r*.647,.28,0x233434,'glass')
 }
 const button=(x,y,r)=>{
  pin(x,y,z-.36,r,.32,0x65686c)
  pin(x,y,z-.14,r*.764,.28,dark?0x373a3d:ivory)
 }
 return {m,z,step,box,pin,text,screw,lens,button}
}

// Huawei SmartPS-250A-T0 reference table, p.4. Use the nominal 101 mm
// YDS60-C24 enclosure rather than the 105 mm over the mounting catch.
// https://solar.huawei.com/download?p=%2F-%2Fmedia%2FSolarV4%2Fsolar-version2%2Fasia-pacific%2Fapac%2Fprofessionals%2Fall-products%2Fresidential%2Faccessories%2FSmart-PS-250A-T0%2FSmart-PS-250A-T0-datasheet.pdf
// https://api.emiter.net.pl/media/67f628cdb6dfc786820f95b7
// https://nrr.lt/storage/19182/Huawei-Information-Letter---Product-Change-Notice---SmartPowerSensor-EN.pdf
// https://nrr.lt/storage/20908/Datasheet-DHSU1079-CT-Smart-Power-Sensor-Quick-Guide-EN.pdf
function powerSensor(s,key,label){
 const yds=key==='yds',linyang=key==='dtsu71',h=yds?101:linyang?100:99.3
 const {m,z,step,box,pin,text,screw}=rail(s,h,72,66)
 // The Huawei change notice shows the blue DHSU variant. A green
 // border is present in another edition of the standalone quick guide.
 const accent=yds?0x148cbf:linyang?0x16478b:0x15a9d2
 if(linyang){
  for(const a of [-1,1]){
   const y=m+a*(m-12.5)
   box(0,y,step+.35,69,24.5,.9,ivory,.45)
   for(let j=-5;j<=5;j++)box(j*5.93,y,step+.95,4.91,19.6,.78,0xd4d5d2,.34)
   box(0,m+a*24,step+1.66,54,1.82,.82,0xb7bbbb,.4)
   for(const b of [-1,1])box(b*27.43,m+a*24,step+1.74,2.45,3.7,.76,0xcacccd,.3)
  }
  box(0,m-19,z-.36,67,1.3,.21,accent)
 }else{
  for(const a of [-1,1]){
   box(a*32.6,13,step+1.69,5.15,25.8,3.9,ivory,.74)
   box(a*32.6,h-13,step+1.69,5.15,25.8,3.9,ivory,.74)
   for(const b of [-1,1])box(a*36,m+b*31.57,-1.12,.04,5.8,2.36,0x686b6b)
  }
  box(0,19.5,step+.11,54.5,13,.22,0xcacdc9)
  if(yds){
   text('CT Current Input',-4.9,12.19,step+.31,26.2,2.8,'#2d3634')
   text('RS485',14.7,12.19,step+.31,8.6,2.8,'#2d3634')
  }
  else for(const [j,n] of [3,6,9,10].entries())text(String(n),15.4*(j-1.5),h-4.17,step+.4,3.35,2.77,'#212623')
  for(const n of [-3,-1,1,3])screw(7.7*n,h-9.3,2.77)
  box(0,19.5,step+.12,41,6,.49,yds?0x457b59:0xaeb4b6,.2)
  for(let i=0;i<8;i++){
   const x=(i-3.5)*4.85
   screw(x,19.5,1.94)
   if(yds){
    box(x,7,step+.24,4.69,5.25,.42,[0xefbd41,0x569f5a,0xff484d,0xc0c3c0][i>>1])
    text(['Ia*','Ia','Ib*','Ib','Ic*','Ic','A','B'][i],x,7,step+.53,3.54,2.03,'#272e31')
   }else text(String([13,14,16,17,19,21,24,25][i]),x,15.4,step+.39,3.24,2.3,'#212623')
  }
 }
 box(0,m+18.19,z-.36,68,3.34,.22,accent)
 if(!linyang){
  box(-23.3,m+16.47,z-.36,21.4,1.42,.22,accent)
  const v=(m+15.76)*.001,u=(m+17.05)*.001
  s.facet([-.0126,v,z*.001-.00025],[-.008,u,z*.001-.00025],[-.0126,u,z*.001-.00025],[-.0126,u,z*.001-.00025],accent)
 }
 text(label,-21,m+18.16,z-.10,21,2.66,'white')
 text('Smart Power Sensor',14,m+14.76,z-.15,27,2.51,'#2e3b39')
 const w=yds?48:linyang?53:49
 box(5,m+3.46,z-.26,w,16.6,.23,linyang?0x163b73:0x243127)
 box(5,m+3.46,z-.095,w-1.6,14.55,.19,0x536152,0,'glass')
 if(linyang)text('250A/50mA       50/60Hz',5,m-5.73,z-.12,38,2.41,'#283035')
 else text('250A/50mA',-27,m+3,z-.12,11.93,2.35,'#283035')
 pin(-16,m-11,z-.15,1.27,.23,graphite)
 for(const [i,t] of (linyang?['SET','↶','►']:['SET','ESC','➜']).entries()){
  const x=(i-1)*12.6+7.82
  if(yds)box(x,m-11,z-.21,9.21,6.7,.34,accent,.16)
  else{
   pin(x,m-11,z-.21,3.53,.28,accent)
   if(linyang)pin(x,m-11,z-.083,3.01,.128,ivory)
  }
  if(i===2||linyang&&i===1)arrow(s,x,m-11,z,linyang?(i===2?'triangle':'return'):'right')
  else text(t,x,m-11,z,yds?5.8:4.7,2.6,linyang?'#144886':'white')
 }
}

// https://static.toom.de/produkte/bilder/10520126/produktdatenblatt_10520126_01.pdf p.14
// A17X7 95/70/35 revision. Earlier sheets quote 90 mm instead of 95.
// https://www.hoymiles.com/uploadfile/1/202606/cc301784a8.pdf
// https://www.offgridtec.com/media/product_attachements/Zendure_Stromz%C3%A4hler-3CT_Bedienungsanleitung.pdf
// EF-EM-P3-120 manual p.3 front/side drawings establish the axis order.
// https://www.bbsmart.de/wp-content/uploads/2025/07/EcoFlow-Smart-Meter-User-Manual_endefr_V1.1.pdf
// https://eu.ecoflow.com/products/smart-meter-dual-ct
function currentMeter(s,key){
 const hm=key==='hmeter',ct=key==='ct',anker=key==='anker',dual=key==='dual'
 const [h,w,d]=hm?[94.5,19,68.5]:ct?[91,36.5,64]:anker?[95,35,70]:dual?[90,20,66]:[90,36,66]
 const {m,z,step,box,pin,text,screw,lens,button}=rail(s,h,w,d,!hm&&!ct)
 const {stem}=mould(s)
 if(hm){
  box(0,m+16,z-.35,16.3,6,.22,0x354c83)
  text('Hoymiles',0,m+16,z-.19,14.3,3.8,'white')
  text('Three-phase',0,m+11.53,z-.26,13.2,2.28,'#243445')
  text('Smart Meter',0,m+9.3,z-.26,12.7,2.28,'#243445')
  for(const [j,l] of ['power','485','radio'].entries()){
   const y=m+4.4-4.39*j
   box(2.65,y,z-.19,3.5,1.9,.38,0x25383e,.18,'glass')
   if(j===1)text(l,6.6,y,z-.24,3.4,1.98,'#37424a')
   else symbol(s,l,6.6,y,z-.24,.96,0x37424a)
  }
  button(-2.6,m-14,3.42)
  box(-2.6,m-14,z,.31,3.95,.04,0x555f68)
  for(const a of [-1,1]){
   const p=(x,y)=>[(x-2.6)*.001,(m-14+a*y)*.001,(z+.02)*.001]
   const stroke=(x,y,u,v)=>{
    const q=[p(x,y-.21),p(u,v-.21),p(u,v+.21),p(x,y+.21)]
    if((u-x)*a<0)q.reverse()
    s.facet(...q,0x555f68)
   }
   stroke(0,1.94,1.16,.93)
   stroke(1.16,.93,-1.14,-.96)
  }
  pin(-2.6,h-19,step+.38,2.55,.76,0xa9adb0,'alloy')
  // HMeter-CT-T120-RW, Rev. 1.3 §2.3. Top RS485, bottom CT and power.
  // https://manuals.plus/m/e81983e2954328d180082a0bbe398ba748e3a4dbbb508c78ecbc9a183925058f.pdf#page=8
  pin(-2.6,h-19,step+.8,1.7,.2,graphite)
  pin(-2.6,h-19,step+.94,.95,.16,carbon)
  box(0,h-.15,-.45,12.6,.32,10.4,0x59666c)
  for(const a of [-1,1]){
   box(0,h+.05,-.45+2.25*a,8.4,.11,3.3,carbon)
   box(.42,h+.098,-.45+2.25*a,3.2,.056,.97,0xbf9953)
  }
  socket(s,0,0,3.2,10.6,9.6,false)
  box(0,.15,-14.8,12.6,.34,23.1,0x59666c)
  for(let j=0;j<4;j++){
   const at=-22.9+5.4*j
   box(1.6,-.043,at,6.6,.116,3.6,carbon)
   box(1.6,-.102,at,3.79,.037,1.53,0xb19860)
   box(-3.7,-.043,at,2.3,.116,3.2,ivory)
  }
  return
 }
 if(ct){
  // ZDSMCT manual v2 §4.2 (p.5) and https://wiki.zendure.com/en/zendure-smart-meter-3ct
  // The N position is drawn next to IL3–IL1. Only those three and the
  // opposite 50 A bank are identified as CT inputs in the diagram.
  box(0,m,z-.37,34.4,42,.18,0x1e2022,.09)
  for(const [j,l] of ['N','L3','L2','L1'].entries()){
   const x=(j-1.5)*7.33
   screw(x,h-7.5,2.62)
   box(x,h-2.96,step+.11,3.84,3.12,.22,graphite)
   text(l,x,h-2.96,step+.35,3.32,2.14,'white')
  }
  for(const a of [-1,1])for(const y of [3.7,h-14])screw(a*15,y,2.34)
  for(const row of [3,4])for(let i=0;i<row;i++){
   const x=(i-(row-1)/2)*7.65,v=row===3?9:-4.8
   box(x,.24,v,7.23,.54,7.64,graphite,.23)
   box(x,-.042,v,5.87,.11,6.35,0x101214)
   for(const a of [-1,1]){
    box(x,-.103,v+a*1.52,3.04,.068,2.79,0xc0c1bf)
    box(x,-.14,v+a*1.52,1.47,.04,1.41,0x393e42)
   }
   if(row===3){
    box(x,3.04,step+.22,4.76,3.2,.53,graphite,.24)
    text(['L3′','L2′','L1′'][i],x,3.04,step+.59,4.23,2.44,'white')
    text('50A',x,6.32,step+.16,4.54,2.22,'#262b31')
   }else{
    box(x,0,-12.1,4.48,.13,3.15,graphite)
    const lower=(t,p,c)=>s.label(t,x*.001,-.00011,p*.001,.00414,.00214,c,Math.PI/2,0,{fit:true})
    lower(['N','IL3','IL2','IL1'][i],-12.1,'white')
    lower('120A',-15.72,'#262b31')
   }
  }
  text('ZENDURE',-5.78,m+9,z-.17,15.2,3.64,'#ededeb')
  for(const a of [-1,1]){
   pin(-5.78+a*1.69,m+13,z-.21,1.82,.16,0xd1d4d7)
   pin(-5.78+a*1.69,m+13,z-.11,1.19,.08,0x1e2022)
   box(-5.78+a*1.69,m+13,z-.055,1.67,.33,.06,0xd1d4d7)
  }
  box(-7.47,m+13,z-.055,.33,1.67,.06,0xd1d4d7)
  pin(8.7,m+9,z-.2,3.32,.4,ivory)
  for(const [j,t] of ['Power','IoT','ZenLink'].entries()){
   const x=(j-1)*9.14
   if(j===2)box(x,m-1.56,z-.2,3.55,3.55,.13,0xc7cfd5)
   symbol(s,['powerBolt','wifi','zenLink'][j],x,m-1.56,z-.084,1.83,j===2?0x1e2022:0xc7cfd5)
   text(t,x,m-5.35,z-.14,8.3,2.32,'#c7c9cd')
  }
  return
 }
 if(dual){
  // EFDualChannelCT. Each CT socket carries one group of three phases.
  // The 1.5 m antenna is separate. Only its coax connector is pictured.
  box(0,m-2,z-.38,17.6,34,.21,0x191b1d,.1,'glass')
  text('ECOFLOW',0,m+18.28,z-.16,14.3,2.61,'#d7dcde')
  for(const [j,t] of ['power','wifi','485'].entries()){
   const y=m+8.8-j*6
   lens(-4.1,y,1.15)
   if(j===2)text(t,1.27,y,z-.17,4.44,2.28,'#bfc5ca')
   else symbol(s,t,1.27,y,z-.17,1.02)
  }
  box(0,m-11.4,z-.15,6.3,4.44,.3,0x777d81,.14)
  text('Reset',0,m-11.4,z+.042,4.8,1.74,'#222326')
  pin(-2,h-15,step+.45,2.46,1.1,0xb28e48,'alloy')
  pin(-2,h-15,step+1,1.49,.18,0x725d35)
  pin(-2,h-15,step+1.12,.72,.16,0x272117)
  text('Wi-Fi',3.3,h-15,step+.13,5.2,2.02,'#c8d1d6')
  for(const top of [true,false]){
   const y=top?h:0,a=top?1:-1
   socket(s,0,y,6,13.3,11,top)
   box(0,y,-7.2,13.2,.14,10.7,0x54565a)
   box(0,y+.07*a,-7.2,11.3,.075,8.46,top?0xdc5d23:0x72828c)
   box(0,y+.11*a,-7.2,9.68,.04,5.2,top?0x833810:0x23282d)
   for(const side of [-1,1])box(side*10,m+a*30.6,-11.2,.03,4.78,1.51,0x090a0d)
   text(top?'CT1':'CT2',0,top?h-6:6,step+.19,7,3,'#c1c5ca')
  }
  return
 }
 // A17X7 carries its short antenna on the left. EF-EM-P3-120 has one
 // on the right, with RS485 and the modular CT socket on the upper end.
 const ax=anker?-10.8:8.1
 box(ax,h-17,step+3.1,6.44,5.91,7.44,0xb69553,.45,'alloy')
 // Short tapered mast with a collar and rolled cap.
 stem(ax,h-13.66,step+4.27,3.93,2.66,carbon)
 const mast=(i,dy,r)=>[(ax+r*Math.cos(i*Math.PI/12))*.001,(h-dy)*.001,(step+4.27+r*Math.sin(i*Math.PI/12))*.001]
 for(let i=0;i<24;i++)for(const [lo,r,hi,t] of [[13,3.96,1.2,3.17],[1.2,3.17,.23,2.46]])
  s.facet(mast(i,lo,r),mast(i,hi,t),mast(i+1,hi,t),mast(i+1,lo,r),carbon)
 stem(ax,h-.2,step+4.27,2.46,.4,carbon)
 for(const a of [-1,1]){
  const x=anker?4.85+3.66*a:-9.03+2.86*a
  screw(x,h-7.1,2.24)
  if(anker)text(a<0?'A':'B',x,h-3,step+.4,3.32,2.71,'white')
  else s.label(a<0?'B':'A',x*.001,(h+.13)*.001,-.00818,.0032,.00271,'white',-Math.PI/2,0,{fit:true})
 }
 if(anker){
  for(let n=-14;n<=14;n++){
   const x=n*2,a=Math.max(10,-16-x+11),b=Math.min(20,16-x+11)
   if(b<=a)continue
   const strip=(y,r)=>[(x+y-11+r)*.001,y*.001,(step+.17)*.001]
   s.facet(strip(a,-.42),strip(a,.42),strip(b,.42),strip(b,-.42),0x474950)
  }
  box(0,11.76,step+.28,5.74,4.36,.3,carbon)
  text('CT',0,11.76,step+.54,4.4,2.69,'white')
  socket(s,0,0,11.2,12.21,9.3,false)
  for(const [i,t] of ['L1','L2','L3','N'].entries()){
   const x=(i-1.5)*7.1
   stem(x,.08,-4,1.77,.25,0x080a0c)
   screw(x,6.8,2.14)
   text(t,x,2.58,step+.13,3.54,2.31,'white')
  }
  text('ANKER',0,m+14,z-.22,14.7,3.66,'white')
  text('S O L I X',0,m+10.35,z-.22,13.1,2.4,'white')
  for(const [i,t] of ['power','radio','485'].entries()){
   const x=-9.11+i*4.8
   box(x,m-9.17,z-.22,2.01,2.01,.36,0x43464a,.17,'glass')
   if(i===2)text(t,x,m-12.31,z-.22,4.01,1.78,'#c9ced6')
   else symbol(s,t,x,m-12.31,z-.22,.92)
  }
  button(8.54,m-9.17,2.98)
  symbol(s,'power',8.54,m-9.17,z+.06,1.67)
 }else{
  for(const [j,l] of ['L1','L2','L3','N'].entries()){
   const x=(j-1.5)*7.58
   screw(x,6,2.57)
   text(l,x,13.23,step+.34,3.3,2.71,'#c7d0d5')
  }
  for(let i=-9;i<=9;i++)box(i*1.78,m+22.52,z-7.4,.47,.12,11,0x414346)
  for(const a of [-1,1])for(const v of [-1,1])box(a*18,m+30.6*v,-11.1,.04,6,1.91,0x0d0f11)
  box(0,m,z-.34,33,41.9,.26,0x16171a,.12,'glass')
  for(const a of [-1,1])box(-9.03+2.86*a,h,-3,4.77,.11,5.53,0x0b0c0d)
  box(7,h,-3,14.1,.12,11.23,0x090b0d)
  for(let i=0;i<8;i++)box(7+(i-3.5)*1.12,h+.096,-.26,.55,.09,2,0xc39949)
  s.label('ECOFLOW',-.010,m*.001,(z-.14)*.001,.018,.0036,'white',0,-Math.PI/2,{fit:true})
  s.label('S m a r t   M e t e r',.014,m*.001,(z-.14)*.001,.025,.002,'#c7d0d5',0,-Math.PI/2,{fit:true})
  for(const [j,t] of ['power','wifi','485'].entries()){
   const y=m+11.5-6.46*j
   lens(8.31,y,1.11)
   if(j===2)text(t,8.31,y-2.56,z-.15,3.93,1.98,'#c7d0d5')
   else symbol(s,t,8.31,y-2.56,z-.15,.86)
  }
  box(8.31,m-9.1,z-.25,2.93,4.92,.5,0x52565a,.22)
 }
}

// HIT-(5–20)L-G3 p.43: Meter-1T-G3 or its two-port revision (CT2 unused).
// https://www.hoymiles.com/uploadfile/1/202605/dcf0a805f8.pdf
// https://www.top-photovoltaik.at/wp-content/uploads/2026/04/User-Manual-Hoymiles-Meter-G3-Series-EN-V1.0.pdf
function hitKit(s){
 const {box,stem,text}=mould(s)
 // Meter-G3 Fig. 2-1. Top connector accounts for 18.2 mm of 108.2 mm.
 s.anchor('seat',0,.045,0)
 box(0,45,-7,18,90,44,ivory,.75)
 for(const a of [-1,1])box(0,45+a*31.375,-31.82,18,27.25,6.36,ivory,.63)
 box(0,45,24.5,18,45,20.7,ivory,.85)
 box(0,45,34.87,15.86,41.9,.26,0xf0f0f1,.13)
 box(-1.1,98.84,-15,10.72,17.92,20,0x337d54,.46)
 for(let j=0;j<4;j++){
  const v=-22.5+5*j
  stem(-1.1,107.73,v,1.83,.56,0x1d3c27)
  stem(-1.1,107.94,v,1.37,.39,0x929996,'alloy')
  box(-1.1,108.13,v,2.13,.14,.42,graphite)
  box(4.29,94.1,v,.15,1.23,1.95,0x152f21)
 }
 for(const a of [-1,1]){
  box(a*8.95,45,34.21,.1,29.3,.77,0x55595a)
  box(.7,45+a*34.7,15.46,1.63,5.23,1.01,0xcacccd,.37)
 }
 // G3 p.13 defines eight positions on RS485. The CT openings only
 // reproduce the six contact strokes in figure 3-2, without a pinout.
 socket(s,-1.1,90,1.5,11.93,10.46,true,8)
 for(const v of [-10.54,1.88])socket(s,0,0,v,10.91,10.04,false,6)
 text('Hoymiles',0,60.9,35.04,11.3,2.77,'#214978')
 for(const [j,l] of ['RUN','COM','E'].entries()){
  const y=51.4-j*7.9
  box(3.9,y,34.98,2.52,2.52,.17,0xc0c7ca,.08,'glass')
  text(l,-1.77,y,35.04,l==='E'?1.69:5.46,2.02,'#214978')
 }
 text('Meter',0,28.98,35.04,6.83,2.24,'#214978')
}

// https://venturama-solar.de/wp-content/uploads/2024/04/Zendure-Smart-Monitor-CT-product-introduction-202403.pdf p.9
// Bare monitor only. The antenna and CTs are separate accessories.
function satellite(s){
 const {pin,box,text,stem}=mould(s)
 box(0,38.5,-1,140,77,33,carbon,14)
 box(0,38.5,14.76,133,69,4.52,graphite,2.2)
 for(const side of [-1,1])for(let n=-5;n<=5;n++)
  box(side*69,38.5+n*5,0,2,2,19,0x353639,.7)
 s.plate(0,.054,.01711,.123,.027,.013,0x151619,0,'glass')
 text('ZENDURE',0,29,17.1,36,8.6,'#e7ebee')
 text('SuperCharged',0,22.64,17.1,27,3.9,'#afb3b6')
 text('Satellite Monitor CT',0,14.72,17.1,43,3.88,'#afb3b6')
 for(const [i,t] of ['IOT','REV','RUN'].entries()){
  pin(-50,61-i*7,17.29,1.46,.42,0x576165,'glass')
  text(t,-42,61-i*7,17.18,7.36,3.21,'#ced4d8')
 }
 pin(48,54,17.22,7.8,.33,0x48494c)
 pin(48,54,17.44,6.52,.12,0x343639)
 text('IOT / RESET',29,54,17.19,19,3.2,'#ced4d8')
 stem(-35,76.94,0,3.19,.33,0xb09255,'alloy')
 stem(-35,77.13,0,1.52,.11,carbon)
 for(const x of [-18,-7]){
  stem(x,.12,0,4,.34,0x8e9599,'alloy')
  stem(x,-.06,0,2.88,.18,0x101114)
 }
 box(11,.05,0,18.7,.26,11.9,0x0d0f11,.12)
 for(const x of [6.9,15.1])box(x,-.08,0,2.3,.13,4.6,0x969da0)
}

// HomeWizard product information, EcoFlow P1 manual. The RJ12 stub is
// included in the envelope. Detached accessories are not pictured.
// https://provaria.nl/assets/files/productsheets/hwe-p1.pdf
// https://www.ecoflow.nl/data/upload/files/ecoflow-p1-meter-user-manual.pdf
function roundP1(s,key){
 const {pin,box,text,stem}=mould(s)
 const eco=key==='efp1',r=eco?21.7:23,h=eco?92:88,d=eco?20:15,z=d/2
 const colour=eco?0x232427:ivory
 // Both heads are circular with a rolled edge. The EcoFlow brand is on
 // the cable shoulder. Its front carries a status bar and central button.
 const bevel=4.2
 pin(0,r,-(bevel+.42)*.5,r,d-bevel-.42,colour)
 const edge=(i,j)=>{
  const a=i*Math.PI/24,b=j*Math.PI/8,t=(r-bevel*(1-Math.cos(b)))*.001
  return [t*Math.cos(a),r*.001+t*Math.sin(a),(z-.42-bevel*(1-Math.sin(b)))*.001]
 }
 for(let i=0;i<48;i++)for(let j=0;j<4;j++)
  s.facet(edge(i,j),edge(i+1,j),edge(i+1,j+1),edge(i,j+1),colour)
 pin(0,r,z-.71,r-bevel,.58,colour)
 if(eco){
  box(0,44.7,0,17.4,11.8,14,colour,2.1)
  text('ECOFLOW',0,46.6,7.1,13.4,2.5,'#ebecee')
  pin(0,r,z-.45,14.4,.51,0x0d0e0e)
  pin(0,r,z-.31,13.9,.38,0x2a2b2e)
  pin(0,r,z-.15,2.8,.22,0x101113)
  pin(0,r,z-.09,2.37,.18,0x28292b)
  box(0,r+9,z-.08,1.66,4.1,.16,0x9ca5a7,.08,'glass')
  s.pin(.02152,.0217,0,.00115,.00036,0x08090a,'x','body',16)
 }else{
  // https://cdn.homewizard.com/wp-content/uploads/2021/11/P1_meter_front.png
  // The lens ends at five and seven o'clock. The face is unprinted.
  pin(0,r,z-.24,11.38,.48,0xeeeef0)
  const point=(i,radius)=>{
   const a=(i-8)*Math.PI/24
   return [radius*Math.cos(a)*.001,(r+radius*Math.sin(a))*.001,(z-.21)*.001]
  }
  for(let i=0;i<40;i++)s.facet(point(i,11.36),point(i,12.24),point(i+1,12.24),point(i+1,11.36),0x799a8c,'glass')
 }
 usbC(s,0,0)
 const start=eco?49:r*2-1
 if(eco)stem(0,(h-14+start)/2,0,2.2,h-14-start,colour)
 else box(0,(h-14+start)/2,0,6.15,h-14-start,2.58,ivory,.82)
 rj12(s,0,h,0)
}

// https://tibber.com/de/store/produkt/pulse-ir
// https://balkonkraftwerk-sued.de/wp-content/uploads/Zendure-D0-Bedienungsanleitung.pdf
// https://natec.com/wp-content/uploads/2025/10/NL_Smart-Meter-Reader-P1-User-Manuel_ENNL-V1.0-20250516.pdf
function longReader(s,key,mountedD0){
 const {pin,box,text,stem}=mould(s)
 if(key==='tibber'){
  box(0,50,0,36,64,26,0x2e2f34,.5)
  for(const y of [18,82])pin(0,y,0,18,26,0x2e2f34)
  // The removable optical reader is stowed against the back. Its
  // short visible loop stays within the 29 mm transport depth.
  pin(0,82,-13.56,15.1,1.26,0x46484a)
  pin(0,82,-14.2,13.69,.21,graphite)
  for(const sign of [-1,1])pin(sign*3.96,82,-14.33,2.56,.34,0x090c10,'glass')
  s.lead([[0,.0677,-.01347],[-.0034,.061,-.01347],[-.004,.054,-.01347],
   [.001,.050,-.01347],[.003,.044,-.0127]],.00066)
  pin(0,82,13.21,14.8,.72,0x0f1012)
  pin(0,82,13.83,13.2,1.34,0x35373b)
  pin(0,68.1,13.74,.64,.41,ivory,'glass')
  text('tibber',3.24,82,14.52,15.7,5,'#181a1e')
  const a=[[-11,82],[-7.17,86],[-8.37,83.1],[-5.44,83.1],[-9.5,78],[-8.45,82]]
  for(const [j,p] of a.entries()){
   const q=a[(j+1)%a.length],pt=(v,b)=>[v[0]*.001,(v[1]+b)*.001,.014529]
   const layer=[pt(p,-.29),pt(q,-.29),pt(q,.29),pt(p,.29)]
   if(p[0]>q[0])layer.reverse()
   s.facet(...layer,0x191a1d)
  }
  return
 }
 const optical=key==='d0',h=98.47,x=optical?33:28
 // Track the surveyed shell independently of the folded tether. The
 // complete assembly is still used for carton placement and picking.
 box(0,h/2,-.73,37,h,24.54,ivory,7,'reader-shell')
 box(0,h/2,10,35.3,96.9,6,0x222326,2.9,'reader-shell')
 pin(0,28,12.99,.91,.24,0x616d70,'glass')
 text('ZENDURE',0,18,13.07,21.6,4.5,'#c6c8cb')
 for(const a of [-1,1]){
  pin(a*1.95,22.7,13,2.14,.11,0xd3d5d8)
  pin(a*1.95,22.7,13.06,1.43,.04,0x222326)
 }
 // Battery door seam follows the white rear shell.
 for(const a of [-1,1]){
  box(a*11.47,50,-13, .33,79,.04,0xafb6b9)
  box(0,50+39.5*a,-13,23,.33,.04,0xafb6b9)
 }
 s.facet([-.0018,.011,.01308],[0,.008,.01308],[.0018,.011,.01308],[.0018,.011,.01308],0xd0d5da)
 usbC(s,-7.2,0)
 box(0,.35,0,5.4,3.54,5.4,ivory,.8)
 // Shortened service loop for display. It exits the base and curls back
 // beside the case rather than placing an optical sensor on the fascia.
 s.lead([[0,.001,0],[0,-.004,0],[.004,-.007,0],[x*.001-.009,-.007,0],
  [x*.001-.002,-.004,0],[x*.001,.003,0],[x*.001,.01,0]],.00149,ivory)
 // Zendure D0 manual p.4, installation step 5. Seat just the optical
 // head against the plate at the battery door, keeping the case upright.
 const centre=mountedD0?-13.02+5.53+.36/2:0
 if(mountedD0)s.lead([[x*.001,.0095,0],[x*.001,.024,centre*.0002],
  [x*.001,.044,centre*.0009],[x*.001,.0545,centre*.001]],.00149,ivory)
 else stem(x,32,0,1.49,45,ivory)
 if(optical){
  const lensZ=offset=>centre+(mountedD0?-offset:offset)
  pin(x,65,centre,13.2,9.8,0xd3d5d4)
  pin(x,65,lensZ(5),11.8,.72,0x949c9e)
  pin(x,65,lensZ(5.37),9.8,.24,ivory)
  for(const a of [-1,1])pin(x+a*3.65,65,lensZ(5.53),2.33,.36,0x0f1418,'glass')
 }else rj12(s,x,69,0)
}

// https://dura-solar.de/media/2d/26/c8/1751286562/411015_EcoTracker-Datenblatt.pdf
// Basic Tutorials' 2023 unboxing, IMG_0078–0080, shows the asymmetric
// shoulder, blue optical face and orange name strip on the opposite side.
// https://basic-tutorials.de/tests/technik-gadgets/everhome-ecotracker/
function originalTracker(s){
 const {box,pin,mark}=mould(s)
 box(0,19.5,-2.5,37,39,17,0x244e99,.74)
 box(7.7,45.55,-2.5,21.6,18.9,17,0x244e99,.74)
 pin(-2.18,38.68,-2.5,16.32,16.94,0x244e99)
 pin(-1.28,36.4,8.21,16.85,4.79,0x234d9b)
 for(const sign of [-1,1])pin(-1.28+sign*3.51,36.4,10.71,2.52,.58,0x0d1013,'glass')
 box(0,24.64,-11,28.5,34.2,.05,0x224684)
 box(0,29.03,-11.05,28.5,6.71,.075,0xe29d3c)
 mark('everHome',0,36.7,-11.09,15.6,3.2,'#e1ebef',Math.PI)
 mark('EcoTracker',0,29.03,-11.12,23,4.14,'#e1ebef',Math.PI)
 usbC(s,0,-1)
}
function generic(s,family,label){
 const lan=family==='LAN'
 const {box,pin,text}=mould(s)
 box(0,47,-8,70,94,47,0xdde1db,1.4)
 box(0,47,22,70,52,19,0xeef1ed,1)
 box(0,53.8,31.5,53,13,.7,0x1d3438,.35,'glass')
 pin(-21,53.8,31.98,1.8,.4,0x62686c,'glass')
 if(meterIdOf(label)){
  const [brand,...model]=label.split(' ')
  text(brand,0,65.3,31.7,38,6.21,'#27343a')
  text(model.join(' '),0,38.5,31.7,56,5.58,'#27343a')
 }else text(label,0,40,31.7,56,4.2,'#27343a')
 for(const y of [10,84])for(const x of [-23,0,23]){
  pin(x,y,15.56,4.35,.32,0x525b60)
  pin(x,y,15.77,3.3,.35,0x9ca6a8,'alloy')
  box(x,y,16,4.9,.67,.2,graphite)
 }
 if(lan){
  box(0,27,31.54,14.5,9,.55,0x252928)
  for(let i=0;i<8;i++)box((i-3.5)*1.12,28.8,31.86,.55,2,.19,0xc39949)
 }
}

function meterBody(label,mountedD0=false){
 const family=meterFamily(label)
 const cacheKey=mountedD0?label+' / mounted':label
 if(!casts.has(cacheKey)){
  const s=workshop(label),key=meterIdOf(label)
  if(family==='AE1X0')solix(s)
  else if(family==='DTSU666-H')huawei(s)
  else if(['pro','pro400','pro63','shelly','efpro','em50'].includes(key))shelly(s,key)
  else if(key==='ir'||key==='ep1')ecoTracker(s,key)
  else if(['dhsu','dtsu71','yds'].includes(key))powerSensor(s,key,label)
  else if(['hmeter','ct','anker','ef','dual'].includes(key))currentMeter(s,key)
  else if(key==='hit')hitKit(s)
  else if(key==='satellite')satellite(s)
  else if(key==='efp1'||key==='wizard')roundP1(s,key)
  else if(['tibber','d0','p1'].includes(key))longReader(s,key,mountedD0)
  else if(key==='tracker')originalTracker(s)
  else generic(s,family,label)
  const body=s.finish({id:family})
  // Assembly datum only. It must not be offered as a player wiring port.
  if(body.userData.ports.seat){
   body.userData.seat=body.userData.ports.seat
   delete body.userData.ports.seat
  }
  body.name=label
  casts.set(cacheKey,body)
 }
 return casts.get(cacheKey).clone()
}

export function inspectionMeter(label){
 return meterBody(label)
}

// Section through the downward-facing P1 port on the house meter.
// The connector centre and insertion depth follow each plug, even when
// the cable is off-axis. The port shell is schematic, in millimetres.
// https://helpdesk.homewizard.com/en/articles/5936058-how-to-install-the-p1-meter
// https://support.everhome.cloud/en-US/kb/article/10/commissioning-of-the-ecotracker-p1
const sockets=new Map()
function p1Socket(key,z){
 if(!sockets.has(key)){
  const s=workshop('P1'),{box,stem,text}=mould(s)
  // The EcoTracker P1 has its own socket. Its supplied RJ12 patch lead
  // joins the two sockets. The other three readers have captive plugs.
  const patch=key==='ep1',tip=patch?21:0,depth=z+5.9
  if(patch){
   for(let i=0;i<6;i++)box((i-2.5)*1.24,.08,z+2.2,.51,.16,1.8,0xc19654)
   box(0,2.08,z,9.7,3.84,7.2,0xa9b6bd,.32)
   box(0,4.7,z,9.95,1.6,7.6,graphite,.35)
   stem(0,8.35,z,1.52,6,carbon)
   box(0,11.9,z,9.95,1.6,7.6,graphite,.35)
   box(0,tip-4.2,z,9.7,8.4,7.2,0xa9b6bd,.32)
   for(let i=0;i<6;i++)box((i-2.5)*1.25,tip-3.5,z+3.68,.7,6,.22,0xd0a250)
  }
  // Leave the bottom open for the strain relief and spring latch.
  const edge=0x5b6367
  box(0,tip+1.6,depth/2,14.4,3.2,depth,edge,.24)
  for(const a of [-1,1])box(a*6.18,tip-4,depth/2,2.04,8,depth,edge,.17)
  box(0,tip-4,(z-6.6)/2,10.32,8,z-6.6,edge)
  box(0,tip-4,z+4.95,10.32,8,1.9,edge)
  for(let i=0;i<6;i++)box((i-2.5)*1.25,tip-3.5,z+3.895,.45,5.5,.21,0xae813d)
  text('P1',0,tip-2.5,depth+.025,5,3.25,'#ffffff')
  const port=s.finish({id:'p1-socket'},true)
  port.name='P1'
  sockets.set(key,port)
 }
 return sockets.get(key).clone()
}

// The service panel persists through phase changes. Swap its one instance
// only after handover or a completed retrofit. The cached inspection mesh
// and all tray transforms remain untouched.
export function serviceMeter(panel,dinRail){
 let mounted,inlet
 return g=>{
  const label=g?.checked?installedMeter(g):
   g?.phase==='check'&&g.smartPage===4&&g.receipt?receiptMeter(g.receipt):''
  const key=meterIdOf(label)
  panel.visible=!!key||/^Smart Meter · (Funk|LAN) · Spielmodell$/.test(label)
  dinRail.visible=!!key&&key!=='satellite'&&!['IR','P1'].includes(meterFamily(label))
  if(mounted?.name===label&&panel.visible)return
  mounted?.removeFromParent()
  inlet?.removeFromParent()
  inlet=null
  mounted=null
  if(!panel.visible)return
  mounted=meterBody(label,key==='d0')
  const {size}=mounted.userData
  mounted.position.set(0,-size.y/2,size.z/2)
  if(key==='ir'||key==='tracker')mounted.rotation.y=Math.PI
  panel.add(mounted)
  // The HIT terminal extends above the main case. Align the rail with
  // the actual rear slot, not the midpoint of the full bounding box.
  const seat=mounted.userData.seat
  dinRail.position.y=dinRail.visible&&seat?mounted.position.y+seat[1]:0
  if(seat&&meterFamily(label)==='P1'){
   inlet=p1Socket(key,(mounted.position.z+seat[2])*1000)
   inlet.position.set(mounted.position.x+seat[0],mounted.position.y+seat[1]-(key==='ep1'?0:.008),0)
   panel.add(inlet)
  }
 }
}
