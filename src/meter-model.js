import {workshop} from './lab-hardware-geometry.js'
import {meterFamily,meterIdOf} from './smart-meter.js'

// Local dimensions in mm, front +Z, bottom at Y = 0. Only casing envelopes
// are surveyed. Recesses and lens colours are for visual identification.
const casts=new Map()
const graphite=0x303134,carbon=0x16181a,ivory=0xe6e6e3,blue=0x119ad7
function mould(s){
 return {
  box:(x,y,z,w,h,d,c,r=0,f)=>s.box(x*.001,y*.001,z*.001,w*.001,h*.001,d*.001,c,r*.001,f),
  pin:(x,y,z,r,h,c,f)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'z',f,r>=12?48:20),
  stem:(x,y,z,r,h,c,f)=>s.pin(x*.001,y*.001,z*.001,r*.001,h*.001,c,'y',f,20),
  text:(t,x,y,z,w,h,c)=>s.label(t,x*.001,y*.001,z*.001,w*.001,h*.001,c,0,0,{fit:true})
 }
}
function usbC(s,x,z){
 const {box}=mould(s)
 box(x,.22,z,9.7,.45,3.8,0x787e81,.2)
 box(x,.08,z,8.6,.24,2.9,0x090b0c,.11)
 box(x,.02,z,6.6,.21,.6,0xc0c7ca)
}
function rj12(s,x,end,z){
 const {box}=mould(s)
 box(x,end-7.5,z,9.7,15,7.2,0xa9b6bd,.53)
 box(x,end-14,z,10.1,2.4,8.2,0xc1c7cb,.45)
 box(x,end-8.8,z-4.1,4.2,9.6,1.3,0x808689,.35)
 for(let i=0;i<6;i++)box(x+(i-2.5)*1.25,end-3.5,z+3.68,.7,6,.22,0xd0a250)
}

