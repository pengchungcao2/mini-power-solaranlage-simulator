import * as T from 'three'
import {hardwareFinish} from './scene-grade.js'
import {coverGlass} from './glazing.js'
import {brushedMetal} from './brushed-metal.js'
import {housing,tileSeat} from './surfaces.js'
import {hmsIds,hmsLayout} from './hms-terminals.js'
import {hiBatterySize} from './storage-terminals.js'
import {hmsHarness} from './mc4.js'
import {tigoHarness} from './tigo-model.js'
import {workshop} from './lab-hardware-geometry.js'
import {batteryModel,inverterModel} from './lab-hardware-models.js'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
import {group,post,rod,box,soft,shade,V,PI,cos,sin,pack,mat,alu,iron,dark,rubber,amber,wood} from './art.js'
import {mountingHoles,hardware} from './hardware.js'
import {rackBays} from './device-shelter.js'
import {maxMount} from './max-stand.js'
import {maxRestraint} from './max-restraint.js'

const models=new Map(),finishes=new Map(),sides=[-1,1]
const finish=(color,options)=>hardwareFinish(mat(color,options))
const anodised=brushedMetal(finish(0x4a545f,{metalness:.68,roughness:.36})),seal=finish(0x101419,{roughness:.78})
const casing=finish(0x252b30,{roughness:.54}),alloy=brushedMetal(finish(0x949da3,{metalness:.78,roughness:.31}))
function mesh(p,geo,m,x=0,y=0,z=0){
 const o=new T.Mesh(geo,m);o.position.set(x,y,z);o.castShadow=o.receiveShadow=true;p.add(o);return o
}
function mould(p,x,y,z,w,h,d,r,m){
 return mesh(p,new RoundedBoxGeometry(w,h,d,1,r),m,x,y,z)
}
// Bake local transforms once. Copies share the buffers, including in the instanced solar park.
function bake(g){
 const bins=new Map()
 g.updateMatrixWorld(true)
 g.traverse(o=>{
  if(!o.isMesh)return
  const geo=o.geometry.index?o.geometry.toNonIndexed():o.geometry.clone()
  if(!bins.has(o.material))bins.set(o.material,[])
  bins.get(o.material).push(geo.applyMatrix4(o.matrixWorld))
 })
 g.clear()
 for(const [m,pieces] of bins)mesh(g,mergeGeometries(pieces),m)
 return g
}
function copy(p,key,create){
 if(!models.has(key))models.set(key,create())
 const model=models.get(key).clone();p?.add(model);return model
}
function texture(w,h,draw){
 const canvas=document.createElement('canvas');canvas.width=w;canvas.height=h
 draw(canvas.getContext('2d'),w,h)
 const map=new T.CanvasTexture(canvas);map.colorSpace=T.SRGBColorSpace;map.anisotropy=8
 return map
}

