import * as T from 'three'
import {weatherSurfaces,lawn} from './art.js'

// A single, cached overhead depth pass covers streets, grass, roof tiles,
// panels and props. The same mask stops drops and keeps sheltered paving dry.
// 48 m across, eye at y=40 m with near/far of 1 m and 43 m.
const heightField=`
 uniform sampler2D wxHeight;
 float wxTop(vec2 p){
  if(max(abs(p.x),abs(p.y))>=24.)return 0.;
  return 39.-42.*texture2D(wxHeight,vec2(p.x,-p.y)/48.+.5).r;
 }
`
function catchment(renderer,scene,field){
 const cam=new T.OrthographicCamera(-24,24,24,-24,1,43)
 cam.position.set(0,40,0);cam.up.set(0,0,-1);cam.lookAt(0,0,0)
 const size=renderer.domElement.width<900?512:768
 const target=new T.WebGLRenderTarget(size,size,{depthTexture:new T.DepthTexture(size,size)})
 const depth=new T.MeshDepthMaterial({side:T.DoubleSide,colorWrite:false})
 function refresh(){
  const hidden=[],old=renderer.getRenderTarget(),prior=scene.overrideMaterial
  const shadow=renderer.shadowMap.needsUpdate
  try{
   renderer.shadowMap.needsUpdate=false
   scene.traverseVisible(o=>{
    if(o===field||o.material?.depthWrite===false||o.material?.isShaderMaterial){
     hidden.push(o);o.visible=false
    }
   })
   scene.overrideMaterial=depth
   renderer.setRenderTarget(target);renderer.render(scene,cam)
  }finally{
   renderer.setRenderTarget(old);scene.overrideMaterial=prior
   renderer.shadowMap.needsUpdate=shadow
   for(const o of hidden)o.visible=true
  }
 }
 return {refresh,texture:target.depthTexture}
}

// Lit by the actual scene. Thin cover melts first on smooth tilted glass.
// Retain the original UVs, bump maps, occlusion and manufacturer glass shader.
const surface=`
 if(wxFilm.x>0.||wxFilm.y>0.){
  vec3 p=cameraPosition-(vec4(vViewPosition,0.)*viewMatrix).xyz;
  vec3 upNormal=(vec4(normal,0.)*viewMatrix).xyz;
  float exposed=(1.-smoothstep(.055,.185,wxTop(p.xz)-p.y))*smoothstep(.24,.76,upNormal.y);
  if(exposed>0.){
   float drift=.57*wxNoise(p.xz*.87)+.27*wxNoise(p.xz*4.3)+.16*wxNoise(p.xz*24.);
   float wet=wxFilm.x*exposed;
   float pool=smoothstep(.35,.76,drift)*smoothstep(.94,1.,upNormal.y);
   float cover=wxFilm.y*exposed*wxSurface.y;
   #ifdef USE_MAP
    if(wxSurface.x<.5){
     vec2 edge=min(vMapUv,1.-vMapUv);
     float rim=1.-smoothstep(.0,.061,min(edge.x,edge.y));
     // Snow sliding on glass breaks along irregular, wind-swept ridges.
     // Rotate successive scales to avoid a square grid on close inspection.
     vec2 q=mat2(.8,-.6,.6,.8)*(p.xz+vec2(.17,.53)*p.y);
     float stream=wxNoise(q*vec2(12.,3.7)+drift);
     vec2 wind=mat2(.28,.96,-.96,.28)*q;
     float powder=wxNoise(wind*94.+stream*2.);
     drift=.41*drift+.31*stream+.18*wxNoise(q*31.+vec2(powder,stream))+.1*powder;
     cover*=.86+(.47+.24*stream)*rim;
    }
   #endif
   float snow=smoothstep(.07,wxSurface.x<.5?.295:.38,cover-.84*drift+.04);
   diffuseColor.rgb*=1.-wet*(.31+.18*pool)*wxSurface.x;
   float smoothWet=mix(.37,.105,pool)*wxSurface.x;
   roughnessFactor=mix(roughnessFactor,min(roughnessFactor,smoothWet),wet);
   if(wxFilm.z>0.&&wxSurface.x<=1.&&wet>0.){
    // Expanding rings on level wet slabs and glints off droplets on glass.
    vec2 cell=p.xz*5.;
    float seed=wxHash(floor(cell));
    vec2 d=fract(cell)-.5+.23*(vec2(seed,fract(19.*seed))-.5);
    float age=fract(wxTime*1.72+seed*31.);
    float ring=(length(d)-.32*age)/.049;
    float pulse=ring*exp(-ring*ring)*(1.-age)*smoothstep(.15,.55,seed);
    vec2 tilt=d/max(.016,length(d))*pulse*.39;
    normal=normalize(normal+mat3(viewMatrix)*vec3(tilt.x,0.,tilt.y)*wet*wxFilm.z);
    // Glancing sky reflection broken up by impact ripples in shallow pools.
    float edgeLight=pow(1.-clamp(dot(normal,normalize(vViewPosition)),0.,1.),2.);
    diffuseColor.rgb+=vec3(.39,.5,.62)*edgeLight*wet*pool*wxSurface.x;
   }
   vec3 tint=vec3(.785,.84,.9)*(.83+.32*drift);
   diffuseColor.rgb=mix(diffuseColor.rgb,tint,snow*.96);
   metalnessFactor*=1.-snow;
   roughnessFactor=mix(roughnessFactor,.89,snow);
  }
 }
`
const paint=`
 uniform vec3 wxFilm;
 uniform vec2 wxSurface;
 uniform float wxTime;
 float wxHash(vec2 p){
  vec3 t=fract(vec3(p.xyx)*.1031);
  t+=dot(t,t.yzx+33.33);
  return fract((t.x+t.y)*t.z);
 }
 float wxNoise(vec2 p){
  vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
  return mix(mix(wxHash(i),wxHash(i+vec2(1,0)),f.x),mix(wxHash(i+vec2(0,1)),wxHash(i+1.),f.x),f.y);
 }
`
function layer(scene,u){
 const seen=new WeakSet()
 function coat(m){
  if(seen.has(m))return
  const glass=!!m.userData.pv
  const transform=m.onBeforeCompile,key=m.customProgramCacheKey()
  const wxSurface={value:new T.Vector2(glass?.24:m===lawn?1.39:1,glass?.53:1)}
  m.customProgramCacheKey=()=>key+'-rain-snow-2'
  m.onBeforeCompile=function(shader,gl){
   transform.call(this,shader,gl)
   Object.assign(shader.uniforms,{wxHeight:u.wxHeight,wxFilm:u.wxFilm,wxTime:u.wxTime,wxSurface})
   const marker='#include <normal_fragment_maps>'
   shader.fragmentShader=heightField+paint+shader.fragmentShader.replace(marker,marker+surface)
  }
  seen.add(m);m.needsUpdate=true
 }
 return ()=>{
  weatherSurfaces().forEach(coat)
  scene.traverseVisible(o=>{if(o.material?.userData?.pv?.back===false)coat(o.material)})
 }
}

