import {outletWorld} from './ac-outlet.js'
// The edit preview and live cutaway share the same origin, wall openings,
// furniture transforms and finish materials. Dimensions here are in metres.
import {CanvasTexture,RepeatWrapping,SRGBColorSpace,PlaneGeometry,Mesh} from 'three'
import {box,group,mat,pack,shade,V,PI,wood,gravel,plaster} from './art.js'
import {shellMetrics,openings} from './surfaces.js'
import {doorRect,wallSegments,enterHome,floorSize} from './room-plan.js'
import {furnish,roomOrigin} from './living.js'
import {interiorFinish} from './house-finishes.js'
import {exteriorFinish,paintSwatches} from './house-exterior.js'

const timber=0x9b7856,pvc=0xeee9e0,trim=0xd6cfc0
const pane=mat(0xa6c9d3,{roughness:.27,metalness:.1,emissive:0x18272c})
const marked=mat(0xffb446,{emissive:0x8d4412,roughness:.45})
const wallMaterials=new Map(),floorMaterials=new Map(),floorMaps=new Map()
const {max,min}=Math

// Two repeatable neutral maps are tinted by the chosen swatch. Scale the UVs
// with the floor, so resizing a home never stretches the boards or grout.
function floorMap(stone){
 if(floorMaps.has(stone))return floorMaps.get(stone)
 if(!globalThis.document?.createElement||document.body?.dataset.renderer==='canvas2d')return null
 const canvas=document.createElement('canvas')
 const width=canvas.width=1024,depth=canvas.height=stone?1024:512
 const ctx=canvas.getContext('2d')
 if(!ctx)return null
 const cols=stone?4:2,rows=stone?4:12,w=width/cols,h=depth/rows
 let seed=113
 const rand=()=>((seed=(seed*1664525+1013904223)>>>0)/4294967296)
 ctx.fillStyle=stone?'#bdbdbd':'#9e9e9e';ctx.fillRect(0,0,width,depth)
 for(let row=0;row<rows;row++){
  const offset=stone?0:((row*5)%9)*w/9
  for(let col=0;col<cols;col++){
   const base=stone?231+rand()*12:219+rand()*30
   for(const shift of [0,width]){
    const x=col*w-offset+shift,y=row*h
    if(x>=width)continue
    ctx.fillStyle='rgb('+base+' '+base+' '+base+')'
    ctx.fillRect(x,y,w-(stone?1.8:1.2),h-(stone?1.8:1.1))
    if(stone)continue
    ctx.save()
    ctx.beginPath();ctx.rect(x,y,w-1,h-1);ctx.clip()
    for(let i=0;i<36;i++){
     const v=y+rand()*h
     ctx.beginPath();ctx.moveTo(x,v)
     ctx.bezierCurveTo(x+w*.33,v+rand()*9-4,x+w*.7,v+rand()*9-4,x+w,v-1+rand()*2)
     ctx.lineWidth=.25+rand()*1.2
     ctx.strokeStyle=rand()<.5?'#5c5c5c20':'#ffffff65';ctx.stroke()
    }
    ctx.restore()
   }
  }
 }
 if(stone)for(let i=0;i<26000;i++){
  ctx.fillStyle=i%3?'#97979730':'#ffffff80'
  ctx.fillRect(rand()*width,rand()*depth,1+rand()*3,1+rand()*2)
 }
 const map=new CanvasTexture(canvas)
 map.wrapS=map.wrapT=RepeatWrapping
 map.colorSpace=SRGBColorSpace;map.anisotropy=4
 floorMaps.set(stone,map)
 return map
}
function flooring(parent,span,run,finish){
 const stone=finish.id==='stone'||finish.id==='slate'
 if(!floorMaterials.has(finish.id)){
  const map=floorMap(stone)
  const material=mat(finish.color,{map,roughness:stone?.74:.53,
   bumpMap:(stone?gravel:wood)?.map??map,bumpScale:stone?.0025:.0008})
  material.userData.floorFinish=stone?'tile':'plank'
  if(map)material.color.multiplyScalar(1.19)
  floorMaterials.set(finish.id,material)
 }
 const geometry=new PlaneGeometry(span,run)
 geometry.userData.transient=true
 const uv=geometry.attributes.uv
 for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*span/(stone?2.4:4.4),uv.getY(i)*run/(stone?2.4:2.16))
 const floor=new Mesh(geometry,floorMaterials.get(finish.id))
 floor.rotation.x=-PI/2;floor.receiveShadow=true
 floor.name='Boden · '+finish.name;parent.add(floor)
}