// Draw in the manufacturer's landscape orientation. RFMM10NH6 has 182 × 91 mm
// cells across the long side, while the rigid modules have two 9 × 6 substrings.
export function laminate(a,back=false){
 const key=a.id+(back?'/rear':'/face')
 if(finishes.has(key))return finishes.get(key)
 const flex=a.id==='flex',abc=a.id==='aiko'&&!back,joly=a.id==='joly'
 const cols=flex?6:18,rows=flex?10:6,width=back?1024:flex?1280:1920
 // NEOSTAR 3S+ hides the contacts behind the cells. NIWA Black and Black Jade
 // show dark interconnects through the glass. All three have black cell gaps.
 const base=flex?[16,23,34]:abc?[15,16,19]:back?[23,24,28]:joly?[20,21,26]:[21,21,22]
 const mx=flex?.026:.020,my=flex?.046:.020,gx=flex?.003:abc?.0016:.002,gy=abc?.0016:.002
 const dx=(a.l-2*mx+gx)/cols,dy=(a.h-2*my+gy)/rows
 const map=texture(width,Math.round(width*a.h/a.l),(c,w,h)=>{
  c.scale(w/a.l,h/a.h)
  const cw=dx-gx,ch=dy-gy
  c.fillStyle=flex?'#67727b':abc?'#0c0d0f':'#0a0b0e'
  c.fillRect(0,0,a.l,a.h)
  c.strokeStyle=flex?'#252a2d':'#0e1012';c.lineWidth=2*Math.min(mx,my)-.001
  c.strokeRect(0,0,a.l,a.h)
  if(flex){
   c.fillStyle='#171c20';c.fillRect(0,0,a.l,my);c.fillRect(0,a.h-my,a.l,my)
  }
  for(let i=0;i<cols;i++)for(let j=0;j<rows;j++){
   c.save();c.translate(mx+i*dx,my+j*dy)
   const light=c.createLinearGradient(0,.27*ch,cw,.73*ch)
   const tone=sin(i*51.31+j*19.7)*(flex?2:abc?1.25:1.65)
   for(const [at,k] of [[0,0],[.22,4],[.59,1],[.94,3],[1,-1]]){
    light.addColorStop(at,'rgb('+base.map(v=>Math.round(v+k*(flex?1:abc?.46:.60)+tone)).join(',')+')')
   }
   c.fillStyle=light;c.beginPath();c.roundRect(0,0,cw,ch,abc?.001:.0035);c.fill()
   if(!abc){
    // Fingers run perpendicular to the interconnects. The flexible cells are rotated.
    if(flex){c.translate(cw,0);c.rotate(PI/2)}
    const u=flex?ch:cw,v=flex?cw:ch,n=back?38:66,bars=joly?16:14
    c.fillStyle=flex?'rgba(173,190,202,.29)':'rgba(94,98,105,.11)'
    for(let k=0;k<n;k++)c.fillRect((k+.5)*u/n,.001,.00019,v-.002)
    c.fillStyle=flex?'rgba(181,200,218,.65)':back?'rgba(125,132,142,.31)':
     joly?'rgba(102,105,114,.26)':'rgba(104,102,100,.21)'
    for(let k=0;k<bars;k++)c.fillRect(-.0008,(k+.5)*v/bars-.00023,u+.0016,back?.00065:.00046)
   }
   c.restore()
  }
  // The identification plate is printed on the back of the laminate.
  if(back){
   c.translate(a.l/2+.338,a.h/2);c.rotate(-PI/2)
   c.fillStyle='#d5dad9';c.fillRect(-.078,-.05,.156,.10)
   c.scale(.001,.001);c.fillStyle='#222930';c.font='bold 15px Arial'
   c.fillText(a.name+' '+a.wp+' Wp',-68,-26,136)
   c.font='13px Arial';c.fillText(a.model,-68,-6,136)
   c.fillRect(-68,4,136,1)
   c.fillText(a.l*1000+' × '+a.h*1000+' mm',-68,24,136)
  }
 })
 // One uninterrupted dielectric surface. Sky reflections follow the camera.
 const m=finish(0xffffff,{map,roughness:back?.31:flex?.43:abc?.16:.19,
  metalness:0,envMapIntensity:back?.48:flex?.56:.78})
 m.userData.pv={cols,rows,back,base}
 if(!back&&!flex){
  // Keep the optical detail registered to the same cell centres at every mip level.
  m.userData.pv.pitch=[a.l/dx,a.h/dy]
  coverGlass(m,a)
 }
 finishes.set(key,m);return m
}
const rearFlange=a=>a.id==='joly'?.033:.028
function frame(g,a){
 const {l,h,th:t}=a,top=t/2+.003,z=-t/2
 const holes=mountingHoles(l,h,a),flange=rearFlange(a)
 for(const s of sides){
  // Solid rear flange with two 14 × 9 mm slots, 2 mm material around the cutouts.
  const y=s*(h/2-flange/2),outline=new T.Shape()
  outline.moveTo(-l/2,-flange/2);outline.lineTo(l/2,-flange/2)
  outline.lineTo(l/2,flange/2);outline.lineTo(-l/2,flange/2);outline.closePath()
  for(const d of sides){
   const path=new T.Path(),cx=d*holes.x,cy=s*holes.y-y
   path.absarc(cx-.0025,cy,.0045,PI/2,PI*1.5,false)
   path.absarc(cx+.0025,cy,.0045,-PI/2,PI/2,false)
   path.closePath();outline.holes.push(path)
  }
  mesh(g,new T.ExtrudeGeometry(outline,{depth:.002,bevelEnabled:false,curveSegments:5}),anodised,0,y,z)
  box(g,s*(l/2-.0075),0,z+.001,.015,h-2*flange,.002,anodised)
  // Outer wall, rolled front lip, glazing channel and black EPDM gasket.
  for(const [inset,w,bottom,depth,m,r] of [
   [0,.0018,z+.002,t-.002,anodised,0],
   [0,.012,top-.003,.003,anodised,.0006],
   [.0018,.0095,t/2-.007,.002,anodised,0],
   [.012,.002,t/2,.0007,seal,0]
  ]){
   const distance=inset+w/2,H=bottom+depth/2
   const long=[0,s*(h/2-distance),H,l-2*inset,w,depth]
   const short=[s*(l/2-distance),0,H,w,h-2*(inset+w),depth]
   for(const args of [long,short]){
    if(r)mould(g,...args,r,m);else box(g,...args,m)
   }
  }
 }
}
// RFMM10NH6: split face boxes and the two return loops in the top strip.
// Each plug points back into the sheet, clear of the fastening slots.
function flexLeads(g,a,packed){
 const y=a.h/2-.037,z=a.th/2+.009
 for(const n of [-1,0,1])mould(g,n*.363,y,z,.060,.019,.018,.0025,casing)
 for(const n of sides){
  const at=(x,d)=>V(n*x,y-d,z)
  const path=[at(.393,0),at(.486,0),at(.518,.011),at(.523,.036),at(.512,.053),at(.47,.057),at(.268,.057)]
  mesh(g,new T.TubeGeometry(new T.CatmullRomCurve3(path),36,.003,8,false),rubber)
  rod(g,at(.268,.057),at(.217,.057),.0072,casing)
  rod(g,at(.235,.057),at(.23,.057),.0076,n>0?0xab4231:0x8597ae)
  rod(g,at(.217,.057),at(.204,.057),n>0?.004:.006,seal)
  if(packed)continue
  // The split box is on the outside of the laminate. Turn the mating
  // tail over its top edge, between the inner tie slots, then dress it
  // against the back up to the two unchanged run origins in wiring.js.
  rod(g,at(.208,.057),at(.156,.057),.0072,casing)
  rod(g,at(.188,.057),at(.181,.057),.0078,seal)
  const x=n*.105,b=a.h/2,end=.05+n*.0075
  const lead=[at(.156,.057),at(.128,.057),at(.109,.041),V(x,b-.042,.017),
   V(x,b,.021),V(x,b+.021,.015),V(x,b+.027,.004),V(x,b+.021,-.006),
   V(x,b,-.009),V(x,b-.06,-.009),V(n*.09,.24,-.009),V(end,.02,-.009),
   V(end,-.11,-.009),V(end,-.158,-.028),V(end,-.18,-.032)]
  mesh(g,new T.TubeGeometry(new T.CatmullRomCurve3(lead),88,.0036,8,false),rubber)
  rod(g,lead.at(-1),V(end,-.20,-.032),.0046,seal)
 }
}
function harness(g,a,portrait,packed,optimizer){
 // Half-cut glass modules place the outer split boxes two cell columns
 // either side of centre. This stays in panel space, including on tile.
 const y0=a.h/3,z=a.th/2-.005
 for(const k of [-1,0,1]){
  const y=k*y0
  mould(g,0,y,z-.006,.046,.075,.012,.0038,seal)
  mould(g,0,y,z-.014,.042,.071,.005,.002,casing)
  for(const s of sides){
   box(g,s*.021,y,z-.011,.004,.013,.006,casing)
   box(g,s*.014,y,z-.0166,.0014,.052,.0008,seal)
  }
 }
 // Route in the same frame as the game's conduit, even with the module upright.
 const local=(x,y,d)=>portrait?V(y,-x,d):V(x,y,d)
 for(const s of sides){
  const at=(x,y,d)=>V(s*x,s*y,d)
  const start=at(0,y0+.034,z-.009)
  rod(g,start,at(0,y0+.054,z-.009),.007,casing)
  if(packed){
   // Fold and clip the factory tails inside the frame for transport.
   // Deployed plug positions project beyond the underside of a loose panel.
   const loop=[at(0,y0+.054,z-.009),at(0,.468,0),at(.012,.491,-.002),at(.035,.501,-.003),
    at(.06,.491,-.004),at(.07,.468,-.004),at(.07,.417,-.004)]
   mesh(g,new T.TubeGeometry(new T.CatmullRomCurve3(loop),18,.0032,7,false),rubber)
   rod(g,loop.at(-1),at(.07,.353,-.004),.0068,casing)
   rod(g,at(.07,.401,-.004),at(.07,.397,-.004),.0073,s>0?0xab4231:0x8597ae)
   rod(g,at(.07,.353,-.004),at(.07,.34,-.004),s>0?.004:.006,seal)
   box(g,s*.035,s*.448,-.007,.082,.008,.0018,seal)
   continue
  }
  const outlet=local(.05+s*.0075,-.20,-.032)
  const plug=local(.05+s*.0075,-.144,-.015)
  if(optimizer)optimizer.push({sign:s,start:at(0,y0+.054,z-.009),plug,outlet})
  else{
   const path=[at(0,y0+.053,z-.009),at(0,.455,-.004),at(.060,.484,-.007),at(.158,.435,-.008),
    at(.173,.295,-.008),at(.096,.243,-.009),at(.060,.34,-.012),at(.107,.405,-.013),
    at(.224,.39,-.012),at(.251,.255,-.011),at(.174,.132,-.010)]
   if(!portrait&&s<0)path.push(V(-.105,-.061,-.008))
   if(portrait&&s<0)path.push(V(-.059,-.142,-.006))
   path.push(local(.05+s*.026,-.074,-.012),plug)
   mesh(g,new T.TubeGeometry(new T.CatmullRomCurve3(path),64,.0036,7,false),rubber)
  }
  const along=t=>plug.clone().lerp(outlet,t)
  rod(g,plug,outlet,.006,seal)
  rod(g,along(.12),along(.39),.0072,casing)
  rod(g,along(.63),along(.93),.0072,casing)
  rod(g,along(.43),along(.49),.0064,s>0?0xab4231:0x8597ae)
 }
}
export function panel(parent,a,portrait=false,cutaway=false,packed=false){
 const {l,h,th:t}=a,flex=a.id==='flex'
 const optimized=a.tigo===true&&!packed&&!flex
 return copy(parent,['panel',a.id,l,h,t,portrait,cutaway,packed,optimized].join('/'),()=>{
  // The parent coordinate system stays unrotated for the clamp positions added by world.js.
  const p=group(),g=group(p),terminals=optimized?[]:null
  if(portrait)g.rotation.z=PI/2
  if(flex){
   // Cut the twelve slots through the laminate before attaching any bands.
   const outline=new T.Shape()
   outline.moveTo(-l/2,-h/2);outline.lineTo(l/2,-h/2);outline.lineTo(l/2,h/2);outline.lineTo(-l/2,h/2);outline.closePath()
   for(const q of hardware('fence',l,h,90,t)){
    const c=cos(q.rotation),s=sin(q.rotation)
    const cut=new T.Path()
    for(let i=0;i<18;i++){
     const a=PI*(i%9)/8+PI*Math.floor(i/9)-PI/2
     const x=(i<9?.010:-.010)+.0035*cos(a),y=-.020+.0035*sin(a)
     cut[i?'lineTo':'moveTo'](q.x+c*x-s*y,q.y+s*x+c*y)
    }
    cut.closePath();outline.holes.push(cut)
   }
   const sheet=new T.ExtrudeGeometry(outline,{depth:t,bevelEnabled:false,steps:1})
   const pos=sheet.attributes.position,uv=sheet.attributes.uv
   for(let j=0;j<uv.count;j++)uv.setXY(j,pos.getX(j)/l+.5,pos.getY(j)/h+.5)
   mesh(g,sheet,laminate(a),0,0,-t/2)
   flexLeads(g,a,packed)
  }else{
   if(!cutaway)mesh(g,new T.PlaneGeometry(l-.004,h-.004),laminate(a),0,0,t/2)
   if(!cutaway)mesh(g,new T.PlaneGeometry(l-.004,h-.004),laminate(a,true),0,0,t/2-.005).rotation.y=PI
   frame(g,a);harness(g,a,portrait,packed,terminals)
  }
  bake(p)
  if(optimized)p.add(tigoHarness(a,portrait,rearFlange(a),terminals,bake))
  return p
 })
}
// The purchased optimizer belongs to one installed module. Never attach
// its flag to the shared product definition used by loose and boxed panels.
export function mountedPanel(parent,f,portrait,built,index){
 const optimized=built?.[index]?.tigo===true
 const m=panel(parent,optimized?{...f.a,tigo:true}:f.a,portrait)
 m.quaternion.copy(f.Q);m.position.copy(f.center)
 if(optimized){
  Object.assign(m.userData,{panelIndex:index,portrait})
  f.optimized=m
 }
 return m
}
// Unboxed units are free-standing. Use the complete case and attached leads
// here, without inheriting the placement controls of an installed machine.
export function unpackedEquipment(p,d){
 const key=/^luna(7|14|21)s1$/.test(d.id)?d.id:{hiX:'hb4020x',hiACbody:'hb4020ac'}[d.id]
 if(!key&&!/^hit\d+$/.test(d.id)&&d.brand!=='Huawei')return equipment(p,d)
 return copy(p,'inspection/'+d.id,()=>{
  const shell=workshop(d.short)
  if(key)batteryModel(shell,{key,packs:[]})
  else inverterModel(shell,{id:d.brand==='Huawei'?d.labInverter||'sun15mb0':d.id,brand:d.brand||'Hoymiles',kind:'hybrid',mppt:d.ports})
  const body=shell.finish({id:d.id})
  body.position.y=-body.userData.size.y*.5
  const model=group()
  model.add(body)
  return model
 })
}
// Round local elbows while preserving the insertion axes at both ends.
function harnessCurve(points){
 const path=new T.CurvePath()
 let prev=points[0]
 for(let i=1;i<points.length-1;i++){
  const a=points[i-1],b=points[i],c=points[i+1]
  const r=Math.min(.019,b.distanceTo(a)*.41,b.distanceTo(c)*.41)
  const before=b.clone().lerp(a,r/a.distanceTo(b)),after=b.clone().lerp(c,r/c.distanceTo(b))
  path.add(new T.LineCurve3(prev,before))
  path.add(new T.QuadraticBezierCurve3(before,b,after))
  prev=after
 }
 path.add(new T.LineCurve3(prev,points.at(-1)))
 return path
}
// The saved routes end in front of the machine. Give the installation
// its own clip-on junction rail, leaving the manufacturer's cover intact.
// The loose unit in the inspection tray has neither the rail nor its tails.
function junctionRail(g,d,body,{port,ac,width,front},bank){
 const rail=group(g),left=port(0),bar=left.z-.024,high=left.y
 rail.name='Installation · PV + AC'
 const origin=name=>V(...body.userData.ports[name]).add(body.position)
 const inlet=origin('pv'),grid=origin('ac')
 const leads=[]
 function lead(radius,points){
  const path=harnessCurve(points)
  const geometry=new T.TubeGeometry(path,Math.max(28,Math.ceil(path.getLength()/.005)),radius,7,false)
  mesh(rail,geometry,rubber)
  leads.push(geometry)
 }
 // Side clips support the trunking. The back edge clears the fascia,
 // including the battery tower below the HIT inverter.
 const outer=width/2+.004
 mould(rail,0,high,bar,2*outer,.026,.015,.003,anodised)
 box(rail,0,high-.009,bar+.0075,2*outer,.002,.001,alloy)
 for(const side of sides){
  const x=side*outer
  box(rail,x,high,(front-.035+bar)*.5,.008,.024,bar-front+.035,alloy)
  box(rail,x-side*.006,high,front-.023,.006,.02,.02,rubber)
  rod(rail,V(x,high,bar),V(x,high,bar+.009),.004,seal)
 }
 const joint=ac.z-.019,back=bar-.018
 if(d.id==='hiX'){
  // HB-4020-X overview §2.1: four pairs on the left, grid on the right.
  for(let i=0;i<4;i++){
   const x=inlet.x-.014-i*.003,join=V(x,inlet.y-.035,inlet.z+.004+i*.034)
   for(const p of sides){
    const tip=inlet.clone().add(V(0,p>0?.022:0,i*.034+(p>0?.008:0)))
    lead(.0025,[tip,V(x,tip.y,tip.z),join])
   }
   post(rail,x,join.y+.009,join.z,.006,.024,seal)
   const level=high+.019+i*.012,entry=-outer+.009+i*.012
   lead(.0037,[join,V(x,level,join.z),V(x,level,bar),V(entry,level,bar),V(entry,high,bar)])
  }
  const x=grid.x+.014
  lead(.0045,[grid,V(x,grid.y,grid.z),V(x,ac.y+.025,grid.z),V(x,ac.y,back),V(0,ac.y,back),V(0,ac.y,joint)])
 }else{
  // HIT-L-G3 §4.1: PV2 sits directly behind PV1. Offset the rear
  // elbow to clear PV1. Keep all elbows above the support shelf.
  const y=inlet.y+.005
  for(const rear of [false,true]){
   const t=inlet.z-(rear?.061:0),x=inlet.x-(rear?.037:0)
   const start=V(inlet.x,y,t)
   post(rail,inlet.x,y,t,.020,.010,seal)
   lead(.004,[start,...(rear?[V(x,y,t)]:[]),V(x,y,bar),V(x,high,bar)])
  }
  post(rail,grid.x,y,grid.z,.020,.010,seal)
  if(bank)hitBatteryLeads(rail,bank,origin,leads,d.watts)
  lead(.0045,[V(grid.x,y,grid.z),V(grid.x,y,back),V(grid.x,ac.y,back),V(0,ac.y,back),V(0,ac.y,joint)])
 }
 // The existing touch targets are the exposed ends of the couplers.
 for(let j=0;j<=d.ports;j++){
  const power=j===d.ports,tip=power?ac:port(j)
  const at=z=>V(tip.x,tip.y,z),r=power?.011:.009
  rod(rail,at(power?joint-.001:bar),at(tip.z-.002),r,seal)
  rod(rail,at(tip.z-.009),at(tip.z-.006),r+.001,alloy)
  rod(rail,at(tip.z-.002),at(tip.z-.0005),r,alloy)
  rod(rail,at(tip.z-.0005),tip,r*.66,seal)
 }
 bake(rail)
 for(const part of leads)part.dispose()
}
// HIT-(5–20)L-G3, battery connection diagram. Each conductor makes
// one turn around the common magnetic ring below the two glands.
function hitBatteryLeads(rail,bank,origin,geometries,watts){
 const centre=origin('bat-').lerp(origin('bat+'),.5).add(V(0,-.056,.051))
 const ring=new T.TorusGeometry(.034,.007,8,32)
 mesh(rail,ring,anodised,...centre.toArray()).rotation.x=PI/2
 geometries.push(ring)
 for(const sign of sides){
  const key=sign>0?'bat+':'bat-',start=origin(key),end=V(...bank.userData.ports[key]).add(bank.position)
  const at=(x,y,z)=>centre.clone().add(V(sign*x,y,z))
  const a=at(.011,.016,-.012),b=at(.011,-.016,-.012)
  const c=at(.056,-.016,0),d=at(.056,.016,0)
  const e=at(.011,.016,.012),f=at(.011,-.016,.012)
  const path=new T.CurvePath()
  function bend(u,v,dy,other=dy){
   path.add(new T.CubicBezierCurve3(u,u.clone().add(V(0,dy,0)),v.clone().add(V(0,other,0)),v))
  }
  bend(start,a,-.016,.016)
  path.add(new T.LineCurve3(a,b))
  bend(b,c,-.029)
  path.add(new T.LineCurve3(c,d))
  bend(d,e,.029)
  path.add(new T.LineCurve3(e,f))
  bend(f,end,-.016,.016)
  const tube=new T.TubeGeometry(path,72,watts>=15000?.009:.008,9,false)
  mesh(rail,tube,sign>0?finish(0x9d3829,{roughness:.65}):rubber)
  geometries.push(tube)
  rod(rail,start,start.clone().add(V(0,-.008,0)),.011,seal)
  rod(rail,end,end.clone().add(V(0,.008,0)),.011,seal)
 }
}
// MAP0 and MB0 have two rows of DC pins but only one game target per
// string. Bring both conductors to separate bores in that same coupler.
function sunHarness(g,d,inv,store,{port,ac}){
 const ports=inv.userData.ports,parts=group(g)
 parts.name='SUN2000 · Steckverbinder'
 const origin=key=>V(...ports[key]).add(inv.position)
 const down=V(0,-1,0),left=V(-1,0,0)
 const red=finish(0x9d3829,{roughness:.65})
 function collar(p,dir,positive){
  const at=t=>p.clone().addScaledVector(dir,t)
  rod(parts,p,at(.013),.008,seal)
  rod(parts,at(.009),at(.011),.0084,positive?red:alloy)
  rod(parts,at(.013),at(.018),.0056,rubber)
 }
 function lead(key,points,positive){
  const path=harnessCurve(points)
  const tube=new T.TubeGeometry(path,Math.ceil(path.getLength()/.007),.0035,8,false)
  mesh(g,tube,positive?red:rubber).name='SUN2000 · '+key
  collar(points[0],down,positive)
 }
 for(let i=0;i<d.ports;i++){
  const tip=port(i),seat=tip.clone().add(V(0,0,-.024))
  for(const sign of sides){
   const positive=sign>0,key='PV'+(i+1)+(positive?'+':'-')
   const start=origin(key),end=seat.clone().add(V(-sign*.005,0,0))
   // The freestanding unit has only 94 mm between case and floor.
   const y=start.y-(positive?.033:store?.057:.050)
   lead(key,[start,V(start.x,y,start.z),V(end.x,y,end.z-.033),V(end.x,end.y,end.z-.014),end],positive)
  }
  rod(parts,seat,tip,.011,seal)
  rod(parts,tip.clone().add(V(0,0,-.009)),tip.clone().add(V(0,0,-.006)),.012,alloy)
  ports['socket'+i]=ports['pv'+i]
  ports['pv'+i]=V(tip.x,tip.y,.018).sub(inv.position).toArray()
 }
 const at=z=>V(ac.x,ac.y,z)
 rod(parts,origin('ac'),at(ac.z-.024),.01,rubber)
 rod(parts,at(ac.z-.024),ac,.015,seal)
 rod(parts,at(ac.z-.009),at(ac.z-.006),.016,alloy)
 // LUNA2000-S1 figs. 5-4, 5-9 to 5-11. Each installed kit has a
 // single tower. BAT2 on the MB0 is unused, even with three modules.
 if(store)for(const pole of ['+','-']){
  const positive=pole==='+',key=(d.map0?'BAT':'BAT1')+pole
  const start=origin(key),end=V(...store.userData.ports['bat'+pole]).add(store.position)
  const y=start.y-(positive?.090:.116),x=end.x-(positive?.035:.051)
  // Turn behind the PV fan-out, then keep the two drops in separate
  // depth planes until they reach their respective socket heights.
  const rear=start.z-.021,lane=end.z+(positive?.018:-.008)
  lead(key,[start,V(start.x,start.y-.026,start.z),V(start.x,start.y-.051,rear),
   V(start.x,y,rear),V(x,y,lane),V(x,end.y+.041,lane),V(x,end.y,end.z),end],positive)
  collar(end,left,positive)
 }
 bake(parts)
}
// The post is external to the battery. Two stand-offs land on the
// inverter's rear mounting plane. Keep the metered lead endpoints fixed.
const hmsHalfPitch=.07323
// The HIT and MAP0 stand-offs fit between heat sink fins.
const rearPads={
 HMS:{face:.0609,width:.018},HIT:{face:-.096,width:.0084,offset:.004},
 MAP0:{face:-.053,width:.0075},MB0:{face:-.121,width:.018}
}
function mountingFrame(parent,height,depth,kind){
 const frame=group(parent),hms=kind==='HMS',hit=kind==='HIT'
 frame.name='Montagerahmen · '+kind
 const pads=group(),front=-depth*.5-.005,postZ=front-.011
 pads.name='Montagefüße · '+kind
 const {face,width,offset=0}=rearPads[kind]
 const top=hms?.367:height*.5
 const y=top-(hms?.015:.095),half=hms?hmsHalfPitch:.157
 for(const sign of sides){
  const x=sign*half
  // The carrier extends 28 mm behind the case, the wall lies at 31.
  // Keep the 24 mm sole centred below the post and inside both rails.
  box(frame,x,(y+.016-height*.5)/2,postZ,.022,height*.5+y+.008,.022,iron)
  box(frame,x,-height*.5+.002,postZ,.028,.004,.024,iron)
  box(pads,x,-height*.5-.003,postZ,.028,.006,.024,rubber)
  // The HiBattery already carries its own four 6 mm isolators.
  if(!hms)for(const side of sides)
   box(pads,sign*(hit?.57*.345:.20),-height*.5-.003,side*depth*.30,.050,.006,.036,rubber)
  for(const yy of hms?[y]:[y,y-.148]){
   box(frame,x+sign*offset,yy,(front+face)/2,width,.018,face-front,iron)
   if(hms){
    // Through the two existing keyways of the HMS backplate.
    rod(frame,V(x,yy,face),V(x,yy,face+.007),.0025,alloy)
    rod(frame,V(x,yy,face+.007),V(x,yy,face+.010),.006,alloy)
   }
  }
 }
 const span=2*half-.022
 box(frame,0,y-.006,postZ,span,.012,.014,iron)
 bake(frame)
 return bake(pads)
}
export function equipment(p,d){
 return copy(p,'device/'+d.id+'/'+(d.innerTail||0),()=>{
  const g=group()
  const shape=housing(d)
  const {width:w,height:h,front:f,depth:z,port,ac,battery}=shape
  if(d.id==='bdm600x'){
   g.name=d.name
   const shell=workshop(d.short)
   inverterModel(shell,{id:d.id,kind:'micro',brand:d.brand,mppt:d.ports})
   const body=shell.finish({id:d.id,model:d.short},true)
   body.position.copy(ac).sub(V(...body.userData.ports.ac))
   g.add(body)
   return g
  }
  if(hmsIds[d.id]){
   const shell=workshop(d.short)
   inverterModel(shell,{id:hmsIds[d.id],brand:'Hoymiles',kind:'micro',mppt:d.ports,omitLeads:true})
   const body=shell.finish({id:d.id,model:d.short},true)
   body.position.y=-h*.5
   g.add(body)
   hmsHarness(g,hmsLayout(d,w,h))
   return g
  }
  const key={hiX:'hb4020x',hiACbody:'hb4020ac',eco5:'stream5000',eco:'streamultra',solix:'sb3pro',solix4:'sb4pro',sbmax:'sbmax',sxt500:'sxt500',
   sxt500pro:'sxt500pro',sf2400pro:'sf2400pro',zen:'sf800pro2'}[d.id]
  if(key){
   const shell=workshop(d.short)
   batteryModel(shell,{key,packs:[],spec:key==='hb4020ac'?{pairedHMS:true}:undefined})
   if(key==='hb4020x'||key==='hb4020ac'){
    const body=shell.finish({id:d.id,model:key},true)
    body.position.y=-h*.5
    g.add(body)
    // towerSpec and cradle reserve 6 mm below the bare unit. Fit four
    // rubber pads under the boots, clear of the lower pack's fascia seam.
    const pads=group(g)
    for(const x of sides)for(const z of sides)
     box(pads,x*w*.372,-h*.5-.003,z*.065,.034,.006,.016,rubber)
    bake(pads)
    // On the AC kit only the upper HMS carries interactive PV plugs.
    if(key==='hb4020x')junctionRail(g,d,body,shape)
    return g
   }
   const body=shell.finish({id:d.id})
   // workshop centres the entire mesh, including asymmetric connectors.
   // Re-centre on the case so the socket and the physical plug agree.
   body.position.copy(ac).sub(V(...body.userData.ports.ac))
   g.add(body)
   return g
  }
  const led=finish(0x71ddd1,{emissive:0x148883,roughness:.18})
  if(/^hit(10|12|15|20)b?$/.test(d.id)){
   const shell=workshop(d.short),model=d.id.replace(/b$/,'')
   inverterModel(shell,{id:model,brand:'Hoymiles',kind:'hybrid'})
   const inv=shell.finish({id:d.id,model},true)
   inv.position.y=h/2-inv.userData.size.y
   g.add(inv)
   let bank,pads
   if(battery){
    bank=equipment(g,{...d,id:'hitPack',short:'Speicher',size:[.57,.55,.33]})
    bank.position.y=-h/2+.281
    pads=mountingFrame(g,h,z,'HIT')
   }
   junctionRail(g,d,inv,shape,bank)
   if(pads)g.add(pads)
   return g
  }
  if(d.brand==='Huawei'){
   const shell=workshop(d.short)
   const model=d.labInverter||'sun15mb0'
   inverterModel(shell,{id:model,brand:'Huawei',kind:'hybrid',mppt:d.ports})
   const inv=shell.finish({id:d.id,model})
   inv.position.copy(ac).setZ(.018).sub(V(...inv.userData.ports.ac))
   g.add(inv)
   let store
   if(battery){
    const storage=d.labBattery||'luna14s1'
    const unit=workshop(storage)
    batteryModel(unit,{key:storage,packs:[],spec:{installed:true}})
    store=unit.finish({id:storage})
    store.position.y=-h/2
    g.add(store)
    g.add(mountingFrame(g,h,z,d.map0?'MAP0':'MB0'))
   }
   sunHarness(g,d,inv,store,shape)
   return g
  }
  if(d.acOnly){
   // The upper housing is a separate four-channel microinverter. The lower
   // battery has no PV sockets. Only the inverter gets the modelled DC leads.
   const inv=equipment(g,{id:'hms4',short:'HMS-1600-4WB',ports:4,kwh:0})
   inv.position.set(0,h*.314,f-.0203)
   const acUnit=equipment(g,{id:'hiACbody',short:d.short,ports:1,kwh:d.kwh,acBody:true,size:hiBatterySize})
   acUnit.position.y=-(h-hiBatterySize[1])*.5
   g.add(mountingFrame(g,h,z,'HMS'))
   return g
  }
  if(battery){
   // The game uses an unbranded 10 kWh cabinet with the HIT. Recess
   // its service bay between two shoulders, retaining the full outside
   // dimensions, foot plane and inverter elevation.
   const bay=d.id==='hitPack'?.110:0,h=shape.height-bay
   const body=bay?group(g,0,-bay/2,0):g
   const powder=finish(d.id==='zen'?0x42494e:0x747775,{metalness:.08,roughness:.51})
   mould(body,0,0,0,w,h,z,.019,powder)
   mould(body,0,h*.35,0,w+.001,h*.293,z+.003,.014,casing)
   mould(body,0,h*.485,0,w-.005,.011,z-.001,.005,dark)
   mould(body,0,h*.33,f+.001,w*.52,h*.168,.008,.003,seal)
   mould(body,0,h*.33,f+.005,.124,.003,.001,.00045,led)
   for(let j=0;j<4;j++)box(body,.078+j*.007,h*.33,f+.005,.004,.004,.001,j===3?dark:led)
   for(const s of sides){
    mould(body,s*(w/2-.002),h*.35,0,.009,.038,z*.5,.004,seal)
    for(let i=0;i<14;i++)box(body,s*w/2,(-.30+i*.031)*h,0,.003,.0027,z*.55,dark)
    mould(body,s*w*.345,-h*.5,0,.072,.012,z*.84,.005,seal)
   }
   if(bay){
    const top=shape.height/2-bay
    for(const s of sides)mould(g,s*.250,top+bay/2-.004,0,.066,bay+.008,z-.010,.010,casing)
    mould(g,0,top+bay/2-.004,-.139,.466,bay+.008,.043,.007,casing)
    mould(g,-.067,top+.001,.129,.117,.006,.053,.003,anodised)
    g.userData.ports={}
    for(const sign of sides){
     const x=-.067+sign*.031
     post(g,x,top+.008,.129,.015,.008,seal)
     post(g,x,top+.009,.129,.0155,.002,sign>0?0xab3729:alloy)
     g.userData.ports[sign>0?'bat+':'bat-']=[x,top+.012,.129]
    }
    return bake(g)
   }
  }else{
   mould(g,0,0,0,w,h,z,.012,casing)
   mould(g,0,0,f-.003,w-.002,h-.002,.006,.003,anodised)
   for(let i=0;i<23;i++)box(g,0,-h*.43+i*h*.039,f+.003,w-.021,.003,.007,dark)
   for(const s of sides){
    mould(g,s*w*.308,h*.458,-f+.003,.067,.057,.006,.002,anodised)
    box(g,s*w*.308,h*.458+.019,-f+.007,.009,.015,.001,seal)
    for(const k of sides)rod(g,V(s*(w/2-.012),k*(h/2-.012),f-.003),V(s*(w/2-.012),k*(h/2-.012),f+.005),.0035,alloy)
   }
   rod(g,V(w*.39,h*.22,f),V(w*.39,h*.22,f+.007),.004,seal)
   rod(g,V(w*.39,h*.22,f+.007),V(w*.39,h*.22,f+.008),.003,led)
  }
  // The simplified jacks coincide exactly with the positions used in the
  // route graph. Visible grip rings also let a player see which end is free.
  if(!d.acBody)mould(g,0,port(0).y,f+.002,w-.014,.045,.02,.007,dark)
  for(let i=d.acBody?d.ports:0;i<=d.ports;i++){
   const isAC=i===d.ports,{x,y,z}=isAC?ac:port(i),r=isAC?.016:.011
   const socket=(a,rad,b,m)=>rod(g,V(x,y,a),V(x,y,b),rad,m)
   socket(f-.001,1.35*r,f+.013,seal)
   socket(f+.013,r,z-.006,casing)
   for(let j=0;j<4;j++)socket(f+.014+j*.005,r+.002,f+.017+j*.005,rubber)
   socket(z-.017,r+.003,z-.009,anodised)
   socket(z-.009,r+.002,z-.002,isAC?alu:seal)
   socket(z-.002,r,z,alloy)
   socket(z,r*.68,z+.0008,seal)
  }
  const map=texture(680,112,(ctx,tw,th)=>{
   ctx.fillStyle=battery?'#1a2127':'#dadeda';ctx.fillRect(0,0,tw,th)
   ctx.fillStyle=battery?'#f0f3f5':'#20292e';ctx.font='600 55px Arial'
   ctx.textAlign='left';ctx.fillText(d.short,22,51,tw-44)
   ctx.font='31px Arial';ctx.fillText((d.acBody?'AC    /    ':d.ports+' × PV    /    ')+(battery?String(d.kwh).replace('.',',')+' kWh':'DC – AC'),22,94)
  })
  mesh(g,new T.PlaneGeometry(w*.57,w*.094),finish(0xffffff,{map,roughness:.52}),0,h*(battery?.105:.251),f+(battery?.0004:.0074))
  return bake(g)
 })
}

