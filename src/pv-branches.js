// One paired accessory per occupied multi-module MPPT. The two mouldings
// share only a drawing frame. Each has its own output and two or three arms.
import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
import {sideOffset} from './storage-terminals.js'

const V=(...xyz)=>new T.Vector3(...xyz)
const cache=new Map(),resin=new T.MeshStandardMaterial({vertexColors:true,roughness:.48,metalness:.12})
const length=.079,span=(kind,i)=>(i-(kind-1)/2)*(kind===3?.024:.033)
const black=0x171b1f,grip=0x303338,boot=0x25282c,inside=0x070b0e

// Short moulded flexes, complementary noses and retaining clips, following
// SOLIX A17V0012 and AE1033Z1-84. Compress the real cable lengths to the
// existing game sockets. Only a loose pair in the tray lies side by side.
function mould(kind,side,packed,xt){
 const parts=[],Y=V(0,1,0),total=packed?.09:length
 function add(piece,color){
  const c=new T.Color(color),rgb=new Float32Array(piece.attributes.position.count*3)
  for(let i=0;i<rgb.length;i+=3)c.toArray(rgb,i)
  piece.setAttribute('color',new T.BufferAttribute(rgb,3))
  parts.push(piece)
 }
 function stem(a,b,r,color,r2=r,sx=1,n=10){
  const dir=b.clone().sub(a)
  const piece=new T.CylinderGeometry(r2,r,dir.length(),n)
  piece.applyQuaternion(new T.Quaternion().setFromUnitVectors(Y,dir.normalize()))
  if(sx!==1)piece.scale(sx,1,1)
  add(piece.translate(...a.clone().lerp(b,.5).toArray()),color)
 }
 function flex(a,b){
  const mid=(a.z+b.z)*.5
  const path=new T.CubicBezierCurve3(a,V(a.x,a.y,mid),V(b.x,b.y,mid),b)
  add(new T.TubeGeometry(path,9,.00184,7),boot)
  return path
 }
 function plug(p,dir,male){
  const at=(z,x=0,y=0)=>V(p.x+x,p.y+y,p.z+dir*z)
  const shell=(a,b,r,c,q=r)=>stem(at(a),at(b),r,c,q)
  if(male){
   shell(.0001,.0073,.00265,black)
   shell(0,.00022,.00174,inside)
   shell(.0069,.008,.00333,0x899093)
   shell(.0079,.0117,.0056,black)
   for(const k of [-1,1]){
    stem(at(.01,k*.0044),at(.0049,k*.0053),.00079,boot,.00064)
    stem(at(.0058,k*.0051),at(.0044,k*.00545),.00104,grip,.00051)
   }
  }else{
   shell(.0001,.0021,.0059,black)
   shell(0,.00029,.00383,inside)
   shell(.0017,.0117,.00473,boot,.00577)
   for(const k of [-1,1]){
    stem(at(.003,k*.00464),at(.011,k*.00532),.00095,black)
    stem(at(.004,k*.0048,.00034),at(.009,k*.00533,.00034),.0006,inside)
   }
  }
  shell(.0114,.0124,.00593,grip)
  shell(.0123,.0134,.00452,inside)
  shell(.0132,.0184,.00563,grip,.00515)
  shell(.0184,.0203,.00515,boot,.00331)
  for(let i=0;i<6;i++){
   const a=Math.PI*i/3,x=Math.cos(a),y=Math.sin(a)
   stem(at(.0135,.00552*x,.00552*y),at(.0183,.00511*x,.00511*y),.00048,black,.0004,1,5)
  }
 }
 for(const sign of [-1,1]){
  const cx=packed?sign*(kind===3?.025:.019):0,cy=packed?0:sign*.009
  const [dy,dz]=side?sideOffset(xt?'sxt500':'solix'):[.012,0]
  const root=packed?V(cx,0,0):V(sign*dz,sign*dy,0)
  const mid=total*.46,at=z=>V(cx,cy,z)
  plug(root,1,sign<0)
  flex(root.clone().setZ(.0198),at(mid-.007))
  stem(at(mid-.0075),at(mid-.004),.00342,black,.00363)
  stem(at(mid-.004),at(mid+.002),.00363,boot,.0057,kind===3?1.32:1)
  stem(at(mid+.002),at(mid+.006),.0057,boot,.00593,kind===3?1.32:1)
  for(let j=0;j<kind;j++){
   const lane=j-(kind-1)/2
   const tip=packed?V(cx+lane*(kind===3?.015:.021),0,total):V(span(kind,j),sign*.0085,total)
   const start=V(cx+lane*.005,cy,mid+.0053)
   const lead=flex(start,tip.clone().setZ(total-.0198))
   if(kind===3&&sign<0){
    // Separate inline sleeves on the female trio.
    stem(lead.getPoint(.55),lead.getPoint(.82),.00365,grip,.00342)
    stem(lead.getPoint(.655),lead.getPoint(.715),.00389,black)
   }
   plug(tip,-1,sign>0)
  }
 }
 const geometry=mergeGeometries(parts)
 geometry.translate(0,0,-total*.5)
 for(const part of parts)part.dispose()
 return geometry
}

// Cached geometry, common to the open carton, the loose lead, and the plant.
export function showBranch(parent,kind,side=true,packed=false,xt=false){
 if(kind!==2&&kind!==3)return null
 const key=kind+(packed?8:xt?12:side?0:4)
 if(!cache.has(key))cache.set(key,mould(kind,side,packed,xt))
 const item=new T.Mesh(cache.get(key),resin)
 item.name='Y-Stecker · '+kind+' → 1 · Paar'
 item.userData.branch=kind
 item.castShadow=item.receiveShadow=true
 parent.add(item)
 return item
}

// Cable lengths retain the centreline down to the physical socket. Replace
// only the visible last bend by the individual branch landing points.
export function branchEnd(pts,{kind,slot,spread,axis,side,xt,travel,collector=false}){
 const socket=pts.at(-1),up=V().crossVectors(axis,spread).normalize()
 // On the array the same fixed body serves every arm. A centre module
 // can drop directly onto it with no intermediate bend to replace.
 const scale=collector?1:Math.min(1,socket.distanceTo(pts.at(-2))/.057)
 const tip=socket.clone().addScaledVector(axis,length*scale).addScaledVector(spread,span(kind,slot))
 const shoulder=tip.clone().addScaledVector(axis,.013*scale)
 const line=pts.slice(0,collector?-1:-2)
 line.push(shoulder,tip)
 const shift=axis.clone().multiplyScalar((travel??(side?.039:.018))*scale)
 function mount(parent,loose=false){
  const item=showBranch(parent,kind,side,false,xt)
  item.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(spread,up,axis))
  item.scale.z=scale
  const centre=socket.clone().addScaledVector(axis,length*.5*scale)
  item.position.copy(centre)
  if(loose)item.position.add(shift)
  return amount=>item.position.copy(centre).addScaledVector(shift,amount)
 }
 return {line,tip,up,shift,mount,collector}
}
