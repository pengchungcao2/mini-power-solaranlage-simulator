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

// Jackery HomePower 2000 Ultra, EU manual figures 3.2.1 / 3.3.
// https://de.jackery.com/pages/support-homepower-2000-ultra
function jackery(s,w,h,d){
 const x=w/2,z=d/2,back=-z+.039,orange=0xe67434
 // The grip slots are in the front housing. The narrower rear casting
 // leaves the entire column of connectors accessible from the side.
 s.box(0,h/2,.043,w,h,d-.086,0xe1e4e6,.016)
 s.box(0,h/2,z-.009,w-.057,h,.018,0xf0f1f0,.007)
 s.box(0,h/2,back,w-.038,h-.003,.096,0xcacdd0,.008)
 for(const dir of twice){
  s.box(dir*(x-.027),h*.5,z-.002,.002,h-.006,.003,0xbec5c8)
  s.plate(dir*(x+.0004),h-.075,.037,.136,.075,.016,iron,dir,'body')
  s.plate(dir*(x+.0008),h-.075,.037,.126,.065,.014,0x9ca3a9,dir)
  s.plate(dir*(x+.0012),h-.077,.037,.114,.048,.010,0x63696c,dir)
  s.box(dir*(x+.0004),h-.064,.037,.006,.020,.112,orange,.004)
  for(const a of twice)s.pin(dir*(x+.004),h-.064,.037+a*.046,.005,.002,iron,'x','body',8)
  s.box(dir*(x-.010),.022,back,.020,.041,.070,0xdedfe1,.003)
 }
 for(let i=0;i<34;i++)s.box((i-16.5)*.011,h*.5,-z+.002,.004,h-.011,.004,0xb9bec1)
 for(let i=0;i<2;i++){
  const y=h-.074-i*.088
  // Jackery labels PV1 top to bottom +/−, then PV2 −/+.
  for(const a of twice)s.pvJack(-x+.008,y+a*.022,back+.015,i?-a:a,true)
  pvAnchor(s,i,-x+.008,y,back+.015)
 }
 s.pin(-x+.011,.042,back,.006,.006,metal,'y','body',6)
 s.pin(x-.015,h-.064,back+.025,.011,.014,boot,'x')
 socket(s,x-.019,h-.064,back-.012,1)
 s.pin(x-.015,h-.105,back-.012,.011,.011,graphite,'x')
 cover(s,x-.015,h-.179,back+.003,1)
 for(const a of twice)for(const b of twice)s.pin(x-.011,h-.179+a*.033,back+.003+b*.031,.003,.004,metal,'x','body',8)
 s.box(-x+.054,.001,back,.043,.003,.045,iron,.002)
 for(const a of twice)s.pin(-x+.054,0,back+a*.010,.008,.001,boot,'y')
 print(s,'Jackery',0,h*.616,z+.0007,.135,.041,'#df682e')
 print(s,'HomePower 2000 Ultra',0,h*.244,z+.0008,.104,.008,'#808487')
 s.plate(-.004,h-.013,z+.0008,.306,.007,.003,iron)
 s.plate(-.004,h-.013,z+.0012,.303,.004,.002,orange,0,'led')
 s.pin(.169,h-.013,z+.0008,.008,.001,iron)
 s.pin(.169,h-.013,z+.0014,.006,.001,satin)
}

