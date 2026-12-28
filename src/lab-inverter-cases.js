// Lab illustrations in metres. Layouts follow the manufacturers' underside
// views. Pitch, gland projection, grips and the length of plug-in modules are
// estimates. None of these sketches describe electrical compatibility.
import {twice,ink,boot,metal} from './lab-hardware-geometry.js'
const coal=0x32353a,white=0xe7e9ea,blue=0x3875a7

export function stringSocket(s,x,z,positive,bat=false,ring){
 s.pin(x,-.006,z,.011,.014,coal,'y','body',6)
 s.pin(x,-.015,z,bat?.010:.009,.027,boot,'y','body',8)
 s.pin(x,-.029,z,bat?.0074:.007,.012,ink,'y','body',8)
 s.pin(x,-.029,z,.008,.003,ring??(positive?0xa04436:metal),'y','body',8)
 s.pin(x,-.0348,z,positive?.0045:.0053,.0006,0x080a0c,'y','body',6)
}

export function wallBottom(s,i,w,h,d,count,drawFan){
 const {id,brand}=i
 const bottom=0xbec4c9
 const pin=(x,z,r,length,colour=coal,off=0,n=12)=>
  s.pin(x,-off-length/2,z,r,length,colour,'y','body',n)
 const cover=(x,z,width,depth,thick,c=bottom)=>
  s.box(x,-thick/2+.001,z,width,thick+.002,depth,c)
 const fan=(x,z,r)=>{
  s.box(x,.01,z,2*r+.007,.021,2*r+.007,0x626a70,.003)
  drawFan(s,x,z,r)
 }
 const tip=(j,x,y,z)=>{
  s.anchor('pv'+j,x,y,z)
  s.anchor('pv',x,y,z)
 }
 const pair=(x,z,bat=false,ring)=>{
  for(const p of twice)stringSocket(s,x,z+p*.018,p>0,bat,ring)
  if(bat)s.anchor('bat',x,-.035,z+.018)
 }
 const field=(start,pitch,z,gap=0,group=2)=>{
  for(let j=0;j<count;j++){
   const x=start+j*pitch+Math.floor(j/group)*gap
   pair(x,z)
   tip(j,x,-.035,z+.018)
  }
 }
 const collar=(x,z,r,len,c=coal,role)=>{
  pin(x,z,r,.01,c,0,8)
  pin(x,z,.88*r,len-.01,ink,.01)
  pin(x,z,.96*r,.009,c,len-.013,8)
  pin(x,z,.63*r,.0007,0x080a0c,len-.0007,8)
  if(role)s.anchor(role,x,-len,z)
 }
 const comm=(x,z,light=false,len=.058)=>{
  cover(x,z,.044,.035,.01,ink)
  s.box(x,-(len+.004)/2,z,.031,len-.004,.023,light?white:boot,.005)
  s.box(x,-.035,z+.0117,light?.006:.003,.013,.001,light?0xcd7632:metal)
 }
 const breaker=(x,z)=>{
  pin(x,z,.023,.009,ink)
  s.box(x,-.015,z,.009,.017,.041,boot,.003)
 }
 const switchLeft=(y,z)=>{
  const x=-w/2
  s.pin(x+.004,y,z,.022,.021,ink,'x','body',16)
  s.box(x-.006,y,z,.012,.042,.011,boot,.003)
 }
 const handles=(y,z,span,out=.019)=>{
  for(const n of twice){
   for(const p of twice)s.box(n*(w/2+out/2-.006),y+p*span*.5,z,out+.012,.013,.021,coal)
   s.box(n*(w/2+out-.005),y,z,.010,span,.021,coal,.004)
  }
 }
 // The bottom tray bridges the clearance between the rounded front housing
 // and the rear casting. Its outer plane accepts both sockets and glands.
 s.box(0,.004,.008,w-.045,.010,d-.039,bottom,.004)

 if(brand==='Fronius'){
  if(id.startsWith('gen24')){
   // Symo GEN24 SC manuals 4204260315 / 4204260388, connection area.
   // Shared ten-way seal: six PV bores, four remaining covers.
   const ax=w*.364
   cover(-w*.314,.013,.118,.053,.008,0xb0b8bd)
   cover(-w*.314,.013,.112,.048,.009,coal)
   for(let j=0;j<5;j++)for(const p of twice){
    const x=-w*.314+(j-2)*.021,z=.013+p*.011
    pin(x,z,j<count?.009:.0085,.004,metal,.009)
    pin(x,z,.006,.001,j<count?boot:bottom,.013)
    if(j<count&&p>0)tip(j,x,-.014,z)
   }
   for(const x of [-.043,.162,.237])pin(w*x,.013,.014,.006,metal)
   collar(w*.049,.013,.019,.023,coal)
   collar(ax,.013,.022,.025,coal,'ac')
  }else{
   // Verto and Verto Plus manuals 4204260531 / 4204260552, items 5–11.
   field(-w*.353,.026,.008)
   if(id.endsWith('plus'))pair(-.034,.008,true,blue)
   collar(.019,.008,.017,.024)
   pin(.074,.008,.018,.006,metal)
   collar(w*.287,.008,.025,.037,coal,'ac')
   for(const n of twice)pin(n*w*.398,.008,.016,.034,boot)
  }
  return
 }
 if(brand==='SMA'){
  // STPHxx-60: PV A–C, battery, CAN, multi-I/O, network, SPS and AC grid.
  switchLeft(h*.291,.034)
  field(-.162,.032,.016)
  pair(-.060,.016,true,blue)
  for(const x of [-.025,.088])collar(x,.034,.014,.017)
  pin(-.025,-.002,.010,.007,metal,0,6)
  pin(.033,.016,.025,.017,coal)
  for(const n of twice)for(const p of twice)pin(.033+n*.006,.016+p*.006,.005,.002,boot,.017)
  pin(.088,-.010,.0035,.006,coal)
  collar(.145,.053,.018,.021)
  cover(.145,-.009,.055,.057,.021,coal)
  cover(.145,-.009,.047,.044,.023,boot)
  s.anchor('ac',.145,-.023,-.009)
  return
 }
 if(brand==='RCT Power'){
  // Power Storage DC 8.0 / 10.0 manual §5.4.2.
  pair(-.218,.015,true)
  cover(-.149,.015,.063,.050,.008,coal)
  for(const n of twice)pin(-.149+n*.014,.015,.010,.002,ink,.008)
  breaker(-.067,.015)
  field(.002,.047,.015)
  collar(.094,.015,.014,.019)
  collar(.147,.015,.025,.044,metal)
  collar(.214,.015,.025,.044,metal,'ac')
  return
 }
 if(brand==='Sungrow'){
  // SH10T-V11, §6.2. The fan pictured on the SH25T is absent here.
  breaker(-.224,.03)
  field(-.171,.031,.028)
  pair(-.032,.028,true)
  comm(.038,.041)
  cover(.038,-.007,.043,.039,.025,ink)
  collar(.105,.025,.024,.044,ink)
  for(const n of twice)collar(.199+n*.021,.025,.020,.053,ink,n===1?'ac':'backup')
  cover(.199,.025,.091,.052,.016,coal)
  return
 }
 if(brand==='Solinteg'){
  if(id.startsWith('mht50')){
   // MHT-25~50K series fig. 3-3. Four inputs per switch in two banks
   // with horizontal polarity pairs. The -100 variant has all eight.
   handles(h*.51,-.072,.22)
   breaker(-.329,.061)
   breaker(-.096,.061)
   for(let j=0;j<count;j++){
    const x=j<4?-.254:-.175,z=.086-j%4*.032
    for(const n of twice)stringSocket(s,x+n*.018,z,n>0)
    tip(j,x+.018,-.035,z)
   }
   for(const n of twice)stringSocket(s,-.012+n*.027,.019,n>0,true,blue)
   s.anchor('bat',.015,-.035,.019)
   collar(.085,.085,.014,.025)
   cover(.085,.018,.052,.034,.015,ink)
   cover(.151,.018,.035,.034,.019,coal)
   for(const side of twice){
    const x=side*(w*.5-.026)
    s.box(x,-.027,-.051,.022,.065,.114,coal,.005)
    s.box(x,-.052,-.051,.034,.012,.122,boot,.003)
   }
   for(const [x,z,role] of [[.184,.084,'ac'],[.302,.084,'backup'],[.244,.010,'gen']]){
    cover(x,z,.091,.045,.027,ink)
    cover(x,z,.081,.039,.044,0x42484b)
    s.box(x,-.047,z,.073,.010,.037,blue,.002)
    s.box(x,-.031,z+.021,.072,.008,.005,0xb46937)
    for(const n of [-1,0,1])pin(x+n*.022,z,.007,.002,boot,.052,8)
    s.anchor(role,x,-.054,z)
   }
  }else{
   // MHT 4–20K user manual, fig. 3-3. Grid above backup on the right.
   breaker(-.183,.025)
   field(-.141,.026,.023,.005)
   pair(-.021,.023,true,blue)
   collar(.036,.024,.016,.025)
   cover(.101,.024,.052,.035,.018,coal)
   for(const n of twice)pin(.101+n*.011,.024,.007,.002,ink,.018)
   collar(.175,.049,.022,.035,ink,'ac')
   collar(.175,-.003,.022,.035,0xad4935,'backup')
   for(const n of twice){
    s.box(n*(w*.5-.024),h*.5,-d*.47,.029,h*.69,.046,coal,.005)
    s.box(n*(w*.5-.011),h*.5,-d*.505,.019,h*.36,.040,boot,.004)
   }
  }
  return
 }
 if(brand==='SolaX'){
  if(id.startsWith('x3ult')){
   // X3-Ultra installation manual pp. 58, 59 and 75.
   field(-.261,.028,.043,.005)
   for(const x of [-.041,.035]){
    cover(x,.042,.063,.071,.016,coal)
    for(const n of twice)collar(x+n*.014,.042,.012,.034)
   }
   for(const x of [.101,.138])pair(x,.042,true)
   for(const n of twice){
    cover(.247,.043+n*.026,.091,.044,.024,ink)
    collar(.247,.043+n*.026,.021,.036,coal,n===1?'ac':'backup')
   }
   for(const x of [-.124,0,.124])fan(x,-.057,.042)
  }else if(id.endsWith('p')){
   // X3-HYB G4 PRO fig. 8-1. PV1–3, two BAT/V2X, two COM blocks, GRID & EPS.
   handles(.255,-.051,.105)
   switchLeft(.105,.026)
   field(-.195,.029,.023)
   pair(-.105,.023,true)
   pair(-.075,.023,true)
   cover(-.026,.026,.037,.045,.009,ink)
   for(const x of [.038,.104]){
    cover(x,.022,.054,.072,.013,coal)
    for(const n of twice)collar(x+n*.012,.025,.011,.032)
   }
   cover(.190,.021,.073,.072,.021,ink)
   collar(.190,.021,.033,.058,boot,'ac')
   pin(.190,.021,.031,.004,0xbb6f2f,.028)
   if(id==='x3hyb15p')fan(0,-.061,.033)
  }else{
   // G4 manual §2.5. Only the 12 and 15 kW versions have two fans.
   breaker(-.18,.03)
   field(-.134,.028,.026)
   pair(-.047,.026,true)
   cover(-.011,.023,.032,.049,.008,metal)
   for(const j of [0,1,2])collar(.024+j*.037,.046,.014,.017)
   for(const n of twice)collar(.062+n*.019,.004,.017,.024)
   cover(.177,.018,.079,.095,.019,coal)
   collar(.177,.018,.031,.056,ink,'ac')
   if(/^x3hyb(12|15)/.test(id))for(const n of twice)fan(n*.058,-.054,.036)
  }
  return
 }
 if(brand==='Deye'){
  // SUN-(3–12)K and (14–20)K-SG05LP3-EU-SM2 manuals §2.1.
  const large=/15|20/.test(id)
  handles(h*.543,-.055,large?.118:.177)
  switchLeft(h*.277,.027)
  s.pin(-w/2,h*.331,.027,.009,.014,coal,'x')
  if(large){
   for(const p of twice)collar(-.133+p*.034,.028-p*.023,.032,.039)
   field(-.015,.034,-.012)
   for(const j of [0,1,2])collar(-.057+j*.033,.057,.013,.024)
   collar(.085,.061,.023,.035,ink,'backup')
   collar(.158,.061,.023,.035)
   collar(.158,-.010,.023,.035,ink,'ac')
   for(const j of [-1,0,1])fan(j*.097,-.086,.034)
  }else{
   for(const p of twice)collar(-.116+p*.024,.035-p*.021,.022,.034)
   field(-.048,.029,.006)
   for(const j of [-1,0,1])collar(-.021+j*.031,.062,.013,.022)
   for(const j of [0,1,2])collar(.060+j*.046,.062,.021,.035,ink,[null,'backup','ac'][j])
   cover(.108,.001,.076,.036,.015,coal)
   for(const n of twice)fan(n*.090,-.069,.037)
  }
  return
 }
 if(brand==='FelicityESS'){
  if(id.startsWith('trex')){
   // T-REX 10KLP3G01 user guide figs. 2.2-1 and 2.2-2. The 693.1 mm
   // dimension excludes the light coloured plug-in module in the photo.
   handles(.344,-.018,.092)
   switchLeft(.121,.037)
   field(-.192,.037,.017)
   for(const n of twice)collar(-.095+n*.023,.031,.020,.0381)
   comm(0,.026,true)
   for(const k of [-1,0,1])collar(.065,.024+k*.037,.014,.023)
   for(const n of twice)collar(.145+n*.030,.019,.023,.032,coal,n===1?'ac':'backup')
   for(let k=0;k<4;k++){
    const x=(k-1.5)*.094
    s.box(x,.01,-.065,.089,.024,.083,metal)
    for(let n=-4;n<=4;n++)s.box(x+n*.009,-.003,-.065,.004,.004,.072-.002*n*n,coal)
   }
  }else{
   // IVGM15/20KLP3G1 guide figs. 2.3-1 and 2.3-2. The 750 mm body
   // reaches 872.5 mm over Wi-Fi and 299.7 mm deep with its rear mount.
   handles(.439,.019,.095,.009)
   switchLeft(.331,.036)
   s.pin(-w/2,.397,.036,.009,.014,coal,'x')
   s.box(0,.492,-.148,.392,.136,.0428,metal,.004)
   for(const n of twice)s.box(n*.151,.492,-.166,.021,.144,.006,coal)
   collar(-.155,.044,.032,.037)
   collar(-.083,.015,.032,.037)
   field(-.029,.037,-.010)
   for(const x of [-.066,-.029,.008])collar(x,.078,.014,.023)
   collar(-.029,.044,.013,.022)
   comm(.027,.043,true,.1225)
   for(const x of [.096,.162])collar(x,.071,.029,.043,ink,x===.096?'ac':'gen')
   collar(.162,.002,.029,.043,ink,'backup')
   for(const n of [-1,0,1])fan(n*.106,-.087,.039)
  }
  return
 }
 // No family-specific diagram for other catalogue additions.
 field(-.32*w,.46*w/count,.018)
 collar(w*.301,.018,.021,.058,ink,'ac')
}
