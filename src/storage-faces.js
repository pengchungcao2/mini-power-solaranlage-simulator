// Local metres, +Z is the front. Details follow manufacturer elevations.
// The model is illustrative and does not add electrical channels.
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'
const white=0xe9ebed,graphite=0x34383e

// LUNA2000-215-2S10 user manual, figures 2-2/3. The lower intake
// has a filter. The two circular status lights bracket ten SOC bars.
export function industrialLuna(s,w,h,d){
 const z=d/2,edge=.016
 s.box(0,1.126,-.016,w,1.938,d-.032,0xd9dce0,edge)
 s.box(0,1.125,z-.018,w-.016,1.924,.036,white,edge)
 s.box(0,2.095,0,.812,.008,1.355,metal)
 s.box(0,2.099,0,.790,.002,1.335,white)
 // Closed front fascia. Forklift pockets open only on the two sides.
 s.box(0,.122,0,w,.078,d,0xc3c8ce)
 for(const a of twice)s.box(0,.042,a*.719,w,.084,.362,0xc3c8ce)
 s.box(0,.042,0,w,.084,.198,0xc3c8ce)
 const grille=(x,y,b,a,cols,rows,filter=false)=>{
  s.box(x,y,z+.002,b,a,.005,filter?ink:graphite)
  for(let j=0;j<=rows;j++)s.box(x,y+a*(j/rows-.5),z+.006,b,.006,.003,filter?metal:0x747c84)
  for(let j=0;j<=cols;j++)s.box(x+b*(j/cols-.5),y,z+.006,.006,a,.003,metal)
 }
 grille(.035,1.125,.64,.491,25,8)
 grille(.035,.589,.64,.558,25,23,true)
 grille(-.416,.644,.124,.672,5,12)
 grille(-.416,1.331,.124,.091,5,3)
 s.box(-.416,1.125,z+.002,.084,.192,.005,ink)
 s.pin(-.416,1.106,z+.008,.017,.013,0xb3372d)
 s.pin(-.416,1.185,z+.006,.009,.009,metal)
 s.box(.47,1.119,z+.003,.042,.183,.007,ink,.004)
 s.box(.47,1.119,z+.012,.023,.146,.018,graphite,.004)
 s.pin(.47,1.071,z+.022,.007,.004,metal)
 s.plate(0,1.963,z+.001,.636,.047,.023,ink)
 for(const v of twice)s.pin(v*.296,1.963,z+.002,.011,.002,v>0?0x71e477:graphite,'z',v>0?'led':'body')
 for(let i=0;i<10;i++)s.box((i-4.5)*.029,1.963,z+.002,.024,.009,.001,0x71e477,0,'led')
 // Preserve the comparison scene's original cable datums.
 s.anchor('ac',w/2,.01+(h-.01)*.67,-d*.4)
 s.anchor('pv',w/2,.01+(h-.01)*.44,-d*.4)
}