// A fixed world-space volume. One draw call, no JS per-drop updates.
// Distance compensation keeps subpixel drops visible on small screens.
// The tail is a short exposure along the projected 3D velocity, not a
// constant screen-space angle. Snow drifts with small crosswinds.
const vertex=`
 attribute vec4 wxSeed;
 uniform float wxTime,wxKind,wxPixels,wxFall;
 varying float alpha;
 varying vec2 coord;
 void main(){
  vec4 r=wxSeed;
  bool snow=wxKind==1.,hail=wxKind==2.;
  float t=wxTime;
  float speed=snow?mix(.62,1.51,r.w):(hail?10.3:mix(5.5,8.35,r.w));
  vec2 wind=vec2(1.34+.42*sin(.74*t),-.62);
  vec2 offset=vec2(t*1.34-.57*cos(.74*t),-.62*t);
  if(snow){
   float phase=r.w*41.+r.z*25.;
   offset=offset*.49+vec2(.37*sin(phase+1.24*t),.24*cos(phase+.98*t));
  }
  // Wrap the same world positions around the view; walking or zooming
  // doesn't drag the flakes with the camera. Include high apartment shots.
  vec2 origin=cameraPosition.xz-vec2(viewMatrix[0].z,viewMatrix[2].z)*8.;
  vec2 xz=origin+mod(r.xy*42.+offset-origin+21.,42.)-21.;
  float bottom=max(0.,cameraPosition.y-19.);
  vec3 p=vec3(xz.x,bottom+mod(r.z*24.-speed*t-bottom,24.),xz.y);
  vec4 eye=viewMatrix*vec4(p,1.);
  float dist=-eye.z;
  float fade=smoothstep(.64,2.2,dist)*(1.-smoothstep(20.,36.,dist));
  float h=wxTop(p.xz);
  if(dist<.54||p.y<h+.015||fade<=0.){
   gl_Position=vec4(2.,2.,2.,1.);return;
  }
  float pixel=dist*2./(wxPixels*projectionMatrix[1][1]);
  float radius=snow?mix(.005,.017,r.w):hail?.009:.0018;
  float width=max(radius,pixel*(snow?1.13:.64));
  vec3 velocity=mat3(viewMatrix)*vec3(wind.x,-speed,wind.y);
  vec2 projected=velocity.xy+eye.xy*(velocity.z/dist);
  vec2 along=normalize(projected+vec2(.0001));
  float height=snow?width:hail?width*1.34:max(width*1.3,length(projected)*.012);
  coord=position.xy*2.;
  eye.xy+=along*height*coord.y+vec2(along.y,-along.x)*width*coord.x;
  alpha=fade*wxFall*(snow?.89:.56)*clamp(.65+.44*r.w,.3,1.);
  gl_Position=projectionMatrix*eye;
 }
`
const fragment=`
 uniform float wxKind,wxDay;
 varying float alpha;
 varying vec2 coord;
 void main(){
  float weight=1.-smoothstep(.035,1.,dot(coord,coord));
  if(wxKind==0.)weight*=.91+.48*coord.y;
  vec3 tint=mix(vec3(.21,.32,.5),vec3(.79,.875,.98),wxDay);
  gl_FragColor=vec4(tint,alpha*weight);
  #include <tonemapping_fragment>
  #include <colorspace_fragment>
 }
`
function drops(scene,u,small){
 const count=small?12500:21500
 const seeds=new Float32Array(count*4)
 let k=3825
 for(let j=0;j<seeds.length;j++){
  k=(Math.imul(k,1664525)+1013904223)>>>0
  seeds[j]=k/4294967296
 }
 const g=new T.InstancedBufferGeometry()
 const plane=new T.PlaneGeometry()
 g.setIndex(plane.index);g.setAttribute('position',plane.attributes.position)
 g.setAttribute('wxSeed',new T.InstancedBufferAttribute(seeds,4))
 const material=new T.ShaderMaterial({uniforms:u,transparent:true,depthWrite:false,vertexShader:heightField+vertex,fragmentShader:fragment})
 const field=new T.Mesh(g,material)
 field.name='Niederschlag';field.frustumCulled=false;field.renderOrder=8;field.visible=false
 scene.add(field)
 return field
}

