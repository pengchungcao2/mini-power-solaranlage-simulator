// Lab illustrations in metres, +Z faces the viewer. Housing dimensions follow
// the manufacturer drawings. Hardware clearances, fastener positions and
// shortened lead runs are illustrative, never installation templates.
import {Shape,Path} from 'three'
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'

export const storageCases={
 hp2000ultra:[.445,.270,.270],avocadoorbitm:[.420,.255,.285],
 conowcbe2000pro:[.580,.350,.275],conowlyra2500pro:[.260,.445,.250],
 indevolt3000pro:[.425,.260,.195],
 solakonone:[.420,.255,.285],maxxicharge5v2:[.362,.493,.404],solmate3:[.450,.582,.200],
 hallhyper2000:[.350,.078,.202],pvhub1200:[.363,.246,.064],pvhub2000:[.363,.246,.064]
}
const satin=0xd6d9db,graphite=0x32383d,iron=0x4c535a
const print=(s,text,x,y,z,w,h,color)=>s.label(text,x,y,z,w,h,color,0,0,{fit:true})

function indicator(s,x,y,z,r){
 s.pin(x,y,z,r,.0012,iron,'z','body',16)
 s.pin(x,y,z+.0008,r*.62,.0007,0xffffff,'z','led',16)
}
function screw(s,x,y,z,sign=1){
 s.pin(x,y,z,.0037,.001,graphite,'z','body',10)
 s.pin(x,y,z+sign*.0006,.0029,.0006,metal,'z','alloy',10)
 s.pin(x,y,z+sign*.001,.0015,.0003,ink,'z','body',6)
}
function pvAnchor(s,index,x,y,z){
 s.anchor('pv'+index,x,y,z)
 if(!index)s.anchor('pv',x,y,z)
}
function cover(s,x,y,z,dir){
 s.box(x,y,z,.009,.057,.055,graphite,.004)
 s.pin(x+dir*.005,y,z,.024,.004,boot,'x','body',20)
 s.box(x+dir*.008,y+.023,z,.009,.008,.042,iron,.002)
 s.box(x+dir*.007,y-.020,z,.008,.011,.021,boot,.003)
}
function socket(s,x,y,z,dir){
 s.pin(x+dir*.002,y,z,.019,.005,iron,'x','body',6)
 s.pin(x+dir*.009,y,z,.014,.013,ink,'x','body',16)
 s.pin(x+dir*.016,y,z,.011,.001,0x0b0f11,'x','body',16)
 for(const i of [-1,0,1])s.pin(x+dir*.017,y+(i?-.003:.005),z+i*.005,.0015,.002,rim,'x','alloy',8)
 s.anchor('ac',x+dir*.018,y,z)
}
function pvSide(s,x,y,z,index){
 const dir=Math.sign(x)
 for(const sign of twice){
  const u=y+sign*.013
  if(dir<0)s.pvJack(x-.013,u,z,sign,true)
  else{
   s.pin(x+.003,u,z,.011,.006,graphite,'x','body',6)
   s.pin(x+.007,u,z,.009,.004,sign>0?0xb54834:metal,'x')
   s.pin(x+.011,u,z,.008,.005,boot,'x')
   s.pin(x+.0137,u,z,.005,.0005,0x080a0b,'x')
  }
 }
 pvAnchor(s,index,x+dir*.014,y,z)
}

// Jackery HomePower 2000 Ultra, EU user guide §§2.1 / 10.1.
// https://de.jackery.com/pages/support-homepower-2000-ultra
function jackery(s,w,h,d){
 const x=w/2,z=d/2
 s.box(0,.009,0,w-.017,.018,d-.013,iron,.006)
 s.box(0,.106,0,w,.198,d,0xe1e4e6,.015)
 s.box(0,.208,0,w-.013,.038,d-.009,0x686f74,.010)
 s.box(0,.232,0,w-.004,.047,d-.001,0xe9ebeb,.012)
 s.box(0,h-.006,0,w-.006,.012,d-.003,0xe0e3e3,.005)
 for(const dir of twice){
  // Insets under the two orange grip strips, with a folded return lip.
  s.box(dir*.185,h-.0007,0,.027,.002,.190,0xc0c6c8,.001)
  s.box(dir*.185,h+.0001,0,.022,.001,.182,0xe3e6e8)
  s.plate(dir*(x+.0004),.183,0,.139,.043,.012,iron,dir,'body')
  s.plate(dir*(x+.0008),.183,0,.130,.032,.011,boot,dir)
  s.box(dir*(x-.0004),.201,0,.006,.008,.131,0xec6a27,.002)
  s.plate(dir*(x+.0004),.085,0,.225,.120,.012,0xbec4c6,dir,'body')
  for(const a of twice)for(const y of [.034,.136])
   s.pin(dir*(x+.001),y,a*.101,.0025,.0015,iron,'x','body',8)
 }
 cover(s,x,.084,.057,1)
 socket(s,x,.086,-.041,1)
 for(const i of [0,1])pvSide(s,-x,.054+.060*i,-.068,i)
 s.pin(-x-.004,.086,-.019,.016,.009,boot,'x')
 s.pin(-x-.005,.086,.075,.020,.011,graphite,'x')
 for(let i=0;i<34;i++)s.box((i-16.5)*.011,.16,-z-.002,.004,.142,.006,0xb9bec1)
 print(s,'Jackery',0,.149,z+.0007,.118,.043,'#eb631d')
 s.plate(0,.091,z+.0007,.134,.024,.012,0x202327)
 s.button(-.053,.091,z+.0017,.007,0)
 for(let i=0;i<5;i++)s.plate((i-2)*.012,.091,z+.0015,.009,.0032,.0012,0xffffff,0,'led')
 indicator(s,.050,.091,z+.0016,.0032)
 print(s,'HomePower 2000 Ultra',0,.048,z+.0008,.114,.011,'#808487')
}

