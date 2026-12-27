import {workshop} from './lab-hardware-geometry.js'
import {meterFamily} from './smart-meter.js'

// Local dimensions in mm, front +Z, bottom at Y = 0. Only casing envelopes
// are surveyed. Recesses and lens colours are for visual identification.
const casts=new Map()
const graphite=0x303134,carbon=0x16181a,ivory=0xe6e6e3,blue=0x119ad7
function mould(s){
 return {
  box:(x,y,z,w,h,d,c,r=0,f)=>s.box(x*.001,y*.001,z*.001,w*.001,h*.001,d*.001,c,r*.001,f),
  pin:(x,y,z,r,h,c,f)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'z',f,20),
  text:(t,x,y,z,w,h,c)=>s.label(t,x*.001,y*.001,z*.001,w*.001,h*.001,c,0,0,{fit:true})
 }
}

// AE1X0, 105 × 19 × 66.7. https://www.ankersolix.com/de/products/ae1x0311
function solix(s){
 const {box,pin,text}=mould(s)
 // The rail channel is open across the back between the two catches.
 box(0,52.5,-4,19,105,47,graphite,1.1)
 for(const y of [16.5,88.5])box(0,y,-30.1,18.9,33,6.5,graphite,.55)
 box(0,71.5,-28.3,18.4,2.4,1.7,carbon)
 box(0,32.2,-28.4,18.4,2.6,1.9,carbon)
 box(0,89.3,20,17.1,29.8,1.8,0x414347,.45)
 // Contact housings, snap tabs and the brass antenna socket.
 for(const z of [-20,-5,10]){
  box(0,104.81,z,13,.37,11,0x080a0c)
  for(const x of [-4,0,4])box(x,104.91,z-4.1,2.2,.18,2.2,z===10?0x97c86b:0x575955)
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
 for(const [i,t] of ['⏻','⌁','485'].entries()){
  const y=54.1-i*4.85
  pin(3.1,y,32.74,1.28,.19,0x2a2e32)
  pin(3.1,y,32.88,.89,.16,0x62686c,'glass')
  text(t,-1.7,y,32.82,i===2?4.8:2.9,i===2?1.9:3.1,'#c7cfd5')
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

// DTSU666-H, 100 × 72 × 65.5. https://solar.huawei.com/en/products/dtsu666-h-100a/specs/
function huawei(s){
 const {box,pin,text}=mould(s)
 box(0,50,-6,71.8,100,41,0xe1e0df,1.05)
 for(const sign of [-1,1]){
  box(0,50+sign*33,-29.4,71,34,6.7,0xd1d2cd,.6)
  box(0,50+sign*36,16,71,27.8,5.5,ivory,.85)
  box(0,50+sign*35.7,18.83,45,25.6,.25,0xf2f1ef)
  box(0,50+sign*23.9,19.5,44.9,2.3,1.4,0xc7c8c3,.3)
  for(const x of [-29.1,29.1]){
   box(x,50+46.1*sign,18.88,2.45,2.2,.44,0x424440)
   box(x,50+46.1*sign,19.09,1.85,1.6,.19,carbon)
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
 box(4.5,52.55,32.12,49.1,16.15,.42,0x141b16,.2)
 box(4.5,52.55,32.38,47.5,14.4,.15,0x42503a,.07,'glass')
 for(const [i,t] of ['SET','ESC','➜'].entries()){
  const x=-1.95+12.45*i
  box(x,37.65,32.17,9.95,7.65,.46,0xbcc9c9,.2)
  box(x,37.65,32.26,9.35,7,.84,blue,.42)
  text(t,x,37.65,32.75,i===2?4.4:5.7,i===2?3.5:2.65,'white')
 }
 pin(-11.5,36.3,32.16,1.15,.4,blue)
 pin(-11.5,36.3,32.42,.74,.15,graphite)
 text('100A/40mA',-27.5,52.4,32.1,10.8,2,'#30363a')
 text('50/60Hz',-27.5,46.5,32.1,8.5,2,'#30363a')
}

// Simplified inspection models for DIN-rail devices and external readers.
// The label follows the selected meter even when two share the same case.
function reader(s,family,label){
 const {box,pin,text}=mould(s)
 if(family==='IR'){
  pin(0,35,0,29,25,ivory)
  pin(0,35,12.7,23,1.8,graphite)
  pin(0,41,13.8,3,1,0x44615c,'glass')
 }else{
  box(0,34,0,40,52,22,graphite,3)
  box(0,34,11,35,47,1,0x213341,2)
  box(0,64,0,11,9,7,0xbecac8,.8)
  for(let i=0;i<6;i++)box(i*1.35-3.4,65,3.55,.8,4,.2,0xd3a449)
 }
 box(0,6,0,5,12,5,carbon,1)
 text(family,0,33,14.4,12,5.5,'white')
 text(label,0,25,14.4,31,3,'white')
}
function generic(s,family,label){
 const lan=family==='LAN'
 const {box,pin,text}=mould(s)
 box(0,47,-8,70,94,47,0xdde1db,1.4)
 box(0,47,22,70,52,19,0xeef1ed,1)
 box(0,53.8,31.5,53,13,.7,0x1d3438,.35,'glass')
 pin(-21,53.8,31.98,1.8,.4,0x62686c,'glass')
 text(label,0,40,31.7,56,4.2,'#27343a')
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

export function inspectionMeter(label){
 const family=meterFamily(label)
 if(!casts.has(label)){
  const s=workshop(label)
  if(family==='AE1X0')solix(s)
  else if(family==='DTSU666-H')huawei(s)
  else if(family==='IR'||family==='P1')reader(s,family,label)
  else generic(s,family,label)
  const body=s.finish({id:family})
  body.name=label
  casts.set(label,body)
 }
 return casts.get(label).clone()
}
