// The diagram is a camera projection of the installed glass. Retain the
// panel frames between clock updates, never a second set of mounting meshes.
import {glass,panelOcclusion} from '../src/panel-shade.js'
import {solarVector} from '../src/energy.js'
import {panelSurface} from '../src/shadows.js'
import {retrofitSurface} from '../src/retrofit-surfaces.js'
import {mod} from '../src/rules.js'

const layouts=new WeakMap()
const rad=Math.PI/180
function frames(g,V){
 const p=g.plan,old=layouts.get(p.layout)
 if(old&&old.plan===p&&old.tilt===p.tilt&&old.depth===p.depth&&old.width===p.width&&
  old.panes.length===p.layout.length&&old.panes.every((v,i)=>{
   const s=p.layout[i]
   return v.slot.u===s.u&&v.slot.v===s.v&&v.slot.yaw===s.yaw&&v.slot.site===s.site&&v.slot.model===s.model
  }))return old.panes
 const panes=p.layout.map(slot=>{
  const site=slot.site||p.id,area=site===p.id?p:retrofitSurface(p,site)||p
  const surface=panelSurface(area,slot,mod(slot.model))
  const pane=glass(surface,area.tilt*rad)
  const {x,y,z,u,v}=pane
  pane.site=site
  pane.slot={...slot}
  pane.at=(a,b)=>V(x+u[0]*a+v[0]*b,y+v[1]*b,z+u[2]*a+v[2]*b)
  return pane
 })
 for(const pane of panes)pane.cast=panelOcclusion(pane,panes)
 layouts.set(p.layout,{plan:p,tilt:p.tilt,width:p.width,depth:p.depth,panes})
 return panes
}

export function dayShadows(c,g,rail,V,point,preview){
 const p=g.plan,d=g.sunview,panes=frames(g,V)
 const {west,south,up}=solarVector(p.city,d.month,(d.from+d.cursor)%1440)
 const co=Math.cos(p.azimuth*rad),si=Math.sin(p.azimuth*rad)
 const x=west*co-south*si,z=south*co+west*si
 const sky=preview?.kind??d.weather
 const intensity=up<.06?0:sky==='rain'||sky==='snow'?.25:sky==='cloudy'?.43:1
 function trace(points){
  if(points.some(q=>!q))return
  c.moveTo(...points[0])
  for(let i=1;i<points.length;i++)c.lineTo(...points[i])
  c.closePath()
 }
 function ground(coords){
  if(!intensity||!['garden','flat','park'].includes(p.id))return
  // Clip to the actual stand area. A low winter sun can project beyond
  // its boundary; never paint that overflow onto the house or sky.
  const w=p.width/2,h=p.depth/2,y=rail.origin.y
  const zone=[coords(-w,-h),coords(w,-h),coords(w,h),coords(-w,h)].map(point)
  if(zone.some(q=>!q))return
  c.save()
  c.beginPath();trace(zone);c.clip()
  c.beginPath()
  for(const a of panes){
   if(a.site!==p.id)continue
   const corners=a.corners.map(([u,v,t])=>{
    const distance=(v-y)/up
    return point(V(u-distance*x,y,t-distance*z))
   })
   if(a.normal[0]*x+a.normal[1]*up+a.normal[2]*z<0)corners.reverse()
   trace(corners)
  }
  // Single compound fill prevents adjacent projections from darkening twice.
  c.fillStyle='rgba(0,10,21,'+(.63*intensity)+')'
  c.fill();c.restore()
 }
 function paint(a){
  if(!intensity||!a.cast)return
  c.beginPath()
  const area=a.cast(x,up,z,null,0,0,poly=>{
   const q=[]
   for(let i=0;i<poly.length;i+=2)q.push(point(a.at((poly[i]-.5)*a.w,(poly[i+1]-.5)*a.h)))
   trace(q)
  })
  if(area>0){
   c.fillStyle='rgba(0,8,24,'+(.77*intensity)+')'
   c.fill()
  }
 }
 return {panes,ground,paint,color:intensity?'#164769':'#08263f'}
}