function maxPlinth(g,m,{top,floor,angle,plinth,feet}){
 const {width:w,depth:d}=m.size
 // Spread the load over the soil. Other positions already have a floor.
 if(plinth)box(g,0,floor+plinth/2,0,w+.03,plinth,d+.022,0x939390)
 // The runners span the feet of both AE111 and the shallower BP7000.
 // A 30 mm channel remains underneath on indoor and flat installations.
 for(const s of sides){
  box(g,s*.272,top-.0045,0,.10,.009,d,iron)
  box(g,0,top-.0045,s*.148,.444,.009,.041,anodised)
 }
 for(const {x,y,z} of feet){
  // Rotate about the shoe's bottom plane, not its centre. Project each
  // leg individually onto the same pitch on either side of the ridge.
  const pad=.007/cos(angle),end=top-.009
  box(g,x,y+pad/2,z,.06,.007,.054,rubber).rotation.x=angle
  const neck=Math.min(end-.003,y+.032)
  post(g,x,(neck+y+pad)/2,z,.008,neck-y-pad,alloy)
  box(g,x,(end+neck)/2,z,.036,end-neck,.034,anodised)
  if(end-neck>.049){
   box(g,x,neck+.005,z,.041,.010,.039,iron)
   box(g,x,end-.008,z,.046,.016,.045,iron)
   post(g,x,neck-.004,z,.012,.008,iron)
  }
 }
 if(m.vertical){
  const lip=Math.min(.018,top-floor-.009),y=top-.009-lip/2
  box(g,0,y,d/2-.011,w,lip,.022,anodised)
  for(const s of sides){
   const x=s*.272,back=-d/2-.031
   box(g,x,top+.048,back+.004,.036,.114,.008,iron)
   box(g,x,top-.0045,back+.0195,.036,.009,.023,iron)
   rod(g,V(x,top+.084,back+.008),V(x,top+.084,back+.012),.007,alloy)
   rod(g,V(x,y,d/2),V(x,y,d/2+.002),.005,alloy)
  }
 }
}

