// W x H x D, metres. Published dimensions include the feet.
// https://manuals.ecoflow.com/eu/product/stream-3000-5000-ac-5000?lang=en_US
// https://de.ecoflow.com/products/stream-expansion-battery (W x D x H)
export const streamCase=[.295,.489,.298],streamExpansion=[.295,.519,.267]
export const streamACCase=[.295,.489,.287]
export const streamFeet=.010

// Coordinates relative to the bottom centre. The terminal centres are a
// visual approximation, shared by the routing graph and both renderers.
export function streamTerminals(){
 const [w,h,d]=streamCase
 return {ac:[w*.342,h*.923,-d/2],pv:Array.from({length:4},(_,i)=>[(i-1.5)*w*.216,h*.254,-d/2])}
}

export function streamBody(s,extension,acOnly=false){
 const [w,H,d]=extension?streamExpansion:acOnly?streamACCase:streamCase
 const h=H-(extension?0:streamFeet),x=w/2,z=d/2
 const graphite=0x323538,black=0x15181b,side=0x414448
 const face=extension?h-.003:h-.043
 // A recessed carrying slot through each shoulder, with a solid bridge
 // and a low, inset top panel. No handles extend beyond the case width.
 const rail=.026,slot=.144,belt=.063
 const recess=extension?0:.002
 s.box(-recess/2,(h-belt)/2,-.004,w-recess,h-belt,d-.031,graphite,.010)
 s.box(0,h-belt/2-.003,-.003,w-rail*2,belt+.006,d-.039,side,.007)
 for(const sign of [-1,1]){
  const u=sign*(x-rail/2)
  s.box(u,h-.011,-.004,rail,.022,d-.031,graphite,.006)
  s.box(u,h-belt+.003,-.004,rail,.009,d-.031,side,.003)
  s.box(sign*(x-rail+.0007),h-.042,-.004,.003,.038,slot,black,.001)
  // Shadowed handhold and a short chamfer on the lower return.
  const grip=(a,b,c)=>[sign*(x-a),h-b,-.004-sign*c]
  s.facet(grip(.0006,.055,-.070),grip(.0006,.055,.070),
   grip(.012,.053,.066),grip(.012,.053,-.066),[0x72757a,0x53565a,0x191c20,0x101316])
  const band=(d-.031-slot)*.5
  for(const end of [-1,1])s.box(u,h-.039,-.004+end*(slot+band)/2,rail,.052,band,graphite,.006)
 }
 s.box(0,h-.0013,-.004,w-.067,.0015,d-.055,0x292c30,.0006)
 s.box(0,h-.0004,-.004,w-.073,.0008,d-.061,side,.0003)
 // Very shallow edge returns around a continuous brushed silver fascia.
 // Keep the silk-screen inside the nominal front plane, so it cannot shift
 // the measured centre of the model or the rear connection coordinates.
 const fascia=extension?z:z-.00055
 s.box(0,face/2,z-.0126,w-.007,face,.023,0x98989b,.003)
 const sheen=[[-x+.006,0x888888,0xcecdca],[-.110,0x918f8e,0xdad9d7],[-.043,0x898887,0xd1d0ce],
  [.029,0x828181,0xc6c5c4],[.109,0x787777,0xb3b4b5],[x-.006,0x78797b,0xadaeb0]]
 for(let i=1;i<sheen.length;i++){
  const [a,low,high]=sheen[i-1],[b,right,top]=sheen[i]
  s.facet([a,.003,fascia],[b,.003,fascia],[b,face-.002,fascia],[a,face-.002,fascia],[low,right,top,high])
 }
 for(const sign of [-1,1]){
  s.box(sign*(x-.0055),face/2,z-.0005,.0011,face-.008,.0009,0xc5c4c2)
  s.box(sign*(x-.0037),face/2,z-.019,.001,face-.009,.005,0x414348)
 }
 s.box(0,.002,z-.013,w-.013,.004,.018,black,.001)
 if(extension){
  // Stacking diagram. Two foot channels and one capped connector at
  // the rear right (seen from behind). Neither changes the stack pitch.
  s.box(0,h-.0015,0,w-.017,.002,d-.018,black,.001)
  for(const sign of [-1,1]){
   s.box(sign*.109,h-.0005,.010,.038,.001,.197,side)
   for(const tip of [-1,1])s.box(sign*.109,h-.0003,.010+.087*tip,.032,.0006,.012,black)
  }
  s.box(0,h/2,-z+.016,w-.023,h-.009,.016,graphite,.004)
  for(const level of [.052,.28])s.offset(0,level,-z,()=>s.fins(.264,.218,.012,19,side))
  s.box(-.111,h-.015,-z+.021,.056,.029,.042,black,.003)
  s.box(-.111,h-.001,-z+.021,.046,.002,.033,side,.001)
  return
 }
 const inset=.019,turn=-Math.atan2(inset,h-face)
 // One smoked glass ribbon, with a continuous reflection over the display.
 const panel=(a,v)=>[a,face+(h-face)*v,z-inset*v],edge=x-.005
 const band=(a,b,c)=>s.facet(panel(-edge,a),panel(edge,a),panel(edge,b),panel(-edge,b),c,'glass')
 band(0,.27,[0x141920,0x0d1117,0x1d2126,0x30353e])
 band(.27,.96,[0x30353e,0x1d2126,0x4d545e,0x838991])
 band(.96,1,[0x838991,0x4d545e,0x929596,0xd2d2d3])
 for(const sign of [-1,1]){
  const a=[sign*(x-.005),face,z],b=[a[0],h,z-inset],c=[a[0],face,z-.034]
  s.facet(...(sign===1?[a,b,c,c]:[b,a,c,c]),graphite)
 }
 const y=(face+h)/2,front=z-inset/2+.001
 s.label('ECOFLOW',-.087,y,front,.057,.015,'#fafcfc',turn,0,{fit:true})
 s.display(.07,y,front+.0007,.048,.024,turn)
 s.button(.107,y,front,.0065,turn)
 s.label(acOnly?'STREAM AC 5000':'STREAM 5000',-.089,.056,z,.064,.008,'#bab9b7',0,0,{fit:true})
 // Side service strip behind the handhold. PE above a hinged AC lid.
 const seat=-z+.047
 s.plate(x-.0017,.308,seat,.077,.202,.005,black,1,'body')
 s.plate(x-.0014,.308,seat,.073,.198,.005,side,1,'body')
 s.plate(x-.001,.305,seat,.069,.154,.004,graphite,1,'body')
 s.pin(x-.003,.379,seat,.003,.059,black,'z')
 s.box(x-.002,.233,seat,.004,.006,.026,black)
 s.pin(x-.001,.393,seat,.005,.002,black,'x','body',10)
 s.pin(x-.0005,.393,seat,.0035,.001,0x90979b,'x','body',6)
 for(let i=0;i<5;i++)s.box(x-.001,.094+i*.018,seat,.002,.006,.059,0x202327)
 // Rear connections are inset within the stated overall depth.
 s.box(0,h/2,-z+.018,w-.016,h-.010,.026,black,.005)
 s.offset(0,acOnly?.043:.156,-z,()=>s.fins(w*.91,acOnly?.224:.111,.010,19,side))
 s.offset(0,.275,-z,()=>s.fins(w*.91,.119,.010,19,side))
 s.offset(-.04,.394,-z,()=>s.fins(.188,.076,.010,13,side))
 s.box(-.111,.016,-z+.012,.057,.032,.024,graphite,.002)
 s.box(-.111,.002,-z+.022,.051,.004,.039,0x272b31,.001)
 const {ac,pv}=streamTerminals()
 const [a,b,c]=acOnly?[w*.342,h*.923+streamFeet,-z-.012]:ac
 if(acOnly)s.pin(a,b-streamFeet,c+.012,.021,.011,graphite)
 s.pin(a,b-streamFeet,c+.006,.021,.012,graphite)
 s.pin(a,b-streamFeet,c+.0021,.014,.0038,black)
 for(const sign of [-1,1]){
  s.pin(a+.006*sign,b-streamFeet,c+.0008,.0032,.0014,0x67696b,'z','body',8)
  s.pin(sign*(x-.023),h-.022,c+.004,.003,.003,0x868b8f,'z','body',8)
 }
 s.anchor('ac',a,b-streamFeet,c)
 if(acOnly)return
 pv.forEach(([u,v,t],i)=>{
  s.box(u,.022,t+.007,.049,.022,.014,graphite,.003)
  for(const sign of [-1,1])s.pin(u+.019*sign,.022,t+.001,.002,.002,black,'z','body',6)
  s.label('PV '+(i+1),u,v-streamFeet+.023,t+.004,.029,.012,'#dfe4e6',0,0,{yaw:Math.PI,fit:true})
  for(const sign of [-1,1]){
   const j=u+sign*.012
   s.pin(j,v-streamFeet-.029,t+.009,.008,.058,graphite,'y','body',8)
   s.pin(j,v-streamFeet-.048,t+.009,.0085,.004,sign===1?0x9b4436:0x777e84,'y','body',8)
   s.pin(j,.044,t+.009,.003,.031,black,'y','body',6)
   s.pvJack(j,v-streamFeet,t,sign,false)
  }
  s.anchor('pv'+i,u,v-streamFeet,t)
  if(i===0)s.anchor('pv',u,v-streamFeet,t)
 })
}
