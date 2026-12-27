import * as T from 'three'
import {parkEquipment} from './park-equipment.js'

// Generate one tile per material. Mipmaps filter the cell grid when each
// row is only a few pixels tall. No bitmap assets are added to the package.
function tile(own,width,height,paint){
 const canvas=document.createElement('canvas')
 canvas.width=width;canvas.height=height
 paint(canvas.getContext('2d'),width,height)
 const map=own(new T.CanvasTexture(canvas))
 map.colorSpace=T.SRGBColorSpace
 map.wrapS=map.wrapT=T.RepeatWrapping
 map.minFilter=T.LinearMipmapLinearFilter
 map.anisotropy=4
 return map
}
function moduleGlass(own,cols){
 const texture=tile(own,256,416,(c,w,h)=>{
  c.fillStyle='#232b32';c.fillRect(0,0,w,h)
  c.fillStyle='#a5adb3';c.fillRect(3,0,w-6,h)
  c.fillStyle='#142134';c.fillRect(6,5,w-12,h-10)
  const gradient=c.createLinearGradient(0,0,w*.86,h)
  gradient.addColorStop(0,'#274262');gradient.addColorStop(.54,'#192e48');gradient.addColorStop(1,'#253952')
  for(let i=0;i<6;i++)for(let j=0;j<18;j++){
   const x=8+i*40,y=8+j*22+(j<9?0:4)
   c.fillStyle=gradient;c.fillRect(x,y,39,21)
   c.fillStyle='#a4c1cc'
   c.fillRect(x-.75,y-.5,1.5,1.5)
   c.fillStyle='#688399'
   for(let b=1;b<6;b++)c.fillRect(x+b*6.66,y,.43,21)
  }
 })
 texture.repeat.x=cols
 return texture
}

// Blurred contact patches remain visible without the renderer shadow pass.
// The texture is transparent, so grass and gravel stay visible underneath.
function softShade(own,ends,opacity){
 const map=tile(own,192,96,(c,w,h)=>{
  for(const [x,y,margin] of [[w,0,ends],[0,h,.195]]){
   const g=c.createLinearGradient(0,0,x,y)
   for(const [at,v] of [[0,0],[margin*.35,.27],[margin*.72,.87],[margin,1]]){
    const color='rgba(255,255,255,'+v+')'
    g.addColorStop(at,color);g.addColorStop(1-at,color)
   }
   c.fillStyle=g;c.fillRect(0,0,w,h)
   c.globalCompositeOperation='destination-in'
  }
 })
 map.wrapS=map.wrapT=T.ClampToEdgeWrapping
 return own(new T.MeshBasicMaterial({map,color:0x142126,transparent:true,opacity,depthWrite:false,
  polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-1}))
}

