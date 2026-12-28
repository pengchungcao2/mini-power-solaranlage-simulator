import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group,Mesh,Raycaster,Texture,Vector3} from 'three'
import {driveway} from '../src/street.js'

const stubs=registerHooks({load(url,ctx,next){
 if(url.endsWith('.jpg'))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {arboretum,plant}=await import('../src/botany.js')
stubs.deregister()
arboretum(()=>new Texture())

// Slice the trunk at turf level. Separate conical feet would produce several
// disjoint contours. Merge duplicate vertices on the UV seam before walking.
function checkCollar(g){
 const pos=g.attributes.position,index=g.index.array,links=new Map()
 for(let i=0;i<index.length;i+=3){
  const cut=[]
  for(let k=0;k<3;k++){
   const a=new Vector3().fromBufferAttribute(pos,index[i+k])
   const b=new Vector3().fromBufferAttribute(pos,index[i+(k+1)%3])
   if(a.y*b.y>=0)continue
   a.lerp(b,a.y/(a.y-b.y))
   cut.push([a.x,a.z].map(n=>Math.round(n*1e5)).join('/'))
  }
  if(cut.length)for(const p of cut){
   if(!links.has(p))links.set(p,new Set())
   links.get(p).add(cut.find(q=>q!==p))
  }
 }
 assert.ok(links.size>6)
 const connected=new Set([links.keys().next().value])
 for(const p of connected){
  assert.equal(links.get(p).size,2)
  for(const q of links.get(p))connected.add(q)
 }
 assert.equal(connected.size,links.size)
}

test('Street trees preserve the editable crown envelope and share geometry until resized',t=>{
 let maxTriangles=0
 for(const pine of [false,true])for(const variant of [0,1,2]){
  const a=new Group(),b=new Group()
  const resize=plant(a,pine,variant,true)
  plant(b,pine,variant,true)
  assert.equal(a.children.length,2)
  let triangles=0
  for(const [index,mesh] of a.children.entries()){
   const g=mesh.geometry
   assert.equal(g,b.children[index].geometry)
   triangles+=g.index.count/3
   for(const attr of Object.values(g.attributes))assert.ok(attr.array.every(Number.isFinite))
  }
  maxTriangles=Math.max(maxTriangles,triangles)
  const [leaves,stem]=a.children
  checkCollar(stem.geometry)
  const {min,max}=leaves.geometry.boundingBox,span=pine?1.9:2.5
  for(const axis of ['x','z'])assert.ok(Math.abs(Math.max(-min[axis],max[axis])-span)<1e-5)
  assert.ok(Math.abs(max.y-(pine?9:8))<1e-5)
  const original=stem.geometry.attributes.position.array.slice()
  resize(1.7)
  assert.notEqual(stem.geometry,b.children[1].geometry)
  assert.deepEqual(original,b.children[1].geometry.attributes.position.array)
  resize(1)
  assert.deepEqual(original,stem.geometry.attributes.position.array)
 }
 t.diagnostic('Largest two-mesh tree: '+maxTriangles+' triangles')
})

test('Front path flares continuously to the dropped kerb and keeps both tyre tracks level',()=>{
 const [slabs,edging,bed]=driveway.map(g=>new Mesh(g))
 const p=bed.geometry.attributes.position
 const widths=new Map()
 for(let i=0;i<p.count;i++)widths.set(p.getZ(i),Math.abs(p.getX(i)))
 let last=1.075
 for(const [z,width] of widths){
  assert.ok(width>=last-1e-5&&width-last<.18)
  if(z>10)assert.ok(Math.abs(width-1.861)<1e-5)
  last=width
 }
 const ray=new Raycaster(new Vector3(),new Vector3(0,-1,0))
 for(const x of [-.886,.886])for(let i=0;i<23;i++){
  ray.ray.origin.set(x,1,7.755+(i+.5)*(14.751-7.755)/23)
  const [hit]=ray.intersectObjects([slabs,edging])
  assert.ok(hit&&Math.abs(hit.point.y-.0145)<1e-5)
 }
})
