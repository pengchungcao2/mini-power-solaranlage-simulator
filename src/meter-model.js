import {workshop} from './lab-hardware-geometry.js'
import {meterFamily,meterIdOf} from './smart-meter.js'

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

// The three Pro sets differ primarily in the included CTs. Same 19 mm
// instrument housing. The legacy 3EM is shorter and has a single lens.
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em-400
// https://kb.shelly.cloud/knowledge-base/shelly-pro-3em-3ct63
// https://kb.shelly.cloud/knowledge-base/shelly-3em
function shelly(s,key){
 const {box,pin,text}=mould(s)
 const pro=key!=='shelly'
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
 // This is the co-branded Pro 3EM. Preserve the same physical shell.
 text(key==='efpro'?'EcoFlow × Shelly':'Shelly',0,m+15.2,z-.29,w*.82,4.2,'#303a3e')
 text(({shelly:'3EM',pro:'Pro 3EM',efpro:'Pro 3EM',pro400:'Pro 3EM-400',pro63:'Pro 3EM-3CT63'})[key],0,m+10.7,z-.29,w*.8,2.85,'#2a5369')
 const lamps=pro?['Power','Wi-Fi','LAN','Count']:['Status']
 for(const [j,label] of lamps.entries()){
  const y=m+4.9-j*4.4
  pin(5,y,z-.31,1.35,.2,graphite)
  pin(5,y,z-.18,.92,.16,0x565e60,'glass')
  text(label,-2.1,y,z-.29,7.8,2.27,'#415157')
 }
 pin(0,m-15.1,z-.3,2.94,.27,0x808689)
 pin(0,m-15.1,z-.15,2.45,.3,0xe2e5e6)
 box(0,h-5,ledge+.25,w-1.15,9,.85,0x6da979,.4)
 for(let i=0;i<4;i++){
  const x=(i-1.5)*(w-2)/4
  pin(x,h-5,ledge+.8,1.61,.38,graphite)
  pin(x,h-5,ledge+1,1.23,.3,0x9ea5a8,'alloy')
  box(x,h-5,ledge+1.23,1.89,.36,.19,carbon)
 }
 if(pro){
  box(0,10,ledge+.42,15.2,12.5,1.2,0xa7aaaa,.48)
  box(0,10,ledge+1.08,13.4,10.6,.33,carbon)
  box(0,5,ledge+1.12,6,3,.39,carbon)
  for(let i=0;i<8;i++)box((i-3.5)*1.12,13,ledge+1.3,.55,2,.19,0xc39949)
 }else{
  for(const a of [-1,1])box(a*4.45,7,ledge+.55,7.8,7.8,1.14,0xaebabc,.45)
 }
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
  box(0,y,9.79,21,19,2.06,0x3e4144,1)
  box(0,y,10.83,14,12,.14,0x080a0b)
  box(0,y-6.75,10.83,7,1.5,.14,0x080a0b)
  for(let i=0;i<6;i++)box((i-2.5)*1.24,y+3.4,10.92,.67,2,.16,0xab844b)
 }
 text(ir?'EcoTracker IR':'EcoTracker P1',0,ir?1.88:7,ir?9.94:10.45,ir?15:23,ir?1.8:2.6,'#a5aaaa')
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
 const {m,z,step,box,text,screw}=rail(s,h,72,66)
 for(const side of [-1,1]){
  const y=m+side*(m-11)
  if(yds&&side<0)box(0,y,step+.12,57,14,.49,0x457b59,.2)
  if(linyang)for(let i=-11;i<=11;i++)box(i*2.9,y,step+.03,1.1,14,.43,0xc2c8c7)
  else for(const n of [-3,-1,1,3])screw(7.7*n,y,3)
 }
 const accent=yds?0x237eb6:linyang?0x389569:0x4c9f79
 if(!yds){
  box(0,m,z-.35,68,41.4,.2,accent)
  box(0,m,z-.22,65.8,39.2,.15,0xf6f7f4)
 }else box(0,m+18.19,z-.36,68,4.8,.22,accent)
 text(label,-19,m+17.13,z-.10,21,2.85,yds?'white':'#263635')
 text('Smart Power Sensor',14,m+17.13,z-.10,27,2.51,yds?'white':'#2e3b39')
 box(0,m+3,z-.13,yds?48:53,16.6,.23,0x243127)
 box(0,m+3,z-.065,yds?46:51,14.55,.13,0x536152,0,'glass')
 for(const [i,t] of ['SET','ESC','➜'].entries()){
  const x=(i-1)*13
  box(x,m-11,z-.097,10.1,6.7,.114,accent)
  text(t,x,m-11,z,6,2.9,'white')
 }
}