function parkGround(p,batch,cube,standard,own){
 let seed=119
 const rnd=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
 const grass=tile(own,256,256,(c,w,h)=>{
  c.fillStyle='#7d8e50';c.fillRect(0,0,w,h)
  // Clusters of cut stalks within grass patches, rather than one enlarged
  // grain over the entire near field. Wrap clumps at the tile boundaries.
  for(let j=0;j<390;j++){
   const x=rnd()*w,y=rnd()*h
   c.fillStyle=rnd()<.5?'#374d2a55':'#b8c27365'
   for(let k=0;k<16;k++)c.fillRect((x+14*rnd())%w,(y+8*rnd())%h,2.1,1.3+rnd()*3)
  }
  for(let j=0;j<3200;j++){
   c.fillStyle=rnd()<.48?'#34432770':'#c6c98988'
   c.fillRect(rnd()*w,rnd()*h,1.15,.85+rnd()*2.2)
  }
 })
 grass.repeat.set(448,448)
 const base=standard(0xffffff,{map:grass})
 batch('Meadow',cube,base,[[0,-.25,0,2800,.5,2800]])
 const {width:w,depth:d,left,right,back,front}=p
 // Each lane uses identical world-scale UVs, even at junctions. Keep the
 // surface as one mesh regardless of how many fields the player bought.
 const gravel=tile(own,192,192,(c,w,h)=>{
  c.fillStyle='#a69d88';c.fillRect(0,0,w,h)
  for(let i=0;i<4200;i++){
   c.fillStyle=rnd()>.48?'#6c685c72':'#e6dcc17c'
   c.fillRect(rnd()*w,rnd()*h,.9+rnd()*1.7,.9+rnd()*1.6)
  }
 })
 const path=own(new T.BufferGeometry()),pts=[],uv=[],index=[]
 function lane(x,z,width,length){
  const start=pts.length/3
  for(const [i,j] of [[-1,-1],[1,-1],[1,1],[-1,1]]){
   const u=x+i*width*.5,v=z+j*length*.5
   pts.push(u,.014,v)
   uv.push(u/4.5,v/4.5)
  }
  index.push(start,start+2,start+1,start,start+3,start+2)
 }
 lane(0,front/2,w,front)
 for(const f of p.fields){
  lane(f.x,f.z-p.fieldDepth/2-2.8,p.fieldWidth+6,3.8)
  lane(f.x-p.fieldWidth/2-3,f.z,3.8,p.fieldDepth+5.9)
 }
 lane(right-2,back/2,4,-back)
 path.setAttribute('position',new T.Float32BufferAttribute(pts,3))
 path.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
 path.setIndex(index);path.computeVertexNormals()
 batch('Service lanes',path,standard(0xffffff,{map:gravel}),[[0,0,0]])
 const line=[],posts=[]
 for(const z of [back,front]){
  for(const y of [.36,1.29])line.push([0,y,z,w,.055,.06])
  for(let x=left;x<right;x+=4)posts.push([x,.72,z,.07,1.44,.07])
 }
 for(const x of [left,right]){
  for(const y of [.36,1.29])line.push([x,y,(back+front)/2,.06,.055,d])
  for(let z=back;z<front;z+=4)posts.push([x,.72,z,.07,1.44,.07])
 }
 batch('Fence',cube,standard(0x596760),line.concat(posts))
 const trunks=[],trees=[],plots=[]
 const center=(front+back)/2
 for(let i=0;i<340;i++){
  const a=i/340*Math.PI*2,r=1.5+rnd()*.55
  const x=(w/2+15)*Math.cos(a)*r,z=center+(d/2+20)*Math.sin(a)*r
  const h=3+rnd()**2*9
  trunks.push([x,h*.22,z,.23,h*.44,.23])
  trees.push([x,h*.6,z,1.7+rnd()*1.5,h*.48,1.7+rnd(),rnd()*.22,rnd()*.2,[0x485d32,0x61723d,0x394e2d,0x405e3c][i%4]])
 }
 for(let i=0;i<32;i++){
  const row=Math.floor(i/8),x=(i%8-3.5)*121
  for(const side of [-1,1])plots.push([x,.002,center+side*(d/2+69+row*120),119,.003,118,0,0,[0x8c9552,0xa9a055,0x748849,0x949d5d][Math.floor(rnd()*4)]])
 }
 batch('Crops',cube,standard(0xffffff),plots)
 batch('Shelter belt · trunks',cube,standard(0x685340),trunks)
 batch('Shelter belt · canopy',own(new T.IcosahedronGeometry(1,0)),standard(0xffffff,{flatShading:true}),trees)
}

// Each shot fits the area left by the operating desk. Framing is based on
// projected corners so portrait and landscape share the same world scale.
export function parkShot(layout,viewport,camera){
 const {view,left,right,back,front,fields,units}=layout
 const [x0,y0,x1,y1]=viewport
 const bounds=new T.Box3()
 const include=(x,y,z)=>bounds.expandByPoint(new T.Vector3(x,y,z))
 let yaw=18,elevation=48
 if(view===1){
  yaw=-15;elevation=14
  for(const u of units)if(u.first){
   include(u.x-u.w/2-.2,0,u.z-u.d/2)
   include(u.x+u.w/2+.2,u.y+u.h,u.z+u.d/2)
  }
 }else if(view===2){
  yaw=32;elevation=18
  const {x,z}=fields[0]
  // Look along the rows clear of the service bay and its taller containers.
  include(x-23,0,z+layout.fieldDepth/2-13)
  include(x-11,layout.centerY*2-.85,z+layout.fieldDepth/2-4)
 }else{
  include(left,0,back);include(right,3.2,front)
 }
 const center=bounds.getCenter(new T.Vector3()),deg=Math.PI/180
 const eye=new T.Vector3().setFromSphericalCoords(1,(90-elevation)*deg,yaw*deg)
 const across=new T.Vector3(eye.z,0,-eye.x).normalize()
 const up=new T.Vector3().crossVectors(eye,across)
 const slope=Math.tan(camera.fov*deg/2)*.92
 let reach=1
 for(const x of [bounds.min.x,bounds.max.x])for(const y of [bounds.min.y,bounds.max.y])for(const z of [bounds.min.z,bounds.max.z]){
  const d=new T.Vector3(x,y,z).sub(center)
  reach=Math.max(reach,d.dot(eye)+Math.max(
   Math.abs(d.dot(across))/(camera.aspect*(x1-x0)),Math.abs(d.dot(up))/(y1-y0))/slope)
 }
 return [eye.multiplyScalar(reach).add(center),center,(x0+x1-1)/2,(1-y0-y1)/2]
}

