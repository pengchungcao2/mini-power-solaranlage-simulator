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
 s.plate(0,y,z,w*.235,.0026,.0013,0xe6f5ff,0,'led')
 for(const a of twice)for(let i=0;i<3;i++)
  s.plate(a*w*(.15+i*.041),y,z,w*.018,.002,.001,0xd3e0ee,0,'led')
}
// Only the visual mating surfaces are modelled. No new player cable endpoints.
function stackingSeat(s,x,z,h,open){
 s.box(x,0,z,.042,.0002,.064,boot)
 s.box(x,-.0001,z,.032,.00015,.050,ink)
 for(const a of twice){
  s.pin(x,-.0002,z+a*.012,.007,.0001,metal,'y')
  s.pin(x,-.0003,z+a*.012,.004,.0001,black,'y')
 }
 if(!open)return
 s.box(x,h+.002,z,.043,.005,.067,boot,.002)
 s.box(x,h+.008,z,.036,.012,.057,black,.003)
 for(const a of twice){
  s.pin(x,h+.014,z+a*.012,.008,.002,edge,'y')
  s.pin(x,h+.0145,z+a*.012,.005,.0011,ink,'y')
 }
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
 const top=ext?0:a?.007:.014,front=a||ext?0:.0325
 s.box(0,(h-top)/2,front-.0005,w,h-top,d-.001-front*2,shell,.007)
 fascia(s,w,h,d,.007)
 for(const sign of twice)s.box(sign*(x-.008),h/2,z-.009,.014,h,.016,edge,.003)
 if(a)s.label('MARSTEK',0,h*(ext?.165:.182),z+.0007,w*.195,.015,'#e7e8ea',0,0,{fit:true})
 stackingSeat(s,a?.139:.128,front,h,ext&&!stacked)
 if(ext){
  s.grip(w,h,d,h*(a?.18:.782),ink,0)
  if(!a&&!stacked)for(const side of twice)for(const end of twice){
   s.pin(side*.209,h,end*.126,.020,.001,shell,'y')
   s.pin(side*.209,h+.0005,end*.126,.017,.0005,ink,'y')
   s.pin(side*.209,h+.0008,end*.126,.014,.0003,edge,'y')
  }
  return
 }
 const y=h*(a?.835:.707)
 if(a)indicators(s,w*1.52,y,z+.0007)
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
  s.box(.149,y,-z-.007,.049,.043,.011,boot,.004)
  s.box(.149,y+.021,-z-.013,.038,.006,.008,edge,.002)
  s.box(.149,y-.021,-z-.013,.018,.004,.005,edge,.002)
  rear(s,.078,y,-z-.002,.018,true)
  rear(s,.027,y,-z-.002,.014)
  s.box(.027,y,-z-.016,.014,.011,.002,black)
  s.box(.027,y+.005,-z-.016,.005,.004,.002,black)
  for(let i=0;i<4;i++)pair(s,i,-.026-i*.043,y,-z-.013)
 }else{
  // Front section overhangs the narrower, finned I/O block (guide §1.3).
  const bay=.202
  s.box(0,h*.46,-.159,bay*2,h*.92,.067,shell,.005)
  for(let i=0;i<35;i++)s.box((i-17)*.009,h*.95,-.159,.004,h*.1,.063,edge)
  for(let i=0;i<28;i++)s.box(0,h-top/2-.0005,.008+(i-13.5)*.009,w-.015,top+.001,.0035,edge)
  s.box(0,h-top*.5,z-.030,w-.015,top,.061,shell,.006)
  s.label('MARSTEK',-.161,h+.0003,z-.032,.112,.016,'#242527',-Math.PI/2,0,{fit:true})
  s.pin(x-.031,h-.0035,z-.032,.017,.007,ink,'y')
  s.pin(x-.031,h,z-.032,.012,.0005,metal,'y')
  s.grip(w,h,.320,h*.67,ink,.038)
  const y=h*.456
  for(const side of twice)s.plate(side*(bay+.0003),y,-.159,.062,.105,.005,ink,side,'body')
  for(let i=0;i<4;i++){
   const v=y+(1.5-i)*.024
   for(const a of twice){
    s.pin(bay+.011,v,-.159+a*.013,.008,.024,ink,'x')
    s.pvJack(bay+.032,v,-.159+a*.013,a,'right')
   }
   s.anchor('pv'+i,bay+.032,v,-.159)
   if(!i)s.anchor('pv',bay+.032,v,-.159)
  }
  s.jack(-bay,y+.028,-.159,-1,.012,'ac')
  s.box(-bay-.005,y-.021,-.159,.011,.045,.045,boot,.003)
  s.box(-bay-.008,y,-.159,.012,.007,.041,edge)
  // Both communications ports have keyed RJ45 openings inside round boots.
  for(const sign of twice){
   const u=-.139+sign*.017
   s.pin(u,h*.92,-.159,.014,.002,boot,'y')
   s.pin(u,h*.92+.001,-.159,.010,.0015,edge,'y')
   s.box(u,h*.92+.002,-.159,.014,.001,.010,black)
   s.pin(u,0,-.159,.014,.0003,boot,'y')
   s.box(u,-.0002,-.159,.014,.0002,.010,black)
  }
 }
}