// Orbit-M, Priwatt installation guide pp. 5–7, 11–12.
// https://api.priwatt.de/media/b4/ab/2c/1756284970/AvocadoOrbit_Bedienungsanleitung_DE_V1.0.0_20250819%20de.pdf
function avocado(s,w,h,d){
 const x=w/2,z=d/2,alloy=0x9ca1a5
 s.box(0,.011,0,w-.023,.022,d-.016,graphite,.007)
 s.box(0,.069,.002,w,.115,d-.004,0xadafb2,.011)
 s.box(0,.129,.001,w-.010,.020,d-.012,ink,.004)
 s.box(0,.184,.006,w,.103,d-.013,alloy,.010)
 // Two banks of long, folded aluminium vanes with a solid spine.
 s.box(0,.232,0,w-.014,.012,d-.016,0x60666a,.004)
 for(let i=0;i<46;i++){
  const u=(i-22.5)*.0088
  for(const v of twice)s.box(u,h-.007,v*.062,.0036,.014,.117,0xb1b5b9,0,'alloy')
  s.box(u,.184,-z+.005,.0035,.091,.010,alloy)
 }
 s.box(0,h-.009,0,w-.018,.015,.007,metal)
 for(const dir of twice){
  s.plate(dir*(x+.0004),.083,0,.158,.057,.008,0x74797d,dir,'body')
  s.plate(dir*(x+.001),.084,0,.145,.045,.009,boot,dir)
  s.box(dir*(x+.001),.106,0,.006,.008,.140,iron,.002)
  s.plate(dir*(x+.0003),.181,0,.234,.076,.008,0x63696d,dir,'body')
 }
 for(let i=0;i<4;i++)pvSide(s,-x,.104+.058*(i%2),-.09+.046*Math.floor(i/2),i)
 cover(s,x,.181,.067,1)
 socket(s,x,.181,-.012,1)
 s.pin(x+.003,.181,-.080,.015,.007,graphite,'x')
 // The narrow dark status strip runs over the printed face.
 s.plate(0,.180,z+.0007,.318,.018,.009,ink)
 s.button(-.147,.18,z+.0015,.0067,0)
 for(let i=0;i<7;i++)s.plate((i-3)*.035,.18,z+.0013,.032,.003,.0015,0xffffff,0,'led')
 for(let i=0;i<3;i++)indicator(s,.126+i*.011,.18,z+.0016,.0028)
 s.pin(-.052,.084,z+.0006,.014,.001,0x89b348,'z','body',16)
 s.pin(-.052,.081,z+.0012,.006,.0007,0x505b32)
 print(s,'avocado',.018,.084,z+.001,.102,.030,'#434749')
}
function conowMark(s,y,z,name,k){
 print(s,'conow',0,y,z,.052*k,.017*k,'#23252a')
 s.box(0,y-.010*k,z,.053*k,.00055,.00015,metal)
 print(s,name,0,y-.015*k,z,.035*k,.0056*k,'#30353a')
}

// Single CBE head, without the lower expansion units in the stack photos.
// https://www.conow.com/products/cbe-2000-pro-solar-storage
function cbe(s,w,h,d){
 const x=w/2,z=d/2,gray=0x6a6d77,spine=-z+.025
 s.box(0,h/2,.022,w,h,d-.044,gray,.007)
 s.box(0,h-.049,.021,w+.0007,.097,d-.043,0x44484e,.006)
 s.plate(0,h-.049,z+.0005,w-.002,.096,.005,0x0b0c0e)
 s.plate(0,h-.105,z+.0008,w-.003,.010,.002,0xbec5ce,0,'body')
 s.plate(0,h-.104,z+.0011,w-.009,.003,.001,0xffffff,0,'led')
 // The live percentage uses the same SOC as the energy simulation.
 s.display(0,h-.049,z+.0014,.076,.034)
 for(let i=0;i<4;i++){
  const y=.004*(i+1)
  s.plate(-.056+i*.004,h-.057+y/2,z+.001,.0024,y,.0008,0xffffff,0,'led')
 }
 print(s,'SOC',.054,h-.044,z+.001,.018,.009,'#d7dcdf')
 s.plate(.054,h-.056,z+.0012,.017,.002,.001,0xffffff,0,'led')
 conowMark(s,.049,z+.0008,'CBE2000 Pro',1)
 for(const side of twice){
  s.plate(side*(x+.0007),h-.048,.021,.190,.075,.007,0x101217,side)
  for(let i=0;i<21;i++)s.box(side*x,.117,.020+(i-10)*.010,.0024,.21,.0027,0x565960)
 }
 s.box(0,.176,spine,w-.025,.322,.041,ink,.009)
 s.offset(0,.024,-z,()=>s.fins(w-.089,.303,.019,54,graphite))
 // Side connection strips flank the heat exchanger. Each DC pair gets
 // its own lead endpoint rather than sharing a single contact with PV1.
 for(let i=0;i<4;i++)pvSide(s,-x+.012,.268-i*.061,spine,i)
 socket(s,x-.012,.258,spine,1)
 s.pin(x-.008,.302,spine,.009,.009,metal,'x')
 s.pin(x-.003,.302,spine,.006,.003,0xffffff,'x','led')
 s.box(x-.006,.188,spine,.012,.070,.031,boot,.003)
 for(let i=0;i<2;i++)s.pin(x-.004,.073+i*.039,spine,.012,.017,graphite,'x')
}

// Positions in the tilted plane of the Lyra emergency outlets. Two
// nested rings and a recessed floor leave the sockets visibly hollow.
function lyraOutlets(s){
 const pos=(x,v,t)=>[x,.379+.8*v+.6*t,-.102+.6*v-.8*t]
 const surface=(x,v,w,h,t,c)=>s.facet(pos(x-w/2,v-h/2,t),pos(x-w/2,v+h/2,t),
  pos(x+w/2,v+h/2,t),pos(x+w/2,v-h/2,t),c)
 function ring(x,v,r,inner,t,b,c){
  const at=(a,u,d)=>pos(x+u*Math.cos(a),v+u*Math.sin(a),d)
  for(let i=0;i<20;i++){
   const a=i*Math.PI/10,e=(i+1)*Math.PI/10
   s.facet(at(a,r,t),at(a,inner,b),at(e,inner,b),at(e,r,t),c)
  }
 }
 surface(0,0,.226,.078,0,graphite)
 for(const x of [-.031,.031]){
  surface(x,0,.060,.060,.0005,0x17181c)
  ring(x,0,.026,.025,.0006,.008,ink)
  ring(x,0,.025,.022,.008,.008,iron)
  ring(x,0,.022,.021,.008,.001,0x080a0c)
  ring(x,0,.021,0,.001,.001,ink)
  for(const k of twice)ring(x+k*.0095,0,.0028,0,.0015,.0015,0x040505)
  for(const k of twice)surface(x,k*.019,.004,.004,.003,metal)
 }
 ring(.086,0,.012,.010,0,.009,ink)
 ring(.086,0,.010,0,.009,.009,boot)
 ring(-.084,0,.008,.005,0,.001,0x6cc9ed)
}

