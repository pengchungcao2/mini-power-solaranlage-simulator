// Retrofit cutaways are driven by the order, never by wall time. Every step
// may be replayed, resumed or skipped without changing the electrical model.
import * as T from 'three'
import {PI,cos,sin,min,max,V,mat,paint,group,box,ball,soft,rod,line,pack,clean,alu,iron,dark,rubber,amber,shade} from './art.js'
import {lorry,bed,deck,cabSeat,vehiclePlate,warningLight,braking} from './delivery-truck.js'
import {laneHeight,shoeShadows,loadShadow} from './retrofit-shadow.js'
import {palletJack,parcelPorter} from './delivery-porter.js'
import {indicatorLights,retrofitTower,retrofitPack,retrofitHub,acRoute,directRoute,cordCurve} from './retrofit-hardware.js'
import {retrofitTowers,retrofitParallel,retrofitInputs,bankGroups,initialTowerCount} from './retrofit-towers.js'
import {branchEnd} from './pv-branches.js'
import {mc4End} from './mc4.js'
import {sidePair} from './storage-terminals.js'
import {towerRow} from './retrofit-layout.js'
import {moduleDelivery,moduleInstallation} from './retrofit-pv-scene.js'
import {swapSite} from './retrofit-swap.js'
import {acCabinet,acInstallation} from './retrofit-ac-scene.js'
import {maxMount} from './max-stand.js'
import {maxRestraint} from './max-restraint.js'

