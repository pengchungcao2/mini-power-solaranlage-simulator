import {farmCapacity} from '../src/solar-park.js'
import {localizeText} from '../src/languages.js'

// The same physical rows, equipment and camera as the WebGL scene. A field
// is rendered in strips. Fine seams only appear when they cover real pixels.
export function drawPark(c,T,camera,park,farm){
 const W=c.canvas.width,H=c.canvas.height
 const charge=farm?Math.min(1,farm.stored/(farmCapacity(farm)||1)):0
 const {fields,units,rows,cols,step,pitch,centerY,moduleHeight,tilt}=park
 const rad=tilt*Math.PI/180,rise=Math.sin(rad)*moduleHeight,run=Math.cos(rad)*moduleHeight
 const span=cols*step,depthOfField=(rows-1)*pitch+run
 const cameraMatrix=camera.matrixWorld.elements,eye=camera.position
 const e=new T.Matrix4().multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse).elements
 const distance=(x,y,z)=>e[3]*x+e[7]*y+e[11]*z+e[15]
 const at=(x,y,z)=>{
  const d=distance(x,y,z)
  if(d<.12)return null
  return [(1+(e[0]*x+e[4]*y+e[8]*z+e[12])/d)*W/2,(1-(e[1]*x+e[5]*y+e[9]*z+e[13])/d)*H/2]
 }
 function path(points,fill,line,width=1){
  if(points.some(p=>!p)||points.every(p=>p[0]<0)||points.every(p=>p[0]>W)||
    points.every(p=>p[1]<0)||points.every(p=>p[1]>H))return false
  c.beginPath()
  c.moveTo(...points[0])
  for(let i=1;i<points.length;i++)c.lineTo(...points[i])
  if(fill){c.closePath();c.fillStyle=fill;c.fill()}
  if(line){c.lineWidth=width;c.strokeStyle=line;c.stroke()}
  return true
 }
 const stroke=(a,b,color,width=1)=>path([a,b],null,color,width)
 const plane=(f,x,y,w,h,fill,line,size)=>path([f(x,y),f(x+w,y),f(x+w,y+h),f(x,y+h)],fill,line,size)
 const ground=(x,z)=>at(x,0,z)
 const pad=(x,z,w,d,color,line)=>plane(ground,x-w/2,z-d/2,w,d,color,line)
 const length=(a,b)=>a&&b?Math.hypot(a[0]-b[0],a[1]-b[1]):0
 function gradient(y0,y1,top,bottom){
  const g=c.createLinearGradient(0,y0,0,y1)
  g.addColorStop(0,top);g.addColorStop(1,bottom);return g
 }
 function sky(){
  const horizon=ground(eye.x-cameraMatrix[8]*3000,eye.z-cameraMatrix[10]*3000)
  const h=Math.min(H,Math.max(-H,horizon?.[1]??0))
  if(h>0){
   c.fillStyle=gradient(0,h,'#81b5cf','#e0ecdf');c.fillRect(0,0,W,h+1)
   for(let j=0;j<2;j++){
    c.fillStyle=j?'#688777':'#86a99c'
    c.beginPath();c.moveTo(0,h)
    for(let i=0;i<42;i++)c.lineTo(i*W/40,h-H*(.028+.009*Math.sin(.69*i+4*j)+.011*Math.cos(.22*i+2*j)-.014*j))
    c.lineTo(W,h);c.fill()
   }
  }
  c.fillStyle=gradient(h,H,'#a8b983','#6c8555');c.fillRect(0,h,W,H-h)
 }
 function site(){
  const {left,right,front,back,width,depth}=park
  const mid=(front+back)/2
  pad(0,mid,width+3,depth+3,'#7c905e','#465d43')
  pad(0,mid,width,depth,'#b3b48e','#c1cc9d')
  pad(0,mid,width-4,depth-4,'#81975d')
  // Keep the cross aisle visible between the module strips and storage.
  pad(0,1.58,width-2,2.1,'#b9b99b','#b2b294')
  for(const field of fields){
   pad(field.x-span/2-2.85,field.z,2.85,depthOfField+5.9,'#b6b995')
   pad(field.x,field.z-depthOfField/2-2.85,span+4,2.65,'#b6b995')
  }
  for(let z=front-2;z>7;z-=6.5)pad(0,z,width-3,1.85,'#b2b294')
  if(park.view!==0)return
  // Small clumps outside the fenced footprint provide a scale reference.
  for(const side of [left-5,right+5]){
   for(let i=0;i<14;i++){
    const z=back+(i+.5)*depth/14,x=side+1.5*Math.sin(i*17)
    const a=ground(x,z),b=at(x,1.6+i%3*.45,z)
    const r=length(a,b)*.83
    if(!a||!b||r<1||r>80)continue
    c.beginPath();c.ellipse(a[0]-r*.45,a[1],r*1.35,r*.61,-.3,0,Math.PI*2)
    c.fillStyle='#213f2c59';c.fill()
    c.beginPath();c.arc(b[0],b[1],r,0,Math.PI*2)
    c.fillStyle=gradient(b[1]-r,b[1]+r,'#7d9d4e','#365738');c.fill()
   }
  }
 }
 // Detail follows projected size, independent of the total farm inventory.
 function bank({x,z}){
  const left=x-span/2
  pad(x,z,span+1.6,depthOfField+1.8,'#819957','#637e47')
  for(let i=0;i<rows;i++){
   const rz=z+(i-(rows-1)/2)*pitch
   pad(x-.45,rz-.96,span+.18,run+.75,'#3148368a')
  }
  for(let n=0;n<rows;n++){
   const row=eye.z<z?rows-n-1:n,rz=z+(row-(rows-1)/2)*pitch
   const pv=(u,v)=>at(left+step*u,centerY+rise*(.5-v),rz+run*(v-.5))
   const a=pv(0,0),b=pv(cols,0)
   const size=length(a,b)/cols
   const piece=a&&b&&size<13?cols:6
   for(let start=0;start<cols;start+=piece){
    const count=Math.min(piece,cols-start)
    const near=pv(start,1),end=pv(start+count,1),far=pv(start,0),back=pv(start+count,0)
    if(!near||!end||!far||!back)continue
    const px=length(near,end)/count
    if(px>11){
     for(let j=start+.5;j<start+count;j+=2){
      const base=ground(left+step*j,rz)
      stroke(base,pv(j,.4),'#374c53',Math.min(4,px*.047))
      stroke(base,pv(j+1,.78),'#a7b6ac',Math.min(2,px*.029))
     }
     path([near,end,at(left+step*(start+count),centerY-rise/2-.078,rz+run/2),
      at(left+step*start,centerY-rise/2-.078,rz+run/2)],'#3f525e')
    }
    const ink=px>10?gradient((far[1]+back[1])/2,(near[1]+end[1])/2,'#204666','#102d4a'):n%2?'#164062':'#153853'
    if(!path([far,back,end,near],ink,'#a4bfca',px>15?1.3:.66))continue
    const vertical=px<1.6?5:1
    c.beginPath()
    for(let j=start+vertical;j<start+count;j+=vertical){
     c.moveTo(...pv(j,0));c.lineTo(...pv(j,1))
    }
    c.strokeStyle=px>4?'#b8d4dfcb':'#b8d4df60';c.lineWidth=px>18?1:.55;c.stroke()
    if(px<9)continue
    const subdivisions=px>18?6:2
    c.beginPath()
    for(let j=1;j<count*subdivisions;j++)if(j%subdivisions){
     const u=start+j/subdivisions
     c.moveTo(...pv(u,0));c.lineTo(...pv(u,1))
    }
    for(let j=1;j<subdivisions*2;j++){
     const v=j/(subdivisions*2)
     c.moveTo(...pv(start,v));c.lineTo(...pv(start+count,v))
    }
    c.strokeStyle='#7faace';c.globalAlpha=Math.min(.64,px/67);c.lineWidth=.6;c.stroke();c.globalAlpha=1
    stroke(pv(start,.5),pv(start+count,.5),'#dbe6f8ac',.75)
    for(let j=start;j<start+count;j+=3)plane(pv,j+.02,.016,.96,.96,'#75bfed16')
   }
  }
 }

 function lettering(f,x,y,width,text,color){
  const a=f(x,y),b=f(x+width,y)
  const span=length(a,b)
  if(span<text.length*3.15||a[0]>b[0])return
  c.save()
  c.translate(...a);c.rotate(Math.atan2(b[1]-a[1],b[0]-a[0]))
  c.fillStyle=color;c.textBaseline='middle';c.textAlign='left'
  c.font='800 '+Math.min(17,span/(text.length*.7))+'px Manrope,sans-serif'
  c.fillText(text,0,0,span);c.restore()
 }
 function grille(f,x,y,w,h,slots){
  plane(f,x,y,w,h,'#233c49','#75868b',.7)
  const N=Math.min(slots,Math.floor(length(f(x,y),f(x,y+h))/2))
  for(let i=1;i<N;i++)stroke(f(x,y+h*i/N),f(x+w,y+h*i/N),'#72858c',.85)
 }
 function machine({x,y,z,kind,w,d,h}){
  const inverter=kind==='inverter',large=kind==='container'
  const sx=eye.x>x?1:-1,sz=eye.z>z?1:-1
  const side=(u,v)=>at(x+sx*w/2,y+h*(1-v),z+(u-.5)*d)
  const front=(u,v)=>at(x+(u-.5)*w,y+h*(1-v),z+sz*d/2)
  const roof=(u,v)=>at(x+(u-.5)*w,y+h,z+(v-.5)*d)
  const px=length(front(0,0),front(1,0)),py=length(front(.5,0),front(.5,1))
  const edge='#516570'
  if(inverter){
   for(const dx of [-.34,.34]){
    stroke(ground(x+dx,z),at(x+dx,y+.4,z),edge,Math.max(1,px*.06))
    stroke(ground(x+dx,z),at(x+dx,y+.4,z),'#aebbbb',Math.max(.5,px*.025))
   }
  }else{
   plane(front,0,1,1,y/h,'#46525a')
   plane(side,0,1,1,y/h,'#384a53')
  }
  plane(roof,0,0,1,1,'#fafbf2',edge,.76)
  if(large&&px>72)for(let i=1;i<30;i++)stroke(roof(i/30,.05),roof(i/30,.95),'#c4ced0',.7)
  if(Math.abs(x-eye.x)>w/2){
   plane(side,0,0,1,1,'#93a8b1',edge,.7)
   if(py>28){
    if(inverter)grille(side,.1,.09,.75,.72,14)
    else for(let i=1;i<12;i++){
     stroke(side(i/12,.05),side(i/12,.96),'#758e9b',.85)
     stroke(side((i+.23)/12,.05),side((i+.23)/12,.96),'#b2c2c6',.8)
    }
   }
  }
  const face=front(.5,0),base=front(.5,1)
  if(!face||!base)return
  if(!plane(front,0,0,1,1,gradient(face[1],base[1],'#f6f7f2','#c6d3d5'),edge,.75)||px<8)return
  const rect=(...args)=>plane(front,...args)
  if(inverter){
   rect(.03,.89,.94,.1,'#51616a')
   rect(.05,.81,.9,.03,'#c7ced0')
   rect(.07,.12,.19,.075,'#45565f')
   for(let j=0;j<3;j++)rect(.084+j*.054,.14,.026,.034,'#71e6a9')
   rect(.47,.35,.06,.073,'#cc3938')
   lettering(front,.27,.54,.46,'HUAWEI','#35434a')
   if(px>32)for(let j=0;j<11;j++)rect(.06+j*.079,.98,.037,.064,j%2?'#354652':'#842e28')
   return
  }
  rect(.01,.012,.98,.027,'#b3c2c7')
  rect(.01,.959,.98,.036,'#617783')
  if(large){
   const count=6
   for(let i=0;i<count;i++){
    const u=.017+i*.161
    rect(u,.058,.154,.875,i%2?'#e4e9e9':'#eff1ed','#798d95',.7)
    rect(u+.129,.46,.009,.124,'#384847')
    for(let j=0;j<3;j++)rect(u,.15+j*.32,.009,.048,'#93a6a9')
    if(i===1||i===4)grille(front,u+.016,.092,.122,.74,29)
    else{
     grille(front,u+.018,.78,.118,.098,7)
     rect(u+.058,.18,.033,.059,'#e1b044')
    }
   }
   rect(.365,.36,.25,.19,'#193d50')
   lettering(front,.387,.414,.213,'HUAWEI','#e7f2f1')
   lettering(front,.384,.495,.218,localizeText('2.032 kWh'),'#abebd7')
   if(charge>0)rect(.365,.55,.25*charge,.014,'#38d9be')
  }else{
   rect(.058,.055,.884,.876,'#e5e9e7','#71868e',.75)
   grille(front,.146,.094,.712,.19,11)
   rect(.823,.431,.046,.128,edge)
   rect(.204,.35,.064,.043,'#c33538')
   lettering(front,.31,.375,.5,'HUAWEI','#273b46')
   rect(.146,.58,.675,.106,'#234859')
   lettering(front,.211,.635,.55,'215 kWh','#c9faf0')
   if(charge>0)rect(.146,.686,.675*charge,.015,'#38d9be')
   grille(front,.14,.762,.72,.125,7)
  }
 }
 c.save()
 c.lineJoin='round'
 sky()
 site()
 const order=(a,b)=>distance(b.x,0,b.z)-distance(a.x,0,a.z)
 // The layout already clips a large estate to an illustrative section.
 for(const field of [...fields].sort(order))bank(field)
 for(const {x,z,w,d} of units){
  pad(x,z,w+1,d+1.25,'#b8b8a2','#758974')
  pad(x-.15,z-.15,w+.36,d+.37,'#4e5e53a0')
 }
 for(const unit of [...units].sort(order))machine(unit)
 c.restore()
}

