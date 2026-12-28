// Visual weather only. An explicit January loss experiment takes priority.
import {wetFrame} from './lab-precip-record.js'
import * as T from 'three'

const dry={snow:0,wet:0,fall:0}
export function weatherFrame(p,frame,mode='auto'){
 if(mode==='clear'||mode==='cloudy')return dry
 const kind=frame.weather??p.weather
 if(mode==='rain'||mode==='auto'&&kind==='rain'&&!(p.incident==='snow'&&frame.day>=11&&frame.day<14))return {snow:0,wet:1,fall:1}
 if(mode==='snow'||mode==='auto'&&kind==='snow')return {snow:.92-.08*frame.sun.light,wet:.16,fall:1}
 if(p.incident!=='snow'||frame.day<11||frame.day>=14)return wetFrame(p,frame)||dry
 // Scrubbing or reversing time yields the same snow cover. A front passes
 // on 12 Jan. Thaw leaves patches of slush and finally damp paving.
 const age=frame.day-11+(frame.minute+2.5)/1440
 const snow=1-T.MathUtils.smoothstep(age,.36,2.88)
 return {snow,wet:(1-snow)*(1-T.MathUtils.smoothstep(age,2.32,3)),fall:1-T.MathUtils.smoothstep(age,.5,1.14)}
}

// World-space noise anchors the melting edge and wet patches to the roof,
// lawn and paving, including instanced objects and rotated modules.
const patchFunctions=`
uniform vec4 uLabStorm;
uniform float uLabFlatRoof;
float labHash(vec2 p){
 vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
 q+=dot(q,q.yzx+33.33);
 return fract((q.x+q.y)*q.z);
}
float labNoise(vec2 p){
 vec2 i=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(labHash(i),labHash(i+vec2(1.,0.)),f.x),
            mix(labHash(i+vec2(0.,1.)),labHash(i+1.),f.x),f.y);
}
`
const coating=`
vec3 labPos=cameraPosition-vViewPosition*mat3(viewMatrix);
float labUp=(normal*mat3(viewMatrix)).y;
#ifdef PHONG
 vec2 beadFootprint=fwidth(vLabPanel)*vec2(79.,45.);
 float beadDetail=1.-smoothstep(.19,.82,max(beadFootprint.x,beadFootprint.y));
#endif
if(labUp>.06){
 vec2 patchUV=labPos.xz+labPos.y*vec2(.34,-.53);
 float broad=labNoise(patchUV*1.52),fine=labNoise(patchUV*5.7);
 float mottling=.59*broad+.28*fine+.13*labNoise(patchUV*31.);
 float slope=smoothstep(.06,.9,labUp);
 float cover=uLabStorm.x*(.43+.58*slope);
 #ifdef PHONG
  // Snow slides down tilted glass, collecting just above the lower lip.
  float lip=1.-smoothstep(-.4,.02,vLabPanel.y);
  cover*=mix(.16,.42,slope)+.47*lip;
 #endif
 float snow=smoothstep(.88,1.09,mottling+cover)*smoothstep(.06,.47,labUp)*smoothstep(0.,.14,cover);
 float wet=uLabStorm.y*(1.-snow)*smoothstep(.06,.5,labUp);
 float pools=smoothstep(.49,.71,mottling)*smoothstep(.89,.99,labUp);
 // On the flat membrane, give water a broad low-contrast sheen. Reserve
 // the fine, bright broken edge for actual snow. Leave metal flashings alone.
 if(uLabFlatRoof>.5)pools=.46*smoothstep(.33,.80,mix(broad,fine,.2))*smoothstep(.89,.99,labUp);
 #ifdef LAB_PERMEABLE
  pools=0.;
 #endif
 diffuseColor.rgb*=1.-wet*(.21+.23*pools);
 diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.77,.85,.94)*(.8+.34*mottling),snow*.95);
 #ifdef STANDARD
  roughnessFactor=mix(roughnessFactor,.41-.29*pools,wet);
  roughnessFactor=mix(roughnessFactor,.87,snow);
  metalnessFactor*=1.-snow;
 #endif
 float fresnel=pow(1.-clamp(dot(normal,normalize(vViewPosition)),0.,1.),3.);
 float reflection=(.015+.25*fresnel)*(.35+1.4*pools);
 #ifdef LAB_PERMEABLE
  reflection*=.04;
 #endif
 #ifdef PHONG
  if(uLabStorm.w>0. && beadDetail>0.){
   vec2 glass=vLabPanel*vec2(79.,45.);
   glass.y+=uLabStorm.w*labHash(vec2(floor(glass.x),1.))*.39;
   vec2 ids=floor(glass);
   vec2 bead=fract(glass)-.24-vec2(labHash(ids),labHash(ids+27.))*.52;
   bead.y*=.77;
   float drop=1.-smoothstep(.02,.16,length(bead));
   reflection+=.12*beadDetail*drop*smoothstep(.45,.83,labHash(ids-15.));
  }
 #endif
 if(uLabStorm.w>0. && pools>.01){
  vec2 drops=labPos.xz*4.2;
  float phase=fract(uLabStorm.w*2.7+labHash(floor(drops)));
  float delta=abs(length(fract(drops)-.5)-phase*.44);
  reflection+=.09*pools*(1.-phase)*(1.-smoothstep(.005,.042,delta));
 }
 totalEmissiveRadiance+=vec3(.53,.71,.88)*wet*reflection*uLabStorm.z;
}
`

