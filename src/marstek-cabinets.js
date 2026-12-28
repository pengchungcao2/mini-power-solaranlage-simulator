// Marstek enclosures, front +Z. Heights include the foot allowance made by
// batteryModel. Connector centres follow the manuals' views, not CAD datums.
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'

const shell=0x535559,edge=0x626568,black=0x16171b,glass=0x1b1b20

function pair(s,i,x,y,z,vertical=true){
 for(const a of twice)s.pvJack(x+(vertical?0:a*.013),y+(vertical?a*.013:0),z,a,false)
 s.anchor('pv'+i,x,y,z)
 if(!i)s.anchor('pv',x,y,z)
}
function rear(s,x,y,z,r,grid=false){
 s.pin(x,y,z-.002,r,.005,edge,'z','body',8)
 s.pin(x,y,z-.008,r*.85,.010,boot)
 s.pin(x,y,z-.013,r*.65,.001,grid?0x08090a:ink)
 if(grid){
  for(const a of [-1,0,1])s.pin(x+a*.005,y+(a?.003:-.005),z-.014,.0015,.002,rim)
  s.anchor('ac',x,y,z-.014)
 }
}
function indicators(s,w,y,z){
 s.plate(0,y,z,w*.204,.0026,.0013,0xe6f5ff,0,'led')
 for(const a of twice){
  for(let i=0;i<3;i++){
   const x=a*w*(.129+i*.033)
   s.button(x,y,z,.0037,0)
   s.box(x,y-.007,z,.006,.0007,.0004,rim)
  }
 }
 s.pin(0,y,z,.005,.001,metal)
 s.pin(0,y,z+.0008,.003,.001,0xffffff,'z','led')
}
function fascia(s,w,h,d,r){
 const z=d/2
 s.plate(0,h/2,z-.0005,w,h,r,black,0,'body')
 s.plate(0,h/2,z,w-.003,h-.003,r,glass)
}

// VENUS A / MST-E2.0ST, specification sheet p. 2. In a rear view
// Backup, Grid, Ethernet and PV1–4 read from positive to negative X.
// VENUS D, installation guide "Product overview": separate left/right bays.
function lowVenus(s,key,w,h,d,stacked){
 const ext=key.endsWith('ext'),a=key.startsWith('venusa'),z=d/2,x=w/2
 const top=ext?0:a?.007:.014
 s.box(0,(h-top)/2,-.0005,w,h-top,d-.001,shell,.007)
 fascia(s,w,h,d,.007)
 for(const sign of twice)s.box(sign*(x-.008),h/2,z-.009,.014,h,.016,edge,.003)
 s.label('MARSTEK',0,h*(ext?.165:a?.182:.224),z+.0007,w*.195,.015,'#e7e8ea',0,0,{fit:true})
 if(ext){
  s.grip(w,h,d,h*(a?.18:.782),ink,0)
  if(!stacked)s.box(a?.139:.128,h+.007,0,.052,.016,.034,ink,.003)
  return
 }
 const y=h*(a?.835:.707)
 if(a)indicators(s,w,y,z+.0007)
 else{
  // VENUS D guide §§1.4–1.5. Grid, backup, battery, PV and Wi-Fi.
  s.plate(0,y,z+.0007,.126,.0026,.0013,0xe6f5ff,0,'led')
  for(const sign of twice)for(const u of [.081,.109])
   s.plate(sign*u,y,z+.0007,.014,.0026,.0013,0xe6f5ff,0,'led')
 }
 if(a)s.box(0,h*.653,z+.0002,w-.03,.0016,.0006,metal)
 if(a){
  s.grip(w,h,d,h*.111,ink,0)
  for(let i=0;i<16;i++)s.box(0,h-top/2-.0005,(i-7.5)*.011,w-.001,top+.001,.005,edge)
  for(const sign of twice)s.box(0,h-top/2-.0005,sign*.115,w-.001,top+.001,.051,edge)
  s.box(0,y,-z-.0005,w-.02,.052,.003,ink,.001)
  rear(s,.149,y,-z-.002,.022)
  rear(s,.078,y,-z-.002,.018,true)
  rear(s,.027,y,-z-.002,.014)
  for(let i=0;i<4;i++)pair(s,i,-.026-i*.043,y,-z-.013)
 }else{
  for(let i=0;i<28;i++)s.box(0,h-top/2-.0005,(i-13.5)*.009,w-.015,top+.001,.0035,edge)
  s.pin(x-.031,h-.003,z-.032,.017,.007,ink,'y')
  s.pin(x-.031,h+.0002,z-.032,.012,.001,metal,'y')
  s.grip(w,h,d,h*.67,ink,.038)
  const y=h*.456
  for(const side of twice)s.plate(side*(x+.0003),y,-.159,.062,.105,.005,ink,side,'body')
  for(let i=0;i<4;i++){
   const v=y+(1.5-i)*.024
   for(const a of twice)s.pvJack(x+.011,v,-.159+a*.013,a,'right')
   s.anchor('pv'+i,x+.011,v,-.159)
   if(!i)s.anchor('pv',x+.011,v,-.159)
  }
  s.jack(-x,y+.028,-.159,-1,.012,'ac')
  s.pin(-x-.005,y-.021,-.159,.021,.011,boot,'x')
  s.box(-x-.008,y,-.159,.012,.007,.041,edge)
  for(const sign of twice)s.pin(-.139+sign*.017,.001,-.159,.012,.005,boot,'y')
 }
}

