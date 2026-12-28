// Local, disposable geometry for the test bench. Coordinates in metres.
// All static hardware is batched per finish, including ribs and fasteners.
import * as T from 'three'
import {hardwareFinish} from './scene-grade.js'
import {brushedMetal} from './brushed-metal.js'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'

const {PI}=Math
export const ink=0x1d2126, boot=0x11151a, metal=0x8c939b, rim=0xb9c0c6
export const twice=[-1,1]

// Cached Web equipment clones share their display material. One aggregate
// reading across a parallel plant, without inventing tower-specific data.
const panelScreens=new WeakMap()
export function installedDisplay(appliance,capacity){
 if(!(capacity>0))return null
 const writers=new Set()
 appliance.traverse(o=>{
  const write=panelScreens.get(o.material)
  if(write)writers.add(write)
 })
 if(!writers.size)return null
 let last
 return stored=>{
  const value=Number.isFinite(stored)?Math.round(100*Math.max(0,Math.min(1,stored/capacity))):null
  if(value===last)return false
  for(const write of writers)write(value)
  last=value
  return true
 }
}

export function workshop(role){
 const root=new T.Group()
 root.name='Lab · '+role
 const buffers=new Map(),plates=[],screens=[],ports={},uvCanvas=typeof document!=='undefined'&&typeof document.createElement==='function'
 const origin=new T.Vector3(),rgb=new T.Color()
 let light,screen,shown,disposed=false
 function add(shape,x,y,z,color,finish='body',axis){
  let g=shape
  if(axis==='x')g.rotateZ(-PI/2)
  if(axis==='z')g.rotateX(PI/2)
  g.translate(x+origin.x,y+origin.y,z+origin.z)
  if(shape.index){g=shape.toNonIndexed();shape.dispose()}
  g.deleteAttribute('uv')
  const attr=new T.BufferAttribute(new Float32Array(g.attributes.position.count*3),3)
  const gradient=Array.isArray(color)
  if(!gradient)rgb.setHex(color)
  for(let i=0;i<attr.count;i++){
   if(gradient)rgb.setHex(color[i])
   attr.setXYZ(i,rgb.r,rgb.g,rgb.b)
  }
  g.setAttribute('color',attr)
  if(!buffers.has(finish))buffers.set(finish,[])
  buffers.get(finish).push(g)
 }
 function box(x,y,z,w,h,d,c,r=0,f){
  const g=r>0?new RoundedBoxGeometry(w,h,d,1,Math.min(w,h,d,r*2)*.49):new T.BoxGeometry(w,h,d)
  add(g,x,y,z,c,f)
 }
 function casting(shape,z,depth,colour,finish='body'){
  const bevel=Math.min(depth*.27,.00072)
  add(new T.ExtrudeGeometry(shape,{depth:depth-2*bevel,steps:1,curveSegments:4,
   bevelSegments:1,bevelThickness:bevel,bevelSize:0}),0,0,z+bevel,colour,finish)
 }
 function pin(x,y,z,r,h,c,axis='z',f,n=12){
  add(new T.CylinderGeometry(r,r,h,n),x,y,z,c,f,axis)
 }
 function lead(points,r=.003,colour=boot){
  const path=new T.CatmullRomCurve3(points.map(x=>new T.Vector3(...x)))
  add(new T.TubeGeometry(path,16,r,6,false),0,0,0,colour)
 }
 // A real sloped quadrilateral. Corners run counterclockwise from the bottom left.
 function facet(a,b,c,d,colour,f='body',faceBias=0){
  const g=new T.BufferGeometry()
  const vertices=[...a,...b,...c]
  if(c.some((x,i)=>x!==d[i]))vertices.push(...a,...c,...d)
  g.setAttribute('position',new T.Float32BufferAttribute(vertices,3))
  g.computeVertexNormals()
  // Subpixel cooling ribs retain their silhouette. Soften their specular
  // peaks instead of adding a second material or a distance-dependent mesh.
  if(faceBias){
   const n=g.attributes.normal
   for(let i=0;i<n.count;i++){
    const z=n.getZ(i)+faceBias,k=1/Math.hypot(n.getX(i),n.getY(i),z)
    n.setXYZ(i,n.getX(i)*k,n.getY(i)*k,z*k)
   }
  }
  if(Array.isArray(colour))colour=[colour[0],colour[1],colour[2],colour[0],colour[2],colour[3]]
  add(g,0,0,0,colour,f)
 }
 // Tapered cast front or angled fascia, open at the back against its housing.
 function bevel(w,h,z,depth,ratio,low,high,colours,full=false){
  const [base,lid,side]=colours
  const x=w/2,u=x*ratio,t=z+depth
  facet([-x,0,z],[x,0,z],[u,low,t],[-u,low,t],base)
  if(full){
   facet([-u,low,t],[u,low,t],[x,h,z],[-x,h,z],lid,'glass')
   facet([-x,0,z],[-u,low,t],[-x,h,z],[-x,h,z],side)
   facet([u,low,t],[x,0,z],[x,h,z],[x,h,z],side)
  }else{
   facet([-u,high,t],[u,high,t],[x,h,z],[-x,h,z],lid)
   facet([-x,0,z],[-u,low,t],[-u,high,t],[-x,h,z],side)
   facet([u,low,t],[x,0,z],[x,h,z],[u,high,t],side)
   facet([-u,low,t],[u,low,t],[u,high,t],[-u,high,t],ink,'glass')
  }
 }
 function plate(x,y,z,w,h,r,c,side=0,f='glass'){
  const shape=new T.Shape()
  const a=w/2,b=h/2
  r=Math.min(a,b,r)
  shape.moveTo(-a+r,-b)
  shape.lineTo(a-r,-b);shape.quadraticCurveTo(a,-b,a,-b+r)
  shape.lineTo(a,b-r);shape.quadraticCurveTo(a,b,a-r,b)
  shape.lineTo(-a+r,b);shape.quadraticCurveTo(-a,b,-a,b-r)
  shape.lineTo(-a,-b+r);shape.quadraticCurveTo(-a,-b,-a+r,-b)
  shape.closePath()
  const g=new T.ShapeGeometry(shape,4)
  if(side)g.rotateY(side*PI/2)
  add(g,x,y,z,c,f)
 }
 function jack(x,y,z,s=1,r=.010,port=null){
  // Keyed grip, two collars, sunken contact. Decorative only.
  const length=r*2.85
  for(const [offset,len,rad,c] of [[.25,.78,1.35,ink],[1.45,2,1.02,boot],[2.25,.54,1.09,0x35393d],[2.64,.42,.9,ink],[2.87,.04,.64,0x080a0c]]){
   pin(x+s*offset*r,y,z,rad*r,len*r,c,'x')
  }
  if(port)anchor(port,x+s*length,y,z)
 }
 function anchor(role,x,y,z){
  if(!ports[role])ports[role]=[origin.x+x,origin.y+y,origin.z+z]
 }
 function feet(w,d,h=.012){
  for(const s of twice)for(const t of twice)
   box(s*w*.372,-h/2,t*d*.345,Math.min(.066,w*.076),h,Math.min(.05,d*.14),boot,.002)
 }
 function fins(w,h,d,n=24,c=0x393e43){
  // Set the origin at the back of the heatsink.
  const pitch=w/n
  for(let i=0;i<n;i++)box((i+.5-n/2)*pitch,h/2,d/2,Math.min(.004,pitch*.45),h,d,c)
 }
 function grip(w,h,d,y=h*.883,c=ink,dz=.041*d){
  const opening=Math.min(.042,h*.119),r=opening*.36,span=d*.50
  for(const s of twice){
   plate(s*(w/2+.0004),y,dz,span,opening,r,0x626568,s,'body')
   plate(s*(w/2+.0008),y+.0005,dz,span-.003,opening-.002,r,c,s)
   plate(s*(w/2+.0011),y+.0018,dz,span-.005,opening*.77,r,0x0c1015,s)
   // Lower return of the moulded handhold catches light inside the slot.
   const ledge=(u,v)=>[s*(w/2+.0013),y+v*opening,dz-s*u*span]
   facet(ledge(-.356,-.46),ledge(.356,-.46),ledge(.418,-.198),ledge(-.418,-.198),
    [0x81868a,0x65696d,0x292d30,0x393d3f])
   box(s*(w/2+.0014),y-opening*.49,dz,.001,.0011,span*.77,0x999ea1)
  }
 }
 // Hexagonal retaining nut, coloured identification ring, recessed bore.
 // The contact plane itself is shared with the cable renderer.
 function pvJack(x,y,z,sign,side){
  const layer=(shift,r,h,c,n)=>pin(x+(side==='right'?-shift:side?shift:0),y,z+(side?0:shift),r,h,c,side?'x':'z','body',n)
  layer(.008,.0112,.006,0x34383d,6)
  layer(.0047,.0095,.003,sign>0?0xb44435:0x858d94,10)
  layer(.0018,.0089,.003,0x181b1e,10)
  layer(.00025,.0056,.0005,0x06090b,8)
 }
 function button(x,y,z,r,tilt){
  for(const [size,t,colour,finish] of [[1,0,0x808a90,'body'],[.89,.00045,boot,'glass'],[.42,.0008,0xffffff,'led']]){
   const g=new T.CircleGeometry(size*r,16)
   g.rotateX(tilt)
   add(g,x,y,z+t,colour,finish)
  }
 }
 function offset(x,y,z,fn){
  const saved=origin.clone()
  origin.add(new T.Vector3(x,y,z))
  try{fn()}finally{origin.copy(saved)}
 }
 function label(text,x,y,z,width,height,colour='#e9e9eb',tilt=0,turn=0,{yaw=0,fit=false}={}){
  if(uvCanvas)plates.push({text,x:x+origin.x,y:y+origin.y,z:z+origin.z,width,height,colour,tilt,turn,yaw,fit})
 }
 function display(x,y,z,w,h,tilt=0){
  if(uvCanvas)screens.push({x:x+origin.x,y:y+origin.y,z:z+origin.z,width:w,height:h,tilt})
 }
 function part(geometry,material,name,shadow=false){
  const m=new T.Mesh(geometry,material)
  m.name=role+' / '+name
  m.castShadow=m.receiveShadow=shadow
  root.add(m)
  return m
 }
 function merged(parts){
  const g=mergeGeometries(parts)
  for(const p of parts)p.dispose()
  return g
 }
 // Procedural silk-screen text only. The casing and displays use depth-tested geometry.
 function lettering(list,lcd=false){
  if(!list.length||typeof document==='undefined')return
  const sheet=document.createElement('canvas')
  const w=lcd?128:384,h=64,rows=lcd?1:list.length
  sheet.width=w;sheet.height=h*rows
  const c=sheet.getContext('2d')
  if(!c)return
  c.textAlign='center';c.textBaseline='middle'
  const planes=list.map(({text,colour,x,y,z,width,height,tilt,turn,yaw,fit},i)=>{
   const p=new T.PlaneGeometry(width,height)
   const uv=p.attributes.uv
   if(!lcd){
    c.fillStyle=colour
    c.font='600 49px Arial, sans-serif'
    if(fit&&c.measureText&&c.scale){
     c.save()
     c.translate(w/2,(i+.50)*h)
     c.scale((w-18)/Math.max(1,c.measureText(text).width),1)
     c.fillText(text,0,0)
     c.restore()
    }else c.fillText(text,w/2,(i+.50)*h,w-12)
    for(let j=0;j<uv.count;j++)uv.setY(j,1-(i+1-uv.getY(j))/rows)
   }
   if(turn)p.rotateZ(turn)
   p.rotateX(tilt)
   if(yaw)p.rotateY(yaw)
   p.translate(x,y,z)
   return p
  })
  const map=new T.CanvasTexture(sheet)
  map.colorSpace=T.SRGBColorSpace;map.anisotropy=4
  if(lcd){map.generateMipmaps=false;map.minFilter=T.LinearFilter}
  const mat=new T.MeshBasicMaterial({map,transparent:true,depthWrite:false,toneMapped:false})
  if(!lcd)mat.userData.printedCase=true
  part(merged(planes),mat,lcd?'Anzeige':'Beschriftung')
  if(lcd){
   screen=n=>{
    if(n===shown)return
    shown=n
    c.clearRect(0,0,w,h)
    c.font='bold 46px Consolas, monospace';c.fillStyle='#cdf6ff'
    c.fillText(n==null?'– –':n+'%',w/2,h/2,w-6)
    map.needsUpdate=true
   }
   panelScreens.set(mat,screen)
  }
 }
 function finish(info,caseCentred=false){
  for(const [type,parts] of buffers){
   const lamp=type==='led',gloss=type==='glass'
   const mat=lamp?new T.MeshBasicMaterial({color:0x55deef,vertexColors:true,toneMapped:false}):
     new T.MeshStandardMaterial({vertexColors:true,metalness:gloss ? 0 : .065,roughness:gloss ? .20 : .50,
       envMapIntensity:gloss ? .70 : .86})
   if(type==='alloy'){mat.metalness=.72;mat.roughness=.38;brushedMetal(mat)}
   if(!lamp)hardwareFinish(mat)
   if(lamp)light=mat
   part(merged(parts),mat,type,!lamp)
  }
  buffers.clear()
  lettering(plates);lettering(screens,true);screen?.(null)
  plates.length=0;screens.length=0
  const bounds=new T.Box3().setFromObject(root),size=bounds.getSize(new T.Vector3())
  const middle=bounds.getCenter(new T.Vector3())
  middle.y=bounds.min.y
  // A surveyed cabinet is centred on its housing. Projecting sockets can
  // be longer on just one side and must not move that recorded datum.
  if(caseCentred)middle.x=middle.z=0
  for(const item of root.children)item.geometry.translate(-middle.x,-middle.y,-middle.z)
  for(const key in ports)ports[key]=new T.Vector3(...ports[key]).sub(middle).toArray()
  root.userData={...info,role,size:{x:size.x,y:size.y,z:size.z},ports,schematic:true}
  return root
 }
 function update(colour,level=null){
  if(disposed)return
  light?.color.setHex(colour)
  screen?.(Number.isFinite(level)?Math.max(0,Math.min(100,Math.round(level*100))):null)
 }
 function dispose(){
  if(disposed)return
  disposed=true
  root.removeFromParent()
  for(const o of root.children){
   o.geometry?.dispose();o.material?.map?.dispose();o.material?.dispose()
  }
  root.clear()
  screen=light=null
 }
 return {box,casting,pin,lead,facet,bevel,plate,jack,anchor,feet,fins,grip,pvJack,button,offset,label,display,finish,update,dispose}
}

