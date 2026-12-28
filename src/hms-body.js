// Hoymiles HiFlow Pro, EU 2WB manual §3.2 and 4WB data sheet.
// The nominal height is the case, excluding the upper suspension bracket.
// https://www.hoymiles.com/uploadfile/1/202510/bdf425f687.pdf#page=11
// https://www.hoymiles.com/uploadfile/1/202509/52b4e946cc.pdf
import {Shape,Path} from 'three'

const ink=0x202428,edge=0x41494e,alloy=0x9ca5ac
const sides=[-1,1]

function rounded(s,x,y,w,h,r){
 const l=x-w/2,b=y-h/2,t=b+h,a=l+w
 s.moveTo(l+r,b)
 s.lineTo(a-r,b);s.quadraticCurveTo(a,b,a,b+r)
 s.lineTo(a,t-r);s.quadraticCurveTo(a,t,a-r,t)
 s.lineTo(l+r,t);s.quadraticCurveTo(l,t,l,t-r)
 s.lineTo(l,b+r);s.quadraticCurveTo(l,b,l+r,b)
 s.closePath()
 return s
}

// Folded mounting plate. Width, rise above the casting, notch spacing
// and hand opening are independent of the case width in each drawing.
export function hoymilesBracket(s,h,d,width,rise,pitch,opening,light=false){
 const half=width/2,slot=pitch/2,top=h+rise,plate=-d/2+.002
 const single=!pitch,bar=light?0xadb5bc:0x272b30,trim=light?0x818b93:edge
 const a=new Shape()
 a.moveTo(-half,h-.005);a.lineTo(-half,top-.009)
 a.quadraticCurveTo(-half,top,-half+.009,top)
 // The single-input HMS uses one central dogleg slot, no handle.
 for(const x of (single?[0]:[-slot,slot])){
  a.lineTo(x-.00425,top);a.lineTo(x-.00425,top-.012)
  a.lineTo(x-.010,top-.016);a.lineTo(x-.010,h+.009)
  a.quadraticCurveTo(x-.010,h+.004,x-.00575,h+.004)
  a.quadraticCurveTo(x-.0015,h+.004,x-.0015,h+.009)
  a.lineTo(x-.0015,top-.021);a.lineTo(x+.00425,top-.017);a.lineTo(x+.00425,top)
 }
 a.lineTo(half-.009,top);a.quadraticCurveTo(half,top,half,top-.009)
 a.lineTo(half,h-.005);a.closePath()
 if(opening)a.holes.push(rounded(new Path(),0,h+rise*.394,opening,rise*.633,.006))
 s.casting(a,plate,.005,bar)
 if(opening)s.box(0,top-.0034,plate+.005,pitch-.024,.005,.009,trim,.001)
 for(const sign of sides){
  s.box(sign*(half-.004),h+.015,plate+.005,.005,.034,.009,trim,.001)
  if(opening)s.box(sign*(opening/2+.004),h+.013,plate+.006,.006,.029,.008,trim,.001)
 }
 const x=single?-.030:0,y=top-(single?.014:.007)
 s.pin(x,y,plate+.006,.0056,.008,0x606465)
 s.pin(x,y,plate+.0105,.0039,.002,alloy,'z','body',6)
 s.pin(x,y,plate+.0117,.0019,.0006,ink,'z','body',6)
}

function screws(s,w,h,z,wide){
 const points=[]
 for(const a of sides){
  for(const t of [.128,.365,.655,.924])points.push([a*(w/2-.0047),h*t])
  for(const x of [-.305,0,.305])points.push([x*w,a<0?.0048:h-.0048])
 }
 for(const [x,y] of points){
  s.pin(x,y,z,.004,.0009,wide?ink:0x5d6368,'z','body',10)
  s.pin(x,y,z+.0008,.0032,.0012,wide?0x858d90:0xaeb6bb,'z','body',10)
  s.pin(x,y,z+.0015,.00154,.00035,ink,'z','body',6)
 }
}

function ribs(s,w,h,z,side,wide){
 // Tapered ridges cast across the black back. The 4-input casting leaves
 // a recessed flat centre and narrow fin channels at each side of it.
 const ridge=(x1,x2,y)=>{
  const at=(x,dy,dz)=>[x*side,y+dy,z+side*dz]
  for(const [a,b,c,d,shade] of [[-.0021,-.0012,-.001,.006,0x1d2125],[-.0012,.0012,.006,.006,0x41464a],[.0012,.0021,.006,-.001,0x55595d]]){
   s.facet(at(x1,a,c),at(x2,a,c),at(x2,b,d),at(x1,b,d),shade,'body',side*.93)
  }
 }
 const count=wide?26:21
 for(let i=0;i<count;i++){
  const t=(i+.5)/count,y=(.04+.92*t)*h
  const x=w*.5-(wide?.002:.0004)
  if(wide&&t>.36&&t<.84){
   for(const sign of sides)ridge(sign<0?-x:w*.393,sign<0?-w*.393:x,y)
  }else if(!wide&&Math.abs(y-h*.497)<.010){
   ridge(-x,w*.261,y);ridge(w*.333,x,y)
  }else ridge(-x,x,y)
 }
}

