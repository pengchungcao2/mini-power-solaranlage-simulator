import * as T from 'three'

// One low-resolution optical pass for an entire coplanar group. There is
// no extra scene pass during construction, cabling, time lapse or dragging.
const glassView={value:null},mirrorSize={value:new T.Vector2()},reflection={value:0}
const glassStep={value:new T.Vector2()}

export function coverGlass(material){
 material.onBeforeCompile=shader=>{
  Object.assign(shader.uniforms,{glassView,mirrorSize,reflection,glassStep})
  const begin='vec3 outgoingLight = totalDiffuse'
  shader.fragmentShader=`
   uniform sampler2D glassView;
   uniform vec2 mirrorSize,glassStep;
   uniform float reflection;
  `+shader.fragmentShader.replace(begin,`
     // Preserve the directional highlight, with a gentler roll-off than
     // bare clear glass. The local scene replaces part of the HDR probe.
     float glassFacing=saturate(dot(normal,normalize(vViewPosition)));
     float f=pow(1.-glassFacing,5.);
     vec3 field=reflectedLight.indirectSpecular;
     vec3 edge=reflectedLight.directSpecular;
     if(reflection>.0){
      vec2 uv=gl_FragCoord.xy/mirrorSize;
      uv.x=1.-uv.x;
      // Four bilinear samples soften edges of reflected roof tiles. Values
      // read from the offscreen target are still in linear scene space.
      vec2 a=glassStep*vec2(.55,.36);
      vec2 b=glassStep*vec2(-.36,.55);
      vec3 local=.25*(texture2D(glassView,uv+a).rgb+texture2D(glassView,uv-a).rgb+
                       texture2D(glassView,uv+b).rgb+texture2D(glassView,uv-b).rgb);
      field=mix(field,local*(.027+.30*f),.84*reflection);
     }
     // Resolve the narrow bevel at oblique angles. Its subpixel coverage
     // borrows the incident sky light, so an unlit array stays dark.
     vec2 bevelPx=max(fwidth(vMapUv),vec2(.0001));
     vec2 insetPx=(min(vMapUv,1.-vMapUv)-vec2(.006,.010))/bevelPx;
     float shoulder=1.-smoothstep(.0,1.35,min(insetPx.x,insetPx.y));
     float distant=smoothstep(.0025,.009,bevelPx.y);
     totalSpecular=field*(1.12+.22*(1.-glassFacing)+2.4*shoulder*distant)+edge;
     float lensY=dot(totalSpecular,vec3(.2126,.7152,.0722));
     vec3 tint=mix(vec3(.92,.97,1.04),vec3(.69,.86,1.08),smoothstep(.012,.19,lensY));
     totalSpecular *= tint*pow(1.+pow(lensY*12.,1.26),-.794);
     vec3 outgoingLight = totalDiffuse`)
 }
 material.customProgramCacheKey=()=> 'pv-antireflex-3'
}

// A single planar pass is exact only when every reflecting sheet is on
// the same plane. For mixed tilts and staggered rows retain the HDR probe.
export function sheetPlane(positions){
 let result=null
 for(const {a,normal,center} of positions){
  if(a.id==='flex')continue
  const p=center.clone().addScaledVector(normal,a.th*.5)
  if(!result)result=new T.Plane().setFromNormalAndCoplanarPoint(normal,p)
  else if(normal.dot(result.normal)<.999998||Math.abs(result.distanceToPoint(p))>.012)return null
 }
 return result
}