function perimeter(parent,plan,wx,base,span,run,color){
 // Outside walls are 20 cm thick. The far side retains its real reveals,
 // while the front and returns are cut below the line of sight.
 const views=openings(plan,wx),height=wx.floorRise-.2
 const frame=paintSwatches.frame[exteriorFinish(plan.houseDesign?.finish)?.frame]??pvc
 const recessed=group(parent,0,0,-run/2)
 const windowRows=views.back.filter(q=>q.y>base&&q.y<base+height)
  .map(q=>({...q,x:-q.x,y:q.y-base})).sort((a,b)=>a.x-b.x)
 const rear=(l,r,b,t)=>{
  if(r<=l||t<=b)return
  box(recessed,(l+r)/2,(b+t)/2,-.1,r-l,t-b,.2,color)
  if(!b)box(recessed,(l+r)/2,.049,.008,r-l,.098,.016,trim)
 }
 let edge=-span/2
 for(const {x,y,w,h} of windowRows){
  const left=x-w/2,right=x+w/2,bottom=max(0,y-h/2),top=min(height,y+h/2)
  if(left<edge||right>span/2||top-bottom<.15)continue
  rear(edge,left,0,height);rear(left,right,0,bottom);rear(left,right,top,height)
  const cy=(bottom+top)/2
  box(recessed,x,cy,-.108,w,top-bottom,.022,pane)
  for(const s of [-1,1]){
   box(recessed,x+s*(w/2-.036),cy,-.089,.072,top-bottom,.092,frame)
   box(recessed,x,s<0?bottom+.036:top-.036,-.089,w-.144,.072,.092,frame)
  }
  if(w>1.18){
   box(recessed,x,cy,-.082,.065,top-bottom-.144,.085,frame)
   box(recessed,x+.03,cy,-.032,.094,.018,.024,0x776b5e)
  }
  if(bottom>.06)box(recessed,x,bottom-.025,-.091,w+.044,.05,.214,trim)
  edge=right
 }
 rear(edge,span/2,0,height)
 box(recessed,0,height+.012,-.1,span,.024,.2,trim)
 for(const s of [-1,1]){
  const x=s*(span/2+.1)
  box(parent,x,.295,0,.2,.59,run+.4,color)
  box(parent,x,.602,0,.2,.024,run+.4,trim)
  box(parent,s*(span/2-.008),.049,0,.016,.098,run,trim)
 }
 const front=(l,r)=>{
  if(l>=r)return
  box(parent,(l+r)/2,.104,run/2+.1,r-l,.208,.2,color)
  box(parent,(l+r)/2,.22,run/2+.1,r-l,.024,.2,trim)
 }
 const doors=views.wall.filter(q=>q.patio&&q.y>base&&q.y<base+height)
 if(base<.3)doors.push({x:0,w:1.42})
 edge=-span/2
 for(const {x,w} of doors.sort((a,b)=>a.x-b.x)){
  front(edge,x-w/2)
  box(parent,x,.006,run/2+.1,w,.012,.2,timber)
  edge=x+w/2
 }
 front(edge,span/2)
}

