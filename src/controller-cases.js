// Shared between the installed hubs and the loose catalogue models. The
// latter have only real exterior details, without game connector targets.
import {Shape} from 'three'
import {ink,boot,metal,rim,twice} from './lab-hardware-geometry.js'

const shell=0x9a9ba0,edge=0x4d5054,recess=0x111216

// Ace 1500 user manual §5.1. The side covers are omitted to show the
// two different connector banks. Four corner feet frame the bottom plug.
// https://www.akkuman.de/shop/mediafiles/PDF/Zendure/ACE_1500_manual.pdf#page=8
export function aceCase(s,w,h,d){
 const x=w/2-.009,z=d/2
 s.box(0,.049,0,2*x-.006,.094,d-.008,shell,.013)
 s.box(0,h-.008,0,w-.008,.008,d-.004,0x777a7e,.004)
 s.box(0,h-.0035,0,w,.007,d,0xb7b9ba,.003)
 s.label('ZENDURE',-.086,.053,z-.003,.062,.013,'#fff',0,0,{fit:true})
 s.label('SuperCharged',-.086,.042,z-.003,.044,.005,'#fff',0,0,{fit:true})
 for(const [dz,r,c] of [[.003,.0095,edge],[.0024,.008,boot],[.002,.007,shell]])
  s.pin(.102,.051,z-dz,r,.001,c,'z','body',28)
 for(let i=0;i<8;i++){
  const a=i*Math.PI/4
  s.pin(.102+.008*Math.cos(a),.051+.008*Math.sin(a),z-.0018,.00065,.0006,0x75bac3)
 }
 for(const a of twice){
  for(const b of twice){
   s.box(a*.114,.001,b*.084,.047,.002,.006,boot)
   s.box(a*.135,.001,b*.066,.006,.002,.037,boot)
  }
  s.box(a*(x-.002),.067,0,.005,.053,.155,ink,.002)
  for(let i=0;i<5;i++){
   s.box(a*(x-.002),.013+i*.0057,0,.003,.0038,.154,boot)
   s.box(a*(x-.002),.011+i*.0057,0,.004,.001,.154,metal)
  }
 }
 const socket=(a,y,v,r,c,level=0,n=20)=>s.pin(a*(x+.001+level*.00065),y,-a*v,r,.0008,c,'x','body',n)
 const slot=(a,y,v,W,H,c,level=0)=>s.box(a*(x+.0009+level*.00065),y,-a*v,.0009,H,W,c)
 for(const v of [-.013,.033]){
  slot(-1,.067,v,.045,.047,edge)
  socket(-1,.067,v,.021,boot,1)
  socket(-1,.067,v,.018,0x404249,2)
  for(const b of twice){
   socket(-1,.067+b*.0067,v+b*.0067,.0025,recess,3,12)
   slot(-1,.067+b*.012,v-b*.012,.004,.003,rim,3)
  }
 }
 socket(-1,.079,-.055,.011,edge)
 socket(-1,.079,-.055,.005,boot,1)
 slot(-1,.055,-.055,.03,.021,edge)
 slot(-1,.055,-.055,.026,.016,boot,1)
 for(const b of [-1,0,1])slot(-1,b?.055:.051,-.055+b*.007,.0015,.005,rim,2)
 socket(-1,.067,.067,.0055,metal)
 slot(1,.083,-.052,.011,.0035,boot,1)
 slot(1,.067,-.052,.015,.006,boot,1)
 slot(1,.066,-.052,.012,.002,0x4577aa,2)
 slot(1,.051,-.052,.016,.009,0xf5a523,1)
 for(const b of twice)socket(1,.051,-.052+.004*b,.0026,boot,2)
 slot(1,.067,0,.042,.042,edge)
 socket(1,.067,0,.016,boot,1)
 socket(1,.067,0,.013,metal,2)
 for(const a of twice)for(const b of twice)socket(1,.067+.006*a,.006*b,.0033,boot,3)
 socket(1,.067,.042,.008,rim,1,6)
 socket(1,.067,.042,.004,boot,2,6)
 s.box(.106,.002,0,.047,.002,.049,edge,.001)
 s.pin(.106,.001,0,.017,.0018,boot,'y','body',20)
 for(const a of twice)for(const b of twice)s.pin(.106+.006*b,.0004,.006*a,.003,.0008,metal,'y')
}
function screw(s,x,y,z,axis){
 s.pin(x,y,z,.0037,.0014,0x353639,axis)
 s.pin(x,y,z,.0019,.0016,boot,axis,'body',6)
}
function gland(s,x,z,h,r,pale=false){
 const nut=pale?0xd4d8da:ink,neck=pale?0xadb3b8:boot
 s.pin(x,h*.87,z,r,h*.28,nut,'y','body',8)
 s.pin(x,h*.6,z,r*.8,h*.32,neck,'y')
 s.pin(x,h*.33,z,r*.93,h*.44,nut,'y','body',10)
 s.pin(x,h*.07,z,r*.78,h*.14,neck,'y')
 s.pin(x,.0004,z,r*.54,.0008,metal,'y')
 s.pin(x,.0003,z,r*.48,.0006,recess,'y')
}