// CONOW Lyra 2500 Pro. The two rear side sockets each serve two PV
// inputs via a split harness. The backup outlets are separate from AC.
// https://www.conow.com/de/pages/balcony-solar-plants
function lyra(s,w,h,d){
 const x=w/2,z=d/2
 s.box(0,h/2,.030,w,h,d-.060,0x484c55,.013)
 s.box(0,.006,-.079,.232,.012,.073,graphite,.004)
 s.plate(0,.229,z+.0002,.249,.402,.008,0xe8ecf4,0,'body')
 // Fine rolled fluting on the light insert, without a separate mesh per rib.
 for(let n=-39;n<=39;n++){
  const u=n*.003
  s.facet([u,.031,z+.0003],[u+.0006,.031,z+.0003],[u+.0006,.426,z+.0003],[u,.426,z+.0003],
   [0xd8dce2,0xf1f2f6,0xf1f2f6,0xd8dce2])
 }
 conowMark(s,.057,z+.0008,'Lyra 2500 Pro',.80)
 s.plate(0,.026,z+.0009,.224,.005,.002,0x87ceff,0,'led')
 for(const k of twice){
  s.plate(k*(x+.0004),h-.044,.031,.159,.041,.005,ink,k)
  s.plate(k*(x+.0006),h-.041,.031,.154,.034,.004,0x0a0c0f,k)
  s.box(k*x,h-.062,.031,.0018,.003,.153,0x71757c)
 }
 s.box(0,.180,-.084,.238,.343,.045,0x191b1d,.006)
 s.offset(0,.019,-z,()=>s.fins(.208,.326,.022,30,0x2d3034))
 // The back slopes up to the protective silver hood.
 const point=(k,y,z)=>[k*.113,y,z]
 for(const k of twice){
  const a=point(k,.347,-.125),b=point(k,.410,-.078),c=point(k,.410,-.062),e=point(k,.34,-.062)
  if(k>0)s.facet(a,b,c,e,graphite)
  else s.facet(a,e,c,b,graphite)
 }
 s.box(0,.415,-.093,.241,.011,.061,0xbfc4c9,.004,'alloy')
 lyraOutlets(s)
 const strip=.119
 socket(s,strip,.274,-.086,1)
 s.pin(strip+.001,.313,-.087,.009,.003,metal,'x')
 s.pin(strip+.003,.313,-.087,.006,.002,0xffffff,'x','led')
 for(let k=0;k<2;k++){
  const y=.201-.070*k
  s.box(strip+.005,y,-.086,.014,.052,.034,boot,.003)
  for(let j=0;j<2;j++){
   const v=y+.011-j*.022
   for(const sign of twice)s.pin(strip+.0125,v,-.086+.007*sign,.005,.002,sign>0?0x94352a:iron,'x')
   pvAnchor(s,2*k+j,strip+.014,v,-.086)
  }
 }
 s.pin(strip+.001,.049,-.086,.014,.005,boot,'x')
}
// SolidFlex 3000 Hybrid Pro, manufacturer views 7–10. The cable pairs
// alternate in height along the rear half of the left-hand recess.
// https://www.indevolt.com/products/indevolt-solidflex-3000-hybrid-pro-solar-power-system-with-semi-solid-lifepo-batteries
function solidFlex(s,w,h,d){
 const x=w/2,z=d/2,blue=0x747e97,side=0x5b657a
 s.box(0,(h-.001)/2,.006,w-.044,h-.001,d-.025,side,.005)
 s.box(0,h/2,z-.009,w,h,.018,blue,.005)
 // Folded front sheet, the dark inset and its long light pipe.
 s.facet([-x+.003,.003,z+.0002],[x-.003,.003,z+.0002],[x-.003,h-.003,z+.0002],[-x+.003,h-.003,z+.0002],
  [0x818ca3,0x596378,0x788298,0x9ca5c0])
 s.plate(-x+.043,h/2,z+.0006,.066,h-.005,.003,0x080c12)
 s.plate(-x+.069,h/2,z+.001,.005,h-.047,.0025,0x2488ff,0,'led')
 print(s,'INDEVOLT',.133,h-.033,z+.001,.092,.017,'#f3f5ff')
 for(const sign of twice){
  // Open return beneath the upper lip, and ribs around the port tray.
  for(const [y,t] of [[.008,.016],[h-.009,.018],[h-.066,.009]])
   s.box(sign*(x-.013),y,.006,.026,t,d-.026,blue,.002)
  s.box(sign*(x-.009),.091,.033,.016,.149,.081,blue,.004)
  s.box(sign*(x-.016),.094,-.039,.014,.160,.062,side,.003)
  s.box(sign*(x-.015),.091,-.073,.012,.156,.009,side,.002)
  s.plate(sign*(x-.0216),h-.042,.005,.155,.037,.005,0x40495b,sign,'body')
  for(const yy of [.007,h-.028])for(const zz of [-.062,.062])
   s.pin(sign*(x-.019),yy,zz,.003,.004,boot,'x','body',8)
 }
 // The radio cover projects a little beyond the nominal case width.
 const outer=-x-.020
 s.box(-x-.009,.083,.037,.022,.145,.078,side,.005)
 s.plate(outer-.0003,.079,.037,.054,.072,.005,blue,-1,'body')
 for(const v of [.020,.083,.146])for(const u of [.005,.069])
  s.pin(outer-.0008,v,u,.003,.0017,graphite,'x','body',8)
 for(let i=0;i<3;i++){
  const r=.012+i*.008,pt=(a,b)=>[outer-.001,.069+b*Math.cos(a),.037+b*Math.sin(a)]
  for(let n=-5;n<5;n++){
   const a=n*.16,b=a+.16
   s.facet(pt(a,r),pt(b,r),pt(b,r+.002),pt(a,r+.002),side)
  }
 }
 s.pin(outer-.001,.069,.037,.003,.001,side,'x')
 s.box(-x+.010,.168,.034,.021,.027,.077,blue,.003)
 s.pin(-x-.002,.172,.037,.008,.004,rim,'x')
 s.pin(-x-.005,.172,.037,.005,.002,0xbaff7f,'x','led')
 for(let i=0;i<4;i++){
  const y=.148-i*.035
  for(const k of twice)s.pvJack(-x-.003,y+k*.0085,-.040+k*.012,k,true)
  pvAnchor(s,i,-x-.003,y,-.040)
 }
 socket(s,x-.020,.143,-.039,1)
 cover(s,x-.014,.071,-.039,1)
 s.pin(x-.008,.014,-.002,.005,.003,rim,'x','alloy',10)
 // Interrupted rear fins follow the stepped aluminium casting.
 for(let i=0;i<22;i++){
  const u=(i-10.5)*.0156
  const start=i<4?.094:i<8?.071:.014
  const end=i>=8&&i<15?.151:.236
  s.box(u,(start+end)/2,-z+.010,.0026,end-start,.020,side,0,'alloy')
  if(i>=8&&i<15)s.box(u,.209,-z+.010,.0026,.068,.020,side,0,'alloy')
 }
 s.box(0,.044,-z+.009,.064,.043,.013,blue,.002)
 for(const y of [.010,.239])for(const u of [-.178,-.059,.059,.178])screw(s,u,y,-z+.018,-1)
}
// Solakon ONE WF2000M, manual v.02/2026 pp. 8, 12. The two rear
// connection bays are set in from the folded finned sides.
// https://www.solakon.de/products/solakon-one
function solakon(s,w,h,d){
 const x=w/2,z=d/2,tone=0x383c42,back=-z+.032
 s.box(0,h/2,.028,w-.014,h,d-.058,tone,.008)
 s.box(0,h/2,z-.007,w,h,.014,0x44484d,.004)
 s.box(0,h/2,back,w-.028,h-.018,.062,graphite,.008)
 for(let i=0;i<30;i++){
  const u=(i-14.5)*.0069+.024
  for(const a of twice){
   s.box(a*(x-.004),h*.40,u,.008,h*.784,.0028,0x55595e)
   s.box(a*(x-.004),h-.022,u,.008,.043,.0028,0x55595e)
  }
 }
 for(let i=0;i<19;i++)s.box(0,h-.001,-.109+i*.010,.4,.002,.0032,iron)
 s.box(0,h-.002,.113,.411,.005,.033,0x282b30,.002,'glass')
 s.pin(-.165,h+.001,.112,.010,.002,rim,'y')
 s.pin(-.165,h+.002,.112,.008,.001,ink,'y')
 s.box(.121,h+.001,.113,.109,.002,.024,boot,.001,'glass')
 for(let i=0;i<5;i++)s.box(.104+i*.008,h+.0022,.113,.005,.0006,.010,0xffffff,0,'led')
 for(let i=0;i<4;i++){
  const y=h-.033-i*.034
  for(const a of twice)s.pvJack(-x+.003,y+a*.007,back+a*.014,a,true)
  pvAnchor(s,i,-x+.003,y,back)
 }
 for(const a of twice)for(const y of [.041,.076])s.pin(-x+.010,y,back+a*.014,.010,.010,metal,'x','body',8)
 s.pin(-x+.003,.078,back-.014,.006,.048,boot,'x')
 socket(s,x-.014,h-.064,back,1)
 cover(s,x-.010,.061,back,1)
 // The single lightning-shaped status window sits low on the otherwise plain front.
 const p=(u,v)=>[x-.021+u,.021+v,z+.0005]
 s.facet(p(-.005,-.001),p(.001,-.001),p(.003,.010),p(.003,.010),0xffffff,'led')
 s.facet(p(-.003,-.010),p(.005,.001),p(-.001,.001),p(-.001,.001),0xffffff,'led')
}