// https://static.toom.de/produkte/bilder/10520126/produktdatenblatt_10520126_01.pdf p.14
// A17X7 95/70/35 revision. Earlier sheets quote 90 mm instead of 95.
// https://www.hoymiles.com/uploadfile/1/202606/cc301784a8.pdf
// https://www.offgridtec.com/media/product_attachements/Zendure_Stromz%C3%A4hler-3CT_Bedienungsanleitung.pdf
// https://eu.ecoflow.com/products/smart-meter (use the stated H×W×D order)
function currentMeter(s,key){
 const hm=key==='hmeter',ct=key==='ct',anker=key==='anker'
 const [h,w,d]=hm?[94.5,19,68.5]:ct?[91,36.5,64]:anker?[95,35,70]:[90,66,36]
 const {m,z,step,box,pin,text,screw,lens,button}=rail(s,h,w,d,!hm)
 if(hm){
  box(0,m+16,z-.35,16.3,6,.22,0x297aae)
  text('Hoymiles',0,m+16,z-.19,14.3,3.8,'white')
  text('Three-phase Smart Meter',0,m+10.56,z-.26,16.6,2.1,'#243445')
  for(const [j,l] of ['⏻','485','Wi-Fi'].entries()){
   const y=m+5.1-5.3*j
   box(-3.1,y,z-.19,5.3,1.9,.38,0x25383e,.18,'glass')
   text(l,3.7,y,z-.24,5.7,2.7,'#37424a')
  }
  button(0,m-14,3.42)
  pin(0,h-11,step+1.3,3.2,2.85,0xb99351,'alloy')
  box(0,7,step+1.1,14.5,11,3,graphite,.78)
  text('CT',0,7,step+2.7,6,3,'white')
  return
 }
 if(ct){
  for(const n of [-3,-1,1,3])screw(4.22*n,h-10)
  for(const n of [-1,0,1])box(n*11,9,step+.89,8,7.4,1.96,carbon,.83)
  text('ZENDURE',-5,m+9,z-.29,17.4,4.35,'#ededeb')
  button(10,m+8,4.28)
  for(const [j,t] of ['ϟ','IoT','ZenLink'].entries()){
   lens((j-1)*10.1,m-3)
   text(t,(j-1)*10.1,m-9,z-.3,9,2.7,'#c7c9cd')
  }
  return
 }
 if(anker){
  for(const a of [-1,1]){
   screw(6*a,h-10,3.5)
   text(a<0?'A':'B',6*a,h-16,step+.4,4,3.4,'white')
  }
  for(let n=-4;n<=4;n++)box(n*3.55,11,step+.27,1,16,1,0x41454b)
  pin(-13,h-8,step+1,2.96,2.9,0xc49951,'alloy')
  text('ANKER SOLIX',0,m+14,z-.22,27,4.62,'white')
  text('SMART METER',0,m-16,z-.22,19,2.73,'#c9ced6')
 }else{
  for(const n of [-3,-1,1,3])screw(n*7.9,h-10)
  box(0,9,step+.3,25,11,1.45,carbon,.6)
  text('ECOFLOW',0,m+13,z-.23,34,6.1,'white')
  text('EF-EM-P3-120',0,m-15,z-.25,27,3.48,'#cccfd3')
 }
 for(const [j,t] of ['⏻','Wi-Fi','485'].entries()){
  const y=m+6.6-6.46*j
  lens(-w*.296,y)
  text(t,-w*.133,y,z-.24,w*.17,2.92,'#c7d0d5')
 }
 button(w*.222,m,anker?4.4:5.7)
}

// https://venturama-solar.de/wp-content/uploads/2024/04/Zendure-Smart-Monitor-CT-product-introduction-202403.pdf p.9
// Bare monitor only. The antenna and CTs are separate accessories.
function satellite(s){
 const {pin,box,text}=mould(s)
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
}