// HiBox-63T-G3 quick guide §3. Housing 535 × 490 × 153 mm, including
// the door locks and lower bracket the drawing shows 556 × 550 × 170 mm.
// https://www.hoymiles.com/eu/products/hibox-63t-g3.html
// https://cdn.estg.eu/p/8/5/f/d/85fd76bc2e6ba19e7de3b27d2d5dca7bc0ef47b1_Hoymiles_HiBox_63T_G3_Quick_Installation_Guide.pdf#page=3
export function hiBoxCase(s,w,h,d){
 const x=w/2,z=d/2,base=.060,mid=base+h/2,front=0x8c8d90,mark=0xbebfc0
 s.box(0,mid,-.014,w-.002,h-.002,d-.028,0x97989b,.014)
 s.box(0,mid,z-.027,w-.007,h-.006,.003,edge)
 s.box(0,mid,z-.0135,w,h,.025,front,.012)
 s.pin(0,mid,z-.0008,.050,.0004,mark,'z','body',48)
 s.pin(0,mid,z-.0005,.047,.0003,front,'z','body',48)
 for(const a of twice)s.box(a*.016,mid,z-.00025,.008,.050,.0005,mark)
 s.box(.003,mid,z-.00025,.020,.008,.0005,mark)
 // Two latches and the recessed red button are on the right cheek.
 for(const a of twice){
  const y=mid+a*.106
  s.box(x+.004,y,z-.037,.010,.030,.070,rim,.004)
  s.box(x+.012,y,z-.056,.015,.031,.034,0xb7bdc1,.004)
  s.pin(x+.020,y,z-.056,.010,.002,metal,'x')
  s.pin(x+.0205,y,z-.056,.004,.001,edge,'x','body',6)
  s.box(-x+.003,y,z-.022,.006,.053,.024,metal,.002)
 }
 const stop=base+h-.067
 s.plate(x,stop,-.015,.090,.085,.003,edge,1,'body')
 s.plate(x+.0005,stop,-.015,.081,.077,.003,0x76777a,1,'body')
 s.pin(x+.002,stop,-.015,.014,.004,boot,'x')
 s.pin(x+.007,stop,-.015,.012,.008,0xb7352b,'x','body',24)
 for(const [i,u] of [-.190,-.121,-.051,.028,.123,.192].entries()){
  const large=i>=2&&i<=4,len=large?.049:.035
  s.offset(0,base-len,0,()=>gland(s,u,-.014,len,large?.029:.024))
 }
 s.box(0,base+h-.066,-z-.003,.121,.048,.006,metal,.002)
 s.box(0,.044,-z-.008,.061,.088,.016,metal,.002)
 s.box(0,.015,-z-.0165,.010,.018,.001,edge,.001)
}