// LB-16D-G3 §4.1 and LB-6D-G3 §4. The dimensions table for the
// short unit gives 519 mm, its elevation says 529. Use the table
// for the case and the 14 mm foot rise shown in both elevations.
// The 15D shares the tall case. Its side layout is inferred.
export function hoymilesLB(s,w,h,d){
 const top=h+.014,x=w*.5,z=d*.5,mid=.014+h*.5,short=h<.6
 const logo=top-(short?.138:.181),ledge=x-.019
 s.box(0,mid,0,w-.036,h,d-.009,white,.010)
 for(const a of twice){
  s.box(0,mid,a*(z-.009),w,h,.018,white,.010)
  for(const b of twice){
   s.pin(a*.153,.007,b*.076,.020,.014,graphite,'y','body',16)
   s.pin(a*.153,mid+b*(h*.5-.011),z+.0005,.004,.001,metal)
  }
  s.pin(0,mid+a*(h*.5-.011),z+.0005,.004,.001,metal)
  const rows=short?4:5
  for(let i=0;i<rows;i++){
   const y=top-.090-i*(h-.180)/(rows-1)
   s.pin(a*(x-.009),y,z+.0005,.004,.001,metal)
  }
  // Side returns leave real headroom for the terminals, not a decal.
  s.box(a*(x-.010),(top-.186)*.5,0,.020,h-.214,d-.024,white,.003)
  s.box(a*(x-.010),top-.016,0,.020,.031,d-.024,white,.003)
  s.box(a*(x-.010),top-.115,a*.092,.020,.170,.026,white,.002)
  for(const b of twice)s.pin(a*x,top-.239,b*.061,.004,.002,metal,'x')
  s.plate(a*(ledge+.0015),top-.115,0,.165,.167,.006,0xd4d8dc,a,'body')
 }
 s.pin(0,logo,z+.001,.036,.002,0xb6bac0,'z','body',32)
 s.pin(0,logo,z+.002,.033,.002,white,'z','body',32)
 s.label('H',0,logo,z+.0035,.039,.037,'#a5a9ae',0,0,{fit:true})
 // Transparent breaker window on the left. The two catches sit below it.
 s.box(-x+.009,top-.115,.005,.017,.089,.092,graphite,.006)
 s.plate(-x,top-.115,.005,.082,.070,.004,0xa0abb2,-1,'body')
 for(const a of twice){
  s.box(-x,top-.115,.005+a*.016,.002,.058,.030,rim,.001)
  s.box(-x-.001,top-.110,.005+a*.016,.002,.013,.026,graphite)
  s.pin(-x,top-.167,.005+a*.020,.005,.004,metal,'x')
 }
 // The outlet bank faces right. Communication and power use different
 // sizes and a distinct key, with the pressure relief above them.
 for(const a of twice){
  const y=top-(a>0?.119:.137),t=a>0?.047:-.009
  s.box(x-.015,y,t,.006,.034,.028,graphite,.002)
  s.pin(x-.010,y,t,.014,.009,a>0?0xaf3c32:ink,'x','body',16)
  s.pin(x-.005,y,t,.010,.008,metal,'x')
  s.pin(x-.001,y,t,.006,.002,boot,'x')
  s.anchor(a>0?'bat+':'bat-',x,y,t)
 }
 s.anchor('dc',x,top-.128,.019)
 for(const drop of [.094,.137])dataCollar(s,ledge+.002,top-drop,-.065)
 s.anchor('com',x,top-.094,-.065)
 s.pin(x-.012,top-.056,-.065,.010,.014,metal,'x','body',8)
 s.pin(x-.005,top-.056,-.065,.006,.001,graphite,'x')
 s.pin(x-.012,top-.175,-.065,.011,.014,graphite,'x')
 s.pin(x-.005,top-.175,-.065,.008,.001,metal,'x')
 s.pin(ledge+.003,top-.175,.046,.005,.002,0x77d597,'x','led')
 for(let i=0;i<4;i++)s.box(ledge+.003,top-.175,.032-i*.009,.002,.011,.005,0x77d597,0,'led')
 for(const dy of [0,.017])s.pin(x,.132+dy,-.044,.004,.004,metal,'x','body',6)
}

// Right-hand waterproof communications connector. The RJ45 cavity and
// cable latch are visible inside the threaded collar.
export function dataCollar(s,x,y,z,reach=.014){
 s.pin(x+reach*.4,y,z,.013,reach*.83,graphite,'x','body',8)
 s.pin(x+reach*.8,y,z,.011,reach*.4,ink,'x','body',16)
 s.box(x+reach,y,z,.001,.010,.014,metal)
 s.box(x+reach+.0005,y,z,.001,.008,.012,boot)
 s.box(x+reach+.0005,y-.005,z,.001,.003,.006,boot)
}

export function flowRadio(s,x,y,z){
 s.box(x+.002,y,z,.005,.043,.046,graphite,.003)
 s.plate(x+.005,y,z,.041,.039,.004,rim,1,'body')
 for(const a of twice)for(const b of twice)s.pin(x+.005,y+.016*a,z+.017*b,.002,.001,ink,'x','body',8)
 // Three short arcs of the Wi-Fi mark printed on the flat antenna.
 for(let i=0;i<3;i++)for(let n=-i;n<=i;n++){
  s.box(x+.0053,y-.004+.004*i-.0008*n*n,z+n*.004,.0005,.0018,.0041,graphite)
 }
}

