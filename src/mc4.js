// Visual study of the split locking arms, slotted sleeve and gland:
// https://portal.staubli.com/content/dam/ecs/catalogs-brochures/RE/SOL-MC4-11014112-en.pdf
// The pair is one game action. Model dimensions and coloured identification
// bands are illustrative and are not connector compatibility information.
import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
import {pitch} from './hms-terminals.js'

const V=(...xyz)=>new T.Vector3(...xyz)
const Z=V(0,0,1),Y=V(0,1,0),black=0x14181c,grip=0x30353b,slot=0x070b0e,red=0xe74736
const resin=new T.MeshStandardMaterial({vertexColors:true,metalness:.14,roughness:.48})
const tailLength=.035
const pairs=new Map()
function batch(){
 const parts=[]
 function add(shape,colour){
  const c=new T.Color(colour),rgb=new Float32Array(shape.attributes.position.count*3)
  for(let i=0;i<rgb.length;i+=3)c.toArray(rgb,i)
  shape.setAttribute('color',new T.BufferAttribute(rgb,3))
  parts.push(shape)
 }
 function finish(name){
  const geometry=mergeGeometries(parts)
  for(const p of parts)p.dispose()
  const mesh=new T.Mesh(geometry,resin)
  mesh.name=name;mesh.castShadow=mesh.receiveShadow=true
  return mesh
 }
 return {add,finish}
}
// One connector half. The mating plane is at z=0. The barrel, cable gland
// and the depth of the hollow insert stay rigid throughout the insertion.
function coupler(add,sign,pin,matrix,separation=pitch){
 const place=g=>g.translate(0,sign*separation,0).applyMatrix4(matrix)
 function lathe(colour,points){
  const body=new T.LatheGeometry(points.map(([z,r])=>new T.Vector2(r/1000,z/1000)),10)
  add(place(body.rotateX(Math.PI/2)),colour)
 }
 function strip(x,y,z,w,h,d,angle,c){
  const part=new T.BoxGeometry(w/1000,h/1000,d/1000)
  add(place(part.translate(x/1000,y/1000,z/1000).rotateZ(angle)),c)
 }
 lathe(black,[[-35,3.2],[-34,5.6],[-32,6.1],[-29,6.2],[-27,7.7],[-18,7.8],[-17,6.6],[-16,6.6],[-15,7.4],[-3,7.3],[-1,6.6],[0,6.6],[0,4.35],[-14,4.35],[-14,0]])
 lathe(sign>0?red:slot,[[-32,6.25],[-31.5,6.65],[-28.5,6.65],[-28,6.2]])
 lathe(grip,[[-27,7.65],[-26,8.05],[-18.5,8.05],[-18,7.65]])
 for(let i=0;i<12;i++)strip(8,0,-22.2,1.1,1.65,7.5,i*Math.PI/6,0x44484a)
 for(let i=0;i<4;i++){
  const turn=i*Math.PI/2
  strip(7.25,0,-10,1,4,8,turn,slot)
  strip(7.15,0,-4,1.4,6,2.4,turn,grip)
 }
 // Light marks stay visible on black insulation even in a shaded cutaway.
 for(const a of [0,Math.PI]){
  strip(7.95,0,-12,.35,.85,4.6,a,0xd4dcde)
  if(sign===1)strip(7.95,0,-12,.35,4.6,.85,a,0xd4dcde)
 }
 if(pin){
  lathe(grip,[[-2,4.15],[1.5,4.15],[2,3.85],[12.5,3.85],[13,3.5],[13,2.39]])
  lathe(slot,[[13,2.39],[5,2.39],[5,0]])
  for(const a of [0,Math.PI]){
   strip(8.27,0,1.3,1.05,3.7,14,a,grip)
   strip(7.86,0,7.36,1.88,3.8,2,a,black)
  }
 }else{
  lathe(grip,[[-3,7.3],[-1,7.45],[0,6.9],[0,4.35],[-2,4.35]])
  lathe(slot,[[0,4.32],[-13,4.32],[-13,0]])
 }
}
const orientation=(axis,up)=>new T.Matrix4().makeBasis(V().crossVectors(up,axis),up,axis)

// A closed inline connection with a gland 35 mm either side of the
// mating plane. The module enters along +Z and the optimizer along −Z.
export function matedMC4(sign){
 const key='inline/'+sign
 if(!pairs.has(key)){
  const {add,finish}=batch()
  coupler(add,sign,sign>0,new T.Matrix4(),0)
  coupler(add,sign,sign<0,new T.Matrix4().makeRotationY(Math.PI),0)
  pairs.set(key,finish('MC4 · '+(sign>0?'+':'−')))
 }
 return pairs.get(key).clone()
}

