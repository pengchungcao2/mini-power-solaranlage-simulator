// Project the actual opening schedule for browsers without WebGL. Use the
// same view matrix, roof datum, material choices and daylight as the build.
import {openings,deckDepth,deckWidth} from '../src/surfaces.js'
import {paintSwatches,exteriorFinish} from '../src/house-exterior.js'

const sides=[-1,1]
const mix=(hex,f=1)=>'rgb('+[16,8,0].map(n=>Math.min(255,Math.round(((hex>>n)&255)*f))).join(',')+')'
export function drawResidence(p,a,camera,{V,path,line},night,detail=false){
 const {extent:d,dh:h,peak,flat,al,bw}=a,w=bw/2
 const e=flat?h:h+.5*Math.tan(al)-.166/Math.cos(al)
 const {x:eyeX,z:eyeZ}=camera.position
 const faceColors={putz:0xe9e1d3,klinker:0xaf5944,holz:0xaf7850}
 const style=p.facade||'putz',finish=exteriorFinish(p.houseDesign?.finish)
 const pigment=paintSwatches.exterior[finish?.exterior]
 const surface=pigment||faceColors[style]||faceColors.putz
 const tiles=paintSwatches.roof[finish?.roof]||(flat?0x686f75:style==='klinker'?0x454954:style==='holz'?0x7d574d:0xaa5033)
 const frame=paintSwatches.frame[finish?.frame],day=night?.56:1
 const windows=openings(p,a)
 const face=(at,l,b,r,t,color,edge=null,pen=1)=>path([at(l,b),at(r,b),at(r,t),at(l,t)],color,edge,pen)
 if(detail){
  const ground=(x,z)=>V(x,-.01,z)
  face(ground,-w-1.6,-d-1.1,w+1.6,2.1,'#426154','#638677')
  face(ground,-w-.13,-d-.21,w+.13,.12,'#273b3a')
  face(ground,-.89,0,.89,2.1,'#89877c')
  for(let i=0;i<3;i++)face(ground,-.98,.2+i*.33,.98,.5+i*.33,'#b3afa2','#706c60')
 }
 function side(name,at,r,shade,gable=false){
  const light=shade*day,top=gable&&!flat?peak-.16:e
  const outline=[at(-r,0),at(r,0),at(r,e),...(top>e?[at(0,top)]:[]),at(-r,e)]
  path(outline,mix(surface,light),'#233444',1.25)
  const wood=style==='holz',brick=style==='klinker',base=wood&&a.style!=='bungalow'?3.038:.32
  if(wood&&base>.33)face(at,-r,.32,r,base,mix(pigment||0xede7dc,light))
  face(at,-r,0,r,.32,mix(0x83827e,light))
  if(detail&&(wood||brick)){
   const step=wood?.143:.083
   for(let j=1,y=base+step;y<top;j++,y+=step){
    const end=y>e?r*(top-y)/(top-e):r
    line(at(-end,y),at(end,y),wood?'#291d1661':'#d7c6bb91',wood?.85:.6)
    if(brick)for(let x=-r+(j%2?.125:0);x<r;x+=.25)if(Math.abs(x)<end)
     line(at(x,y-step),at(x,y),'#e0caba7c',.48)
    if(wood&&end>1.3){
     const joint=Math.sin(j*39.4)*end*.81
     line(at(joint,y-step),at(joint,y),'#321c12ac',.7)
    }
   }
  }
  for(const s of sides)face(at,s*r,.32,s*(r-.06),e,mix(surface,light*.81))
  for(const a of windows[name]){
   const {x,y,w,h,modern,shutter,patio,guard,entry}=a
   const l=x-w*.5,b=y-h*.5,r=x+w*.5,t=y+h*.5
   const trim=mix(frame||(modern?0x393e43:0xeeebe0),light)
   if(shutter)for(const edge of [l-w*.49,r+.035]){
    face(at,edge,b,edge+w*.45,t,mix(wood?0x674735:brick?0x474b4f:0x435f53,light),'#263834')
    if(detail)for(let i=1;i<12;i++)
     line(at(edge+.05,b+i*h/12),at(edge+w*.45-.05,b+i*h/12),'#19322799',.76)
   }
   face(at,l-.04,b-.035,r+.04,t+.043,mix(surface,light*.64))
   face(at,l,b,r,t,trim)
   face(at,l+.078,b+.078,r-.078,t-.078,night?'#ddb984':'#355469','#263647',.7)
   if(detail)face(at,l+.08,y+.085,r-.08,t-.08,night?'#edcb90':'#6c8a9e')
   if(w>1.07)face(at,x-.032,b,x+.032,t,trim)
   if(a.transom)face(at,l,y+h*.224-.032,r,y+h*.224+.032,trim)
   if(!patio)face(at,l-.065,b-.045,r+.065,b+.002,mix(0xd0cec2,light))
   if(entry)face(at,l+.1,b+.05,x,t-.08,mix(0x965e3b,light))
   if(guard){
    line(at(l-.06,b+1.05),at(r+.06,b+1.05),'#313e46',1.9)
    for(let i=0;i<11;i++)line(at(l+w*i/10,b),at(l+w*i/10,b+1.05),'#32414b',.85)
   }
  }
  if(name==='wall'){
   face(at,-.73,.17,.73,p.id==='wall'?2.23:2.48,mix(0x374043,light))
   face(at,-.61,.21,.23,2.13,mix(0x8e613f,light))
   face(at,.325,.28,.615,2.08,mix(0x728a94,light))
   line(at(.11,.81),at(.11,1.46),'#d0d5d4',2)
  }
 }
 if(eyeX>w)side('right',(x,y)=>V(w,y,-d/2-x),d/2,1.02,true)
 if(eyeX<-w)side('left',(x,y)=>V(-w,y,-d/2+x),d/2,.72,true)
 if(eyeZ<-d)side('back',(x,y)=>V(-x,y,-d),w,.87)
 if(eyeZ>0)side('wall',(x,y)=>V(x,y,0),w,.94)
 const edge=a.w/2
 if(flat){
  const surface=(x,z)=>V(x,a.flatY,z)
  const fascia=eyeZ>-d/2?.34:-d-.34
  face((x,y)=>V(x,y,fascia),-edge,h,edge,a.flatY,mix(tiles,day*.72))
  face(surface,-edge,-d-.34,edge,.34,mix(tiles,day),'#a6b0ad',2)
  if(detail)for(let x=-edge+1;x<edge;x+=1)line(surface(x,-d-.29),surface(x,.28),'#26344277',1)
 }else{
  for(const s of (eyeZ>-d/2?[-1,1]:[1,-1])){
   if((eyeZ+d/2)*s*Math.tan(al)+camera.position.y-peak<0)continue
   const at=(x,t)=>V(x,peak+(h-peak)*t,-d/2+s*a.run*t)
   face(at,-edge,0,edge,1,mix(tiles,day*(s===1?1:.73)),'#302b28',1.6)
   if(detail){
    const rows=Math.max(2,Math.round(a.run/Math.cos(al)/.34))
    for(let i=1;i<rows;i++)line(at(-edge,i/rows),at(edge,i/rows),'#311e226b',1.05)
    for(let x=-edge+.29;x<edge;x+=.29)line(at(x,0),at(x,1),'#fff4d629',1)
   }
   line(at(-edge,1),at(edge,1),'#4a5053',2.4)
  }
  line(V(-edge,peak,-d/2),V(edge,peak,-d/2),mix(tiles,day*1.14),3.7)
 }
 if(p.id==='balcony'&&eyeZ>0){
  const z=deckDepth(p),y=a.deckY,b=deckWidth(p)/2
  face((x,v)=>V(x,v,z),-b,y-.2,b,y,'#b3aea2')
  line(V(-b,y+1.24,z),V(b,y+1.24,z),'#61757a',2)
  for(let x=-b;x<b;x+=.13)line(V(x,y,z),V(x,y+1.24,z),'#43545d',1)
 }
}
