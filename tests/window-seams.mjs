import assert from 'node:assert/strict'
import test from 'node:test'
import {registerHooks} from 'node:module'
import * as T from 'three'
import {RGBELoader} from 'three/addons/loaders/RGBELoader.js'
import {setHouse} from '../src/house-types.js'
import {openings} from '../src/surfaces.js'
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {house,atmosphere,clean,landscape,setSurroundings}=await import('../src/art.js')
hooks.deregister()
// Run production batching on real Three geometry. Substitute the image IO
// only. The geometry test has no GPU, screenshot or network dependency.
const prior=globalThis.document
const grad=()=>({addColorStop(){}})
const ctx=new Proxy({createLinearGradient:grad,createRadialGradient:grad,createImageData:(w,h)=>({data:new Uint8Array(w*h*4)})},{get:(target,k)=>target[k]??(()=>{})})
globalThis.document={createElement:()=>({getContext:()=>ctx})}
const [load,loadAsync]=[T.TextureLoader.prototype.load,RGBELoader.prototype.loadAsync]
T.TextureLoader.prototype.load=()=>new T.Texture()
RGBELoader.prototype.loadAsync=async()=>new T.Texture()
try{await atmosphere(new T.Scene())}
finally{
 T.TextureLoader.prototype.load=load
 RGBELoader.prototype.loadAsync=loadAsync
 if(prior)globalThis.document=prior
 else delete globalThis.document
}
function construct(style,roof){
 // Saved townhouses take their roof from the job site. Only the family
 // and duplex garden plans can override it with the roof picker.
 const id=style==='townhouse'||style==='bungalow'?'flat':style==='apartment'?'balcony':'garden'
 const plan=setHouse({id,width:6.4,depth:3.8},style)
 plan.houseRoof=roof
 plan.facade='klinker'
 plan.houseDesign={finish:{frame:'oak'}}
 return {building:house(new T.Group(),plan,{free:true}),views:openings(plan)}
}
// Read the actual world matrices after pack(). Exclude the rotating
// shutters, plants and sloping sill. They do not form flat sash faces.
function rows(scene,a){
 const list=[]
 scene.updateWorldMatrix(true,true)
 scene.traverse(m=>{
  if(m.geometry?.type!=='BoxGeometry')return
  const mx=new T.Matrix4()
  for(let i=0;i<(m.count||1);i++){
   if(m.isInstancedMesh){m.getMatrixAt(i,mx);mx.premultiply(m.matrixWorld)}
   else mx.copy(m.matrixWorld)
   const e=mx.elements
   if([1,2,4,6,8,9].some(k=>Math.abs(e[k])>1e-6))continue
   const x=e[12]-a.x,y=e[13]-a.y,z=e[14]
   if(Math.abs(x)>a.w*.55||Math.abs(y)>a.h*.55||z<-.26||z>.26)continue
   const [w,h,d]=[Math.abs(e[0]),Math.abs(e[5]),Math.abs(e[10])]
   list.push({x,y,z,w,h,d,x0:x-w/2,x1:x+w/2,y0:y-h/2,y1:y+h/2,z0:z-d/2,z1:z+d/2,mat:m.material.color.getHexString(),m})
  }
 })
 return list
}
function conflicts(list){
 const pairs=[]
 for(const [i,a] of list.entries())for(const [j,b] of list.entries()){
  if(i>=j||Math.abs(a.z1-b.z1)>.0008)continue
  const x=Math.min(a.x1,b.x1)-Math.max(a.x0,b.x0)
  const y=Math.min(a.y1,b.y1)-Math.max(a.y0,b.y0)
  if(x>.00001&&y>.00001)pairs.push([i,j,x*y])
 }
 return pairs
}
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-5,x+' vs '+y)
const geometry=r=>r.map(b=>[b.x,b.y,b.w,b.h,b.z0,b.z1,b.mat])
const frames={white:0xf4f3ec,anthracite:0x343b41}
function check(scene,a,frame){
 const parts=rows(scene,a)
 const pane=parts.filter(b=>b.mat==='b7cfe0')
 assert.equal(pane.length,1,'expected one pane at '+[a.x,a.y])
 near(pane[0].z1,-.1295)
 near(pane[0].w,a.w-.126)
 near(pane[0].h,a.h-.128)
 const corners=parts.filter(b=>Math.abs(b.z1+.0945)<1e-5&&Math.abs(b.w-.064)<1e-5)
 assert.equal(corners.length,2,'stile count')
 for(const b of corners){
  if(frame==='oak')assert.equal(b.m.material.customProgramCacheKey(),'sawn-timber')
  else if(frame)assert.equal(b.m.material.color.getHex(),frames[frame])
 }
 // Cover the corners, the glazing bead, seal, recessed liner and the
 // half-millimetre difference at the old mullion/transom crossing.
 assert.deepEqual(conflicts(parts),[],'overlaid front faces at '+[a.x,a.y])
 // Trace the unobstructed central part of both lights as the camera moves.
 // Bounding boxes are exact for the packed, axis-aligned members above.
 for(const side of [-1,1])for(const angle of [-55,-30,0,30,55]){
  const target=new T.Vector3(a.w*.18*side,-.11*a.h,-.1295)
  const eye=target.clone().add(new T.Vector3(5*Math.sin(angle*Math.PI/180),.45,5*Math.cos(angle*Math.PI/180)))
  const ray=new T.Ray(eye,target.clone().sub(eye).normalize())
  const nearest=[]
  for(const b of parts){
   const bb=new T.Box3(new T.Vector3(b.x0,b.y0,b.z0),new T.Vector3(b.x1,b.y1,b.z1))
   const hit=ray.intersectBox(bb,new T.Vector3())
   if(hit)nearest.push([hit.distanceTo(eye),b.mat])
  }
  nearest.sort((a,b)=>a[0]-b[0])
  assert.equal(nearest[0]?.[1],pane[0].mat,'blocked glazing at '+angle)
 }
 if(a.flowers){
  const front=rows(scene,{...a,h:a.h+.5})
  const lip=front.find(b=>b.mat==='909795'&&b.w>a.w&&b.y<0)
  const trough=front.find(b=>b.mat==='87432c')
  const rim=front.find(b=>b.mat==='ba6742')
  assert.ok(lip&&trough&&rim)
  for(const b of [trough,rim])assert.ok(b.z0>lip.z1+.001,'sill overlaps trough')
  const supports=front.filter(b=>b.mat==='63707b'&&b.d>.22&&b.y<trough.y)
  assert.equal(supports.length,2)
  for(const b of supports){
   near(b.y1,trough.y0)
   assert.ok(b.z0<=0&&b.z1>trough.z1)
  }
 }
 return geometry(parts)
}
test('Brick house window joints and a single glass layer survive finish changes',t=>{
 let windows=0,flowerWindows=0,checks=0
 for(const [style,roof] of [['duplex','flat'],['duplex','pitch'],['family','flat'],['family','pitch'],['townhouse','flat'],['apartment','flat'],['bungalow','flat']]){
  const {building,views}=construct(style,roof)
  assert.equal(building.flat,roof==='flat',style+' roof fixture')
  const {p,cladding}=building
  const windowsHere=views.wall.filter(a=>!a.entry&&!a.guard)
  const samples=windowsHere.map(a=>check(p,a,'oak'))
  windows+=samples.length
  flowerWindows+=windowsHere.filter(a=>a.flowers).length
  checks+=samples.length
  const count=p.children.length
  for(const [wall,frame] of [['holz','white'],['putz','anthracite'],['klinker',null],['klinker','oak'],['klinker','oak']]){
   cladding(wall,frame?{frame}:null)
   if(frame)assert.equal(p.children.length,count,'stale trim group')
   for(const [j,a] of windowsHere.entries()){
    const current=check(p,a,frame)
    if(frame==='oak')assert.deepEqual(current,samples[j])
    checks++
   }
  }
  clean(p)
 }
 assert.ok(windows>=30&&flowerWindows>=2)
 t.diagnostic(JSON.stringify({windows,flowerWindows,checks,lightRays:checks*10}))
})

