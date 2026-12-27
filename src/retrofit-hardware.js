// The main unit uses the same physical terminals as the installation step.
// The animator also uses the individual towers. +Z faces the viewer, Y=0
// is the underside of the feet, and all coordinates are in metres.
import {Group,Vector3,CatmullRomCurve3,Mesh,TubeGeometry} from 'three'
import {equipment} from './equipment.js'
import {retrofitHub,retrofitPack} from './retrofit-parts.js'
import {towerSpec} from './retrofit-layout.js'
import {rod,iron,rubber,paint,pack} from './art.js'
export {retrofitHub,retrofitPack}

// Cached equipment and the cabinet in transit can share the same materials.
// Only the local indicator changes when this specific unit connects to AC.
export function indicatorLights(nodes,resources){
 const lamps=[]
 for(const node of nodes)node.traverse(part=>{
  const m=part.material,strip=part.name.endsWith(' / led')
  if(!m||Array.isArray(m)||(!strip&&!m.emissive?.getHex()))return
  const local=m.clone()
  resources.push(local)
  lamps.push({part,m,local,strip})
  part.material=local
 })
 return {
  set(level){
   for(const {m,local,strip} of lamps){
    if(strip)local.color.copy(m.color).multiplyScalar(.016+.984*level)
    else local.emissiveIntensity=m.emissiveIntensity*level
   }
  },
  restore(){for(const {part,m} of lamps)part.material=m}
 }
}

const vec=(...a)=>new Vector3(...a)
function tower({d,pack,packCount,size,center,ac,pv,parallel,sidePorts,rearPorts}){
 const root=new Group()
 root.name='Tower · '+d.short
 for(let i=0;i<packCount;i++){
  const module=retrofitPack(d,pack.id)
  module.position.set(0,i*pack.height,(size.depth-module.userData.size.depth)/2)
  root.add(module)
 }
 const head=equipment(root,d)
 head.name='Unit · '+d.short
 head.position.copy(center)
 root.userData={id:d.id,size:{...size},ac:ac.toArray(),pv:pv.map(p=>p.toArray()),
  parallel:parallel?.toArray(),packCount,sidePorts,rearPorts}
 return root
}
export function retrofitTower(dev,packCount=0,packId){
 return tower(towerSpec(dev,packCount,packId))
}

// Short tangent sections at the elbows keep even a 1.9 m run out of
// the cabinet. Do not bend the lead through a neighbouring stack.
export function cordCurve(points){
 const knots=[points[0]]
 for(let i=1;i<points.length-1;i++){
  const p=points[i],a=points[i-1],b=points[i+1]
  const before=p.distanceTo(a),after=p.distanceTo(b)
  const r=Math.min(.036,before*.32,after*.32)
  if(r<.0001)continue
  knots.push(p.clone().lerp(a,r/before),p.clone().lerp(b,r/after))
 }
 knots.push(points.at(-1))
 return new CatmullRomCurve3(knots)
}
export function acRoute(node,base,a,b,index,front,floor=base.y){
 const {rearPorts,sidePorts,size}=node.userData
 const path=[a],z=front+.086+.034*index
 let x=a.x
 if(rearPorts){
  x=base.x+(index||node.userData.id==='eco'?-1:1)*(size.width/2+.046)
  path.push(vec(a.x,a.y,a.z-.052),vec(x,a.y,a.z-.052))
 }else if(sidePorts){
  x=a.x+Math.sign(a.x-base.x)*.054
  path.push(vec(x,a.y,a.z))
 }
 const low=floor+.079
 path.push(vec(x,a.y,.012),vec(x,low,.012),vec(x,low,z),
  vec((x+b.x)/2,low-.023,z),vec(b.x,low,z),vec(b.x,b.y,z),b)
 return path
}
export function directRoute(a,b){
 const z=Math.min(a.z,b.z)-.058
 return [a,vec(a.x,a.y,z),vec((a.x+b.x)/2,Math.min(a.y,b.y)-.068,z),vec(b.x,b.y,z),b]
}
function jumper(root,path){
 const geometry=new TubeGeometry(cordCurve(path),72,.006,7,false)
 geometry.userData.transient=true
 const mesh=new Mesh(geometry,paint(rubber))
 mesh.name='Parallel · AC'
 mesh.castShadow=true
 root.add(mesh)
 for(const [a,b] of [[path[0],path[1]],[path.at(-1),path.at(-2)]]){
  const dir=b.clone().sub(a).normalize()
  rod(root,a,a.clone().addScaledVector(dir,.025),.011,iron)
 }
}
export function buildInstalled(parent,d){
 if(!d.rig)return equipment(parent,d)
 const {first,second,towers,hub}=d.rig
 const root=new Group()
 root.name=d.micros?'HMS · installed':'Storage · installed'
 parent.add(root)
 for(const [index,spec] of towers.entries()){
  const node=tower(spec)
  if(spec.packCount>1)pack(node)
  node.position.copy(spec.at)
  root.add(node)
  if(d.micros){
   // The game shows the two separate AC outputs as a shared route.
   const a=spec.ac.clone().add(spec.at),b=d.rig.ac
   const firstBend=index?vec(a.x+.045,a.y,a.z+.012):vec(a.x,a.y,b.z)
   const path=[a,firstBend]
   if(index)path.push(vec(firstBend.x+.017,a.y+.006,b.z-.029))
   path.push(vec((a.x+b.x)*.5,b.y,b.z),b)
   jumper(root,path)
  }else if(hub){
   const end=vec(...hub.userData.pv[index]).add(hub.position)
   jumper(root,acRoute(node,spec.at,spec.ac.clone().add(spec.at),end,index,d.size[2]/2))
  }
 }
 if(hub)root.add(hub.clone())
 else if(second&&!d.micros){
  // STREAM Ultra uses a direct lead plus the original grid connection.
  jumper(root,directRoute(first.parallel.clone().add(first.at),second.parallel.clone().add(second.at)))
 }
 return root
}