const sides=[-1,1],street=17.5,landing=8.824
const mix=(a,b,t)=>a+(b-a)*t,clamp=x=>max(0,min(1,x))
const step=(t,a,b)=>{const u=clamp((t-a)/(b-a));return u*u*(3-2*u)}
const pulse=(t,a,b,c,d)=>step(t,a,b)*(1-step(t,c,d))
const orange=0xf47d21,navy=0x203445,white=0xe6e9e3,kraft=0xc18a51,seal=0x967047
const shot=(eye,target)=>({eye:V(...eye),target:V(...target)})
// Use the full clear part of the window, including on a phone with the
// work controls below the scene. The corners include suspended equipment.
function fitRig(bounds,turn,rise){
 const target=bounds.getCenter(V()),angle=turn*PI/180
 const back=V(sin(angle),rise,cos(angle)).normalize()
 const right=V(back.z,0,-back.x).normalize(),up=back.clone().cross(right)
 const extent=bounds.max.clone().sub(target)
 return {target,eye:target.clone().add(back),distance(tx,ty){
  let d=.18
  for(const x of sides)for(const y of sides)for(const z of sides){
   const v=V(x*extent.x,y*extent.y,z*extent.z)
   d=max(d,v.dot(back)+max(Math.abs(v.dot(right))/tx,Math.abs(v.dot(up))/ty))
  }
  return d*1.049
 }}
}
function printFactory(resources){
 return (w,h,draw,opts={})=>{
  const c=document.createElement('canvas')
  c.width=w;c.height=h;draw(c.getContext('2d'),w,h)
  const map=new T.CanvasTexture(c);map.colorSpace=T.SRGBColorSpace;map.anisotropy=4
  const m=mat(0xffffff,{map,roughness:.71,...opts})
  resources.push(m,map)
  return m
 }
}
// Short panel van with two separately hinged rear doors and a low load sill.
const tyreProfile=new T.LatheGeometry([
 [.22,-.12],[.301,-.12],[.33,-.111],[.35,-.087],[.352,-.071],
 [.352,.071],[.35,.087],[.33,.111],[.301,.12],[.22,.12]
].map(([x,y])=>new T.Vector2(x,y)),32)
function van(parent,print){
 const trim=0xd6e0d4
 const frame=group(parent),chassis=group(frame),wheels=[],doors=[],lamps=group(frame)
 frame.name='Paketdienst'
 const glass=mat(0x243849,{roughness:.17,metalness:.34,envMapIntensity:1.6,transparent:true,opacity:.6,depthWrite:false,side:T.DoubleSide})
 const plate=vehiclePlate(print,'SW  ·  PV  27')
 const sign=print(1024,268,(c,w,h)=>{
  c.fillStyle='#15483e';c.fillRect(0,0,w,h)
  c.fillStyle='#ffaf30';c.beginPath();c.arc(119,134,74,0,PI*2);c.fill()
  c.fillStyle='#f6faf3';c.font='bold 112px Arial';c.fillText('MINI POWER',236,170,751)
 })
 const body=(...a)=>soft(chassis,...a)
 body(-2.31,.397,0,4.301,.221,1.53,dark)
 body(-2.37,.535,0,4.684,.101,1.52,white)
 body(-1.54,2.235,0,3.141,.135,1.98,white)
 body(-3.02,1.392,0,.141,1.811,1.943,white)
 body(-4.121,.966,0,2.152,.486,1.924,white)
 body(-4.87,.617,0,.7,.271,1.924,white)
 body(-3.438,.617,0,.695,.271,1.924,white)
 body(-3.41,2.11,0,1.29,.155,1.931,white)
 body(-4.352,1.635,0,.057,1.117,1.806,glass).rotation.z=-.58
 body(-4.803,1.197,0,.839,.101,1.873,white).rotation.z=.082
 body(-5.141,.497,0,.288,.323,1.997,rubber)
 body(-5.207,.887,0,.092,.415,1.053,navy)
 for(let i=0;i<5;i++)box(chassis,-5.256,.765+.061*i,0,.017,.016,1.027,iron)
 box(chassis,-5.292,.577,0,.017,.106,.5,plate)
 const interior=group(chassis,-3.695,-.488,0)
 cabSeat(interior,1);cabSeat(interior,-1,false)
 body(-4.349,1.255,0,.489,.141,1.79,dark)
 const tread=group(chassis)
 box(chassis,-1.481,.594,0,2.928,.014,1.555,0x776a55)
 // Reinforced floor, recessed tie-downs and the full-height partition.
 for(const x of [-.49,-1.46,-2.61])for(const s of sides){
  box(chassis,x,.601,s*.724,.127,.002,.071,iron)
  box(chassis,x,.602,s*.724,.089,.002,.039,dark)
  box(chassis,x,.603,s*.724,.02,.002,.044,alu)
 }
 for(let i=-3;i<=3;i++){
  box(chassis,-1.475,.601,i*.187,2.923,.001,.005,0x584c41)
  box(chassis,-2.951,1.426,i*.222,.038,1.261,.059,trim)
 }
 for(let i=0;i<5;i++){
  const x=-.31-i*.578
  body(x,2.165,0,.066,.049,1.846,trim)
  if(i%2===0)box(chassis,x,2.138,0,.053,.008,.412,0xf6f5dd)
 }
 for(const s of sides){
  body(-1.52,1.492,.948*s,3.052,1.542,.103,white)
  body(-2.154,.61,.948*s,1.747,.272,.103,white)
  body(-.263,.61,.948*s,.537,.272,.103,white)
  // The wheel arch is sealed on all three sides. A full floor slab
  // would cut through the tyres where they rise above the cargo sill.
  box(chassis,-.935,.658,s*.772,.827,.14,.025,trim)
  for(const x of [-1.33,-.538])box(chassis,x,.658,s*.84,.028,.14,.159,trim)
  for(const [x,length] of [[-2.154,1.747],[-.263,.537]])box(chassis,x,.594,s*.838,length,.014,.128,0x776a55)
  body(-.935,.746,s*.831,.829,.055,.149,trim)
  for(const x of [-.328,-.917,-1.507,-2.097,-2.687]){
   for(const [y,h] of [[1.259,.512],[1.847,.453]])box(chassis,x,y,s*.896,.555,h,.019,trim)
  }
  for(const y of [.955,1.561]){
   box(chassis,-1.52,y,s*.89,2.924,.059,.02,iron)
   for(let j=0;j<21;j++)box(chassis,-.144-j*.137,y,s*.879,.051,.023,.005,dark)
  }
  body(-1.516,1.25,1.003*s,3.008,.842,.015,0x15483e)
  box(chassis,-1.548,1.245,1.017*s,2.826,.74,.018,sign).rotation.y=s<0?PI:0
  body(-3.537,1.623,s*.928,1.004,.885,.046,glass)
  body(-4.346,1.628,s*.912,.095,1.109,.078,white).rotation.z=-.58
  body(-3.007,1.613,s*.941,.147,.991,.094,white)
  body(-3.557,.901,s*.941,1.001,.637,.067,white)
  const windowShape=new T.Shape()
  windowShape.moveTo(-4.595,1.195);windowShape.lineTo(-4.031,2.025);windowShape.lineTo(-3.84,2.025)
  windowShape.lineTo(-3.84,1.195);windowShape.closePath()
  const tri=new T.ShapeGeometry(windowShape)
  tri.userData.transient=true
  const windowPane=new T.Mesh(tri,glass);windowPane.position.z=s*.934
  chassis.add(windowPane)
  for(const x of [-2.919,-1.53])box(chassis,x,1.904,1.003*s,.012,.421,.009,iron)
  box(chassis,-2.219,2.115,1.003*s,1.391,.012,.01,iron)
  body(-.881,1.786,s*1.013,1.292,.046,.039,dark)
  body(-2.753,1.749,s*1.013,.191,.043,.039,rubber)
  body(-2.141,.559,s*1.004,1.655,.089,.034,rubber)
  box(chassis,-3.569,.903,s*.979,.012,.602,.015,iron)
  body(-3.211,1.102,s*.982,.181,.036,.034,rubber)
  body(-4.037,1.321,s*1.018,.07,.092,.207,dark)
  body(-4.028,1.372,s*1.139,.147,.25,.107,dark)
  body(-5.194,1.024,s*.721,.071,.18,.346,dark)
  body(-5.231,1.051,s*.721,.014,.055,.31,0xecf3ef)
  body(-5.231,.998,s*.682,.014,.037,.228,alu)
  body(-5.233,.989,s*.852,.016,.06,.044,0xf5c559)
  body(-5.203,.704,s*.781,.052,.082,.182,0xf5c559)
  box(lamps,-5.232,.704,s*.781,.009,.067,.175,warningLight)
  rod(chassis,V(-4.68,1.239,s*.804),V(-4.581,1.366,s*.296),.012,rubber)
  rod(chassis,V(-4.578,1.371,s*.674),V(-4.582,1.367,s*.073),.013,rubber)
  body(.001,1.124,.964*s,.053,.619,.081,0x992115)
  body(.009,.98,s*.968,.052,.113,.083,0xfdb848)
  box(lamps,.038,.98,s*.968,.007,.107,.076,warningLight)
  body(.023,2.189,s*.968,.038,.055,.084,0xc73122)
  const door=group(frame,.019,.576,.912*s)
  door.name=s>0?'Hecktür links':'Hecktür rechts'
  // Open the panel around the tinted window so the cargo bay and door
  // frame remain visible from either side as the wing swings out.
  box(door,0,.364,-s*.454,.089,.739,.906,white)
  box(door,0,1.535,-s*.454,.089,.233,.906,white)
  for(const z of [.041,.867])box(door,0,1.076,-s*z,.089,.687,.08,white)
  box(door,0,1.076,-s*.454,.008,.692,.755,glass)
  for(const y of [.733,1.419])box(door,0,y,-s*.454,.096,.041,.782,rubber)
  for(const z of [.081,.827])box(door,0,1.076,-s*z,.096,.705,.038,rubber)
  soft(door,-.047,.376,-s*.449,.023,.518,.803,trim)
  for(const y of [.151,.49])for(const z of [.103,.794]){
   box(door,-.059,y,-s*z,.005,.015,.015,iron)
  }
  box(door,-.061,.144,-s*.451,.009,.038,.527,iron)
  box(door,-.062,.224,-s*.451,.009,.044,.527,white)
  soft(door,-.065,.568,-s*.622,.016,.051,.217,dark)
  soft(door,.062,.613,-s*.746,.038,.057,.168,dark)
  for(const y of [.156,1.399]){
   soft(door,.056,y,-s*.059,.044,.053,.168,iron)
   rod(door,V(.041,y-.051,0),V(.041,y+.051,0),.017,dark)
  }
  if(s<0)box(door,.054,.352,-s*.454,.026,.107,.511,plate)
  else soft(door,.054,.363,-s*.446,.022,.035,.194,iron)
  pack(door);doors.push([door,s])
  for(const x of [-4.18,-.935]){
   const w=group(frame,x,.352,s*.921)
   w.name='Rad'
   const tyre=new T.Mesh(tyreProfile,rubber)
   tyre.rotation.x=PI/2;tyre.castShadow=tyre.receiveShadow=true;w.add(tyre)
   for(const [r,a,b,c] of [[.224,-.121,.122,alu],[.186,.121,.129,iron],[.116,.128,.146,alu]]){
    rod(w,V(0,0,s*a),V(0,0,s*b),r,c)
   }
   for(let j=0;j<36;j++){
    const a=PI*j/18
    box(w,.346*sin(a),.346*cos(a),0,.032,.011,.165,dark).rotation.z=-a
   }
   for(let j=0;j<8;j++){
    const a=PI*j/4
    ball(w,.156*cos(a),.156*sin(a),.13*s,.047,.047,.015,rubber)
    rod(w,V(.081*cos(a),.081*sin(a),s*.145),V(.081*cos(a),.081*sin(a),s*.154),.012,iron)
   }
   pack(w);wheels.push(w)
   shade(frame,x,.006,s*.918,1.18,.527)
   line(chassis,Array.from({length:15},(_,j)=>V(x+.38*cos(j*PI/14),.36+.384*sin(j*PI/14),s*1.018)),.029,dark)
  }
 }
 body(.014,.464,0,.179,.107,1.926,dark)
 for(let i=-9;i<=9;i++)box(tread,.063,.521,i*.09,.065,.01,.018,iron)
 body(.023,2.252,0,.028,.049,.289,0xc73122)
 for(let i=-3;i<=3;i++)body(-1.597,2.303,.2*i,2.731,.021,.054,white)
 for(const x of [-2.62,-.52])body(x,2.31,0,.058,.054,1.981,iron)
 shade(frame,-2.636,.006,0,6.527,2.853,false,true)
 pack(chassis);pack(lamps)
 return {frame,pose(x,t,seconds){
  frame.position.set(x,0,street)
  lamps.visible=seconds>1.36&&Math.floor(seconds*3)%2===0
  for(const [door,s] of doors)door.rotation.y=-s*2.44*t
  for(const wheel of wheels)wheel.rotation.z=-x/.352
 },dispose:()=>glass.dispose()}
}