// AE1X0, 105 × 19 × 66.7. https://www.ankersolix.com/de/products/ae1x0311
function solix(s){
 const {box,pin,text}=mould(s)
 // The rail channel is open across the back between the two catches.
 box(0,52.5,-4,19,104.4,47,graphite,1.1)
 for(const y of [16.5,88.5])box(0,y,-30.1,18.9,33,6.5,graphite,.55)
 box(0,71.5,-28.3,18.4,2.4,1.7,carbon)
 box(0,32.2,-28.4,18.4,2.6,1.9,carbon)
 box(0,89.3,20,17.1,29.8,1.8,0x414347,.45)
 // Three-phase AE1X0311, p.3. Rear to front: CT (PV/ESS), CT (GRID), RS485.
 // https://bilder.obi.at/bbaa181d-70f4-4308-804e-a2cbc49cdf11/document.pdf
 for(const z of [-22.15,-7.95]){
  box(0,104.72,z,12.4,.33,11.2,0x080a0c)
  for(const x of [-3.3,0,3.3])for(const a of [-1,1])box(x,104.916,z+a*2.2,.92,.11,.96,0xafbdc4)
 }
 box(0,104.72,4.55,11.8,.33,8.2,0x53595c)
 for(const a of [-1,1])box(0,104.915,4.55+a*1.9,7.8,.12,2.8,0x080a0c)
 // The lower edge carries the four AC contacts L1, L2, L3 and N.
 box(0,.345,-11.25,11.8,.34,29.6,0x545a5d)
 for(let j=0;j<4;j++){
  const z=-22.05+7.2*j
  box(0,.168,z,8.6,.16,5.8,0x080a0c)
  box(0,.074,z,3.8,.11,1.66,0xb89758)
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

// The three Pro sets differ primarily in the included CTs. Same 19 mm
// instrument housing. The legacy 3EM is shorter and has a single lens.
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em-400
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em-3ct63
// https://kb.shelly.cloud/knowledge-base/shelly-3em
// SunEnergyXT version notes identify its EM-50 as the Pro meter.
// https://apps.apple.com/de/app/sunenergyxt/id6444396114
// https://kb.shelly.cloud/knowledge-base/shelly-pro-em-50
function shelly(s,key){
 const {box,pin,text}=mould(s)
 const pro=key!=='shelly',em=key==='em50'
 const [w,h,d]=pro?[19,94,69]:[22,73,57]
 const m=h/2,z=d/2,back=-z+5,ledge=z-14
 box(0,m,(back+ledge)/2,w,h,ledge-back,ivory,.9)
 for(const sign of [-1,1]){
  const y=m+sign*(m+17.5)/2
  box(0,y,-z+2.7,w-.6,m-17.5,5.4,0xd4d7d4,.5)
  box(0,m+sign*20,-z+4.1,w-2,2,2.4,0x9ba5a6,.35)
 }
 box(0,m,z-7.5,w,44.5,14,0xf6f7f6,.7)
 box(0,m,z-.53,w-1.6,42,.28,ivory,.14)
 // https://eu.ecoflow.com/products/ecoflow-shelly-smart-meter
 // https://media.hornbach.de/hb/datasheet/as.187451623.pdf
 // Same Pro shell for each CT bundle, with different silkscreen.
 text(key==='efpro'?'EcoFlow × Shelly':'Shelly',0,m+(pro?-3:15.2),z-.29,w*.82,3.8,'#303a3e')
 text(({shelly:'3EM',pro:'Pro 3EM',efpro:'Pro 3EM',pro400:'Pro 3EM-400',pro63:'Pro 3EM-3CT63',em50:'Pro EM-50'})[key],0,m+(pro?-7.2:10.7),z-.29,w*.8,2.4,'#2a5369')
 if(!pro){
  // Six terminals N, VA, VB, VC, I, O opposite four CT channels.
  const {stem}=mould(s)
  box(0,m-6,z-.31,5.5,1.9,.26,0x263133,.09,'glass')
  for(let i=0;i<6;i++){
   const v=-18+6.6*i
   stem(0,h-.065,v,2.16,.16,carbon)
   stem(0,h+.016,v,1.64,.075,0xb7bdbe,'alloy')
   box(0,h+.066,v,2.64,.064,.42,graphite)
  }
  for(let i=0;i<4;i++){
   const v=-17+9.4*i
   box(0,.14,v,10,.33,7.3,graphite)
   for(const a of [-1,1])box(a*2.1,0,v,3,.12,4.2,0x080a0c)
  }
  return
 }
 const lights=em?['Power','Wi-Fi','LAN','Out','Count']:['Power','Wi-Fi','LAN','Count']
 for(const [j,label] of lights.entries()){
  const y=m+17.1-j*4.06-(!em&&j===3?3.11:0)
  pin(5,y,z-.31,1.18,.2,graphite)
  pin(5,y,z-.18,.89,.16,0x565e60,'glass')
  text(label,-2.1,y,z-.29,7.8,2.27,'#415157')
 }
 pin(0,m-13.1,z-.3,2.94,.27,0x808689)
 pin(0,m-13.1,z-.15,2.45,.3,0xe2e5e6)
 text('Reset',0,m-18.2,z-.29,8.2,2.45,'#353a3d')
 for(let row=0;row<2;row++){
  const y=h-5.3-row*11.3,v=ledge+1+row*7
  box(0,y,(v+ledge)/2,w-1.12,9.3,v-ledge+.34,em&&row?ivory:0x3f8156,.35)
  box(0,h-y,(v+ledge)/2,w-1.1,9.3,v-ledge+.34,em&&!row?0x2a7196:graphite,.35)
  for(const a of [-1,1]){
   const x=a*4.3
   if(!em||!row){
    pin(x,y,v+.21,2.19,.33,carbon)
    pin(x,y,v+.44,1.83,.21,0x9ea5a8,'alloy')
    box(x,y,v+.59,2.65,.43,.13,carbon)
   }
   if(em&&!row){
    pin(x,h-y,v+.21,2.19,.33,carbon)
    pin(x,h-y,v+.44,1.83,.21,0x9ea5a8,'alloy')
    box(x,h-y,v+.59,2.65,.43,.13,carbon)
    continue
   }
   box(x,h-y,v+.31,7.3,7.3,.51,0x090b0f,.2)
   for(const j of [-1,1])box(x+j*1.6,h-y,v+.62,.54,1.25,.18,0x837868)
  }
 }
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
 const {box,pin,text}=mould(s)
 const ir=key==='ir',y=ir?17.5:26.5
 if(ir){
  box(0,y,-.6,35,35,20.8,graphite,3)
  pin(0,y,9.94,14.4,.62,0x424348)
  pin(0,y,10.26,13.4,.24,carbon)
  pin(0,y,10.51,7.88,.41,0x383a3c)
  for(const sign of [-1,1])pin(sign*3.48,y,10.76,2.27,.48,0x070b0d,'glass')
 }else{
  box(0,y,-2.5,50,53,17,0x222326,3)
  box(0,y,7.47,48,50,3.8,graphite,1.8)
  for(const side of [-1,1]){
   for(const v of [-1,1]){
    const apex=[side*.009,.0265, .0105]
    const strip=[[side*.024,.0265,.0094],[side*.024,.0265+v*.024,.0094],[0,.0265+v*.024,.0094],apex]
    if(side*v<0)strip.reverse()
    s.facet(...strip,v===side?0x383a41:0x292b2e)
   }
  }
  // The RJ12 is on the narrow end of the raised centre spine.
  box(0,y,8.4,21,52,5.2,0x26272a,1)
  box(0,51.2,.6,21,3.6,19.5,0x26272a,.85)
  box(0,52.95,0,14,.18,11,0x080a0b)
  box(0,52.95,-6,7,.18,1.8,0x080a0b)
  for(let i=0;i<6;i++)box((i-2.5)*1.24,53.064,3.6,.67,.085,2,0xab844b)
  text('everHome',0,y,11.06,20,3.1,'#a5aaaa')
 }
 usbC(s,0,-1)
 text(ir?'EcoTracker IR':'EcoTracker P1',0,ir?1.88:7,ir?9.94:11.06,ir?15:23,ir?1.8:2.6,'#a5aaaa')
}

// Shared rail moulding, H×W×D per product sheet. Front positions are
// illustrative, with unlit indicators and no live values or terminal wiring.
function rail(s,h,w,d,dark=false){
 const {box,pin,text}=mould(s)
 const m=h/2,z=d/2,step=z-Math.min(14,d*.31),back=-z+5
 const shell=dark?0x282b30:0xe9e9e6
 box(0,m,(back+step)/2,w,h,step-back,shell,1.1)
 for(const a of [-1,1]){
  box(0,m+a*(m+17.5)/2,-z+2.7,w-.6,m-17.5,5.4,dark?carbon:0xc2c4c6,.7)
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
   for(let j=-5;j<=5;j++)box(j*5.93,y,step+.95,4.52,20,.78,0xd4d5d2,.34)
  }
  box(0,m-19,z-.36,67,1.3,.21,accent)
 }else{
  for(const n of [-3,-1,1,3])screw(7.7*n,h-9.3,2.77)
  box(0,19.5,step+.12,41,6,.49,yds?0x457b59:0xaeb4b6,.2)
  for(let i=0;i<8;i++){
   const x=(i-3.5)*4.85
   screw(x,19.5,1.94)
   if(yds){
    box(x,7,step+.24,4.69,5.25,.42,[0xefbd41,0x569f5a,0xff484d,0xc0c3c0][i>>1])
    text(['Ia*','Ia','Ib*','Ib','Ic*','Ic','A','B'][i],x,7,step+.53,3.54,2.03,'#272e31')
   }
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
 box(5,m+3.46,z-.17,w,16.6,.23,0x243127)
 box(5,m+3.46,z-.065,w-1.6,14.55,.13,0x536152,0,'glass')
 pin(-16,m-11,z-.15,1.27,.23,graphite)
 for(const [i,t] of (linyang?['SET','↶','►']:['SET','ESC','➜']).entries()){
  const x=(i-1)*12.6+7.82
  if(yds)box(x,m-11,z-.21,9.21,6.7,.34,accent,.16)
  else{
   pin(x,m-11,z-.21,3.53,.28,accent)
   if(linyang)pin(x,m-11,z-.083,3.01,.128,ivory)
  }
  text(t,x,m-11,z,yds?5.8:4.7,2.6,linyang?'#144886':'white')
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
  text('Three-phase Smart Meter',0,m+10.56,z-.26,16.6,2.1,'#243445')
  for(const [j,l] of ['⏻','485','Wi-Fi'].entries()){
   const y=m+4.4-4.39*j
   box(2.65,y,z-.19,3.5,1.9,.38,0x25383e,.18,'glass')
   text(l,6.6,y,z-.24,3.4,1.98,'#37424a')
  }
  button(-2.6,m-14,3.42)
  pin(-2.6,h-19,step+.38,2.55,.76,0xa9adb0,'alloy')
  // HMeter-CT-T120-RW, Rev. 1.3 §2.3. Top RS485, bottom CT and power.
  // https://manuals.plus/m/e81983e2954328d180082a0bbe398ba748e3a4dbbb508c78ecbc9a183925058f.pdf#page=8
  pin(-2.6,h-19,step+.8,1.7,.2,graphite)
  pin(-2.6,h-19,step+.94,.95,.16,carbon)
  box(0,h-.08,-.45,12.6,.4,10.4,0x59666c)
  for(const a of [-1,1])box(0,h+.135,-.45+2.25*a,8.4,.22,3.3,carbon)
  box(0,.15,3.25,10.6,.57,9.6,graphite,.25)
  box(0,-.16,3.2,8.8,.16,7.9,0x101215)
  box(0,.08,-14.8,12.6,.41,23.1,0x59666c)
  for(let j=0;j<4;j++){
   const at=-22.9+5.4*j
   box(1.6,-.14,at,6.6,.21,3.6,carbon)
   box(-3.7,-.14,at,2.3,.21,3.2,ivory)
  }
  return
 }
 if(ct){
  // The two banks of CT inputs are different from the three supplied CTs.
  box(0,m,z-.37,34.4,42,.18,0x1e2022,.09)
  for(const n of [-3,-1,1,3])screw(4.22*n,h-7.5,2.62)
  for(const a of [-1,1])for(const y of [6.9,h-14])screw(a*15.3,y,1.88)
  for(const n of [-1,0,1]){
   box(n*8,6,step+.22,5.1,3.2,.56,carbon,.26)
   for(let j=0;j<2;j++){
    const x=n*(j?6.8:8),v=j?-8:5
    box(x,.24,v,j?6.1:7,.54,7,graphite,.23)
    box(x,-.06,v,j?4.8:5.7,.16,5.47,0x090b0d)
   }
  }
  text('ZENDURE',-5.78,m+9,z-.17,17.4,4.35,'#ededeb')
  pin(8.7,m+9,z-.2,3.32,.4,ivory)
  for(const [j,t] of ['Power','IoT','ZenLink'].entries()){
   pin((j-1)*9.4,m-.48,z-.17,1.18,.34,0x71777a,'glass')
   text(t,(j-1)*9.4,m-5.1,z-.14,8.66,2.32,'#c7c9cd')
  }
  return
 }
 if(dual){
  // EFDualChannelCT. Each CT socket carries one group of three phases.
  // The 1.5 m antenna is separate. Only its coax connector is pictured.
  box(0,m-2,z-.38,17.6,34,.21,0x191b1d,.1)
  text('ECOFLOW',0,m+18.28,z-.16,14.3,2.61,'#d7dcde')
  for(const [j,t] of ['⏻','Wi-Fi','485'].entries()){
   const y=m+8.8-j*6
   lens(-4.1,y,1.15)
   text(t,1.27,y,z-.17,4.44,2.28,'#bfc5ca')
  }
  box(0,m-11.4,z-.15,6.3,4.44,.3,0x777d81,.14)
  text('Reset',0,m-11.4,z,4.8,1.74,'#222326')
  pin(-2,h-15,step+.45,2.46,1.1,0xb28e48,'alloy')
  for(const top of [true,false]){
   const y=top?h:0
   box(0,y,1,13.3,.14,11,0x090a0d)
   box(0,y,-13,13.2,.14,10.7,top?0xdc5d23:0x72828c)
   text(top?'CT1':'CT2',0,top?h-6:6,step+.19,7,3,'#c1c5ca')
  }
  return
 }
 // A17X7 carries its short antenna on the left. EF-EM-P3-120 has one
 // on the right, with RS485 and the modular CT socket on the upper end.
 const ax=anker?-10.8:8.1
 box(ax,h-17,step+3.1,6.44,5.91,7.44,0xb69553,.45,'alloy')
 stem(ax,h-8.27,step+4.27,3.74,14.76,carbon)
 stem(ax,h-1.08,step+4.27,3.39,2.12,carbon)
 for(const a of [-1,1]){
  const x=anker?4.85+3.66*a:-9.03+2.86*a
  screw(x,h-7.1,2.24)
  text(a<0?'A':'B',x,h-12.14,step+.4,3.32,2.71,'white')
 }
 if(anker){
  for(let n=-4;n<=4;n++)box(n*3.55,11,step+.27,1,16,1,0x41454b)
  box(-9.24,.04,-4,12.21,.17,9.3,0x090a0c)
  for(let j=0;j<4;j++)stem(.68+j*4.28,.08,-4,1.77,.25,0x080a0c)
  text('ANKER SOLIX',0,m+13,z-.22,25.9,4.1,'white')
  text('SMART METER',0,m-16,z-.22,19,2.73,'#c9ced6')
  for(let i=0;i<3;i++)lens(-9.11+i*4.8,m-9.17,1.1)
  button(8.54,m-9.17,2.98)
 }else{
  for(const n of [-3,-1,1,3])screw(n*3.79,6,2.57)
  for(const a of [-1,1])box(-9.03+2.86*a,h,-3,4.77,.11,5.53,0x0b0c0d)
  box(7,h,-3,14.1,.12,11.23,0x090b0d)
  for(let i=0;i<8;i++)box(7+(i-3.5)*1.12,h+.096,-.26,.55,.09,2,0xc39949)
  s.label('ECOFLOW',-.010,m*.001,(z-.23)*.001,.018,.0036,'white',0,-Math.PI/2,{fit:true})
  text('EF-EM-P3-120',-.9,m-18,z-.24,20.2,2.12,'#bac0c7')
  for(const [j,t] of ['⏻','Wi-Fi','485'].entries()){
   const y=m+11.5-6.46*j
   lens(8.31,y,1.11)
   text(t,12.54,y,z-.24,4.5,1.94,'#c7d0d5')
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
 box(0,45,-7.5,18,90,45,ivory,.75)
 for(const a of [-1,1])box(0,45+a*31.375,-32.32,18,27.25,5.36,ivory,.63)
 box(0,45,24.5,18,45,20.7,ivory,.85)
 box(0,45,34.87,15.86,41.9,.26,0xf0f0f1,.13)
 box(-1.1,98.84,-15,10.72,17.92,20,0x337d54,.46)
 for(let j=0;j<4;j++)stem(-1.1,107.82,-22.5+5*j,1.73,.76,0x929996,'alloy')
 box(-1.1,89.98,1.5,10.7,.26,10.46,0x13181c)
 for(const v of [-10.54,1.88])box(0,.045,v,10.91,.22,10.04,carbon)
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
 box(0,38.5,-1,140,77,33,carbon,6)
 box(0,38.5,14.76,135,72,4.52,graphite,2.2)
 for(const side of [-1,1])for(let n=-5;n<=5;n++)
  box(side*69,38.5+n*5,0,2,2,19,0x353639,.7)
 text('ZENDURE',0,42,17.1,53,10,'#e7ebee')
 text('SuperCharged',0,33,17.1,33,4,'#afb3b6')
 for(const [i,t] of ['IOT','REV','RUN'].entries()){
  pin(-55,49-i*11,17.21,2.2,.58,0x171f20,'glass')
  text(t,-45,49-i*11,17.14,8,3.7,'#ced4d8')
 }
 pin(47,41,17.21,6,.58,carbon)
 text('IOT / RESET',47,28,17.11,21,3.2,'#ced4d8')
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
  pin(0,r,z-.43,13.8,.41,0x799a8c,'glass')
  pin(0,r,z-.24,12.58,.48,0xeeeef0)
  text('HomeWizard',0,r-15,z-.34,16,2.22,'#697274')
 }
 usbC(s,0,0)
 const start=eco?49:r*2-1
 stem(0,(h-14+start)/2,0,2.2,h-14-start,colour)
 rj12(s,0,h,0)
}

// https://tibber.com/de/store/produkt/pulse-ir
// https://balkonkraftwerk-sued.de/wp-content/uploads/Zendure-D0-Bedienungsanleitung.pdf
// https://natec.com/wp-content/uploads/2025/10/NL_Smart-Meter-Reader-P1-User-Manuel_ENNL-V1.0-20250516.pdf
function longReader(s,key){
 const {pin,box,text,stem}=mould(s)
 if(key==='tibber'){
  box(0,50,0,36,100,26,0x2e2f34,12.9)
  // The removable optical reader is stowed against the back. Its
  // short visible loop stays within the 29 mm transport depth.
  pin(0,82,-13.7,15.1,1.6,0x46484a)
  pin(0,82,-14.13,13.69,.61,graphite)
  for(const sign of [-1,1])pin(sign*3.96,82,-14.13,2.56,.74,0x090c10,'glass')
  s.lead([[0,.0677,-.01347],[-.0034,.061,-.01347],[-.004,.054,-.01347],
   [.001,.050,-.01347],[.003,.044,-.0127]],.00066)
  pin(0,82,13.21,14.8,.72,0x0f1012)
  pin(0,82,13.83,13.2,1.34,0x35373b)
  pin(0,68.1,13.74,.64,.41,ivory,'glass')
  text('tibber',0,82,14.52,18.3,5,'#181a1e')
  return
 }
 const optical=key==='d0',h=98.47,x=optical?33:28
 // Track the surveyed shell independently of the folded tether. The
 // complete assembly is still used for carton placement and picking.
 box(0,h/2,-.73,37,h,24.54,ivory,7,'reader-shell')
 box(0,h/2,10,35.3,96.9,6,0x222326,2.9,'reader-shell')
 pin(0,28,12.99,.91,.24,0x616d70,'glass')
 text('ZENDURE',0,18,13.07,21.6,4.5,'#c6c8cb')
 text(optical?'D0':'P1',0,24,13.07,6.8,2.7,'#a8b0b4')
 usbC(s,-7.2,0)
 box(0,.35,0,5.4,3.54,5.4,carbon,.8)
 // Shortened service loop for display. It exits the base and curls back
 // beside the case rather than placing an optical sensor on the fascia.
 s.lead([[0,.001,0],[0,-.004,0],[.004,-.007,0],[x*.001-.009,-.007,0],
  [x*.001-.002,-.004,0],[x*.001,.003,0],[x*.001,.01,0]],.00149)
 stem(x,32,0,1.49,45,carbon)
 if(optical){
  pin(x,65,0,13.2,9.8,0xd3d5d4)
  pin(x,65,5,11.8,.72,0x949c9e)
  pin(x,65,5.37,9.8,.24,ivory)
  for(const a of [-1,1])pin(x+a*3.65,65,5.53,2.33,.36,0x0f1418,'glass')
 }else rj12(s,x,69,0)
}

// https://dura-solar.de/media/2d/26/c8/1751286562/411015_EcoTracker-Datenblatt.pdf
function originalTracker(s){
 const {box,pin,text}=mould(s)
 box(0,27.5,-1.23,37,55,19.54,0x22589b,3.5)
 pin(0,33,8.94,15.2,1.5,0x31343a)
 pin(0,33,9.79,13.8,.69,graphite)
 for(const sign of [-1,1])pin(sign*3.5,33,10.43,2.46,1.14,0x0d1013,'glass')
 text('everHome',0,12,8.58,23,3.8,'#e1ebef')
 text('EcoTracker',0,7,8.58,23,3.8,'#e1ebef')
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

export function inspectionMeter(label){
 const family=meterFamily(label)
 if(!casts.has(label)){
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
  else if(['tibber','d0','p1'].includes(key))longReader(s,key)
  else if(key==='tracker')originalTracker(s)
  else generic(s,family,label)
  const body=s.finish({id:family})
  body.name=label
  casts.set(label,body)
 }
 return casts.get(label).clone()
}