// Dedicated wall base (AE111 §5.4). The shelf supports both rows of
// case feet. Its two cheeks and fasteners stay behind the cabinet.
function maxWallBase(g,{size:{width:w,height:h,depth:d}}){
 const top=-h/2,back=-d/2-.031,front=d/2
 box(g,0,top-.009,front-.012,w,.018,.024,anodised)
 box(g,0,top+.036,back+.004,.510,.038,.008,iron)
 for(const sign of sides){
  const x=sign*.272
  box(g,x,top+.105,back+.005,.066,.260,.010,iron)
  box(g,x,top-.0045,(front+back-.014)/2,.1,.009,front-back-.034,iron)
  box(g,x,top-.017,(front+back-.014)/2,.044,.016,front-back-.034,anodised)
  for(const height of [.035,.196])
   rod(g,V(x,top+height,back+.010),V(x,top+height,back+.018),.009,alloy)
  rod(g,V(x,top-.009,front),V(x,top-.009,front+.002),.005,alloy)
 }
}

// Parent origin is the centre of the entire tower in both the game and lab.
export function maxCarrier(g,m,mount=maxMount(m)){
 if(mount.stand)maxPlinth(g,m,mount.stand)
 else maxWallBase(g,m)
 if(mount.anchors.length)maxRestraint(group(g,0,-m.size.height/2,0),mount)
}

