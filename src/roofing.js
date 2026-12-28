import * as T from 'three'
import {hookLayer,panProfile as profile} from './roof-hooks.js'
import weather from '../public/bau-weathering.jpg'

// The pitched game surface is defined at y=0. Keep the highest crest below
// the return of the hook at 64 mm. Rows overlap at the head of the next tile.
// Geometry is shared for both slopes and all pitch angles, UVs in metres.
const {PI,sin,cos}=Math
function profiledPan(){
 const pos=[],uv=[],colors=[],index=[]
 // A dim contact strip underneath each upper course. The end face is bevelled
 // and has a sharp normal break so the lip reads even in shadow.
 function strip(z0,y0,l0,z1,y1,l1){
  for(const [j,[x,h]] of profile.entries()){
   for(const [z,y,l] of [[z0,y0,l0],[z1,y1,l1]]){
    const c=l*(j===0?.56:j===profile.length-1?.78:1)
    pos.push(x,h+y,z);uv.push(x,-z+y);colors.push(c,c,c)
   }
   const i=pos.length/3-2
   if(j)index.push(i-2,i-1,i,i,i-1,i+1)
  }
 }
 strip(0,0,.74,.418,0,1.08)
 strip(.418,0,.84,.42,-.022,.37)
 const g=new T.BufferGeometry()
 for(const [attr,a,n] of [['position',pos,3],['uv',uv,2],['color',colors,3]])
  g.setAttribute(attr,new T.Float32BufferAttribute(a,n))
 g.setIndex(index);g.computeVertexNormals()
 return g
}
const pan=profiledPan()
export function makeTiles(load){
 const map=load(weather,[.88,.89])
 const tile=new T.MeshStandardMaterial({color:new T.Color(.85,.65,.56),map,
  roughness:.79,bumpMap:map,bumpScale:.005,vertexColors:true})
 tile.onBeforeCompile=shader=>{
  // Contact follows the actual overlap of the courses. Shade the channels
  // more than the rounded crests, without tessellating every pan again.
  shader.vertexShader='attribute vec2 clayProfile;\nvarying vec2 tileProfile;\n'+shader.vertexShader.replace('#include <uv_vertex>',`
   #include <uv_vertex>
   tileProfile=position.yz;
   #ifdef USE_INSTANCING
    vec2 corner=instanceMatrix[3].xz;
    vMapUv+=vec2(.93,-.95)*corner+.22*sin(corner.yx*42.);
    vBumpMapUv=vMapUv;
    tileProfile.y-=.087;
   #else
    tileProfile=clayProfile;
   #endif
  `)
  shader.fragmentShader='varying vec2 tileProfile;\n'+shader.fragmentShader.replace('#include <roughnessmap_fragment>',`
   #include <roughnessmap_fragment>
   float crown=smoothstep(.002,.032,tileProfile.x);
   float contactShade=1.-.68*exp(-max(.0,tileProfile.y)*34.);
   // Rain concentrates mineral deposits below each overlap and in the
   // troughs. Sample the same clay scan for irregular, metre-scale wear.
   float patina=texture2D(map,vMapUv*vec2(.31,.21)).r;
   float moss=(1.-crown)*smoothstep(.20,.39,patina);
   vec3 fired=mix(vec3(.73,.78,.74),vec3(1.12,1.08,1.05),crown);
   diffuseColor.rgb*=contactShade*fired*mix(vec3(1.),vec3(.68,.87,.7),moss);
   roughnessFactor*=1.08-.31*crown;
  `)
 }
 tile.customProgramCacheKey=()=> 'rolled-clay-4'
 return tile
}
export function tileLayer(roof,width,length,tile,random){
 const cols=Math.round(width/.3),rows=Math.round(length/.331)
 const across=width/cols,delta=length/rows
 const batch=new T.InstancedMesh(pan,tile,cols*rows),tr=new T.Object3D(),color=new T.Color()
 if(roof.rotation.y===0){
  batch.name=hookLayer
  batch.userData.courses={cols,rows,across,delta}
 }
 batch.castShadow=batch.receiveShadow=true
 tr.scale.x=across/.30
 tr.scale.z=delta/.331
 for(let row=0;row<rows;row++)for(let col=0;col<cols;col++){
  const i=row*cols+col,f=row/rows,x=across*(col-(cols-1)/2)
  tr.position.set(x,.004+random()*.0018,(row+1)*delta-.387*tr.scale.z+.002*random())
  tr.rotation.set(-.053,0,.003*random())
  tr.updateMatrix()
  batch.setMatrixAt(i,tr.matrix)
  // Subtle variations by kiln batch and exposure. No hard checkerboard pattern.
  const tone=.906+.223*random()-.083*cos(x*2.7+f*.42)**4-.032*sin(f*PI)
  color.setRGB(tone,tone*(.943+.11*random()),tone*(.915+.16*random()))
  batch.setColorAt(i,color)
 }
 roof.add(batch)
}
// The pieces overlap by one raised socket. A rounded lower skirt covers the
// ventilation strip below the ridge, rather than a solid cylindrical pole.
export const ridgeCap=(()=>{
 const pos=[],uv=[],index=[],steps=18
 for(const [k,[x,r]] of [[-.515,.152],[-.43,.152],[-.39,.14],[.5,.133]].entries()){
  for(let i=0;i<=steps;i++){
   const a=PI*(i/steps*1.14-.07)
   pos.push(x,cos(a-PI/2)*r,sin(a-PI/2)*r);uv.push(x+.52,i/steps)
   if(i&&k){
    const j=pos.length/3-1,q=j-steps-1
    index.push(q-1,j-1,q,q,j-1,j)
   }
  }
 }
 const g=new T.BufferGeometry()
 g.setAttribute('position',new T.Float32BufferAttribute(pos,3))
 g.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
 g.setIndex(index);g.computeVertexNormals()
 return g
})()
// A thin folded apron on the downslope face of each roof penetration.
export const leadApron=(()=>{
 const g=new T.PlaneGeometry(1,1,80,2).rotateX(-PI/2)
 const p=g.attributes.position
 for(let i=0;i<p.count;i++){
  const f=p.getZ(i)+.5
  p.setY(i,.007*sin(40*PI*p.getX(i))*f-.027*f)
 }
 g.computeVertexNormals()
 return g
})()