function outdoorCoating(outdoor,storm){
 const pool=new Map(),swaps=[]
 outdoor.traverse(obj=>{
  const m=obj.material
  if(!(m?.isMeshStandardMaterial||m?.isMeshPhongMaterial)||m.transparent||m.userData.weatherSkip||
     m.emissive?.getHex()||m.alphaTest>0||!m.visible)return
  if(!pool.has(m)){
   const copy=m.clone()
   if(m.userData.permeable)copy.defines={...copy.defines,LAB_PERMEABLE:1}
   copy.customProgramCacheKey=()=>m.customProgramCacheKey()+'-lab-precipitation'
   copy.onBeforeCompile=(shader,renderer)=>{
    m.onBeforeCompile(shader,renderer)
    shader.uniforms.uLabStorm=storm
    shader.uniforms.uLabFlatRoof={value:m.userData.flatRoof?1:0}
    if(m.isMeshPhongMaterial){
     const uv='varying vec2 vLabPanel;\n'
     shader.vertexShader=uv+shader.vertexShader.replace('#include <begin_vertex>',`
      #include <begin_vertex>
      vLabPanel=position.xy;
      #ifdef USE_INSTANCING
       if(abs(instanceMatrix[1].y)<abs(instanceMatrix[0].y))vLabPanel=position.yx;
      #endif
     `)
     shader.fragmentShader=uv+shader.fragmentShader
    }
    shader.fragmentShader=patchFunctions+shader.fragmentShader.replace('#include <emissivemap_fragment>',
     '#include <emissivemap_fragment>\n'+coating)
   }
   pool.set(m,copy)
  }
  swaps.push({obj,m,coat:pool.get(m)})
 })
 let enabled=false
 function set(on){
  if(on===enabled)return
  for(const {obj,m,coat} of swaps)obj.material=on?coat:m
  enabled=on
 }
 return {set,dispose(){set(false);for(const m of pool.values())m.dispose()}}
}