// The front windows share a second plane at the outside surface of the
// recessed glazing. Keep the existing curtains visible behind the reflection.
const paneMap={value:null},paneActive={value:0},paneStep={value:new T.Vector2()}
export const streetPlane=new T.Plane(new T.Vector3(0,0,1),.1295)
export function roomReflection(shader){
 Object.assign(shader.uniforms,{paneMap,paneActive,paneStep,mirrorSize})
 shader.vertexShader='varying float streetFacing;\n'+shader.vertexShader.replace(
  '#include <project_vertex>',`
   #include <project_vertex>
   vec4 onHouse=vec4(position,1.);
   #ifdef USE_INSTANCING
    onHouse=instanceMatrix*onHouse;
   #endif
   streetFacing=abs((modelMatrix*onHouse).z+.1295)<.004?1.:0.;`)
 shader.fragmentShader=`
   varying float streetFacing;
   uniform sampler2D paneMap;
   uniform vec2 paneStep,mirrorSize;
   uniform float paneActive;
 `+shader.fragmentShader.replace('vec3 outgoingLight = totalDiffuse',`
   if(paneActive>.0 && streetFacing>.99){
    vec2 screen=gl_FragCoord.xy/mirrorSize;
    screen.x=1.-screen.x;
    vec2 step0=paneStep*vec2(.34,.24);
    vec3 outside=.5*(texture2D(paneMap,screen+step0).rgb+texture2D(paneMap,screen-step0).rgb);
    float incidence=saturate(dot(normal,normalize(vViewPosition)));
    float fresnel=.096+.55*pow(1.-incidence,4.);
    vec3 reflected=vec3(.87,.97,1.)*outside*fresnel;
    totalSpecular=mix(reflectedLight.indirectSpecular,reflected,.86)+reflectedLight.directSpecular;
    totalDiffuse*=1.-fresnel;
    totalEmissiveRadiance*=1.-fresnel;
   }
   vec3 outgoingLight = totalDiffuse`)
}
const pv={glassView,reflection,glassStep}
export const street={glassView:paneMap,reflection:paneActive,glassStep:paneStep}
export function mirrorPass(renderer,scene,camera,surface=pv){
 const {glassView,reflection,glassStep}=surface
 let target
 const reflected=new T.PerspectiveCamera(),up=new T.Vector3(),forward=new T.Vector3()
 const clip=new T.Plane(),coeff=new T.Vector4(),q=new T.Vector4()
 return function render(plane,release=false){
  glassView.value=null;reflection.value=0
  if(release){target?.dispose();target=null;return}
  if(!plane)return
  const dist=plane.distanceToPoint(camera.position)
  if(dist<.055)return
  const size=renderer.getDrawingBufferSize(mirrorSize.value)
  const scale=Math.min(1,(size.x<size.y?384:544)/Math.max(size.x,size.y))
  const w=Math.max(2,Math.round(size.x*scale)),h=Math.max(2,Math.round(size.y*scale))
  if(!target)target=new T.WebGLRenderTarget(w,h,{generateMipmaps:false})
  else if(target.width!==w||target.height!==h)target.setSize(w,h)
  glassStep.value.set(1/w,1/h)
  const n=plane.normal
  reflected.position.copy(camera.position).addScaledVector(n,-2*dist)
  reflected.up.copy(up.set(0,1,0).applyQuaternion(camera.quaternion).reflect(n))
  reflected.lookAt(camera.getWorldDirection(forward).reflect(n).add(reflected.position))
  reflected.updateMatrixWorld()
  const proj=reflected.projectionMatrix.copy(camera.projectionMatrix),m=proj.elements
  m[8]*=-1 // the horizontal off-axis offset is reversed by the reflection
  // Use the glass as the near plane so the house behind the glass cannot
  // appear in the reflection. The sky's vertices stay at the far plane.
  clip.copy(plane);clip.constant-=.004;clip.applyMatrix4(reflected.matrixWorldInverse)
  coeff.set(clip.normal.x,clip.normal.y,clip.normal.z,clip.constant)
  q.set(Math.sign(coeff.x),Math.sign(coeff.y),1,1).applyMatrix4(reflected.projectionMatrixInverse.copy(proj).invert())
  const divisor=q.dot(coeff)
  if(divisor<1e-5)return
  coeff.multiplyScalar(2/divisor)
  m[2]=coeff.x;m[6]=coeff.y;m[10]=coeff.z+1;m[14]=coeff.w
  reflected.projectionMatrixInverse.copy(proj).invert()
  const previous=renderer.getRenderTarget(),prior=pv.reflection.value
  if(surface!==pv)pv.reflection.value=0
  try{
   renderer.setRenderTarget(target)
   renderer.render(scene,reflected)
  }finally{pv.reflection.value=prior;renderer.setRenderTarget(previous)}
  glassView.value=target.texture
  reflection.value=1
 }
}