export function hmsBody(s,id,w,h,d,inspection=false){
 // With the AC outlet on the right, the 2WB shows the silver cover and
 // the 4WB the interrupted rib bank. Inspecting never mirrors the leads.
 const wide=id.endsWith('4wb'),side=wide?1:-1,z=d/2,base=side*(z-.0065)
 const model='HMS-'+id.slice(3,-3)+'-'+id.slice(-3).toUpperCase()
 const casePart=(width,height,rad,back,thickness,color,finish)=>
  s.casting(rounded(new Shape(),0,h/2,width,height,rad),back,thickness,color,finish)
 if(wide)hoymilesBracket(s,h,d,.2168,.04298,.14646,.102)
 else hoymilesBracket(s,h,d,.20996,.045,.152,.096)
 // Dark, recessed casting, gasket and bevelled lid are separate solids.
 casePart(w-.002,h-.002,.011,-z+.0065,wide?d-.013:d-.009,0x2d3237)
 casePart(w-.001,h-.001,.011,wide?-z+.005:z-.006,.003,0x181b1e)
 if(!wide){
  casePart(w,h,.012,z-.004,.0034,0x78838d,'alloy')
  casePart(w-.002,h-.002,.011,z-.0028,.0027,0xb2b8bb,'alloy')
 }else{
  casePart(w,h,.011,-z+.0048,.0032,0x373a3d)
  casePart(w-.001,h-.001,.01,base-.0015,.0014,0x373a3e)
 }
 ribs(s,w,h,base,side,wide)
 // The status lens is on the ribbed face, not on the aluminium cover.
 const y=h*.606
 if(wide){
  s.box(0,y,base+.0006,w*.787,h*.449,.002,0x24282c,.001)
  for(const sign of sides){
   s.pin(sign*w*.306,y+.025,base+.0019,.008,.001,ink)
   s.pin(sign*w*.306,y+.025,base+.0025,.004,.001,edge)
  }
  for(let j=-5;j<=5;j++)if(j)s.box(0,.5*h+.0145*j,-z+.0025,w-.026,.003,.005,0x2a2d32)
 }
 const lx=-w*.297,ly=h*.497,lz=wide?-z+.005:base
 s.pin(lx,ly,lz-.002,.006,.005,ink)
 s.pin(lx,ly,lz-.004,.004,.0014,0x5d6a71)
 s.pin(lx,ly,lz-.0049,.0024,.0007,0xffffff,'z','led')
 screws(s,w,h,side>0?base+.0048:z-.00017,wide)
 // Silkscreen and rating plate, without fictitious serial/certification data.
 if(inspection||!wide){
  const badge=wide?base+.0027:z+.00015,width=w*.492
  s.plate(0,y,badge,width,.065,.003,0xd7dcdc,0,'body')
  s.box(0,y-.001,badge+.0003,width-.012,.0015,.0004,0x6a7378)
  s.label('hoymiles',0,y+.015,badge+.0008,width*.81,.027,'#11212b',0,0,{fit:true})
  s.label(model,0,y-.015,badge+.0008,width*.92,.022,'#111921',0,0,{fit:true})
 }else{
  const badge=-z-.00015
  const back={yaw:Math.PI,fit:true}
  s.plate(0,y,badge,.124,.063,.003,0xb6b8b9,2,'body')
  s.label('hoymiles',0,y+.014,badge-.00055,.078,.021,'#242a3b',0,0,back)
  s.label(model,0,y-.006,badge-.00055,.099,.014,'#242a31',0,0,back)
  s.label(wide?'HiFlow Pro   /   4-in-1':'HiFlow Pro   /   2-in-1',0,y-.021,badge-.00055,.098,.011,'#3b4347',0,0,back)
 }
 const sideRF=wide?-1:1,radioY=h*(wide?.861:.548)
 s.box(-w/2-.007,h*.496,0,.018,.031,.018,ink,.003)
 s.pin(sideRF*(w/2+.015),radioY,0,.0061,.033,ink,'x')
 s.pin(sideRF*(w/2+.032),radioY,0,.0056,.004,edge,'x')
}
