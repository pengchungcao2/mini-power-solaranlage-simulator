// node UE5/Tools/BakePorter.mjs
// The web porters share the project's custom adult MakeHuman head, PPE
// and gaze shapes. Source attribution is in Models/head-adult.obj (CC0).
import {readFileSync,writeFileSync} from 'node:fs'
import {deflateSync} from 'node:zlib'
import {BufferGeometry,Float32BufferAttribute,MathUtils} from 'three'

const models={}
for(const name of ['head','gaze']){
 const path=new URL('../SourceArt/Models/'+name+'.json',import.meta.url)
 for(const mesh of JSON.parse(readFileSync(path,'utf8')).meshes)models[mesh.id]=mesh
}

// Remove the concealed plug from MakeHead.trim_neck. Loft the same edge
// loop into the fleece, retaining one continuous surface below the jaw.
function throat(m){
 const v=m.vertices,edge=new Map(),cut=-11.81
 m.triangles=m.triangles.filter(face=>face.every(i=>v[i][2]>=cut))
 for(const face of m.triangles)for(let k=0;k<3;k++){
  const i=face[k],j=face[(k+1)%3]
  if(v[i][2]===cut&&v[j][2]===cut)edge.set(i,j)
 }
 const start=[...edge.keys()].sort((a,b)=>v[b][1]-v[a][1])[0]
 const loop=[],length=[]
 let perimeter=0
 for(let i=start;edge.has(i);){
  const j=edge.get(i)
  loop.push(i);length.push(perimeter);edge.delete(i)
  perimeter+=Math.hypot(v[j][0]-v[i][0],v[j][1]-v[i][1])
  i=j
  if(!edge.has(i)&&i!==start)throw Error('Open jaw edge')
 }
 if(edge.size||loop.length<16)throw Error('Check MakeHead neck cut')
 let row=loop
 for(const [z,width,depth,blend,light] of [
  [-12.18,5.36,4.85,.30,.83],[-12.84,5.45,4.96,.68,.89],
  [-13.84,5.58,5.18,.97,1],[-15.17,5.85,5.58,1,.95],[-17.42,6.53,6.21,1,.73],
  [-19.22,7.27,6.56,1,.58]
 ]){
  const next=loop.map((index,k)=>{
   const [x,y]=v[index],a=2*Math.PI*length[k]/perimeter
   const X=x*(1-blend)-blend*width*Math.sin(a)
   const Y=y*(1-blend)+blend*(depth*Math.cos(a)-2.42)
   const rgb=[174,115,86].map((c,j)=>Math.round(v[index][j+8]*(1-blend)+c*blend*light))
   return v.push([X,Y,z,0,0,0,0,0,...rgb])-1
  })
  for(let i=0;i<row.length;i++){
   const j=(i+1)%row.length
   m.triangles.push([row[j],row[i],next[i]],[row[j],next[i],next[j]])
  }
  row=next
 }
 // The old head tapered to a cap inside a separate neck. Restore the
 // posterior profile and soften the join under the jaw before skinning.
 const smooth=MathUtils.smoothstep,links=new Map()
 for(const face of m.triangles)for(const i of face){
  if(v[i][2]>-6.2)continue
  if(!links.has(i))links.set(i,new Set())
  for(const j of face)if(i!==j)links.get(i).add(j)
 }
 for(const i of links.keys()){
  const [x,y,z]=v[i],d=-z-10
  const f=smooth(-y,.1,3.8)*smooth(-z,6.3,10.7)
  const radius=Math.hypot(x/(5.3+.021*d*d),(y+2.42)/(4.83+.104*d+.012*d*d))
  const k=1+f*(1/Math.max(.5,radius)-1)
  v[i][0]=x*k;v[i][1]=(y+2.42)*k-2.42
 }
 for(let iter=0;iter<5;iter++){
  const prev=new Map([...links.keys()].map(i=>[i,v[i].slice()]))
  for(const [i,ring] of links){
   const [x,y,z]=prev.get(i)
   const weight=.52*smooth(-z,8.2,11.58)*smooth(z,-16,-13)*smooth(-y,-7.3,-4.7)
   for(const axis of [0,1,2,8,9,10]){
    let sum=0
    for(const j of ring)sum+=(prev.get(j)||v[j])[axis]
    v[i][axis]+=weight*(sum/ring.size-v[i][axis])
   }
  }
 }
 const geo=new BufferGeometry()
 geo.setAttribute('position',new Float32BufferAttribute(v.flatMap(p=>p.slice(0,3)),3))
 geo.setIndex(m.triangles.flat())
 geo.computeVertexNormals()
 for(const i of links.keys())v[i].splice(3,3,...geo.attributes.normal.array.subarray(i*3,i*3+3))
}
throat(models[40])

// Omit the buried scalp and isolated submillimetre beard strokes. The
// underlying face keeps its baked stubble, creases and contact shading.
const blocks=[]
function pack(id,poses=[]){
 const {vertices:v,triangles}=models[id],adjacent=new Uint16Array(v.length)
 for(const tri of triangles)for(const i of tri)adjacent[i]++
 const faces=triangles.filter(f=>!(id===41&&f.every(i=>adjacent[i]===1))&&
   !(id<=41&&f.every(i=>v[i][2]>5.2)))
 const index=new Map(),indices=[]
 for(const face of faces)for(const i of face){
  if(!index.has(i))index.set(i,index.size)
  indices.push(index.get(i))
 }
 const data=Buffer.alloc(5+index.size*(12+6*poses.length)+indices.length*2)
 let offset=0
 data[offset++]=id
 const u16=x=>{offset=data.writeUInt16LE(x,offset)}
 const i16=x=>{offset=data.writeInt16LE(Math.round(1000*x),offset)}
 u16(index.size);u16(faces.length)
 for(const i of index.keys()){
  const p=v[i]
  // Source centimetres (+Y forward, +Z up) to Three (+X forward, +Y up).
  for(const j of [1,2,0])i16(p[j])
  for(const j of [4,5,3])data[offset++]=127+Math.round(127*p[j])
  for(const j of [8,9,10])data[offset++]=p[j]
  for(const pose of poses)for(const j of [1,2,0])i16(models[pose].vertices[i][j]-p[j])
 }
 for(const i of indices)u16(i)
 if(offset!==data.length)throw Error('Porter data size mismatch')
 blocks.push(data)
}
for(const id of [40,41,42,44,45,43])pack(id)
pack(46,[52,55,56])
pack(47,[51])
const data=deflateSync(Buffer.concat(blocks),{level:9}).toString('base64')
const path=new URL('../../src/delivery-head-mesh.js',import.meta.url)
writeFileSync(path,'// Generated by UE5/Tools/BakePorter.mjs from the custom CC0 adult head and work gear.\nexport default '+JSON.stringify(data)+'\n')
console.log('Porter head',data.length,'base64 bytes')
