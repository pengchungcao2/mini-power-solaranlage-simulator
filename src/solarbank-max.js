// Exterior dimensions W x H x D, metres. AE111 and A17E2 User Guides,
// sections 3 and 8. Visual estimates for socket centres and control details.
// Centre of the bottom plane. +Z faces the viewer, +X is on the right.
export const maxPitch=.275
export const maxCase={sbmax:[.67,.356,.350],sbmaxac:[.67,.356,.325],bp7000:[.67,maxPitch,.285]}
// The front is common to all three cases. Both rows of rubber feet bear
// on the flat BP7000 deck, clear of the lower cooling fins at the rear.
export const maxFeet={side:.292,fromFront:[.052,.182]}
export const maxPVSpread=.014
export function maxTerminals(id,packs=0){
 const ac=id==='sbmaxac',y=.298+maxPitch*packs
 return {ac:[.356,y,ac?-.096:-.1085],
  pv:ac?[]:Array.from({length:3},(_,i)=>[-.347,y-.039*i,-.1085])}
}

const sides=[-1,1],shell=0x5c5b5e,edge=0x414044,black=0x111317,rubber=0x23252a
const silver=0x96979a,face=.020
// Shared chassis. The handle is an actual recess below the cap. The
// terminal bank occupies the separate, darker housing behind the handles.
function chassis(s,d,h,pack){
 const lip=d/2-(pack?.0008:face),back=-d/2,split=back+(pack?.078:.098)
 const span=lip-split,centre=(split+lip)/2,foot=.005,grip=h-(pack?.066:.091)
 for(const side of sides){
  for(const inset of maxFeet.fromFront)s.box(side*maxFeet.side,.0025,d/2-inset,.041,foot,.031,black,.001)
 }
 const top=h-.0012
 s.box(0,(top+foot)/2,centre,.634,top-foot,span,shell,.002)
 s.box(0,h-.0008,centre,.670,.0008,span,0x848286)
 if(pack)s.box(0,(h+foot)/2,d/2-.0006,.67,h-foot,.0008,shell)
 s.box(0,(h+foot)/2,split-.008,.668,h-foot-.002,.018,edge,.002)
 for(const k of sides){
  const u=k*.325
  s.box(u,(foot+grip)/2,centre,.020,grip-foot,span,shell,.0015)
  s.box(u,(grip+.042+top)/2,centre,.020,top-grip-.042,span,shell,.0015)
  for(const sign of sides)s.box(u,grip+.021,centre+sign*(span/2-.002),.020,.043,.004,shell)
  s.box(k*.317,grip+.021,centre,.002,.042,span-.005,black)
  s.box(u,grip+.001,centre,.018,.002,span-.006,0x737277)
  s.box(k*maxFeet.side,h-.0002,centre,.046,.0004,span-.005,rubber)
  s.pin(k*.3345,h-.021,centre,.0035,.0016,black,'x','body',8)
  s.box(k*.315,(h+foot)/2,(split+back)/2,.040,h-foot-.021,split-back,edge,.007)
  s.box(k*.3355,(h+foot)/2,(split+back)/2,.001,h-foot-.039,split-back-.008,0x343539)
  for(const y of [.021,h*.48,h-.023])s.pin(k*.335,y,split+.003,.0024,.002,silver,'x','body',8)
 }
 s.box(0,(h+foot)/2,split-.021,.596,h-foot-.017,.018,rubber)
 s.offset(0,foot+.011,back,()=>s.fins(.595,h-foot-.027,split-.026-back,pack?27:33,0x37373b))
}

export function maxPack(s,stacked=false,exposed=!stacked){
 // Keep the contact relief within the catalogue envelope for loose stock.
 // Once nested, the full published pitch is occupied by the module.
 const [,height,d]=maxCase.bp7000,rise=stacked?0:.026,h=height-rise
 chassis(s,d,h,true)
 s.facet([-.335,.005,d/2],[.335,.005,d/2],[.335,h,d/2],[-.335,h,d/2],
  [0x545356,0x3c3b3e,0x68676a,0x838388])
 s.label('ANKER SOLIX',0,.023,d/2+.0006,.066,.013,'#e1e2e4',0,0,{fit:true})
 // Pressure valve on the right, no grid or PV connections on the battery.
 s.pin(.336,h-.058,-.104,.020,.001,rubber,'x','body',16)
 s.pin(.337,h-.058,-.104,.017,.001,edge,'x','body',16)
 if(!exposed)return
 s.box(-.182,.0036,-.097,.074,.0034,.057,rubber)
 s.box(-.182,.0015,-.097,.067,.001,.051,black)
 for(const sign of sides){
  s.box(sign*.228,h-.0003,.044,.059,.0006,.162,edge)
  s.box(sign*.228,h+.0004,.044,.054,.001,.156,0x717075)
  s.box(sign*.292,h+.005,-.098,.026,.010,.051,silver,.002)
  s.box(sign*.292,h+.010,-.098,.017,.001,.041,black)
 }
 s.box(-.182,h+.005,-.097,.071,.012,.055,silver,.002)
 s.box(-.182,h+.018,-.097,.067,.016,.051,rubber,.002)
 s.box(-.182,h+.021,-.131,.013,.008,.021,black)
}

