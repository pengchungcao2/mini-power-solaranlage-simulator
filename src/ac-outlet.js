// One AC destination per home. Plan coordinates are centimetres from the
// centre of the clear floor. World coordinates are metres from the facade.
import {Vector3} from 'three'
import {shellMetrics,wallObstacles} from './surfaces.js'
import {wallSegments,doorRect,outletArea,size as itemSize} from './room-plan.js'

export const outletId='ac.home'
const {abs,min,max,round,hypot,PI}=Math
const safe=(n,a,b)=>max(a,min(b,n))
export const floorNumber=(p,l)=>p.houseType==='apartment'?2:l
export const outletName=p=>p.id==='park'?'Musterfeld':floorNumber(p,p.houseDesign?.outlet?.level||0)?floorNumber(p,p.houseDesign?.outlet?.level||0)+'. OG':'EG'
export function outletValid(d,a){
 return a==null||Number.isInteger(a.level)&&!!d.levels?.[a.level]&&Number.isFinite(a.x)&&Number.isFinite(a.z)&&
  abs(a.x)<=d.width/2+.001&&abs(a.z)<=d.depth/2+.001&&Number.isInteger(a.height)&&a.height>=20&&a.height<=200&&
  ['wall','left','right','back','inside','floor'].includes(a.side)&&Number.isInteger(a.turn)&&a.turn>=0&&a.turn<=3
}
// Called only after the floor topology has been validated. A partition
// socket must still have a solid support on the selected side after an edit.
export function outletIssue(d,a=d.outlet){
 const area=outletArea(a)
 if(!area)return ''
 const [x,z,w,h]=area
 if(abs(x)*2+w>d.width||abs(z)*2+h>d.depth||a.side==='floor'&&a.turn!==0)
  return 'AC-Anschlusspunkt innerhalb des Raums platzieren.'
 const overlap=([u,v,s,t])=>2*abs(x-u)<w+s&&2*abs(z-v)<h+t
 let supported=a.side==='floor'
 for(const wall of d.levels[a.level].walls){
  const vertical=wall.x1===wall.x2
  for(const seg of wallSegments(wall)){
   const [u,v,s,t]=seg
   if(a.side==='inside'&&vertical===!!(a.turn%2)&&
      (vertical?a.x===u&&2*abs(a.z-v)+30<=t:a.z===v&&2*abs(a.x-u)+30<=s))supported=true
   if(overlap(seg))return 'AC-Anschlusspunkt von der Trennwand abrücken.'
  }
  if(wall.doors.some(door=>overlap(doorRect(wall,door,80))))return 'Türöffnung frei halten.'
 }
 return supported?'':'AC-Anschlusspunkt zuerst von der Trennwand versetzen.'
}
// A floor change keeps the requested coordinates whenever possible. When a
// different layout blocks the post, project it onto the nearest free edge.
function floorTransfer(d,a){
 const items=d.home.filter(q=>q.level===a.level).map(q=>[q.x,q.z,...itemSize(q)])
 const free=q=>!outletIssue(d,q)&&!items.some(([x,z,w,h])=>2*abs(x-q.x)<w+34&&2*abs(z-q.z-4)<h+36)
 if(free(a))return a
 const xs=new Set([a.x]),zs=new Set([a.z])
 const add=([x,z,w,h])=>{
  xs.add(Math.floor(x-w/2-17)).add(Math.ceil(x+w/2+17))
  zs.add(Math.floor(z-h/2-22)).add(Math.ceil(z+h/2+14))
 }
 for(const item of items)add(item)
 for(const wall of d.levels[a.level].walls){
  wallSegments(wall).forEach(add)
  for(const door of wall.doors)add(doorRect(wall,door,80))
 }
 let result=null,dist=Infinity
 for(const x of xs)for(const z of zs){
  const gap=hypot(a.x-x,a.z-z)
  if(gap<dist&&free({...a,x,z})){result={...a,x,z};dist=gap}
 }
 return result
}
export function outletOf(d){
 const a=d.outlet
 if(a&&outletValid(d,a))return {id:outletId,...a}
 return {id:outletId,x:d.houseType==='apartment'?176:111,z:d.depth/2,height:85,level:0,side:'wall',turn:0}
}
export const pointLabel=a=>'X '+a.x+' cm · Z '+a.z+' cm · '+a.height+' cm hoch'
export function outletWorld(p,wx){
 const d=p.houseDesign
 // Preserve the original point for sites without a custom interior.
 if(!Number.isFinite(d?.depth)||p.id==='park')return {point:new Vector3(1.11,1.09,p.id==='park'?4.348:.25),face:p.id==='park'?'ground':'wall',level:0,height:85,heading:0}
 if(!Number.isFinite(wx?.floorRise)||!Number.isFinite(wx?.extent))wx=shellMetrics(p)
 const a=outletOf(d),floor=floorNumber(p,a.level)
 const y=.24+floor*wx.floorRise+a.height/100
 if(a.side==='floor')return {...a,point:new Vector3(a.x/100,y,a.z/100-wx.extent/2+.1),heading:0,face:'floor'+floor}
 const normal=new Vector3([0,1,0,-1][a.turn],0,[1,0,-1,0][a.turn])
 // The outside walls are 20 cm thick; the connector is 25 cm from
 // their outside face. On a partition the mounting face is 5 cm out.
 const point=new Vector3(a.x/100,y,a.z/100-wx.extent/2)
 point.addScaledVector(normal,a.side==='inside'?.30:.45)
 return {...a,point,heading:a.turn*PI/2,face:a.side==='inside'?'floor'+floor:a.side}
}