export function makeParkScene(parent,p){
 const root=new T.Group()
 parent.add(root)
 const resources=new Set()
 const own=a=>(resources.add(a),a)
 const cube=own(new T.BoxGeometry()),plane=own(new T.PlaneGeometry())
 const standard=(color,options)=>own(new T.MeshStandardMaterial({color,...options}))
 const m=new T.Matrix4(),scale=new T.Vector3(),pos=new T.Vector3(),rotation=new T.Quaternion(),euler=new T.Euler()
 function batch(name,geometry,material,items){
  if(!items.length)return
  const mesh=own(new T.InstancedMesh(geometry,material,items.length))
  mesh.name=name
  for(const [i,[x,y,z,w=1,h=1,d=1,rx=0,rz=0,tint]] of items.entries()){
   rotation.setFromEuler(euler.set(rx,0,rz))
   mesh.setMatrixAt(i,m.compose(pos.set(x,y,z),rotation,scale.set(w,h,d)))
   if(tint!=null)mesh.setColorAt(i,new T.Color(tint))
  }
  root.add(mesh)
  return mesh
 }
 const metal=standard(0xb4bdbe,{metalness:.45,roughness:.48})
 parkGround(p,batch,cube,standard,own)
 const glass=moduleGlass(own,p.cols)
 const solar=standard(0xffffff,{map:glass,metalness:.35,roughness:.32,side:T.DoubleSide,polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-2})
 const racks=[],rows=[],footings=[],shadows=[],backs=[]
 const alpha=p.tilt*Math.PI/180,deck=p.moduleHeight*Math.cos(alpha)
 const angle=alpha-Math.PI/2,w=p.fieldWidth,cy=p.centerY
 for(const f of p.fields)for(let j=0;j<p.rows;j++){
  const x=f.x,z=f.z+(j-(p.rows-1)*.5)*p.pitch
  rows.push([x,cy,z,w,p.moduleHeight,1,angle])
  backs.push([x,cy-.025,z-.012,w,p.moduleHeight,.042,angle])
  shadows.push([x-.32,.017,z-.42,w+1.6,deck+.91,1,-Math.PI/2])
  for(let k=0;k<12;k++)footings.push([x+w*((k+.5)/12-.5),cy/2,z,.088,cy,.084])
  if(f===p.fields[0]){
   for(const side of [-1,1])racks.push([x,cy-.089-side*p.moduleHeight*Math.sin(alpha)*.33,z+side*deck*.33,w,.083,.061,angle])
   for(let i=0;i<12;i++){
    const station=x+w*((i+.5)/12-.5)
    racks.push([station,cy-.133,z,.083,p.moduleHeight*.86,.062,angle])
    racks.push([station,cy*.54,z-.24,.068,cy*.83,.067,-.54])
   }
  }
 }
 batch('PV · 60 modules per row',plane,solar,rows)
 batch('PV · frames',cube,metal,backs)
 batch('PV · driven posts',cube,metal,footings)
 batch('PV · ground shade',plane,softShade(own,.025,.42),shadows)
 const close=batch('PV · braces',cube,metal,racks)
 const contacts=[]
 function shadow(x,z,width,depth,y){
  const edge=width<.2?.045:y>.15?.14:.44
  contacts.push([x,y,z,width+edge,depth+edge,1,-Math.PI/2])
  if(edge>.4)contacts.push([x-.18,y-.004,z-.23,width+.87,depth+.91,1,-Math.PI/2])
 }
 const equipment=parkEquipment(p,batch,cube,metal,own,tile,shadow)
 batch('Equipment · contact shade',plane,softShade(own,.155,.48),contacts)
 const field=new T.Vector3(p.fields[0].x,cy,p.fields[0].z)
 return {
  update(eye){close.visible=eye.distanceToSquared(field)<85**2;equipment(eye)},
  dispose(){root.removeFromParent();for(const a of resources)a.dispose();resources.clear()}
 }
}