// VENUS C / E 2.0 §2.4 and E 3.0 §§1.4–1.5. The E 3.0 has two
// separate service bays. The AC cable takes off from the right one.
function wallVenus(s,key,w,h,d){
 const third=key==='venuse3',wheels=key==='venuse2',z=d/2,x=w/2,r=third?.035:.009
 const foot=wheels?.039:.015
 s.box(0,(h+foot)/2,.010,w,h-foot,d-.022,third?0x75777a:0x36373a,r)
 s.offset(0,foot,0,()=>fascia(s,w,h-foot,d,r))
 for(const side of twice)for(const end of twice){
  const u=side*w*.394,v=end*d*.297
  if(wheels){
   s.pin(u,.014,v,.014,.022,boot,'x','body',16)
   s.pin(u,.014,v,.006,.026,metal,'x')
   s.box(u,.031,v,.023,.016,.026,ink,.002)
   s.box(u,.037,v,.035,.005,.033,edge,.001)
  }else{
   s.box(u,foot/2,v,.019,foot,.019,boot,.003)
   s.box(u,foot-.002,v,.024,.004,.024,ink,.001)
  }
 }
 s.box(0,h*.762,z+.0003,w-.004,.0016,.0008,third?rim:0x303038)
 indicators(s,w,h*.867,z+.0008)
 s.label('MARSTEK',0,h*.133,z+.0008,w*.204,.017,'#e2e4e6',0,0,{fit:true})
 const push=(side,y,t)=>{
  s.pin(side*(x+.004),y,t,.014,.009,metal,'x')
  s.pin(side*(x+.008),y,t,.012,.003,boot,'x')
  s.pin(side*(x+.009),y,t,.009,.002,edge,'x')
 }
 const screws=(side,y,t,sy,sz)=>{
  for(const a of twice)for(const b of twice)
   s.pin(side*(x+.001),y+a*sy,t+b*sz,.0026,.002,metal,'x','body',8)
 }
 const y=h*.797
 if(third){
  s.box(0,h*.738,-z+.011,w-.079,h*.322,.022,ink,.005)
  s.offset(0,h*.584,-z-.0005,()=>s.fins(w-.091,h*.303,.003,42,0x44464a))
  s.box(0,h*.346,-z+.011,w-.079,h*.455,.022,0x525458,.006)
  for(const sign of twice){
   s.box(sign*.17,h*.113,-z,.023,.009,.008,ink,.002)
   s.plate(sign*(x+.0005),y,.006,.108,.166,.008,ink,sign,'body')
   s.plate(sign*(x+.0009),y-.043,.006,.094,.061,.006,shell,sign,'body')
   screws(sign,y+.034,.006,.035,.033)
  }
  push(-1,y+.051,.006)
  for(const sign of twice){
   const t=.006+sign*.024
   s.pin(-x-.004,y+.019,t,.014,.009,edge,'x','body',6)
   s.pin(-x-.009,y+.019,t,.011,.006,boot,'x')
   s.box(-x-.012,y+.019,t,.001,.010,.014,black)
  }
  s.jack(x,y+.034,.032,1,.012,'ac')
  s.box(x+.004,y+.034,-.016,.009,.064,.048,shell,.003)
  s.pin(x+.009,y+.034,-.016,.020,.003,ink,'x')
  for(const sign of twice)s.pin(x+.011,y+.034,-.016+sign*.0095,.003,.002,black,'x')
  return
 }
 s.offset(0,.045,-z,()=>s.fins(w-.063,h-.084,.025,38,0x353639))
 s.plate(x+.0005,y,-.014,.146,.154,.009,ink,1,'body')
 screws(1,y,-.014,.067,.062)
 push(1,y+.044,.026)
 s.pin(x+.005,y+.044,-.004,.006,.011,metal,'x','body',6)
 s.pin(x+.006,y+.022,-.048,.025,.013,boot,'x')
 s.box(x+.012,y+.047,-.048,.011,.007,.036,edge,.003)
 s.box(x+.014,y+.022,-.048,.008,.053,.020,edge,.003)
 s.pin(x+.004,y+.003,.026,.012,.008,edge,'x','body',8)
 s.pin(x+.010,y+.003,.026,.009,.006,boot,'x')
 for(const a of twice)for(const b of twice)s.pin(x+.013,y+.003+a*.003,.026+b*.003,.001,.001,metal,'x')
 s.jack(x,y-.044,.026,1,.012,'ac')
 s.pin(x+.006,y-.046,-.048,.011,.012,edge,'x','body',6)
 s.pin(x+.012,y-.046,-.048,.0085,.002,boot,'x')
 s.pin(x+.009,y-.046,-.012,.006,.017,metal,'x')
 s.pin(x+.016,y-.015,-.012,.003,.067,boot,'y')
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
  stackingSeat(s,.167,-.055,h,ext&&!stacked)
  if(!ext)s.label('JUPITER C+',w*.361,h*.096,z+.001,.061,.009,'#b3b5b7',0,0,{fit:true})
  if(ext){
   s.grip(w,h,d,h*.811,ink,0)
   return
  }
  // The head has a low folded mounting plate on each end, not the
  // expansion module's high carrying slot (MST-HIE2.5-800 §2.4).
  for(const sign of twice){
   s.box(sign*(w/2+.0005),.019,0,.0015,.038,.102,edge,.001)
   for(const a of twice)for(const y of [.010,.030])
    s.pin(sign*(w/2+.001),y,a*.057,.003,.002,metal,'x','body',8)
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
  s.pin(x,h*.882,-z-.017,.003,.005,metal)
  for(let j=0;j<4;j++)pair(s,j,x,h*.745-j*.026,-z-.014,false)
  rear(s,x,h*.234,-z-.003,.017,true)
  rear(s,x+.014,h*.098,-z-.003,.009)
  for(const a of twice)for(const b of twice)
   s.pin(x+.014+a*.003,h*.098+b*.003,-z-.017,.001,.002,metal)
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
 const floor=light?.067:.014
 s.offset(0,floor,-z,()=>s.fins(w-(light?.101:.034),h-.103-floor,.020,34,0x38393a))
 if(light){
  s.box(0,.016,-z+.006,w-.035,.027,.016,rail,.003)
  for(const sign of twice)s.box(sign*(w/2-.022),h/2,-z+.006,.026,h-.015,.017,rail,.003)
 }
 s.box(0,h-.051,-z+.007,w-.025,.082,.022,ink,.005)
 for(let i=0;i<4;i++)pair(s,i,-w*(.359-i*.127),h-.051,-z-.015)
 rear(s,w*.208,h-.06,-z-.004,.018,true)
 rear(s,w*.346,h-.039,-z-.004,.009)
 s.pin(w*.346,h-.039,-z-.018,.0065,.002,metal)
 s.pin(w*.346,h-.039,-z-.019,.005,.002,0x344c49)
 rear(s,w*.208,h-.025,-z-.004,.008)
 for(const a of twice)for(const b of twice)
  s.pin(w*.208+a*.0024,h-.025+b*.0024,-z-.018,.001,.001,metal)
 if(light)for(const sign of twice)for(const end of twice){
  const u=sign*w*.371,v=end*d*.345
  s.pin(u,-.025,v,.013,.024,boot,'x','body',16)
  s.pin(u,-.025,v,.005,.026,metal,'x')
  s.box(u,-.003,v,.035,.006,.034,ink,.002)
  s.box(u,-.010,v,.020,.013,.020,metal,.002)
 }
}

export function marstekCabinet(s,key,w,h,d,stacked=false){
 if(key.startsWith('jupiter'))return jupiter(s,key,w,h,d,stacked)
 if(key==='venusc'||key.startsWith('venuse'))return wallVenus(s,key,w,h,d)
 lowVenus(s,key,w,h,d,stacked)
}