export function hmsHarness(root,layout){
 const {add,finish}=batch()
 const span=(a,b,r,c)=>add(new T.CylinderGeometry(r,r,a.distanceTo(b),12)
  .applyQuaternion(new T.Quaternion().setFromUnitVectors(Y,b.clone().sub(a).normalize()))
  .translate(...a.clone().lerp(b,.5).toArray()),c)
 function tail({start,axis,tip,sign,inside},pole){
  const source=start.clone().addScaledVector(Y,pole*.0059)
  const target=tip.clone().addScaledVector(Y,pole*pitch).addScaledVector(axis,-tailLength)
  // Keep the first few millimetres straight through the strain relief. A
  // slight sag between gland and plug keeps the two jackets independent.
  const bend=inside?.025:Math.abs(target.x-source.x)*(pole?.45:.54)
  const path=new T.CubicBezierCurve3(source,source.clone().add(V(sign*bend,0,.001)),
   target.clone().addScaledVector(axis,inside?-.031:-bend*.88).add(V(0,pole?.001*pole-.004:-.009,0)),target)
  add(new T.TubeGeometry(path,15,pole?.0034:.0056,9,false),black)
  span(source.clone().add(V(-sign*.001,0,0)),source.clone().add(V(sign*.006,0,0)),pole?.0052:.008,grip)
  const sleeve=t=>source.clone().add(V(sign*t,0,0))
  span(sleeve(.001),sleeve(.003),pole?.0058:.0103,black)
  span(sleeve(.006),sleeve(.0082),pole?.0045:.0075,0x44484c)
  if(!pole){
   // The separate, larger AC connector has a different nose and colour.
   const at=z=>tip.clone().addScaledVector(axis,z)
   span(target,at(-.019),.009,black)
   span(at(-.022),tip,.013,grip)
   for(let j=0;j<3;j++)span(at(-.017+.004*j),at(-.015+.004*j),.014,black)
   span(at(-.002),at(.0005),.011,slot)
  }
 }
 for(const pair of layout.dc){
  const transform=orientation(pair.axis,Y).setPosition(pair.tip)
  for(const sign of [-1,1]){
   tail(pair,sign)
   coupler(add,sign,sign>0,transform)
  }
 }
 tail(layout.ac,0)
 const harness=finish('HMS · MC4 + AC')
 harness.userData.pairs=layout.dc.length
 root.add(harness)
 return harness
}

export function mc4End(pts,{axis,up,pitch:separation=pitch},pins=[]){
 // Short approach on batteries, including installations backed by a wall.
 const flush=separation!==pitch
 const socket=pts.at(-1),shift=axis.clone().multiplyScalar(flush?.021:.046)
 const at=z=>socket.clone().addScaledVector(axis,z)
 const line=pts.slice(0,-2)
 const tip=at(tailLength)
 // On a wall the route goes from the ground to a short wall stand-off,
 // then through several square turns. Guide only the free sleeve through
 // broad curves. Explicit route pins and measured cable runs stay intact.
 const rise=line.at(-1),wall=line.at(-2),foot=line.at(-3),leg=line.at(-4)
 const pinned=p=>pins.some(q=>q.distanceToSquared(p)<1e-10)
 if(leg&&rise.distanceTo(socket)<.17&&wall.distanceTo(rise)<.12&&
    rise.y<socket.y-.067&&foot.y<rise.y-.043&&!pinned(rise)&&!pinned(wall)){
  line.splice(-2)
  const approach=at(flush?.067:.093)
  const bend=approach.clone().lerp(rise,.72)
  if(!pinned(foot)&&foot.distanceTo(leg)>.12){
   // Start the rising sweep before the foot of the wall, not at a kink.
   const a=foot.clone().lerp(leg,Math.min(.5,.188/foot.distanceTo(leg)))
   const b=foot.clone().lerp(bend,.63)
   line.pop()
   // A small lateral sweep on rear sockets keeps the returning jacket
   // visible when it runs back under the shelf towards the panel.
   const arc=foot.clone()
   if(flush&&Math.abs(up.y)<.05)arc.addScaledVector(up,-.047)
   line.push(...new T.QuadraticBezierCurve3(a,arc,b).getPoints(6))
  }
  const from=line.at(-1)
  const end=tip.clone().lerp(approach,.32)
  line.push(...new T.CubicBezierCurve3(from,bend,approach,end).getPoints(9).slice(1))
 }else line.push(at(flush?.062:.103))
 line.push(tip)
 function mount(parent,loose){
  if(!pairs.has(separation)){
   const {add,finish}=batch()
   for(const sign of [-1,1])coupler(add,sign,sign<0,new T.Matrix4(),separation)
   pairs.set(separation,finish('MC4 · Modul + / −'))
  }
  const head=pairs.get(separation).clone()
  head.quaternion.setFromRotationMatrix(orientation(axis.clone().negate(),up))
  const gap=t=>head.position.copy(socket).addScaledVector(shift,t)
  gap(loose?1:0)
  parent.add(head)
  return gap
 }
 return {line,shift,up,mount,pitch:separation}
}