// One physical battery per purchased module. Delivery, the lift and the
// permanent installation all use the same feet, pitch and case models.
function shipment(order){
 if(order.kind==='ac'&&!order.pack)return acCabinet(order.acStorage,order.acPacks)
 if(order.kind!=='pack'&&order.kind!=='ac')return retrofitTower(order.dev,order.extraPacks||0,order.extraPack)
 const count=order.quantity||1,one=retrofitPack(order.from,order.pack,count===1)
 if(count===1)return one
 const stack=new T.Group(),size=one.userData.size
 stack.name='Zusatzakkus · '+count
 stack.userData={packCount:count,size:{...size,height:size.height*count}}
 for(let i=0;i<count;i++){
  const module=i===count-1?retrofitPack(order.from,order.pack,true):i?one.clone():one
  module.position.y=i*size.height
  stack.add(module)
 }
 return stack
}
function carton(parent,order,unit,pallet,print){
 const root=group(parent),base=group(root),walls=[],lids=[],grips=[],straps=group(root)
 const {width,height,depth}=unit.userData.size
 const w=max(.54,width+.128),d=max(.393,depth+.147),h=height+.12,y=pallet?.148:0
 const packs=unit.userData.packCount||0,tiers=packs+(order.kind==='pack'||order.kind==='ac'&&order.pack?0:1)
 const multi=tiers>1,pitch=multi?unit.userData.packPitch??unit.children[0].userData.size.height:0
 // Each sleeve is stripped from the top. Only the lowest sleeve opens out
 // on the floor, leaving enough room on a balcony or beside another tower.
 const foldHeight=multi?pitch+.04:h
 root.name='Versandkarton'
 const label=print(512,278,(c,a,b)=>{
  c.fillStyle='#efece3';c.fillRect(0,0,a,b)
  c.fillStyle='#194341';c.fillRect(0,0,a,63)
  c.font='bold 39px Arial';c.fillStyle='white';c.fillText('MINI POWER',16,47)
  c.fillStyle='#243338';c.font='bold 38px Arial';c.fillText(order.parts?.[0]?.name||order.name||order.dev,16,115,473)
  c.font='bold 30px Arial';c.fillText(order.kg+' kg',16,163);c.fillText('↑↑',426,166)
  for(let i=0;i<74;i++)c.fillRect(17+i*6,186,1+i*i%5,66)
 })
 const handleHeight=min(.31,.059+.55*h)
 if(pallet){
  for(const s of [-1,0,1]){
   for(const z of [-.508,0,.508])box(base,s*.39,.068,z,.121,.092,.146,0xb68758)
   box(base,s*.39,.012,0,.12,.024,1.2,0xd4a374)
   box(base,0,.111,s*.506,.915,.017,.127,0xc99662)
  }
  for(let i=-3;i<=3;i++)box(base,.137*i,.133,0,.123,.029,1.2,0xdfb07d)
 }
 box(base,0,y+.014,0,w,.028,d,kraft)
 soft(base,0,y+.046,0,w-.048,.033,d-.05,0xe9e5d7)
 for(const s of sides){
  const end=group(root,s*w/2,y+.023,0),face=group(root,0,y+.023,s*d/2)
  let low=0
  for(let i=0;i<Math.max(1,tiers);i++){
   const high=i===tiers-1||!multi?h:(i+1)*pitch+.04,span=high-low
   const E=i?group(root,s*w/2,y+.023+low,0):end
   const F=i?group(root,0,y+.023+low,s*d/2):face
   box(E,0,span*.5,0,.009,span,d,kraft)
   if(!pallet&&!multi){
    // The local Z axis of the parcel is the worker's fore/aft axis.
    // Grip centres coincide with the two hands after the quarter turn.
    const handle=group(E,0,handleHeight-.023,.102)
    handle.name='Tragegriff'
    grips.push(handle)
    for(const z of [-.068,.068]){
     box(handle,s*.006,0,z,.006,.056,.038,seal)
     rod(handle,V(s*.008,-.012,z),V(s*.067,0,z),.008,navy)
    }
    rod(handle,V(s*.067,0,-.074),V(s*.067,0,.074),.012,navy)
   }
   box(F,0,span*.5,0,w,span,.011,kraft)
   if(multi){
    box(E,0,span-.005,0,.011,.01,d,seal)
    box(F,0,span-.005,0,w,.01,.013,seal)
    F.name=E.name='Versandkarton · '+(i+1)+' / '+tiers
   }
   if(i===tiers-1||!multi)box(F,0,span*.512,.007*s,w*.49,min(span*.61,w*.265),.003,label).rotation.y=s<0?PI:0
   else box(F,-w*.22,span*.54,.007*s,.083,.05,.004,white)
   for(const j of sides)box(F,j*w*.471,span*.5,s*.008,.028,span,.007,seal)
   walls.push({s,end:E,face:F,i})
   low=high
  }
  const lid=group(walls.at(-1).face,0,multi?h-(tiers-1)*pitch-.04:h,-s*.005)
  lid.name='Kartonklappe'
  box(lid,0,0,-s*d*.25,w,.012,d*.501,kraft)
  box(lid,0,.007,-s*(d*.5-.017),w,.004,.034,seal)
  lids.push({s,lid})
  if(pallet){
   box(straps,s*w*.374,h+y+.036,0,.017,.007,d+.032,0x236b58)
   for(const z of sides)box(straps,s*w*.374,(h+y)*.5+.026,z*(d*.5+.013),.017,h+y+.019,.006,0x236b58)
  }
 }
 pack(base)
 const matting=shade(root,0,.004,0,w*1.72,d*2.33)
 // As the wall swings down, keep each lid's free edge just above the
 // same landing surface as its hinge (paving or pallet). Compensate for
 // the wall angle so it cannot drive the attached lid into the floor.
 const full=PI*.49,edge=.023+h*cos(full)+.005*sin(full)-.012
 const resting=PI+Math.asin(clamp(edge/(d*.501)))
 function open(u){
  const released=step(u,.025,.166)
  straps.visible=released<1
  straps.scale.x=1+.37*released
  // Peel one flap before the other, then lower each wall and attached
  // flap together. Keep the two hinges on the same local clock.
  for(const {s,lid} of lids){
   const clock=u-(s>0?.034:0),flap=step(clock,.166,.437),fold=step(clock,.44,.86)
   lid.rotation.x=s*(flap*2.94+(multi?0:fold*(resting-2.94-full)))
  }
  for(const {s,face,end,i} of walls){
   if(i){
    const t=step(u,.29+.35*(tiers-1-i)/(tiers-1),.54+.35*(tiers-1-i)/(tiers-1))
    face.position.z=s*(d/2+.24*t);end.position.x=s*(w/2+.24*t)
    face.scale.y=end.scale.y=1-t*t
    face.visible=end.visible=t<1
   }else{
    const clock=u-(s>0?.034:0)
    face.rotation.x=s*(multi?step(clock,.68,.963):step(clock,.44,.86))*full
    end.rotation.z=-s*step(u-(s<0?.024:0),multi?.62:.397,multi?.92:.793)*full
   }
  }
  // The flexible strap collapses against the wall before it lies flat.
  for(const grip of grips)grip.scale.x=1-.76*step(u,.32,.6)
  matting.visible=u>=0
 }
 return {root,w,h,d,y,open,foldHeight,multi,handleHeight,matting}
}
// Lift the hinged top before lowering the labelled front. The narrow
// sides retain the carrying handles and keep clear of the main carton.
function accessoryCarton(root,hub,extra,{w,h,d},handles,print){
 root.name=extra.name
 const tag=print(512,140,(c,a,b)=>{
  c.fillStyle='#fbf6eb';c.fillRect(0,0,a,b)
  c.fillStyle='#163a34';c.font='bold 41px Arial'
  c.fillText(extra.name,13,64,480)
  c.font='bold 32px Arial';c.fillText(extra.kg+' kg',13,117)
 })
 const body=group(root),lid=group(root,0,h,-d/2),front=group(root,0,.014,d/2)
 lid.name='Zubehör · Deckel';front.name='Zubehör · Stirnwand'
 box(body,0,.007,0,w,.014,d,kraft)
 box(body,0,h/2,-d/2,w,h,.006,kraft)
 for(const s of sides){
  box(body,s*(w/2-.003),h/2,0,.006,h,d-.006,kraft)
  if(handles){
   for(const z of [-.046,.046])rod(body,V(s*w/2,h*.54,z),V(s*(w/2+.059),h*.59,z),.008,navy)
   rod(body,V(s*(w/2+.059),h*.59,-.054),V(s*(w/2+.059),h*.59,.054),.011,navy)
  }
 }
 box(lid,0,.003,d/2,w,.006,d,kraft)
 box(lid,0,.007,d/2,w,.002,.046,seal)
 box(front,0,(h-.014)*.5,0,w,h-.014,.006,kraft)
 box(front,0,h*.58-.014,.004,w*.8,w*.218,.002,tag)
 pack(body)
 let tray
 return u=>{
  const lift=step(u,.27,.61)
  lid.rotation.x=-2.81*lift-.063*step(u,.49,.61)*(1-step(u,.61,.725))
  front.rotation.x=1.56*step(u,.535,.91)
  if(!tray&&u>.27){
   tray=group(root,0,.014,0)
   tray.name='Zubehör · Einlage'
   box(tray,0,.007,0,w-.017,.014,d-.013,0xe9e5d7)
   if(hub==='cable'){
    // Keep both STREAM elbows inside the insert, with a raised crossover
    // in the 0.55 m loop. Match the wire ends to the actual strain reliefs.
    for(const s of sides){
     const plug=retrofitHub('cable')
     const [x,,z]=plug.userData.ports.left
     plug.scale.z=-s
     plug.position.set(.04-x,.014,s*(.056+z));tray.add(plug)
    }
    line(tray,[V(.04,.032,-.056),V(-.03,.023,-.056),V(-.074,.022,-.024),
     V(-.054,.022,.031),V(-.013,.022,.034),V(.005,.022,-.003),V(-.03,.038,-.032),
     V(-.081,.038,.010),V(-.062,.023,.056),V(.04,.032,.056)],.0058,rubber,60)
   }else{
    const device=retrofitHub(hub)
    device.position.y=.014
    for(const mesh of device.children)if(mesh.name.endsWith(' / led'))mesh.visible=false
    tray.add(device)
   }
  }
  if(tray)tray.visible=u>.27
 }
}
// Plant the soles on the driveway, not in the frame of the rotating box.
// Each stride has one stationary foot and one moving foot, with a half-step
// at the two ends. Precompute only the landings, so seeking to any frame
// needs two interpolations and never depends on a previous render.
function footfalls(count,path,reverse=false,paired=false){
 const land=Array.from({length:count+1},(_,i)=>{
  const {cx,cz,a,arm=0,sill=0,wide=0}=path(i/count)
  return sides.map(s=>{
   const x=-arm-.12*sill-.157*wide+s*(.021+.042*wide),z=s*(.103+.035*sill+.082*wide)
   return {x:cx+x*cos(a)+z*sin(a),z:cz-x*sin(a)+z*cos(a),yaw:a-s*(.057+.167*wide)}
  })
 })
 const plants=[{},{}]
 return function sample(u,{cx,cz,a,arm=0}){
  const p=u*count,c=cos(a),s=sin(a)
  for(let i=0;i<2;i++){
   // On a sideways pivot the inside boot leads, then the outside boot
   // closes the gap. A passing stride here would cross the ankles.
   const k=paired?min(count-1,Math.floor(p)):2*Math.floor((p+.5-i)/2)+i
   const start=paired?k+i*.5:max(0,k-.5),end=paired?start+.5:min(count,k+.5)
   const f=clamp((p-start)/(end-start)),blend=f*f*(3-2*f)
   const from=land[paired?k:max(0,k-1)][i],to=land[min(count,k+1)][i]
   const x=mix(from.x,to.x,blend)-cx,z=mix(from.z,to.z,blend)-cz
   const plant=plants[i],swing=4*f*(1-f)*(paired?.84:end-start)
   plant.x=x*c-z*s+arm;plant.z=x*s+z*c
   plant.ground=laneHeight(cz+z)-laneHeight(cz)
   plant.yaw=mix(from.yaw,to.yaw,blend)-a
   plant.roll=(paired?-.065:reverse?.19:-.19)*sin(2*PI*f)*swing
   plant.lift=.067*swing*swing
  }
  return plants
 }
}
function parcelWalk(depth,lane,endX,endZ,second){
 const reach=.349+depth/2,inset=.073+depth/2,startZ=street+lane
 const lengths=[2,3,3,Math.round((startZ-endZ)/.54),2]
 function path(leg,u,x=-2.479){
  const at=i=>leg===i?u:leg>i?1:0
  const approach=at(0),pick=at(1),turn=at(2),run=at(3),release=at(4)
  const cx=x-inset+(inset+1.066)*pick+(1.413+endX)*step(run,0,.48)
  // Follow the bend into the gateway with the carton and the soles.
  // Feather the yaw at both ends of the lane change.
  const cz=mix(startZ,endZ,run),span=2*reach/(startZ-endZ)
  const yaw=Math.atan2((1.413+endX)*(step(run,0,.48)-step(run-span,0,.48)),2*reach)
  const a=PI-PI/2*turn-yaw
  const arm=reach+.78*(1-approach)+.41*release
  const sill=step(approach,.05,.97)*(1-step(pick,0,.24))
  const wide=step(run,.82,1)*(1-release)
  return {cx,cz,a,arm,sill,wide,approach,pick,run,release}
 }
 const walks=lengths.map((n,k)=>footfalls(n,u=>path(k,u),k===1||k===4,k===2))
 return (t,x)=>{
  const leg=t<.358?0:t<.465?1:t<.56?2:t<.967?3:4
  // Ramp up to a steady walking speed and brake before the squat.
  const r=clamp((t-.56)/.321),edge=.16
  const run=(r<edge?r*r/(2*edge):r>1-edge?1-edge-(1-r)**2/(2*edge):r-edge/2)/(1-edge)
  const u=leg===0?step(t,second?.235:.291,.347):leg===1?step(t,.358,.465):
   leg===2?step(t,.465,.56):leg===3?run:step(t,.967,1)
  const pose=path(leg,u,x)
  pose.plants=walks[leg](u,pose)
  pose.travel=(leg===2?1.065:.5325)*lengths[leg]*u
  pose.motion=leg===3?pulse(r,0,edge,1-edge,1):sin(PI*u)
  return pose
 }
}
// Pivot over a fixed point before heading back to the van. On a two-box
// order the return trip also ends with a quarter-turn to face the open door.
function returnWalk(startX,startZ,vanZ){
 const fetch=vanZ!=null,endZ=vanZ??startZ+3.05,steps=fetch?14:6
 function path(k,u){
  const r=k===1?u:k>1?1:0,q=clamp((r-.45)/.55)
  const x=fetch?(-2.479-.073+.349+.78):startX
  const cx=mix(startX,x,step(r,.45,1)),cz=mix(startZ,endZ,r)
  const heading=Math.atan2((startX-x)*6*q*(1-q)/.55,endZ-startZ)
  const a=k===0?PI/2-PI*u:-PI/2-heading-(k===2?PI/2*u:0)
  return {cx,cz,a}
 }
 const counts=fetch?[3,steps,2]:[3,steps]
 const walks=counts.map((n,k)=>footfalls(n,u=>path(k,u),false,k!==1))
 return t=>{
  const turn=fetch?.149:.29,stop=fetch?.88:1
  const k=t<turn?0:!fetch||t<stop?1:2
  const u=k===0?step(t,0,turn):k===1?step(t,turn,stop):step(t,stop,1)
  const pose=path(k,u)
  pose.plants=walks[k](u,pose)
  pose.travel=(k===1?.5325:1.065)*counts[k]*u
  pose.motion=(k===1?1:.34)*sin(PI*u)
  return pose
 }
}
function freight(parent,order,unit,print,pallet){
 const root=group(parent),cart=group(root),payload=group(cart),jack=group(cart),carrier=group(root)
 const cartonGroup=group(payload),boxInfo=carton(cartonGroup,order,unit,pallet,print)
 cartonGroup.name='Sendung'
 const vehicle=group(root)
 vehicle.name='Lieferfahrzeug';carrier.name='Zusteller'
 const truck=pallet?lorry(vehicle,print):null
 const move=pallet?palletJack(jack,1.2,false):null
 const bus=pallet?null:van(vehicle,print),person=pallet?null:parcelPorter(carrier)
 const {w,h,d,y}=boxInfo
 const upright=order.dev==='eco5'||order.acStorage==='streamac5000'
 const actor=person?.root
 // A pallet carries both cartons. For parcel service the same driver makes
 // two trips, leaving the first box on the path when going back for the hub.
 const extra=order.kind==='parallel'&&order.hub&&!order.parts?.[1]?.pack?order.parts?.[1]:null
 const addOn=extra&&group(root)
 const twoTrips=!!(addOn&&!pallet)
 // Include the Dock's projecting sockets, cardboard and foam insert.
 const small=order.hub==='cable'?{w:.289,h:.098,d:.209}:order.hub==='dock'?{w:.498,h:.39,d:.244}:{w:.498,h:.34,d:.214}
 // Set the second parcel down beyond the first box's longest wing.
 // This clearance includes both handles, so nothing slides at the cut.
 const secondStop=-max(1.075,w/2+boxInfo.foldHeight+small.w/2+.102),secondZ=landing-.356,secondLane=-.461
 const firstWalk=!pallet&&parcelWalk(d,twoTrips?.305:0,0,landing,false)
 const secondWalk=twoTrips&&parcelWalk(small.d,secondLane,secondStop,secondZ,true)
 const fetchWalk=twoTrips&&returnWalk(0,landing+.349+d/2+.41,street+secondLane)
 const leaveWalk=!pallet&&returnWalk(twoTrips?secondStop:0,
  (twoTrips?secondZ:landing)+.349+(twoTrips?small.d:d)/2+.41)
 const footsteps=shoeShadows(pallet?jack:carrier)
 const skid=loadShadow(root,pallet?1.2:w,pallet?.934:d)
 const accessoryPad=addOn&&loadShadow(root,small.w,small.d)
 const openAccessory=addOn&&accessoryCarton(addOn,order.hub,extra,small,twoTrips,print)
 function positionAccessory(opening){
  if(!addOn)return
  // Keep the smaller box alongside the equipment in transit. At the
  // unpacking cut the other parcel has already been set clear of the lids.
  openAccessory(opening??-1)
  if(twoTrips)return
  const owner=opening!=null?root:payload
  if(owner!==addOn.parent)owner.add(addOn)
  if(opening!=null){
   addOn.position.set(-1.178,0,secondZ)
   addOn.rotation.y=0
  }else{
   addOn.position.set(0,.148,-d/2-.155)
   addOn.rotation.y=PI
  }
 }
 const end=[1.53,1.514,landing+2.821]
 function palletShot(t){
  const x=-7.45+13.8*braking(t/.19,1.8)
  const lower=step(t,.442,.565),load=step(t,.318,.433)
  truck(x,step(t,.186,.292),step(t,.228,.319),lower,t*9.588)
  const z=street,run=step(t,.556,.898),turn=2.46,straight=7.45-1.947-turn
  const bend=turn*PI/2,total=straight+bend+street-turn-landing
  const distance=total*run,a=clamp((distance-straight)/bend)*PI/2
  const cx=x+1.947-2.95*(1-load)+min(straight,distance)+turn*sin(a)
  const cz=z-turn*(1-cos(a))-max(0,distance-straight-bend)
  const lift=step(t,.292,.326)*(1-step(t,.888,.914)),ground=mix(bed,deck,lower)*(1-step(distance,.56,1.88))
  cart.position.set(cx,ground,cz);cart.rotation.y=a
  payload.rotation.y=-PI/2;payload.position.y=.044*lift
  const out=step(t,.914,1)
  jack.position.x=-2.51*out
  const pump=sin(PI*step(t,.292,.327))+sin(PI*step(t,.885,.915))
  move(t*24,distance+2.95*load-2.51*out,max(sin(PI*load),sin(PI*run),sin(PI*out)),.044*lift,pump,sin(2*a)*.69)
  carrier.visible=false
  if(t<.2)return shot([x-10.81,2.52,23.04],[x-3.85,1.54,17.5])
  if(t<.563)return shot([-.736,2.809-lower*.722,13.933],[-6.729+load*.972,1.846-.799*lower,17.48])
  return shot([cx+3.29,1.934,cz-3.77],[cx-.603*cos(a),.73,cz+.595*sin(a)])
 }
 function vanShot(t,second=false){
  const x=-2.479+10.3*braking(t/.216,1.875)
  // The driver leaves both doors open while returning for the accessory.
  bus.pose(x,second?1:step(t,.221,.313),t*9.588)
  const pack=second?small:boxInfo
  const {d,w,h}=pack
  const {cx,cz,a,arm,sill,approach,release,travel,motion,plants}=(second?secondWalk:firstWalk)(t,x)
  const raised=step(t,.358,.44),down=step(t,.881,.957)
  const sway=-.009*motion*cos(4*PI*travel/1.065)*raised
  const y0=(mix(.601,max(.671,1.005-h/2),raised)+sway)*(1-down)
  if(twoTrips){
   if(second){
    cart.position.set(0,0,landing)
    cart.rotation.y=0
   }else{
    addOn.position.set(x-.073-small.d/2,.601,street+secondLane)
    addOn.rotation.y=PI/2
   }
  }
  const parcel=second?addOn:cart
  parcel.position.set(cx,y0,cz)
  // The face held against the chest stays parallel to it throughout the
  // quarter-turn. Solve both wrists in that same basis, not an interpolation
  // between the dimensions of two perpendicular projections of the box.
  parcel.rotation.y=a-PI/2
  carrier.visible=t>.217
  carrier.position.set(cx,0,cz);carrier.rotation.y=a
  const reach=.349+d/2
  actor.position.set(-arm,0,0)
  const held=approach*(1-release),grip=w*.5+(second?.059:.067)
  const carried=y0+(second?h*.59:boxInfo.handleHeight)
  const hands=sides.map(s=>V(mix(.104,reach-(second?0:.102),held),mix(.788,carried,held),
   s*mix(.215,grip,step(approach,0,.58)*(1-step(release,.5,1)))))
  const clasp=step(t,.347,.358)*(1-step(t,.957,.967))
  const bend=approach*(.145+.2*(1-raised)+.99*down)
  person.pose(t*15,travel,motion,plants,{bend,grips:hands,held,sill,release,clasp,narrow:grip<.23})
  if(t<.22)return shot([x-7.811,2.17,21.556],[x-2.638,1.146,17.5])
  if(t<.517)return shot([cx+3.161,1.79,cz-2.57],[cx,.982,cz])
  return shot([cx+2.408,1.592,cz-2.199],[cx,.805,cz+.36])
 }
 function returning(time,{cx,cz,a,travel,motion,plants}){
  carrier.position.set(cx,0,cz);carrier.rotation.y=a
  actor.position.x=0
  person.pose(time,travel,motion,plants)
 }
 function bothParcels(t){
  if(t<=.44)return vanShot(t/.44)
  if(t>=.66)return vanShot(mix(.22,1,(t-.66)/.34),true)
  vanShot(1)
  const u=(t-.44)/.22
  returning(15+4*u,fetchWalk(u))
  const {x,z}=carrier.position
  return shot([x+2.86,1.817,z-2.47],[x,.905,z])
 }
 function pose(t,opening){
  const drop=Math.min(1,t/.799),leave=step(t,.8,1)
  const chosen=pallet?palletShot(drop):twoTrips?bothParcels(drop):vanShot(drop)
  positionAccessory(opening)
  jack.visible=t<.846
  if(t>.799){
   carrier.visible=!pallet&&t<.922
   if(carrier.visible)returning(15+12*(t-.799),leaveWalk((t-.799)/.123))
   // Raise the empty deck first. Fold it only at bed level, then drive
   // away using the same wheel positions as on arrival.
   const departure=1.5*(12*max(0,t-.902))**2*(1-braking((t-.902)/.098,2))
   if(pallet)truck(-7.45-departure,1-step(t,.852,.898),1-step(t,.8,.849),1-step(t,.8,.852),t*12)
   else bus.pose(-2.479-departure,1-step(t,.812,.899),t*12)
  }
  vehicle.visible=opening==null
  boxInfo.open(opening??-1)
  boxInfo.matting.visible=false
  const floor=laneHeight(cart.position.z)
  cart.position.y+=floor
  if(!pallet)carrier.position.y=laneHeight(carrier.position.z)
  footsteps.update()
  // The fork raises the payload, while the cart origin stays on the deck.
  skid.update(cart,pallet?payload.position.y:cart.position.y-floor,pallet?cart.position.y:floor)
  if(accessoryPad){
   const onPallet=addOn.parent===payload,lift=addOn.position.y
   if(!onPallet)addOn.position.y+=laneHeight(addOn.position.z)
   accessoryPad.update(addOn,onPallet?1:lift)
  }
  unit.visible=true
  unit.position.set(0,y+.063,0)
  if(unit.parent!==cartonGroup)cartonGroup.add(unit)
  if(opening==null){
   if(leave>0){
    const rise=max(0,h-.84)
    const center=twoTrips?secondStop*.5:0
    chosen.eye.lerp(V(center+1.43,1.52+rise,landing-2.87-rise),leave)
    chosen.target.lerp(V(center,.428+rise*.54,landing),leave)
   }
   return chosen
  }
  carrier.visible=false;jack.visible=false
  const retreat=step(opening,.66,1)
  if(addOn){
   const span=w/2+boxInfo.foldHeight+.042,reach=d+boxInfo.foldHeight+.047
   const upper=max(.682,h+y+d/2+.054)
   return fitRig(new T.Box3(V(-1.47,0,landing-max(reach,.76)),V(span,upper,landing+reach)),11,.49)
  }
  if(upright||boxInfo.multi){
   const upper=max(h+y+.21,1.544+.302*retreat)
   return fitRig(new T.Box3(V(-.978,-.015,landing-.408),V(1.413+.399*retreat,upper,landing+.492)),17,.296)
  }
  return shot(end,[.267,.714+y*.614,landing])
 }
 return {root,pose,dispose(){
  bus?.dispose();footsteps.dispose();skid.dispose();accessoryPad?.dispose()
 }}
}

