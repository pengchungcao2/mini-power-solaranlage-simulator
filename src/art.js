import * as T from 'three'
import {grade} from './scene-grade.js'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
import {RGBELoader} from 'three/addons/loaders/RGBELoader.js'
import {shellMetrics,openings,boundary} from './surfaces.js'
import {houseType} from './house-types.js'
import {exteriorFinish,paintSwatches,paintedWall,paintedRoof,boardCladding} from './house-exterior.js'
import {neighbourMetrics,buildNeighbour} from './neighbour.js'
import {asphalt,driveway,driveHalfWidth,duplexWalk} from './street.js'
import {roomReflection} from './glazing.js'
import {arboretum,plant,hedgeSpray,rollingFields,foliageLight} from './botany.js'
import sky from '../public/sky.hdr'
import grass from '../public/grass.jpg'
import stucco from '../public/stucco.jpg'
import timber from '../public/wood.jpg'
import stone from '../public/grit.jpg'
// Unmodified 1K diffuse maps. Poly Haven, CC0, https://polyhaven.com/license
// https://polyhaven.com/a/beige_wall_002  https://polyhaven.com/a/concrete_floor_01
// https://polyhaven.com/a/leafy_grass
import wallPaper from '../public/art-beige_wall_002.jpg'
import aggregate from '../public/art-concrete_floor_01.jpg'
import meadow from '../public/art-leafy_grass.jpg'
import {makeTiles,tileLayer,ridgeCap,leadApron} from './roofing.js'
import clinker from '../public/bau-brick.jpg'
import exposed from '../public/bau-granular.jpg'
export const {PI,sin,cos,min,max,abs}=Math, rad=a=>a*PI/180, V=(x=0,y=0,z=0)=>new T.Vector3(x,y,z),Y=V(0,1,0)
const cube=new T.BoxGeometry(),cyl=new T.CylinderGeometry(.5,.5,1,16),sphere=new T.SphereGeometry(.5,14,9),round=new RoundedBoxGeometry(1,1,1,2,.09)
const mats=new Map()
export const mat=(color,options={})=>new T.MeshStandardMaterial({color,...options})
export const paint=m=>{if(typeof m!=='number')return m;if(!mats.has(m))mats.set(m,mat(m,{roughness:.72}));return mats.get(m)}
export function group(par,x=0,y=0,z=0){let obj=new T.Group();obj.position.set(x,y,z);par?.add(obj);return obj}
function obj(parent,geo,x,y,z,w,h,d,m){
 const o=new T.Mesh(geo,paint(m));o.scale.set(w,h,d);o.position.set(x,y,z);o.castShadow=o.receiveShadow=true;parent.add(o);return o
}
export const box=(p,...a)=>obj(p,cube,...a),soft=(p,...a)=>obj(p,round,...a),ball=(p,...a)=>obj(p,sphere,...a)
export const post=(p,x,y,z,r,h,m)=>obj(p,cyl,x,y,z,r*2,h,r*2,m)
export function rod(p,a,b,r,m,geometry=cyl){
 const v=b.clone().sub(a),o=obj(p,geometry,...a.clone().lerp(b,.5).toArray(),r*2,v.length(),r*2,m)
 o.quaternion.setFromUnitVectors(Y,v.normalize());return o
}
export function line(p,pts,r,m,segments=20){const shape=new T.TubeGeometry(new T.CatmullRomCurve3(pts),segments,r,7,false);shape.userData.transient=true;return obj(p,shape,0,0,0,1,1,1,m)}
export function clean(g){g.traverse(m=>{if(m.isInstancedMesh)m.dispose();if(m.geometry?.userData.transient&&!m.isInstancedMesh)m.geometry.dispose()});g.clear()}
export function pack(g,shadows=true,onBatch){
 g.updateWorldMatrix(true,true);const inv=g.matrixWorld.clone().invert(),map=new Map()
 g.traverse(o=>{if(!o.isMesh||o.isInstancedMesh)return;let key=o.geometry.uuid+o.material.uuid;
 if(!map.has(key))map.set(key,[]);map.get(key).push(o)})
 for(const items of map.values()){if(items.length<2)continue
  const a=items[0],mesh=new T.InstancedMesh(a.geometry,a.material,items.length)
  mesh.castShadow=shadows&&!a.material.userData.noShadow;mesh.receiveShadow=true
  items.forEach((v,i)=>{mesh.setMatrixAt(i,inv.clone().multiply(v.matrixWorld));v.removeFromParent()})
  onBatch?.(mesh,items)
  g.add(mesh)
 }
}
let seed=423
const random=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296}
// Procedural contact masks and interior finishes use a separate random stream.
function canvasMap(size,draw,height=size){
 const canvas=document.createElement('canvas')
 canvas.width=size;canvas.height=height
 const ctx=canvas.getContext('2d')
 let state=17343
 const rand=()=>{state=(state*1664525+1013904223)>>>0;return state/4294967296}
 draw(ctx,rand)
 const map=new T.CanvasTexture(canvas);map.colorSpace=T.SRGBColorSpace
 return map
}
const crown=hedgeSpray
const branch=new T.CylinderGeometry(.25,.5,1,6,1,true)
let finishes,neighborWalls,greens,ridgePaint,zinc,plate,roofCover,brickwork,contact,edgeShade,windowGlass,shutters,soil,paving,frontOak,villageTiles,chips,porchGlow,roadBed
function plantMaterials(){greens=arboretum(tex)}
// Soft contact at the base of walls, shrubs and sills. These use shared,
// depth-tested decals rather than an extra full-frame render pass.
const shadePlane=new T.PlaneGeometry(1,1)
function occlusion(round) {
 const map=canvasMap(128,ctx=>{
  const image=ctx.createImageData(128,128)
  for(let i=0;i<128*128;i++){
   const x=abs((i%128-63.5)/64), y=abs(((i>>7)-63.5)/64)
   const d=round?Math.sqrt(x*x+y*y):Math.pow(x**10+y**10,.1)
   const a=max(0,min(1,(1-d)/(round?.97:.32)))
   image.data.set([25,22,18,158*a*a*(3-2*a)],i*4)
  }
  ctx.putImageData(image,0,0)
 })
 const m=new T.MeshBasicMaterial({map,transparent:true,depthWrite:false,toneMapped:false})
 m.userData.noShadow=true
 return m
}
export function shade(p,x,y,z,w,h,wall=false,square=false){
 const plane=obj(p,shadePlane,x,y,z,w,h,1,square?edgeShade:contact)
 if(!wall)plane.rotation.x=-PI/2
 plane.castShadow=plane.receiveShadow=false
 return plane
}
// Give adjacent paving slabs different parts of a continuous 2.1 m scan.
// Position comes from the instance in world space even when a group was packed.
function pavingStone(color,map){
 const m=mat(color,{roughness:.89,map,bumpMap:map,bumpScale:.0015})
 m.onBeforeCompile=shader=>{
  shader.vertexShader=shader.vertexShader.replace('#include <uv_vertex>',`
   #include <uv_vertex>
   vec4 pavingPoint=vec4(position,1.);
   #ifdef USE_INSTANCING
   pavingPoint=instanceMatrix*pavingPoint;
   #endif
   vec3 slab=(modelMatrix*pavingPoint).xyz;
   vMapUv=(slab.xz + slab.y*vec2(.73,.85))/2.1;
   vBumpMapUv=vMapUv;
  `)
 }
 return m
}
// The two halves of one small atlas show the room and a closer fabric layer.
// They move independently behind the glass. The street is reflected live.
function reveal(pane){
 pane.onBeforeCompile=shader=>{
  shader.vertexShader='varying vec4 roomLayers; varying float roomTone;\n'+shader.vertexShader.replace('#include <project_vertex>',`
    #include <project_vertex>
    mat3 casement=mat3(modelViewMatrix);
    #ifdef USE_INSTANCING
     casement*=mat3(instanceMatrix);
    #endif
    vec3 paneView=normalize(-mvPosition.xyz);
    float faceCos=abs(dot(normalize(casement[2]),paneView));
    vec2 sideView=vec2(dot(normalize(casement[0]),paneView),dot(normalize(casement[1]),paneView));
    vec2 ray=sideView/max(.42,faceCos)/max(vec2(.84),vec2(length(casement[0]),length(casement[1])));
    // Choose the hanging and the tint from the window centre in world
    // space. Neither changes when the camera or the lighting moves.
    vec4 origin=vec4(0.,0.,0.,1.);
    #ifdef USE_INSTANCING
     origin=instanceMatrix*origin;
    #endif
    vec3 address=(modelMatrix*origin).xyz;
    roomTone=fract(dot(address,vec3(.3189,.7791,.4239)));
    vec2 aperture=vec2(roomTone<.48?1.-uv.x:uv.x,uv.y);
    ray.x*=roomTone<.48?-1.:1.;
    vec2 room=.60*aperture+.2-clamp(ray*.37,vec2(-.194),vec2(.194));
    vec2 linen=.81*aperture+.095-clamp(ray*.092,vec2(-.083),vec2(.083));
    linen.x+=.112*(roomTone-.5)*sin(3.14159*linen.x);
    roomLayers=vec4(.5*room.x,room.y,.5+.5*linen.x,linen.y);
  `)
  shader.fragmentShader='varying vec4 roomLayers; varying float roomTone;\n'+shader.fragmentShader.replace('#include <map_fragment>',`
    vec3 wall=texture2D(map,roomLayers.xy).rgb;
    vec4 linen=texture2D(map,roomLayers.zw);
    vec3 fabric=mix(vec3(.71,.91,1.),vec3(1.13,.97,.72),roomTone);
    vec3 interior=mix(wall*.78,linen.rgb*fabric,linen.a);
    vec2 inset=min(vMapUv,1.-vMapUv);
    float trim=.29+.71*smoothstep(.0,.083,min(inset.x,inset.y));
    float head=1.-.52*smoothstep(.67,.96,vMapUv.y);
    diffuseColor.rgb*=interior*trim*head*(.65+.36*roomTone);
    totalEmissiveRadiance*=interior*trim*(.69+.66*roomTone);
  `)
  roomReflection(shader)
 }
 pane.customProgramCacheKey=()=> 'room-inset-linen-3'
}
function glazing(index){
 return canvasMap(512,(c,r)=>{
  const rect=(color,...rect)=>{c.fillStyle=color;c.fillRect(...rect)}
  const wall=c.createLinearGradient(0,0,49,256)
  wall.addColorStop(0,'#24272c');wall.addColorStop(.34,'#686459')
  wall.addColorStop(.76,'#424647');wall.addColorStop(1,'#24272b')
  rect(wall,0,0,256,256)
  // Deep doorway and a return wall behind the furnishings.
  const door=index%2?40:176
  rect('#484844',door,53,60,130);rect('#2a2c2d',door+4,57,52,126)
  rect('#83806e',door+3,54,1.5,124);rect('#444743',door+17,62,38,120)
  rect('#2f3131',door+24,73,25,48);rect('#686759',door+26,75,21,44)
  rect('#343733',door+26,97,21,22)
  // Soft falloff from a shaded reading lamp. The colour of the light itself
  // comes from the same clock as the outdoor exposure.
  const lamp=[76,102,142,163,125][index],desk=166+index*4
  const glow=c.createRadialGradient(lamp,desk-44,3,lamp,desk-44,69)
  glow.addColorStop(0,'rgba(239,217,178,'+([.1,.64,.19,.53,.42][index])+')')
  glow.addColorStop(1,'rgba(193,175,149,0)')
  rect(glow,0,0,256,256)
  const frame=lamp>140?81:155
  if(index===3||index===0){
   rect('#343737',frame-19,78,43,56)
   rect('#a3a097',frame-17,80,39,52)
   rect('#676863',frame-13,84,31,44)
   rect('#505754',frame-13,107,31,21)
   rect('#3d4948',frame-13,117,31,11)
  }
  if(index===3){
   rect('#25282a',lamp-1.6,desk-42,3.2,42)
   rect('#303335',lamp-11,desk-3,22,3)
   c.beginPath();c.moveTo(lamp-11,desk-57);c.lineTo(lamp+11,desk-57)
   c.lineTo(lamp+16,desk-35);c.lineTo(lamp-16,desk-35)
   c.closePath();c.fillStyle='#cec0a3';c.fill()
  }else if(index===1||index===4){
   rect('#383430',lamp-1,0,2,100)
   c.beginPath();c.ellipse(lamp,99,15,index===1?10:17,0,0,2*PI)
   c.fillStyle='#dfcfaf';c.fill()
  }else{
   rect('#373532',lamp-9,desk-19,18,19)
   for(let j=0;j<14;j++){
    c.beginPath();c.ellipse(lamp+15*sin(j*2.35),desk-25-3*j,6,18,1.31*sin(j*2.35),0,2*PI)
    c.fillStyle=j%2?'#37403b':'#283830';c.fill()
   }
  }
  rect('#2f3131',0,desk,256,256-desk);rect('#4a4137',0,desk,256,3)
  for(let i=0;i<8;i++){
   const h=14+r()*15
   rect(['#353c3b','#51514a','#464340'][i%3],frame-12+i*4,desk-h,3.5,h)
  }
  // Alternating pleats and a soft inner fold on each curtain.
  const openings=[[76,53],[51,82],[97,94],[61,54],[114,97]][index]
  for(let x=0;x<256;x++){
   const edge=min(x,255-x),gap=openings[Number(x>=128)]-edge
   if(gap<0)continue
   const fold=.88*sin(edge*.37+1.25*cos(edge*.096)+index*.53)+.65*cos(edge*.169+index)
   const light=Math.round(134+38*fold+6*r()-21*max(0,1-gap/7))
   const color='rgba('+light+','+(light-3)+','+(light-9)+','+(.83*min(1,gap/3))+')'
   rect(color,256+x,0,1,256)
  }
  c.globalCompositeOperation='source-atop'
  const penumbra=c.createLinearGradient(0,0,0,256)
  penumbra.addColorStop(0,'rgba(12,21,29,.7)');penumbra.addColorStop(.35,'rgba(15,27,34,.10)')
  penumbra.addColorStop(.74,'rgba(14,22,28,.06)');penumbra.addColorStop(1,'rgba(19,22,26,.64)')
  rect(penumbra,0,0,512,256)
 },256)
}
function numberPlate(){
 const map=canvasMap(128,ctx=>{
  ctx.fillStyle='#153554';ctx.fillRect(0,0,128,128)
  ctx.strokeStyle='#e6e9ea';ctx.lineWidth=3;ctx.strokeRect(7,7,114,114)
  ctx.fillStyle='#f9ffff';ctx.font='bold 83px Arial';ctx.textAlign='center';ctx.fillText('17',62,94)
 })
 return mat(0xe9f0ee,{map,roughness:.36})
}
function masonry(){
 const map=tex(clinker,[.63,1.42])
 return mat(0xece7df,{map,bumpMap:map,bumpScale:.006,roughness:.92})
}
// Keep the grain along the length of a rail or post. Use a different part
// of the same scan for adjacent boards, including after instance packing.
function sawnTimber(m){
 m.onBeforeCompile=shader=>{
  shader.vertexShader=shader.vertexShader.replace('#include <uv_vertex>',`
   #include <uv_vertex>
   mat4 board=modelMatrix;
   #ifdef USE_INSTANCING
    board*=instanceMatrix;
   #endif
   vec2 dims=vec2(length(board[0].xyz),length(board[1].xyz));
   vec2 cut=uv*dims;
   if(dims.x>dims.y)cut=cut.yx;
   vMapUv=cut*vec2(.72,.364)+board[3].xz*vec2(.49,.27)+board[3].y*vec2(.72,.61);
   #ifdef USE_BUMPMAP
    vBumpMapUv=vMapUv;
   #endif
  `)
 }
 m.customProgramCacheKey=()=> 'sawn-timber'
 return m
}
// The eaves follow the gable on the end walls. Calculate their distance
// per fragment so adding a window cannot change the shadow across the wall.
function sheltered(m){
 const surface=m.onBeforeCompile.bind(m),key=m.customProgramCacheKey()
 m.onBeforeCompile=shader=>{
  surface(shader)
  const face='varying vec4 houseFace; varying float halfSpan;\n'
  shader.vertexShader='attribute vec3 cornice; '+face+shader.vertexShader.replace(
   '#include <project_vertex>','#include <project_vertex>\nhouseFace=vec4(position.xy,cornice.xy);halfSpan=cornice.z;')
  shader.fragmentShader=face+shader.fragmentShader.replace('#include <color_fragment>',`
   #include <color_fragment>
   float underRoof=max(.0,houseFace.z-houseFace.y-abs(houseFace.x)*houseFace.w);
   float groundClearance=max(.0,houseFace.y-.325);
   float corner=max(.0,halfSpan-abs(houseFace.x));
   // Rain wash below the eaves and mineral splash at the plinth. The
   // texture is a second, vertically stretched sample of the same scan.
   float wash=texture2D(map,houseFace.xy*vec2(.86,.062)).r;
   float splash=exp(-groundClearance*(2.9+wash*6.2));
   float deepShade=1.-.41*exp(-underRoof*5.8)-.18*exp(-underRoof*1.35);
   deepShade*=1.-.19*exp(-corner*4.6)-.16*exp(-abs(corner-.147)*17.);
   float wallWash=1.+.21*(wash-.2)*(.48+splash+exp(-underRoof*2.7));
   diffuseColor.rgb*=wallWash*deepShade*mix(vec3(1.),vec3(.64,.62,.49),splash);
  `)
 }
 m.customProgramCacheKey=()=> 'house-shade-'+key
 return m
}
function villageRoofMap(){
 return canvasMap(768,(ctx,r)=>{
  const dw=768/36,dh=768/14
  for(let row=0;row<14;row++)for(let col=0;col<36;col++){
   const x=col*dw,y=row*dh,v=221+30*r()
   const grad=ctx.createLinearGradient(0,y,0,y+dh)
   grad.addColorStop(0,'#705a4c');grad.addColorStop(.045,'#b4b1a9')
   grad.addColorStop(.21,'#eee8df');grad.addColorStop(.81,'white')
   grad.addColorStop(.95,'#f8f6f2');grad.addColorStop(1,'#674f45')
   ctx.fillStyle=grad;ctx.fillRect(x,y,dw+1,dh+1)
   ctx.fillStyle='rgba(12,10,9,'+(1-v/255)+')';ctx.fillRect(x,y,dw+1,dh+1)
   ctx.fillStyle='rgba(35,21,18,.26)';ctx.fillRect(x,y,1,dh)
  }
  for(let j=0;j<32768;j++){
   ctx.fillStyle=j%2?'rgba(26,22,18,.09)':'rgba(251,241,226,.11)'
   ctx.fillRect(r()*768,r()*768,r()*4,r()*4)
  }
 })
}
function facadeMaterials(){
 contact=occlusion(true);edgeShade=occlusion(false)
 const spill=canvasMap(128,ctx=>{
  const g=ctx.createRadialGradient(64,64,3,64,64,64)
  g.addColorStop(0,'rgba(255,199,111,.81)')
  g.addColorStop(.24,'rgba(255,173,77,.53)')
  g.addColorStop(.67,'rgba(214,116,43,.2)')
  g.addColorStop(1,'rgba(201,96,23,0)')
  ctx.fillStyle=g;ctx.fillRect(0,0,128,128)
 })
 porchGlow=new T.MeshBasicMaterial({map:spill,transparent:true,opacity:0,depthWrite:false,blending:T.AdditiveBlending})
 porchGlow.userData.noShadow=true
 roofGlass.map=canvasMap(192,ctx=>{
  const wash=ctx.createLinearGradient(0,0,63,192)
  wash.addColorStop(0,'#4e585b');wash.addColorStop(.15,'#99a9b5')
  wash.addColorStop(.76,'#edf4ff');wash.addColorStop(1,'#b5bab7')
  ctx.fillStyle=wash;ctx.fillRect(0,0,192,192)
  for(let i=0;i<5;i++){
   ctx.fillStyle='rgba(200,218,230,.38)'
   ctx.fillRect(0,1+i*3,192,2)
  }
 })
 plate=numberPlate()
 windowGlass=Array.from({length:5},()=>glass.clone())
 for(const [index,pane] of windowGlass.entries()){
  pane.map=glazing(index);pane.color.setHex(0xb7cfe0);pane.metalness=.055
  pane.roughness=.092;pane.envMapIntensity=1.45
  reveal(pane)
 }
 brickwork=masonry()
 const backdrop=villageRoofMap()
 villageTiles=[0xa65a40,0x484b4b,0x735342].map(color=>mat(color,{map:backdrop,bumpMap:backdrop,bumpScale:.007,roughness:.85}))
 const stuccoScan=tex(wallPaper,[2,2]),brickScan=tex(clinker,[5.8,4.14])
 neighborWalls=[mat(new T.Color(3.12,3.8,5.04),{map:stuccoScan,roughness:.97}),
  mat(0xe4ded3,{map:brickScan,bumpMap:brickScan,bumpScale:.01,roughness:.91}),
  mat(new T.Color(2.84,3.08,3.69),{map:stuccoScan,roughness:.93})]
 for(const wall of neighborWalls)wall.vertexColors=true
 tile=makeTiles(tex)
 ridgePaint=mat(new T.Color(.75,.49,.42),{map:tile.map,bumpMap:tile.map,bumpScale:.0018,roughness:.82,side:T.DoubleSide})
 zinc=mat(0x909795,{metalness:.52,roughness:.5,bumpMap:tex(stucco,[2,2],true),bumpScale:.0004})
 const mineral=tex(exposed,[8,6])
 roofCover=mat(new T.Color(.65,.82,1.1),{map:mineral,bumpMap:mineral,bumpScale:.0025,roughness:.96})
}
export const iron=mat(0x63707b,{metalness:.65,roughness:.38}), alu=mat(0xc8d1d9,{metalness:.78,roughness:.31}), rubber=mat(0x191f28,{roughness:.66}),dark=mat(0x263442,{metalness:.4,roughness:.38}),amber=mat(0xf5a01b,{roughness:.37,metalness:.09}),glass=mat(0x43637c,{metalness:.42,roughness:.13,envMapIntensity:1.75})
export let plaster,wood,lawn,gravel,tile
let roofs,frames
export function weatherSurfaces(){
 const all=[lawn,paving,chips,gravel,soil,wood,roofCover,tile,villageTiles,ridgePaint,roadBed]
 if(roofs)for(const palette of Object.values(roofs))all.push(...palette.values())
 for(const palette of [finishes,lowFinishes])if(palette)
  for(const swap of Object.values(palette))all.push(swap.get(tile),swap.get(ridgePaint))
 return all.flat().filter(m=>m?.isMeshStandardMaterial)
}
const tex=(url,rep,normal=false)=>{const a=new T.TextureLoader().load(url);if(!normal)a.colorSpace=T.SRGBColorSpace;a.wrapS=a.wrapT=T.RepeatWrapping;a.repeat.set(...rep);a.anisotropy=4;return a}
export async function atmosphere(scene){
 plantMaterials();facadeMaterials()
 const n=tex(stucco,[7,4],true)
 plaster=sheltered(mat(new T.Color(2.88,3.49,4.57),{map:tex(wallPaper,[3.96,2.22]),normalMap:n,normalScale:new T.Vector2(.38,.38),roughness:.94,vertexColors:true}))
 wood=sawnTimber(mat(new T.Color(1.22,1.86,2.26),{map:tex(timber,[1,.72]),roughness:.75}))
 frontOak=sawnTimber(mat(new T.Color(1.87,2.83,3.63),{map:wood.map,bumpMap:wood.map,bumpScale:.0012,roughness:.52}))
 shutters=mat(0x40594e,{roughness:.61,bumpMap:wood.map,bumpScale:.001})
 lawn=mat(0x9aba85,{map:tex(meadow,[51,51]),aoMap:tex(grass,[11,11]),aoMapIntensity:.084*grade.ao,roughness:.98})
 soil=mat(0xbca590,{map:tex(stone,[4,1]),roughness:1})
 const mix=tex(exposed,[1,1])
 roadBed=asphalt(mix)
 gravel=pavingStone(new T.Color(1.01,1.14,1.34),mix)
 paving=pavingStone(new T.Color(1.31,1.44,1.67),mix)
 chips=pavingStone(new T.Color(1.17,1.28,1.3),tex(aggregate,[1,1]))
 // Create the palettes before weather wraps any material. A later change of
 // house type must never copy the rain shader onto an already coated roof.
 finishes=residentialFinishes();lowFinishes=residentialFinishes(true)
 frames={white:mat(paintSwatches.frame.white,{roughness:.43}),
  anthracite:mat(paintSwatches.frame.anthracite,{roughness:.45,metalness:.22}),oak:frontOak}
 roofs={}
 for(const roof of Object.keys(paintSwatches.roof))roofs[roof]=new Map([
  [tile,paintedRoof(tile,{roof})],[ridgePaint,paintedRoof(ridgePaint,{roof})],
  [roofCover,paintedRoof(roofCover,{roof},true)]
 ])
 const env=await new RGBELoader().loadAsync(sky);env.mapping=T.EquirectangularReflectionMapping
 scene.environment=env;scene.environmentRotation.y=2.28;scene.background=null
 scene.fog=new T.FogExp2(0xb7d2ea,.012*grade.fog)
 const sun=new T.DirectionalLight();sun.position.set(7.6,17,13);sun.target.position.set(0,2,0);sun.castShadow=true;sun.shadow.mapSize.set(2048,2048)
 Object.assign(sun.shadow.camera,{left:-12,right:12,bottom:-12,top:12,near:1,far:48});sun.shadow.normalBias=.006;sun.shadow.bias=-.00010;sun.shadow.radius=1.5
 scene.add(sun,sun.target,new T.HemisphereLight())
 return sun
}
function tree(p,x,z,h,pine=false,variation=Math.floor(random()*6)){
 const t=group(p,x,0,z)
 const offRoad=(x||z)&&abs(z)<14
 shade(p,x,-.004,z,h*(offRoad?.81:.93),h*(offRoad?.72:.79))
 if(offRoad)treeBase(p,x,z,h)
 shade(p,x,offRoad?.017:-.003,z,h*.21,h*.205)
 t.rotation.y=x||z?random()*PI*2:0
 t.scale.setScalar(h/(pine?9:8))
 const resize=plant(t,!!pine,variation,Math.hypot(x,z)>14)
 if(!x&&!z)p.userData.resizeCrown=resize
 return t
}
// Render a thin outer wall plus four recessed reveals for each opening.
// The outside of the wall stays exactly at the equipment placement datum.
function facade(p,width,eave,peak,openings){
 const outer=new T.Shape()
 outer.moveTo(-width/2,0);outer.lineTo(width/2,0);outer.lineTo(width/2,eave)
 if(peak>eave)outer.lineTo(0,peak)
 outer.lineTo(-width/2,eave);outer.closePath()
 for(const {x,y,w,h} of openings){
  const cut=new T.Path()
  cut.moveTo(x-w/2,y-h/2);cut.lineTo(x-w/2,y+h/2)
  cut.lineTo(x+w/2,y+h/2);cut.lineTo(x+w/2,y-h/2);cut.closePath()
  outer.holes.push(cut)
 }
 const shape=new T.ShapeGeometry(outer)
 const pos=Array.from(shape.attributes.position.array),idx=Array.from(shape.index.array),rgb=[],uv=[]
 for(let i=0;i<pos.length;i+=3){
  const x=pos[i],y=pos[i+1]
  rgb.push(1,1,1);uv.push(x/9.9,y/5.56)
 }
 function reveal(x1,y1,x2,y2,light){
  const i=pos.length/3,depth=.194
  pos.push(x1,y1,0,x1,y1,-depth,x2,y2,-depth,x2,y2,0)
  // Fold the surface around the opening. The mortar beds continue from
  // the street face into the jamb, rather than restarting at every window.
  const dx=Math.sign(y2-y1)*depth,dy=-Math.sign(x2-x1)*depth
  uv.push(x1/9.9,y1/5.56,(x1+dx)/9.9,(y1+dy)/5.56,(x2+dx)/9.9,(y2+dy)/5.56,x2/9.9,y2/5.56)
  for(const a of [1,.39,.39,1])rgb.push(light*a,light*a,light*a)
  idx.push(i,i+1,i+2,i,i+2,i+3)
 }
 for(const {x,y,w,h} of openings){
  const l=x-w/2,r=x+w/2,t=y+h/2,b=y-h/2
  reveal(l,b,l,t,.88);reveal(r,t,r,b,.88)
  reveal(l,t,r,t,.74);reveal(r,b,l,b,.99)
 }
 const geometry=new T.BufferGeometry()
 const heights=new T.Float32BufferAttribute(new Float32Array(pos.length),3)
 for(let i=0;i<heights.count;i++)heights.setXYZ(i,peak,(peak-eave)*2/width,width/2)
 geometry.setAttribute('cornice',heights)
 for(const [attr,a,n] of [['position',pos,3],['uv',uv,2],['color',rgb,3]])
  geometry.setAttribute(attr,new T.Float32BufferAttribute(a,n))
 geometry.setIndex(idx);geometry.computeVertexNormals();geometry.userData.transient=true
 obj(p,geometry,0,0,0,1,1,1,plaster)
}
const framePVC=mat(0xe4e1d8,{roughness:.36}),anthracite=mat(0x394147,{roughness:.49,metalness:.22})
// Batch the sashes separately from similarly painted gutters, safety rails
// and flat-roof flashings. Only the sashes should follow the frame picker.
const lightSash=framePVC.clone(),darkSash=anthracite.clone()
const lightFascia=framePVC.clone(),darkFascia=anthracite.clone()
const slat=mat(0xacaca6,{roughness:.63,metalness:.11})
function windowUnit(p,{x,y,w,h,pane=0,modern=false,blinds=0,shutter=false,transom=false,patio=false}){
 const frame=modern?darkSash:lightSash,t=group(p,x,y,-.154)
 box(t,0,0,-.038,w+.023,h+.024,.081,frame)
 box(t,0,0,.006,w-.079,h-.077,.017,rubber)
 // Long custom side walls may have more bays than there are room maps.
 const room=(pane%windowGlass.length+windowGlass.length)%windowGlass.length
 box(t,0,0,.016,w-.126,h-.128,.017,windowGlass[room])
 // Butt the horizontal rails between the stiles. The oak shader cuts
 // grain per board, so superimposed ends flicker even with one material.
 const stile=.064,bead=.013,seal=.009,line=.004,groove=.035
 const clear=w-2*stile,inner=h-2*stile,rebate=stile+bead
 for(const a of [-1,1]){
  box(t,a*(w-stile)/2,0,.031,stile,h,.057,frame)
  box(t,0,a*(h-stile)/2,.031,clear,stile,.057,frame)
  box(t,a*(clear-bead)/2,0,.034,bead,inner,.019,frame)
  box(t,0,a*(inner-bead)/2,.034,clear-2*bead,bead,.019,frame)
  // Stepped glass bead and the dark EPDM seal sit behind the sash face.
  box(t,a*(w*.5-rebate-seal/2),0,.029,seal,h-2*rebate,.008,rubber)
  box(t,0,a*(h*.5-rebate-seal/2),.029,w-2*(rebate+seal),seal,.008,rubber)
  box(t,a*(w*.5-groove),0,.061,line,h-2*groove+line,line,slat)
  box(t,0,a*(h*.5-groove),.061,w-2*groove-line,line,line,slat)
  if(!patio)box(t,a*(w*.5-.164),-h*.5+.026,.064,.043,.008,.012,modern?rubber:slat)
 }
 const mullion=w>1.08?.081:0
 if(mullion){
  box(t,0,0,.026,mullion+.016,h-2*(rebate+seal),.011,rubber)
  box(t,0,0,.033,mullion,inner,.061,frame)
  box(t,.015,0,.065,.006,inner,.003,modern?rubber:0xa3a5a0)
 }
 if(transom){
  // Keep the central upright continuous, including its narrow face strip.
  // On a single light the transom still spans the whole opening.
  const rail=(clear-mullion)/(mullion?2:1)
  const gasket=mullion?mullion+.016:0
  const span=(w-2*(rebate+seal)-gasket)/(mullion?2:1)
  for(const side of mullion?[-1,1]:[0]){
   box(t,side*(span+gasket)/2,h*.224,.029,span,.083,.01,rubber)
   box(t,side*(rail+mullion)/2,h*.224,.037,rail,.067,.054,frame)
  }
 }
 if(!patio){
  box(t,0,-h*.5+.005,.109,w+.079,.02,.294,zinc).rotation.x=.075
  box(t,0,-h*.5-.024,.253,w+.083,.036,.014,zinc)
  for(const s of [-1,1])box(t,s*(w*.5+.031),-h*.5+.014,.119,.016,.042,.28,zinc)
  shade(p,x,y-h*.5-.068,.002,w+.154,.19,true,true)
 }
 if(!shutter){
  if(w<.8)return
  // Leave the first 15 mm for the optional reveal liner, including the head.
  for(const a of [-1,1])box(t,a*(w*.5-.031),-.0075,.09075,.032,h-.015,.0625,modern?darkSash:slat)
  for(let i=0;i<blinds;i++)box(t,0,h*.5-.037-i*.046,.099,w-.094,.043,.017,slat)
  if(blinds)box(t,0,h*.5-blinds*.046-.0255,.103,w-.094,.026,.027,iron)
  return
 }
 for(const a of [-1,1]){
  const sx=x+a*(w*.74+.059),wing=group(p,sx,y,.046)
  wing.rotation.y=.035*a
  shade(p,sx,y-.017,.001,w*.57,h+.277,true,true)
  box(wing,0,0,-.004,w*.455,h-.04,.032,0x263932)
  for(let i=0;i<20;i++)box(wing,0,-h*.428+h*i*.045,.015,w*.418,h*.048,.017,shutters).rotation.x=-.57
  for(const s of [-1,1]){
   box(wing,s*w*.207,0,.027,.059,h+.01,.044,shutters)
   box(wing,0,s*(h*.5-.044),.027,w*.445,.086,.049,shutters)
   box(wing,-a*w*.11,s*h*.413,.056,w*.222,.026,.014,anthracite)
   box(wing,-a*w*.235,s*h*.413,.031,.034,.104,.062,iron)
   box(wing,-a*w*.235,s*h*.413,-.019,.051,.056,.079,iron)
  }
  box(wing,0,0,.028,w*.442,.054,.047,shutters)
  box(wing,a*w*.156,-h*.433,.06,.044,.115,.016,anthracite)
 }
}
const villageGable=new T.ExtrudeGeometry(new T.Shape([new T.Vector2(-.5,0),new T.Vector2(.5,0),new T.Vector2(0,1)]),
 {depth:1,bevelEnabled:false}).translate(0,0,-.5).rotateY(PI/2)
