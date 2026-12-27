// SKU 31002, loose MC4-Evo 2 field connectors, not the prewired Y pair.
// Stäubli MA273 p.1 and SOL-MC4-Evo-2-11014101 p.7. Dimensions in mm.
// Mould details and contact lengths are visual estimates from the product.
import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'

const dark=0x101114,pa=0x232428,edge=0x393a3e,seal=0x090b0d,tin=0xd4d3d0
const pitchX=68,pitchZ=82,tilt=.14,rise=5.7
let mould
function makePair(){
 const plastic=[],metal=[],base=[],feet=[]
 let parts=plastic,x=0,y=0
 function add(geo,color){
  geo.translate(x,y,0)
  const c=new T.Color(color),col=new Float32Array(geo.attributes.position.count*3)
  for(let i=0;i<col.length;i+=3)c.toArray(col,i)
  geo.setAttribute('color',new T.BufferAttribute(col,3))
  parts.push(geo)
 }
 function turn(color,profile,sides=12){
  add(new T.LatheGeometry(profile.map(([z,r])=>new T.Vector2(r,z)),sides).rotateX(Math.PI/2),color)
 }
 function rib(color,r,z,w,h,d,a=0,slope=0){
  add(new T.BoxGeometry(w,h,d).rotateY(slope).translate(r,0,z).rotateZ(a),color)
 }
 function gland(){
  // Open cable entry, scalloped end collar and axial grip flutes.
  turn(seal,[[-35.7,4.35],[-28,4.35],[-28,0]])
  turn(pa,[[-35.7,4.35],[-35.7,6.1],[-34.8,6.6],[-29.5,8],[-28.9,8.9],
   [-17.2,8.9],[-17,9.4],[-14.2,9.4],[-13.65,8.9],[-13.65,6.9],[-7.6,6.9]])
  for(let j=0;j<12;j++){
   const a=j*Math.PI/6
   rib(edge,8.95,-23,.72,1.8,11.8,a)
   rib(0x303136,7.37,-32.2,1.1,2.7,5.6,a,.24)
  }
  // Small exposed portion of the screw thread, with helical lead.
  const points=[]
  for(let i=0;i<=36;i++){
   const a=i*Math.PI/6
   points.push(new T.Vector3(6.96*Math.cos(a),6.96*Math.sin(a),-13.6+i*.151))
  }
  add(new T.TubeGeometry(new T.CatmullRomCurve3(points),36,.56,4),edge)
 }
 function body(socket){
  gland()
  // Recesses in the moulded grip separated by longitudinal webs.
  const end=socket?9.5:35.7,n=socket?2:5
  const shape=[[-8.3,6.85],[-8.1,9.1],[-6.3,9.3],[-5.7,8.1],[-4.8,8.1]]
  for(let i=0;i<n;i++){
   const t=-4.5+6.6*i
   shape.push([t,8.6],[t+1.3,7.15],[t+4.9,7.15],[t+6.1,8.6])
  }
  shape.push([end-1,9.4],[end,9.1],[end,socket?4.1:5.7])
  turn(pa,shape)
  for(let j=0;j<4;j++){
   const a=j*Math.PI/2
   rib(0x28292c,8.03,(end-7)/2,1.81,4.7,end+5.9,a)
   for(let i=0;i<n;i++){
    const recess=new T.BoxGeometry(1.34,4.2,3.3)
    add(recess.rotateX(.48).translate(7.16,0,-1.45+6.6*i).rotateZ(a+.78),dark)
   }
  }
  if(socket){
   // KBT4 socket has the long hollow insulating nose and two sprung tabs.
   turn(0x292a2e,[[9.3,4.7],[10,4.8],[11.4,4.8],[12,4.18],[30.9,4.18],[31.4,3.83],[31.4,2.95]])
   turn(seal,[[31.4,2.95],[16,2.95],[16,0]])
   turn(seal,[[11.1,4.4],[11.6,5.04],[13.2,5.04],[13.64,4.1]])
   for(const a of [0,Math.PI]){
    rib(pa,7.9,14.4,1.42,5.15,12.5,a)
    rib(edge,8.68,16.75,1.46,5.15,4.3,a,-.31)
    rib(0x303135,7.85,19.5,1.65,5.14,2.75,a,-.14)
   }
  }else{
   // Recessed KST4 plug, open bore, opposed catch windows at the mouth.
   turn(seal,[[35.7,5.7],[19.1,5.7],[19.1,0]])
   for(const a of [0,Math.PI]){
    rib(seal,8.54,31.9,1.65,4.3,7.6,a)
    rib(dark,7.44,35.58,1.88,5.5,.24,a)
    rib(edge,8.65,34.8,1.12,6.1,1.73,a)
   }
  }
 }
 function terminal(socket){
  // Tin-plated rolled contacts are supplied beside the two housings.
  // Open crimp wings and the smaller pin distinguish the two parts.
  const R=socket?2.8:2,end=socket?13.5:18
  turn(tin,[[-8.2,2.55],[-7.5,2.82],[-3.4,2.82],[-2.8,2.5],[-2,2.5],
   [-1.6,2.85],[.2,2.85],[1.3,R],[end-.45,R],[end,R-.3],[end,R-.72]],12)
  turn(0x586165,[[end,R-.72],[end-7,R-.72],[end-7,0]],12)
  rib(0x777e81,-1.95,-11.6,1,4.25,7.5,Math.PI/2)
  for(const z of [-10.2,-11.6,-13])rib(0x474e51,-1.44,z,.32,4,.46,Math.PI/2)
  for(const a of [0,Math.PI]){
   add(new T.BoxGeometry(.78,4.7,7.5).rotateZ(-.14).translate(2.23,.32,-11.55).rotateY(a),tin)
  }
  rib(0x6a6e71,R,7,.16,.31,10,Math.PI/2)
 }
 // Light tray with a shallow, contrasting well for each loose component.
 for(const sign of [-1,1]){
  const socket=sign>0
  parts=base;x=sign*17;y=2
  rib(0xd8d5cd,0,0,33.6,4,81.6)
  feet.push(base.at(-1))
  x=sign*11.45;y=4.09
  rib(0x9a9993,0,0,18.3,.19,73)
  x=sign*27.4
  rib(0x6a6b69,0,0,10.5,.19,42)
  parts=plastic;x=sign*11.45;y=13.58
  body(socket)
  parts=metal;x=sign*27.4;y=7.03
  terminal(socket)
 }
 function finish(group,name,roughness,metalness){
  const geometry=mergeGeometries(group)
  geometry.rotateX(-tilt).translate(0,rise,0).scale(.001,.001,.001)
  for(const g of group)g.dispose()
  return {geometry,name,material:new T.MeshStandardMaterial({vertexColors:true,roughness,metalness})}
 }
 // Tilt the insert towards the inspection camera. Extend only the underside
 // of the two foam blocks, so they rest on the bottom along their full length.
 for(const slab of feet){
  const p=slab.attributes.position
  for(let i=0;i<p.count;i++)if(p.getY(i)<1){
   const z=p.getZ(i)
   p.setY(i,-rise*Math.cos(tilt)-z*Math.sin(tilt))
   p.setZ(i,-rise*Math.sin(tilt)+z*Math.cos(tilt))
  }
  slab.computeVertexNormals()
 }
 return [finish(base,'Einlage',.86,0),finish(plastic,'PV-KST4 + PV-KBT4',.43,.07),finish(metal,'Crimpkontakte',.29,.62)]
}