export function flowUnderside(s,x,z){
 s.box(x,.001,z,.053,.0025,.051,graphite,.002)
 s.box(x,0,z,.048,.0015,.046,rim)
 s.pin(x,-.001,z,.018,.001,ink,'y','body',16)
 s.pin(x,-.0015,z,.013,.001,boot,'y','body',12)
 for(const dir of twice)s.pin(x+.005*dir,-.002,z,.003,.0004,metal,'y','body',8)
}

// SolarFlow Mix series, product overview §7. Foot, wheel and side
// brackets are estimates relative to the 462 x 234 x 820 mm elevation.
export function flowMix(s,key,w,h,d){
 const x=w/2,pro=key.endsWith('pro'),small=key==='sf3000mixacplus'
 for(const a of twice){
  for(const b of twice){
   const u=a*w*.414,v=b*d*.301
   s.box(u,-.006,v,.061,.012,.057,graphite,.002)
   s.pin(u,-.021,v,.019,.023,metal,'y')
   s.box(u,-.032,v,.026,.015,.045,ink,.002)
   for(const e of twice){
    s.pin(u+e*.014,-.046,v-.017,.025,.014,boot,'x','body',16)
    s.pin(u+e*.021,-.046,v-.017,.009,.002,metal,'x')
   }
   s.pin(u,-.047,v+.013,.009,.026,metal,'y')
   s.pin(u,-.061,v+.013,.018,.009,graphite,'y')
  }
  s.box(a*(x+.002),h-.031,-d*.391,.005,.019,.048,metal)
  s.box(a*(x+.022),h-.031,-d*.49,.044,.019,.004,rim)
  for(const k of twice)s.box(a*(x+.022+k*.009),h-.031,-d*.49+.002,.011,.005,.001,graphite)
  for(const y of [.088,.28,.46,.64,.82,.955])s.pin(a*x,h*y,d*.349,.003,.003,graphite,'x','body',8)
  if(a<0&&small)continue
  for(let i=0;i<5;i++)for(let j=0;j<9;j++)
   s.box(a*x,h*.589+.029*j,-.056-i*.010,.003,.019,.004,graphite)
  s.plate(a*(x+.0006),h*.735,.023,.102,h*.345,.010,0x646a71,a,'body')
  s.plate(a*(x+.0009),h*.735,.023,.097,h*.338,.008,0x90959c,a,'body')
 }
 const vent=.882*h
 s.pin(x+.003,vent,.055,.013,.009,rim,'x')
 s.pin(x+.008,vent,.055,.010,.003,graphite,'x')
 for(const i of [0,1])s.pin(x+.003,vent-i*.014,-.012,.005,.006,metal,'x','body',6)
 const plug=(y,z,ac=false)=>{
  s.box(x+.002,y,z,.006,.036,.038,graphite,.003)
  s.pin(x+.008,y,z,.016,.014,ink,'x','body',12)
  s.pin(x+.016,y,z,.013,.002,boot,'x','body',10)
  if(ac)s.anchor('ac',x+.017,y,z)
 }
 dataCollar(s,x,.792*h,.046)
 if(small){
  plug(.792*h,-.004,true)
  dataCollar(s,x,.702*h,.023)
 }else{
  dataCollar(s,x,.792*h,-.004)
  plug(.702*h,.046,true)
  plug(.702*h,-.004)
 }
 s.box(x+.004,.609*h,.023,.009,.058,.066,graphite,.003)
 s.pin(x+.010,.609*h,.023,.026,.006,ink,'x')
 s.box(x+.014,.638*h,.023,.011,.006,.043,boot,.002)
 if(small)return
 const switchKnob=(y,z)=>{
  s.pin(-x-.004,y,z,.018,.009,graphite,'x','body',12)
  s.pin(-x-.011,y,z,.014,.009,ink,'x')
  s.box(-x-.017,y,z,.012,.038,.009,boot,.002)
  s.box(-x-.023,y+.013,z,.001,.007,.003,rim)
 }
 if(pro){
  switchKnob(.856*h,.042)
  for(let i=0;i<2;i++){
   const y=.774*h-i*.066
   s.plate(-x-.002,y,.042,.026,.057,.010,graphite,-1,'body')
   for(const a of twice)s.jack(-x,y+.016*a,.042,-1,.008)
   s.anchor('pv'+i,-x-.0228,y,.042)
   if(!i)s.anchor('pv',-x-.0228,y,.042)
  }
 }
 switchKnob(h*(pro?.610:.795),pro?.042:.020)
 const yy=h*(pro?.61:.668),zz=pro?-.005:.020
 s.box(-x-.004,yy,zz,.010,.042,.040,graphite,.003)
 s.pin(-x-.012,yy,zz,.017,.009,ink,'x','body',8)
 s.box(-x-.015,yy-.016,zz,.008,.020,.013,boot,.002)
}