function controlPanel(s,ac,z,h){
 const rim=z-face,low=.181,high=.237,middle=(low+high)/2
 s.offset(0,.005,0,()=>s.bevel(.670,h-.005,rim,face,.691,low-.005,high-.005,[
  [0x464448,0x333236,0x535256,0x737276],
  [0x9a999d,0x818084,0xcac9cb,0xe3e1df],
  [0x656467,0x79787c,0x919195,0xb0afb1]]))
 s.plate(0,middle,z+.0002,.461,.054,.002,0x0b0c0f)
 s.display(0,middle+.003,z+.0008,.055,.025)
 for(const k of sides){
  s.button(k*.195,middle,z+.0006,.006,0)
  for(let i=0;i<3;i++)s.box(k*(.035+i*.004),middle+.003,z+.001,.0018,.018-.003*i,.0008,0xd1e8ed,0,'led')
  s.label(k<0?'IN':'OUT',k*.092,middle+.004,z+.0008,.025,.012,'#adbdc2',0,0,{fit:true})
 }
 s.box(0,middle-.015,z+.0008,.294,.0022,.001,0x68ecef,0,'led')
 const upper=(y)=>rim+face*(h-y)/(h-high)+.0007,tilt=-Math.atan2(face,h-high)
 const brand=ac?.307:.297
 s.label('ANKER',0,brand,upper(brand),.095,.026,'#fff',tilt,0,{fit:true})
 if(ac)s.label('S O L I X',0,.285,upper(.285),.092,.016,'#fff',tilt,0,{fit:true})
 const mark=.033
 s.label(ac?'SOLARBANK MAX AC':'SOLARBANK MAX',0,mark,rim+face*(mark-.005)/(low-.005)+.0007,
  .085,.010,'#c7c7c9',Math.atan2(face,low-.005),0,{fit:true})
}

function maxHead(s,key){
 const [,h,d]=maxCase[key],ac=key==='sbmaxac',jacks=maxTerminals(key)
 chassis(s,d,h,false)
 controlPanel(s,ac,d/2,h)
 s.label('ANKER',0,h,.039,.102,.027,'#535256',-Math.PI/2,0,{fit:true})
 if(ac)s.label('S O L I X',0,h,.061,.099,.016,'#535256',-Math.PI/2,0,{fit:true})
 // The on-grid connector is above the COM cover and the hinged load
 // outlet. Only the on-grid connector is interactive in this scene.
 const [x,y,z]=jacks.ac
 s.box(.338,y,z,.005,.043,.044,rubber,.002)
 for(const [offset,len,r,c] of [[.010,.012,.019,black],[.004,.005,.020,edge],[.001,.002,.015,black]])
  s.pin(x-offset,y,z,r,len,c,'x','body',16)
 s.anchor('ac',x,y,z)
 for(const [v,w] of [[.243,.039],[.174,.054]]){
  s.box(.341,v,z,.011,w,w,rubber,.003)
  s.box(.347,v,z,.004,w-.004,w-.004,black,.002)
  s.box(.350,v+w*.36,z,.003,.006,w*.78,edge)
 }
 s.pin(.337,.091,z,.025,.002,black,'x','body',18)
 s.pin(.3385,.091,z,.021,.0015,edge,'x','body',18)
 for(const t of sides)s.pin(.338,.029,z+t*.007,.004,.004,silver,'x','body',8)
 // AE111 has three independent left-hand pairs. A17E2 has just the
 // recessed power key and the fasteners on that side.
 for(const [i,pair] of jacks.pv.entries()){
  for(const sign of sides)s.pvJack(pair[0],pair[1],pair[2]+sign*maxPVSpread,sign,true)
  s.anchor('pv'+i,...pair)
  if(!i)s.anchor('pv',...pair)
 }
 if(!ac){
  s.pin(-.340,.153,z,.019,.009,rubber,'x')
  s.box(-.348,.153,z,.010,.036,.011,black,.002)
 }
 s.pin(-.337,.068,z,.008,.002,black,'x')
 s.pin(-.338,.068,z,.0058,.001,edge,'x')
}

export function maxTower(s,key,packs){
 if(key==='bp7000')return maxPack(s)
 const shift=(maxCase[key][2]-maxCase.bp7000[2])/2
 for(let i=0;i<packs.length;i++)s.offset(0,i*maxPitch,shift,()=>maxPack(s,true))
 s.offset(0,packs.length*maxPitch,0,()=>maxHead(s,key))
}