// SmartGuard closed maintenance door. Figures 2-7 (S0) and 2-8 (T0)
// show different hinge counts and different staggered inlet spacing.
// https://solar.huawei.com/dam/asset/view/ea2b1ce121084d158340a12b60ba8e11.pdf#page=25
// https://www.maxsel.de/wp-content/uploads/2024/09/User-Manual-HUAWEI-SmartGuard-63-T0.pdf#page=30
// https://solar.huawei.com/dam/asset/view/a28b63d6366740f084c22a92e2c84b05.pdf#page=27
export function smartGuardCase(s,w,h,d,three){
 const x=w/2,z=d/2,base=.046,top=h-.027,mid=(top+base)/2
 const white=0xe7e9e9,back=0xd0d4d7,side=x-.023
 s.box(0,mid,-.011,2*side,top-base,d-.043,back,.029)
 // The door has a broad corner radius even though the flange is thin.
 const door=new Shape(),r=three?.046:.042,low=.012
 door.moveTo(-x+r,low)
 door.lineTo(x-r,low);door.quadraticCurveTo(x,low,x,low+r)
 door.lineTo(x,h-r);door.quadraticCurveTo(x,h,x-r,h)
 door.lineTo(-x+r,h);door.quadraticCurveTo(-x,h,-x,h-r)
 door.lineTo(-x,low+r);door.quadraticCurveTo(-x,low,-x+r,low)
 door.closePath()
 s.casting(door,z-.033,.004,0xa9aeb1)
 s.casting(door,z-.029,.0287,white)
 for(const f of three?[.20,.50,.80]:[.22,.78]){
  const y=h*f
  s.box(-side-.005,y,z-.044,.014,.049,.026,back,.003)
  s.pin(-side-.010,y,z-.034,.006,.052,metal,'y')
 }
 s.pin(side+.006,mid,z-.050,.015,.013,rim,'x','body',24)
 s.pin(side+.013,mid,z-.050,.011,.003,white,'x','body',24)
 s.box(side+.015,mid,z-.050,.001,.012,.003,edge)
 screw(s,side+.0006,base+.048,z-.056,'x')
 s.box(0,top-.036,-z+.0055,.33*w,.030,.009,metal,.002)
 for(const a of twice){
  s.pin(a*.118*w,top-.036,-z+.00075,.005,.0015,edge)
  s.box(a*(side-.042),base+.006,-z+.0055,.043,.066,.009,rim,.002)
  s.box(a*(side-.042),base-.018,-z+.004,.010,.018,.008,edge)
 }
 const rows=three?[[-.34,-.18,.05,.29],[-.27,-.06,.17]]:[[-.285,-.095,.095,.285],[-.19,0,.19]]
 for(const [row,positions] of rows.entries())for(const [i,u] of positions.entries()){
  const radius=three?(i?.027:.021):.022
  gland(s,u*w,row?-.045:.010,base,radius,true)
 }
 s.pin(.31*w,base-.002,-.045,.007,.004,metal,'y')
}

// Recessed CEE covers. The open well is bounded by the side rails of
// the cabinet, with the rim and hinge flush with its outside envelope.
function cover(s,side,x,y,z,c,tone){
 const a=side
 s.box(a*(x-.018),y,z,.001,.137,.111,recess)
 for(const sign of twice){
  s.box(a*(x-.01),y+.070*sign,z,.020,.008,.122,tone,.001)
  s.box(a*(x-.01),y,z+.058*sign,.020,.135,.006,tone,.001)
  for(const end of twice)screw(s,a*(x-.0008),y+.070*sign,z+.053*end,'x')
 }
 s.pin(a*(x-.013),y,z,.047,.010,boot,'x','body',24)
 s.pin(a*(x-.0065),y,z,.041,.009,c,'x','body',24)
 s.pin(a*(x-.002),y,z,.037,.003,c,'x','body',24)
 s.box(a*(x-.009),y+.041,z,.017,.014,.047,c,.003)
 s.box(a*(x-.005),y-.041,z,.010,.018,.024,c,.003)
}

