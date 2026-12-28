// Huawei SUN2000/SUN5000, metres. The M3 and MC0 elevations include
// the lower AC cover. The M5 dimension is the casing and mounting plate.
// Bolt patterns and brackets follow Huawei manual figures listed below.
// Lid crown, rib pitch and colours are estimated from the elevation photos.
import {Shape,Path} from 'three'
import {twice,ink,metal,rim,boot} from './lab-hardware-geometry.js'

const shell=0xe9ebed,frame=0x9ca5ae,shade=0x596068
function outline(x,y,w,h,r){
 const v=[]
 for(let j=0;j<4;j++){
  const cx=x+(j===0||j===3?1:-1)*(w/2-r),cy=y+(j<2?1:-1)*(h/2-r)
  for(let k=0;k<=5;k++){
   const a=(j+k/5)*Math.PI/2
   v.push([cx+r*Math.cos(a),cy+r*Math.sin(a)])
  }
 }
 return v
}

// The white die-formed cover rises towards a broad flat centre. A separate
// turned edge and a continuous grey seal stay visible in the side view.
function cover(s,w,h,z,r){
 let previous
 for(const [inset,d,c] of [[.003,.042,shade],[.003,.038,metal],[0,.036,rim],
  [0,.015,shell],[.003,.010,shell],[.019,.005,shell],[.063,0,shell]]){
  const ring=outline(0,h/2,w-inset*2,h-inset*2,Math.max(.006,r-inset))
   .map(([x,y])=>[x,y,z-d])
  for(let i=0;i<ring.length;i++){
   const j=(i+1)%ring.length
   if(previous)s.facet(previous[i],previous[j],ring[j],ring[i],c,'body',inset>=.019?1.45:0)
   else{
    const centre=[0,h/2,z-d]
    s.facet(ring[j],ring[i],centre,centre,c)
   }
  }
  previous=ring
 }
 const centre=[0,h/2,z]
 for(let i=0;i<previous.length;i++)s.facet(previous[i],previous[(i+1)%previous.length],centre,centre,shell)
}

function face(s,id,w,h,z,badge,small,m2,utility){
 cover(s,w,h,z,small?.034:m2?.043:utility?.057:.041)
 const lens=small?.142:utility?.166:.149,y=h*.5
 s.plate(0,y,z+.00045,lens+.004,.061,.031,0x93979c,0,'body')
 s.plate(0,y,z+.00095,lens,.057,.029,0x191b1e)
 badge(s,0,y-.006,z+.0017,utility?1.8:1.66)
 const lamps=utility?4:3
 for(let k=0;k<lamps;k++){
  const x=(k-(lamps-1)/2)*.010
  s.plate(x,y+.017,z+.0019,.006,.003,.0015,0xffffff,0,'led')
 }
 s.box(0,y-.023,z+.002,.022,.001,.001,0xb52a2c)
 if(small)return
 function screw(x,y){
  // The head sits in a countersunk ring on the sloping part of the lid.
  const edge=Math.min(w/2-Math.abs(x),Math.min(y,h-y))
  const top=z-.005*Math.max(0,.063-edge)/.044
  s.pin(x,y,top-.001,.011,.005,0xb2b8be,'z','body',16)
  s.pin(x,y,top+.0016,.007,.0018,shade,'z','body',12)
  s.pin(x,y,top+.0027,.0053,.0013,0xd4d8db,'z','body',6)
  s.pin(x,y,top+.0034,.0025,.0006,ink,'z','body',6)
 }
 for(const k of twice){
  const radius=w*(m2?.385:utility?.39:.402)
  for(const t of (utility&&!m2?[-1,-.5,0,.5,1]:[-1,0,1]))screw(t*radius,h*(.5+k*(utility&&!m2?.467:.443)))
  if(m2)screw(k*w*.467,h/2)
  else if(utility)for(const y of [.205,.795])screw(k*w*.479,h*y)
 }
 // Upper-right identification mark present on the H1 catalogue photo.
 if(id.endsWith('h1')){
  const x=w*.444,y=h*.915
  s.pin(x,y,z-.0005,.021,.004,0x484c50,'z','body',24)
  s.box(x,y,z+.0017,.049,.004,.0006,shell)
  s.box(x,y-.033,z+.001,.053,.005,.001,metal)
 }
}