export function looseMC4(tray,qty,width,depth){
 // Keep the entire receipt visible in one layer, at natural size whenever
 // possible. Larger sets use a single uniform inspection scale.
 let cols=1,scale=0
 for(let c=1;c<=qty;c++){
  const k=Math.min(1,width*1000/(c*pitchX),depth*1000/(Math.ceil(qty/c)*pitchZ))
  if(k>scale||k===scale&&c*pitchX<Math.ceil(qty/cols)*pitchZ){cols=c;scale=k}
 }
 const rows=Math.ceil(qty/cols),slot=new T.Matrix4()
 tray.name='MC4-Evo 2 · Paar'
 tray.userData.pairs=qty
 tray.scale.setScalar(scale)
 for(const {geometry,material,name} of mould??=makePair()){
  const mesh=new T.InstancedMesh(geometry,material,qty)
  mesh.name=name
  mesh.castShadow=mesh.receiveShadow=true
  for(let i=0;i<qty;i++){
   const row=Math.floor(i/cols),count=Math.min(cols,qty-row*cols)
   slot.makeTranslation((i%cols-(count-1)*.5)*pitchX*.001,0,(row-(rows-1)*.5)*pitchZ*.001)
   mesh.setMatrixAt(i,slot)
  }
  tray.add(mesh)
 }
}