// AE100 user guide §§2, 5, 9. Two gland nuts at the same end in the
// bottom view, a slot on the rear and a six-window status row.
// https://cdn.solarpowersupply.eu/files/AE100_EN_UG-20251002.pdf
export function dockCase(s,w,h,d,installed=false){
 const x=w/2,z=d/2,base=.038,top=h-.021,H=top-base,split=base+H*.278
 const cy=base+H*.703
 s.box(0,base+H/2,-.006,w-.036,H,d-.012,ink,.004)
 s.box(0,(base+split)/2,z-.007,w-.004,split-base,.014,0x151619,.002,'glass')
 s.box(0,(split+top)/2,z-.007,w-.004,top-split-.001,.014,0x8e8f92,.002)
 for(const a of twice){
  const u=a*(x-.009)
  s.box(u,(cy-.073+base)/2,-.008,.018,cy-.073-base,d-.019,ink,.002)
  s.box(u,(cy+.073+top)/2,-.008,.018,top-cy-.073,d-.019,ink,.002)
  for(const b of twice)s.box(u,cy,b*.069-.008,.018,.146,.019,ink,.001)
  cover(s,a,x,cy,-.008,a>0?0x9d3036:0x264f89,ink)
  s.box(-x+.003,base+H*(.12+(a+1)*.36),z-.025,.006,.026,.014,edge,.001)
 }
 s.pin(.151,top+.009,-.023,.035,.018,boot,'y','body',32)
 s.pin(.151,h-.0015,-.023,.032,.003,0x313236,'y','body',32)
 s.box(.151,h-.0002,-.023,.0012,.0004,.057,boot)
 s.label('ANKER',0,base+H*.737,z+.0005,.100,.026,'#f5f5f5',0,0,{fit:true})
 s.label('S O L I X',0,base+H*.645,z+.0005,.095,.017,'#f5f5f5',0,0,{fit:true})
 for(let i=0;i<6;i++){
  const u=(i-2.5)*.053
  s.plate(u,base+.023,z+.0005,.023,.005,.002,boot)
  s.plate(u,base+.023,z+.0007,.020,.0025,.001,0x55bffc,0,'led')
 }
 // The interactive control strip occupies the lower panel in the game.
 const keyY=installed?base+.011:base+.05
 s.pin(0,keyY,z+.0004,.008,.0008,edge)
 s.pin(0,keyY,z+.0006,.0065,.0008,boot)
 s.pin(0,keyY-.011,z+.0009,.0015,.0004,0x95c6ee,'z','led')
 gland(s,.137,-.054,base,.024)
 gland(s,.137,.022,base,.019)
 s.box(0,top-.011,-z+.0003,.116,.010,.0006,metal)
 s.box(0,top-.011,-z+.0002,.095,.004,.0004,boot)
 s.box(-.055,base-.001,.022,.193,.002,.083,edge,.001)
 for(const b of twice)for(const u of [-.137,-.111,-.085,-.026,0,.026])screw(s,u,base-.002,.022+b*.034,'y')
}