function partitions(parent,floor,index,color){
 for(const wall of floor.walls){
  const selected=index?.kind==='wall'&&index.id===wall.id
  const alongX=wall.z1===wall.z2,h=alongX?.74:.81
  const parts=group(parent)
  parts.name='Wand · '+wall.id
  for(const [x,z,w,d] of wallSegments(wall)){
   const a=x/100,b=z/100,s=w/100,t=d/100
   box(parts,a,h/2,b,s,h,t,color)
   box(parts,a,h+.013,b,s,.026,t,selected?marked:timber)
   box(parts,a,.045,b,s+(alongX?0:.022),.09,t+(alongX?.022:0),trim)
   if(wood)shade(parts,a,.003,b,s+.19,t+.19,false,true)
  }
  for(const door of wall.doors){
   const [x,z]=doorRect(wall,door),w=door.width/100
   const frame=group(parts,x/100,0,z/100)
   frame.name='Durchgang · '+door.id
   if(!alongX)frame.rotation.y=-PI/2
   const picked=index?.kind==='door'&&index.id===door.id
   const paint=picked?marked:pvc
   // The jambs sit on the wall ends, leaving the full specified width
   // open. A low threshold marks the passable area without a door leaf.
   for(const s of [-1,1])box(frame,s*(w/2+.028),1.01,0,.056,2.02,.137,paint)
   box(frame,0,2.055,0,w+.112,.07,.137,paint)
   box(frame,0,.004,0,w,.008,.14,picked?marked:timber)
   if(picked)for(const s of [-1,1]){
    box(frame,0,.012,s*.39,w,.014,.055,marked)
    box(frame,s*w/2,.012,0,.051,.014,.78,marked)
   }
  }
 }
}

export function previewRoom(plan,level,index){
 const design=plan.houseDesign
 const selected=index?.kind==='item'?index.id:null
 const state={level,editor:'preview',minute:720,home:design?.home,active:design?.active??[],selected,focus:selected}
 enterHome(state,plan)
 return state
}

export function makeHouseInterior(parent,plan,level,index=null,live=null,pin=null){
 const state=live??previewRoom(plan,level,index)
 if(live)enterHome(state,plan)
 const wx=shellMetrics(plan),origin=roomOrigin(plan,{wx},state)
 const [w,d]=floorSize(state.home),span=w/100,run=d/100
 const floor=plan.houseDesign?.levels[state.level]
 const finish=interiorFinish(plan)
 if(!wallMaterials.has(finish.wall.id))wallMaterials.set(finish.wall.id,mat(finish.wall.color,
  {roughness:.91,bumpMap:plaster?.map??null,bumpScale:.0015}))
 const color=wallMaterials.get(finish.wall.id)
 const interior=group(parent)
 interior.userData.houseInterior=true
 const shell=group(interior,...origin.toArray())
 shell.name='Grundriss · '+(floor?.label??state.level)
 box(shell,0,-.116,0,span+.4,.224,run+.4,0x756f69)
 if(live&&origin.y>.3)box(shell,0,-origin.y/2-.114,0,span+.31,origin.y-.228,run+.31,0xcac1b2)
 flooring(shell,span,run,finish.floor)
 perimeter(shell,plan,wx,origin.y,span,run,color)
 if(floor)partitions(shell,floor,index,color)
 const a=outletWorld(plan,wx)
 if(a.side&&a.level===state.level){
  // Cutaway symbol sits on the floor-plan anchor, including on the
  // hidden near walls; the actual cable terminates on the correct side.
  // The faceplate sits 30 cm from the partition centreline, in the
  // editor as well as in the occupied house.
  const offset=a.side==='inside'?.20:0
  const point=group(shell,a.x/100+offset*Math.sin(a.heading),a.height/100,a.z/100+offset*Math.cos(a.heading))
  point.rotation.y=a.heading
  point.name='AC-Anschluss'
  const accent=index?.kind==='outlet'?marked:0x007e73
  if(offset)box(point,0,0,-.116,.18,.22,.094,trim)
  if(a.side==='floor')box(point,0,-a.height/200,0,.09,a.height/100,.09,trim)
  box(point,0,0,0,.24,.29,.16,accent)
  for(const sign of [-1,1]){
   box(point,0,0,.09*sign,.178,.207,.026,pvc)
   for(const offset of [-.04,.04])box(point,offset,0,.108*sign,.028,.052,.016,trim)
  }
  box(point,0,.15,0,.24,.018,.16,accent)
 }
 pack(shell)
 const refresh=furnish(interior,origin,state,pin,plan)
 refresh(1)
 const center=origin.clone().add(V(0,.72,0)),eye=center.clone().addScaledVector(V(.19,1,.62),max(span,run))
 return {center,eye,span:span+.4,run:run+.4,refresh,interior}
}