// M-5.0 and CCU V2 2300 W. The rear connectors are mirrored relative
// to the 1200 W lid. The three pairs are physical jacks, not three MPPTs.
// https://maxxisun.de/app/uploads/2026/02/BA_MaxxiCharge_V2.0_DE-1.pdf pp. 9, 12–14
function maxxi(s,w,h,d){
 const z=d/2,joint=h-.113,tone=0x495963,lid=.175
 s.box(0,joint/2,0,w,joint,d,tone,.021)
 s.box(0,joint+.003,0,.343,.009,.343,ink,.004)
 s.box(0,joint+.049,0,.350,.087,.350,0x52636c,.015)
 s.box(0,h-.020,0,.35,.017,.35,graphite,.007)
 for(let i=-13;i<=13;i++){
  const height=.007+.009*Math.cos(i*.115)
  s.box(i*.012,h-.016+height/2,0,.005,height,.333,ink)
 }
 s.plate(0,joint+.048,lid+.0004,.281,.066,.032,0x15191b)
 s.display(-.049,joint+.048,lid+.001,.064,.029)
 print(s,'Maxxisun',.065,joint+.046,lid+.001,.058,.013,'#e4f2e9')
 s.plate(.063,joint+.059,lid+.001,.031,.003,.001,0x79ffa6,0,'led')
 print(s,'Maxxisun',-.117,joint-.031,z+.0006,.057,.014,'#eef5f7')
 s.plate(-.026,joint-.031,z+.0006,.128,.008,.001,0x0d9063,0,'body')
 for(let i=0;i<10;i++){
  const u=.042+i*.010,v=joint-.031
  s.facet([u,v-.004,z+.0006],[u+.006,v-.004,z+.0006],[u+.014,v+.004,z+.0006],[u+.008,v+.004,z+.0006],0x0d9063)
 }
 s.plate(0,joint-.124,z+.0006,.121,.059,.006,0x181b1e)
 s.display(0,joint-.124,z+.001,.051,.024)
 s.button(0,joint-.189,z+.001,.013,0)
 s.grip(w,joint,d,joint-.065)
 for(let i=-12;i<=12;i++)s.box(.011*i,.264,-z-.004,.004,.161,.010,graphite)
 s.box(0,.122,-z-.005,.048,.095,.013,ink,.006)
 s.box(0,.138,-z-.013,.015,.023,.009,metal,.002)
 for(let i=0;i<3;i++){
  const y=.151-.052*i
  for(const a of twice)s.pvJack(a*.105,y,-z-.011,a,false)
  pvAnchor(s,i,0,y,-z-.011)
 }
 for(const a of twice){
  s.pin(a*.060,.047,-z-.006,.019,.016,boot)
  s.pin(a*.060,.047,-z-.014,.012,.002,iron)
  s.pin(-a*.128,joint+.040,-lid-.004,.015,.009,boot)
 }
 s.box(.128,joint+.040,-lid-.010,.053,.027,.014,ink,.004)
 s.anchor('ac',.128,joint+.040,-lid-.017)
 for(const k of [-1,0,1])s.pin(.128+k*.012,joint+.040,-lid-.018,.0025,.002,rim)
 s.pin(0,joint+.046,-lid-.008,.029,.019,boot)
 s.box(0,joint+.070,-lid-.018,.044,.008,.009,iron,.002)
 s.pin(.063,joint+.051,-lid-.006,.014,.014,metal,'z','body',6)
 s.pin(-.079,joint+.053,-lid-.009,.008,.031,boot)
 s.pin(-.079,joint+.095,-lid-.021,.0045,.084,ink,'y')
 s.lead([[-.06,.047,-z-.014],[-.064,.066,-z-.055],[-.11,.295,-z-.064],[-.128,joint+.04,-z-.029],[-.128,joint+.04,-lid]],.007)
}

