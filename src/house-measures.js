// All distances refer to the inside face of a wall. A door is part of
// its wall line for this purpose. Occupancy is still checked separately.
import {size,wallThickness,doorRect} from './room-plan.js'
import {GRID} from './house-design.js'

export function wallDistances(d,a){
 const [w,h]=size(a),walls=d.levels[a.level].walls
 const values=[]
 for(const [axis,sign,key,label] of [['x',-1,'left','Links'],['x',1,'right','Rechts'],['z',-1,'back','Oben'],['z',1,'front','Unten']]){
  const across=axis==='x',other=across?'z':'x'
  const edge=a[axis]+sign*(across?w:h)/2
  let distance=(across?d.width:d.depth)/2-sign*edge
  let offset=a[other]
  for(const wall of walls){
   // A projecting wall can end in front of the item. Its end face
   // also sets a limit even if the wall runs along the measurement.
   const first=wall[axis+'1'],last=wall[axis+'2'],crossing=first===last
   const gap=Math.min(first*sign,last*sign)-edge*sign-(crossing?wallThickness/2:0)
   if(gap<0||gap>=distance)continue
   const start=wall[other+'1'],end=wall[other+'2'],half=(across?h:w)/2
   const side=crossing?0:wallThickness/2
   const lo=Math.max(Math.min(start,end)-side,a[other]-half)
   const hi=Math.min(Math.max(start,end)+side,a[other]+half)
   if(lo>=hi)continue
   distance=gap
   offset=Math.min(hi,Math.max(lo,a[other]))
  }
  values.push({axis,sign,key,label,distance,edge,offset})
 }
 return values
}
export function changeDistance(d,a,key,cm){
 const {axis,sign,distance}=wallDistances(d,a).find(m=>m.key===key)
 // Keep at least the 2 cm placement margin on the 5 cm editing grid.
 const delta=Math.min(Math.floor((distance-2)/GRID),Math.round((distance-cm)/GRID))*GRID
 return {kind:'item',id:a.id,[axis]:a[axis]+delta*sign}
}
export function changeLength(w,cm){
 const key=w.x1===w.x2?'z':'x',start=w[key+'1']
 return {kind:'wall',id:w.id,[key+'2']:start+Math.sign(w[key+'2']-start)*cm}
}

// Draw in centimetres, keep labels readable as the user zooms. Short
// spans retain their witness marks and editable value in the inspector.
export function measurements(d,sel,scale,preview=false,level=sel?.object?.level){
 if(!sel||!(scale>0))return ''
 const {kind,object:a,wall}=sel
 const px=1/scale,fs=12*px
 const labels=d.home.filter(b=>b.level===level&&b.id!==a.id).map(b=>[b.x,b.z,...size(b)])
 function dimension(axis,start,end,offset,key){
  const length=Math.abs(end-start)
  if(!length)return ''
  const label=length.toLocaleString('de-DE',{maximumFractionDigits:1})+' cm'
  const width=fs*(.57*label.length+1),height=fs*2
  const v=axis==='z',rotation=v?'rotate(-90)':''
  const x=v?offset:(start+end)/2,y=v?(start+end)/2:offset
  const half=length/2,tick=5*px
  let out='<g transform="translate('+x+' '+y+') '+rotation+'"><path d="M-'+half+' 0H'+half+'M-'+half+' '+(-tick)+'v'+(2*tick)+'M'+half+' '+(-tick)+'v'+(2*tick)+'"/>'
  if(length>=width+5*px){
   const w=v?height:width,h=v?width:height
   // Keep the labels clear of other selectable pieces of furniture.
   for(const shift of [0,-height,height]){
    const u=x+(v?shift:0),j=y+(v?0:shift)
    if(labels.some(([cx,cz,l,k])=>2*Math.abs(u-cx)<w+l&&2*Math.abs(j-cz)<h+k))continue
    labels.push([u,j,w,h])
    out+='<g transform="translate(0 '+shift+')"'+(key&&!preview?' data-hd-measure="'+key+'"':'')+'><rect x="'+(-width/2)+'" y="'+(-height/2)+'" width="'+width+'" height="'+height+'" rx="'+4*px+'"/>'+
     '<text x="0" y="0" font-size="'+fs+'">'+label+'</text></g>'
    break
   }
  }
  return out+'</g>'
 }
 if(kind==='item')return wallDistances(d,a).map(({axis,sign,key,distance,edge,offset})=>
  distance>0?dimension(axis,edge,edge+sign*distance,offset,key):'').join('')
 const w=kind==='wall'?a:wall
 const horizontal=w.z1===w.z2,axis=horizontal?'x':'z',other=horizontal?'z':'x'
 const start=w[axis+'1'],end=w[axis+'2']
 const offset=w[other+'1']+(w[other+'1']>0?-1:1)*24*px
 if(kind==='wall')return dimension(axis,start,end,offset,'length')
 const center=doorRect(w,a)[horizontal?0:1],radius=Math.sign(end-start)*a.width/2
 return dimension(axis,center-radius,center+radius,offset,'width')+
  dimension(axis,start,center-radius,offset,null)+dimension(axis,center+radius,end,offset,null)
}