// Side and rear connectors need a continuous cable chase. Carry the feet on
// pairs of runners instead of closing all bays with a common metal plate.
function storageRack(g,m){
 if(m.size.maxStand)return maxCarrier(g,m)
 const {size:{width,height,depth,rearPorts},slope,f,bracket}=m
 const top=-height/2,wall=-depth/2-(rearPorts?.10:.031)
 const front=depth/2+.013
 box(g,0,top-.004,front,width+.045,.008,.024,iron)
 for(const bay of rackBays(m))for(const s of sides){
  const x=bay.x+s*bay.rail,foot=bay.x+s*bay.w*.372
  const back=bay.z-bay.d/2
  box(g,foot,top-.004,(front+back)*.5,.071,.008,front-back,iron)
  if(bracket){
   box(g,x,top+height*.36,wall+.004,.026,height*.81,.008,iron)
   box(g,x,top-.016,(front+wall)*.5,.029,.016,front-wall,anodised)
   for(const y of [top+height*.7,top+.049])rod(g,V(x,y,wall),V(x,y,wall+.010),.006,alloy)
  }else for(const sign of sides){
   const z=bay.z+sign*bay.d*.345,angle=slope?Math.abs(f.tilt)*PI/180:0
   const len=m.base-(m.tileLift??0)+z*Math.tan(angle)
   box(g,x,top-(len+.008)/2,z,.023,len-.008,.019,iron)
   box(g,x,top-len+.004,z,.042,.009,.038,rubber).rotation.x=angle
  }
 }
}