// VENUS C / E 2.0, operation manual "Appearance". The 3.0 has a rounded
// face and split service bays. These storage systems have no PV inputs.
function wallVenus(s,key,w,h,d){
 const third=key==='venuse3',z=d/2,x=w/2,r=third?.035:.009
 const foot=third?.012:.025
 s.box(0,(h+foot)/2,.010,w,h-foot,d-.022,third?0x75777a:0x36373a,r)
 s.offset(0,foot,0,()=>fascia(s,w,h-foot,d,r))
 for(const side of twice)for(const end of twice){
  const u=side*w*.394,v=end*d*.297
  if(third)s.box(u,foot/2,v,.019,foot,.019,boot,.003)
  else{
   s.pin(u,.009,v,.009,.022,boot,'x')
   s.box(u,.021,v,.016,.013,.024,ink)
  }
 }
 s.box(0,h*.762,z+.0003,w-.004,.0016,.0008,third?rim:0x303038)
 indicators(s,w,h*.867,z+.0008)
 s.label('MARSTEK',0,h*.133,z+.0008,w*.204,.017,'#e2e4e6',0,0,{fit:true})
 s.offset(0,h*.614,-z,()=>s.fins(w*.83,h*.317,.025,38,0x353639))
 const y=h*.797
 s.plate(x+.0005,y,.007,d*.75,.154,.009,ink,1,'body')
 s.pin(x+.006,y+.044,-.022,.025,.013,boot,'x')
 s.box(x+.012,y+.066,-.022,.011,.008,.047,edge,.003)
 s.pin(x+.005,y+.049,.034,.010,.011,boot,'x')
 s.jack(x,y+.005,.035,1,.007)
 s.jack(x,y-.044,.035,1,.012,'ac')
 s.pin(x+.006,y-.046,-.034,.010,.012,ink,'x')
 s.pin(x+.009,y-.046,-.002,.005,.017,metal,'x')
 if(third){
  s.plate(-x-.0005,y,.006,.092,.146,.008,ink,-1,'body')
  s.plate(-x-.001,y+.029,.006,.085,.081,.006,shell,-1,'body')
  for(const sign of twice)s.jack(-x,y-.041,.006+sign*.019,-1,.008)
 }
}

