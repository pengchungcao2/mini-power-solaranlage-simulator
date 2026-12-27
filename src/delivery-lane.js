// Swept footprints of the existing delivery animations, in metres:
// left, right, near Z, far Z, clearance. Move the entire shot sideways
// within the driveway so the wheels, forks, hands and parcels stay together.
// The allowed left/right offsets are in 10 cm steps.
import {Box3,Vector3} from 'three'

function route(order){
 const pv=order.kind==='panel',pallet=order.ship?order.ship==='pallet':order.kg>=40
 const twin=!pallet&&order.parts?.[1]&&!order.parts[1].pack
 if(pv){
  const half=order.qty>2?1.75:.86
  const parked=[[-15.15,-4.32,16.08,18.95,4],[-1.28,.01,7.74,15.23,1.87]]
  return {left:-4,right:16,parked,
   drive:[[-15.15,8.85,16.08,18.95,4],[-1.92,.05,15.45,16.12,1.9],[-1.36,.05,7.74,15.48,1.9]],
   // The long lid swings away from the inspection table about its front edge.
   open:[...parked,[-1.26,.01,5.64,9.9,3.3],[-.638-half,-.638+half,6.6,11.06,1.65]]}
 }
 const parked=pallet?[[-17.25,-4.4,16.05,18.95,4],[-.64,.64,8.15,9.49,2.1]]
  :[[-9.92,-4.4,16.26,18.74,2.4],[twin?-1.26:-.49,.49,8.3,9.17,1.1]]
 return {left:twin?-2:-10,right:10,parked,
  drive:pallet?[[-17.25,6.55,16.05,18.95,4],[-1.55,.65,15.3,16.1,2.1],[-.66,.66,8.15,15.35,2.1]]
   :[[-9.92,8,15.8,19.18,2.4],[-2.65,.55,15.42,15.85,2.36],[twin?-2.13:-1.43,.67,14.4,15.5,1.9],
    [twin?-1.52:-.73,.67,8.26,14.45,1.9]],
  open:[[-1.47,1.85,7.8,9.85,2.35]]}
}

function bounds(node){
 const box=new Box3()
 node.updateWorldMatrix(true,true)
 node.traverse(obj=>{
  if(!obj.isMesh||obj.geometry.type==='PlaneGeometry'||obj.material?.userData?.noShadow)return
  const shape=obj.isInstancedMesh?obj:obj.geometry
  if(!shape.boundingBox)shape.computeBoundingBox()
  box.union(shape.boundingBox.clone().applyMatrix4(obj.matrixWorld))
 })
 return box
}

// Project only the branches that reach the lane at this vehicle height.
// A high crown can overhang the drive without concealing the tree.
function branches(node,near,far,height){
 const slice=new Box3(),a=new Vector3(),b=new Vector3(),c=new Vector3()
 node.traverse(mesh=>{
  if(!mesh.isMesh||mesh.geometry.type==='PlaneGeometry')return
  const {index,attributes:{position}}=mesh.geometry
  const point=(v,i)=>v.fromBufferAttribute(position,index?index.getX(i):i).applyMatrix4(mesh.matrixWorld)
  for(let i=0;i<(index?.count??position.count);i+=3){
   point(a,i);point(b,i+1);point(c,i+2)
   if(Math.min(a.y,b.y,c.y)>height||Math.min(a.z,b.z,c.z)>far||Math.max(a.z,b.z,c.z)<near)continue
   slice.expandByPoint(a).expandByPoint(b).expandByPoint(c)
  }
 })
 return slice
}

// Compute once per order, never in the render loop. No plan, routing,
// simulation or purchase state is involved in this temporary cutaway.
export function deliveryLane(order,props,installed){
 const {left,right,drive,parked,open}=route(order)
 const items=[...installed,...props.filter(v=>v.collider)]
 const areas=items.map(item=>{
  const {node,body=node}=item
  const box=bounds(body)
  const intervals=bands=>bands.flatMap(([l,r,z0,z1,h])=>{
   const near=z0-.035,far=z1+.035,height=h+.035
   if(box.min.z>far||box.max.z<near||box.min.y>height||box.max.y<.02||
      box.min.x>r+right/10+.035||box.max.x<l+left/10-.035)return []
   const span=node.userData.resizeCrown?branches(node,near,far,height):box
   return span.isEmpty()?[]:[[span.min.x-r-.035,span.max.x-l+.035]]
  })
  return {item,delivery:intervals(drive),collect:intervals(parked),unpack:intervals(open)}
 })
 const clear=(area,phase,x)=>!area[phase].some(([lo,hi])=>lo<=x&&x<=hi)
 let offset=0,best=Infinity
 // One offset must work from arrival through handover. Prefer no cutaway,
 // then the smallest change. Keep the 1.20 m pallet inside the 3.60 m gate.
 for(let i=left;i<=right;i++){
  const x=i/10
  let score=Math.abs(x)
  for(const area of areas){
   if(!clear(area,'delivery',x))score+=100
   if(!clear(area,'collect',x))score+=5
   if(order.kind!=='swap'&&!clear(area,'unpack',x))score+=5
  }
  if(score<best){best=score;offset=x}
 }
 const concealed=new Map()
 let step
 function restore(){
  for(const [node,visible] of concealed)node.visible=visible
  concealed.clear();step=null
 }
 function apply(phase,root){
  const active=phase==='delivery'||phase==='collect'||phase==='unpack'&&order.kind!=='swap'
  root.position.x=active?offset:0
  if(step!==phase){
   restore()
   step=phase
   if(active)for(const area of areas){
    if(clear(area,phase,offset))continue
    for(const node of [area.item.node,...(area.item.also||[])]){
     if(!concealed.has(node))concealed.set(node,node.visible)
     node.visible=false
    }
   }
  }
  return root.position.x
 }
 return {apply,restore,concealed}
}
