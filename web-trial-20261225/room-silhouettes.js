// Flatten one copy of each actual model for the low-power floor plan. Ignore
// sub-centimetre lines, cache the outlines and rotate around the same anchor.
import {applianceModel} from '../src/appliance-models.js'
import {additions} from '../src/appliance-catalogue.js'
import {decor} from '../src/decor-catalogue.js'
import {furniture} from '../src/room-plan.js'

const cache=new Map()
const color=paint=>'#'+paint.toString(16).padStart(6,'0')
function footprint(type){
 if(cache.has(type))return cache.get(type)
 const [,,width,depth]=furniture[type]
 const layers=applianceModel(type,width,depth).map(([form,x,y,z,w,h,d,rgb,lit,diameter])=>{
  let pts
  if(form===3){
   const length=Math.hypot(w-x,d-z)
   if(length<.1){form=1;w=d=diameter}
   else{
    const dx=(d-z)*diameter/length*.5,dz=(x-w)*diameter/length*.5
    pts=[[x-dx,z-dz],[w-dx,d-dz],[w+dx,d+dz],[x+dx,z+dz]]
   }
  }
  if(form===1||form===2)pts=Array.from({length:12},(_,i)=>[x+w*.5*Math.cos(i*Math.PI/6),z+d*.5*Math.sin(i*Math.PI/6)])
  if(!pts)pts=[[x-w/2,z-d/2],[x+w/2,z-d/2],[x+w/2,z+d/2],[x-w/2,z+d/2]]
  return {pts,top:form===3?Math.max(y,h):y+h*.5,off:color(rgb),on:color(lit||rgb)}
 }).sort((a,b)=>a.top-b.top)
 cache.set(type,layers)
 return layers
}
export function silhouette(path,at,a,on,ink){
 const θ=Math.PI/2*a.turn,c=Math.cos(θ),s=Math.sin(θ)
 const local=(u,v)=>at((a.x+u*c-v*s)/100,(a.z+u*s+v*c)/100)
 if(Object.hasOwn(additions,a.type)||Object.hasOwn(decor,a.type)||a.type==='kettle'){
  for(const layer of footprint(a.type))path(layer.pts.map(([u,v])=>local(u,v)),on?layer.on:layer.off,null)
 }
 const [,,w,d]=furniture[a.type]
 if(!furniture[a.type][1]){
  const block=(x,z,u,v,fill)=>path([local(x-u/2,z-v/2),local(x+u/2,z-v/2),local(x+u/2,z+v/2),local(x-u/2,z+v/2)],fill,null)
  if(a.type==='bed'){
   block(0,20,155,155,'#839eaa')
   for(const x of [-39,39])block(x,-72,67,44,'#e5e2d7')
  }
  if(a.type==='table'){
   block(0,0,144,72,'#b48661')
   for(const x of [-39,39])for(const z of [-54,54])block(x,z,41,37,'#719e9c')
  }
  if(a.type==='wardrobe')for(const x of [-58,0,58])block(x,0,56,56,x?'#cfaf8a':'#bdcbcb')
  if(a.type==='sofa')for(const x of [-43,43])block(x,0,80,74,'#597b7a')
  return
 }
 path([local(-w*.27,d/2),local(w*.27,d/2)],null,ink,3.8)
}