// Each lead grows along a fixed sagging curve. Its moving plug and the final
// jack use the same local datum as the permanently installed hardware.
function lead(root,from,to,side,stationary=false,route=null,branch=null){
 const hold=group(root),cord=group(hold)
 const pv=from.y<.151
 const drop=max(.202,min(from.y,to.y)-.105)
 const tips=route||(pv?[from,from.clone().add(V(0,0,.061)),V(from.x,.181,.44),
   V(mix(from.x,to.x,.453),.202,.433),V(to.x,max(.202,to.y-.057),.369),to.clone().add(V(0,0,.073)),to]
  :[from,from.clone().add(V(0,0,.078)),V(mix(from.x,to.x,.23),drop,.283),
   V(mix(from.x,to.x,.843),drop+.012,.297),to.clone().add(V(0,0,.078)),to])
 hold.name=pv?'PV · Modul':'AC · Verbindung'
 const path=route?cordCurve(tips):new T.CatmullRomCurve3(tips)
 const segments=route?88:48
 const tube=new T.TubeGeometry(path,segments,pv?.0055:.0075,7,false)
 tube.userData.transient=true
 const mesh=new T.Mesh(tube,paint(pv?0x32353b:0x192837));mesh.castShadow=true;cord.add(mesh)
 const plug=group(cord)
 let landingPair
 if(branch?.pair){
  // The cutaway uses one jacket until it splits at the twin glands.
  landingPair=group(hold)
  branch.mount(landingPair,false)
  const fork=tips.at(-1),stem=fork.clone().addScaledVector(branch.axis,-.019)
  for(const n of sides)rod(landingPair,fork,stem.clone().addScaledVector(branch.up,n*branch.pitch),.0037,dark)
 }else if(branch){
  plug.scale.setScalar(.32)
  if(branch.first)branch.mount(hold)
 }
 if(!branch?.pair){
  rod(plug,V(0,0,-.044),V(0,0,.005),.018,dark)
  rod(plug,V(0,0,-.017),V(0,0,-.007),.019,side?0x32aa9c:orange)
 }
 const flare=ball(hold,0,0,0,.032,.032,.032,0x68f9e3)
 let last=-1
 const direction=V(),forward=V(0,0,1)
 return (t,flow)=>{
  const u=clamp(t)
  hold.visible=u>0
  if(!hold.visible)return
  if(u!==last){
   tube.setDrawRange(0,42*Math.round(segments*u))
   if(landingPair)landingPair.visible=u>.975
   path.getPointAt(u,plug.position)
   plug.quaternion.setFromUnitVectors(forward,path.getTangentAt(u,direction))
   last=u
  }
  flare.visible=!stationary&&flow>0
  if(flare.visible)path.getPointAt((flow*2.7+side*.4)%1,flare.position)
 }
}
function terminal(unit,key,i,at){
 const a=unit.userData[key]
 return V(...(i==null?a:a[i%a.length])).add(at)
}
function pvRoute(node,base,port,input,host,index){
 const {rearPorts,sidePorts,size}=node.userData
 if(!rearPorts&&!sidePorts)return null
 const sign=sidePorts?Math.sign(port.x-base.x):host?1:-1
 const x=base.x+sign*(size.width/2+.049+.014*(3-index))
 const z=rearPorts?port.z-.044-.017*index:port.z
 const front=.282+.019*index
 const line=[input,input.clone().add(V(0,0,.064)),V(input.x,.211,.427),
  V(x,.211,.427),V(x,.211,front),V(x,port.y,front),V(x,port.y,z)]
 if(rearPorts)line.push(V(port.x,port.y,z))
 return [...line,port]
}
function worksite(parent,order,unit,g,print,resources,loaned,incoming){
 const work=group(parent,0,.012,landing),rack=group(work),bench=group(work)
 const swapping=order.kind==='swap',parallel=order.kind==='parallel',adding=order.kind==='pack'
 const paired=retrofitParallel(g)
 const installed=retrofitTowers(g).map(({dev,packs,pack})=>retrofitTower(dev,packs,pack))
 const towers=swapping?[unit]:parallel?[...installed,unit]:installed
 const target=adding?order.tower??0:0,tower=installed[target]
 const hubID=order.hub||paired?.hub,joined=hubID==='cable'
 const hub=hubID&&!joined?retrofitHub(hubID):null
 const devices=[...installed,hub].filter(Boolean)
 for(const model of devices){work.add(model);loaned.push(model)}
 const w1=tower.userData.size,w2=unit.userData.size
 const wh=hub?.userData.size,sizes=towers.map(t=>t.userData.size)
 const row=towerRow(sizes,wh),oldX=row.x[target],centre=row.hubX
 const finalX=parallel?row.x.at(-1):oldX
 const mainY=.17
 const peak=mainY+max(w1.height+(adding?w2.height:0),...sizes.map(s=>s.height),.38)
 const high=max(1.48,peak+.35)
 const end=V(finalX,mainY,adding?(w1.depth-w2.depth)*.5:0)
 const before=installed.map((node,i)=>node.position.set(row.x[i],mainY,0).clone())
 const after=towers.map((node,i)=>node===unit?end:before[i].clone())
 if(adding)after[target].y+=w2.height
 const grid=V(-max(1.014,row.width/2+.249),.537,-.125)
 const width=max(2.84,row.width+.98)
 // In a paired installation the incoming pack approaches from the front,
 // supported by a sliding table, clear of the second machine and Gateway.
 const slideIn=adding&&towers.length>1
 const tray=slideIn&&group(work,oldX,mainY,.316)
 if(tray){
  tray.name='Einschub · Zusatzakku'
  const length=w2.depth+.335
  for(const s of sides){
   box(tray,s*(w2.width/2+.033),-.032,length*.5,.034,.064,length,iron)
   box(tray,s*(w2.width/2+.033),-.008,length-.07,.035,.017,.141,amber)
  }
  box(tray,0,-.038,length*.5,w2.width+.037,.036,length,dark)
  for(let i=0;i<9;i++){
   const z=.042+i*(length-.065)/8
   rod(tray,V(-w2.width*.533,-.017,z),V(w2.width*.533,-.017,z),.016,alu)
  }
  pack(tray)
 }
 for(const x of [-width*.5,width*.5]){
  soft(rack,x,high/2,-.323,.062,high,.074,iron)
  soft(rack,x,.045,-.144,.193,.068,.608,dark)
 }
 // Free-standing service frame. The isolated work view never changes the
 // house anchor, the output calculation, the cable graph or any saved pose.
 soft(rack,0,high*.5,-.363,width,high,.061,0x939fa1)
 for(let i=0;i<6;i++)box(rack,(i-2.5)*width/6,high/2,-.326,.009,high,.013,0x707f82)
 const maxBench=adding&&g.dev==='sbmax'
 box(rack,0,mainY-(maxBench?.0495:.051),0,width,.099,.654,0xb6b9b5)
 // Temporary shop fixture bolted to the worktop. Detach it while
 // lifting, then fasten the final stack at the new battery levels.
 const brace=count=>{
  if(!maxBench||!count)return null
  const support=group(work,oldX,mainY,0)
  maxRestraint(support,maxMount({size:w1,f:{id:'ground'},base:0},count))
  pack(support)
  return support
 }
 const formerBrace=brace(tower.userData.packCount)
 const finalBrace=brace(tower.userData.packCount+(order.quantity??1))
 box(rack,0,mainY-.118,0,width-.05,.126,.623,0x49555d)
 box(rack,0,mainY-.028,.33,width,.036,.012,0x40504b)
 shade(work,0,.003,0,width*1.17,1.187,false,true)
 const mark=print(1024,106,(c,w,h)=>{
  c.fillStyle='#153d39';c.fillRect(0,0,w,h)
  c.fillStyle='#efad40';c.fillRect(0,0,24,h)
  c.fillStyle='white';c.font='bold 56px Arial';c.fillText('MINI POWER    /    SERVICE',67,74)
 })
 box(rack,0,high-.146,-.324,1.151,.119,.022,mark)
 const isolator=group(work,grid.x,grid.y,-.219)
 soft(isolator,0,0,0,.235,.355,.193,white)
 soft(isolator,0,.016,.097,.171,.189,.014,navy)
 soft(isolator,0,.021,.11,.08,.157,.021,0x36434a)
 const lever=group(isolator,0,.034,.125)
 soft(lever,0,0,.037,.081,.042,.093,0xd45327)
 const status=mat(0xb9faf2,{emissive:0x42d5a1});resources.push(status)
 soft(isolator,0,.137,.097,.104,.018,.009,status)
 const rail=group(work,0,high+.022,.002),hoist=group(rail)
 for(const s of sides){
  box(rail,s*(width*.5-.071),0,-.162,.074,.071,.436,iron)
  box(bench,s*(width*.5-.071),.074,.136,.115,.134,.237,dark)
 }
 box(rail,0,0,0,width,.083,.086,amber)
 box(rail,0,-.056,0,width,.028,.115,iron)
 soft(hoist,0,-.026,0,.226,.139,.161,orange)
 const yoke=soft(hoist,0,-.113,0,.62,.042,.063,dark)
 const chains=sides.map(s=>{
  const wire=box(work,0,0,0,.013,.21,.019,dark)
  const clamp=group(work)
  soft(clamp,0,0,.012,.046,.075,.122,amber)
  box(clamp,-s*.024,0,.012,.006,.064,.112,rubber)
  return {wire,clamp,s}
 })
 const links=[],previous=[]
 const inlet=grid.clone().add(V(0,-.108,.011))
 const grouped=bankGroups(g),bundled=initialTowerCount(g)>1
 // The service bench disconnects a single lead per wired tracker.
 const ids=g.dev==='sbmax'?[...new Set(g.cables)]:
  Array.from({length:max(1,g.plan.count)},(_,i)=>g.cables?.[i]||i+1)
 const former=retrofitInputs(ids,installed.length,bundled,grouped)
 const inputs=parallel?retrofitInputs(ids,towers.length,bundled,grouped):former
 function pvWire(i,input,prior,kind,slot){
  const {tower:index,port:jack}=(prior?former:inputs)[i]
  const node=(prior?installed:towers)[index],base=(prior?before:after)[index]
  const j=jack-1,port=terminal(node,'pv',j,base)
  const route=pvRoute(node,base,port,input,index,j)
  if(route&&kind>1){
   const side=node.userData.sidePorts,axis=side?V(-1,0,0):V(0,0,-1),spread=side?V(0,0,1):V(0,1,0)
   const branch=branchEnd(route,{kind,slot,side,axis,spread,xt:node.userData.id.startsWith('sxt')})
   return lead(work,input,branch.tip,i%2,prior,branch.line,{...branch,first:slot===0})
  }
  if(route&&['sbmax','solix','solix4','eco5','sxt500','sxt500pro','sf2400pro','zen'].includes(node.userData.id)){
   const side=node.userData.sidePorts,axis=side?V(Math.sign(port.x-base.x),0,0):V(0,0,-1)
   const frame=side?sidePair(node.userData.id,V(0,1,0),V(0,0,1)):{up:V(1,0,0),pitch:.012}
   const pair=mc4End(route,{axis,...frame})
   pair.line.at(-1).addScaledVector(axis,.019)
   return lead(work,input,port,i%2,prior,pair.line,{...pair,axis,pair:true})
  }
  return lead(work,input,port,i%2,prior,route)
 }
 for(const [i,{tower,port}] of inputs.entries()){
  const input=V(row.x[tower]+(port-2.5)*.069,.111,.348)
  const kind=grouped?ids.filter(c=>c===ids[i]).length:1
  const slot=grouped?ids.slice(0,i).filter(c=>c===ids[i]).length:0
  if(slot===0){
   rod(rack,input.clone().add(V(0,0,-.038)),input,.027,dark)
   rod(rack,input,input.clone().add(V(0,0,.009)),.019,i%2?0x4ab7b2:orange)
  }
  input.x+=(slot-(kind-1)/2)*.012
  previous.push(pvWire(i,input,true,kind,slot))
  links.push(pvWire(i,input,false,kind,slot))
 }
 pack(rack);pack(bench)
 const hubY=hub?max(.325,mainY+(min(...sizes.map(s=>s.height))-wh.height)*.68):0
 const hubZ=hub?-.322+wh.depth/2:0
 if(hub)hub.position.set(centre,hubY,hubZ)
 // Replay the old wiring during isolation. Only the test view uses the
 // new host assignment, new head height and the extra hub inlet together.
 function wireBank(nodes,bases,prior){
  const first=nodes[0],feeders=[]
  let shared=terminal(first,'ac',null,bases[0]),gridPath
  if(nodes.length>1&&hub){
   for(const [i,node] of nodes.entries()){
    const out=terminal(node,'ac',null,bases[i]),target=terminal(hub,'pv',i,hub.position)
    feeders.push(lead(work,out,target,i,prior,acRoute(node,bases[i],out,target,i,.179,mainY)))
   }
   shared=terminal(hub,'ac',null,hub.position)
   gridPath=[shared,V(shared.x,shared.y,.372),V(shared.x,.238,.372),
    V(grid.x,.238,.372),V(grid.x,inlet.y,.372),inlet]
  }else{
   if(nodes.length>1&&joined){
    const a=terminal(first,'parallel',null,bases[0])
    const b=terminal(nodes[1],'parallel',null,bases[1])
    feeders.push(lead(work,a,b,1,prior,directRoute(a,b)))
   }
   if(first.userData.sidePorts||first.userData.rearPorts)
    gridPath=acRoute(first,bases[0],shared,inlet,0,.279,mainY)
  }
  return [...feeders,lead(work,shared,inlet,1,prior,gridPath)]
 }
 previous.push(...wireBank(installed,before,true))
 const feeders=wireBank(towers,after,false),mains=feeders.pop()
 const existing=indicatorLights(devices,resources)
 function pose(o,t){
  const ph=o.phase,off=ph==='isolate',remove=ph==='remove',place=ph==='place',connect=ph==='connect',test=ph==='test'
  if(unit.parent!==work)work.add(unit)
  const install=test||connect?1:place?t:0
  if(formerBrace)formerBrace.visible=off&&t<.94
  if(finalBrace)finalBrace.visible=install>=.96
  const power=off?1-step(t,.13,.61):test?step(t,.375,.667):0
  lever.rotation.x=.67-power*1.33
  status.color.setHex(power>.5?0x74f4cd:0x494747)
  status.emissiveIntensity=power
  existing.set(power)
  incoming.set(test?power:0)
  const lift=step(install,.038,.255),slide=step(install,.264,.739),drop=step(install,.76,.952)
  const handover=remove?step(t,.15,.861):swapping&&!off?1:0
  const staging=parallel?min(width*.5-w2.width*.5-.088,max(.952,finalX+.586)):.896
  const startX=slideIn?oldX:adding?min(.838,oldX+.892):staging
  const shift=adding?0:.155
  unit.visible=!off&&!remove
  unit.position.copy(end);unit.position.x=mix(startX,end.x,slide)
  unit.position.y+=shift*(lift-drop)
  if(tray){
   unit.position.z+=(.329+w2.depth*.65)*(1-slide)
   tray.visible=place
   tray.scale.z=1-.999*drop
  }
  tower.position.set(oldX-.898*handover,mainY+.189*sin(PI*handover),0)
  if(adding)tower.position.y+=lift*(w2.height+.102)-drop*.102
  tower.visible=!swapping||off||remove
  if(hub){
   hub.visible=!!paired||install>.604
   if(!paired){
    const hook=step(install,.61,.985)
    hub.position.x=centre
    hub.position.y=hubY+.427*(1-hook)
    hub.position.z=hubZ+.175*(1-hook)
   }
  }
  const held=adding||remove?tower:unit
  const size=held.userData.size
  const active=(place&&t<.98||remove&&t<.961)
  rail.visible=active
  hoist.position.x=held.position.x
  yoke.scale.x=size.width+.121
  for(const {wire,clamp,s} of chains){
   wire.visible=clamp.visible=active
   const y=held.position.y+size.height*.65
   const x=held.position.x+s*(size.width*.5+.027)
   wire.scale.y=high-.091-y;wire.position.set(x,(high-.091+y)/2,0)
   clamp.position.set(x,y,0)
  }
  const n=o.connections||1,count=test?n:connect?(o.connected||0)+t:0
  const quality=step(t,.49,.966)
  for(const set of previous)set(off?1-step(t,.547,.986):0,0)
  links.forEach((show,j)=>show(swapping?count-j:parallel?count-inputs[j].tower:count,test?quality:0))
  feeders.forEach((show,i)=>show(count-(parallel?joined?1:i:0),test?quality:0))
  mains(step(count,n-.28,n),test?quality:0)
  if(!remove&&(towers.length>1||adding||unit.userData.sidePorts||unit.userData.rearPorts)){
   const left=off||test||connect?grid.x-.143:-row.width*.5-.135
   const right=max(.289,row.width*.5+.147,place?startX+w2.width*.5+.095:0)
   const top=place?high+.086:max(.785,peak+.057)
   const front=place&&tray?.965:.475
   const bounds=new T.Box3(V(left,.03,landing-.328),V(right,top,landing+front))
   // The lifting table is viewed across its direction of travel. At test
   // time both silver faces and the two distinct Gateway sockets are visible.
   const angle=place&&tray?(target?23:-23):place?17:towers.length>1?-12:-23
   return fitRig(bounds,angle,place?.274:.219)
  }
  const top=max(.64,peak)
  const radius=max(.851,top*.643)
  if(off)return shot([-1.624,1.156,landing+1.626],[-.641,.499,landing])
  if(remove)return shot([.153,1.129,landing+2.011],[-.411,.466,landing])
  const dist=place?max(radius*3.084,high*1.72):radius*2.421
  const focus=place?(.332-.289*slide):0
  const aim=place?.476*high:top*.515
  return shot([focus+dist*.337,aim+dist*.316,landing+dist],[focus,aim,landing])
 }
 return {work,pose,dispose:existing.restore}
}

