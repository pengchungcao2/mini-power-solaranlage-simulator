// Lightweight architectural layer for the comparison views. Reuses the same
// scan textures, botanical geometry, house presets and appliances as the game.
import * as T from 'three'
import {group,box,soft,ball,rod,post,mat,rad,V} from './art.js'
import {arboretum,plant,hedgeSpray} from './botany.js'
import {houseType} from './house-types.js'
import {asphalt} from './street.js'
import {exteriorFinish,paintedWall,paintedRoof,paintSwatches,boardCladding} from './house-exterior.js'
import {furniture} from './room-plan.js'
import {applianceModel} from './appliance-models.js'
import wallScan from '../public/art-beige_wall_002.jpg'
import gravelScan from '../public/bau-granular.jpg'
import meadowScan from '../public/art-leafy_grass.jpg'
import timberScan from '../public/wood.jpg'
import brickScan from '../public/bau-brick.jpg'

const {min,max,abs,cos,sin,PI}=Math, clamp=T.MathUtils.clamp
const sides=[-1,1]
const ivory=0xefe9dc,graphite=0x394244,zinc=0x889393,steel=0x65727a
const dark=0x19262b,pine=0x46594d,oak=0xa57452,linen=0xe0d4be
const solids=mat(0xffffff,{roughness:.71})
const decal=new T.PlaneGeometry()
const pickBox=new T.BoxGeometry()
const pickOnly=new T.MeshBasicMaterial({visible:false,side:T.DoubleSide})
const gableGeometry=new T.BufferGeometry()
gableGeometry.setAttribute('position',new T.Float32BufferAttribute([-.5,0,0,.5,0,0,0,1,0],3))
gableGeometry.setAttribute('uv',new T.Float32BufferAttribute([0,0,1,0,.5,1],2))
gableGeometry.computeVertexNormals()
const gleam=mat(0x456577,{roughness:.25,metalness:.29})
let finishes
// Group repeated shapes even when their paint differs. Only plain paint uses
// the common neutral material; maps, cutouts and lamps keep their own shaders.
export function batch(parent){
 parent.updateWorldMatrix(true,true)
 const inverse=parent.matrixWorld.clone().invert(),bins=new Map(),tmp=new T.Matrix4()
 parent.traverse(o=>{
  if(!o.isMesh||o.isInstancedMesh||!o.visible)return
  const m=o.material
  const plain=m?.isMeshStandardMaterial&&!m.map&&m.roughness===.72&&!m.emissive.getHex()&&!m.transparent&&!m.vertexColors
  const selected=plain?solids:m,key=o.geometry.id+'/'+selected.id+'/'+Number(o.castShadow)
  if(!bins.has(key))bins.set(key,{selected,list:[],plain})
  bins.get(key).list.push(o)
 })
 parent.clear()
 for(const {selected,list,plain} of bins.values()){
  const first=list[0],mesh=new T.InstancedMesh(first.geometry,selected,list.length)
  mesh.castShadow=first.castShadow;mesh.receiveShadow=first.receiveShadow
  for(let i=0;i<list.length;i++){
   const obj=list[i]
   mesh.setMatrixAt(i,tmp.multiplyMatrices(inverse,obj.matrixWorld))
   if(plain)mesh.setColorAt(i,obj.material.color)
  }
  parent.add(mesh)
 }
}
function load(url,repeat=[1,1],data=false){
 if(typeof document==='undefined')return null
 const tex=new T.TextureLoader().load(url)
 if(!data)tex.colorSpace=T.SRGBColorSpace
 tex.wrapS=tex.wrapT=T.RepeatWrapping
 tex.repeat.set(...repeat);tex.anisotropy=4
 return tex
}
function canvas(size,paint,height=size){
 if(typeof document==='undefined')return null
 const c=document.createElement('canvas');c.width=size;c.height=height
 const g=c.getContext('2d')
 paint(g,size)
 const map=new T.CanvasTexture(c)
 map.colorSpace=T.SRGBColorSpace
 map.wrapS=map.wrapT=T.RepeatWrapping;map.anisotropy=4
 return map
}
// These fields are baked once and shared by every plot. A local seed keeps
// the same seams, curtains and planting after a swap or a saved-file reload.
function samples(seed){
 return ()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296)
}
// One 16 x 12 swatch of overlapping red pans. The normal follows the rolled
// water channels and the lower lip. The actual roof and hook datum stay flat.
function clay(){
 if(typeof document==='undefined')return {}
 const n=768,rand=samples(37),width=n/16,height=n/12
 const rgb=new Uint8ClampedArray(n*n*4),norm=new Uint8ClampedArray(n*n*4)
 const mix=Array.from({length:192},()=>[.91+.18*rand(),.945+.11*rand(),rand()])
 const rise=u=>.016*cos(4*PI*u)+.004*cos(8*PI*u+.25)
 for(let row=0;row<height;row++)for(let col=0;col<width;col++){
  const u=(col+.5)/width,v=(row+.5)/height
  const bevel=clamp((v-.926)*15,0,1),lap=clamp((.143-v)*7,0,1)
  const seam=(u<.036?.72:1)*(v<.032?.64:1)
  const occ=seam*(.92+.137*cos(4*PI*u)+.038*sin(8*PI*u))*(1-.42*lap+.082*bevel)
  const nx=(rise(u-.011)-rise(u+.011))/.0066,ny=.057-.92*bevel
  const f=127/Math.hypot(nx,ny,1)
  for(let t=0;t<mix.length;t++){
   const [tone,warm,spot]=mix[t],x=t%16*width+col,y=Math.floor(t/16)*height+row,i=(y*n+x)*4
   const grain=(rand()-.5)*.064,patina=.022*sin(.14*x+.072*y)+.027*cos(.031*x-.154*y+spot)
   const a=tone*occ*(1+grain+patina)
   rgb[i]=158*a;rgb[i+1]=76*a*warm;rgb[i+2]=53*a*warm;rgb[i+3]=255
   norm[i]=128+nx*f;norm[i+1]=128+ny*f;norm[i+2]=128+f;norm[i+3]=255
  }
 }
 const texture=data=>canvas(n,g=>g.putImageData(new ImageData(data,n,n),0,0))
 const map=texture(rgb),normalMap=texture(norm)
 normalMap.colorSpace=T.NoColorSpace
 return {map,normalMap,normalScale:new T.Vector2(.94,.82)}
}
// Project scans in metres, including the gable and separate paving stones.
// Instance dimensions also keep the courses legible on unusually wide roofs.
function metric(material,span,roof=false){
 material.customProgramCacheKey=()=>'estate-metric-'+span.join('-')+'-'+roof
 material.onBeforeCompile=shader=>{
  const coord=roof?`
   vec2 courses=max(vec2(1.),floor(vec2(length(frame[0]),length(frame[2]))/vec2(.30,.336)+.5));
   vec2 sampleUV=vec2(uv.x,frame[2].y>0.?1.-uv.y:uv.y)*courses/vec2(16.,12.);
  `:`
   vec3 point=(frame*vec4(position,1.)).xyz;
   vec3 axis=abs(normalize(mat3(frame)*normal));
   vec2 sampleUV=(axis.y>.7 ? point.xz : vec2(axis.x>.7?point.z:point.x,point.y))/vec2(`+span.join(',')+`);
  `
  shader.vertexShader=shader.vertexShader.replace('#include <uv_vertex>',`
   #include <uv_vertex>
   mat4 frame=modelMatrix;
   #ifdef USE_INSTANCING
    frame*=instanceMatrix;
   #endif
  `+coord+`
   vMapUv=sampleUV;
   #ifdef USE_BUMPMAP
    vBumpMapUv=sampleUV;
   #endif
   #ifdef USE_NORMALMAP
    vNormalMapUv=sampleUV;
   #endif
  `)
 }
 return material
}
// A layered belt of deciduous trees, shared with the window reflection.
// It is entirely outside the test plot and contributes no shadow or geometry
// to the energy calculation. The side fences are omitted in free surroundings.
const landscaped=plan=>plan.street!==false&&plan.fences?.some(f=>abs(f.yaw)>65)
const farRing=new T.CylinderGeometry(1,1,1,80,1,true)
function grove(){
 return canvas(3072,(g,w)=>{
  const rand=samples(130),h=336,image=g.createImageData(w,h),pixels=image.data
  const noise=Float32Array.from({length:65536},()=>rand()-.5)
  // Cluster fine leaves around a few sunlit branches. Keep the edges broken
  // at several scales even when the horizon is magnified by the camera.
  function branch(x,y,r,light,warm,haze){
   const size=Math.ceil(r*1.24),depth=.86+rand()*.37
   x=Math.round(x);y=Math.round(y)
   for(let j=-size;j<=size;j++){
    const py=y+j
    if(py<0||py>=h)continue
    const v=j/r,dy=v*v*depth
    for(let k=-size;k<=size;k++){
     const px=(x+k+w)%w,u=k/r,d=dy+u*u
     if(d>1.5)continue
     const grain=noise[(px+py*347)&65535]+.68*noise[((px>>1)+(py>>1)*137)&65535]+.51*noise[((px>>2)+(py>>2)*53)&65535]
     if(d>.88+.76*grain)continue
     const i=4*(py*w+px)
     const sun=max(0,.63-.42*v-.24*u-.31*d+grain*.54)*light
     pixels[i]=26+warm*sun*87+haze*39
     pixels[i+1]=44+sun*97+haze*33
     pixels[i+2]=32+(1.65-warm)*sun*55+haze*56
     pixels[i+3]=255
    }
   }
  }
  // Understorey and trunks still read through the gaps between crowns.
  for(let x=0;x<w;x++){
   const y0=Math.floor(199+19*sin(.047*x)+14*cos(.014*x)+rand()*13)
   for(let y=y0;y<h;y++){
    const i=(y*w+x)*4,shade=18*rand()+15*cos(.066*x+.05*y)
    pixels[i]=47+shade;pixels[i+1]=65+shade;pixels[i+2]=45+shade;pixels[i+3]=255
   }
  }
  for(let layer=0;layer<4;layer++){
   for(let x=0;x<w;x+=21+rand()*34){
    const tree=(133+rand()*111+36*sin(6*PI*x/w)+23*cos(38*PI*x/w))*[1,.74,.43,.2][layer]
    const radius=tree*(.15+.093*rand()),warm=.68+.52*rand(),light=.55+.47*rand()
    if(layer<3)for(let y=Math.floor(h-tree+radius);y<h-4;y++){
     const px=Math.floor(x+.005*(h-y)*sin(.3*x)+sin(y*.042))
     for(let i=0;i<4;i++){
      const offset=4*(w*y+(w+px+i)%w)
      const tone=42+rand()*12+(i===0?19:0)
      pixels[offset]=tone;pixels[offset+1]=tone*.89;pixels[offset+2]=tone*.74;pixels[offset+3]=255
     }
    }
    for(let i=0;i<30;i++){
     const a=6.28*rand(),d=radius*rand(),dx=cos(a)*d,dy=sin(a)*d
     branch(x+dx,h-tree+radius*1.27+dy*1.26,radius*(.17+.28*rand()),
       light*(.93-.29*dy/radius-.23*dx/radius),warm,.84-layer*.24)
    }
   }
  }
  for(let i=0;i<1420;i++)branch(w*rand(),h-6-rand()*64,8+rand()*24,.38+rand()*.45,1,.08)
  g.putImageData(image,0,0)
 },336)
}
function roomAtlas(){
 return canvas(768,(g,n)=>{
  const rand=samples(945),p=n/3
  for(let i=0;i<9;i++){
   g.save();g.translate((i%3)*p,Math.floor(i/3)*p)
   g.beginPath();g.rect(0,0,p,p);g.clip()
   const shade=g.createLinearGradient(0,0,0,p)
   shade.addColorStop(0,'#383835');shade.addColorStop(.46,'#736b5b');shade.addColorStop(1,'#302c29')
   g.fillStyle=shade;g.fillRect(0,0,p,p)
   const x=-12+rand()*165
   g.fillStyle='#4b4945';g.fillRect(x,57,61,144)
   g.fillStyle=i%2?'#807d71':'#6f685c';g.fillRect(x+4,62,54,93)
   g.fillStyle='#635d52';g.fillRect(x+29,58,4,103)
   g.fillStyle='#433d37';g.fillRect(0,163,256,54)
   g.fillStyle='#706254';g.fillRect(0,161,256,4)
   for(let j=0;j<7;j++){
    const height=11+rand()*19
    g.fillStyle=['#585c51','#786f62','#4d5250'][j%3]
    g.fillRect(x+11+5*j,161-height,4,height)
   }
   if(i%3!==0){
    const centre=x>73?86:163,glow=g.createRadialGradient(centre,106,5,centre,106,74)
    glow.addColorStop(0,'#f8ce90bc');glow.addColorStop(1,'#e1ba7d00')
    g.fillStyle=glow;g.fillRect(centre-74,32,148,148)
    g.fillStyle='#2e3031';g.fillRect(centre-1,0,2,85)
    g.beginPath();g.ellipse(centre,89,16,11,0,0,2*PI)
    g.fillStyle='#ebdbc4';g.fill()
   }
   if(i%3!==1){
    const k=65+rand()*130
    g.fillStyle='#a57554';g.fillRect(k-10,187,20,20)
    for(let j=0;j<19;j++){
     const u=(rand()-.5)*44
     g.fillStyle=j%2?'#576144':'#394633'
     g.beginPath();g.ellipse(k+u,177-rand()*27+abs(u)*.6,4,16,u*.055,0,PI*2);g.fill()
    }
   }
   const left=34+rand()*71,right=36+rand()*63
   for(let u=0;u<p;u++){
    const edge=min(u,p-u)
    if(u<left||u>p-right){
     const fold=.51+.19*cos(u*.351+.94*sin(u*.091+i))+.073*sin(u*.111)+.038*rand()
     g.fillStyle='rgba(237,226,209,'+fold+')';g.fillRect(u,0,1,p)
    }
    g.fillStyle='rgba(28,21,17,'+(.82*clamp(1-edge/36,0,1))+')';g.fillRect(u,0,1,p)
   }
   if(i%3===2){
    const length=i===5?91:48
    g.fillStyle='#b8aa97';g.fillRect(0,0,p,length)
    g.fillStyle='#635951';for(let j=0;j<length;j+=4)g.fillRect(0,j,p,1)
   }
   const head=g.createLinearGradient(0,0,0,p)
   head.addColorStop(0,'#11191dec');head.addColorStop(.28,'#121a200f')
   head.addColorStop(.75,'#22181421');head.addColorStop(1,'#2c211cd6')
   g.fillStyle=head;g.fillRect(0,0,p,p)
   g.restore()
  }
 })
}
// The curtain shifts behind the casement as the eye moves. The exterior
// reflection follows the viewing ray instead of being painted on every pane.
function glazing(map,trees,tint){
 const m=mat(0xc0c0c0,{map,roughness:.27,metalness:.1,emissive:tint,emissiveMap:map})
 m.userData.weatherSkip=true
 m.customProgramCacheKey=()=>trees?'estate-pane-trees':'estate-pane-open'
 m.onBeforeCompile=shader=>{
  shader.vertexShader='varying vec4 outlook;\n'+shader.vertexShader.replace('#include <project_vertex>',`
   #include <project_vertex>
   mat4 casement=modelMatrix;
   #ifdef USE_INSTANCING
    casement*=instanceMatrix;
   #endif
   vec3 ray=normalize(cameraPosition-(casement*vec4(position,1.)).xyz);
   vec3 front=normalize(casement[2].xyz);
   outlook=vec4(reflect(-ray,front),(casement*vec4(position,1.)).y);
   vec2 side=vec2(dot(ray,normalize(casement[0].xyz)),dot(ray,normalize(casement[1].xyz)));
   vec2 shift=side/max(.39,abs(dot(front,ray)));
   float id=floor(9.*fract(sin(dot(casement[3].xyz,vec3(3.41,12.79,4.93)))*142.3));
   vec2 room=vec2(mod(id,3.),floor(id/3.));
   vMapUv=(room+clamp(.10+.8*uv-shift*.109,.014,.986))/3.;
   vEmissiveMapUv=vMapUv;
  `)
  if(trees)shader.uniforms.treeLine={value:trees}
  const forest=trees?`
   vec4 belt=texture2D(treeLine,vec2(.5+atan(heading.x,heading.z)*.159155,clamp(.015+elevation*2.48,.002,.998)));
   outside=mix(outside,belt.rgb*1.04+vec3(.039,.071,.104),belt.a*smoothstep(-.052,.008,elevation));
  `:''
  shader.fragmentShader='varying vec4 outlook;\n'+(trees?'uniform sampler2D treeLine;\n':'')+shader.fragmentShader.replace('#include <opaque_fragment>',`
   vec3 heading=normalize(outlook.xyz);
   float elevation=heading.y+outlook.w/36.;
   float fresnel=.154+.63*pow(1.-saturate(dot(normal,normalize(vViewPosition))),4.);
   vec3 sky=mix(vec3(.77,.85,.86),vec3(.23,.44,.74),smoothstep(.0,.74,heading.y));
   vec3 outside=mix(vec3(.064,.12,.157),sky,smoothstep(-.23,.23,elevation));
  `+forest+`
   float daylight=clamp(length(irradiance)*.36,.1,1.);
   outgoingLight=outgoingLight*vec3(.66,.79,.84)*(1.-fresnel)+outside*fresnel*daylight;
   #include <opaque_fragment>
  `)
 }
 return m
}
function complete(){
 if(finishes)return finishes
 const wall=load(wallScan),stone=load(gravelScan)
 const shadow=canvas(96,(g,n)=>{
   const a=g.createRadialGradient(n/2,n/2,1,n/2,n/2,n/2)
   a.addColorStop(0,'rgba(26,21,17,.63)');a.addColorStop(.51,'rgba(26,21,17,.34)');a.addColorStop(1,'rgba(26,21,17,0)')
   g.fillStyle=a;g.fillRect(0,0,n,n)
 })
 const edge=canvas(128,(g,n)=>{
  const image=g.createImageData(n,n)
  for(let i=0;i<n*n;i++){
   const x=abs((i%n-63.5)/64),y=abs((Math.floor(i/n)-63.5)/64)
   const f=clamp((1-(x**10+y**10)**.1)*5,0,1)
   image.data.set([30,22,17,144*f*f],i*4)
  }
  g.putImageData(image,0,0)
 })
 const woods=grove(),panes=roomAtlas()
 if(woods)woods.wrapT=T.ClampToEdgeWrapping
 const belt=new T.MeshLambertMaterial({map:woods,side:T.BackSide,alphaTest:.49})
 belt.userData.weatherSkip=true
 const wallMat=(color,map,span,bumpScale)=>metric(mat(color,{map,bumpMap:map,bumpScale,roughness:.9}),span)
 const timber=load(timberScan)
 function weatherboards(low){
  const m=wallMat(new T.Color(3.21,3.98,5.63),wall,[2.5,2.5],.002)
  const metric=m.onBeforeCompile
  m.onBeforeCompile=shader=>{metric(shader);boardCladding(shader,timber,low,true)}
  m.customProgramCacheKey=()=>'estate-boards-'+Number(low)
  return m
 }
 const lawn=mat(0x9aca9b,{map:load(meadowScan,[57,56]),roughness:.97})
 lawn.userData.permeable=true
 lawn.onBeforeCompile=shader=>{
  shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',`
   vec2 lawnUV=vMapUv-vec2(28.5);
   vec2 fieldSample=texture2D(map,lawnUV*.071).rg;
   vec3 base=texture2D(map,lawnUV+.15*fieldSample).rgb;
   vec3 coat=texture2D(map,mat2(.77,.49,-.49,.77)*lawnUV-fieldSample*.2).rgb;
   float strip=sin(10.*lawnUV.x+.22*sin(lawnUV.y)+.65*fieldSample.x);
   float nap=(.90+.7*fieldSample.x+.067*strip);
   diffuseColor.rgb*=mix(base,coat,.28+fieldSample.y)*nap;
  `)
 }
 const mulch=wallMat(0xaf967d,stone,[1.22,1.14],.006)
 mulch.userData.permeable=true
 const leaves=typeof document==='undefined'?[]:arboretum(load)
 finishes={
  shadow:new T.MeshBasicMaterial({map:shadow,transparent:true,opacity:.83,depthWrite:false,toneMapped:false}),
  reveal:new T.MeshBasicMaterial({map:edge,transparent:true,opacity:.69,depthWrite:false,toneMapped:false}),
  putz:wallMat(new T.Color(2.83,3.55,4.52),wall,[2.85,2.85],.0039),
  klinker:wallMat(new T.Color(1.11,.98,.91),load(brickScan),[1.25,14/12],.006),
  holz:weatherboards(false),lowBoards:weatherboards(true),
  stone:wallMat(new T.Color(1.19,1.28,1.38),stone,[2.1,2.1],.004),
  paving:wallMat(new T.Color(1.61,1.81,2.01),stone,[1.5,1.5],.002),
  roofing:wallMat(0x8e9ba8,stone,[2.1,2.1],.003),
  tiles:metric(mat(0xfffaf8,{...clay(),roughness:.79}),[],true),
  pane:glazing(panes,null,0),panes,woods,belt,lawn,mulch,leaves,road:asphalt(stone)
 }
 for(const [name,color] of Object.entries({putz:0xe9e1d3,klinker:0xaf5944,holz:0xaf7850,lowBoards:0xaf7850,tiles:0xaa5033}))
  finishes[name].userData.finishColor=color
 finishes.roofing.userData.flatRoof=true
 return finishes
}
export function contact(parent,x,y,z,w,d){
 if(typeof document==='undefined')return
 const mesh=new T.Mesh(decal,complete().shadow)
 mesh.position.set(x,y,z);mesh.scale.set(w,d,1);mesh.rotation.x=-PI/2
 parent.add(mesh)
}
// Flower spikes inside the existing bed. One shared, double-sided mesh with
// baked colours, no additional shadow pass, physics shapes or pick targets.
const salvia=(()=>{
 const pos=[],rgb=[],rand=samples(764)
 function spike(x,y,z,dx,h,dz,r,c){
  const u=r*cos(y+z*13),v=r*sin(y+z*13)
  pos.push(x-u,y,z-v,x+u,y,z+v,x+dx,y+h,z+dz)
  rgb.push(...c,...c,...c.map(k=>k*1.73))
 }
 for(let i=0;i<42;i++){
  const a=rand()*PI*2,r=rand()*.10,x=r*cos(a),z=r*sin(a),h=.14+rand()*.18
  spike(x,0,z,x*.55,h,z*.55,.014,[.077,.16,.043])
  if(i%2)spike(x*1.32,h*.8,z*1.32,x*.31,.115,z*.31,.016,[.44,.25,.68])
 }
 const geometry=new T.BufferGeometry()
 geometry.setAttribute('position',new T.Float32BufferAttribute(pos,3))
 geometry.setAttribute('color',new T.Float32BufferAttribute(rgb,3))
 geometry.computeVertexNormals()
 const paint=mat(0xffffff,{side:T.DoubleSide,vertexColors:true,roughness:.89})
 paint.userData.permeable=true
 // The optional weather material supplies both LAB_PERMEABLE and uLabStorm.
 // In dry scenes this has no dependency on the precipitation shader.
 paint.onBeforeCompile=shader=>{
  shader.fragmentShader=shader.fragmentShader.replace('#include <clipping_planes_fragment>',`
   #include <clipping_planes_fragment>
   #ifdef LAB_PERMEABLE
    if(uLabStorm.x>.16)discard;
   #endif
  `)
 }
 return {geometry,paint}
})()
function shrub(parent,x,y,z,w,h,d){
 const F=complete()
 // Real cutout sprays are camera-independent and keep the open silhouette.
 if(!F.leaves.length)return
 for(let i=0;i<5;i++){
  const phi=i*2.39+x*11
  const o=new T.Mesh(hedgeSpray,F.leaves[i%3])
  o.scale.set(w*.69,h*(.92+.19*cos(phi)),d*.69)
  o.position.set(x+cos(phi)*w*.19,y+h*.38,z+sin(phi)*d*.19)
  o.rotation.y=phi;o.castShadow=o.receiveShadow=true;parent.add(o)
 }
 for(const s of sides){
  const herb=new T.Mesh(salvia.geometry,salvia.paint)
  herb.position.set(x+w*.33*s,y,.191)
  herb.rotation.y=7*x+s;herb.scale.y=.74+.25*cos(45*x+s)
  herb.receiveShadow=true;parent.add(herb)
 }
}
function pane(parent,x,y,z,w,h,paint,flags={}){
 const {door,trim=ivory,shutter=false,guard=false,blade=pine}=flags
 const g=group(parent,x,y,z),edge=.073
 const shadow=new T.Mesh(decal,complete().reveal)
 shadow.scale.set(w+.54,h+.49,1);shadow.position.set(0,-.038,.004)
 g.add(shadow)
 box(g,0,0,.015,w+.155,h+.14,.053,0x897f71)
 box(g,0,0,.041,w+.094,h+.079,.034,dark)
 box(g,0,0,.066,w,h,.029,paint)
 for(const s of sides){
  box(g,0,s*(h-edge)/2,.098,w+edge,edge,.077,trim)
  box(g,s*w/2,0,.1,edge,h,.079,trim)
  box(g,s*(w/2-.046),0,.085,.014,h-.108,.012,dark)
  box(g,0,s*(h/2-.08),.085,w-.102,.013,.012,dark)
  if(shutter){
   const dx=s*w*.711
   box(g,dx,0,.056,w*.37,h+.012,.071,blade)
   for(let k=0;k<12;k++)box(g,dx,h*(k-5.5)/13.6,.098,w*.31,.045,.017,blade===pine?0x38483a:blade).rotation.x=.29
   for(const v of sides)box(g,dx-s*.11,h*.357*v,.114,.217,.024,.016,0x28352f)
  }
 }
 if(w>1.17){
  box(g,0,0,.092,.057,h,.059,trim)
  box(g,.048,-.062,.137,.018,.137,.023,zinc)
 }
 if(!door){
  box(g,0,-h/2-.046,.11,w+.224,.058,.242,0xb5b7ad)
  box(g,0,-h/2-.079,.221,w+.208,.012,.019,steel)
  box(g,0,h/2+.065,.086,w+.155,.097,.128,ivory)
 }else box(g,0,-h/2+.019,.098,w,.039,.129,graphite)
 if(guard){
  const k=-h/2+.088
  for(const yy of [k,k+.89])box(g,0,yy,.237,w+.14,.039,.037,graphite)
  const n=Math.ceil(w/.15)
  for(let i=0;i<=n;i++)box(g,w*(i/n-.5),k+.44,.23,.015,.88,.015,graphite)
 }
}
function entrance(parent,x){
 const g=group(parent,x,.21,0)
 box(g,0,1.11,.03,1.38,2.21,.13,graphite)
 box(g,-.15,1.11,.105,.94,2.1,.07,0x536565)
 box(g,.496,1.11,.111,.251,2.07,.066,gleam)
 for(let i=0;i<4;i++)box(g,-.15,.42+i*.425,.144,.924,.016,.018,graphite)
 box(g,.188,1.19,.176,.027,.88,.049,steel)
 for(const y of [.82,1.55])box(g,.188,y,.166,.028,.027,.052,graphite)
 box(g,-.062,1.328,.148,.312,.035,.01,0x232e30)
 box(g,-.062,1.344,.154,.337,.019,.016,steel)
 box(g,-.163,.086,.146,.93,.062,.015,zinc)
 box(g,0,2.25,.25,1.94,.09,.579,0x445556)
 box(g,0,2.289,.291,1.96,.032,.563,zinc)
 box(g,0,2.246,.561,1.957,.056,.025,graphite)
 box(g,.838,1.112,.028,.157,.312,.063,graphite)
 box(g,.838,1.164,.071,.11,.08,.026,ivory)
 box(g,.838,1.044,.067,.053,.041,.018,zinc)
 for(const s of sides)rod(g,V(s*.765,2.53,.036),V(s*.765,2.3,.46),.012,steel)
 for(let i=0;i<3;i++)box(g,0,-.045-i*.063,.221+i*.313,1.93,.105,.385,complete().paving)
 box(g,-.138,.011,.222,.82,.006,.32,0x635440)
}
function roof(parent,h,walls){
 const F=complete(),{width:w,depth:d,height:e,peak,roofWidth:rw,roofDepth:rd}=h
 const finish=exteriorFinish(h.finish)||{}
 if(h.roof!=='flat'&&!finish.roof)finish.roof=h.facade==='klinker'?'slate':h.facade==='holz'?'brown':null
 const edge=paintSwatches.roof[finish.roof]
 const shell=group(parent,0,0,-d/2)
 if(h.roof==='flat'){
  const y=h.flatY
  box(shell,0,y-.178,0,rw,.303,rd,edge??graphite)
  box(shell,0,y-.017,0,rw-.084,.034,rd-.084,paintedRoof(F.roofing,finish,true))
  for(const s of sides){
   box(shell,s*(rw/2-.06),y+.07,0,.105,.26,rd,0x878d88)
   box(shell,s*(rw/2-.06),y+.213,0,.17,.041,rd+.055,zinc)
   box(shell,0,y+.031,s*(rd/2-.055),rw,.159,.094,steel)
   box(shell,0,y+.133,s*(rd/2-.055),rw+.02,.057,.154,zinc)
  }
  const spans=min(32,Math.ceil(rw/1.12))
  for(let j=1;j<spans;j++)box(shell,rw*(j/spans-.5),y+.001,0,.012,.002,rd-.22,0x3e4546)
 }else{
  const a=rad(h.pitch),run=rd/2,slope=run/max(.12,cos(a)),drop=run*Math.tan(a)
  const base=peak-drop,hip=group(shell,0,peak,0)
  for(const s of sides){
   const roofSide=group(hip,0,-drop/2,s*run/2);roofSide.rotation.x=s*a
   box(roofSide,0,-.105,0,rw,.14,slope+.025,0x584b41)
   box(roofSide,0,-.026,0,rw,.052,slope,paintedRoof(F.tiles,finish))
   box(roofSide,0,-.079,s*(slope/2+.022),rw+.044,.144,.058,edge??0x513b30)
   for(const b of sides)box(roofSide,b*(rw/2+.015),-.069,0,.053,.198,slope+.056,edge??0x644333)
   rod(shell,V(-rw/2,base-.148,s*(run+.048)),V(rw/2,base-.148,s*(run+.048)),.066,steel)
   const gable=new T.Mesh(gableGeometry,typeof walls==='number'?solids:walls)
   gable.position.set(s*w*.5,e-.075,0);gable.rotation.y=s*PI/2
   gable.scale.set(d,max(.01,peak-e-.053),1)
   gable.castShadow=gable.receiveShadow=true;shell.add(gable)
  }
  rod(shell,V(-rw/2-.044,peak+.018,0),V(rw/2+.044,peak+.018,0),.074,edge??0x94492f)
  // Fill the raised wall section directly below a deep overhang.
  const gap=max(0,peak-e-d/2*Math.tan(a)-.11)
  if(gap)box(shell,0,e+gap/2,0,w,gap,d,walls)
 }
 for(const s of sides){
   post(shell,s*(w/2-.185),e*.495,d/2+.124,.056,e*.99,steel)
   for(let y=.46;y<e;y+=1.46)post(shell,s*(w/2-.185),y,d/2+.124,.064,.038,zinc)
   rod(shell,V(s*(w/2-.185),e-.21,d/2+.124),V(s*(w/2-.185),e-.159,rd/2),.054,steel)
 }
}
function balcony(g,rail,h){
 const F=complete(), {deckWidth:w,deckDepth:d,deckY:y,railHeight:r}=h
 const floor=group(g,0,y,0),frame=group(rail,0,y,0)
 box(floor,0,-.131,d/2,w+.135,.233,d+.108,F.stone)
 box(floor,0,-.04,d/2,w+.162,.033,d+.132,graphite)
 const nx=Math.ceil(w/.61),nz=Math.ceil(d/.61)
 for(let i=0;i<nx;i++)for(let j=0;j<nz;j++){
   box(floor,w*((i+.5)/nx-.5),-.009,d*(j+.5)/nz,w/nx-.005,.018,d/nz-.005,F.paving)
 }
 for(const s of sides){
  const x=s*(w/2-.037)
  box(floor,x,-.119,d/2,.055,.169,d+.119,zinc)
  for(const yy of [.103,r-.05])box(frame,x,yy,d/2,.045,.045,d,graphite)
  const m=Math.ceil(d/.128)
  for(let i=1;i<=m;i++)box(frame,x,r/2+.026,i*d/m,.024,r-.07,.023,graphite)
  box(frame,x,r,d/2,.053,.049,d+.088,zinc)
 }
 const n=Math.ceil(w/1.19)
 for(let i=0;i<=n;i++)box(frame,w*(i/n-.5),r/2,d-.029,.052,r,.052,graphite)
 for(const y of [.11,r-.075])box(frame,0,y,d-.035,w+.05,.045,.041,graphite)
 for(let i=0;i<Math.ceil(w/.138);i++)box(frame,-w/2+.054+i*.138,r/2+.022,d-.038,.02,r-.149,.021,graphite)
 rod(frame,V(-w/2-.051,r,d-.046),V(w/2+.051,r,d-.046),.033,zinc)
}
export function building(parent,rail,plan){
 const {house:h,site}=plan,F=complete(),base=group(parent),w=h.width,d=h.depth,e=h.height
 const style=houseType({houseType:h.type}),finish=exteriorFinish(h.finish)
 const boards=h.facade==='holz',low=h.type==='bungalow'
 const walls=paintedWall(boards&&low?F.lowBoards:F[h.facade]||F[style.finish]||F.putz,h.facade,finish)
 const trees=landscaped(plan)?F.woods:null
 const lit=glazing(F.panes,trees,0xffac5d),entry=glazing(F.panes,trees,0xffcd93),unlit=glazing(F.panes,trees,0)
 if(boards&&!low&&e>3.038){
  box(base,0,1.519,-d/2,w,3.038,d,paintedWall(F.putz,'putz',finish))
  box(base,0,(3.038+e)/2,-d/2,w,e-3.038,d,walls)
 }else box(base,0,e/2,-d/2,w,e,d,walls)
 box(base,0,.157,-d/2,w+.106,.314,d+.116,0x8e8f86)
 roof(base,h,walls)
 const unit=h.type==='apartment',single=h.type==='bungalow',pair=h.type==='duplex'
 const floor=(e-.04)/h.floors,upper=clamp(Math.round((h.deckY-.24)/floor),0,h.floors-1),hasDeck=site==='balcony'||plan.panels.some(a=>a.site==='balcony')
 for(const [side,width,x,z] of [[0,w,0,0],[PI,w,0,-d],[PI/2,d,w*.5,-d/2],[-PI/2,d,-w*.5,-d/2]]){
  const front=side===0,show=group(base,x,0,z)
  show.rotation.y=side
  const n=min(9,max(1,2*Math.floor(width/5.6)+1))
  const span=width/(n+.22)
  for(let l=0;l<h.floors;l++){
   const landing=front&&hasDeck&&l===upper
   const bottom=landing?h.deckY:.24+l*floor
   if((unit||pair)&&l)box(show,0,bottom-.182,.025,width-.12,.071,.089,0xc1bdb5)
   for(let j=0;j<n;j++){
    const offset=j-(n-1)/2,cx=offset*span
    if(front&&!l&&(offset===0||pair&&offset===2)){entrance(show,cx);continue}
    const door=landing&&offset===0,guard=unit&&!!l&&!door&&offset!==0
    const hh=door?2.176:guard?1.927:min(1.53,floor*.52),ww=min(span*.77,door?2.43:single?2.39:unit?1.64:1.41)
    const cy=bottom+(door||guard?hh/2+.066:1.254)
    if(front&&plan.panels.some(a=>(a.site??site)==='wall'&&abs(a.x-cx)<(ww+a.w)*.5+.1&&abs(a.y-cy)<(a.h+hh)*.5))continue
    const on=landing&&abs(offset)<2||!unit&&!l&&front
    pane(show,cx,cy,0,ww,hh,on?lit:(l*7+j)%5===1?entry:unlit,{door,
      trim:paintSwatches.frame[finish?.frame]??(unit||single||pair||h.roof==='flat'?graphite:ivory),shutter:front&&!unit&&!single&&!door&&offset!==0&&span>2.58,
      blade:boards?0x71503c:h.facade==='klinker'?0x42484a:pine,
      guard:guard&&(!landing||abs(cx)>h.deckWidth/2+ww*.5+.03)})
   }
  }
 }
 if(hasDeck)balcony(base,rail,h)
 batch(base);batch(rail)
 return {
  update({sun,trace,minute=720}){
   const darkness=1-clamp(sun?.light??1,0,1)
   const supply=trace?.short>0&&trace.short>=trace.load-.01?0:1
   lit.emissiveIntensity=supply*(.04+darkness*(minute<300?.57:2.86))
   entry.emissiveIntensity=.08+darkness*1.49
  },
  dispose(){lit.dispose();entry.dispose();unlit.dispose()}
 }
}

function sideHouse(g,obj){
 const F=complete(),{w,h,d}=obj
 const e=h*.716,drop=h-e,a=Math.atan2(drop,d/2)
 const finish=[F.putz,F.klinker,F.holz][(obj.variant??0)%3]
 box(g,0,e/2,0,w,e,d,finish)
 box(g,0,e*.035,0,w+.062,e*.07,d+.062,steel)
 function light(face,x,y,width,height){
  box(face,x,y,.017,width,height,.057,ivory)
  box(face,x,y,.053,width*.86,height*.87,.037,F.pane)
  box(face,x,y,.082,.052,height*.91,.034,ivory)
  box(face,x,y-.5*height,.07,width+.102,.054,.169,zinc)
 }
 for(const side of sides){
  const front=group(g,0,0,side*d*.5)
  front.rotation.y=side<0?PI:0
  for(const x of [-.3,0,.3])for(const y of [.29,.74]){
   if(side>0&&!x&&y<.5){
    box(front,0,e*.224,.041,w*.185,e*.438,.089,graphite)
    box(front,-w*.026,e*.226,.088,w*.115,e*.408,.029,oak)
    box(front,w*.057,e*.226,.087,w*.036,e*.399,.023,F.pane)
    box(front,0,e*.456,.141,w*.229,.069,.334,zinc)
   }else light(front,x*w,y*e,w*.174,e*.263)
  }
  const end=group(g,side*w*.5,0,0);end.rotation.y=side*PI/2
  for(const x of [-1,1])for(const y of [.29,.74])light(end,x*d*.213,y*e,d*.186,e*.263)
  light(end,0,e+drop*.238,d*.119,drop*.35)
  const r=group(g,0,e+drop/2,d*side/4)
  r.rotation.x=a*side
  const length=Math.hypot(d/2,drop)+.44
  box(r,0,-.074,0,w+.54,.145,length,obj.variant%2?graphite:F.tiles)
  box(r,0,-.149,side*(length/2-.022),w+.573,.113,.107,zinc)
  const triangle=new T.Mesh(gableGeometry,finish)
  triangle.position.set(w*side*.5,e,0);triangle.rotation.y=side*PI/2
  triangle.scale.set(d,drop,1);triangle.castShadow=true;g.add(triangle)
 }
}
function gardenFence(parent,field){
 const {w,h,d}=field,g=group(parent,field.x,field.y,field.z)
 g.rotation.y=rad(field.yaw)
 const n=Math.ceil(w/1.36),pitch=w/n
 for(let j=0;j<=n;j++){
  const x=pitch*j-w/2
  box(g,x,h/2,0,.081,h,d*.67,graphite)
  box(g,x,h-.02,0,.089,.056,d*.76,steel)
 }
 if(abs(field.yaw)===90){
  const layers=Math.ceil(h/.158)
  for(let n=0;n<layers;n++)box(g,0,(n+.5)*h/layers,0,w,h/layers-.013,.038,[0x936b49,0x805939,0x986a49][n%3])
 }else{
  for(const y of [.142,h-.153])box(g,0,y,0,w,.079,.049,graphite)
  const count=Math.ceil(w/.12)
  for(let i=0;i<count;i++)box(g,(i+.5)*w/count-w/2,h/2,-.024,.071,h-.018,.033,0x677164)
 }
}
export function grounds(parent,plan){
 const {house:h,site}=plan,w=h.width,d=h.depth,F=complete()
 const equipment=[plan.device,plan.battery,plan.rig?.second,plan.rig?.third,plan.rig?.box].filter(Boolean)
 const base=group(parent)
 const extent=max(90,d+12,w/2+12,...plan.panels.map(p=>abs(p.x)+6))
 box(base,0,-.114,0,extent*2,.193,extent*2,F.lawn)
 if(landscaped(plan)&&F.woods){
  const radius=max(36,d*1.72,w*1.27,...[...plan.panels,...(plan.objects||[]),...equipment]
   .filter(Boolean).map(o=>Math.hypot(o.x,o.z+d*.5)+.5*Math.hypot(o.w||0,o.d||o.h||0)+9)),height=14.5
  const trees=new T.Mesh(farRing,F.belt)
  trees.scale.set(radius,height,radius);trees.position.set(0,height/2-.23,-d*.5)
  trees.name='Fernwald';base.add(trees)
 }
 contact(base,0,-.012,-d/2,w*1.72,d*1.67)
 for(const s of sides)box(base,(w/2+.18)*s,-.015,-d/2,.36,.027,d+.8,F.stone)
 for(let row=0;row<20;row++)for(let col=-1;col<=1;col++){
  box(base,col*.603,-.013,.303+.602*row,.594,.03,.591,F.paving)
 }
 const gardenPanels=plan.panels.filter(a=>(a.site??site)==='garden')
 if(gardenPanels.length){
  const near=min(...gardenPanels.map(a=>a.z-a.h*.56)),far=max(...gardenPanels.map(a=>a.z+a.h*.56))
  const left=min(...gardenPanels.map(a=>a.x-a.w*.56)),right=max(...gardenPanels.map(a=>a.x+a.w*.56))
  box(base,(left+right)/2,-.007,(near+far)/2,right-left+.19,.023,far-near+.21,F.stone)
  contact(base,(left+right)/2,.007,(near+far)/2,right-left+.63,far-near+.66)
 }
 for(const s of sides){
   const garden=group(base,s*(w/4+.595),0,.514)
   box(garden,0,.019,0,max(.26,w/2-1.42),.065,.801,F.mulch)
   box(garden,0,.048,.399,max(.28,w/2-1.39),.087,.047,0x928a7b)
   const count=clamp(Math.round(w*.48),2,11)
   for(let j=0;j<count;j++){
    const x=(j/(count-1)-.5)*(w/2-1.9)
    const worldX=x+s*(w/4+.595)
    if(equipment.some(near=>abs(worldX-near.x)<.75&&near.z<1.6&&near.y<1))continue
    if(h.type==='duplex'&&worldX>w*.33)continue
    const a=.43+.11*cos(j*1.68)
    contact(garden,x,.06,0,.96,.66)
    shrub(garden,x,.061,.08*sin(j*1.8),.64,a,.65)
   }
 }
 const fences=plan.fences||[]
 for(const f of fences)gardenFence(base,f)
 if(fences.length){
   const edge=max(...fences.filter(f=>abs(f.yaw)<65).map(f=>f.z),12)
   box(base,0,-.014,edge+1,extent*2,.037,2,F.stone)
   box(base,0,-.024,edge+5.23,extent*2,.027,6.45,F.road)
   for(let i=-13;i<13;i++)box(base,i*2.7,.016,edge+1.93,2.69,.06,.113,0xb4b3b0)
 }
 for(const object of plan.objects||[]){
  const {kind,x,y,z,w,h,d,yaw,variant=0}=object,t=group(base,x,y,z)
  t.rotation.y=rad(yaw||0)
  if(kind==='tree'||kind==='fir'){
   const fir=kind==='fir'
   if(F.leaves.length){
    const tree=group(t)
    plant(tree,fir,variant%3,true)
    const span=fir?3.8:5
    tree.scale.set(w/span,h/(fir?9:8),d/span)
   }
   contact(t,0,.005,0,w*1.3,d*1.1)
  }else if(kind==='house')sideHouse(t,object)
  else if(kind==='skylight'){
   t.rotation.order='YXZ';t.rotation.x=rad(object.tilt||0)
   box(t,0,h*.4,0,w,h*.82,d,graphite)
   box(t,0,h*.89,0,w*.9,h*.16,d*.9,gleam)
   for(const s of sides)box(t,s*w*.47,h*.87,0,w*.06,h*.33,d+.04,zinc)
  }else if(kind==='chimney'){
   box(t,0,h*.38,0,w,h*1.24,d,F.klinker)
   box(t,0,h-.049,0,w+.154,.091,d+.14,graphite)
   for(const x of [-.19,.19])post(t,x*w,h+.107,0,.115,.22,steel)
  }
 }
 batch(base)
 return {update(){}}
}

function homeItem(parent,a,signals){
 const g=group(parent,a.x,0,a.z), lamps=[]
 g.rotation.y=(a.native?1:-1)*PI/2*(a.turn||0)
 if(a.native){
  const fit=nativeSizes[a.type]
  if(fit)g.scale.set(fit[0]/furniture[a.type][2],1,fit[1]/furniture[a.type][3])
 }
 const signal=(obj,c=0x5bffc4)=>lamps.push({obj,c,off:obj.material})
 const led=(x,y,z)=>signal(box(g,x,y,z,.097,.03,.012,graphite))
 const tube=(x,y,z,r,depth,color)=>rod(g,V(x,y,z),V(x,y,z+depth),r,color)
 let peak=0
 if(a.type==='tv'||a.type==='pc'){
  const pc=a.type==='pc',w=pc?.86:1.55,h=w*.5625,t=pc?.86:.644
  if(pc){
   box(g,0,.732,-.19,1.42,.054,.744,oak)
   for(const x of [-.61,.61])for(const z of [-.51,.13])box(g,x,.35,z,.05,.704,.051,graphite)
   box(g,.16,.778,.024,.52,.025,.166,graphite)
   soft(g,-.06,.53,.486,.528,.12,.476,0x435f68)
   soft(g,-.06,.77,.694,.528,.57,.086,0x435f68)
   post(g,-.06,.258,.486,.05,.46,steel)
   post(g,-.06,.038,.486,.26,.043,graphite)
  }else{
   box(g,0,.254,0,1.88,.41,.5,oak)
   for(const s of [-1,0,1])box(g,s*.604,.255,.261,.581,.34,.031,ivory)
   box(g,0,.483,0,.48,.039,.28,dark)
   box(g,0,.559,0,.081,.167,.05,graphite)
  }
  const z=pc?-.37:0
  box(g,0,t+h/2,z,w,h,.066,0x111921)
  signal(box(g,0,t+h/2,z+.037,w-.046,h-.046,.015,0x192939),0x6ab8cc)
  peak=t+h
 }else if(a.type==='fridge'){
  soft(g,0,.934,-.046,.836,1.86,.844,0xb7bfb9)
  for(const [y,h] of [[.33,.58],[1.244,1.197]]){
   soft(g,0,y,.384,.811,h,.078,ivory)
   box(g,-.32,y,.44,.03,.38,.034,steel)
  }
  signal(box(g,.12,1.39,.428,.216,.094,.012,dark),0x63bdc3);peak=1.87
 }else if(['washer','dryer','dish','oven'].includes(a.type)){
  box(g,0,.445,-.022,.731,.881,.71,ivory)
  box(g,0,.896,0,.752,.045,.749,oak)
  if(a.type==='washer'||a.type==='dryer'){
   tube(0,.381,.334,.261,.033,steel);tube(0,.381,.36,.215,.037,0x355260)
   tube(-.218,.773,.332,.048,.027,steel)
  }else{
   const face=box(g,0,.381,.334,.683,.62,.034,a.type==='dish'?0xb7c2bf:dark)
   if(a.type==='oven')signal(face,0xfc9950)
   box(g,0,.674,.361,.525,.039,.044,graphite)
  }
  led(.164,.782,.346);peak=.94
 }else if(a.type==='lamp'||a.type==='fan'){
  const fan=a.type==='fan'
  post(g,0,.021,0,.198,.04,steel);post(g,0,.65,0,.022,1.27,steel)
  if(fan){
   tube(0,1.14,-.095,.295,.176,graphite)
   for(let i=0;i<5;i++){
    const fanBlade=group(g,0,1.14,.083)
    fanBlade.rotation.z=i*PI*.4;soft(fanBlade,0,.14,0,.125,.186,.024,zinc)
   }
   signal(tube(0,1.14,.081,.067,.05,graphite))
  }else signal(post(g,0,1.46,0,.226,.312,linen),0xffcf78)
  peak=1.66
 }else{
  const [,,width,depth]=furniture[a.type]
  for(const [form,x,y,z,u,v,t,paintOff,paintOn,diam] of applianceModel(a.type,width,depth)){
   let mesh
   if(form===3)mesh=rod(g,V(x/100,y/100,z/100),V(u/100,v/100,t/100),diam/200,paintOff)
   else if(form===1){
    mesh=post(g,x/100,y/100,z/100,u/200,v/100,paintOff)
    mesh.scale.z=t/100
   }else mesh=(form===4?soft:form===2?ball:box)(g,x/100,y/100,z/100,u/100,v/100,t/100,paintOff)
   if(paintOn)signal(mesh,paintOn)
   peak=max(peak,form===3?max(y,v)/100:(y+v*.5)/100)
  }
 }
 // Reparent only the indicators, so changing a load never rebuilds furniture.
 g.updateWorldMatrix(true,true)
 const inverse=signals.group.matrixWorld.clone().invert()
 for(const lamp of lamps){
  const {obj,c}=lamp
  const transform=inverse.clone().multiply(obj.matrixWorld)
  transform.decompose(obj.position,obj.quaternion,obj.scale)
  signals.group.add(obj)
  if(!signals.glow.has(c))signals.glow.set(c,mat(c,{emissive:c,emissiveIntensity:.75}))
  lamp.on=signals.glow.get(c)
 }
 signals.rows.push({a,lamps})
 // Keep one lightweight ray target per item. Geometry itself is batched;
 // the original load index stays stable as the user switches storeys.
 const pick=new T.Mesh(pickBox,pickOnly)
 pick.name=furniture[a.type][0]
 pick.userData={applianceIndex:a.index,level:signals.level,type:a.type}
 pick.scale.set(max(.08,a.w),max(.08,peak),max(.08,a.d))
 pick.position.set(a.x,peak*.5,a.z).applyMatrix4(parent.matrixWorld).applyMatrix4(inverse)
 signals.group.add(pick);signals.items[a.index]=pick
}

// UE room coordinates measure X into the house and Y towards the left.
// Native starter footprints (cm) match SolarRooms.h, not the Web furniture dimensions.
const nativeSizes={fridge:[60,74],tv:[150,58],dish:[60,80],washer:[60,74],lamp:[50,50],
 oven:[60,76],pc:[122,70],fan:[48,44],dryer:[60,74]}
const overlaps=(items,a)=>items.some(b=>abs(a.x-b.x)*2<a.w+b.w+.07&&abs(a.z-b.z)*2<a.d+b.d+.07)
// A lab list may carry schedules but no positions. Give those loads useful
// sight lines on a walkable inspection floor. Never rearrange a saved room.
function inspectionGrid(items){
 if(items.length<8||items.some(x=>x.x||x.z))return null
 const heights={fridge:1.88,tv:1.52,pc:1.4,lamp:1.66,fan:1.5,washer:.94,dryer:.94,dish:.94,oven:.94}
 const placed=items.map(a=>{
   const [,,width,depth]=furniture[a.type]
   const height=heights[a.type]||Math.max(.15,...applianceModel(a.type,width,depth)
     .map(([shape,,y,,,h])=>(shape===3?max(y,h):y+h*.5)/100))
   return {...a,w:(a.turn%2?depth:width)*.01,d:(a.turn%2?width:depth)*.01,height}
 }).sort((a,b)=>b.height-a.height)
 const cols=Math.ceil(Math.sqrt(items.length*1.65)),rows=Math.ceil(items.length/cols)
 const widths=Array(cols).fill(.89),depths=Array(rows).fill(1.69)
 for(const [i,t] of placed.entries()){
  const row=Math.floor(i/cols)
  widths[i%cols]=max(widths[i%cols],t.w+.24)
  depths[row]=max(depths[row],t.d+1.23)
 }
 const sum=(arr,n)=>arr.slice(0,n).reduce((a,b)=>a+b,0)
 const w=sum(widths)+.26,d=sum(depths)+.26
 for(const [index,t] of placed.entries()){
   const row=Math.floor(index/cols),col=index%cols
   t.x=sum(widths,col)+widths[col]/2-w/2+.13
   t.z=sum(depths,row)+depths[row]/2-d/2+.13
 }
 return {placed,w,d}
}
function floorLayout(items,w,d,native,reserved){
 const occupied=reserved?[reserved]:[]
 for(const item of items){
  const [u,t]=native&&nativeSizes[item.type]||furniture[item.type].slice(2,4),side=item.turn%2
  const a={...item,w:(side?t:u)/100,d:(side?u:t)/100,x:item.x/100,z:item.z/100}
  if(native&&Number.isFinite(a.x+a.z)&&(a.x||a.z)){
   const x=-item.z*.01,z=3.55-item.x*.01
   if(abs(x)+a.w*.5<=w*.5+.02&&abs(z)+a.d*.5<=d*.5+.02){
    occupied.push({...a,x,z,native:true})
    continue
   }
  }
  const defaultPos={tv:[-1.63,-1.85],fridge:[2.68,-1.86],dish:[1.7,-1.9],pc:[.34,-1.52],washer:[2.66,-.81]}
  if(!a.x&&!a.z&&defaultPos[a.type])[a.x,a.z]=defaultPos[a.type]
  if(!Number.isFinite(a.x+a.z)||abs(a.x)+a.w*.5>w*.5-.035||abs(a.z)+a.d*.5>d*.5-.035||overlaps(occupied,a)){
   outer:for(let z=-d/2+a.d/2+.09;z<d/2-a.d/2;z+=.18){
    for(let x=-w/2+a.w/2+.09;x<w/2-a.w/2;x+=.18){
     if(!overlaps(occupied,{x,z,w:a.w,d:a.d})){a.x=x;a.z=z;break outer}
    }
   }
  }
  occupied.push(a)
 }
 return reserved?occupied.slice(1):occupied
}
function interiorDecor(g,occupied){
 const room=(x,z,w,d)=>!overlaps(occupied,{x,z,w,d})
 if(room(-1.61,.954,2.17,1.06)){
  const sofa=group(g,-1.61,0,.954)
  soft(sofa,0,.23,0,2.07,.375,.91,0x496b66)
  soft(sofa,0,.58,.33,2.08,.72,.24,0x53756f)
  for(const s of sides){
   soft(sofa,s*.913,.473,0,.245,.44,.924,0x557973)
   soft(sofa,s*.399,.457,-.093,.79,.154,.635,0x829c92)
   soft(sofa,s*.628,.699,.125,.361,.337,.165,s===1?ivory:0xcf8351).rotation.z=s*.161
  }
  box(g,-1.61,.006,.02,2.481,.009,2.611,0xcebba2)
 }
 if(room(-1.608,-.316,1.25,.618)){
  box(g,-1.608,.379,-.316,1.141,.053,.577,oak)
  for(const s of sides)for(const b of sides)box(g,-1.608+s*.476,.18,-.316+b*.22,.035,.361,.035,graphite)
  box(g,-1.739,.427,-.292,.29,.041,.217,0x395754)
  post(g,-1.292,.464,-.248,.064,.125,ivory)
 }
 if(room(1.751,.914,1.76,1.686)){
  box(g,1.75,.728,.914,1.47,.062,.76,0xb98354)
  for(const s of sides){
   for(const k of sides)box(g,1.751+.618*k,.37,.914+.27*s,.048,.71,.048,graphite)
   for(const z of [.431,1.416]){
    const seat=group(g,1.751+s*.38,0,z)
    soft(seat,0,.43,0,.445,.087,.445,0x758277)
    box(seat,0,.665,(z>.91?1:-1)*.182,.43,.423,.064,oak)
    for(const a of sides)for(const b of sides)box(seat,a*.17,.2,b*.174,.032,.42,.033,oak)
   }
   post(g,1.751+s*.382,.766,.907,.137,.018,ivory)
  }
 }
 if(room(.592,-.376,.124,4.157)){
   box(g,.592,.29,-.376,.093,.58,4.1,0xe6dccd)
   box(g,.592,.59,-.376,.104,.025,4.11,oak)
 }
}
function roomDetails(g,occupied,w,d,level,native){
 const back=-d/2
 const free=(x,z,width,depth)=>abs(x)+width*.5<w*.5&&abs(z)+depth*.5<d*.5&&
  !overlaps(occupied,{x,z,w:width,d:depth})
 // Inset window, blind, jamb and sills sized to the room's rear wall.
 const wx=level?0:w*.244
 pane(g,wx,1.56,back,1.23,1.03,complete().pane,{trim:ivory})
 for(let i=0;i<4;i++)box(g,wx,2.1-.044*i,back+.151,1.28,.031,.047,linen)
 if(level){
  const x=-w*.31,z=.137
  if(free(x,z,1.83,2.35)){
   box(g,x,.023,z,2.299,.022,2.69,0xb7af9c)
   box(g,x,.203,z,1.76,.322,2.194,oak)
   box(g,x,.499,z-1.071,1.76,.947,.088,oak)
   soft(g,x,.412,z,1.712,.225,2.14,0xe3d3c3)
   soft(g,x,.59,z+.36,1.734,.26,1.483,0x899f9c)
   box(g,x,.717,z+.611,1.737,.024,.319,0x3e6667)
   for(const s of sides)soft(g,x+.408*s,.594,z-.689,.647,.179,.456,ivory)
  }
  if(free(w*.29,back+.48,1.61,.71)){
   box(g,w*.29,1.032,back+.48,1.61,2.062,.61,oak)
   for(const s of sides){
    box(g,w*.29+.396*s,1.045,back+.796,.772,1.954,.042,linen)
    box(g,w*.29+.068*s,.991,back+.827,.018,.305,.023,steel)
   }
  }
  return
 }
 // Fill only empty kitchen bays; no appliance is counted or invented here.
 const depth=native?.64:.719
 for(let x=native?.65:1.1;x<w/2-.304;x+=.6){
  const z=back+depth/2+.045
  if(!free(x,z,.58,depth))continue
  box(g,x,.414,z,.595,.782,depth-.021,0x8c9786)
  box(g,x,.842,z,.604,.067,depth+.025,oak)
  box(g,x,.455,z+depth/2,.542,.672,.029,ivory)
  box(g,x,.701,z+depth/2+.033,.301,.02,.036,steel)
 }
 if(free(-w*.455,back+.521,.45,.572)){
  const x=-w*.455,z=back+.521
  post(g,x,.17,z,.193,.34,0xb06e49)
  post(g,x,.327,z,.206,.066,0xb77b5c)
  for(let i=0;i<11;i++){
   const h=.63+(i%4)*.146,u=sin(i*2.39),v=cos(i*2.39)
   rod(g,V(x,.32,z),V(x+u*.16,h,z+v*.16),.007,0x5d714f)
   ball(g,x+u*.218,h+.064,z+v*.218,.157,.296,.073,i%2?0x446450:0x5e825b).rotation.set(v*.75,i*.91,-u*.55)
  }
 }
}
export function room(parent,p,plan,storageBox,storageLevel){
 const {house:h}=plan,apartment=h.type==='apartment',native=p.origin==='UE5'
 const all=(p.home||[]).map((a,index)=>({...a,index})).filter(a=>Object.hasOwn(furniture,a.type))
 const floors=!apartment&&(all.some(a=>a.level>0)||storageLevel===1)?2:1,baseY=apartment?h.deckY:.24
 const signals={group:group(parent),rows:[],items:[],glow:new Map()}
 const levels=[],levelBounds=[],bounds=new T.Box3()
 const rise=(h.height-.04)/h.floors
 for(let level=0;level<floors;level++){
  const items=all.filter(a=>(!apartment&&a.level>0?1:0)===level)
  const grid=inspectionGrid(items)
  const span=max(1,Math.sqrt(items.length/20))
  const layoutW=grid?.w??(native?8.1:6.8*span),layoutD=grid?.d??(native?6.2:5.1*span)
  const originZ=native&&!grid?-3.55:-layoutD*.5-.36
  // The utility bay may extend beyond the saved living-room rectangle.
  // Widen its shell without shifting appliances in world coordinates.
  const bay=level===storageLevel?storageBox:null
  const left=bay?min(-layoutW/2,bay.min.x-.81):-layoutW/2
  const right=bay?max(layoutW/2,bay.max.x+.81):layoutW/2
  const back=bay?min(originZ-layoutD/2,bay.min.z-.64):originZ-layoutD/2
  const front=bay?max(originZ+layoutD/2,bay.max.z+.64):originZ+layoutD/2
  const w=right-left,d=front-back
  const x=(left+right)*.5,y=baseY+rise*level,z=(front+back)*.5
  const base=group(parent),g=group(base,x,y,z),layout=group(base,0,y,originZ)
  const reserved=bay?{x:(bay.min.x+bay.max.x)*.5,z:(bay.min.z+bay.max.z)*.5-originZ,
   w:bay.max.x-bay.min.x+.34,d:bay.max.z-bay.min.z+.35}:null
  levels.push(base)
  box(g,0,-.067,0,w+.16,.135,d+.162,0x9e8770)
  box(g,0,1.134,-d/2-.038,w+.16,2.27,.1,ivory)
  box(g,0,.062,-d/2+.029,w,.123,.046,0xb7b2a5)
  for(const s of sides){
   box(g,s*(w*.5+.043),.345,0,.095,.69,d+.071,0xede2ce)
   box(g,s*(w*.5+.043),.706,0,.111,.032,d+.12,oak)
  }
  const rows=Math.ceil(d/.226)
  for(let j=0;j<rows;j++){
   const k=[0xb5845f,0xc19469,0xb98d64,0xbe906a][j%4]
   box(g,-w*.1875,.003,d*((j+.5)/rows-.5),w*.625,.004,max(.01,d/rows-.004),k)
  }
  box(g,w*.3125,.004,0,w*.375,.004,d,0xc5c4ba)
  if(!level)for(let j=-1;j<3;j++){
   const x0=-1.42+j*.61
   box(g,x0,1.676,-d/2+.032,.464,.567,.039,0x705543)
   box(g,x0,1.676,-d/2+.056,.408,.515,.018,ivory)
   box(g,x0,1.635,-d/2+.069,.329,.359,.009,[0xb67448,0x668494,0x69866f,0x8c7359][j+1])
  }
  const placed=grid?.placed||floorLayout(items,layoutW,layoutD,native,reserved)
  signals.level=level
  for(const a of placed)homeItem(layout,a,signals)
  if(!grid){
   const occupied=reserved?placed.concat(reserved):placed
   if(!level)interiorDecor(layout,occupied)
   roomDetails(g,bay?occupied.map(a=>({...a,x:a.x-x,z:a.z+originZ-z})):occupied,w,d,level,native)
  }
  batch(base)
  const floorBounds=new T.Box3(V(x-w/2,y-.125,z-d/2),V(x+w/2,y+2.32,z+d/2))
  if(storageBox&&level===storageLevel)floorBounds.union(storageBox)
  bounds.union(floorBounds);levelBounds.push(floorBounds)
 }
 return {bounds,levelBounds,appliances:signals.items,
  update({activeLoads,minute=720,trace,level}){
   const showAll=!Number.isInteger(level)||level<0||level>=levels.length
   for(const [n,g] of levels.entries())g.visible=showAll||n===level
   for(const m of signals.items)if(m)m.visible=showAll||m.userData.level===level
   const supply=!(trace?.short>0&&trace.short>=trace.load-.01)
   for(const {a,lamps} of signals.rows){
    const real=Array.isArray(activeLoads)?activeLoads.some(q=>q.watts>0&&(q.index===a.index||
        (q.index===undefined&&q.type===a.type&&q.x===all[a.index]?.x&&q.z===all[a.index]?.z))):
      a.on&&(a.manual||a.from===a.to||(a.from<a.to?minute>=a.from&&minute<a.to:minute>=a.from||minute<a.to))
    for(const lamp of lamps){
      lamp.obj.visible=showAll||apartment||level===(a.level>0?1:0)
      lamp.obj.material=supply&&real?lamp.on:lamp.off
    }
   }
  },
  dispose(){for(const mat of signals.glow.values())mat.dispose()}
 }
}