function rearOutlet(s,x,y,z){
 s.box(x,y,z,.060,.060,.011,graphite,.005)
 for(const [r,t,c] of [[.026,.006,boot],[.022,.008,iron],[.018,.009,ink]])s.pin(x,y,z-t,r,.003,c,'z','body',22)
 for(const a of twice)s.pin(x+.0095*a,y,z-.011,.0027,.001,0x050608)
}
// EET SolMate 3, 2026 manual pp. 5–8. Both auxiliary sockets are
// on the rear. This AC store has no PV terminals on the enclosure.
// https://www.eet.energy/app/uploads/2026/03/SM3-User-Manual-DE-V1.pdf
function solmate(s,w,h,d){
 const x=w/2,z=d/2
 s.box(0,h/2,.006,w-.012,h-.004,d-.027,graphite,.028)
 s.box(0,h/2,z-.021,w,h,.042,0xe3e4e0,.019)
 s.plate(0,h/2,z+.0006,w-.022,h-.026,.023,0xdedfdc,0,'body')
 print(s,'EET',0,.055,z+.001,.059,.023,'#62686b')
 for(const a of twice)s.plate(a*(x-.0055),h*.30,-.015,.082,.240,.012,ink,a)
 s.pin(x-.004,h-.080,-.011,.016,.005,metal,'x')
 s.pin(x-.001,h-.080,-.011,.012,.003,boot,'x')
 for(let i=0;i<6;i++)s.pin(x-.004,h-.124-i*.016,-.011,.0037,.005,0xffffff,'x','led')
 s.box(x-.005,h-.234,-.007,.003,.010,.021,boot,.001)
 s.offset(0,.165,-z,()=>s.fins(.328,.351,.023,36,0x595e64))
 for(const a of twice)rearOutlet(s,a*.049,.101,-z+.014)
 s.pin(.126,.101,-z+.009,.012,.023,boot)
 s.pin(-.130,.101,-z+.009,.006,.011,metal,'z','alloy',6)
 s.anchor('ac',.126,.101,-z-.003)
}
// MS-A2 user manual p. 1. Two buttons, three status lamps and a
// battery gauge. Both AC connectors sit in the same recessed side tray.
// https://www.hoymiles.com/statics/5/hoymiles/picture/User-Manual_MS_A2_Global_EN_REV1.4.pdf
function msa2(s,w,h,d){
 const x=w/2,z=d/2,alloy=0xc6c9cd
 s.box(0,h/2,0,w,h,d,alloy,.013)
 // MS-A2, catalogue photo 31. Folded aluminium faces with dark seals.
 for(const sign of twice)s.box(sign*(x-.010),h/2,z-.001,.007,h-.018,.004,0x44464a,.0015)
 for(const y of [.009,h-.009]){
  s.box(0,y,0,w+.001,.002,d+.001,iron,.001)
  s.box(0,y<h/2?.004:h-.004,0,w,.008,d,0x313236,.004)
 }
 const y=h-.138
 s.plate(0,y,z+.0005,.068,.168,.006,0x0c1015)
 for(const v of [.059,.022])s.button(0,y+v,z+.001,.011,0)
 for(const k of [-1,0,1])indicator(s,.014*k,y-.007,z+.001,.0035)
 s.plate(0,y-.048,z+.001,.023,.036,.003,rim)
 s.plate(0,y-.048,z+.0014,.020,.033,.002,ink)
 for(let i=0;i<4;i++)s.plate(0,y-.059+i*.007,z+.0018,.015,.005,.001,0xffffff,0,'led')
 print(s,'Hoymiles',0,.047,z+.0007,.094,.021,'#7c8186')
 s.plate(-x-.0005,h-.115,0,.135,.100,.007,iron,-1,'body')
 socket(s,-x,h-.100,-.021,-1)
 cover(s,-x-.005,h-.134,.031,-1)
 s.plate(-x-.0005,h-.236,0,.113,.094,.008,0xb6b9bc,-1,'body')
 s.offset(0,.154,-z-.009,()=>s.fins(.337,.264,.011,34,metal))
 s.pin(0,.107,-z-.003,.019,.007,metal,'z','alloy',16)
 s.pin(0,.107,-z-.007,.013,.003,iron)
}
// E1600 generation one. Recessed left return with two MC4 input pairs
// and one DC output pair. There is no grid socket on this battery.
// https://cdn-reichelt.de/documents/datenblatt/ANKER_E1600_DB-EN.pdf
function e1600(s,w,h,d){
 const x=w/2,z=d/2,t=.665*h
 s.box(.024,h*.5-.003,-.0085,w-.048,h-.006,d-.017,0x53545b,.003)
 s.box(-x+.024,h*.5-.003,-z+.008,.048,h-.006,.016,iron,.002)
 for(const a of twice){
  s.box(a*(x-.033),h-.015,0,.066,.030,d-.025,0x45464c,.004)
  s.box(a*(x-.029),.025,0,.058,.050,d-.026,0x414349,.003)
  for(const k of twice)s.box(a*(x-.0085),h/2,k*(z-.023),.016,h-.008,.016,iron,.002)
  for(let i=0;i<5;i++)s.pin(a*(x-.032),h+.0004,(i-2)*.034,.0025,.001,ink,'y')
 }
 s.box(0,h-.006,0,w-.132,.012,d-.028,0x74757b,.002)
 s.bevel(w,h,z-.016,.015,.643,t,t+.006,[
  [0x43454b,0x34363c,0x55575e,0x67696f],
  [0x67676e,0x62636b,0x95969f,0xacaeb0],0x525359])
 const tilt=Math.atan(.015/t)
 for(const [name,y,width,height] of [['ANKER',.106,.084,.027],['S O L I X',.086,.082,.016]])
  s.label(name,0,y,z-.0154+y*.015/t,width,height,'#dbdddf',tilt,0,{fit:true})
 s.plate(0,t+.021,z-.004,.061,.018,.009,graphite)
 for(const a of twice)s.button(a*.023,t+.021,z-.003,.006,0)
 for(let j=0;j<5;j++)indicator(s,(j-2)*.006,t+.021,z-.003,.0019)
 s.box(-x+.041,.169,0,.018,.050,.185,graphite,.003)
 for(let i=0;i<3;i++){
  const u=(i-1)*.056
  for(const sign of twice)s.jack(-x+.032,.161,u+sign*.012,-1,.008)
  if(i<2)pvAnchor(s,i,-x+.009,.161,u)
  else s.anchor('dc',-x+.009,.161,u)
 }
}
// A17C1 / A17C2. The same pressed sides flank two distinct rear
// connection strips. The AC main unit retains two direct PV pairs.
// https://www.ankersolix.com/de/blogs/balkonkraftwerk-mit-speicher/solarbank2ac-ac-kopplung
function e1600second(s,w,h,d,ac,plus=false){
 const x=w/2,z=d/2,crease=h*.55,front=z-.015
 s.box(0,h/2,.006,w,h,d-.042,0x55575b,.005)
 s.box(0,h/2,-z+.025,w-.004,h-.002,.014,graphite,.003)
 s.offset(0,.004,-z,()=>s.fins(w-.054,h-.008,.021,38,iron))
 s.bevel(w,h,front,.015,.717,crease,crease+.020,[
  [0x565960,0x3f424b,0x666871,0x7d7e82],[0x818287,0x909092,0xb7b6b5,0xbebdbc],0x75777c])
 const top=h-crease-.020,theta=-Math.atan2(.015,top)
 for(const [name,y,W,H] of [['ANKER',h-.029,.084,.026],['S O L I X',h-.047,.080,.016]])
  s.label(name,0,y,front+(h-y)*.015/top+.0008,W,H,'#f8f8f8',theta,0,{fit:true})
 s.label(ac?'SOLARBANK 2  AC':plus?'SOLARBANK 2  PLUS':'SOLARBANK 2  PRO',0,.024,front+.024*.015/crease+.001,.089,.011,'#f1f3f5',Math.atan2(.015,crease),0,{fit:true})
 s.plate(0,crease+.010,z+.0005,.233,.003,.001,0xffffff,0,'led')
 s.grip(w,h,d,h*.821,ink,.031)
 for(const a of twice){
  s.button(a*.151,crease+.010,z+.0006,.0065,0)
  s.box(a*(x-.035),h-.0006,.005,.028,.002,d*.72,iron,.001)
  s.box(a*x,h/2,-.083,.004,h-.003,.071,graphite,.002)
  for(const v of [.011,h-.011])for(const u of [-.059,-.107])s.pin(a*(x+.0025),v,u,.0025,.002,rim,'x','body',8)
 }
 // A17C3 retains the lower mouldings but only the upper pairs are wired.
 for(let j=0;j<(ac||plus?2:4);j++){
  const y=h-(ac?.072*(j+1):.034+j*.050)
  for(const a of twice)s.pvJack(-x-.013,y+.009*a,-.083+.013*a,a,true)
  pvAnchor(s,j,-x-.013,y,-.083)
 }
 s.pin(-x-.003,.029,-.083,.005,.006,rim,'x','alloy',6)
 socket(s,x+.002,h-.069,-.083,1)
 if(plus){
  for(const j of [2,3])for(const a of twice)
   s.pin(-x-.0025,h-.034-j*.050+.009*a,-.083+.013*a,.009,.0015,iron,'x')
 }else cover(s,x+.006,.085,-.083,1)
}