// Both the BDM and the bare SUN2000 route leads below the enclosure.
// On a floor, tie the uprights to two outer skids with a rear beam.
// On a wall or pitch the same bearing pads fit the rear carrier.
function openStand(g,{size:{width:w,height:h,depth:d,openStand:kind},base,back,slope}){
 const nep=kind==='NEP'
 const floor=-h/2-base,beam=-h/2-(nep?.006:.074)
 const gap=back?(slope?.094-tileSeat:.046):.026,rear=-d/2-gap+.008
 const low=back?-h*.40:beam+.006,top=nep?.066:h/2-.083
 if(!back)box(g,0,beam,rear,w+.045,.012,.020,iron)
 for(const sign of sides){
  const x=sign*(nep?.04075:.157)
  if(!back){
   const foot=sign*(w/2+.011)
   box(g,foot,floor+.004,0,.018,.008,d+.056,rubber)
   box(g,foot,(floor+beam+.002)/2,rear,.016,beam-floor-.014,.018,iron)
  }
  box(g,x,(low+top)/2,rear,.022,top-low,.016,anodised)
  const pad=(y,face,width=.018)=>box(g,x,y,(rear+.008+face)/2,width,.018,face-rear-.008,iron)
  if(nep){
   // Fit the two open slots of the NEP hanging plate, with a second
   // bearing surface on the back of the casting below the plate.
   pad(-.040,-.025)
   pad(.057,-.024)
   rod(g,V(x,.059,-.024),V(x,.059,-.018),.0025,alloy)
   rod(g,V(x,.059,-.018),V(x,.059,-.015),.006,alloy)
  }else{
   const {face,width}=rearPads[kind]
   for(const y of [h/2-.095,h/2-.243])pad(y,face,width)
  }
 }
}

// A display cradle, never a statement about certified fixing hardware.
// Children are in equipment space. A wall backplate, a deck plinth and the
// two foot heights of a levelling cradle meet the actual support plane.
export function cradle(parent,pose){
 const {size:{width:w,height:h,depth:d,battery},slope,vertical,bracket,back,base,f}=pose
 const g=group(parent),shelf=bracket||!back
 if(vertical&&!f.id.startsWith('rail')){
  shade(parent,0,-.015,-d/2-(pose.size.rearPorts?.0975:bracket?.0285:.0435),w*1.76,h*1.79,true)
 }else if(!back&&!slope){
  shade(parent,0,-h/2-base+.005,0,w*1.82,d*1.94,false)
  shade(parent,0,-h/2-base+.006,0,w*1.28,d*1.22,false)
 }
 if(shelf&&(pose.size.sidePorts||pose.size.rearPorts)){
  storageRack(g,pose)
 }else if(pose.size.openStand){
  openStand(g,pose)
 }else if(shelf){
  const level=-h/2-(battery?.012:.006)
  box(g,0,level,0,w+.045,.012,d+.056,iron)
  // The head and its frame rise together as HB-4020-S packs are added.
  const lift=pose.size.hiAC?.lift
  if(lift)for(const s of sides)
   box(g,s*hmsHalfPitch,level+.006+lift/2,-d/2-.016,.028,lift,.024,iron)
  for(const s of sides){
   const x=s*w*.33
   if(bracket){
    const wall=-d/2-(pose.size.rearPorts?.10:.031)
    box(g,x,level+h*.36,wall+.006,.032,h*.81,.012,iron)
    box(g,x,level-.012,pose.size.rearPorts?-.036:0,.032,.015,d+(pose.size.rearPorts?.124:.052),anodised)
    for(let y of [level+h*.7,level+.049])rod(g,V(x,y,wall),V(x,y,wall+.021),.006,alloy)
   }else{
    for(const sign of sides){
     const z=sign*(d/2+.011),len=base+(slope?z*Math.tan(Math.abs(f.tilt)*PI/180)-(pose.tileLift??0):0)
     const y=-h/2-len
     box(g,x,(level+y)/2,z,.023,level-y,.019,iron)
     box(g,x,y+.004,z,.05,.009,.046,rubber).rotation.x=slope?Math.abs(f.tilt)*PI/180:0
    }
   }
   if(!battery)box(g,x,.002,-d/2-.007,.018,h+.013,.014,anodised)
  }
 }else{
  const rear=-d/2,gap=slope?.094-tileSeat:.046
  for(const s of sides){
   const x=s*w*.30
   box(g,x,0,rear-gap+.006,.028,h*.96,.012,iron)
   for(const k of [-1,1])box(g,x,k*h*.35,rear-gap*.5,.018,.024,gap,anodised)
  }
 }
 pack(g)
 return g
}