export function makePrecipitation(scene,renderer){
 const u={wxTime:{value:0},wxFilm:{value:new T.Vector3()},wxPixels:{value:1},
  wxKind:{value:0},wxDay:{value:0},wxFall:{value:0},wxHeight:{value:null}}
 const coat=layer(scene,u),film=u.wxFilm.value
 const still=globalThis.matchMedia?.('(prefers-reduced-motion: reduce)')
 let field,roof,dirty=true,coated=false,span=0,wet=0,cover=0
 function set(view,day){
  // Diagram lighting still follows the sky, but its canvas has no GPU depth pass.
  if(renderer.diagram)return
  if(!coated){coat();coated=true}
  const {kind,fall=0}=view
  wet=kind==='rain'||kind==='hail'?1:kind==='snow'?.34:0
  cover=view.cover||0
  if(view.event)film.y=cover
  u.wxKind.value=kind==='snow'?1:kind==='hail'?2:0
  u.wxFall.value=fall
  u.wxDay.value=day
  if(!field&&(cover||wet)){
   field=drops(scene,u,renderer.domElement.width<900)
   roof=catchment(renderer,scene,field)
   u.wxHeight.value=roof.texture
  }
  if(field){
   field.visible=fall>0
   film.z=kind==='rain'?fall:0
  }
 }
 function tick(dt){
  if(renderer.diagram||!field||!(film.x||film.y||wet||cover))return false
  if(dirty&&(wet||cover)){roof.refresh();dirty=false}
  const reduced=!!still?.matches
  // Keep the storm independent of the meter's time-lapse multiplier.
  span+=Math.min(.2,dt)
  if(!dirty&&!reduced&&span<1/36&&film.x===wet&&film.y===cover)return false
  const moving=field.visible&&!reduced
  const step=Math.min(.18,span);span=0
  if(moving)u.wxTime.value+=step
  u.wxPixels.value=renderer.domElement.height
  const approach=(v,t,rise,fall)=>reduced?t:v<t?Math.min(t,v+rise*step):Math.max(t,v-fall*step)
  const beforeX=film.x,beforeY=film.y
  film.x=approach(film.x,wet,1.26,.22)
  film.y=approach(film.y,cover,.38,wet>.7?.39:.18)
  return moving||beforeX!==film.x||beforeY!==film.y
 }
 function clear(){
  u.wxFall.value=wet=cover=span=0;film.setScalar(0)
  if(field)field.visible=false
  dirty=true;coated=false
 }
 return {set,tick,clear,reframe:()=>{dirty=true;coated=false}}
}