test('All bays of a 24 m deep custom house receive a room behind the glass',()=>{
 const plan=setHouse({id:'garden',width:6.4,depth:3.8},'family')
 plan.houseDepth=24
 const views=openings(plan),{p}=house(new T.Group(),plan,{free:true})
 assert.ok(views.left.some(a=>a.pane<0)&&views.right.some(a=>a.pane>4))
 let glass=0
 p.traverse(o=>{
  if(o.material?.color?.getHex()===0xb7cfe0&&o.material.map)glass+=o.isInstancedMesh?o.count:1
 })
 // The glazed insert on the front door uses the same room material.
 assert.equal(glass,Object.values(views).flat().length+1)
 clean(p)
})

test('Duplex walk connects the second door to the main path outside the garden pad',()=>{
 for(const width of [12.6,14.8,17]){
  const plan=setHouse({id:'garden',width:6.4,depth:3.8},'duplex')
  plan.houseWidth=width
  const {p}=house(new T.Group(),plan,{free:true})
  const door=openings(plan).wall.find(w=>w.entry)
  const path=p.getObjectByName('duplexWalk')
  assert.ok(path)
  p.updateWorldMatrix(true,true)
  const pos=path.geometry.attributes.position
  const padX=Math.ceil(plan.width/1.71)*.856+.425
  const padZ=1.75+plan.depth/2+Math.ceil(plan.depth/1.335)*.668+.33
  for(let i=0;i<pos.count;i++){
   const x=pos.getX(i),z=pos.getZ(i)
   assert.ok(x>1.0815&&x<width/2&&z>.853&&z<7.755)
   assert.ok(x>padX+.075||z>padZ+.075)
   assert.ok(pos.getY(i)<0&&pos.getY(i)>-.012)
  }
  // Follow the centre line from the step, around the bend and across to
  // the existing kerb. Allow the narrow joints between individual stones.
  const ray=new T.Raycaster(new T.Vector3(),new T.Vector3(0,-1,0))
  const r=.945,cx=door.x-r,cz=5.96,arc=r*Math.PI/2
  let gap=0
  for(let s=.862-cz;s<arc+cx-1.082;s+=.005){
   const x=s<0?door.x:s<arc?cx+r*Math.cos(s/r):cx-(s-arc)
   const z=s<0?cz+s:s<arc?cz+r*Math.sin(s/r):cz+r
   ray.ray.origin.set(x,1,z)
   gap=ray.intersectObject(path).length?0:gap+.005
   assert.ok(gap<=.011,'missing paving at '+[x,z])
  }
  clean(p)
 }
})

test('Extending the house shifts the rear street and its lamps together, without drift',()=>{
 const scene=new T.Scene(),land=landscape(scene),belt=land.getObjectByName('villageBelt')
 const batches=[]
 belt.traverse(o=>{if(o.isInstancedMesh)batches.push([o,o.instanceMatrix.array.slice()])})
 const shifted=new Set()
 setSurroundings(scene,{houseDepth:24})
 for(const [mesh,positions] of batches){
  const kind=mesh.material.customProgramCacheKey()==='asphalt-kerb'?'road':
   mesh.material.emissive?.getHex()===0xffba70?'lamp':null
  if(!kind)continue
  for(let i=0;i<positions.length;i+=16){
   const z=positions[i+14],now=mesh.instanceMatrix.array[i+14]
   near(now,z<0?z-11:z)
   if(z<0)shifted.add(kind)
  }
 }
 assert.deepEqual(shifted,new Set(['road','lamp']))
 setSurroundings(scene,{houseDepth:8})
 for(const [mesh,positions] of batches)assert.deepEqual(mesh.instanceMatrix.array,positions)
 setSurroundings(scene,{free:true})
 assert.equal(belt.visible,false)
 clean(land)
})
