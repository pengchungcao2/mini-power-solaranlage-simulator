// Check the editable lead in case coordinates. Use the rendered curve after
// rack routing, so leads passing under the feet and through service gaps stay
// selectable. Deliberately leave room at the connector mating plane.
export function crossesCase(pose,knots){
 if(!pose?.size.battery||knots.length<2)return false
 const inverse=pose.q.clone().invert()
 const local=knots.map(p=>p.clone().sub(pose.center).applyQuaternion(inverse))
 const {height}=pose.size
 const bodies=pose.rig?.towers||[{size:pose.size,at:{x:0,y:-height/2,z:0}}]
 for(const {at,size} of bodies){
  const x=size.width/2-.001,z=size.depth/2-.001
  const bounds=[['x',at.x-x,at.x+x],['y',at.y+.001,at.y+size.height-.001],['z',at.z-z,at.z+z]]
  for(let i=1;i<local.length;i++){
   const a=local[i-1],b=local[i]
   // Clip this finite segment against each pair of enclosure planes.
   let start=0,end=1
   for(const [axis,low,high] of bounds){
    const delta=b[axis]-a[axis]
    if(Math.abs(delta)<1e-10){
     if(a[axis]<=low||a[axis]>=high){end=0;break}
     continue
    }
    const u=(low-a[axis])/delta,v=(high-a[axis])/delta
    start=Math.max(start,Math.min(u,v))
    end=Math.min(end,Math.max(u,v))
    if(start>=end)break
   }
   if(start<end)return true
  }
 }
 return false
}