// HomeWizard product information, EcoFlow P1 manual. The RJ12 stub is
// included in the envelope. Detached accessories are not pictured.
// https://provaria.nl/assets/files/productsheets/hwe-p1.pdf
// https://www.ecoflow.nl/data/upload/files/ecoflow-p1-meter-user-manual.pdf
function roundP1(s,key){
 const {pin,box,text}=mould(s)
 const eco=key==='efp1',r=eco?21.7:23,h=eco?92:88,d=eco?20:15,z=d/2
 if(eco)box(0,30,0,42,46,16,ivory,7)
 pin(0,r,-.42,r,d-.84,ivory)
 pin(0,r,z-.86,r-1.6,.59,0xeeeef1)
 if(eco){
  pin(0,r,z-.54,8.15,.67,0xd1d2d7)
  pin(0,r,z-.14,2.2,.28,0x354752,'glass')
 }else{
  pin(0,r,z-.44,17.6,.53,0x789d8a,'glass')
  pin(0,r,z-.325,16.3,.53,0xeeeef0)
 }
 text(eco?'ECOFLOW':'HomeWizard',0,r-10.3,z,21,3,'#626974')
 const start=eco?51:r*2-1
 box(0,(h-15+start)/2,0,5,h-15-start,5,ivory,2.35)
 box(0,h-8,0,9.7,16,7.2,0xb6bcb9,.75)
 for(let i=0;i<6;i++)box((i-2.5)*1.25,h-4,3.68,.7,6,.22,0xd0a250)
}

// https://tibber.com/de/store/produkt/pulse-ir
// https://balkonkraftwerk-sued.de/wp-content/uploads/Zendure-D0-Bedienungsanleitung.pdf
// https://natec.com/wp-content/uploads/2025/10/NL_Smart-Meter-Reader-P1-User-Manuel_ENNL-V1.0-20250516.pdf
function longReader(s,key){
 const {pin,box,text}=mould(s)
 const pulse=key==='tibber',optical=key!=='p1'
 const [w,h,d]=pulse?[36,100,29]:[37,98.47,26],z=d/2
 box(0,h/2,optical?.5:-.5,w,h,d-(optical?3:1.75),0x202327,pulse?11:6)
 if(optical){
  pin(0,h-19,-z+1.15,15.1,2.3,0x46484a,'alloy')
  for(const sign of [-1,1])pin(sign*3.96,h-19,-z+.37,2.56,.74,0x090c10,'glass')
 }else{
  box(0,h-10,-z+1.84,12.7,15.7,3.68,0x121518,.85)
  for(let j=0;j<6;j++)box((j-2.5)*1.28,h-7,-z+.1,.78,5,.2,0xcca150)
 }
 if(!pulse)box(0,4,.3,9.7,7,3.23,0x53585c,1.4)
 pin(0,17,z-.92,pulse?4.3:2.43,pulse?1.52:1.84,pulse?0x3e7d89:0x5c6969,'glass')
 if(pulse)pin(0,17,z-.39,3.2,.78,carbon)
 text(pulse?'tibber':'ZENDURE',0,h*.602,z-.85,23,5,'#c6c8cb')
 if(!pulse)text(optical?'D0':'P1',0,h*.488,z-.85,12,5,'#a8b0b4')
}

// Unverified housings keep neutral shapes. Two readable lines identify
// the selected product without inventing distinguishing physical controls.
function originalTracker(s){
 const {box,pin,text}=mould(s)
 pin(0,35,0,29,25,ivory)
 pin(0,35,12.7,23,1.8,graphite)
 pin(0,43,13.8,3,1,0x44615c,'glass')
 box(0,6,0,5,12,5,carbon,1)
 text('everHome',0,34,14.4,26,4.2,'#ced4d8')
 text('EcoTracker',0,27,14.4,31,5.7,'white')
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
  else if(['pro','pro400','pro63','shelly','efpro'].includes(key))shelly(s,key)
  else if(key==='ir'||key==='ep1')ecoTracker(s,key)
  else if(['dhsu','dtsu71','yds'].includes(key))powerSensor(s,key,label)
  else if(['hmeter','ct','anker','ef'].includes(key))currentMeter(s,key)
  else if(key==='satellite')satellite(s)
  else if(key==='efp1'||key==='wizard')roundP1(s,key)
  else if(['tibber','d0','p1'].includes(key))longReader(s,key)
  // Exact enclosure unknown for first-generation EcoTracker, HIT set,
  // EM-50 without a Pro suffix and EcoFlow Dual Channel Smart Meter.
  else if(key==='tracker')originalTracker(s)
  else generic(s,family,label)
  const body=s.finish({id:family})
  body.name=label
  casts.set(label,body)
 }
 return casts.get(label).clone()
}