// AB1000, AB2000 and AB2000S have hinged metal handles, unlike the X and L.
// https://www.zendure.de/products/solarflow
export function abClassic(s,key,w,h,d){
 const x=w/2,z=d/2
 s.box(0,(h-.010)/2,0,w-.004,h-.010,d-.004,0x989da3,.011)
 s.box(0,h-.011,0,w-.008,.006,d-.009,iron,.002)
 s.box(0,h-.005,0,w,.009,d,0x36393c,.004)
 for(const a of twice){
  for(const k of twice){
   s.pin(a*(x-.001),h-.040,k*.057,.011,.010,iron,'x','body',12)
   s.box(a*(x+.007),h-.057,k*.057,.007,.041,.009,metal,.002,'alloy')
   s.pin(a*(x-.014),h-.0002,k*(z-.014),.003,.0008,iron,'y')
  }
  s.box(a*(x+.007),h-.076,0,.008,.009,.120,metal,.003,'alloy')
  s.box(a*(x+.007),h-.076,0,.011,.013,.081,graphite,.004)
  s.plate(0,h*(.50+a*.215),z-.0018,w-.022,.0015,.0006,a<0?0xc1c5cb:0x52565a,0,'body')
  s.box(a*(x-.011),h*.482,z-.0028,.006,h*.951,.005,key==='ab2000s'?0x3e4246:0x73767a,.002)
 }
 print(s,'ZENDURE',0,h*.519,z-.0013,.123,.021,'#dedede')
 if(key!=='ab1000')print(s,'SuperCharged',0,h*.462,z-.0013,.073,.009,'#dcdedf')
 print(s,key.toUpperCase(),0,h*.127,z-.0013,.057,.010,'#e1e2e3')
}
// Hub and pack are independently dimensioned, mounted with a 50 mm
// illustration gap. DC output is a separate pair on the right, no AC jack.
// https://www.zendure.de/blogs/news/zendure-hub-2000-im-test
export function pvController(s,key,w,h,d,attached){
 const big=key==='pvhub2000',x=w/2,z=d/2
 const tone=big?0x70747b:0x43474d
 s.box(0,h/2,.004,w,h,d-.008,tone,.012)
 for(let j=0;j<4;j++)s.box(0,.047+j*.049,z,w-.016,.002,.001,0x2a2d32)
 for(const a of twice){
  for(const y of [.014,.119,h-.014])screw(s,a*(x-.014),y,z)
  const support=attached?.05:0
  s.box(a*.129,(h-support)/2,-z+.003,.029,h+support-.002,.007,iron,.003)
  if(attached)s.box(a*.129,-.047,-z,.032,.006,.034,iron,.002)
  for(const y of [.012,h-.012])screw(s,a*.129,y,-z,-1)
  s.jack(x-.002,h-.071+a*.027,0,1,.008)
 }
 s.anchor('dc',x+.021,h-.071,0)
 for(let i=0;i<2;i++){
  const y=h-.064-i*.113
  for(const a of twice)s.jack(-x+.002,y+.027*a,0,-1,.008)
  pvAnchor(s,i,-x-.021,y,0)
  print(s,'PV '+(i+1),-.144,y,z+.001,.021,.009,'#e7ebee')
 }
 print(s,'ZENDURE',0,.125,z+.001,.115,.021,'#dfe0e0')
 print(s,big?'SuperCharged':'Smart PVHub 1200',0,.108,z+.001,.078,.008,'#cccfd1')
 for(const k of [-1,0,1])indicator(s,.014*k,.079,z+.001,.0024)
 s.plate(0,.064,z+.001,.016,.009,.003,0x46aa8e,0,'body')
 s.pin(.102,-.010,0,.015,.022,boot,'y','body',8)
 s.pin(-.082,-.010,0,.005,.022,boot,'y')
 if(attached){
  s.pin(.119,-.042,0,.016,.016,graphite,'y','body',8)
  s.lead([[.102,-.018,0],[.104,-.027,0],[.116,-.030,0],[.119,-.040,0]],.006)
 }
}
// The 4 input pairs of the Hyper 2000 are grouped on two MPPTs.
// https://www.zendure.de/products/hyper-2000
function hyper(s,w,h,d){
 const z=d/2
 s.box(0,h/2,0,w,h-.006,d,0x95999f,.009)
 s.box(0,.005,0,w-.005,.009,d-.004,graphite,.003)
 s.box(0,h-.007,0,w-.009,.014,d-.01,0xafb3b7,.006)
 for(let i=-16;i<=16;i++)s.box(i*.010,h-.0005,0,.003,.002,d-.033,0x82888e)
 // Hyper 2000, photo 172. Short continuous light guide just above the base.
 print(s,'ZENDURE',-.111,h*.56,z+.0007,.077,.015,'#e2e4e6')
 s.plate(0,h-.014,z+.0005,w-.019,.004,.0015,graphite)
 s.plate(0,.009,z+.0008,w*.64,.017,.008,graphite)
 s.plate(0,.006,z+.0012,w*.596,.009,.004,0xffffff,0,'led')
 s.button(.113,h*.56,z+.001,.012,0)
 for(let j=0;j<4;j++){
  const u=(j-1.5)*.043
  for(const k of twice)s.pvJack(u,h*.5+k*.013,-z-.011,k,false)
  pvAnchor(s,j,u,h*.5,-z-.011)
 }
 s.pin(.133,h*.5,-z-.009,.018,.018,boot)
 s.pin(.133,h*.5,-z-.019,.013,.002,iron)
 s.anchor('ac',.133,h*.5,-z-.020)
 s.pin(-.138,h*.5,-z-.018,.008,.036,boot)
 s.pin(-.138,h*.5,-z-.046,.005,.025,ink)
}
export const advancedStorage={
 sb1:e1600,sb2pro:(s,w,h,d)=>e1600second(s,w,h,d,false),sb2ac:(s,w,h,d)=>e1600second(s,w,h,d,true),
 sb2plus:(s,w,h,d)=>e1600second(s,w,h,d,false,true),
 hallhyper2000:hyper,
 solakonone:solakon,maxxicharge5v2:maxxi,solmate3:solmate,msa2,
 hp2000ultra:jackery,avocadoorbitm:avocado,conowcbe2000pro:cbe,
 conowlyra2500pro:lyra,indevolt3000pro:solidFlex
}