// https://manuals.ecoflow.com/eu/product/stream-gateway?lang=en_US
// Brushed front, narrow end cheeks, side button and two bottom glands.
export function gatewayCase(s,w,h,d,installed=false){
 const x=w/2,z=d/2,base=.035,y=(h+base)/2,H=h-base
 s.box(-.006,y,-.008,w-.026,H,d-.016,0x3e4043,.004)
 s.box(-.006,y+.007,z-.011,w-.030,H-.014,.022,0xb6b7b9,.003)
 s.facet([-x+.009,base,z-.009],[x-.021,base,z-.009],[x-.021,base+.015,z],[-x+.009,base+.015,z],0x64666a)
 for(const a of twice)s.box(a*(x-.009)-.006,y,z-.015,.006,H,.017,ink,.001)
 s.pin(x-.0115,y,-.006,.015,.017,boot,'x','body',24)
 s.pin(x-.002,y,-.006,.016,.004,0x87898b,'x','body',24)
 s.label('ECOFLOW',-w*.342,installed?h*.489:base+.046,z+.0001,.071,.013,'#585a5c',0,0,{fit:true})
 for(const u of [.071,.13])gland(s,u,-.008,base,.026)
 for(const sign of twice){
  s.box(sign*.117,h-.027,-z+.001,.053,.019,.002,metal,.001)
  s.box(sign*.117,h-.026,-z+.0005,.031,.006,.001,boot)
  for(const t of twice)screw(s,sign*.15,y+t*.085,-z+.001,'z')
 }
}

// Zendure PowerHub ZDC2506-1 / -3 user manual §§3, 5.1, 5.3.
// https://media.s-bol.com/glxBKE854YJG/original.pdf#page=6
export function powerHub(s,w,h,d,three){
 const x=w/2,z=d/2,base=.041,top=h-.014,H=top-base,cy=top-.104
 s.box(0,base+H/2,-.004,w-.036,H,d-.017,shell,.012)
 for(const a of twice){
  const u=a*(x-.009)
  if(a<0||three){
   s.box(u,(base+cy-.073)/2,-.005,.018,cy-.073-base,d-.019,shell,.003)
   s.box(u,(top+cy+.073)/2,-.005,.018,top-cy-.073,d-.019,shell,.003)
   for(const b of twice)s.box(u,cy,b*.069-.005,.018,.146,.017,shell,.001)
   cover(s,a,x,cy,-.005,a<0?0x1e4990:0xc52c39,shell)
  }else s.box(u,base+H/2,-.005,.018,H,d-.019,shell,.004)
  s.box(a*(x-.001),base+.161,z-.028,.002,.083,.012,edge,.001)
  s.box(a*.193,top-.016,-z+.0025,.023,.032,.005,edge,.001)
  s.box(a*.193,top-.012,-z+.001,.009,.017,.002,boot)
 }
 s.box(0,base+.123,z-.009,w-.005,.246,.018,0xb0b1b8,.008)
 s.box(0,top-.043,z-.009,w-.005,.086,.018,0x171719,.008,'glass')
 s.pin(-.147,h-.007,-.009,.023,.014,0x28292e,'y','body',28)
 s.label('ZENDURE',-.186,top-.052,z+.0009,.067,.012,'#eeeeef',0,0,{fit:true})
 s.label('∞',-.186,top-.031,z+.0009,.034,.027,'#eeeeef',0,0,{fit:true})
 s.label('POWERHUB',0,base+.023,z+.0009,.050,.007,'#eeeeef',0,0,{fit:true})
 for(const [i,t] of ['IoT','SolarFlow A','SolarFlow B','SolarFlow C','EV Charger','PowerHub'].entries()){
  const u=-.092+.052*i,y=top-.034,r=i===5?.008:i===0?.006:.004
  s.pin(u,y,z+.0005,r+.001,.001,edge)
  s.pin(u,y,z+.0008,r,.0008,0x00d7a2,'z','body',20)
  s.pin(u,y,z+.001,r*.66,.001,boot)
  s.label(t,u,top-.056,z+.0009,t==='IoT'?.011:.032,.005,'#ededed',0,0,{fit:true})
 }
 for(const u of [-.063,-.022])gland(s,u,0,.027,.016)
 for(const u of [.042,.116,.19])gland(s,u,0,base,.031)
 s.box(0,base+.011,-z+.002,.075,.042,.004,edge,.001)
 s.box(0,base-.003,-z+.001,.039,.006,.002,boot)
}