// SBR096-256 user manual, fig. 2-1, §2.2, table 2-2. The switch
// gear sits on the right, with its terminals hidden under the top cover.
export function sungrowSBR(s,w,h,d){
 const top=.094,layer=.130,base=h-3*layer-top,x=w/2,z=d/2
 s.box(0,base/2,0,w-.017,base,d-.026,0xd3d7da,.008)
 for(const a of twice)s.box(0,base*.42,a*(z-.022),w-.009,base*.84,.034,white,.005)
 for(let i=0;i<3;i++){
  const y=base+i*layer
  s.box(0,y+.001,0,w-.004,.003,d-.004,metal,.001)
  s.box(0,y+layer/2,0,w,layer-.002,d,white,.007)
 }
 s.box(0,h-top/2,0,w,top-.001,d,white,.015)
 for(let k=-4;k<=4;k++)s.box(0,h-.0003,k*.028,w-.075,.0009,.0015,0xc3c7c9)
 const cy=h-top*.55
 s.plate(-w*.394,cy,z+.0006,.045,.020,.002,0xb5bdc1,0,'body')
 for(let i=0;i<10;i++)s.box(-w*.394+(i-4.5)*.004,cy,z+.001,.0018,.013,.0007,0x68bbeb)
 s.pin(-w*.330,cy,z+.001,.010,.002,metal)
 s.pin(-w*.330,cy,z+.002,.006,.001,0xffffff,'z','led')
 s.label('SUNGROW',w*.355,cy,z+.0007,.094,.014,'#81878b')
 const H=.390,y=base+H-.084
 s.box(x+.0005,base+H/2,0,.002,H-.002,.196,0xb5babe)
 s.box(x+.002,base+H/2,0,.002,H-.007,.191,white)
 s.box(x+.005,y,0,.012,.102,.159,rim,.004)
 s.box(x+.011,y,0,.004,.079,.139,graphite,.002)
 for(let i=-2.5;i<3;i++)s.box(x+.013,y,i*.020,.005,.054,.019,0xdee2e6)
 s.box(x+.017,y+.004,0,.009,.019,.119,ink,.002)
 s.box(x+.019,y+.045,0,.025,.009,.161,white,.002)
 s.anchor('pv',x,h-.074,-d*.34)
}