// Project a gesture onto wall segments, excluding doorways and windows.
// Door cuts and the roof/floor editor use the same wall topology.
export function positionOutlet(p,target,level,forceSide=''){
 const d=p.houseDesign,wx=shellMetrics(p),floor=floorNumber(p,level)
 const height=safe(round(target.height??outletOf(d).height),20,200)
 const y=.24+wx.floorRise*floor+height/100
 const {x,z}=target, hw=d.width/2,hd=d.depth/2
 const holes=wallObstacles(p,wx)
 if(!floor)holes.wall.push({x:0,y:1.28,w:1.70,h:2.56},{x:-1.05,y:1.46,w:.49,h:1.13})
 let result=null,dist=Infinity
 function offer(side,vertical,fixed,lo,hi,turn){
  if(hi<lo||forceSide&&forceSide!==side)return
  const a=safe(round(vertical?z:x),Math.ceil(lo),Math.floor(hi))
  const u=vertical?fixed:a,v=vertical?a:fixed
  const gap=hypot(u-x,v-z)
  if(gap<dist){
   dist=gap
   result={level,x:u,z:v,turn,height,side}
  }
 }
 for(const [side,v,edge,end,turn] of [['wall',false,hd,hw,0],['back',false,-hd,hw,2],['left',true,-hw,hd,3],['right',true,hw,hd,1]]){
  let ranges=[[-end+16,end-16]]
  for(const a of holes[side]){
   if(abs(a.y-y)>a.h/2+.20)continue
   const middle=100*(a.x+(v?wx.extent/2:0)),pad=a.w*50+15
   ranges=ranges.flatMap(([l,r])=>[[l,min(r,middle-pad)],[max(l,middle+pad),r]]).filter(([l,r])=>Math.ceil(l)<=Math.floor(r))
  }
  for(const [l,r] of ranges)offer(side,v,edge,l,r,turn)
 }
 for(const wall of d.levels[level].walls){
  const v=wall.x1===wall.x2
  for(const [u,w,width,depth] of wallSegments(wall)){
   const mid=v?w:u,run=(v?depth:width)/2-15
   const turn=v?(x<u?3:x===u&&target.turn===3?3:1):(z<w?2:z===w&&target.turn===2?2:0)
   offer('inside',v,v?u:w,mid-run,mid+run,turn)
  }
 }
 if(forceSide==='floor'||(!forceSide&&dist>35)){
  const a={level,height,side:'floor',turn:0,x:round(safe(x,-hw+17,hw-17)),z:round(safe(z,-hd+17,hd-22))}
  return target.level!=null&&target.level!==level?floorTransfer(d,a):a
 }
 return result
}
export function outletSymbol(a,active=false,scale=1){
 const bg=active?'#ffbf43':'#00796c',ink=active?'#0c2940':'white'
 const k=safe(scale,.55,2.4)
 return '<g data-hd-object="outlet" data-hd-id="'+outletId+'" class="hd-outlet" transform="translate('+a.x+' '+a.z+') scale('+k+')" aria-label="AC-Anschluss">'+
  '<title>AC-Anschluss · '+pointLabel(a)+'</title><circle r="38" fill="transparent"/>'+
  '<rect x="-34" y="-19" width="68" height="38" rx="14" fill="'+bg+'" stroke="white" stroke-width="2.6"/>'+
  '<g stroke="'+ink+'" fill="none" stroke-width="3.3" stroke-linecap="round"><path d="M-21 -10v7m9-7v7m-13 0h17v2a8.5 8.5 0 0 1-17 0zM-16 7v4"/></g>'+
  '<text x="12" y="0" fill="'+ink+'" font-size="18">AC</text></g>'
}
