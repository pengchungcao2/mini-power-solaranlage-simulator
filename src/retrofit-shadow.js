// The delivery lane has a dropped kerb at z=14.85 and a 14.5 mm raised
// paved path. Keep these masks horizontal and depth-tested on the floor.
import {PI,cos,sin,shade,group} from './art.js'
import {MathUtils} from 'three'

export const laneHeight=z=>.015*(1-MathUtils.smoothstep(z,14.68,15.08))

function mask(parent,width,depth,opacity,square=false){
 const pad=shade(parent,0,.005,0,width,depth,false,square)
 // The contact texture is shared, but fading one foot must not affect
 // the vehicle, the other foot or permanent details in the scene.
 pad.material=pad.material.clone()
 pad.material.opacity=opacity
 pad.material.transparent=true
 pad.material.depthWrite=false
 pad.material.depthTest=true
 return pad
}

export function shoeShadows(parent){
 const shoes=[]
 parent.traverse(node=>{if(node.name==='Arbeitsschuh')shoes.push(node)})
 const soles=shoes.map(foot=>{
  const mark=mask(foot.parent,.545,.271,.94)
  mark.name='Bodenkontakt · Schuh'
  return {foot,mark}
 })
 const body=shoes.length?mask(shoes[0].parent,1.21,.85,.39):null
 return {
  update(){
   for(const {foot,mark} of soles){
    const yaw=foot.rotation.y,roll=foot.rotation.z
    // The heel or the toe can support the boot as the other end rises.
    const ground=foot.userData.ground??0
    const lift=foot.position.y-ground-.095*cos(roll)+(roll<0?.202:-.101)*sin(roll)
    const distance=.049-.25*sin(roll)
    mark.position.x=foot.position.x+distance*cos(yaw)
    mark.position.y=.005+ground
    mark.position.z=foot.position.z-distance*sin(yaw)
    mark.rotation.set(-PI/2,yaw,0,'YXZ')
    mark.material.opacity=.97-.73*MathUtils.smoothstep(lift,0,.077)
   }
  },
  dispose(){
   body?.material.dispose()
   for(const {mark} of soles)mark.material.dispose()
  }
 }
}

export function loadShadow(parent,width,depth){
 const anchor=group(parent)
 anchor.name='Bodenkontakt · Sendung'
 const base=mask(anchor,width+.245,depth+.214,.9,true)
 const halo=mask(anchor,width+.563,depth+.481,.51)
 halo.position.x=.064;halo.position.z=.044
 return {
  update(load,lift=0,floor=load.position.y-lift){
   anchor.visible=lift<.27
   if(!anchor.visible)return
   anchor.position.copy(load.position)
   anchor.position.y=floor
   anchor.rotation.y=load.rotation.y
   base.material.opacity=.91*(1-MathUtils.smoothstep(lift,0,.12))
   halo.material.opacity=.48*(1-MathUtils.smoothstep(lift,0,.27))
  },
  dispose(){base.material.dispose();halo.material.dispose()}
 }
}