// AXE 5.0L-C1, user manual figures 1–3, system data sheet footnote 2.
// One 25 mm base per tower. Only the highest module exposes its top face.
export function growattAXE(s,w,pitch,d,count){
 const x=w/2,z=d/2
 s.box(0,.0125,0,.654,.025,.353,0xced2d5,.003)
 for(const a of twice)for(const b of twice)s.box(a*.30,.004,b*.153,.029,.008,.031,ink)
 for(let i=0;i<count;i++){
  const base=.025+i*pitch,y=base+.069
  s.box(0,y,0,w,.138,d,white,.005)
  s.box(0,base+.139,0,w-.005,.002,d-.004,0xc5c9cc)
  s.label('Growatt',-w*.396,base+.113,z+.0007,.073,.013,'#64726d')
  s.grip(w,pitch,d,y,0x626568,0)
  s.pin(x+.001,y,-.133,.008,.003,graphite,'x')
  s.pin(x+.003,y,-.133,.006,.002,white,'x')
  for(let n=0;n<4;n++)s.pin(x+.001,y+.017+n*.006,-.133,.002,.003,0xffffff,'x','led',8)
  for(const a of twice)s.pin(x+.001,y+.044,-.133+a*.004,.002,.003,a<0?0xc14637:0x348e70,'x','body',8)
 }
 const t=.025+count*pitch
 // Show the connector bank within the installed height envelope.
 s.box(.246,t-.001,-.102,.067,.002,.103,metal,.002)
 s.box(.246,t-.0005,-.102,.059,.0014,.097,graphite,.001)
 for(const a of twice)for(const b of twice)s.pin(.246+a*.010,t+.0001,-.102+b*.022,.007,.0006,metal,'y')
 s.box(.246,t+.0001,-.102,.031,.0006,.012,ink)
 for(let i=0;i<3;i++)s.box(.291,t,-.080-.022*i,.015,.0006,.016,ink)
 s.box(.291,t,-.143,.009,.0006,.014,metal)
 s.anchor('pv',.236,t+.0004,-.080)
}

// AURA 5000 AC, user manual §3.1. On the right elevation, the front
// is at the left of the drawing. The four data ports are in one column.
export function growattAura(s,w,h,d){
 const x=w/2,z=d/2
 for(const sign of twice){
  for(let n=0;n<10;n++)s.box(sign*x,.155,.077-.014*n,.007,.305,.005,0x50565c)
  const u=sign>0?.077:-.073
  s.box(sign*(x+.002),.326,u,.008,.018,.024,graphite,.002)
  s.pin(sign*(x+.005),.399,u,.005,.139,0x454a52,'y')
  s.box(sign*w*.42,h*.46,z+.0003,.002,h*.739,.0006,0x80858b)
 }
 s.plate(x+.0003,.391,.038,.061,.159,.006,0x8e969c,1,'body')
 for(let i=0;i<4;i++){
  const y=.445-.035*i
  s.pin(x+.004,y,.041,.013,.008,metal,'x','body',8)
  s.pin(x+.009,y,.041,.010,.005,boot,'x')
  s.pin(x+.012,y,.041,.007,.002,graphite,'x')
 }
 s.box(x+.002,.448,-.049,.009,.031,.059,graphite,.003)
 s.box(x+.007,.448,-.049,.005,.022,.042,boot,.002)
 for(const a of [-1,0,1])s.pin(x+.011,.448,-.049+a*.010,.0024,.005,metal,'x')
 s.anchor('ac',x+.0135,.448,-.049)
 s.box(x+.004,.386,-.049,.009,.073,.060,0x8e969c,.003)
 s.pin(x+.011,.386,-.049,.027,.009,graphite,'x','body',20)
 s.pin(x+.016,.386,-.049,.022,.004,boot,'x','body',20)
 s.box(x+.017,.414,-.049,.008,.009,.041,metal,.002)
 s.pin(x+.003,.250,-.078,.014,.006,metal,'x','body',8)
 s.pin(x+.006,.250,-.078,.009,.002,graphite,'x')
 s.pin(x+.002,.067,-.051,.0045,.005,metal,'x','body',6)
 s.plate(0,h*.875,z+.001,w*.865,.043,.007,graphite)
 s.facet([-w*.25,h*.821,z+.001],[w*.25,h*.821,z+.001],[w*.425,h*.845,z+.001],[-w*.425,h*.845,z+.001],graphite)
 s.label('Growatt',0,h*.883,z+.002,.103,.016)
 s.box(0,h*.845,z+.002,.090,.003,.001,0x83ce63)
 for(let i=-2;i<=2;i++)s.pin(-.086+i*.011,h*.845,z+.002,.002,.001,0xffffff,'z','led',8)
 for(const u of [.067,.100])s.pin(u,h*.845,z+.002,.005,.001,metal)
}