// A section is [x, y, z, half width, half depth] in mm. Follow the centreline
// instead of stretching a cylinder through the wrist, palm and finger joints.
function loft(p,m,rows,axis=V(1,0,0),power=1,n=16){
 const pts=rows.map(([x,y,z])=>V(x,y,z)),v=[],uv=[],idx=[]
 const shape=x=>Math.sign(x)*Math.abs(x)**power
 const repeat=Math.max(1,Math.round(PI*(rows[1][3]+rows[1][4])/20))
 let length=0
 for(let j=0;j<rows.length;j++){
  const prev=pts[Math.max(j-1,0)],next=pts[Math.min(j+1,rows.length-1)]
  const tan=next.clone().sub(prev).normalize(),up=axis.clone().cross(tan).normalize()
  const across=tan.clone().cross(up)
  length+=pts[j].distanceTo(prev)
  for(let i=0;i<=n;i++){
   const a=2*PI*i/n,k=v.length/3,pt=pts[j].clone()
   pt.addScaledVector(across,rows[j][3]*shape(cos(a))).addScaledVector(up,rows[j][4]*shape(sin(a)))
   v.push(pt.x*.001,pt.y*.001,pt.z*.001);uv.push(i*repeat/n,length/20)
   if(j&&i)idx.push(k-n-2,k-1,k,k-n-2,k,k-n-1)
  }
 }
 const geo=new T.BufferGeometry()
 geo.setAttribute('position',new T.Float32BufferAttribute(v,3))
 geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
 geo.setIndex(idx);geo.computeVertexNormals()
 // Close the normal seam while retaining the two distinct texture coordinates.
 const normals=geo.attributes.normal
 for(let j=0;j<rows.length;j++){
  const b=j*(n+1),a=V().fromBufferAttribute(normals,b).add(V().fromBufferAttribute(normals,b+n)).normalize()
  for(const k of [b,b+n])normals.setXYZ(k,a.x,a.y,a.z)
 }
 return mesh(p,geo,m)
}
function workwear(){
 if(finishes.has('gloves'))return finishes.get('gloves')
 const knit=texture(96,96,(ctx,w,h)=>{
  ctx.fillStyle='#cecfd0';ctx.fillRect(0,0,w,h)
  for(let y=0;y<h;y+=4)for(let x=0;x<w;x+=4){
   ctx.fillStyle=(x+y)%12?'#ececec':'#ffffff'
   ctx.fillRect(x,y,3,2);ctx.fillStyle='#999a98';ctx.fillRect(x+2,y+2,2,1.3)
  }
 })
 knit.wrapS=knit.wrapT=T.RepeatWrapping
 const fabric=color=>mat(color,{map:knit,bumpMap:knit,bumpScale:.00025,roughness:.89})
 const wear={sleeve:fabric(0x677164),cuff:fabric(0x343936),shell:fabric(0xe18b33),palm:fabric(0x43484d),
  band:fabric(0xced0c1),grip:mat(0x1d2125,{bumpMap:knit,bumpScale:.00015,roughness:.69})}
 finishes.set('gloves',wear);return wear
}
function forearm(g,s,driver,w,lifting){
 const anchor=driver?V(31,-112,96):V(0,-48,19)
 const axis=(driver?V(.40,-.68,.74):V(.22*s,-.82,.64)).normalize()
 // The garden and flat-roof view looks down the whole arm. Turn the
 // fabric at the elbow toward the shoulder instead of ending at the wrist rig.
 const shoulder=lifting?V(.06*s,-.62,.82).normalize():axis
 const section=([d,r])=>[...anchor.clone().addScaledVector(axis,Math.min(290,d))
  .addScaledVector(shoulder,Math.max(0,d-290)).toArray(),r,r*.91]
 const run=(m,rows)=>loft(g,m,rows.map(section),V(1,0,0),.9,22)
 run(w.cuff,[[-14,0],[-13,35],[-9,40],[1,40],[4,38],[30,40],[32,37],[34,0]])
 run(w.sleeve,[[18,0],[20,42],[28,50],[34,51],[51,47],[58,49],[62,47],[76,52],[87,53],
  [117,55],[153,54],[174,58],[184,56],[198,59],[258,62],[273,59],[308,62],[363,65],
  ...(lifting?[[372,63],[385,68],[466,72],[528,70],[595,78],[637,76],[648,0]]:[[365,0]])])
 run(w.shell,[[86,52],[88,54],[110,56],[112,54]])
 run(w.band,[[91,53],[93,55.2],[105,56],[107,54]])
 for(let j=0;j<4;j++)run(w.grip,[[3+j*4,38],[4+j*4,39.7+j*.3],[6+j*4,38]])
}
function glove(g,s,driver,lifting=false){
 const w=workwear(),Y=V(0,1,0)
 forearm(g,s,driver,w,lifting)
 if(driver){
  // Palm against the backstrap, index on the trigger. Other fingertips curl
  // around the far side of the handle, leaving the chuck fully visible.
  loft(g,w.palm,[[33,-91,3,0,0],[37,-90,12,34,11],[37,-90,31,42,16],
   [26,-89,53,45,21],[14,-92,71,41,20],[19,-104,95,34,24],[28,-113,110,0,0]],Y,.80)
  loft(g,w.shell,[[44,-89,9,0,0],[47,-89,18,33,5],[49,-89,35,38,7],
   [40,-89,58,39,9],[31,-99,78,33,8],[32,-106,91,0,0]],Y,.76)
  for(let i=0;i<3;i++){
   const z=34+7*i,x=55-1.6*i
   loft(g,w.grip,[[x-4,-120,z,0,0],[x-1,-114,z,1.9,1.9],[x,-90,z+2,2,2],
    [x-1,-66,z,1.9,1.9],[x-4,-60,z,0,0]],V(0,0,1),.85,8)
  }
  for(let i=0;i<4;i++){
   const y=-56-i*21,z=i===0?-38:-14+(i-1)*3,f=i===3?8:0
   loft(g,w.grip,[[38,y,29,0,0],[38,y,19,10.4,11],[34,y,5,10.5,12],
    [31,y,z+6,10.5,10.5],[21,y,z-4,10,10],[3+f,y,z-7,10,9.7],
    [-13+f,y,z-5,9.4,9],[-21+f,y,z+2,8.4,8.4],[-23+f,y,z+9,4,4],[-23+f,y,z+10,0,0]],Y)
   loft(g,w.shell,[[44,y,29,0,0],[46,y,19,9,4],[43,y,4,9,4],[39,y,z+5,7,3],[35,y,z,0,0]],Y)
  }
  loft(g,w.grip,[[5,-96,82,0,0],[-9,-85,63,18,19],[-21,-71,55,17,17],
   [-31,-60,34,14,15],[-32,-56,11,12,13],[-31,-55,2,8,7],[-31,-55,-1,0,0]],Y)
 }else{
  loft(g,w.palm,[[0,-59,26,0,0],[0,-44,17,34,21],[0,-20,7,40,22],
   [0,8,1,47,24],[0,38,-1,46,22],[0,49,-2,40,14],[0,55,-4,0,0]],V(1,0,0),.76)
  loft(g,w.shell,[[0,-35,31,0,0],[0,-22,27,32,5],[0,2,23,41,6],
   [0,30,20,42,6],[0,43,15,37,5],[0,50,12,0,0]],V(1,0,0),.76)
  for(let y of [12,19,26]){
   const z=29-y*.1
   loft(g,w.grip,[[-34,y,22,0,0],[-27,y,z-1,2,2],[0,y+1,z,2,2],
    [27,y,z-1,2,2],[34,y,22,0,0]],Y,.85,8)
  }
  for(let i=0;i<4;i++){
   const x=s*(-32+21.5*i),dy=[0,5,1,-9][i],r=i===3?9.6:10.7
   loft(g,w.grip,[[x,31,-1,0,0],[x,44,-2,r,12],[x,60+dy,-4,r,12],
    [x,75+dy,-10,r,11],[x,81+dy,-22,r,11],[x,80+dy,-40,r,10],
    [x,73+dy,-52,r,10],[x,61+dy,-58,r*.94,10],[x,54+dy,-56,7,7],[x,51+dy,-54,0,0]])
   loft(g,w.shell,[[x,34,16,0,0],[x,45,12,r*.91,6],[x,58+dy,7,r*.92,5],
    [x,70+dy,4,r*.86,4],[x,76+dy,-1,0,0]])
  }
  loft(g,w.grip,[[-18*s,-28,12,0,0],[-32*s,-14,2,18,18],[-47*s,4,-12,16,18],
   [-55*s,24,-29,14,16],[-51*s,42,-46,13,14],[-44*s,51,-54,11,12],
   [-39*s,54,-55,6,6],[-37*s,55,-56,0,0]])
 }
}
export function hand(p,side,lifting=false){
 return copy(p,(lifting?'ballast/':'hand/')+side,()=>{
  const g=group();glove(g,side,false,lifting);bake(g)
  group(g,-side*.032,.058,-.068).name='pinch'
  return g
 })
}

