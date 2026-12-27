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

function bracket(s,w,h,d){
 const half=w*.402,slot=w*.291,top=h+.044,plate=-d/2+.002
 const a=new Shape()
 a.moveTo(-half,h-.005);a.lineTo(-half,top-.009)
 a.quadraticCurveTo(-half,top,-half+.009,top)
 // Two notched hangers and a real opening through the folded strap.
 for(const x of [-slot,slot]){
  a.lineTo(x-.006,top);a.lineTo(x-.006,top-.01)
  a.lineTo(x-.010,top-.014);a.lineTo(x-.010,h+.01)
  a.quadraticCurveTo(x-.010,h+.004,x-.004,h+.004)
  a.lineTo(x,h+.004);a.quadraticCurveTo(x+.005,h+.004,x+.005,h+.01)
  a.lineTo(x+.005,top-.014);a.lineTo(x+.006,top-.01);a.lineTo(x+.006,top)
 }
 a.lineTo(half-.009,top);a.quadraticCurveTo(half,top,half,top-.009)
 a.lineTo(half,h-.005);a.closePath()
 a.holes.push(rounded(new Path(),0,h+.016,w*.384,.029,.008))
 s.casting(a,plate,.005,0x272b30)
 s.box(0,top-.0034,plate+.005,w*.488,.005,.009,edge,.001)
 for(const sign of sides){
  s.box(sign*(half-.004),h+.018,plate+.005,.005,.036,.009,edge,.001)
  s.box(sign*w*.217,h+.013,plate+.006,.006,.029,.008,edge,.001)
 }
 s.pin(0,top-.007,plate+.008,.0056,.004,0x606465)
 s.pin(0,top-.007,plate+.0105,.0039,.002,alloy,'z','body',6)
 s.pin(0,top-.007,plate+.0117,.0019,.0006,ink,'z','body',6)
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
  if(t>.36&&t<.84){
   for(const sign of sides)ridge(sign<0?-x:w*.393,sign<0?-w*.393:x,y)
  }else ridge(-x,x,y)
 }
}

export function hmsBody(s,id,w,h,d,inspection=false){
 // In the comparison the bracket is against the wall, so present the
 // cooling face and identification plate towards the observer. The
 // commissioned cable coordinates and handedness stay unchanged.
 const wide=id!=='hms8002wb',side=wide||inspection?1:-1,z=d/2,base=side*(z-.0065)
 const model=wide?(id==='hms16004wb'?'HMS-1600-4WB':'HMS-2000-4WB'):'HMS-800-2WB'
 const casePart=(width,height,rad,back,thickness,color,finish)=>
  s.casting(rounded(new Shape(),0,h/2,width,height,rad),back,thickness,color,finish)
 bracket(s,w,h,d)
 // Dark, recessed casting, gasket and bevelled lid are separate solids.
 casePart(w-.002,h-.002,.011,side>0?-z+.002:base,d-.009,0x2d3237)
 casePart(w-.001,h-.001,.011,side>0?-z+.002:z-.006,.003,0x181b1e)
 if(!wide){
  casePart(w,h,.012,inspection?-z+.0006:z-.004,.0034,0x78838d,'alloy')
  casePart(w-.002,h-.002,.011,inspection?-z+.0001:z-.0028,.0027,0xb2b8bb,'alloy')
 }else{
  casePart(w,h,.011,-z,.0032,0x373a3d)
  casePart(w-.001,h-.001,.01,base-.0015,.0014,0x373a3e)
 }
 ribs(s,w,h,base,side,wide)
 // The status lens is on the ribbed face, not on the aluminium cover.
 const y=h*.606
 s.box(0,y,base+side*.0006,w*.787,h*.449,.002,0x24282c,.001)
 for(const sign of sides){
  s.pin(sign*w*.306,y,base+side*.0019,.008,.001,ink)
  s.pin(sign*w*.306,y,base+side*.0025,.004,.001,edge)
 }
 s.pin(w*.276,y,base+side*.003,.006,.002,ink)
 s.pin(w*.276,y,base+side*.004,.004,.001,0x5d6a71)
 s.pin(w*.276,y,base+side*.0046,.0024,.0007,0xffffff,'z','led')
 screws(s,w,h,side>0?base+.0048:z-.00017,wide)
 // Silkscreen and rating plate, without fictitious serial/certification data.
 if(inspection){
  const badge=base+.0027,width=w*.492
  s.plate(0,y,badge,width,.065,.003,0xd7dcdc,0,'body')
  s.box(0,y-.001,badge+.0003,width-.012,.0015,.0004,0x6a7378)
  s.label('hoymiles',0,y+.015,badge+.0008,width*.81,.027,'#11212b',0,0,{fit:true})
  s.label(model,0,y-.015,badge+.0008,width*.92,.022,'#111921',0,0,{fit:true})
 }else{
  const badge=wide?-z-.00035:base-.002
  const back={yaw:Math.PI,fit:true}
  s.plate(0,y,badge,.124,.063,.003,0xb6b8b9,2,'body')
  s.label('hoymiles',0,y+.014,badge-.00055,.078,.021,'#242a3b',0,0,back)
  s.label(model,0,y-.006,badge-.00055,.099,.014,'#242a31',0,0,back)
  s.label(wide?'HiFlow Pro   /   4-in-1':'HiFlow Pro   /   2-in-1',0,y-.021,badge-.00055,.098,.011,'#3b4347',0,0,back)
 }
 if(!wide){
  s.box(-w/2-.007,h*.496,0,.018,.031,.018,ink,.003)
  s.pin(w/2+.015,h*.548,0,.0061,.033,ink,'x')
  s.pin(w/2+.032,h*.548,0,.0056,.004,edge,'x')
 }
}
