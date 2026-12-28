// The rail is replaced with each rebuilt site. Camera moves, clouds and
// pointer highlights change projection, but leave the world coordinates alone.
const layouts=new WeakMap()
export function diagramPanels(rail,plan,slot,extra){
 const {id,width,depth,tilt,model,unitBalcony}=plan
 const layout=extra?.length?[...plan.layout,...extra]:plan.layout
 const old=layouts.get(rail)
 if(old?.plan===plan&&old.slot===slot&&old.id===id&&old.width===width&&old.depth===depth&&
  old.tilt===tilt&&old.model===model&&old.unitBalcony===unitBalcony&&old.rows.length===layout.length&&
  old.rows.every((row,i)=>{
   const next=layout[i]
   return row.site===next.site&&row.u===next.u&&row.v===next.v&&row.yaw===next.yaw&&row.model===next.model
  }))return old.rows
 const displayed=layout===plan.layout?plan:{...plan,layout,count:layout.length}
 const rows=layout.map(({u,v,yaw,site,model},i)=>{
  const {w,h,at}=slot(i,model,undefined,displayed,true)
  return {u,v,yaw,site,model,w,h,at}
 })
 layouts.set(rail,{plan,slot,id,width,depth,tilt,model,unitBalcony,rows})
 return rows
}