// Orbit-M, Fox ESS/Priwatt manual cover, pp. 5–7.
// https://api.priwatt.de/media/b4/ab/2c/1756284970/AvocadoOrbit_Bedienungsanleitung_DE_V1.0.0_20250819%20de.pdf
function avocado(s,w,h,d){
 const x=w/2,z=d/2,back=-z+.032
 s.box(0,h*.5,.030,w-.015,h,d-.060,graphite,.008)
 s.box(0,h*.5,z-.006,w,h,.012,0x85878a,.003)
 s.box(0,.018,z-.005,w,.036,.012,0x28282a,.002)
 s.box(0,h*.5,back,w-.028,h-.018,.062,graphite,.008)
 // Small monochrome avocado emblem embossed on the upper left.
 s.pin(-.176,h-.047,z+.001,.012,.002,iron,'z','body',20)
 s.pin(-.176,h-.047,z+.002,.010,.001,0x85878a,'z','body',20)
 s.pin(-.176,h-.049,z+.003,.005,.001,iron)
 s.facet([-.187,h-.041,z+.001],[-.166,h-.041,z+.001],[-.166,h-.022,z+.001],[-.173,h-.028,z+.001],iron)
 for(let i=0;i<30;i++)for(const a of twice){
  const u=(i-14.5)*.0069+.024
  s.box(a*(x-.004),h*.388,u,.008,h*.76,.003,0x58595c)
  s.box(a*(x-.004),h-.021,u,.008,.042,.003,0x58595c)
 }
 for(let i=0;i<19;i++)s.box(0,h-.001,-.109+i*.010,.4,.002,.0032,iron)
 s.box(0,h-.002,.113,.411,.005,.033,0x363739,.002,'glass')
 s.pin(-.165,h+.001,.112,.010,.002,rim,'y')
 s.pin(-.165,h+.002,.112,.008,.001,ink,'y')
 s.box(.163,h+.001,.113,.029,.002,.022,boot,.001,'glass')
 s.pin(.139,h+.001,.112,.004,.002,rim,'y')
 s.pin(.129,h+.001,.112,.002,.002,0x78cd91,'y','led')
 for(let i=0;i<4;i++){
  const y=h-.038-i*.0372
  for(const a of twice)s.pvJack(-x+.003,y+a*.006,back+a*.013,a,true)
  pvAnchor(s,i,-x+.003,y,back)
 }
 for(const a of twice)for(const y of [.041,.076])s.pin(-x+.010,y,back+a*.014,.010,.010,metal,'x','body',8)
 s.box(-x+.004,.076,back+.014,.003,.009,.013,ink,.001)
 s.box(-x+.004,.041,back+.014,.003,.006,.013,ink,.001)
 s.pin(-x+.006,.021,back,.005,.008,metal,'x','body',6)
 socket(s,x-.014,h-.064,back,1)
 cover(s,x-.010,.061,back,1)
 const p=(u,v)=>[x-.021+u,.018+v,z+.0016]
 s.facet(p(-.005,-.001),p(.001,-.001),p(.003,.010),p(.003,.010),0xffffff,'led')
 s.facet(p(-.003,-.010),p(.005,.001),p(-.001,.001),p(-.001,.001),0xffffff,'led')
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
 print(s,'SOLAR',-.050,h-.035,z+.001,.019,.005,'#d7dcdf')
 for(const [i,t] of ['BACKUP','GRID'].entries()){
  print(s,t,.088,h-.041-i*.015,z+.001,.023,.006,'#d7dcdf')
  s.plate(.058,h-.041-i*.015,z+.0012,.024,.002,.001,0xffffff,0,'led')
 }
 conowMark(s,.049,z+.0008,'CBE2000 Pro',1)
 for(const side of twice){
  s.plate(side*(x+.0007),h-.048,.021,.190,.075,.007,0x101217,side)
  s.plate(side*(x+.001),h-.048,.021,.174,.059,.005,0x494d53,side,'body')
  s.plate(side*(x+.0015),h-.045,.021,.163,.045,.004,0x1d1e20,side,'body')
  s.box(side*(x+.002),h-.065,.021,.002,.006,.160,gray,.001)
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
 // CBE2000 Pro, figure 2-4. The bypass switch is over the covered
 // outlet. RS485 and Ethernet are in the separate forward column.
 cover(s,x-.010,.174,spine,1)
 s.pin(x-.003,.103,spine,.011,.016,graphite,'x')
 s.pin(x+.005,.103,spine,.007,.002,metal,'x')
 s.box(x+.0005,.165,spine+.048,.004,.106,.037,gray,.002)
 for(const y of [.147,.186]){
  s.pin(x+.005,y,spine+.048,.014,.010,graphite,'x','body',8)
  s.box(x+.010,y,spine+.048,.001,.010,.014,ink,.001)
  s.box(x+.011,y-.005,spine+.048,.001,.004,.006,boot)
 }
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
 // The included 1-to-2 branch leads carry four strings through just two
 // cabinet sockets. Their short tails are folded back for the turntable.
 // https://www.conow.com/pages/balcony-solar-plants (Lyra 2500 Pro FAQ)
 for(let k=0;k<2;k++){
  const y=.201-.070*k
  s.box(strip+.003,y,-.086,.008,.040,.035,graphite,.003)
  s.pin(strip+.008,y,-.086,.016,.009,boot,'x','body',8)
  s.pin(strip+.014,y,-.086,.013,.008,iron,'x','body',16)
  s.box(strip+.018,y,-.086,.010,.025,.023,ink,.003)
  for(let j=0;j<2;j++){
   const v=y+(j?-.016:.016),u=strip+.038
   for(const sign of twice){
    const z=-.086+sign*.007
    s.lead([[strip+.020,y+(j?-.004:.004),z],[strip+.028,y*.4+v*.6,z],
     [u,v,z-.005],[u+sign*.011,v,z-.018],[u+sign*.011,v,-.126]],.0026)
    s.pin(u+sign*.011,v,-.133,.008,.018,boot)
    s.pin(u+sign*.011,v,-.139,.009,.003,sign>0?0x94352a:iron)
    s.pin(u+sign*.011,v,-.146,.006,.011,ink)
    s.pin(u+sign*.011,v,-.152,.004,.002,boot)
   }
   pvAnchor(s,2*k+j,u,v,-.153)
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
 const outer=-x-.008
 s.box(-x-.003,.083,.037,.010,.145,.078,side,.004)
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
 // SolidFlex §4.1. LAN and RS485 are at the foot of the radio module.
 for(const sign of twice){
  const u=.037+sign*.021
  s.pin(outer-.001,.019,u,.007,.004,graphite,'x','body',8)
  s.box(outer-.003,.019,u,.002,.006,.009,ink)
  s.box(outer-.004,.016,u,.001,.002,.004,boot)
 }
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
 s.pin(x-.006,.014,-.002,.003,.002,iron,'x','body',6)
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
 // WF2000M diagram 1. Looking at the left side, Wi-Fi and the
 // pressure vent are behind the LAN and local firmware ports.
 for(const a of twice)for(const y of [.041,.076])s.pin(-x+.010,y,back+a*.014,.010,.010,metal,'x','body',8)
 s.pin(-x+.003,.076,back-.014,.006,.048,boot,'x')
 s.pin(-x+.005,.041,back-.014,.007,.003,graphite,'x')
 s.box(-x+.004,.076,back+.014,.003,.009,.013,ink,.001)
 s.box(-x+.003,.071,back+.014,.003,.004,.006,ink)
 s.box(-x+.004,.041,back+.014,.003,.006,.013,ink,.001)
 s.box(-x+.0025,.041,back+.014,.001,.002,.009,rim)
 s.pin(-x+.010,.018,back,.005,.009,metal,'x','body',6)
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
  // Looking at the rear, the negatives are on the left (+X here).
  for(const a of twice)s.pvJack(a*.105,y,-z-.011,-a,false)
  pvAnchor(s,i,0,y,-z-.011)
 }
 s.pin(0,.047,-z-.003,.010,.006,ink)
 s.pin(0,.047,-z-.006,.007,.003,metal)
 for(const a of twice){
  s.box(a*.060,.047,-z-.002,.036,.036,.006,graphite,.002)
  s.pin(a*.060,.047,-z-.008,.015,.013,boot)
  s.pin(a*.060,.047,-z-.014,.012,.002,iron)
  for(const t of twice)for(const b of twice){
   s.pin(a*.060+t*.014,.047+.014*b,-z-.005,.002,.002,metal)
   s.pin(a*.060+t*.005,.047+.005*b,-z-.015,.002,.002,ink)
  }
  s.pin(-a*.128,joint+.040,-lid-.004,.015,.009,boot)
 }
 s.box(.128,joint+.040,-lid-.010,.053,.027,.014,ink,.004)
 s.anchor('ac',.128,joint+.040,-lid-.017)
 for(const k of [-1,0,1])s.pin(.128+k*.012,joint+.040,-lid-.018,.0025,.002,rim)
 s.pin(0,joint+.046,-lid-.008,.029,.019,boot)
 s.box(0,joint+.070,-lid-.018,.044,.008,.009,iron,.002)
 s.pin(.063,joint+.051,-lid-.006,.018,.014,metal,'z','body',6)
 s.pin(.063,joint+.051,-lid-.013,.012,.002,boot)
 for(const i of [-1,0,1])s.pin(.063+.006*i,joint+(i?.047:.057),-lid-.014,.002,.002,rim)
 s.pin(.082,joint+.022,-lid-.002,.004,.005,ink)
 // Service, LAN and the CCU power button. The antenna is above LAN.
 for(const x of [-.096,-.058])s.pin(x,joint+.040,-lid-.005,.014,.011,graphite)
 s.box(-.058,joint+.040,-lid-.011,.016,.010,.002,boot,.001)
 s.box(-.058,joint+.043,-lid-.012,.008,.006,.001,ink)
 s.pin(-.096,joint+.076,-lid-.002,.012,.005,metal)
 s.pin(-.096,joint+.076,-lid-.005,.010,.002,boot)
 s.pin(-.079,joint+.064,-lid-.009,.006,.031,boot)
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
 // USB-C for an external Ethernet adapter and a removable side trim.
 s.plate(x-.005,h-.234,-.007,.023,.013,.005,iron,1,'body')
 s.plate(x-.0045,h-.234,-.007,.012,.005,.0025,boot,1,'body')
 s.box(x-.004,h-.234,-.007,.001,.001,.008,rim)
 for(const a of twice)for(const b of twice)
  s.pin(a*(x-.005),h*.30+b*.101,-.016,.003,.003,metal,'x','body',8)
 s.offset(0,.165,-z,()=>s.fins(.328,.351,.023,36,0x595e64))
 for(const a of twice)rearOutlet(s,a*.049,.101,-z+.014)
 s.pin(.126,.101,-z+.009,.012,.023,boot)
 s.pin(-.130,.101,-z+.009,.006,.011,metal,'z','alloy',6)
 s.pin(-.130,.101,-z+.002,.010,.003,iron)
 s.pin(-.130,.101,-z,.004,.003,rim,'z','body',6)
 s.box(0,.043,-z+.007,.114,.035,.002,satin,.001)
 for(let i=0;i<5;i++)s.box(-.018,.034+i*.004,-z+.006,.060,.001,.001,metal)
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
 for(const v of [.056,.023]){
  s.pin(0,y+v,z+.001,.011,.001,iron,'z','body',20)
  s.pin(0,y+v,z+.0016,.0097,.001,boot,'z','body',20)
  s.pin(0,y+v,z+.0022,.005,.0005,rim)
  s.pin(0,y+v,z+.0025,v>.03?.0037:.0025,.0005,boot)
 }
 s.box(0,y+.060,z+.0027,.005,.004,.0005,boot)
 s.box(0,y+.060,z+.003,.0015,.006,.0005,rim)
 for(let j=0;j<6;j++){
  const a=j*Math.PI/3
  s.pin(.0046*Math.cos(a),y+.023+.0046*Math.sin(a),z+.0024,.0015,.0006,rim)
 }
 for(const k of [-1,0,1])indicator(s,.013*k,y-.014,z+.001,.0032)
 s.box(0,y-.029,z+.001,.008,.004,.001,rim)
 s.plate(0,y-.048,z+.001,.023,.036,.003,rim)
 s.plate(0,y-.048,z+.0014,.020,.033,.002,ink)
 for(let i=0;i<4;i++)s.plate(0,y-.059+i*.007,z+.0018,.015,.005,.001,0xffffff,0,'led')
 print(s,'Hoymiles',0,.047,z+.0007,.094,.021,'#7c8186')
 s.plate(-x-.0005,h-.115,0,.135,.100,.007,iron,-1,'body')
 for(const a of twice)for(const t of twice)s.pin(-x-.001,h-.115+a*.044,t*.061,.002,.002,metal,'x','body',8)
 socket(s,-x,h-.100,-.021,-1)
 cover(s,-x-.005,h-.134,.031,-1)
 s.plate(-x-.0005,h-.236,0,.113,.094,.008,0xb6b9bc,-1,'body')
 s.plate(-x-.001,h-.236,0,.109,.090,.006,0xc3c6c8,-1,'body')
 s.offset(0,.154,-z-.009,()=>s.fins(.337,.264,.011,34,metal))
 s.pin(0,.107,-z-.003,.019,.007,metal,'z','alloy',16)
 s.pin(0,.107,-z-.007,.013,.003,iron)
}
// E1600 user manual, Overview pp. 1/3. Two recessed PV pairs on the
// left, one DC pair on the opposite side. There is no grid socket.
// https://cdn-reichelt.de/documents/datenblatt/ANKER_E1600_DB-EN.pdf
function e1600(s,w,h,d){
 const x=w/2,z=d/2,t=.665*h
 s.box(0,h*.5-.003,-.0085,w-.096,h-.006,d-.017,0x53545b,.003)
 s.box(0,h*.5-.003,-z+.008,w,h-.006,.016,iron,.002)
 for(const a of twice){
  s.box(a*(x-.033),h-.015,0,.066,.030,d-.025,0x45464c,.004)
  s.box(a*(x-.029),.031,0,.058,.062,d-.026,0x414349,.003)
  for(const k of twice)s.box(a*(x-.0085),h/2,k*(z-.023),.016,h-.008,.016,iron,.002)
  for(let i=0;i<7;i++)s.box(a*(x-.032),h+.0001,(i-3)*.024,.039,.001,.008,ink,.0004)
  const u=[a*(x-.002),.061],v=[a*(x-.048),.176]
  s.facet([...u,-a*.101],[...v,-a*.101],[...v,a*.101],[...u,a*.101],0x52545a)
  s.box(a*(x-.034),.188,0,.031,.034,.185,graphite,.003)
 }
 s.box(0,h-.006,0,w-.132,.012,d-.028,0x74757b,.002)
 s.label('ANKER',0,h+.0004,0,.084,.026,'#43444b',-Math.PI/2,0,{fit:true})
 s.bevel(w,h,z-.016,.015,.643,t,t+.006,[
  [0x43454b,0x34363c,0x55575e,0x67696f],
  [0x67676e,0x62636b,0x95969f,0xacaeb0],0x525359])
 const tilt=Math.atan(.015/t)
 for(const [name,y,width,height] of [['ANKER',.106,.084,.027],['S O L I X',.086,.082,.016]])
  s.label(name,0,y,z-.0154+y*.015/t,width,height,'#dbdddf',tilt,0,{fit:true})
 s.plate(0,t+.021,z-.004,.061,.018,.009,graphite)
 for(const a of twice)s.button(a*.023,t+.021,z-.003,.006,0)
 for(let j=0;j<4;j++)indicator(s,(j-1.5)*.006,t+.021,z-.003,.0019)
 for(let i=0;i<3;i++){
  const u=i<2?(i-.5)*.068:0,a=i<2?-1:1
  for(const sign of twice){
   const z=u+sign*.017,at=t=>[a*(x-.026+t*.012),.175-t*.029,z]
   s.lead([at(0),at(.24)],.010,iron)
   s.lead([at(.22),at(.93)],.008,boot)
   s.lead([at(.79),at(.92)],.009,graphite)
   s.lead([at(.88),at(1)],.005,ink)
  }
  if(i<2)pvAnchor(s,i,-x+.014,.146,u)
  else s.anchor('dc',x-.014,.146,u)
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
 // A17C1 / A17C2 / A17C3 dimension drawings show the variant below the family.
 const slope=Math.atan2(.015,crease),badge=ac?'AC':plus?'PLUS':'PRO',span=plus?.032:.026
 s.label('SOLARBANK 2',0,.023,front+.023*.015/crease+.0009,.056,.008,'#f1f3f5',slope,0,{fit:true})
 s.plate(0,.013,front+.013*.015/crease+.0009,span,.009,.001,graphite)
 s.label(badge,0,.013,front+.013*.015/crease+.0019,span-.005,.007,'#fafafa',slope,0,{fit:true})
 s.plate(0,crease+.010,z+.0005,.233,.003,.001,0xffffff,0,'led')
 s.grip(w,h,d,h*.821,ink,.031)
 for(const a of twice){
  s.button(a*.151,crease+.010,z+.0006,.0065,0)
  s.box(a*(x-.035),h-.0006,.005,.028,.002,d*.72,iron,.001)
  s.box(a*x,h/2,-.083,.004,h-.003,.071,graphite,.002)
  for(const v of [.011,h-.011])for(const u of [-.059,-.107])s.pin(a*(x+.0025),v,u,.0025,.002,rim,'x','body',8)
 }
 // A17C3 retains the lower mouldings but only the upper pairs are wired.
 for(let j=0;j<(ac?2:4);j++){
  const y=h-(ac?.072*(j+1):.034+j*.050)
  const u=-x-.0022
  s.facet([u,y-.036,-.115],[u,y-.001,-.059],[u,y+.022,-.059],[u,y-.013,-.115],iron)
  if(plus&&j>=2){
   for(const a of twice){
    s.pin(-x-.0025,y+.009*a,-.083+.013*a,.009,.0015,graphite,'x')
    s.pin(-x-.0033,y+.009*a,-.083+.013*a,.007,.0008,iron,'x')
   }
   continue
  }
  for(const a of twice)s.pvJack(-x-.013,y+.009*a,-.083+.013*a,a,true)
  pvAnchor(s,j,-x-.013,y,-.083)
 }
 for(const shift of ac?[-.006,.006]:[.006]){
  s.pin(-x-.003,.019,-.083+shift,.005,.006,rim,'x','alloy',6)
  s.pin(-x-.006,.019,-.083+shift,.002,.001,ink,'x','body',6)
 }
 s.pin(x+.003,h-.111,-.083,.005,.004,metal,'x','alloy',6)
 socket(s,x+.002,h-.069,-.083,1)
 if(ac){
  s.box(x+.005,.075,-.083,.009,.086,.055,iron,.003)
  s.plate(x+.010,.075,-.083,.050,.073,.018,boot,1,'body')
  s.plate(x+.0105,.075,-.083,.045,.068,.015,graphite,1,'body')
 }else if(!plus)cover(s,x+.006,.063,-.083,1)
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
 for(const y of [.047,.088,.158,.199])s.box(0,y,z,w-.008,.002,.001,0x2a2d32)
 for(const a of twice){
  for(const y of [.014,.119,h-.014])screw(s,a*(x-.014),y,z)
  for(const y of [.007,h-.007])screw(s,a*.053,y,z)
  s.box(a*(x+.004),h*.5,-.014,.016,h-.040,.006,iron,.002)
  for(const y of [.049,h-.049])s.pin(a*(x+.006),y,-.010,.004,.002,ink)
  const support=attached?.05:0
  s.box(a*.129,(h-support)/2,-z+.003,.029,h+support-.002,.007,iron,.003)
  if(attached)s.box(a*.129,-.047,-z,.032,.006,.034,iron,.002)
  for(const y of [.012,h-.012])screw(s,a*.129,y,-z,-1)
 }
 // §5.2. Two input pairs on the left and the output pair on the right.
 // Their illustrated reach is shorter than in the product elevation.
 const tails=(side,y)=>{
  for(const sign of twice){
   const v=y+sign*.026
   s.pin(side*(x+.004),v,0,.007,.011,graphite,'x')
   s.lead([[side*(x+.008),v,0],[side*(x+.045),v-.008,.002],[side*(x+.082),v,0]],.0028)
   s.jack(side*(x+.081),v,0,side,.007)
  }
 }
 tails(1,h-.064)
 s.anchor('dc',x+.101,h-.064,0)
 for(let i=0;i<2;i++){
  const y=h-.064-i*.119
  tails(-1,y)
  pvAnchor(s,i,-x-.101,y,0)
  print(s,'PV '+(i+1),-.159,y,z+.001,.021,.009,'#e7ebee')
 }
 print(s,'ZENDURE',0,.129,z+.001,.105,.021,'#dfe0e0')
 print(s,big?'SuperCharged':'Smart PVHub 1200',0,.111,z+.001,.072,.008,'#cccfd1')
 if(big){
  s.plate(0,.18,z+.0005,.093,.019,.004,iron)
  print(s,'HUB 2000',0,.18,z+.001,.082,.011,'#f1f3f5')
 }
 for(const k of [-1,0,1])indicator(s,.021*k,.074,z+.001,.0024)
 s.plate(0,.064,z+.001,.016,.009,.003,0x46aa8e,0,'body')
 s.pin(.102,-.010,0,.015,.022,boot,'y','body',8)
 s.pin(-.082,-.014,0,.005,.030,boot,'y')
 s.pin(-.082,-.023,0,.006,.004,metal,'y')
 if(attached){
  s.pin(.119,-.042,0,.016,.016,graphite,'y','body',8)
  s.lead([[.102,-.018,0],[.104,-.027,0],[.116,-.030,0],[.119,-.040,0]],.006)
 }
}
// The 4 input pairs of the Hyper 2000 are grouped on two MPPTs.
// https://www.zendure.de/products/hyper-2000
function hyper(s,w,h,d,stacked=false){
 const z=d/2
 s.box(0,h/2,0,w,h-.006,d,0x95999f,.009)
 s.box(0,.005,0,w-.005,.009,d-.004,graphite,.003)
 s.box(0,h-.007,0,w-.009,.014,d-.01,0xafb3b7,.006)
 for(let i=-16;i<=16;i++)s.box(i*.010,h-.0005,0,.003,.002,d-.033,0x82888e)
 // Hyper 2000, photo 172. Short continuous light guide just above the base.
 print(s,'ZENDURE',-.111,h*.56,z+.0007,.077,.015,'#e2e4e6')
 print(s,'SuperCharged',-.111,h*.56-.012,z+.0007,.050,.006,'#e0e1e3')
 s.plate(0,h-.014,z+.0005,w-.019,.004,.0015,graphite)
 s.plate(0,.009,z+.0008,w*.64,.017,.008,graphite)
 s.plate(0,.006,z+.0012,w*.596,.009,.004,0xffffff,0,'led')
 s.button(.113,h*.56,z+.001,.012,0)
 // Hyper 2000 §5.2. Looking at the rear, the PV tails are on the
 // left. The flat aerial is on the side. Lay the loose leads behind
 // the head and let them hang clear of the battery on a built stack.
 s.pin(w/2,h*.33,-.014,.013,.007,iron,'x')
 s.pin(w/2+.004,h*.33,-.014,.011,.002,graphite,'x')
 s.box(.099,.022,-z-.007,.096,.033,.016,iron,.004)
 s.box(-.116,.022,-z-.007,.035,.033,.016,iron,.004)
 if(!stacked){
  s.box(.119,.0004,0,.048,.001,.046,metal)
  s.pin(.119,-.0003,0,.016,.001,graphite,'y')
  for(const a of twice)s.pin(.119+a*.006,-.0009,0,.003,.0004,ink,'y')
 }
 function tail(u,drop,ac=false){
  const y=.017,r=ac?.011:.005,axis=stacked?'y':'z',rear=-z-.031
  const length=ac?.037:.023
  s.pin(u,y,-z-.017,r*.9,.008,boot)
  if(stacked)s.lead([[u,y,-z-.019],[u,y-.005,rear],[u,-.016,rear-.004],[u,-drop+length,rear]],r*.49)
  else s.lead([[u,y,-z-.019],[u,y-.003,rear],[u,y-.004,-z-drop*.59],[u,y,-z-drop+length]],r*.49)
  const pin=(offset,radius,len,c)=>s.pin(u,stacked?-drop+offset:y,stacked?rear:-z-drop+offset,radius,len,c,axis)
  pin(length*.5,r,length,boot)
  pin(length*.72,r*1.05,.004,graphite)
  pin(length*.25,r*1.08,.003,iron)
  pin(.0003,r*.55,.0008,ink)
  return stacked?[-drop,rear]:[y,-z-drop]
 }
 for(let j=0;j<4;j++){
  const x=.063+j*.024,drop=j<2?.132:.095
  const [y,t]=tail(x-.006,drop)
  tail(x+.006,drop)
  pvAnchor(s,j,x,y,t)
 }
 s.anchor('ac',-.116,...tail(-.116,.095,true))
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

function microBridge(s,h,z,slots){
 const a=new Shape()
 a.moveTo(-.094,h-.009);a.lineTo(-.094,h+.005)
 a.lineTo(-.076,h+.041);a.lineTo(-.004,h+.041)
 a.lineTo(-.004,h+.024);a.lineTo(.004,h+.024);a.lineTo(.004,h+.041)
 a.lineTo(.076,h+.041);a.lineTo(.094,h+.005);a.lineTo(.094,h-.009)
 a.closePath()
 const hole=(x,y,w,r)=>{
  const b=new Path()
  b.moveTo(x-w/2,y-r);b.lineTo(x+w/2,y-r)
  b.absarc(x+w/2,y,r,-Math.PI/2,Math.PI/2,false)
  b.lineTo(x-w/2,y+r);b.absarc(x-w/2,y,r,Math.PI/2,Math.PI*1.5,false)
  a.holes.push(b)
 }
 hole(0,h+.012,.082,.008)
 if(slots)for(const n of twice)hole(n*.048,h+.031,.018,.003)
 s.casting(a,-z,.004,ink)
}
// A5143 user manual pp. 1, 5 and catalogue photo 171. The handle is part of
// the 218 mm overall height. Two paired DC plugs flank the lower antenna.
function mi80(s,omit){
 const h=.177,z=.01825
 microBridge(s,h,z,true)
 s.box(0,h*.5,0,.203,h,.035,0x303235,.009)
 s.box(0,h*.5,.01425,.193,h-.008,.008,0x25282b,.003)
 for(const n of twice){
  s.pin(n*.0985,.067,-.002,.033,.026,graphite,'z','body',28)
  s.box(n*.109,.099,-.003,.024,.067,.028,ink,.007)
  for(const k of twice)screw(s,n*.092,h/2+k*.074,.017)
 }
 s.plate(0,.098,z+.0001,.15,.058,.002,0x202225)
 print(s,'ANKER SOLIX',0,.112,z+.0003,.089,.012,'#b3b7b9')
 print(s,'MI80',0,.092,z+.0003,.043,.009,'#adb1b4')
 indicator(s,-.059,.063,z-.0005,.0035)
 if(!omit){
  pvPair(s,-.046,0,0,0,.030);pvPair(s,.046,0,0,1,.030)
  antenna(s,0,0,0)
  terminal(s,-.101,.145,-1,true)
  s.box(.119,.112,.003,.022,.031,.018,ink,.004)
 }
}
// APsystems EZ1-M, EMEA rev. 1.1 dimensional table and cover illustration.
// https://global.apsystems.com/wp-content/uploads/2025/04/4306626202_APsystems-Microinverter-EZ1-M-EZ1-H-For-EMEA-Datasheet_-Rev1.1_2024-12-09-BC01.pdf
function ez1(s,omit){
 const w=.263,h=.177,z=.01825
 microBridge(s,h,z,false)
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
 s.plate(0,.086,.0204,.174,.0848,.006,0x294a9e)
 print(s,'APsystems',0,.111,.0208,.063,.012,'#f4fbff')
 print(s,'MICROINVERTER',-.042,.088,.0208,.079,.011,'#f4fbff')
 print(s,'SERIES',-.042,.071,.0208,.079,.017,'#f4fbff')
 print(s,'EZ1',.043,.08,.0208,.059,.028,'#f4fbff')
 indicator(s,.075,.153,.019,.004)
 if(!omit){
  pvPair(s,-.044,0,0,0,.026);pvPair(s,.044,0,0,1,.026)
  antenna(s,0,0,0)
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
  s.box(0,h/2,-z-.0007,.147,.087,.0007,0xe2e4e6)
  s.label('Deye',0,.110,-z-.0012,.071,.024,'#324e77',0,0,{yaw:Math.PI})
  s.label('SUN-M80G4-EU-Q0',0,.081,-z-.0012,.121,.011,'#333b46',0,0,{yaw:Math.PI,fit:true})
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
  for(const yy of [.016,.073,.136,.193])screw(s,n*.128,yy,.0105)
  for(const yy of [.012,.197])screw(s,n*.049,yy,-z,-1)
 }
 // §3.3: diagonal left bank under the wordmark, vertical ribs to its right.
 for(let k=0;k<16;k++)s.box(-.017+.0079*k,h*.5,.017,.0031,.1876,.0075,0x454b50)
 for(let k=0;k<17;k++){
  const t=k*.0131,shape=new Shape()
  const x=-.1031+Math.max(0,t-.149),y=.0108+Math.min(t,.149)
  const u=-.1031+Math.min(.0778,t+.0081),v=.0108+Math.max(0,t-.0697)
  shape.moveTo(x,y);shape.lineTo(u,v);shape.lineTo(u,v+.004)
  shape.lineTo(x,y+.004);shape.closePath()
  s.casting(shape,.0138,.00695,0x464d51)
 }
 s.box(-.0645,.1803,.017,.0783,.0388,.0075,0x292f33,.003)
 print(s,'Growatt',-.0645,.1803,.0211,.058,.013,'#efefed')
 indicator(s,.096,.019,.0209,.0034)
 if(!omit){
  // The actual AC lead is longer. End it close to the case on the test stand.
  s.pin(-.152,.150,0,.008,.040,boot,'x')
  terminal(s,-.171,.150,-1,true)
  pvPair(s,-.079,0,0,0,.032);pvPair(s,.079,0,0,1,.032)
  antenna(s,0,0,0)
 }
}

// The EVT800/1000 type B ears have matching horizontal keyholes.
export function envertechEar(s,x,y,z){
 const ear=new Shape(),hole=new Path()
 ear.moveTo(-.044,-.006);ear.lineTo(.044,-.006);ear.lineTo(.044,.031)
 ear.lineTo(-.044,.031);ear.closePath()
 hole.moveTo(-.012,.013);hole.lineTo(-.004,.013);hole.lineTo(-.004,.006)
 hole.lineTo(.003,.006);hole.lineTo(.003,.026);hole.lineTo(-.004,.026)
 hole.lineTo(-.004,.019);hole.lineTo(-.012,.019)
 hole.absarc(-.020,.016,.00854,.359,2*Math.PI-.359,false)
 hole.closePath()
 ear.holes.push(hole)
 s.offset(x,y,0,()=>s.casting(ear,z,.004,0xb7bdc2,'alloy'))
 for(const n of twice)for(const m of twice)screw(s,x+n*.037,y+.016+m*.009,z+.004)
}
// Envertech EVT800 type B. Side PV leads and twin silver mounting ears.
// https://cdn.envertec.com/attached/file/datasheet/de/EVT800/EVT800-B.pdf
function envertech(s,omit){
 const h=.163,z=.01775
 for(const n of twice)envertechEar(s,n*.061,h,-z)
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
 indicator(s,0,.092,z+.001,.004)
 if(!omit){
  for(const n of twice)for(const p of twice){
   const y=.092+p*.011
   s.pin(n*.149,y,0,.004,.036,boot,'x')
   s.jack(n*.166,y,0,n,.0052,'pv')
  }
  terminal(s,.132,.033,1,true)
  s.pin(.139,.122,0,.006,.016,graphite,'x')
  s.pin(.188,.122,0,.0036,.086,boot,'x')
 }
}
export const advancedMicros={mi80,ez1m:ez1,sunm80g4:deye,neo800mx:neo,evt800b:envertech}