export function tool(p,masonry=false){
 return copy(p,masonry?'driver/wall':'driver',()=>{
  const g=group(),spindle=group()
  const drum=(dest,z0,z1,r,m,n=28,r1=r)=>{
   const geo=new T.CylinderGeometry(r1,r,z1-z0,n)
   geo.rotateX(PI/2);if(n===6)geo.rotateZ(PI/6)
   return mesh(dest,geo,m,0,0,(z0+z1)/2)
  }
  // Motor, rear vents, two-piece overmould and the forward/reverse selector.
  loft(g,amber,[[0,0,-66,0,0],[0,0,-65,30,30],[0,0,-54,36,36],[0,-1,-31,39,39],
   [0,-1,18,40,40],[0,0,47,38,38],[0,0,60,35,35],[0,0,62,0,0]],V(1,0,0),.78,24)
  loft(g,casing,[[0,0,22,0,0],[0,0,25,40.5,40.5],[0,0,31,41,41],[0,0,52,39,39],
   [0,0,64,36,36],[0,0,72,29,29],[0,0,73,0,0]],V(1,0,0),.8,24)
  drum(g,.072,.076,.026,rubber)
  for(let i=-3;i<=3;i++)mould(g,0,i*.006,.076,.041-.002*i*i,.003,.002,.001,seal)
  for(const s of sides){
   for(let j=0;j<5;j++){
    const y=(j-2)*.007
    mould(g,s*(.040-.00035*(j-2)**2),y,.042,.003,.004,.021,.0015,seal).rotation.x=.20
   }
   mould(g,s*.039,0,-.007,.004,.026,.057,.002,casing)
   for(let j=0;j<4;j++)mould(g,s*.041,0,.009-j*.011,.002,.013,.004,.001,amber).rotation.x=-.31
   for(const z of [-.028,.015])rod(g,V(s*.040,0,z),V(s*.0415,0,z),.0025,alloy)
  }
  loft(g,rubber,[[0,-22,-3,0,0],[0,-31,-2,31,37],[0,-48,3,24,31],[0,-66,9,21,24],
   [0,-94,15,20,24],[0,-125,21,23,26],[0,-140,23,28,33],[0,-144,23,0,0]],V(1,0,0),.78)
  mould(g,0,-.043,-.004,.064,.010,.016,.003,seal)
  mould(g,0,-.057,-.029,.025,.030,.021,.006,casing).rotation.x=-.36
  mould(g,0,-.140,.017,.081,.017,.106,.007,amber)
  mould(g,0,-.164,.018,.089,.043,.125,.009,casing)
  mould(g,0,-.176,.018,.090,.013,.126,.005,seal)
  mould(g,0,-.153,-.044,.045,.013,.011,.005,amber)
  for(const s of sides)for(let i=0;i<5;i++)
   box(g,s*.044,-.161,.014-i*.009,.002,.013,.004,rubber).rotation.x=-.25
  // Gearbox, ridged collar, quick release and a replaceable, blunt hex bit.
  drum(g,-.077,-.055,.031,iron,24,.036)
  drum(g,-.080,-.073,.033,alloy)
  drum(g,-.091,-.080,.032,casing)
  for(let i=0;i<28;i++){
   const k=i*PI/14
   box(g,.032*cos(k),.032*sin(k),-.085,.003,.002,.009,rubber).rotation.z=k
  }
  drum(g,-.105,-.091,.021,iron,24,.030)
  drum(g,-.110,-.105,.019,seal)
  drum(spindle,-.126,-.109,.015,casing,20,.017)
  for(let i=0;i<16;i++){
   const k=i*PI/8
   box(spindle,.0159*cos(k),.0159*sin(k),-.117,.002,.002,.013,rubber).rotation.z=k
  }
  drum(spindle,-.129,-.126,.013,alloy)
  const driver=group()
  drum(driver,-.161,-.129,.0062,iron,6)
  drum(driver,-.156,-.149,.0065,amber,12)
  drum(driver,-.165,-.161,.004,alloy,6,.0062)
  drum(driver,-.196,-.165,.00365,alloy,6)
  drum(driver,-.204,-.196,.00323,iron,6)
  drum(driver,-.207,-.204,.00255,iron,6,.00323)
  glove(g,1,true)
  bake(g);bake(spindle);spindle.name='bit';g.add(spindle)
  bake(driver);driver.name='driverTip';spindle.add(driver)
  if(masonry){
   // Both interchangeable inserts terminate on the same axial datum.
   const drill=group()
   drum(drill,-.205,-.129,.0036,iron,20)
   drum(drill,-.207,-.204,.0018,alloy,8,.0043)
   mould(drill,0,0,-.2056,.0102,.0027,.0028,.0006,alloy)
   for(const side of sides){
    const helix=Array.from({length:73},(_,j)=>{
     const a=j*PI/9
     return V(side*.004*cos(a),side*.004*sin(a),-.204+j*.00082)
    })
    mesh(drill,new T.TubeGeometry(new T.CatmullRomCurve3(helix),96,.0011,7,false),alloy)
   }
   bake(drill);drill.name='masonry';spindle.add(drill)
  }
  g.userData.bitLength=.207
  return g
 })
}
export function scaffold(p,high,X,liftX){
 let a=group(p),h=high
 const rail=(y,z,m,r)=>{for(const [x,to] of [[-5,X-.43],[X+.43,5]])rod(a,V(x,h+y,z),V(to,h+y,z),r,m)}
 for(let sign of [-1,1]){
 for(let i=0;i<6;i++)post(a,-5+i*2,h/2+.53,1.53+sign*.53,.035,h+1.06,alu)
 if(sign===1)rail(.39,2.06,alu,.025);else rod(a,V(-5,h+.39,1),V(5,h+.39,1),.025,alu)
 }
 for(let y of [.57,1.035])rail(y,2.06,amber,.033)
 for(let s of [-1,1]){post(a,X+s*.43,h+.53,2.06,.032,1.06,alu);rod(a,V(X+s*.43,h+1.02,2.06),V(X+s*.275,h+.86,2.29),.032,amber)}
 for(let j=0;j<4;j++)box(a,0,h-.097,1.13+j*.256,10,.126,.245,wood)
 for(let i=-5;i<5;i+=2){for(let side of [-1,1])rod(a,V(i,.22,1.53+side*.53),V(i+2,h-.02,1.53+side*.53),.019,iron)}
 // Shielded access ladder sits on the outside of the scaffold.
 const rungs=Math.ceil(h/.31),l=group(p,X,0,2.55)
 for(let i=0;i<=rungs;i++)box(l,0,i*h/rungs,.34-i*.55/rungs,.51,.035,.071,alu)
 for(let s of [-1,1]){
  rod(l,V(s*.275,0,.34),V(s*.275,h+.86,-.26),.035,amber)
  box(l,s*.275,.06,.34,.094,.122,.103,rubber)
  for(let i=1;i<rungs;i+=3)rod(l,V(s*.27,i*h/rungs,.34-i*.55/rungs),V(s*.27,i*h/rungs,-.51),.019,iron)
 }
 for(let s of [-1,1])rod(a,V(liftX+s*.24,0,4.14),V(liftX+s*.24,h+.44,1.31),.043,iron)
 for(let i=0;i<=h/.54;i++)box(a,liftX,i*.54,4.14-2.83*i*.54/(h+.44),.6,.062,.11,alu)
 rod(a,V(liftX,0,4.14),V(liftX,h+.5,1.31),.022,amber)
 soft(a,liftX,.21,4.14,.77,.38,.42,amber);pack(a);pack(l);return {a,rungs,l}
}