export function makeRetrofitScene(parent,g,site){
 const order=g.retrofit?.order
 if(!order)return null
 const root=group(parent),resources=[],print=printFactory(resources)
 root.name='Mini Power · Nachrüstung'
 const pv=order.kind==='panel',swap=order.kind==='swap',ac=order.kind==='ac'
 const unit=pv?null:shipment(order)
 // An AC expansion delivers only the purchased packs. At the installation
 // cut the existing A17E2 head is re-seated on the completed stack.
 const installed=ac&&order.pack?acCabinet(order.acStorage,order.acPacks):unit
 const loaned=unit?(installed===unit?[unit]:[unit,installed]):[]
 const incoming=unit&&indicatorLights(loaned,resources)
 incoming?.set(0)
 // The game can mount just a single step when it resumes a saved order.
 // Defer both rigs until needed to avoid reloading the lorry per plug.
 let delivery,station
 function update(state,aspect=16/9,fov=aspect<.625?55:41,viewport){
  const o=state.retrofit?.order||order,t=clamp(o.progress||0)
  const arriving=['unread','delivery','collect'].includes(o.phase)||!swap&&o.phase==='unpack'||ac&&!site?.acPosition
  if(arriving)delivery??=pv?moduleDelivery(root,order,print,fitRig,g.plan.id):freight(root,order,unit,print,order.ship?order.ship==='pallet':order.kg>=40)
  else if(ac)station??=acInstallation(root,installed,site,incoming,fitRig)
  else if(!station&&swap){
   const parcel=carton(root,order,unit,false,print)
   parcel.root.add(unit)
   unit.position.set(0,.063,0)
   station=swapSite(root,g,o,site,parcel,resources)
   station.work.add(parcel.root)
  }else station??=pv?moduleInstallation(root,order,g,site,fitRig,resources):worksite(root,order,unit,g,print,resources,loaned,incoming)
  if(delivery)delivery.root.visible=arriving
  if(station)station.work.visible=!arriving
  if(swap&&!arriving)unit.visible=!['place','connect','grid','test'].includes(o.phase)
  const [x0,y0,x1,y1]=viewport||(aspect<.85?[.03,.095,.97,.743]:[.017,.083,.983,.819])
  const tx=max(.12,x1-x0)*aspect,ty=max(.14,y1-y0)
  const zoom=max(1,.82/ty,1.199/tx)*Math.tan(41*PI/360)/Math.tan(fov*PI/360)
  const half=Math.tan(fov*PI/360)
  const view=arriving?delivery.pose(o.phase==='delivery'?t:1,o.phase==='unpack'?t:null):station.pose(o,t,tx*half,ty*half)
  const dir=view.eye.clone().sub(view.target)
  if(arriving&&o.phase==='delivery'&&t<.22)dir.z=min(dir.z,5.86/zoom)
  if(view.distance){
   view.eye.copy(view.target).addScaledVector(dir,view.distance(tx*half,ty*half))
  }else view.eye.copy(view.target).addScaledVector(dir,zoom)
  view.shiftX=(x0+x1-1)/2;view.shiftY=(1-y0-y1)/2
  return view
 }
 function dispose(){
  station?.dispose?.()
  incoming?.restore()
  for(const m of loaned)m.removeFromParent()
  root.removeFromParent();clean(root);delivery?.dispose?.()
  for(const r of resources)r.dispose()
 }
 // In the diagram, draw the same post-upgrade wiring and panel frames
 // without a second survey. A station is absent while the truck arrives.
 return {root,update,dispose,get panels(){return pv&&station?.panels}}
}