// One instanced draw per outdoor viewport. A moving, wrapped volume keeps
// the drops world-anchored as the viewer orbits. Depth testing hides the
// parts behind the façade and the array. Distances are in metres.
function particles(){
 const count=2480,g=new T.InstancedBufferGeometry()
 const seed=new Float32Array(count*4)
 let n=873321
 for(let i=0;i<seed.length;i++){
  n=(Math.imul(n,1664525)+1013904223)>>>0
  seed[i]=n/4294967296
 }
 g.setAttribute('seed',new T.InstancedBufferAttribute(seed,4))
 g.setAttribute('position',new T.Float32BufferAttribute([-1,-1,0,1,-1,0,1,1,0,-1,1,0],3))
 g.setIndex([0,1,2,0,2,3])
 g.instanceCount=count
 const material=new T.ShaderMaterial({
  depthTest:true,depthWrite:false,transparent:true,toneMapped:false,
  uniforms:{volume:{value:new T.Vector4()},wind:{value:new T.Vector2()},state:{value:new T.Vector4()}},
  vertexShader:`
   attribute vec4 seed;
   uniform vec4 volume,state;
   uniform vec2 wind;
   varying vec2 vShape;
   varying float vOpacity;
   void main(){
    float time=state.x,flake=state.y,span=volume.w;
    float speed=mix(5.1+2.9*seed.w,.52+.72*seed.w,flake);
    vec3 velocity=vec3(wind.x,-speed,wind.y);
    vec3 p=seed.xyz*span+velocity*time;
    p.xz+=flake*.115*vec2(sin(time*1.4+seed.y*58.),cos(time*1.86+seed.x*48.));
    p=volume.xyz+mod(p-volume.xyz,span)-.5*span;
    vec3 v=(viewMatrix*vec4(p,1.)).xyz;
    float d=max(.01,-v.z);
    vec3 drift=mat3(viewMatrix)*velocity;
    vec2 flow=drift.xy+v.xy*(drift.z/d);
    float along=length(flow);
    vec2 axis=mix(flow/max(.001,along),vec2(0.,1.),flake);
    float size=mix(.0007+.00055*seed.w,.0024+.0056*seed.w,flake);
    float width=clamp(size,d*mix(.00122,.0016+.001*seed.w,flake),d*.005);
    float len=mix(min(.008*along+d*.0035,d*.023),width,flake);
    v.xy+=position.y*axis*len+position.x*vec2(axis.y,-axis.x)*width;
    vOpacity=smoothstep(.01,.13,p.y)*smoothstep(.04,.26,d/span)*
      (1.-smoothstep(.82,1.2,d/span))*(.32+.68*seed.w)*state.z;
    vShape=position.xy;
    gl_Position=projectionMatrix*vec4(v,1.);
   }`,
  fragmentShader:`
   uniform vec4 state;
   varying vec2 vShape;
   varying float vOpacity;
   void main(){
    float f=state.y;
    float alpha=mix((1.-smoothstep(.05,1.,abs(vShape.x)))*(1.-smoothstep(.2,1.,abs(vShape.y))),
       1.-smoothstep(.25,1.,length(vShape)),f);
    gl_FragColor=vec4(mix(vec3(.64,.77,.89),vec3(.92,.97,1.),f)*(.45+.55*state.w),
       vOpacity*alpha*mix(.51,.98,f));
    #include <colorspace_fragment>
   }`
 })
 const obj=new T.Mesh(g,material)
 obj.frustumCulled=false;obj.renderOrder=8
 return obj
}

const rainy=new T.Color(0x849aab),wintry=new T.Color(0xb7c9d4),dusk=new T.Color(0x203045)
export function precipitation(scene,body,p){
 const storm={value:new T.Vector4()},focus=new T.Vector3(),haze=new T.Color()
 let coat,drops
 function update(frame,mode,time,eye,center,sky,sun){
  const w=body.homeRoot.visible?dry:weatherFrame(p,frame,mode)
  if(drops)drops.visible=false
  if(!body.homeRoot.visible&&(mode==='cloudy'||(!mode||mode==='auto')&&(frame.weather??p.weather)==='cloudy')){
   sun.intensity*=.2
   scene.background.lerp(haze.lerpColors(dusk,rainy,frame.sun.light),.72)
   scene.fog.color.copy(scene.background)
  }
  if(!w.snow&&!w.wet){
   coat?.set(false)
   return false
  }
  const day=frame.sun.light,snow=w.snow>0,dist=eye.position.distanceTo(center)
  storm.value.set(w.snow,w.wet,.18+.82*day,!snow&&w.fall?time:0)
  coat??=outdoorCoating(body.panelRoot.parent,storm)
  coat.set(true)
  if(!w.fall)return false
  if(!drops){drops=particles();scene.add(drops)}
  const u=drops.material.uniforms
  drops.visible=true
  const span=Math.max(2.5,dist*1.24)
  focus.lerpVectors(eye.position,center,.69)
  u.volume.value.set(focus.x,focus.y,focus.z,span)
  const speed=Math.min(5,p.wind??1.5)*(snow?.32:.84)
  const wind=(p.azimuth+21)*Math.PI/180
  u.wind.value.set(-speed*Math.cos(wind),-speed*Math.sin(wind))
  u.state.value.set(time,Number(snow),w.fall,day)
  sky.intensity*=1-w.fall*(snow?.07:.15)
  sun.intensity*=1-.88*w.fall
  scene.background.lerp(haze.lerpColors(dusk,snow?wintry:rainy,day),w.fall*.92)
  scene.fog.color.copy(scene.background)
  scene.fog.near=T.MathUtils.lerp(scene.fog.near,Math.max(3,dist*.6),w.fall)
  scene.fog.far=T.MathUtils.lerp(scene.fog.far,dist*1.2+(snow?24:33),w.fall)
  return true
 }
 return {update,dispose(){
  coat?.dispose()
  if(drops){drops.removeFromParent();drops.geometry.dispose();drops.material.dispose()}
 }}
}