// Slotted steel hanging ears. The open throats pass right through the plate.
function hanger(s,x,base,z,w,h,color,shoulder=0){
 const a=new Shape(),b=w/2
 a.moveTo(-b,0);a.lineTo(-b,h-.005);a.quadraticCurveTo(-b,h,-b+.005,h)
 a.lineTo(-.005,h);a.lineTo(-.005,h*.61)
 a.lineTo(-.005+shoulder,h*.49);a.lineTo(-.005+shoulder,h*.30)
 a.quadraticCurveTo(shoulder,h*.10,.005+shoulder,h*.30)
 a.lineTo(.005+shoulder,h*.49);a.lineTo(.005,h*.61);a.lineTo(.005,h)
 a.lineTo(b-.005,h);a.quadraticCurveTo(b,h,b,h-.005)
 a.lineTo(b,0);a.closePath()
 s.offset(x,base,0,()=>s.casting(a,z,.004,color,'alloy'))
}
function rail(s,x,base,z,w,h,c,cutouts){
 const a=new Shape()
 a.moveTo(-w/2,0);a.lineTo(-w/2,h-.004);a.quadraticCurveTo(-w/2,h,-w/2+.004,h)
 a.lineTo(w/2-.004,h);a.quadraticCurveTo(w/2,h,w/2,h-.004);a.lineTo(w/2,0);a.closePath()
 for(const [u,l] of cutouts){
  const hole=new Path(),y=h*.51,r=.005
  hole.moveTo(u-l*.5,y-r);hole.lineTo(u+l*.5,y-r)
  hole.absarc(u+l*.5,y,r,-Math.PI/2,Math.PI/2,false)
  hole.lineTo(u-l*.5,y+r);hole.absarc(u-l*.5,y,r,Math.PI/2,Math.PI*1.5,false)
  a.holes.push(hole)
 }
 s.offset(x,base,0,()=>s.casting(a,z,.004,c,'alloy'))
}
function pvPair(s,u,y,z,index,spacing=.021){
 for(const sign of twice){
  const x=u+spacing*.5*sign
  const length=sign<0?.035:.031
  s.pin(x,y-.005,z,.009,.011,graphite,'y','body',8)
  s.pin(x,y-.012,z,.007,.006,boot,'y','body',10)
  s.pin(x,y-.015,z,.006,.003,sign>0?0xb74933:metal,'y')
  s.pin(x,y-length*.66,z,.0054,length*.71,ink,'y')
  s.pin(x,y-length+.002,z,.0065,.005,boot,'y')
  s.pin(x,y-length-.001,z,.0038,.001,0x080c10,'y')
 }
 pvAnchor(s,index,u,y-.035,z)
}
function acTail(s,x,y,z,offset,length,primary=true){
 const end=x+offset,bottom=y-length
 s.pin(x,y-.007,z,.012,.014,ink,'y','body',8)
 s.pin(x,y-.015,z,.009,.006,boot,'y')
 s.lead([[x,y-.015,z],[x,y-.025,z],[end,bottom+.042,z],[end,bottom+.026,z]],.0048)
 s.pin(end,bottom+.022,z,.012,.038,ink,'y','body',10)
 s.pin(end,bottom+.032,z,.013,.012,graphite,'y','body',6)
 s.pin(end,bottom+.004,z,.014,.01,boot,'y','body',12)
 s.pin(end,bottom-.0015,z,.010,.001,iron,'y')
 for(const side of twice)s.box(end+side*.012,bottom+.011,z,.005,.018,.012,graphite,.001)
 if(primary)s.anchor('ac',end,bottom-.002,z)
}
function terminal(s,x,y,dir,ac){
 s.pin(x+dir*.005,y,0,.013,.012,ink,'x','body',8)
 s.pin(x+dir*.019,y,0,.010,.020,boot,'x')
 s.pin(x+dir*.032,y,0,.012,.011,graphite,'x','body',8)
 s.jack(x+dir*.035,y,0,dir,.0095,ac?'ac':null)
}
function antenna(s,x,y,z){
 s.pin(x,y-.004,z,.008,.009,graphite,'y')
 s.pin(x,y-.022,z,.006,.033,ink,'y')
 for(const k of [.012,.029,.035])s.pin(x,y-k,z,.0067,.0025,boot,'y')
}

// APsystems EZ1-M, EMEA rev. 1.1 dimensional table and cover illustration.
// https://global.apsystems.com/wp-content/uploads/2025/04/4306626202_APsystems-Microinverter-EZ1-M-EZ1-H-For-EMEA-Datasheet_-Rev1.1_2024-12-09-BC01.pdf
function ez1(s,omit){
 const w=.263,h=.177,z=.01825
 rail(s,0,h-.006,-z,.231,.031,ink,[[0,.100],[-.089,.018],[.089,.018]])
 for(const n of twice)hanger(s,n*.090,h+.015,-z,.042,.026,ink,n*.006)
 s.box(0,h/2,-.004,w,h,.0285,graphite,.011)
 s.box(0,h/2,.006,w-.011,h-.007,.018,0x252a2e,.007)
 s.box(0,h/2,.015,w-.026,h-.019,.0065,0x30363a,.003)
 for(let i=0;i<15;i++)s.box(0,.012+i*.011,-z-.0002,w-.024,.0028,.003,0x333a40)
 // Cast return on the centre shield, with moulded traces around it.
 const shield=new Shape()
 shield.moveTo(-.070,.023);shield.lineTo(.070,.023);shield.lineTo(.093,.047)
 shield.lineTo(.093,.127);shield.lineTo(.072,.148);shield.lineTo(-.072,.148)
 shield.lineTo(-.093,.127);shield.lineTo(-.093,.047);shield.closePath()
 s.casting(shield,z-.0005,.0013,0x23292e)
 for(const n of twice){
  for(const yy of [.015,.071,.128,.16])screw(s,n*.125,yy,.0103)
  for(const yy of [.044,.078,.112,.146]){
   s.box(n*.103,yy,.019,.027,.0015,.0018,iron)
   s.pin(n*.088,yy,.019,.0022,.002,iron)
  }
  for(const xx of [.08,.101]){
   s.pin(n*xx,.026,.019,.005,.0015,iron)
   s.pin(n*xx,.026,.020,.003,.001,ink)
  }
  for(const y of [.059,.119])s.box(n*.103,y,.0188,.020,.001,.0013,0x606468)
  for(const m of twice)s.box(n*.053,.086+m*.043,.0196,.038,.0016,.0014,0x4a5155)
 }
 s.plate(0,.089,.0196,.065,.060,.004,0x106abb)
 print(s,'EZ1',0,.096,.0205,.051,.022,'#f4fbff')
 print(s,'APsystems',0,.075,.0205,.050,.009,'#f4fbff')
 indicator(s,.075,.153,.019,.004)
 if(!omit){
  pvPair(s,-.044,0,0,0,.026);pvPair(s,.044,0,0,1,.026)
  terminal(s,-.1315,.136,-1,true)
 }
}