function touch(s,x,y,z,w,h){
 s.plate(x,y,z,w,h,.005,0x070b0e)
 s.display(x,y+h*.212,z+.0007,w*.81,h*.245)
 for(const a of twice)for(let k=0;k<2;k++){
  const u=x+a*w*.212,v=y-h*(.034+k*.199)
  s.plate(u,v,z+.0005,w*.38,h*.17,.002,0x26323b)
  s.box(u,v,z+.0009,w*.198,.0016,.0003,k?rim:0x7ab8ba,0,'led')
 }
 for(let i=-1;i<2;i++)s.pin(x+i*w*.232,y-h*.39,z+.0004,.002,.001,metal)
}
// JUPITER C / E use a left-hand display and perforated column. The Plus
// uses the stackable, landscape enclosure with its own rear terminal strip.
function jupiter(s,key,w,h,d,stacked){
 const z=d/2,plus=key.includes('plus'),ext=key.endsWith('ext')
 if(plus){
  s.box(0,h/2,0,w,h,d,0x69696b,.010)
  s.grip(w,h,d,h*.811,ink,.007)
  for(const sign of twice)s.box(sign*(w/2+.001),h*.915,.007,.002,.004,d*.58,0x4abfc4)
  if(!ext)s.label('JUPITER C+',w*.361,h*.096,z+.001,.061,.009,'#b3b5b7',0,0,{fit:true})
  if(ext){
   if(!stacked)s.box(.167,h+.007,-.055,.046,.016,.035,ink,.003)
   return
  }
  touch(s,0,h*.5,z+.0006,.066,.122)
  const x=w*.383
  s.box(x,h*.5,-z-.001,.064,h-.019,.003,ink,.001)
  // Stagger the short perforations, keeping the terminal strip clear.
  for(let row=0;row<20;row++)for(let col=0;col<14;col++){
   const u=-.211+.025*col+.0125*(row%2),v=.021+.0093*row,r=-z-.0004
   s.facet([u,v,r],[u+.017,v,r],[u+.017,v-.003,r],[u,v-.003,r],0x383a3d)
  }
  rear(s,x,h*.882,-z-.003,.009)
  for(let j=0;j<4;j++)pair(s,j,x,h*.745-j*.026,-z-.014,false)
  rear(s,x,h*.234,-z-.003,.017,true)
  rear(s,x+.014,h*.098,-z-.003,.009)
  s.pin(x-.014,h*.098,-z-.005,.008,.006,metal)
  return
 }
 const light=key==='jupitere',rail=light?0x7e8186:0x414246,span=w*(light?.242:.315)
 const x=(span-w)/2
 s.box(0,h/2,.008,w,h,d-.018,rail,.014)
 s.plate(0,h/2,z-.0008,w,h,.013,black)
 s.plate(x,h/2,z-.0003,span,h-.002,.01,rail,0,'body')
 touch(s,x,h-.074,z+.0005,span*.835,.123)
 const gh=h-.153
 s.box(x,.01+gh/2,z,span*.856,gh,.001,ink)
 for(let j=0;j<15;j++)s.box(x+(j-7)*span*.056,.01+gh/2,z+.001,span*.032,gh,.002,rail)
 for(let j=1;j<gh/.007;j++)s.box(x,.01+j*.007,z+.001,span*.863,.0016,.0019,rail)
 s.label('MARSTEK',w*.371,h*.176,z+.0004,h*.196,.012,'#8e9095',0,-Math.PI/2,{fit:true})
 s.offset(0,.014,-z,()=>s.fins(w-.034,h-.117,.020,34,0x38393a))
 s.box(0,h-.051,-z+.007,w-.025,.082,.022,ink,.005)
 for(let i=0;i<4;i++)pair(s,i,-w*(.359-i*.127),h-.051,-z-.015)
 rear(s,w*.208,h-.06,-z-.004,.018,true)
 rear(s,w*.346,h-.039,-z-.004,.009)
 rear(s,w*.208,h-.025,-z-.004,.008)
 if(light)for(const sign of twice)for(const end of twice)
  s.pin(sign*w*.371,.003,end*d*.345,.013,.024,boot,'x')
}

export function marstekCabinet(s,key,w,h,d,stacked=false){
 if(key.startsWith('jupiter'))return jupiter(s,key,w,h,d,stacked)
 if(key==='venusc'||key.startsWith('venuse'))return wallVenus(s,key,w,h,d)
 lowVenus(s,key,w,h,d,stacked)
}
