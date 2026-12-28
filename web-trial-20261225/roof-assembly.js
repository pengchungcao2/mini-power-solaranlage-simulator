// The roof belongs to the house, outside the movable stage. Include its
// real tile openings, battens and hinged covers in the same depth pass as
// the moving steel, without changing materials in the WebGL scene.
import {hookLayer} from '../src/roof-hooks.js'
import {assemblyView} from './bench.js'

const roofs=new WeakMap()
function roofLayer(T,batch){
 const ink=color=>({color:new T.Color(color),vertexColors:true,metalness:0,visible:true,opacity:1})
 const clay=ink(0xa85942),raised=ink(0xdb7447),timber=ink(0xd2995d)
 const {across,delta,rows,cols}=batch.userData.courses
 const bed=new T.Mesh(new T.PlaneGeometry(cols*across,rows*delta,cols,rows)
  .rotateX(-Math.PI/2).translate(0,-.016,rows*delta/2),ink(0x39211a))
 bed.staticRoof=true
 const copies=new WeakMap()
 return visit=>{
  bed.matrixWorld.copy(batch.matrixWorld)
  visit(bed)
  batch.traverseVisible(node=>{
   if(!node.isMesh)return
   if(!copies.has(node)){
    const copy=Object.create(node)
    copy.staticRoof=node.parent?.userData.rest==null
    copies.set(node,copy)
   }
   const mesh=copies.get(node)
   const lifted=!mesh.staticRoof&&node.parent.position.y>0
   mesh.material=node.material!==batch.material?timber:lifted?raised:clay
   visit(mesh)
  })
 }
}

export function roofAssembly(c,T,{rail,stage,stageCode,game,fx},camera){
 const panels=fx?.retrofit?.panels
 const upgrade=stageCode==='operation'&&game.retrofit?.order?.phase==='place'&&panels?.frames[panels.first]?.hooks
 const installing=stageCode==='install'&&game.plan.id==='pitch'
 if(!installing&&!upgrade&&!(stageCode==='arrayShot'&&game.plan.id==='pitch'&&fx?.arrivals?.length))return false
 const batch=rail?.residence?.getObjectByName(hookLayer)
 if(!batch)return false
 if(!roofs.has(batch))roofs.set(batch,roofLayer(T,batch))
 assemblyView(c,T,{traverseVisible(visit){
  roofs.get(batch)(visit)
  // An existing rack can have thousands of triangles right next to the
  // working tile. Cache it with the roof. Automatic shots move the array.
  const installed=node=>visit(node,true)
  if(upgrade){
   stage.getObjectByName('Anlage · Module')?.traverseVisible(installed)
   fx.retrofit.root.traverseVisible(visit)
  }else if(installing){
   for(const node of stage.children)node.traverseVisible(node.name==='Anlage · Module'?installed:visit)
  }else stage.traverseVisible(visit)
 }},camera)
 return true
}