// Punched rail, including through holes. Local X/Y are on the rear plane.
function rail(s,x,y,z,w,h,slots){
 const a=new Shape(outline(x,y,w,h,.004).map(([x,y])=>({x,y})))
 for(const [dx,dy,width,height] of slots){
  const hole=new Path()
  if(!height)hole.absarc(x+dx,y+dy,width/2,0,Math.PI*2,true)
  else{
   const l=x+dx-width/2,b=y+dy-height/2
   hole.moveTo(l,b)
   hole.lineTo(l,b+height);hole.lineTo(l+width,b+height);hole.lineTo(l+width,b)
   hole.closePath()
  }
  a.holes.push(hole)
 }
 s.casting(a,z,.004,0xaab3bd)
}

// SUN2000-17KTL-M5 Fig 2-4, 4-5. The rear duct interrupts the heat sink.
// The short hanger has 370 and 220 mm hole spacings in separate rows.
function compactBack(s,h,back,fan){
 const y=h*.53
 // Receiver between the narrow casting and the left-side isolator.
 s.box(-.241,.094,.042,.024,.059,.046,frame,.005)
 s.box(0,y,back+.063,.414,.26,.115,frame,.024)
 for(const k of twice)s.offset(k*.16,.096,back+.009,()=>s.fins(.103,.302,.093,9,metal))
 s.box(0,y,back+.057,.239,.324,.095,rim,.012)
 s.box(-.037,.044,back+.055,.118,.089,.101,metal,.006)
 fan(s,-.037,back+.055,.042)
 for(let i=-14;i<=14;i++)s.box(i*.007,y+.133,back+.008,.004,.043,.005,shade)
 for(const t of twice)s.box(0,y+t*.024,back+.01,.405,.005,.015,frame)
 rail(s,0,y,back,.422,.054,[
  [-.185,.01,.009],[0,.01,.009],[.185,.01,.009],[-.11,-.01,.009],[.065,-.01,.009],[.11,-.01,.009]
 ])
}

// EDOC1100164794 Fig 2-4, 4-10, EDOC1100502831 Fig 2-5, 4-2,
// EDOC1100502834 Fig 2-6. Lift by the side rails, not the rear fins.
function commercialBack(s,h,back,forced,fan){
 if(forced){
  s.box(0,h*.54,back+.062,.552,h*.91,.111,rim,.014)
  s.box(0,.027,back+.061,.546,.055,.104,frame,.004)
  s.box(.037,.002,back+.06,.117,.009,.106,shade)
  fan(s,.037,back+.06,.043)
  for(let i=-24;i<=24;i++)s.box(i*.010,h*.954,back+.006,.006,.032,.008,shade)
 }else{
  s.box(0,h*.54,back+.102,.547,h*.81,.038,rim,.013)
  s.offset(0,.139,back+.016,()=>s.fins(.54,.278,.09,48,0x808a94))
  for(const k of twice){
   s.box(k*.145,.085,back+.072,.175,.1,.074,rim,.012)
   s.offset(k*.145,.039,back+.031,()=>s.fins(.168,.102,.049,8,metal))
  }
 }
 // 619 x 226 mm fixing centres. Leave the two rounded grip openings
 // clear between the front casting and the folded return on either side.
 const mid=.152+.226/2
 for(const k of twice){
  const x=k*.297
  rail(s,x,mid,back,.046,.263,[[k*.0125,-.113,.015],[k*.0125,.113,.015]])
  const edge=k*.312,z=back+.086
  // Folded handrail. The interrupted flange leaves a real rectangular
  // finger opening at the upper end of each grip.
  s.box(k*.278,mid,back+.072,.009,.248,.142,metal)
  for(const t of twice){
   s.box(edge,mid,z+t*.015,.009,.25,.007,rim)
   s.box(k*.295,mid+t*.116,z,.043,.018,.036,frame)
   s.pin(edge+k*.005,mid+t*.047,z,.004,.002,shade,'x')
  }
  s.box(edge,mid-.032,z,.009,.183,.026,rim)
  for(const y of [-.094,-.078,.047])s.pin(edge+k*.005,mid+y,z,.005,.003,shade,'x','body',6)
 }
 rail(s,0,mid,back,.549,.024,Array.from({length:10},(_,i)=>[(i-4.5)*.053,0,.039,.009]))
}

