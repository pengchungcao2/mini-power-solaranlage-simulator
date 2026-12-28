// Felicitysolar user guides §3.4.2 (enclosure), §4.3 (terminal blocks),
// Appendix I (outer dimensions). The switch and grip measurements are
// scaled from the drawings. +Z is the front, +X the cabinet's right side.
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'
import {Shape} from 'three'

const shell=0xececed,edge=0xd6d7d9,alloy=0x9ca0a3,orange=0xe66621
const panel=0x16181a,signal=0xc6ffa7,red=0xc8412e,coal=0x393e43
function badge(s,x,y,z,ess=false){
 const r=ess?.014:.012
 s.pin(x,y,z,r,.0007,orange,'z','body',24)
 s.label('F',x,y,z+.0005,.014,.017,'#fff',0,0,{fit:true})
 s.label(ess?'FelicityESS':'Felicitysolar',x+.054,y,z+.00055,.088,.017,'#696a68',0,0,{fit:true})
}
function grip(s,x,y,z,vertical=false){
 const dir=Math.sign(x),w=vertical?.042:.111,h=vertical?.105:.043
 s.plate(x,y,z,w,h,.006,alloy,dir,'body')
 s.plate(x+dir*.0005,y,z,w-.006,h-.006,.005,0x444649,dir,'body')
 s.plate(x+dir*.0007,y+.004,z,w-.010,h-.014,.004,0x212327,dir,'body')
 s.box(x+.001*dir,y-h/2+.005,z,.0019,.006,w-.012,rim)
}
function button(s,x,y,z){
 s.pin(x,y,z,.011,.003,metal,'x','body',16)
 s.pin(x+.002*Math.sign(x),y,z,.0087,.002,boot,'x','body',16)
 s.pin(x+.003*Math.sign(x),y,z,.004,.001,signal,'x','led')
}
function breaker(s,x,y,z){
 const a=Math.sign(x)
 s.plate(x,y,z,.063,.078,.006,ink,a,'body')
 s.box(x+a*.001,y,z,.003,.071,.056,alloy,.001)
 for(const i of twice){
  s.box(x+a*.003,y,z+i*.011,.003,.059,.020,shell)
  s.box(x+a*.005,y,z+i*.011,.002,.023,.014,ink)
 }
 s.box(x+a*.006,y+.006,z,.003,.011,.036,0x353c47,.001)
}
function lcd(s,w,h,z,drop){
 const r=w*(drop?.121:.159),y=h*(drop?.803:.765)
 if(drop){
  s.facet([-.934*r,y-.32*r,z+.0014],[-.35*r,y-1.72*r,z+.0014],[.35*r,y-1.72*r,z+.0014],[.934*r,y-.32*r,z+.0014],panel,'glass')
  s.pin(0,y-r*1.62,z+.0008,r*.364,.001,panel,'z','glass',24)
 }
 s.pin(0,y,z+.00075,r,.0015,0x50724c,'z','glass',48)
 s.pin(0,y,z+.002,r-.002,.0016,panel,'z','glass',48)
 s.plate(0,y,z+.0029,r*.746,r*.402,.0018,0x42504d)
 s.display(0,y,z+.0033,r*.652,r*.315)
 const v=y+(drop?-.5:.47)*r
 for(const a of twice){
  const p=[[a*.001,v-.003,z+.003],[a*.002,v+.002,z+.003],[a*.017,v+.006,z+.003],[a*.009,v-.002,z+.003]]
  s.facet(...(a<0?p:p.reverse()),0x64b755,'led')
 }
}
// FLA48206WG1-EU and FLA48230-EU, figure 4-1. On the taller
// FLA48280-EU the status window is on the lid, ahead of the terminal bay.
function topPanel(s,w,h,d,plain){
 const z=-d*.242,t=h-.017,depth=d*.435
 const opening=w*.571
 // Actual pocket with the back edge open for the leads.
 s.box(0,t/2,-.008,w-.016,t,d-.016,edge,.012)
 s.box(0,h-.0085,depth/2-.008,w-.016,.017,d-depth-.018,shell,.004)
 for(const a of twice)s.box(a*(w+opening-.016)*.25,h-.0085,-(d-depth)*.5,
  (w-opening-.016)*.5,.017,depth-.002,shell,.003)
 s.box(0,t,z,opening,.002,depth-.009,rim)
 for(const a of twice){
  const u=w*.174*a
  s.box(u,t+.004,z,.064,.007,.074,ink,.002)
  s.box(u,t+.009,z,.053,.005,.056,a>0?0xc47830:0x3c4045,.002)
  s.box(u,t+.012,z,.041,.002,.040,alloy)
  for(const end of twice)s.pin(u,t+.014,z+end*.015,.0065,.003,metal,'y','body',6)
  s.anchor(a>0?'bat+':'bat-',u,t+.015,z)
 }
 s.box(0,t+.004,z-.021,.082,.006,.029,shell,.002)
 for(const a of twice)s.pin(a*.033,t+.008,z-.021,.003,.002,metal,'y','body',6)
 s.pin(0,t+.002,z-.047,.005,.004,metal,'y','body',6)
 for(const a of twice){
  s.box(-.011+a*.012,t+.004,z+.017,.019,.009,.019,shell)
  s.box(-.011+a*.012,t+.009,z+.017,.013,.002,.012,ink)
 }
 s.box(.032,t+.003,z+.017,.018,.006,.012,coal)
 s.anchor('com',-.011,t+.010,z+.017)
 s.anchor('dc',w*.174,h,z)
 if(plain){
  s.box(0,h-.0005,d*.206,.299,.0014,.061,panel,.0006,'glass')
  s.box(.091,h+.0003,d*.206,.053,.00025,.031,0x42504d)
  s.display(.091,h+.00046,d*.206,.046,.023,-Math.PI/2)
  s.label('Felicitysolar',-.092,h+.0004,d*.206,.081,.017,'#d1d1d1',-Math.PI/2,0,{fit:true})
 }
}
// TG2 service panels are at the rear. The 460 has a terminal at
// either end of the upper lip. The 280 has two square terminal covers.
function rearPanel(s,w,h,d,wide){
 const z=-d/2,y=h-(wide?.026:.093)
 s.box(0,h/2,-.002,w-.016,h,d-.028,edge,.014)
 s.box(0,h*.5,z+.008,w-.035,h-.021,.011,shell,.004)
 s.box(0,y,z+.0055,w*(wide?.745:.57),wide?.048:.126,.007,metal,.003)
 for(const a of twice){
  const u=a*w*(wide?.26:.14)
  s.box(u,y,z+.004,wide?.083:.060,wide?.032:.060,.006,wide?coal:a===1?red:boot,.002)
  if(wide)s.box(u,y,z+.001,.053,.023,.002,ink)
  for(const n of twice){
   if(wide){
    s.box(u+n*.034,y,z+.0005,.007,.031,.001,alloy)
   }else for(const v of twice)s.pin(u+n*.019,y+v*.019,z+.0004,.005,.0008,ink)
  }
  s.anchor(a>0?'bat+':'bat-',u,y,z)
  const dx=wide?.011*a:0,dy=wide?0:.013*a
  s.box(dx,y+dy,z+.004,.019,.018,.006,shell)
  s.box(dx,y+dy,z+.0005,.014,.012,.001,ink)
 }
 s.anchor('dc',w*(wide?.26:.14),y,z)
 s.anchor('com',0,y,z)
 if(wide){
  for(let n=0;n<7;n++)for(let j=-5;j<=5;j++)
   s.box(j*.029+(n%2)*.012,y-.041-.014*n,z+.0015,.021,.004,.002,alloy)
 }else s.box(0,y+.041,z+.0005,.016,.009,.001,ink)
}
function fla(s,key,w,h,d){
 const wide=key==='fla48460tg2eu',plain=key==='fla48280eu',tg=wide||key==='fla48280tg2eu'
 const z=d/2-(plain?.002:.0029)
 if(tg)rearPanel(s,w,h,d,wide)
 else topPanel(s,w,h,d,plain)
 // A raised pale rim wraps the front door. The side cheeks stop short
 // of the breaker, so the controls stay within the surveyed envelope.
 s.box(0,h/2,z-.018,w,h,.036,plain?shell:rim,plain?.003:.016)
 s.box(0,h/2,z-.006,w-.014,h-.014,.014,shell,.006)
 if(plain)s.box(0,h-.033,z+.001,w-.017,.001,.001,metal)
 for(const a of twice){
  const x=a*(w/2-.008)
  s.box(x,h*.5,0,.001,h-.037,d-.061,shell)
  for(const y of plain||wide?[.212,.621]:tg?[.709]:[.605])grip(s,x+a*.001,y*h,0,plain||wide)
  for(const v of [.10,.92])s.pin(x+a*.001,v*h,d*.334,.0028,.002,metal,'x','body',8)
 }
 const x=w/2-.008,y=h*(tg?.88:.852)
 breaker(s,x+.0008,y,-.021)
 button(s,x+.001,y,.041)
 if(tg){
  const v=h*.9
  s.plate(-x-.0008,v,0,.119,.067,.002,alloy,-1,'body')
  s.plate(-x-.001,v,0,.115,.063,.001,shell,-1,'body')
  for(const a of twice)for(const b of twice)s.pin(-x-.0016,v+.023*b,a*.048,.003,.0015,metal,'x','body',8)
  for(let n=-1;n<=1;n++)s.box(-x-.0016,v+n*.008,0,.001,.002,.051,metal)
 }
 badge(s,-w*.373,h*.905,z+.0015)
 if(!plain)lcd(s,w,h,z,wide)
}
// Connector normal follows the 45-degree surface below the removable hood.
function cornerSocket(s,x,y,z,tone,power){
 const pt=(a,r,t)=>[x+.7071*(t+Math.sin(a)*r),y+.7071*(t-Math.sin(a)*r),z+Math.cos(a)*r]
 for(let i=0;i<10;i++){
  const a=i*Math.PI/5,b=(i+1)*Math.PI/5
  s.facet(pt(a,.014,0),pt(b,.014,0),pt(b,.014,.017),pt(a,.014,.017),tone)
  s.facet(pt(a,.014,.017),pt(b,.014,.017),pt(b,.008,.017),pt(a,.008,.017),tone)
  s.facet(pt(a,.008,.017),pt(b,.008,.017),pt(b,.008,.011),pt(a,.008,.011),ink)
  s.facet(pt(a,.008,.011),pt(b,.008,.011),pt(0,0,.011),pt(0,0,.011),boot)
 }
 s.anchor(power?(tone===red?'bat+':'bat-'):(tone===metal?'com0':'com1'),...pt(0,0,.017))
}
// FLB48100WG1-H, FLB48230WG1-H and FLB48314TG1/-H. The -H
// heater is internal. The grey corner covers the sloping terminal bay.
function cornerCase(x,h,u){
 const r=.023,p=new Shape()
 p.moveTo(-x+r,0)
 p.lineTo(x-r,0)
 p.quadraticCurveTo(x,0,x,r)
 p.lineTo(x,h-x+u)
 p.lineTo(u,h)
 p.lineTo(-x+r,h)
 p.quadraticCurveTo(-x,h,-x,h-r)
 p.lineTo(-x,r)
 p.quadraticCurveTo(-x,0,-x+r,0)
 return p
}
function flb(s,key,w,h,d){
 const slim=key==='flb48100wg1h',floor=key.startsWith('flb48314')
 const x=w/2,z=d/2,side=x-.009,cut=slim?.106:.116,u=x-cut,y=h-cut
 s.casting(cornerCase(side,h,u),-z+.0005,d-.011,edge)
 s.casting(cornerCase(x,h,u),z-.012,.012,shell)
 const cap=new Shape()
 cap.moveTo(u,h)
 cap.lineTo(x,y)
 cap.lineTo(x,h-.024)
 cap.quadraticCurveTo(x,h,x-.024,h)
 cap.closePath()
 s.casting(cap,z-.006,.006,0xa7a8aa)
 const lamp=-w*.381
 s.plate(lamp,h-.09,z+.00013,.023,.116,.011,coal)
 for(let j=0;j<5;j++)s.box(lamp,h-.057-j*.016,z+.00022,.009,.009,.0004,signal,0,'led')
 badge(s,w*.111,h-.067,z)
 for(const a of twice){
  const lx=side*a
  grip(s,lx+a*.0005,h-(slim?.241:.236),0)
  if(floor)for(const v of [.062,.904])s.box(lx+a*.001,h*v,0,.002,.003,d-.031,rim)
 }
 // Left-hand breaker in its own deep recess. The narrow 5 kWh version
 // has its two buttons below the cover rather than next to it.
 const by=h-(slim?.074:.092)
 s.plate(-side-.0006,by-(slim?.017:.008),0,slim?.116:.162,slim?.168:.142,.012,coal,-1,'body')
 const bx=-side-.001,bz=slim?0:.022
 breaker(s,bx,by,bz)
 const v=slim?by-.059:by
 button(s,bx,v-(slim?0:.026),slim?.026:-.045)
 s.pin(bx-.001,v+(slim?0:.026),slim?-.026:-.045,.012,.004,rim,'x','body',14)
 // Closed decorative hood and a separate inspection plate on the right.
 s.facet([u+.0004,h,-z+.001],[u+.0004,h,z-.009],[side,y+.0094,z-.009],[side,y+.0094,-z+.001],alloy)
 for(const a of twice){
  const shift=cut/2-a*.016
  cornerSocket(s,u+shift,h-shift,-.006,a>0?red:boot,true)
  cornerSocket(s,u+shift,h-shift,.039,a>0?metal:rim,false)
 }
 s.box(x-cut/2-.009,h-.004,0,cut-.018,.008,d-.004,0xa9abae,.003)
 if(slim)for(let i=0;i<10;i++)s.box(x-.003,y+.006+i*(cut-.026)/9,0,.006,.006,d-.009,0x898c90)
 else{
  s.box(x-.004,y+(cut-.020)/2,0,.007,cut-.020,d-.021,0x909395,.003)
  s.plate(x-.0002,y+(cut-.026)/2,0,d-.046,cut-.036,.007,0xa9abae,1,'body')
 }
 for(const a of twice)s.box(x-.003,y+(cut-.020)/2,a*(z-.013),.006,cut-.020,.016,alloy)
 s.casting(cap,-z+.001,.005,0x919397)
 for(let i=0;i<6;i++){
  const point=(k,v)=>[x-.024+.024*Math.sin(k*Math.PI/12),h-.024+.024*Math.cos(k*Math.PI/12),v]
  s.facet(point(i,-z+.003),point(i,z-.002),point(i+1,z-.002),point(i+1,-z+.003),alloy)
 }
 const py=y-.031
 s.plate(side+.0005,py,0,.102,.052,.004,coal,1,'body')
 s.plate(side+.001,py,0,.097,.048,.002,rim,1,'body')
 for(const a of twice){
  s.pin(side+.0015,py+.005,a*.014,.009,.001,metal,'x','body',12)
  for(const b of twice)s.pin(side+.002,py+.017*a,b*.043,.0025,.0015,ink,'x','body',8)
 }
 s.box(side+.0015,py-.013,0,.001,.002,.071,coal)
 s.pin(side+.007,y+.034,-d*.366,.003,.002,metal,'x','body',8)
 s.anchor('dc',side+.007,y+.044,-d*.44)
}
function lux(s,w,h,d){
 const x=w/2,z=d/2
 s.box(0,h/2,-.004,w,h,d-.008,edge,.011)
 s.box(0,h/2,z-.009,w-.002,h-.002,.018,shell,.009)
 badge(s,-w*.389,h*.914,z,true)
 // LUX-E-48100LG04 manual §5.2: hinged handles project outside the
 // nominal 440 mm case. All eight side-panel functions are left of it.
 for(const a of twice){
  const y=h*.657
  for(const b of twice){
   s.box(a*(x+.005),y+.016,b*.042,.011,.035,.017,metal,.002)
   s.pin(a*(x+.011),y+.022,b*.042,.006,.008,coal,'x')
   s.box(a*(x+.012),y,b*.042,.008,.044,.008,rim,.002)
  }
  s.pin(a*(x+.012),y-.021,0,.005,.085,metal)
  s.plate(a*(x+.0004),h-.102,0,.115,.171,.003,alloy,a,'body')
  s.plate(a*(x+.0007),h-.102,0,.111,.168,.002,shell,a,'body')
 }
 for(const a of twice){
  const z=a*.023
  s.box(-x-.002,h-.055,z,.004,.032,.032,a>0?red:boot,.002)
  s.pin(-x-.007,h-.055,z,.011,.008,ink,'x','body',8)
  s.pin(-x-.012,h-.055,z,.007,.002,boot,'x')
  s.anchor(a>0?'bat+':'bat-',-x-.013,h-.055,z)
  for(const i of [0,1]){
   const y=h-.091-i*.032
   s.pin(-x-.003,y,.017+z*.74,.013,.006,rim,'x','body',6)
   s.pin(-x-.0065,y,.017+z*.74,.009,.002,ink,'x')
  }
 }
 s.anchor('dc',-x-.013,h-.055,.023)
 s.anchor('com',-x-.0075,h-.091,.034)
 s.pin(-x-.003,h-.091,-.033,.011,.005,metal,'x','body',6)
 s.pin(-x-.003,h-.123,-.033,.006,.005,metal,'x','body',6)
 s.box(-x-.003,h-.158,0,.006,.032,.032,coal,.002)
 breaker(s,x+.001,h-.076,0)
 s.plate(x+.001,h-.155,0,.092,.026,.008,coal,1,'body')
 button(s,x+.002,h-.155,-.032)
 for(let j=0;j<6;j++)s.box(x+.002,h-.155,-.008+j*.009,.002,.008,.004,signal,0,'led')
}
export function felicity(s,key,w,h,d){
 if(key==='luxe48100lg04')return lux(s,w,h,d)
 if(key.startsWith('flb'))return flb(s,key,w,h,d)
 return fla(s,key,w,h,d)
}