// Deye Q0 variant with separate side relay. Width includes the side housing,
// excluding the bracket and the connectors (German manual ver. 1.7, p. 19).
// https://www.deyeinverter.com/product/microinverter-1/sunm60-80-100g4euq0-487.html
function deye(s,omit){
 const h=.190,w=.212,z=.020,cx=.03425
 s.offset(cx,0,0,()=>{
  hanger(s,0,h-.006,-z,.056,.048,rim,.008)
  s.box(0,h/2,-.008,w,h,.024,0x919599,.008,'alloy')
  s.box(0,h/2,-z+.001,w-.004,h-.004,.003,rim,.001)
  for(let i=0;i<19;i++)s.box((i-9)*.0103,h/2,.011,.0016,h,.018,0xd3d5d6,0,'alloy')
  for(const n of twice){
   for(let i=0;i<17;i++)s.box(n*.099,.013+i*.0101,.009,.013,.0017,.015,0xbec4c7,0,'alloy')
   for(const y of [.015,.095,.175])screw(s,n*.095,y,-z,-1)
   for(const y of [.007,.183])screw(s,n*.038,y,-z,-1)
  }
  s.box(0,.178,.009,.189,.0016,.016,rim)
  s.pin(-.066,.139,.012,.0034,.016,metal)
  indicator(s,-.066,.139,.020,.0034)
  s.pin(-.010,.146,.012,.003,.018,rim)
  if(!omit){
   pvPair(s,-.072,0,0,0);pvPair(s,.072,0,0,1);antenna(s,0,0,0)
  }
 })
 const x=-.106
 s.box(x,.134,0,.0685,.100,.037,ink,.006)
 s.box(x,.134,.016,.059,.074,.008,0x292c2e,.004)
 for(const n of twice){
  s.box(-.072,.134+n*.022,.006,.019,.009,.01,rim,.001)
  screw(s,-.073,.134+n*.022,.012)
  for(const k of twice)screw(s,x+n*.028,.134+k*.042,-.0185,-1)
 }
 if(!omit)acTail(s,x,.084,0,0,.15)
}


// Growatt NEO 800M-X EU, German installation guide §§3.1–3.3.
// https://de.growatt.com/upload/file/NEO_800M-X_Benutzeranleitung_DE_202308.pdf
function neo(s,omit){
 const h=.209,z=.02075
 s.box(0,h/2,-.005,.270,h,.0315,0x262b30,.011)
 s.box(0,h/2,.006,.255,.196,.016,0x32383d,.007)
 s.box(0,.201,-.017,.250,.014,.006,ink,.002)
 for(const n of twice){
  hanger(s,n*.071,h-.006,-z,.056,.049,ink,-n*.007)
  for(const u of [.054,.088])screw(s,n*u,.216,-.0165)
  for(let i=0;i<8;i++){
   const height=.188-Math.max(0,i-5)*.006
   s.box(n*(.040+i*.0119),h*.5,.01675,.004,height,.008,0x454b50,.001)
  }
  for(const yy of [.016,.073,.136,.193])screw(s,n*.128,yy,.0105)
  for(const yy of [.012,.197])screw(s,n*.049,yy,-z,-1)
  s.box(n*.03,h/2,.016,.005,.191,.005,0x53595d,.001)
 }
 s.box(0,h*.5,.016,.048,.193,.007,0x2a3035,.003)
 s.pin(0,.108,.020,.013,.002,boot,'z','body',22)
 indicator(s,0,.108,.0215,.005)
 print(s,'Growatt',0,.090,.0203,.043,.012,'#efefed')
 if(!omit){
  // The actual AC lead is longer. End it close to the case on the test stand.
  s.pin(-.152,.150,0,.008,.040,boot,'x')
  terminal(s,-.171,.150,-1,true)
  pvPair(s,-.079,0,0,0,.032);pvPair(s,.079,0,0,1,.032)
  antenna(s,0,0,0)
 }
}

// Envertech EVT800 type B. Side PV leads and twin silver mounting ears.
// https://cdn.envertec.com/attached/file/datasheet/de/EVT800/EVT800-B.pdf
function envertech(s,omit){
 const h=.163,z=.01775
 for(const n of twice)rail(s,n*.061,h-.005,-z,.078,.036,0xb7bdc2,[[n*.014,.015]])
 s.box(0,h/2,-.004,.264,h,.0275,ink,.009)
 s.box(0,h/2,.009,.256,.154,.009,graphite,.004)
 // Six distributed cast bosses support the raised front shield.
 const a=new Shape()
 a.moveTo(-.094,.013);a.lineTo(.094,.013)
 a.lineTo(.094,.032);a.lineTo(.118,.05);a.lineTo(.118,.115)
 a.lineTo(.094,.131);a.lineTo(.094,.149);a.lineTo(-.094,.149)
 a.lineTo(-.094,.131);a.lineTo(-.118,.115);a.lineTo(-.118,.05)
 a.lineTo(-.094,.032);a.closePath()
 s.casting(a,.013,.00475,0x23282d)
 for(const n of twice){
  for(const y of [.015,.057,.105,.148])screw(s,n*.125,y,.0135)
  for(let i=0;i<14;i++)s.box(n*(.015+.0076*i),h/2,-z,.0025,.145,.002,iron)
  for(const y of [.032,.0815,.13])s.pin(n*.08,y,z,.004,.0015,iron)
  for(let i=0;i<4;i++)s.box(n*.11,.013+i*.005,.0145,.021,.0021,.002,iron)
 }
 s.plate(0,.046,z+.0008,.158,.044,.002,0x101112)
 print(s,'Envertech',0,.052,z+.0016,.091,.012,'#e1e6e9')
 print(s,'EVT800-B',0,.038,z+.0016,.055,.009,'#cbd2d5')
 indicator(s,0,.115,z+.001,.004)
 if(!omit){
  for(const n of twice)for(const p of twice){
   const y=.088+p*.014
   s.pin(n*.149,y,0,.004,.036,boot,'x')
   s.jack(n*.166,y,0,n,.0052,'pv')
  }
  terminal(s,.132,.033,1,true)
  s.pin(.153,.14,0,.006,.043,boot,'x')
 }
}
export const advancedMicros={ez1m:ez1,sunm80g4:deye,neo800mx:neo,evt800b:envertech}

