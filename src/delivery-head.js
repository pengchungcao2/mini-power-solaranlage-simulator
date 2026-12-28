// The web character uses the project's MakeHuman adult head (CC0) and
// custom glasses and hard hat. No network request or asynchronous load.
import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
/*!
fflate 0.8.2, MIT License

Copyright (c) 2023 Arjun Barrett

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/
import {unzlibSync} from 'three/addons/libs/fflate.module.js'
import packed from './delivery-head-mesh.js'
import {sceneBytes} from './scene-bytes.js'

const skin=new T.MeshStandardMaterial({vertexColors:true,roughness:.72})
const lenses=new T.MeshStandardMaterial({vertexColors:true,transparent:true,opacity:.115,roughness:.13,depthWrite:false})
const smooth=T.MathUtils.smoothstep
const pivot=new T.Vector3(-.0242,-.0933,0)
const collar=new T.Vector3(.008,.586,0)
let source

// Positions in the compact mesh are hundredths of a millimetre. Keep the
// authored normals on eyelids, rims and the continuous jaw-to-neck surface.
function decode(){
 const raw=unzlibSync(sceneBytes(packed))
 const data=new DataView(raw.buffer,raw.byteOffset,raw.byteLength),parts={}
 let offset=0
 const u16=()=>data.getUint16((offset+=2)-2,true)
 const coord=()=>data.getInt16((offset+=2)-2,true)*.00001
 while(offset<raw.length){
  const id=raw[offset++],count=u16(),size=u16()*3
  const positions=new Float32Array(count*3),normals=new Float32Array(count*3)
  const colors=new Uint8Array(count*3),indices=new Uint16Array(size)
  const poses=Array.from({length:id===46?3:id===47?1:0},()=>new Float32Array(count*3))
  for(let i=0;i<positions.length;i+=3){
   for(let j=0;j<3;j++)positions[i+j]=coord()
   for(let j=0;j<3;j++)normals[i+j]=(raw[offset++]-127)/127
   for(let j=0;j<3;j++)colors[i+j]=raw[offset++]
   for(const pose of poses)for(let j=0;j<3;j++)pose[i+j]=coord()
  }
  for(let j=0;j<size;j++)indices[j]=u16()
  parts[id]={positions,normals,colors,indices,poses}
 }
 return parts
}

function part(id,second){
 const {positions,normals,colors,indices,poses}=source[id],geo=new T.BufferGeometry()
 const p=positions.slice(),rgb=new Float32Array(colors.length),c=new T.Color()
 const tone=second&&(id===40||id===47)?[.81,.68,.62]:second&&id===44?[.94,1.31,2.38]:[1,1,1]
 for(let i=0;i<p.length;i+=3){
  c.setRGB(colors[i]*tone[0]/255,colors[i+1]*tone[1]/255,colors[i+2]*tone[2]/255,T.SRGBColorSpace)
  if(id===40||id===47){
   // Soft occlusion beneath the jaw and brim, also visible on the
   // low-power renderer without a real-time shadow map.
   const neck=smooth(-p[i+1],.077,.137),under=smooth(-normals[i+1],.06,.79)
   const brim=smooth(p[i+1],.012,.045)*smooth(p[i],.01,.066)
   c.multiplyScalar((1-.34*neck)*(1-.18*under)*(1-.19*brim))
  }
  c.toArray(rgb,i)
  if(second&&id===40){
   // A broader chin and cheek, leaving the sockets and eyewear in place.
   const jaw=smooth(-p[i+1],.025,.086)*smooth(p[i],.01,.066)
   p[i+2]*=1+.09*jaw
   p[i]-=.003*jaw
  }
 }
 geo.setAttribute('position',new T.BufferAttribute(p,3))
 geo.setAttribute('normal',new T.BufferAttribute(normals,3))
 geo.setAttribute('color',new T.BufferAttribute(rgb,3))
 geo.setIndex(new T.BufferAttribute(indices,1))
 geo.morphTargetsRelative=true
 if(poses.length)geo.morphAttributes.position=poses.map(a=>new T.BufferAttribute(a,3))
 return geo
}

export function porterHead(parent,second){
 source??=decode()
 const group=new T.Group()
 group.name='Kopf · Schutzhelm'
 const skull=new T.Bone(),neck=new T.Bone()
 skull.add(neck);neck.position.copy(pivot)
 const geometry=mergeGeometries([40,41,42,44,45].map(i=>part(i,second)))
 const pos=geometry.attributes.position
 const indices=new Uint16Array(pos.count*4),weights=new Float32Array(pos.count*4)
 for(let i=0;i<pos.count;i++){
  const w=smooth(-pos.getY(i),.079,.155)*smooth(-pos.getX(i),-.080,-.047)
  indices[4*i+1]=1;weights[4*i]=1-w;weights[4*i+1]=w
 }
 geometry.setAttribute('skinIndex',new T.BufferAttribute(indices,4))
 geometry.setAttribute('skinWeight',new T.BufferAttribute(weights,4))
 const head=new T.SkinnedMesh(geometry,skin)
 head.add(skull);head.bind(new T.Skeleton([skull,neck]))
 geometry.addEventListener('dispose',()=>head.skeleton.dispose())
 const lens=new T.Mesh(part(43,second),lenses)
 const eyes=new T.Mesh(part(46,second),skin),lids=new T.Mesh(part(47,second),skin)
 for(const mesh of [head,lens,eyes,lids]){
  mesh.geometry.userData.transient=true
  mesh.castShadow=mesh!==lens;mesh.receiveShadow=true
  group.add(mesh)
 }
 parent.add(group)
 const offset=new T.Vector3(),blinks=second?[5.8,9.9,13.2,17.4,19.5,23.5]:[6.9,10.6,12.9,16.3,18.8,22.7,25.1]
 return function aim(body,t,steer,pump,phase,motion,parcel=false){
  const pulse=(a,b,c,d)=>smooth(t,a,b)*(1-smooth(t,c,d))
  const wait=pulse(9.2,9.89,10.75,11.45),lower=pulse(20.3,21.8,22.7,23.8)
  const side=second?-1:1,arrival=second?21.91:22.39
  const retreat=pulse(arrival+.27,arrival+1.15,25.11,25.91)
  // The two workers check one another on the lift, anticipate the corner,
  // then look to the free side while walking back with the empty forks.
  const turn=parcel?.31*pulse(6.75,7.3,7.88,8.36)-.22*pulse(11.9,12.25,12.63,13.07):
   steer*.5+side*(retreat*.61-wait*.39)
  const down=Math.min(1,Math.max(pump,.74*lower,.48*pulse(4.4,5.6,6.45,7.19)))
  const yaw=turn+.011*Math.sin(1.37*t+side)+.009*motion*Math.cos(phase)
  const pitch=-.073-(parcel?.412:.217)*down+.092*Math.abs(turn)+.009*motion*Math.cos(2*phase)
  group.rotation.set(.019*turn+.009*motion*Math.sin(phase),yaw,pitch,'YXZ')
  // Lower neck vertices follow the jacket. The skull turns around the
  // cervical joint and keeps the eyes steady through chest roll and lean.
  group.position.copy(collar).applyQuaternion(body.quaternion).add(body.position)
   .sub(offset.copy(pivot).applyQuaternion(group.quaternion))
  neck.quaternion.copy(group.quaternion).invert().multiply(body.quaternion)
  const look=parcel?.39*pulse(6.49,6.73,6.99,7.72)-.23*pulse(11.8,12.08,12.42,12.73):
   side*(pulse(9.02,9.15,9.51,9.97)-pulse(arrival+.13,arrival+.29,arrival+.63,arrival+1.09))-.46*turn
  const gaze=eyes.morphTargetInfluences
  gaze[0]=Math.max(0,-look);gaze[1]=Math.max(0,look);gaze[2]=.19+.81*down
  let blink=0
  for(const time of blinks)if(t>=time&&t<time+.234)blink=pulse(time,time+.078,time+.114,time+.234)
  lids.visible=blink>.08
  lids.morphTargetInfluences[0]=Math.max(0,(blink-.2)/.8)
 }
}