// EDOC1100248746 Fig 2-8, 2-10, EDOC1100369103/04 Fig 2-7, 4-2,
// EDOC1100284360 Fig 2-7, 4-3. The projection at right is a service
// door, not a second carry handle. Optional transport handles are removed
// after installation. Keep the four threaded seats on the fan tray.
function utilityBack(s,w,h,back,door,m2,h1){
 const offset=w/2-door
 const mg=!m2&&!h1,depth=m2?.125:.141
 const shroudWidth=m2?.817:.847
 const y=h*.53,span=h*.9
 s.box(0,y,back+depth/2+.011,shroudWidth,span,depth,frame,.025)
 s.box(0,y,back+.015,shroudWidth-.023,span-.016,.012,rim,.005)
 const grillY=y+span*.387
 s.box(0,grillY,back+.010,shroudWidth-.044,.101,.006,shade)
 for(let j=-36;j<=36;j++){
  const x=j*(shroudWidth-.056)/72
  s.box(x,grillY,back+.005,.0046,.099,.006,metal)
 }
 for(const i of [-1,0,1])s.box(0,grillY+.038*i,back+.004,.76,.002,.003,frame)
 const gx=shroudWidth/2-.022
 for(const k of twice){
  s.box(k*gx,h*.512,back+.09,.051,h*.95,.146,frame,.011)
  for(const t of twice){
   const slotY=h*(.51+t*.404)
   s.box(k*gx,slotY,back+.096,.058,.068,.117,metal,.008)
   s.pin(k*(gx+.031),slotY,back+.078,.016,.005,rim,'x')
   s.pin(k*(gx+.034),slotY,back+.078,.010,.003,ink,'x','body',10)
  }
  // The pierced rear support remains inside the bench's original depth.
  const dx=mg?.412:.36875,legH=mg?.4655:.429
  const centreY=mg?h*.462:h*.389
  const holes=[[0,-.113,.014],[0,.113,.014]]
  if(mg)holes.push([0,-.168,.021,.033],[0,.171,.014])
  else holes.push([0,-.036,.039,.037],[0,.036,.039,.037],[0,-.173,.038,.023])
  rail(s,k*dx,centreY,back,mg?.052:.073,legH,holes)
  s.box(k*(dx+(mg?.023:.034)),centreY,back+.013,.005,legH,.021,metal)
  const footX=k*(shroudWidth/2-.029)
  s.box(footX,.017,back+.091,.055,.083,.167,frame,.008)
  s.box(footX,-.024,back+.096,.054,.006,.178,metal)
 }
 if(mg)rail(s,0,h*.53,back,.772,.023,Array.from({length:13},(_,i)=>[(i-6)*.058,0,.03,.008]))
 else rail(s,0,h*.635,back,.659,.084,Array.from({length:6},(_,i)=>[(i-2.5)*.108,0,.074,.056]))
 // Right-side maintenance compartment, gasket, rolled lip, two latches.
 const z=.008
 s.box(offset-.013,y,z,.035,h*.655,.251,frame,.006)
 s.box(offset+door*.39,y,z,door*.87,h*.73,.267,frame,.013)
 s.box(offset+door*.815,y,z,.009,h*.76,.279,ink,.004)
 s.box(w/2-.004,y,z,.007,h*.77,.287,m2?rim:metal,.003)
 for(const t of twice){
  const pos=y+t*h*.228
  s.plate(w/2-.0004,pos,z,.046,.039,.006,shade,1,'body')
  s.pin(w/2-.0005,pos,z,.012,.001,boot,'x','body',8)
  s.box(w/2-.007,pos,z-.142,.012,.067,.012,metal,.003)
 }
}

// Retain the game's AC/PV origin. The rear support is shown flush inside
// the case depth, not as the additional wall standoff of a real bracket.
export function commercialHuawei(s,id,w,h,depth,badge,fan){
 const small=id.endsWith('m5'),m2=id.includes('m2'),h1=id.endsWith('h1')
 const utility=m2||h1||id.endsWith('mg0')
 // Width across the door / front cover: M2 1035/969, H1 1048/998 mm.
 // MG0's door width is taken from the photographed outline, not a datum.
 const door=m2?.066:h1?.05:utility?.036:0
 const height=small?h:h-.058,front=depth/2-.007,back=front-depth
 const bottom=small?-.022:utility?back+.121:back+.106
 const thickness=front-bottom-.036
 const bodyW=w-door-(small?.075:utility?.053:.026)
 s.offset(-door/2,0,0,()=>{
  s.box(0,height/2,bottom+thickness/2,bodyW,height-.014,thickness,0xbec5ce,.034)
  s.box(0,.01,bottom+thickness/2,bodyW-.021,.022,thickness-.006,rim,.004)
  face(s,id,w-door,height,front,badge,small,m2,utility)
 })
 if(small)compactBack(s,height,back,fan)
 else if(utility)utilityBack(s,w,height,back,door,m2,h1)
 else commercialBack(s,height,back,id==='sun50mc0',fan)
}