// In the background the house shell is a single shared mesh. Bake the
// shelter from the eaves and planting into the wall, including in Eco mode.
const villageShell=(()=>{
 const g=new T.BoxGeometry(1,1,1,1,8,1),p=g.attributes.position,rgb=[]
 for(let i=0;i<p.count;i++){
  const y=p.getY(i)+.5
  const tone=1.-.52*Math.exp(-y*12)-.39*Math.exp(-(1-y)*15)
  rgb.push(tone,tone,tone*(.94+.08*y))
 }
 g.setAttribute('color',new T.Float32BufferAttribute(rgb,3))
 return g
})()
// Distant roofs use a single corrugated strip per slope. The rolled profile
// still changes with the sun, with a much smaller cost than individual pans.
const villageSlope=(()=>{
 const g=new T.PlaneGeometry(1,1,208,1).rotateX(-PI/2),p=g.attributes.position
 for(let i=0;i<p.count;i++)p.setY(i,.018+.017*cos(p.getX(i)*PI*104))
 g.computeVertexNormals()
 return g
})()
function villageWindow(face,x,y,w,h,variant,number,detail,patio=false){
 const frame=variant===1?anthracite:framePVC
 const t=group(face,x,y,0)
 box(t,0,0,.006,w+.09,h+.09,.048,frame)
 obj(t,shadePlane,0,0,.0475,w-.067,h-.082,1,windowGlass[number%5])
 if(w>2.35){
  for(const s of [-1,1])box(t,s*w*.264,0,.052,.077,h-.056,.036,frame)
 }else if(w>.94)box(t,0,0,.052,.054,h-.056,.036,frame)
 box(t,0,-h/2-.039,.062,w+.139,.041,.197,zinc)
 if(!detail){
  if(variant===0&&w>1.15&&!patio){
   box(t,0,.209*h,.054,w-.056,.057,.032,frame)
   if(number%3!==0)for(const s of [-1,1]){
    const dx=s*(w*.5+.234)
    box(t,dx,0,.05,.334,h+.072,.057,shutters)
    for(const a of [-1,1])box(t,dx,h*.368*a,.085,.285,.041,.018,anthracite)
   }
  }else if(!patio&&number%4===0){
   box(t,0,h*.36,.075,w-.052,h*.265,.021,zinc)
   box(t,0,h*.23,.085,w-.041,.036,.027,anthracite)
  }else if(variant===2&&!patio){
   box(t,0,h*.5+.054,.033,w+.18,.092,.146,paving)
  }
  return
 }
 shade(face,x,y-.038,.001,w+.47,h+.57,true,true)
 for(const s of [-1,1]){
  box(t,s*(w*.5-.011),0,.05,.052,h,.041,frame)
  box(t,0,s*(h*.5-.019),.05,w,.052,.041,frame)
 }
 if(number%3===0&&!patio){
  for(let i=0;i<(number%2?7:4);i++)box(t,0,h*.5-.03-i*.054,.073,w-.029,.051,.014,slat)
 }else if(variant===0&&w>1.15&&!patio){
  box(t,0,.21*h,.05,w,.045,.045,frame)
 }
}
function streetGarden(front,entry,path,variant){
 if(variant===1){
  // Two lidded bins stand behind the hedge, clear of the entrance.
  for(const s of [-1,1]){
   const x=2.86+s*.353,z=path-1.42
   box(front,x,.512,z,.563,.914,.642,anthracite)
   box(front,x,.997,z,.597,.086,.694,s>0?shutters:iron)
   box(front,x,1.056,z+.184,.284,.037,.081,anthracite)
   for(const side of [-1,1])obj(front,streetPipe,x+side*.272,.086,z-.216,.196,.073,.196,iron).rotation.z=PI/2
  }
 }
 // Carry each gate to the pavement. The hedge returns behind the street
 // tree wells and meets its neighbour midway between the two houses.
 for(const s of [-1,1]){
  const pier=entry+s*.951,span=4.4-pier*s-.116
  const centre=pier+s*(span*.5+.116)
  box(front,pier,.462,path-.252,.231,.925,.247,variant===1?brickwork:gravel)
  box(front,pier,.954,path-.252,.288,.064,.304,zinc)
  if(s>0){
   box(front,pier,.77,path-.108,.294,.155,.079,anthracite)
   box(front,pier,.808,path-.065,.212,.027,.014,zinc)
  }
  box(front,centre,.139,path-.282,span,.287,.172,gravel)
  if(variant===2){
   // Short bays with a continuous bottom rail, capped posts and clipped
   // shrubs just behind the timber. Long runs need intermediate posts.
   const bays=Math.ceil(span/1.39)
   for(const y of [.425,.663])box(front,centre,y,path-.278,span,.155,.093,frontOak)
   for(let j=1;j<=bays;j++){
    const x=pier+s*(.116+span*j/bays)
    box(front,x,.414,path-.282,.132,.845,.152,frontOak)
    box(front,x,.852,path-.282,.153,.031,.173,zinc)
    obj(front,crown,x-s*.37,.322,path-.817,1.35,.86,.92,greens[j%3]).rotation.y=j*2.39
   }
  }else{
   const count=Math.ceil(span/.682)
   for(let i=0;i<count;i++){
    const x=centre+span*((i+.5)/count-.5)
    obj(front,crown,x,.438,path-.428,1.37,.78+.102*sin(i+x),.764,greens[variant]).rotation.y=i*2.39
   }
  }
  for(let i=0;i<8;i++){
   const x=s*(4.32+max(0,i-3)*.65),z=path-.72-min(i,3)*.63
   const h=.79+.3*variant+.152*cos(x+z*2.38)
   obj(front,crown,x,h*.4,z,1.71,h*1.36,1.28,greens[(i+variant)%3]).rotation.y=i*2.39
  }
 }
}
function village(p,x,z,a,variant,detail=false){
 const t=group(p,x,0,z);t.rotation.y=a
 if(detail&&buildNeighbour(t,variant,{obj,group,box,rod,shade,windowGlass,neighborWalls,villageTiles,framePVC,anthracite,slat,frontOak,zinc,paving,chips,gravel,shutters,ridgePaint,soil,crown,greens,sconce,flower,blooms,flowerBox}))return
 const {width,depth,h,peak,run,al,edge,roofWidth}=neighbourMetrics(variant)
 const length=run/cos(al)
 const walls=neighborWalls[variant],tile=villageTiles[variant]
 let n=variant*3+Math.floor(abs(x+z)*3.2)%5
 shade(t,0,-.003,0,10.22,10.2,false,true)
 obj(t,villageShell,0,h*.5,0,width,h,depth,walls)
 box(t,0,.17,0,width+.046,.34,depth+.045,gravel)
 obj(t,villageGable,0,h-.008,0,width,peak-h+.015,depth,variant===1?frontOak:variant===2?0xdbcdb7:0xe9e5d9)
 for(const sign of [1,-1]){
  const slope=group(t,0,peak+.024,0)
  slope.rotation.set(al,sign>0?0:PI,0,'YXZ')
  box(slope,0,-.082,length*.5,7.87,.153,length,0x563e32)
  obj(slope,villageSlope,0,.005,length*.5,7.9,1,length,tile)
  for(const s of [-1,1])box(slope,s*3.939,-.052,length*.5,.091,.205,length+.037,tile)
  if(!detail&&variant!==2&&sign>0){
   for(const dx of variant===1?[-2.28,-1.16]:[1.68]){
    box(slope,dx,.049,length*.465,.994,.061,1.322,anthracite)
    obj(slope,shadePlane,dx,.089,length*.465,.843,1.143,1,roofGlass).rotation.x=-PI/2
    box(slope,dx,.082,length*.465+.621,.984,.043,.115,zinc)
   }
  }
  box(t,0,edge-.084,3.876*sign,7.962,.107,.136,zinc)
  const front=group(t,0,0,depth/2*sign)
  front.rotation.y=sign>0?0:PI
  obj(front,streetPipe,width*.5-.159,(edge-.295)/2,.106,.112,edge-.295,.112,zinc)
  rod(front,V(width*.5-.159,edge-.316,.106),V(width*.5-.159,edge-.106,3.873-depth/2),.055,zinc,streetPipe)
  const side=group(t,width/2*sign,0,0);side.rotation.y=sign*PI/2
  for(const u of [-1,1])for(const dy of [1.52,4.027]){
   const narrow=variant===2&&u>0
   villageWindow(side,u*depth*.245,dy,narrow?.822:variant===1?1.52:1.197,narrow?1.104:1.381,variant,n++,detail)
  }
  for(const x of variant===1?[-.51,.51]:[0])villageWindow(side,x,5.893,.827,.916,variant,n++,detail)
  const doorSlot=variant===0?0:variant===1?-1:1
  for(const v of [-1,0,1]){
   const dx=v*width*.305
   if(variant===2&&sign>0&&v<1){
    if(v<0){
     villageWindow(front,-1.091,1.616,3.217,1.304,variant,n++,detail)
     villageWindow(front,-1.091,h-1.19,2.784,1.533,variant,n++,detail)
    }
    continue
   }
   if(variant!==1||sign!==1||v<0){
    const narrow=(variant===2&&v===1)||(variant===0&&v===0)
    villageWindow(front,dx,h-1.117,narrow?.944:1.24,1.349,variant,n,detail)
    if(!detail&&variant===0&&sign>0&&v){
     box(front,dx,h-1.904,.312,1.201,.182,.246,frontOak)
     for(const s of [-1,1])box(front,dx+s*.372,h-2.014,.204,.044,.038,.429,zinc)
     for(let i=-1;i<=1;i++)obj(front,crown,dx+i*.391,h-1.752,.304,.76,.383,.471,greens[i+1])
    }
   }
   n++
   if(sign===1&&v===doorSlot){
    box(front,dx,1.235,.015,1.245,2.24,.076,anthracite)
    box(front,dx,1.24,.063,1.126,2.124,.049,[frontOak,anthracite,shutters][variant])
    if(variant===1){
     for(let i=0;i<3;i++)obj(front,shadePlane,dx+.051,1.33+i*.307,.114,.722,.218,1,windowGlass[3])
    }else obj(front,shadePlane,dx+.217,variant===2?1.28:1.465,.1115,.388,variant===2?1.78:1.17,1,windowGlass[2])
    box(front,dx-.386,1.17,.129,.033,.58,.076,zinc)
    box(front,dx-.713,1.325,.044,.11,.217,.092,iron)
    box(front,dx,2.436,.338,1.653,.077,.704,anthracite)
    for(const s of [-1,1]){
     box(front,dx+s*.682,2.32,.196,.053,.064,.425,frontOak).rotation.x=-.48
    }
    const step=3.998-depth*.5
    box(front,dx,.083,step*.5,1.583,.166,step,paving)
    continue
   }
   const patio=sign===-1&&v===0
   villageWindow(front,dx,patio?1.39:1.55,patio?1.92:1.308,patio?2.068:1.455,variant,n++,detail,patio)
  }
  if(!detail){
   // Static streets may have a front path. A player-placed neighbouring
   // house never grows an unrequested path or chimney outside its footprint.
   if(sign===1){
    const alongRoad=abs(a)!==PI/2
    const path=alongRoad?abs(z-(z>0?17.5:-18.7))-depth/2-3.94:1.32
    const entry=doorSlot*width*.305
    box(front,entry,-.007,path/2,1.57,.026,path,paving)
    if(alongRoad)streetGarden(front,entry,path,variant)
    else for(let j=0;j<3;j++)box(front,entry,.001,1.624+j*.612,1.061,.026,.477,paving)
    // The upper projecting oriel has its own sill and a metal drip edge.
    // Preserve the clear approach to the entrance below.
    if(variant===1){
     const bay=group(front,.15*width,h-.994,.32)
     box(bay,0,0,-.156,3.84,1.735,.409,anthracite)
     for(const i of [-1,1]){
      box(bay,0,i*.879,-.099,3.98,.088,.568,zinc)
      obj(bay,shadePlane,i*.925,0,.0925,1.74,1.503,1,windowGlass[i>0?0:3])
     }
    }
   }
   for(let j=0;j<9;j++){
    const dx=j*.738-2.95+.106*sin(j+x)
    if(abs(dx-(sign===1?doorSlot*width*.305:0))<1.02)continue
    const size=.84+.26*cos(j*1.68+x)
    obj(front,crown,dx,.32*size,.52+.166*cos(j*2.39),1.39*size,size,1.03,greens[j%3]).rotation.y=j*2.39
   }
  }
 }
 obj(t,ridgeSeal,0,peak+.022,0,roofWidth,1,1,tile)
 if(!detail&&variant!==2){
  const above=peak-.76*Math.tan(al)
  box(t,2.16,above+.491,-.76,.66,1.668,.596,brickwork)
  box(t,2.16,above+1.356,-.76,.826,.111,.747,zinc)
  post(t,2.16,above+1.556,-.76,.131,.302,iron)
 }
}
const pollen=new T.CircleGeometry(.5,7).rotateX(-PI/2)
const flower=(()=>{
 const pos=[],idx=[]
 for(let i=0;i<8;i++){
  for(const [a,d,y] of [[0,.09,0],[-.35,.31,.06],[-.17,.49,.16],[.17,.49,.16],[.35,.31,.06]]){
   pos.push(d*cos(i*PI/4+a),y,d*sin(i*PI/4+a))
  }
  const j=i*5;idx.push(j,j+2,j+1,j,j+3,j+2,j,j+4,j+3)
 }
 const g=new T.BufferGeometry();g.setAttribute('position',new T.Float32BufferAttribute(pos,3))
 g.setIndex(idx);g.computeVertexNormals();return g
})()
const blooms=[0xefe9d4,0xd19fb8,0xceadb5,0xc73141,0xe95a66].map(color=>new T.MeshLambertMaterial({color,side:T.DoubleSide}))
const sconce=mat(0xe8dfc9,{roughness:.48,emissive:0xffba70,emissiveIntensity:0})
function shrub(p,x,y,z,w,h,d){
 const lean=sin(7.23*x+6.54*z)
 for(let i=0;i<6;i++){
  const a=i*2.39+lean*2.68,b=i/6,r=.42*(1-b)
  let o=obj(p,crown,x+cos(a)*r*w,y+h*(.33+b*(.45+.075*lean)),z+sin(a)*r*d,
   w*(.76+random()*.23),h*(.78+random()*.27),d*.9,greens[Math.floor(b*2.75)])
  o.rotation.set(.44*sin(a),a,-.44*cos(a))
 }
}
// A few highly visible tufts provide parallax along the lawn boundary.
// Reuse this geometry under all instances. Six tapered blades per tuft.
const tuft=(()=>{
 const pos=[],colors=[]
 for(let i=0;i<6;i++){
  const a=i*2.39,x=.27*cos(a),z=.28*sin(a),h=.39+.29*(cos(i*13.4)+1)
  pos.push(x-.057*sin(a),0,z+.057*cos(a), x*1.83,h,z*1.83, x+.057*sin(a),0,z-.057*cos(a))
  colors.push(.23,.27,.12, .95,1,.65, .21,.26,.12)
 }
 const geo=new T.BufferGeometry()
 geo.setAttribute('position',new T.Float32BufferAttribute(pos,3))
 geo.setAttribute('color',new T.Float32BufferAttribute(colors,3))
 geo.computeVertexNormals()
 return geo
})()
const grassBlade=new T.MeshLambertMaterial({color:0x9dab5e,side:T.DoubleSide,vertexColors:true,emissive:0x151904})
grassBlade.userData.noShadow=true
// Where a mower cannot reach, a shallow patch of leaf litter and a ragged
// margin of shoots make a softer transition from bark to cut grass.
const litter=(()=>{
 const g=new T.CircleGeometry(.5,17).rotateX(-PI/2),p=g.attributes.position
 p.setY(0,.015)
 for(let i=1;i<p.count;i++){
  const a=(i-1)*2*PI/17,r=.49+.057*cos(5*a)+.026*sin(3*a)
  p.setXYZ(i,r*cos(a),-.014,-r*sin(a))
 }
 g.computeVertexNormals()
 return g
})()
function treeBase(p,x,z,h){
 const width=.91+.047*h,phase=x*3.1+z*.76
 obj(p,litter,x,0,z,width,1,width*1.14,soil).rotation.y=phase
 for(let i=0;i<16;i++){
  const a=i*2.39+phase,r=width*(.39+.114*sin(i*3.62))
  const dx=x+r*cos(a),dz=z+r*sin(a)
  if(i<3){
   const height=.22+.064*cos(i*4.1)
   obj(p,crown,dx,height*.27,dz,.493,height,.406,greens[i]).rotation.y=a
  }else{
   const w=.143+.086*cos(a)
   obj(p,tuft,dx,-.012,dz,w,.166+.054*sin(a),w,grassBlade).rotation.y=a
  }
 }
}
function grassyEdges(p,garden,walk){
 // A short sward, with longer blades by the stone edging. Use a separate
 // seed so that tuning the density does not rearrange the flower beds.
 const prior=seed,count=3380,mat4=new T.Matrix4(),geo=new T.InstancedMesh(tuft,grassBlade,count)
 let n=0
 const tint=new T.Color()
 for(let i=0;i<count;i++){
  const side=i%2?1:-1,z=.94+random()*9.92
  const x=side*(i<min(688,count*.41)?1.115+.28*random()**1.8:1.146+random()*6.68)
  if(z>7.72&&abs(x)<1.86||garden&&abs(x)<5.6&&z>2.32&&z<5.04)continue
  const w=.04+.097*random(),long=abs(x)<1.17||abs(x)>6.32
  const patch=.51+.26*sin(z*4.38+sin(x*1.76))+.21*sin(x*3.1+z*.74)
  const h=(.022+.039*random())*(long?1.51:.88)*(.69+.61*patch)
  mat4.makeRotationY(random()*PI).scale(V(w,h,w)).setPosition(x,-.013,z)
  tint.setRGB(.81+patch*.24,1.05-.13*patch,.73+.27*random()).multiplyScalar(.69+.48*random())
  if(walk?.contains(x,z))continue
  geo.setMatrixAt(n,mat4)
  geo.setColorAt(n++,tint)
 }
 seed=prior;geo.count=n;geo.receiveShadow=true;p.add(geo)
}
// Stagger the joints, bevel the lit edge and keep the last stones level
// with the turf. The same geometry is reused across all house sizes.
const slabLong=new RoundedBoxGeometry(.501,.051,.324,1,.0045)
const slabShort=new RoundedBoxGeometry(.248,.051,.324,1,.0045)
const grit=new T.IcosahedronGeometry(.5)
function gardenPath(p,garden,second){
 const path=group(p)
 const walk=second&&duplexWalk(second.x)
 if(walk)obj(path,walk.geometry,0,0,0,1,1,1,paving).name='duplexWalk'
 shade(path,0,-.006,4.43,2.77,8.05,false,true)
 box(path,0,-.022,4.443,2.06,.044,6.627,soil)
 for(let row=0;row<20;row++){
  const half=row%2,z=1.299+.331*row
  const settle=.011*Math.min(1,Math.max(0,(row-15)/4))
  for(let col=0;col<4+half;col++){
   const end=half&&(col===0||col===4)
   const x=end?(col===0?-.887:.887):(col-1.5-half*.5)*.507
   const mat=sin(row*64.613+col*13.72)<-.62?gravel:paving
   obj(path,end?slabShort:slabLong,x,-settle+.001*sin(row+col*5),z,1,1,1,mat)
  }
 }
 // Narrow granite kerbs, a strip of darker aggregate and scattered stones.
 // The garden and the lifting area stay clear for the installation.
 for(const side of [-1,1]){
  for(let i=0;i<10;i++)box(path,side*1.051,.004-max(0,i-7)*.006,1.465+i*.662,.061,.055,.656,gravel)
  box(path,side*1.104,-.022,4.43,.055,.031,6.607,chips)
 }
 const stones=new T.InstancedMesh(grit,chips,316),tmp=new T.Object3D(),tint=new T.Color()
 let n=0,s=29519
 const rand=()=>{s=(Math.imul(s,1664525)+1013904223)>>>0;return s/4294967296}
 for(let i=0;i<316;i++){
  const z=1.126+rand()*6.62
  if(garden&&z>2.32&&z<5.04)continue
  const w=.024+.041*rand(),x=1.092+rand()**2*.061
  tmp.scale.set(w,.027+rand()*.026,w*(.77+.53*rand()))
  tmp.position.set((i%2?1:-1)*x,-.011,z)
  tmp.rotation.set(.3*rand(),6.28*rand(),.32*rand())
  tint.setRGB(.86,.85,.77).multiplyScalar(.52+rand()*.41)
  if(walk?.contains(tmp.position.x,z))continue
  tmp.updateMatrix();stones.setMatrixAt(n,tmp.matrix)
  stones.setColorAt(n++,tint)
 }
 stones.count=n;stones.receiveShadow=true;path.add(stones)
 grassyEdges(p,garden,walk)
}
function flowerBox(p,x,y,w){
 // The folded sill projects 106 mm beyond the wall. Keep the existing
 // front edge and shorten the back of the trough to clear the drip lip.
 const t=group(p,x,y,.19)
 box(t,0,.026,0,w,.123,.152,0x87432c)
 box(t,0,.105,0,w+.028,.035,.164,0xba6742)
 box(t,0,.125,0,w-.048,.005,.13,soil)
 for(const a of [-1,1]){
  // Bend the straps up at the front. Their bases now meet both the
  // underside of the trough and the masonry, without a gap.
  box(t,a*w*.36,.02,.087,.026,.111,.022,iron)
  box(t,a*w*.36,-.048,-.044,.026,.025,.298,iron)
 }
 for(let i=0;i<14;i++){
  const dx=w*((i+.5)/14-.5),dy=.181+.081*sin(i*1.79+x),dz=.018+.054*cos(i+x)
  obj(t,crown,dx,dy,dz,.285,.23,.27,greens[i%3]).rotation.y=i*1.97
  for(let j=0;j<4;j++){
   const bloom=obj(t,flower,dx+.052*sin(2*j),dy+.083+cos(j+i*.75)*.062,dz+.073+.035*sin(j),
     .089,.098,.089,blooms[j===0?0:3+Number((i+(x>0?1:0))%4===0)])
   bloom.rotation.set(.85+.6*cos(i+j),0,sin(j))
  }
 }
}
function entry(p,hood){
 const jamb=0x5c4234,front=p
 // Fold a return around the recessed portal. Keep it inside the original
 // opening and below the wall array. The light and mail slot stay accessible.
 for(const side of [-1,1]){
  box(front,side*.682,1.333,-.073,.054,2.214,.157,frontOak)
  box(front,side*.667,1.335,.011,.021,2.206,.021,iron)
 }
 box(front,0,2.462,-.066,1.42,.045,.176,frontOak)
 box(front,0,2.49,.024,1.516,.034,.095,zinc)
 if(hood){
  // Shallow zinc-clad canopy carried on two triangular timber brackets.
  // The door's 1.60 m cable exclusion remains the widest part of the assembly.
  const awning=group(front,0,2.452,0)
  awning.rotation.x=.067
  box(awning,0,0,.346,1.561,.048,.692,anthracite)
  box(awning,0,.029,.37,1.586,.016,.681,zinc)
  box(awning,0,-.013,.701,1.586,.068,.018,iron)
  for(const s of [-1,1]){
   box(awning,s*.777,-.011,.353,.021,.063,.688,zinc)
   box(awning,s*.592,-.068,.311,.071,.091,.609,frontOak)
   box(front,s*.592,2.223,.04,.092,.271,.071,frontOak)
   rod(front,V(s*.592,2.126,.065),V(s*.592,2.344,.496),.023,iron)
  }
 }
 shade(front,0,hood?2.284:2.408,.002,1.825,hood?.422:.179,true,true)
 p=group(front,0,0,-.245)
 box(p,0,1.29,.033,1.42,2.38,.092,jamb)
 box(p,0,1.315,.09,1.277,2.211,.047,frontOak)
 for(let i=-1;i<=1;i++)box(p,-.312+i*.142,1.337,.115,.007,2.13,.004,0x291e17)
 box(p,.254,1.53,.125,.51,1.46,.06,jamb)
 box(p,.254,1.53,.154,.468,1.41,.016,rubber)
 box(p,.254,1.53,.161,.448,1.39,.025,windowGlass[2])
 for(const s of [-1,1]){
  box(p,s*.609,1.315,.12,.021,2.179,.021,jamb)
  box(p,0,1.315+s*1.082,.12,1.215,.018,.021,jamb)
 }
 box(p,0,.301,.127,1.24,.092,.032,iron)
 for(const y of [.943,1.452])rod(p,V(-.483,y,.114),V(-.483,y,.203),.025,alu)
 post(p,-.483,1.2,.206,.021,.61,alu)
 box(p,-.551,.91,.128,.052,.11,.015,iron)
 rod(p,V(-.551,.934,.135),V(-.551,.934,.146),.016,zinc)
 box(p,-.551,.934,.147,.004,.018,.003,rubber)
 p=front
 box(p,.996,1.77,.018,.224,.224,.037,plate)
 box(p,.831,1.324,.022,.091,.171,.039,iron)
 box(p,.831,1.348,.046,.069,.044,.009,0xeee9da)
 box(p,.831,1.29,.046,.041,.028,.009,dark)
 // Shielded wall sconce and mail slot, away from the simulated AC interaction point.
 box(p,-1.05,1.79,.038,.127,.29,.085,dark)
 box(p,-1.05,1.79,.107,.079,.087,.098,iron)
 post(p,-1.05,1.804,.153,.073,.22,sconce)
 for(const y of [1.681,1.926])post(p,-1.05,y,.153,.084,.049,dark)
 const light=obj(p,shadePlane,-1.064,1.781,.001,1.36,2.24,1,porchGlow)
 light.castShadow=light.receiveShadow=false
 box(p,-1.052,1.141,.088,.387,.292,.177,iron)
 box(p,-1.052,1.233,.192,.322,.032,.048,dark)
 box(p,-1.052,1.116,.185,.126,.041,.018,0xd7d3bd)
}
// One draw per geometry/material across both streets, even in a deep lot.
// Retain the original translations so repeated size changes never accumulate.
const streetBatches=new WeakMap()
function packStreets(belt,rear){
 const movable=new WeakSet(),batches=[]
 rear.traverse(o=>{if(o.isMesh)movable.add(o)})
 pack(belt,false,(mesh,items)=>{
  const offsets=[]
  for(let i=0;i<items.length;i++)if(movable.has(items[i])){
   const z=i*16+14
   offsets.push(z,mesh.instanceMatrix.array[z])
  }
  if(offsets.length)batches.push({mesh,offsets})
 })
 streetBatches.set(rear,batches)
}
function shiftRearStreet(rear,offset){
 if(!rear||rear.position.z===offset)return
 rear.position.z=offset
 for(const {mesh,offsets} of streetBatches.get(rear)||[]){
  const instance=mesh.instanceMatrix
  for(let i=0;i<offsets.length;i+=2)instance.array[offsets[i]]=offsets[i+1]+offset
  instance.needsUpdate=true
  mesh.boundingBox=mesh.boundingSphere=null
 }
}
// Public fittings are part of the street batch. Their coordinates stay in
// the same road frame as the rear houses when a deep lot moves that street.
const streetPipe=new T.CylinderGeometry(.5,.5,1,8,1,true)
function streetFurniture(road,lane,side){
 for(const x of [-32.4,-11.43,10.32,34.8]){
  const lamp=group(road,x,.009,lane+3.073*side)
  lamp.rotation.y=side>0?PI:0
  obj(lamp,branch,0,2.793,0,.151,5.602,.151,iron)
  post(lamp,0,.392,0,.088,.79,anthracite)
  box(lamp,0,.504,.077,.068,.333,.016,iron)
  rod(lamp,V(0,5.368,0),V(0,5.74,.385),.039,iron,branch)
  box(lamp,0,5.733,.585,.087,.063,.493,iron)
  box(lamp,0,5.739,1.02,.367,.092,.715,anthracite)
  box(lamp,0,5.682,1.021,.319,.035,.616,sconce)
  shade(lamp,0,.002,0,.88,.84)
  const glow=obj(lamp,shadePlane,0,-.008,1.774,6.85,4.27,1,porchGlow)
  glow.rotation.x=-PI/2;glow.castShadow=glow.receiveShadow=false
  // Cast-iron gully in the granite gutter, parallel to the kerb.
  box(road,x-.416,.001,lane+2.461*side,.564,.011,.276,anthracite)
  for(let i=0;i<8;i++)box(road,x-.637+i*.063,.011,lane+2.461*side,.026,.009,.232,iron)
 }
 for(const x of [-19.94,4.63,28.28]){
  const z=lane+.48*side
  post(road,x,-.003,z,.353,.018,iron)
  post(road,x,.006,z,.309,.009,anthracite)
 }
}
function verge(road,x,z,side,index){
 // Retain a graduated patch of uncut grass at the roots. No collision or
 // picking surface is added to the editable plot.
 box(road,x,-.035,z,1.76,.063,1.59,soil)
 for(const sign of [-1,1]){
  box(road,x+sign*.88,.013,z,.068,.086,1.733,gravel)
  box(road,x,.013,z+sign*.829,1.69,.086,.07,gravel)
 }
 for(let i=0;i<9;i++){
  const a=i*2.39+index,d=.472+.146*sin(i*3.6),h=.131+.063*cos(a)
  obj(road,crown,x+d*cos(a),h*.27,z+d*sin(a),.52,h,.443,greens[i%3]).rotation.y=a
 }
 if(index%2===0){
  for(const s of [-1,1]){
   const y=.891,dx=x+.485*s
   box(road,dx,y,z-side*.133,.082,y*2,.082,frontOak)
   box(road,dx,1.569,z-side*.133,.089,.056,.091,anthracite)
  }
  box(road,x,1.61,z-side*.2,1.065,.096,.068,frontOak)
 }
}
export function landscape(scene){
 seed=5235;const land=group(scene),t=group(land)
 t.name='villageBelt'
 const rear=group(t)
 rear.name='rearStreet'
 rollingFields(land,lawn)
 // Two short residential streets frame the site. Keep their buildings at
 // right angles to the road and leave gaps between each pair of gables.
 for(const side of [-1,1]){
  const lane=side===-1?-18.7:17.5,road=side===-1?rear:t
  box(road,0,-.019,lane,78,.033,5.29,roadBed)
  streetFurniture(road,lane,side)
  for(const s of [-1,1]){
   const drive=side===1&&s===-1
   if(drive){
    for(const dir of [-1,1]){
     box(road,dir*20.4,-.018,lane+s*3.298,37.2,.054,1.284,paving)
     box(road,dir*20.4,.018,lane+s*2.683,37.2,.075,.132,gravel)
    }
    box(road,0,-.013,lane+s*2.683,3.6,.035,.132,gravel)
   }else{
    box(road,0,-.018,lane+s*3.298,78,.054,1.284,paving)
    box(road,0,.018,lane+s*2.683,78,.075,.132,gravel)
   }
   for(let j=-20;j<=20;j++)if(!drive||j)box(road,j*1.87,.011,lane+s*3.336,.011,.003,1.181,0x807d73)
  }
  for(let j=-2;j<=2;j++){
   const x=j*14.5+side*.88,z=lane+side*(11.31+random()*1.23)
   village(road,x,z,side>0?PI:0,(j+3+(side>0?1:0))%3)
   const vergeZ=lane+side*(4.896+random()*.32)
   tree(road,x+5.51,vergeZ,5.87+random()*5.13,(j+2)%2)
   verge(road,x+5.51,vergeZ,side,j)
  }
  for(let i=0;i<6;i++)tree(t,side*(24.43+random()*5.16),i*4.74-11.56,6.65+random()*6.38,i%2)
  for(let i=0;i<2;i++)village(t,side*(19.44+random()*.72),i*10.36-6.74,-side*PI/2,(i+2)%3)
 }
 // Break up the straight edge where the ground plane meets the panorama.
 for(let i=0;i<94;i++){
  const a=i*PI/47,r=48+2.6*sin(i*4.8),h=4.8+1.6*sin(i*.36)+1.2*sin(i*4.25)
  obj(t,crown,r*sin(a),h*.39,r*cos(a),8,h*1.27,8,greens[i%2]).rotation.y=i*2.4
 }
 packStreets(t,rear)
 // Keep the residential fence separate so that it can be hidden on the solar farm.
 const yard=group(land),grove=group(land)
 yard.name='gardenBoundary';grove.name='gardenTrees'
 for(const side of [-1,1]){
  box(yard,side*9.62,.012,1.52,1.66,.047,16.9,soil)
  shade(yard,side*9.8,.039,1.52,2.04,20.1,false,true)
  for(let j=0;j<17;j++)box(yard,side*8.72,.025,j-6.46,.088,.107,.991,gravel)
  for(let i=0;i<5;i++)tree(grove,side*(11.7+random()*1.34),i*4-10,5.6+random()*3.2,i%2)
  box(yard,side*10.4,.88,-7,.115,1.8,.115,wood)
  for(const s of [-1,1]){
   box(yard,side*9.612,.026,1.52+s*8.42,1.66,.102,.069,gravel)
   for(let i=0;i<4;i++){
    const h=.68+.24*sin(i*1.67)
    obj(yard,crown,side*(9.1+i*.289),h*.345,1.52+s*7.945,.84,h,.893,greens[i%3]).rotation.y=i*2.39
   }
  }
  for(let i=-6;i<10;i++){
   const x=side*10.4
   box(yard,x,.89,i,.115,1.78,.115,wood)
   for(let j=0;j<7;j++)box(yard,x,.16+j*.225,i-.5,.064,.213,.995,wood)
   shrub(yard,x-side*.57,0,i+random()*.3,.94,1.18+random()*.47,1.15)
   for(let j=0;j<2;j++){
    const z=i-j*.49,h=.274+.151*sin(i*1.72+side*j)
    obj(yard,crown,side*(9.108+.12*cos(z)),h*.41,z,1.13,h,.71,greens[(i+j+6)%3]).rotation.y=i+j
   }
  }
 }
 const front=group(land),{start,pitch,bays,z}=boundary
 front.name='streetFence'
 for(const sign of [-1,1])for(let i=0;i<=bays;i++){
  const x=sign*(start+i*pitch)
  if(i)box(front,x,.71,z,.12,1.45,.12,wood)
  if(i<bays)for(let j=0;j<3;j++)box(front,x+sign*pitch/2,.28+j*.45,z,pitch+.01,.19,.09,wood)
 }
 // Clear 3.60 m between the inner faces of the gateposts, with a lowered
 // kerb at the street and staggered paving flush with the pedestrian path.
 for(const sign of [-1,1]){
  const x=sign*1.875
  box(front,x,.75,z,.15,1.52,.164,wood)
  box(front,x,1.519,z,.15,.035,.186,zinc)
 }
 for(const [i,surface] of [paving,gravel,soil].entries())
  obj(yard,driveway[i],0,0,0,1,1,1,surface)
 for(const s of [-1,1])for(let i=0;i<36;i++){
  const z=7.78+.113*i+.054*sin(i*3.1+s)
  const x=s*(driveHalfWidth(z)+.193+.099*cos(i*2.39+s))
  const h=.081+.041*sin(i*.88+s)
  obj(yard,tuft,x,-.012,z,.174,h,.14,grassBlade).rotation.y=i*2.39
 }
 for(let j=0;j<34;j++){
  const sx=(j%2?1:-1)*(8.91+.34*random()),sz=random()*8
  shrub(yard,sx,.037,sz,.54,.24,.49)
  for(let i=0;i<6;i++){
   const x=sx+random()*.47-.22,z=sz+random()*.53-.25,y=.17+random()*.29,d=.044+random()*.047
   rod(yard,V(sx,0,sz),V(x,y,z),.004,0x516b2f,branch)
   const petal=obj(yard,flower,x,y,z,d,d,d,blooms[j%3]);petal.rotation.set(.46*random(),6*random(),random()-.5)
   obj(yard,pollen,x,y+.003,z,d*.28,1,d*.28,0xf5ae34).quaternion.copy(petal.quaternion)
  }
 }
 pack(grove);pack(yard);pack(front);return land
}
export function setSurroundings(scene,{free=false,park=false,fence=false,houseDepth=0,custom=false}={}){
 shiftRearStreet(scene.getObjectByName('rearStreet'),-max(0,houseDepth-13))
 for(const [name,visible] of [['villageBelt',!free&&!custom],['gardenTrees',!free&&!park&&!custom],['gardenBoundary',!free&&!park],['streetFence',!park&&(!free||fence)]]){
  const layer=scene.getObjectByName(name)
  if(layer)layer.visible=visible
 }
}
// All free-placeable props pivot at ground (or roof plane) level. Positive
// slope means downhill towards +Z. Their wrapper is free to translate / scale.
export function scenery(parent,kind,{tilt=0,variant=0,fixture}={}){
 const t=group(parent),saved=seed
 t.name='scenery-'+kind
 seed=51691+Math.abs(Math.trunc(variant))*132797
 if(kind==='tree'||kind==='pine')tree(t,0,0,kind==='tree'?8:9,kind==='pine',Math.abs(Math.trunc(variant))%3)
 else if(kind==='house')village(t,0,0,0,Math.abs(Math.trunc(variant))%3,true)
 else if(kind==='skylight'||kind==='chimney')roofFixture(t,kind,rad(tilt),Math.abs(Math.trunc(variant))%3,fixture)
 seed=saved
 pack(t)
 // The contact shadow extends beyond the trunk or footing. Keep it out of
 // pointer picking so selecting an adjacent object does not select the shadow.
 t.traverse(o=>{if(o.material?.userData.noShadow)o.raycast=()=>{}})
 return t
}
const flashing=mat(0x4c545b,{roughness:.48,metalness:.39})
const roofGlass=mat(0x667882,{roughness:.097,metalness:.42,envMapIntensity:1.55})
const flue=new T.CylinderGeometry(.149,.154,1,28,1,true)
function roofFixture(t,kind,slope,variant=0,profile){
 const flat=abs(slope)<.001,bed=group(t),light=kind==='skylight'
 const {x:sx,z:sz,shaft=1,flue:pipe=1}=profile||{x:1,z:1}
 const deck=flat?0:.073
 // Resize in the roof frame before rotating it. Scaling the packed model
 // along world Z would flatten the slope and lift one end off the roof.
 bed.scale.set(sx,1,sz)
 bed.rotation.set(abs(slope),slope<0?PI:0,0,'YXZ')
 const w=light?1.2:1,d=light?1.6:1.2
 box(bed,0,deck-.018,0,w-.048,.067,d-.045,flashing)
 for(const s of [-1,1]){
  box(bed,s*(w*.5-.026),deck+.029,0,.045,.036,d-.142,iron)
  box(bed,0,deck+.022,s*(d*.5-.063),w-.07,.014,.078,zinc)
 }
 if(!flat)obj(bed,leadApron,0,deck+.045,d/2-.078,w,1,.156,flashing)
 if(light){
  // A glazed 78 x 118 cm sash sits inside a folded aluminium flashing frame.
  // The flat roof version has a raised insulated curb and a shallow fall.
  const curb=flat?.034:0
  box(bed,0,deck+curb/2+.033,0,.948,curb+.071,1.349,flat?0xc2c0b9:iron)
  const frame=group(bed,0,deck+curb+(flat?.063:.05),0)
  if(flat)frame.rotation.x=.031
  const casing=[iron,anthracite,zinc][variant]
  box(frame,0,.018,0,.867,.059,1.273,casing)
  box(frame,0,.052,0,.799,.018,1.2,rubber)
  box(frame,0,.067,0,.776,.016,1.175,roofGlass)
  for(const s of [-1,1]){
   const x=s*.411
   box(frame,x,.056,0,.04,.055,1.282,casing)
   box(frame,x+s*.023,.081,0,.01,.015,1.282,zinc)
   box(frame,0,.061,s*.614,.8,.034,.052,casing)
   for(const z of [-.54,-.22,.22,.54])post(frame,x,.084,z,.007,.004,zinc)
   box(frame,x,.012,.633,.06,.05,.083,zinc)
  }
  box(frame,0,.082,-.622,.886,.042,.092,casing).rotation.x=.12
  box(frame,0,.063,.633,.867,.023,.068,zinc).rotation.x=.2
  if(variant===1){
   box(frame,0,.082,-.478,.785,.012,.204,casing)
   for(let i=0;i<5;i++)box(frame,0,.091,-.565+i*.038,.748,.009,.019,zinc)
   box(frame,0,.082,-.365,.77,.024,.044,casing)
  }else if(variant===2){
   for(let i=0;i<13;i++)box(frame,0,.084,-.56+i*.039,.795,.017,.036,slat).rotation.x=.074
   box(frame,0,.087,-.076,.814,.026,.034,iron)
  }
  return
 }
 const deep=.391*shaft*abs(Math.tan(slope))+.07
 const masonry=group(t)
 masonry.scale.set(sx,1,shaft)
 const body=[brickwork,anthracite,neighborWalls?.[0]][variant]??0x9c6b53
 box(masonry,0,(1.278-deep)/2,0,.695,1.278+deep,.625,body)
 box(masonry,0,1.277,0,.736,.103,.683,variant===0?0x6a4839:body)
 if(variant===1){
  for(const s of [-1,1])for(const x of [-.24,0,.24]){
   const z=s*.315,low=-z*shaft*Math.tan(slope)
   box(masonry,x,(1.24+low)*.5,z,.016,1.24-low,.014,flashing)
   const y=-x*shaft*Math.tan(slope)
   box(masonry,s*.349,(1.24+y)*.5,x,.015,1.24-y,.016,flashing)
  }
 }
 // Vertical upstand on the uphill and downhill face. Side joints run parallel
 // to the slope and the flue itself always stays plumb.
 for(const s of [-1,1]){
  const h=-s*.32*shaft*Math.tan(slope)+deck/cos(slope)
  box(masonry,0,h+.053,s*.322,.724,.191,.026,flashing)
  box(masonry,0,h+.148,s*.328,.729,.016,.03,zinc)
  box(bed,s*.358,deck+.055,0,.026,.173,.73*shaft/sz/cos(slope),flashing)
  box(bed,s*.365,deck+.143,0,.024,.021,.745*shaft/sz/cos(slope),zinc)
 }
 box(masonry,0,1.317,0,.794,.031,.74,flashing)
 box(masonry,0,1.367,0,.844,.083,.786,0xa69e90)
 box(masonry,0,1.401,0,.851,.028,.79,zinc)
 for(const x of variant===2?[-.187*sx,.187*sx]:[0]){
  const k=(variant===2?.718:1)*pipe
  post(t,x,1.414,0,.204*k,.039,iron)
  post(t,x,1.455,0,.169*k,.069,zinc)
  obj(t,flue,x,1.609,0,k,.365,k,variant===1?flashing:zinc)
  post(t,x,1.749,0,.154*k,.03,iron)
  post(t,x,1.783,0,.173*k,.034,zinc)
  post(t,x,1.801,0,.138*k,.003,0x151617)
 }
}
// Horizontal half-round trough with a rolled outer edge, below the eaves.
const gutter=(()=>{
 const shape=new T.Shape()
 shape.absarc(0,0,.088,PI,2*PI,false);shape.absarc(0,0,.082,2*PI,PI,true);shape.closePath()
 return new T.ExtrudeGeometry(shape,{depth:1,bevelEnabled:false,curveSegments:9})
  .translate(0,0,-.5).rotateY(PI/2)
})()
const gutterEnd=new T.CylinderGeometry(.088,.088,1,18,1,false,0,PI).rotateZ(-PI/2)
const ridgeSeal=new T.CylinderGeometry(.118,.118,1,18).rotateZ(-PI/2)
function tiledRoof(p,bw,w,dh,run,al,peak){
 const length=run/cos(al),lipY=dh-.086-.038*sin(al),drain=bw/2-.155
 const ridgeZ=.5-run
 for(const s of [-1,1]){
  const roof=group(p,0,peak,ridgeZ)
  roof.rotation.set(al,s>0?0:PI,0,'YXZ')
  box(roof,0,-.119,length/2,w,.176,length,wood)
  box(roof,0,-.035,length/2,w-.013,.038,length+.054,0x51392d)
  box(roof,0,-.121,length-.022,w+.041,.215,.059,0x584033)
  tileLayer(roof,w,length,tile,random)
  const rafters=Math.ceil(bw/.795)
  for(let j=0;j<=rafters;j++){
   const x=(j/rafters-.5)*(bw+.38)
   box(roof,x,-.222,length-.43,.102,.107,.743,frontOak)
  }
  for(const x of [-w*.5,w*.5]){
   box(roof,x,-.083,length/2,.095,.231,length+.061,0x5c4336)
   // Each verge tile folds over the wooden bargeboard.
   const rows=Math.round(length/.331)
   for(let i=0;i<rows;i++){
    const z=(i+.5)*length/rows+.005
    box(roof,x,.052,z,.116,.032,length/rows+.026,ridgePaint).rotation.x=-.051
    box(roof,x+Math.sign(x)*.047,-.006,z,.026,.144,length/rows+.017,ridgePaint).rotation.x=-.045
   }
  }
  const gutterZ=ridgeZ+s*(run+.074),channel=group(p,0,lipY,gutterZ)
  obj(channel,gutter,0,0,0,w+.14,1,1,zinc)
  for(const d of [-1,1]){
   rod(channel,V(-w*.5-.07,0,d*.085),V(w*.5+.07,0,d*.085),.009,zinc)
   obj(channel,gutterEnd,d*(w/2+.065),0,0,.011,1,1,zinc)
  }
  for(let k=0;k<=rafters;k++){
   const x=(k/rafters-.5)*(bw+.38)
   obj(channel,gutter,x,0,0,.022,1.055,1.055,iron)
   box(channel,x,-.045,-s*.105,.028,.017,.089,iron)
  }
  for(const d of [-1,1]){
   const x=d*drain,z=ridgeZ+s*(run-.5+.132)
   post(p,x,lipY-.101,gutterZ,.061,.139,zinc)
   post(p,x,lipY-.095,gutterZ,.086,.057,zinc)
   rod(p,V(x,lipY-.143,gutterZ),V(x,lipY-.412,z),.055,zinc)
   for(const f of [.132,.855]){
    const c=V(x,lipY-.143,gutterZ).lerp(V(x,lipY-.412,z),f)
    rod(p,c.clone().add(V(0,.01,s*.015)),c.clone().sub(V(0,.01,s*.015)),.059,zinc)
   }
   post(p,x,(lipY-.354)*.5,z,.055,lipY-.354,zinc)
   post(p,x,.225,z,.063,.45,iron)
   post(p,x,.453,z,.069,.061,zinc)
   for(let y=.63;y<lipY-.34;y+=1.36){
    post(p,x,y,z,.061,.027,iron)
    box(p,x,y,z-s*.076,.029,.022,.118,iron)
   }
  }
 }
 const pieces=Math.ceil(w/.366)
 obj(p,ridgeSeal,0,peak+.004,ridgeZ,w+.18,1,1,0x432d24)
 for(let i=0;i<pieces;i++)obj(p,ridgeCap,w*((i+.5)/pieces-.5),peak+.011,ridgeZ,w/pieces+.015,1,1,ridgePaint)
 for(const s of [-1,1])obj(p,ridgeSeal,s*(w/2+.063),peak+.006,ridgeZ,.057,1.08,1.08,ridgePaint)
}
// The three palettes reuse both the actual openings and the placement
// geometry. Changing a finish never moves the mounts or cable terminals.
let lowFinishes
function residentialFinishes(low=false){
 const brick=neighborWalls[1].clone()
 brick.vertexColors=true;brick.color.setRGB(1.11,.98,.91)
 // Five bricks by fourteen courses on the scan. Use a nominal 25 cm
 // module including mortar and twelve courses per metre.
 brick.onBeforeCompile=shader=>{
  shader.vertexShader=shader.vertexShader.replace('#include <uv_vertex>',`
   #include <uv_vertex>
   vMapUv=uv*vec2(9.9/(5.*.25),5.56*12./14.);
   vBumpMapUv=vMapUv;
  `)
 }
 brick.customProgramCacheKey=()=> 'north-face'
 const boards=plaster.clone()
 boards.userData.boardStart=low?.33:3.038
 boards.color.setRGB(3.21,3.98,5.63)
 boards.onBeforeCompile=shader=>boardCladding(shader,wood.map,low)
 boards.customProgramCacheKey=()=> 'board-and-render-'+Number(low)
 sheltered(boards);sheltered(brick)
 const roof=(base,cool)=>{
  const m=base.clone()
  const original=base.onBeforeCompile.bind(base)
  m.onBeforeCompile=shader=>{
   original(shader)
   shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',`
    #include <map_fragment>
    float clay=dot(diffuseColor.rgb,vec3(.2126,.7152,.0722));
    diffuseColor.rgb=clay*${cool?'vec3(.445,.5,.59)':'vec3(.785,.548,.465)'};
   `)
  }
  m.customProgramCacheKey=()=> 'ridge-'+Number(base.vertexColors)+'-'+Number(cool)
  return m
 }
 const grey=shutters.clone();grey.color.setHex(0x42484a)
 const oak=shutters.clone();oak.color.setHex(0x71503c)
 return {klinker:new Map([[plaster,brick],[shutters,grey],[tile,roof(tile,true)],[ridgePaint,roof(ridgePaint,true)]]),
  holz:new Map([[plaster,boards],[shutters,oak],[tile,roof(tile,false)],[ridgePaint,roof(ridgePaint,false)]])}
}
// Cast stone surrounds, recessed oak linings and French balconies all stay
// inside the footprint reserved by wallObstacles(). The projecting handrail
// has a pair of steel returns into the masonry beside each window.
function dwellingWindow(parent,a,style){
 const {x,y,w,h,trim,guard,lit,entry}=a
 windowUnit(parent,a)
 if(!trim&&!guard&&!entry)return
 const g=group(parent,x,y,0),bottom=-h*.5,top=h*.5
 const classic=style==='townhouse',pair=style==='duplex'
 const reveal=classic||pair?framePVC:lit||style==='bungalow'?frontOak:anthracite
 if(trim){
  for(const s of [-1,1])box(g,s*(w*.5+.039),0,.017,.077,h+.019,.062,reveal)
  box(g,0,top+.044,.022,w+.187,.083,.086,reveal)
  box(g,0,bottom-.044,.023,w+.178,.076,.084,classic?gravel:reveal)
  if(classic){
   box(g,0,top+.095,.049,w+.21,.022,.111,paving)
   box(g,0,top+.048,.083,.142,.093,.037,gravel)
  }
  if(style==='bungalow'||style==='villa'){
   for(const s of [-1,1])box(g,s*w*.31,0,-.101,.031,h-.107,.047,anthracite)
   box(g,0,top-.045,.029,w,.1,.074,anthracite)
  }
 }
 if(entry){
  box(g,-.264,0,-.063,.493,h-.119,.036,frontOak)
  for(let i=0;i<5;i++)box(g,-.455+i*.092,0,-.043,.005,h-.161,.006,iron)
  post(g,-.139,-.04,.002,.013,.78,zinc)
  for(const v of [-.36,.28])rod(g,V(-.139,v,-.053),V(-.139,v,.003),.013,zinc)
  box(g,0,bottom+.025,-.014,w,.052,.283,iron)
 }
 if(!guard)return
 const reach=w/2+.065,cap=bottom+1.05
 for(const s of [-1,1]){
  for(const y of [bottom+.105,cap]){
   box(g,s*reach,y,.013,.066,.081,.034,iron)
   rod(g,V(s*reach,y,0),V(s*reach,y,.173),.018,anthracite)
  }
  post(g,s*reach,bottom+.584,.173,.018,.97,anthracite)
 }
 for(const y of [bottom+.105,cap])box(g,0,y,.173,reach*2+.054,.033,.04,anthracite)
 if(style==='villa'){
  for(let i=1;i<=5;i++)box(g,0,bottom+.091+i*.16,.173,reach*2,.021,.022,zinc)
 }else{
  const n=Math.ceil(reach*2/.117)
  for(let i=1;i<n;i++)box(g,reach*(i*2/n-1),bottom+.576,.173,.024,.923,.022,anthracite)
 }
 rod(g,V(-reach-.025,cap+.026,.173),V(reach+.025,cap+.026,.173),.018,lit?frontOak:zinc)
}
// Thin finishing pieces only. The wall plane, opening schedule, fasteners
// and the roof used for collision checks all retain the original datum.
function facadeDetails(parent,wx,eave,openings,style,finish){
 const trim=group(parent),{bw,extent}=wx
 const timber=style==='holz',brick=style==='klinker'
 const base=timber?(wx.style==='bungalow'?.33:3.038):.33
 const lining=frames[finish.frame]||(timber?frontOak:brick?lightSash:zinc)
 const masonry=paintSwatches.exterior[finish.exterior]
 const reveal=timber?frontOak:paint(masonry||0xdfd5c3)
 const frameHeader=brick&&!masonry
 const headBricks=[0x944837,0x904133,0x9d503d,0x854031].map(paint)
 for(const [side,yaw,x,z,width] of [
  ['wall',0,0,0,bw],['back',PI,0,-extent,bw],
  ['left',-PI/2,-bw/2,-extent/2,extent],['right',PI/2,bw/2,-extent/2,extent]
 ]){
  const face=group(trim,x,0,z);face.rotation.y=yaw
  if(!brick&&eave>base)for(const edge of [-1,1]){
   const strip=timber?.078:.034
   box(face,edge*(width-strip)/2,(base+eave)/2,.003,strip,eave-base,.012,reveal)
   if(timber)box(face,edge*(width/2-strip-.004),(base+eave)/2,.001,.008,eave-base,.005,0x372d24)
  }
  if(timber)box(face,0,base,.004,width,.026,.037,zinc)
  for(const {x,y,w,h,trim:surround} of openings[side]){
   const t=y+h/2
   // A narrow pressed return closes the sash behind the reveal. It never
   // projects past the installation face or covers the glass.
   for(const s of [-1,1])box(face,x+s*(w*.5-.0075),y,-.061,.015,h,.067,lining)
   box(face,x,t-.0075,-.061,w-.03,.015,.067,lining)
   if(surround)continue
   if(frameHeader&&t+.17<eave){
    // Soldier course above masonry openings with recessed mortar joints.
    const span=w+.112,n=Math.max(3,Math.round(span/.083))
    box(face,x,t+.083,.001,span,.166,.005,0xbfb5a8)
    for(let i=0;i<n;i++)box(face,x+span*((i+.5)/n-.5),t+.083,.004,span/n-.008,.151,.007,headBricks[(i*3+Math.floor(i/5))%4])
   }else{
    const casing=timber&&t>base?frontOak:lining
    box(face,x,t+.019,.004,w+.084,.038,.019,casing)
    for(const s of [-1,1])box(face,x+s*(w*.5+.017),y,.004,.034,h,.019,casing)
   }
  }
 }
 pack(trim)
 return trim
}
export function house(parent,spec,{free=false}={}){
 seed=866513
 const {id}=spec,wall=id==='wall'
 const wx=shellMetrics(spec)
 const {bw,w,dh,al,run,peak,extent,flat,flatY,style,deckY}=wx
 const terrace=id==='balcony'&&deckY<1,span=max(4.62,spec.width+.18)
 const p=group(parent)
 const eave=flat?dh:dh+.5*Math.tan(al)-.166/cos(al)
 box(p,0,.165,-extent/2-.16,bw+.05,.33,extent-.24,gravel)
 for(const s of [-1,1]){
  const half=bw/2
  box(p,s*(half+.734)/2,.165,-.13,half-.685,.33,.33,gravel)
  box(p,s*(half+.157),-.011,-extent/2,.296,.018,extent+.49,chips)
  box(p,s*(half+.319),-.011,-extent/2,.039,.022,extent+.49,paving)
 }
 box(p,0,-.011,-extent-.139,bw+.43,.019,.286,chips)
 // Garden-side paving is flush with the site datum, including the free yard.
 for(let row=0;row<3;row++)for(let col=-1;col<7;col++){
  const x=bw*.146-.687*(col-2.5)
  box(p,x,-.016,-extent-.623-row*.653,.676,.032,.64,(row+col)%5===0?gravel:paving)
 }

 shade(p,0,-.006,-extent/2,bw+3.1,extent+3.4,false,true)

 const openingsByFace=openings(spec,wx)
 const windows=openingsByFace.wall
 const second=windows.find(a=>a.entry)
 for(const a of windows)if(a.flowers)flowerBox(p,a.x,a.y-.808,1.28)
 const door=group(p)
 if(wall)door.scale.y=.91
 entry(door,id!=='balcony')
 facade(p,bw,eave,eave,[...windows,{x:0,y:1.329*door.scale.y,w:1.42,h:2.303*door.scale.y}])
 for(const opening of windows)dwellingWindow(p,opening,style)
 const rear=group(p,0,0,-extent);rear.rotation.y=PI
 const back=openingsByFace.back
 facade(rear,bw,eave,eave,back)
 for(const opening of back)dwellingWindow(rear,opening,style)
 for(const s of [-1,1]){
  const side=group(p,s*bw/2,0,-extent/2);side.rotation.y=s*PI/2
  const sideWindows=s<0?openingsByFace.left:openingsByFace.right
  if(flat){
   post(p,s*(bw/2-.13),dh*.5,.133,.066,dh,zinc)
   // A folded rainwater head below the soffit, with a cast-iron foot.
   const x=s*(bw/2-.13)
   box(p,x,dh-.102,.138,.152,.192,.171,iron)
   box(p,x,dh-.04,.138,.166,.057,.182,zinc)
   post(p,x,.146,.133,.073,.292,iron)
   post(p,x,.291,.133,.076,.044,zinc)
   for(let y=.4;y<dh-.11;y+=1.12){
    post(p,s*(bw/2-.13),y,.133,.073,.035,iron)
    box(p,s*(bw/2-.13),y,.049,.036,.024,.105,iron)
   }
  }
  facade(side,extent,eave,flat?eave:peak-.166/cos(al),sideWindows)
  for(const opening of sideWindows)windowUnit(side,opening)
 }
 if(flat){
  box(p,0,dh+.14,-extent/2,w,.28,extent+.68,iron)
  box(p,0,flatY-.018,-extent/2,w-.05,.024,extent+.6,roofCover)
  if(style==='villa'||style==='bungalow'||style==='apartment'){
   const trim=style==='bungalow'?darkFascia:lightFascia
   box(p,0,dh+.159,-extent/2,w+.038,.19,extent+.72,trim)
   box(p,0,dh+.04,-extent/2,w+.024,.036,extent+.705,zinc)
   // Return the folded fascia under the overhang. Its lower shadow joint
   // and the seams between sheets remain below the flat installation plane.
   box(p,0,dh+.016,-extent/2,w+.016,.023,extent+.695,anthracite)
   for(const s of [-1,1]){
    const count=Math.ceil(w/1.49),sides=Math.ceil(extent/1.49)
    for(let j=1;j<count;j++)
     box(p,w*(j/count-.5),dh+.16,-extent/2+s*(extent/2+.36),.022,.19,.018,zinc)
    for(let j=1;j<sides;j++)
     box(p,s*(w/2+.019),dh+.16,-extent*j/sides,.018,.19,.022,zinc)
   }
  }
  const sheets=Math.ceil(w/.984),rear=1-extent
  for(let i=0;i<sheets;i++){
   const x=w*(i/sheets-.5),length=w/sheets
   if(i)box(p,x,flatY-.005,-extent/2,.019,.004,extent+.59,0x353c3d)
   for(let z=(-.5*extent)+(i%3-1)*1.51;z<.24;z+=4.53)
    box(p,x+length/2,flatY-.005,z,length,.003,.017,0x424746)
  }
  for(const s of [-1,1]){
   box(p,s*(w/2-.05),flatY+.13,-extent/2,.095,.33,extent+.65,alu)
   box(p,s*(w/2-.05),flatY+.30,-extent/2,.167,.031,extent+.71,iron)
   box(p,0,flatY+.024,-extent/2+s*(extent/2+.299),w,.099,.085,alu)
   box(p,0,flatY+.072,-extent/2+s*(extent/2+.303),w+.054,.024,.138,zinc)
   box(p,s*(w/2-.124),flatY+.011,-extent/2,.115,.084,extent+.59,0x464d4e).rotation.z=s*.74
   for(let j=1;j<5;j++){
    box(p,s*(w/2-.05),flatY+.302,-extent*(j/5),.173,.037,.039,zinc)
    box(p,w*(j/5-.5),flatY+.071,-extent/2+s*(extent/2+.303),.048,.036,.148,iron)
   }
  }
  // Keep the skylight and vents entirely inside the extra strip behind the play area.
  if(!free)roofFixture(group(p,-bw*.37,flatY,rear),'skylight',0)
  if(!free)for(const dx of [.22,.265]){
   const x=bw*dx
   post(p,x,flatY+.03,rear,.164,.063,iron)
   post(p,x,flatY+.203,rear,.087,.355,alu)
   post(p,x,flatY+.336,rear,.114,.065,dark)
   post(p,x,flatY+.38,rear,.126,.024,iron)
  }
 }else{
 tiledRoof(p,bw,w,dh,run,al,peak)
 if(!free)roofFixture(group(p,-bw*.355,peak-.8*Math.tan(al),.5-run-.8),'chimney',-al)
 }
 // Entry steps, limestone pavers and planter
 if(!terrace)for(let i=0;i<3;i++){
  box(p,0,.094-i*.023,.268+i*.318,2.01,.196-i*.072,.446,gravel)
  box(p,0,.213-i*.06,.275+i*.318,2.045,.047,.449,paving)
 }
 box(p,0,.121,-.046,1.49,.227,.232,paving)
 if(!terrace){
  box(p,0,.238,.319,.847,.008,.308,0x4f4131)
  for(let i=0;i<10;i++)box(p,0,.243,.19+i*.029,.827,.005,.008,0x8e704f)
 }else{
  box(p,-span/2-.27,.047,.74,.4,.094,1.215,gravel)
  box(p,-span/2-.27,.112,.74,.41,.039,1.231,paving)
 }
 if(second){
  for(let i=0;i<2;i++){
   box(p,second.x,.049*(2-i),.247+i*.395,1.58,.098*(2-i),.413,gravel)
   box(p,second.x,.095*(2-i)+.021,.247+i*.395,1.601,.043,.423,paving)
  }
 }
 gardenPath(p,id==='garden',second)
 const planting=group(p)
 for(const side of [-1,1]){
  const inner=terrace?span*.5+(side<0?.59:.21):1.144
  const end=side>0&&second?second.x-.86:bw/2
  const x=side*(end+inner)/2,length=end-inner
  if(length<.29)continue
  box(p,x,.006,.43,length,.046,.83,soil)
  box(p,x,.026,.876,length,.058,.059,gravel)
  for(const s of [-1,1])box(p,x+s*(length*.5-.026),.025,.429,.052,.059,.835,gravel)
  for(let j=0;j<12;j++){
   const dx=side*(inner+.101+j*(length-.16)/11)
   const z=.49+.131*sin(j*2.39)
   // Low ground cover fills the service gap. It shares the clearance
   // transform of the other plants when a floor unit is actually present.
   if(abs(abs(dx)-1.67)<.29){
    for(let i=0;i<4;i++)obj(planting,tuft,dx+.144*cos(i*2.39),.016,z+.131*sin(i*2.39),
     .243,.116,.231,grassBlade).rotation.y=i
    continue
   }
   const atEnd=j===0||j>9,h=.198+.10*random()+.038*sin(dx*4.4)+(atEnd?.07:0)
   shrub(planting,dx,.028,z,atEnd?.493:.438,h,.431)
   if((j+side)%3===0)continue
   const hue=blooms[j%4===0?0:style==='duplex'?4:style==='bungalow'?2:side>0?1:2]
   for(let i=0;i<5;i++){
    const rx=dx+.157*sin(i*2.39),rz=z+.171*cos(i*2.07),ry=h+.036+random()*min(.148,.468-h)
    rod(planting,V(dx,.039,z),V(rx,ry,rz),.003,0x637039,branch)
    const petal=obj(planting,flower,rx,ry,rz,.079,.091,.079,hue)
    petal.rotation.set(.57+.6*random(),.47*random(),.42*sin(i*j))
    obj(planting,pollen,rx,ry+.003,rz,.018,1,.018,0xf5ae34).quaternion.copy(petal.quaternion)
   }
  }
 }
 if(!free&&!terrace)for(let x of [-4.26,4.22,-1.63]){
  const pot=group(p,x,0,1.18)
  shade(p,x,-.002,1.18,1.08,.94)
  obj(pot,planter,0,.28,0,.62,.56,.62,0xa95a38)
  post(pot,0,.537,0,.323,.082,0xb66040)
  post(pot,0,.578,0,.291,.009,0x362b21)
  post(pot,0,.473,0,.297,.012,0x87432c)
  post(pot,0,.036,0,.23,.057,0x87432c)
  shrub(pot,0,.56,0,.62,.59,.62)
 }
 // Keep the decorative border clear of ground-level appliances. Update
 // only affected instances when equipment changes, preserving the batches
 // and leaving user-placed plants and their simulated shadows untouched.
 const plants=new Set(planting.children),border=[]
 pack(p,true,(mesh,items)=>{
  const rows=[],a=mesh.instanceMatrix.array
  for(let i=0;i<items.length;i++)if(plants.has(items[i])){
   const j=i*16
   rows.push({j,x:a[j+12],ys:[a[j+1],a[j+5],a[j+9],a[j+13]],short:false})
  }
  if(rows.length)border.push({mesh,rows})
 })
 plants.clear()
 function clearBorder(pose){
  const c=pose?.center,low=c&&c.y-pose.size.height*.5<.57&&c.z>-.06&&c.z<1.38
  const radius=low?pose.size.width*.5+.52:0
  for(const {mesh,rows} of border){
   const a=mesh.instanceMatrix.array
   let dirty=false
   for(const row of rows){
    const short=!!low&&abs(row.x-c.x)<radius
    if(short===row.short)continue
    dirty=true;row.short=short
    for(let i=0;i<4;i++)a[row.j+1+i*4]=row.ys[i]*(short?.21:1)
   }
   if(dirty)mesh.instanceMatrix.needsUpdate=true
  }
 }
 const surfaces=[]
 const materials=style==='bungalow'?lowFinishes:finishes
 const editable=new Set([...materials.klinker.keys(),roofCover,lightSash,darkSash,lightFascia,darkFascia])
 if(free||spec.houseType)p.traverse(o=>{if(o.isMesh&&editable.has(o.material))surfaces.push([o,o.material])})
 let last='',detailing=null
 function cladding(style='putz',custom=spec.houseDesign?.finish){
  const finish=exteriorFinish(custom)
  const key=[style,finish?.exterior,finish?.roof,finish?.frame].join('|')
  if(key===last)return
  const swap=style==='klinker'||style==='holz'?materials[style]:null
  const roofPalette=roofs[finish?.roof]
  for(const [mesh,base] of surfaces){
   let next=swap?.get(base)||base
   if(base===plaster)next=paintedWall(next,style,finish)
   else if(roofPalette?.has(base))next=roofPalette.get(base)
   else if(roofPalette&&(base===lightFascia||base===darkFascia))next=paint(paintSwatches.roof[finish.roof])
   else if(finish?.frame&&(base===lightSash||base===darkSash))next=frames[finish.frame]
   mesh.material=next
  }
  if(detailing){clean(detailing);detailing.removeFromParent();detailing=null}
  if(finish||style!==houseType(spec).finish)detailing=facadeDetails(p,wx,eave,openingsByFace,style,finish||{})
  last=key
 }
 cladding(spec.facade)
 return {p,...wx,cladding,clearBorder}
}
const planter=new T.CylinderGeometry(.50,.355,1,28)

// Supplemental detailing for the original balcony in world.js. Keep the
// playable floor, handrail and both panel mounting faces clear.
export function balconyDetail(parent,p,span,railY){
 if(p.id!=='balcony')return
 const {deckY}=shellMetrics(p)
 const front=group(parent,0,deckY-3,0),half=span*.5
 const length=span+.205
 box(front,0,2.978,2.059,length,.034,.052,zinc)
 box(front,0,2.953,2.078,length,.028,.012,iron)
 for(let row=0;row<3;row++){
  box(front,0,2.913-.069*row,2.061,.061,length-.014,.027,frontOak).rotation.z=PI/2
 }
 if(deckY<1)return
 box(front,0,2.695,1.77,span+.139,.163,.161,wood)
 const count=Math.ceil(span/.72)
 for(let i=0;i<=count;i++){
  const x=span*(i/count-.5)
  box(front,x,2.727,1.03,.099,.111,1.855,frontOak)
  for(const y of [2.91,2.776])rod(front,V(x,y,2.073),V(x,y,2.084),.009,zinc)
 }
 for(const side of [-1,1]){
  const x=side*half
  box(parent,x,.04,1.77,.294,.098,.292,gravel)
  box(parent,x,.101,1.77,.251,.023,.228,zinc)
  box(parent,x,.195,1.77,.173,.187,.178,iron)
  for(const dz of [1.681,1.862]){
   for(const y of [.155,.232])rod(parent,V(x,y,dz-.012),V(x,y,dz+.012),.018,alu)
  }
  box(front,x-.314*side,2.407,1.77,.111,.861,.118,frontOak).rotation.z=side*PI/4
  box(front,x,2.408,1.436,.112,.862,.114,frontOak).rotation.x=-PI/4
  box(front,x,2.186,1.77,.174,.143,.177,iron)
  box(front,x,2.687,1.77,.177,.167,.178,zinc)
  for(const y of [2.185,2.658,2.72])rod(front,V(x,y,1.851),V(x,y,1.873),.018,alu)
  box(front,x+side*.095,2.98,1.014,.028,.03,2.103,zinc)
 }
}

export function litWindows(amount){
 foliageLight(amount)
 sconce.emissiveIntensity=amount*2.4
 porchGlow.opacity=amount*.93
 for(const [i,pane] of windowGlass.entries()){
  pane.emissive.setHex(i===1?0xffba6e:0xffd99a)
  pane.emissiveIntensity=[.07,1.84,.35,1.11,1.22][i]*amount
 }
}
