import * as T from 'three'
import {grade} from './scene-grade.js'

// Two independent channels of repeatable noise. The offline reflection
// probe is only 256 x 128. Keep it for materials, never stretch it across
// the visible sky. The cloud field costs 8 KiB plus mip levels.
function cloudNoise(){
 const size=64,bytes=new Uint8Array(size*size*2)
 let seed=2179
 for(let i=0;i<bytes.length;i++){
  seed=(Math.imul(seed,1664525)+1013904223)>>>0
  bytes[i]=seed>>>24
 }
 const t=new T.DataTexture(bytes,size,size,T.RGFormat)
 t.wrapS=t.wrapT=T.RepeatWrapping
 t.magFilter=T.LinearFilter;t.minFilter=T.LinearMipmapLinearFilter
 t.generateMipmaps=true;t.needsUpdate=true
 return t
}

const fragmentShader=`
 uniform sampler2D noiseMap;
 uniform vec3 sunDir;
 uniform float ambient,day,rose,blue,cloud,storm,snow;
 varying vec3 eye;

 // Broken cloud and a thinner veil crowd towards the horizon. An offset
 // sample towards the sun separates bright shoulders from shaded bases.
 vec2 clouds(vec3 ray,float y){
  vec2 p=.037*ray.xz/(.14+y);
  mat2 turn=mat2(1.71,1.19,-1.19,1.71);
  vec2 a=texture2D(noiseMap,p).rg;
  vec2 q=turn*p+.021*a;
  vec2 b=texture2D(noiseMap,q).rg;
  q=turn*q+.013*b;
  vec2 c=texture2D(noiseMap,q).rg;
  vec2 d=texture2D(noiseMap,turn*q).rg;
  vec2 e=texture2D(noiseMap,turn*turn*q).rg;
  vec2 bank=.44*a+.26*b+.16*c+.09*d+.05*e;
  float cover=smoothstep(.555,.705,bank.r+.293*cloud);
  float veil=smoothstep(.48,.78,bank.g)*(.19+.51*cloud);
  float shoulder=texture2D(noiseMap,p+.009*(sunDir.xz-ray.xz*max(.25,sunDir.y))).r;
  float sunlit=clamp(.24+1.27*(a.r-shoulder)+.47*bank.g+.25*(1.-cover),0.,1.);
  return vec2(mix(veil,1.,cover),sunlit);
 }
 float star(vec3 v){
  vec3 tile=v*375.;
  float n=fract(sin(dot(floor(tile),vec3(127.1,311.7,74.7)))*43758.5453);
  float spot=max(0.,1.-length(fract(tile)-.5)*2.);
  return smoothstep(.994,1.,n)*spot*spot;
 }
 void main(){
  vec3 v=normalize(eye);
  float y=max(0.,v.y);
  vec2 bank=clouds(v,y);
  float grey=smoothstep(.35,1.,cloud);
  float haze=exp(-6.2*y);
  float angle=1.-clamp(dot(v,sunDir),0.,1.);
  float toward=exp(-2.8*angle);

  vec3 sky=mix(vec3(.045,.209,.591),vec3(.92,1.35,1.78),haze);
  sky+=vec3(.48,.46,.38)*toward;
  vec3 cloudLight=mix(vec3(.44,.55,.72),vec3(2.94,2.88,2.72),bank.y*bank.y);
  vec3 sunset=mix(vec3(.092,.20,.43),vec3(1.82,.79,.36),exp(-3.9*y));
  sunset+=vec3(2.3,.73,.11)*toward*exp(-3.*y);
  sky=mix(sky,sunset,rose);
  cloudLight=mix(cloudLight,mix(vec3(.32,.23,.27),vec3(2.96,1.41,.63),bank.y),rose);
  vec3 overcast=mix(vec3(.23,.31,.44),vec3(.96,1.10,1.23),haze);
  overcast*=1.+.42*toward;
  sky=mix(sky,overcast,grey);
  cloudLight=mix(cloudLight,overcast*(.64+.88*bank.y),grey);
  vec3 skyDay=mix(sky,cloudLight,bank.x*(1.-.72*haze));
  skyDay*=1.-.46*storm+.63*snow;

  vec3 dusk=mix(vec3(.004,.008,.024),vec3(.034,.051,.081),haze);
  dusk+=blue*mix(vec3(.004,.022,.081),vec3(.19,.084,.085),haze);
  dusk*=1.-bank.x*(.52-.57*bank.y);
  if(sunDir.y<-.035&&cloud<1.){
   float stars=(1.-smoothstep(-.17,-.035,sunDir.y))*(1.-bank.x)*(1.-cloud);
   dusk+=vec3(.5,.65,1.)*star(v)*smoothstep(.055,.32,y)*stars;
  }
  vec3 col=mix(dusk,skyDay,day*day);

  // The actual solar vector is also the centre of the forward scatter,
  // bright inner aureole and disc. Cloud edges catch the remaining light.
  float visible=(1.-grey)*smoothstep(-.032,.04,sunDir.y);
  float disc=1.-smoothstep(.003,.0064,length(v-sunDir));
  float halo=exp(-15.*angle)+2.4*exp(-460.*angle);
  vec3 tint=mix(vec3(1.,.87,.66),vec3(1.,.43,.13),rose);
  col+=tint*visible*(halo*(1.-.48*bank.x)+16.*disc*(1.-.97*bank.x));
  gl_FragColor=vec4(col*ambient,1.);
  #include <tonemapping_fragment>
  #include <colorspace_fragment>
 }
`

const smooth=T.MathUtils.smoothstep
const clearHorizon=new T.Color(0xb7d2ea),rainHorizon=new T.Color(0x899cae),snowHorizon=new T.Color(0xd0d8dd)
const sunsetHorizon=new T.Color(0xf8b389),duskHorizon=new T.Color(0x656f93),nightHorizon=new T.Color(0x273953)
const noon=new T.Color(0xfff0d7),gold=new T.Color(0xffca87),overcast=new T.Color(0xe4eff7)
const skylight=new T.Color(0x8bc2ff),bounce=new T.Color(0xceae86),wetGround=new T.Color(0x938f86)
const moon=new T.Vector3(-12,14,9)

// Both construction and time-of-day views use this single rig. Only
// presentation values are computed here. The supplied sun vector and
// weather event remain owned by the energy and weather models.
export function makeDaySky(scene,sun){
 const hemi=scene.children.find(c=>c.isHemisphereLight)
 const uniforms={noiseMap:{value:cloudNoise()},sunDir:{value:new T.Vector3()},ambient:{value:.98},
  day:{value:1},rose:{value:0},blue:{value:0},cloud:{value:0},storm:{value:0},snow:{value:0}}
 const sky=new T.Mesh(new T.BoxGeometry(2,2,2),new T.ShaderMaterial({
  uniforms,depthWrite:false,side:T.BackSide,fragmentShader,
  vertexShader:`
   varying vec3 eye;
   void main(){
    eye=position;
    gl_Position=(projectionMatrix*vec4(mat3(viewMatrix)*position,1.)).xyww;
   }`
 }))
 // Draw after opaque objects so the depth test skips hidden sky pixels.
 sky.frustumCulled=false;sky.renderOrder=100;sky.raycast=()=>{}
 scene.add(sky)
 let mist=0
 function illuminate(direction,weather,kind,view){
  const y=direction.y,day=smooth(y,-.15,.22)
  const blue=smooth(y,-.20,-.075)*(1-smooth(y,-.075,.064))
  const snow=kind==='snow'?(view?.fall??1):0
  const storm=kind==='fog'?(view?.mist??1):kind==='rain'||kind==='hail'?1:snow
  const base=kind==='snow'||kind==='fog'?weather:kind
  const cloud=T.MathUtils.lerp(base==='cloudy'?.88:base==='normal'?.29:.04,1,storm)
  const grey=smooth(cloud,.35,1)
  const rose=smooth(y,-.09,.035)*(1-smooth(y,.035,.40))*(1-.88*grey)
  uniforms.sunDir.value.copy(direction)
  uniforms.day.value=day;uniforms.blue.value=blue;uniforms.rose.value=rose
  uniforms.cloud.value=cloud;uniforms.storm.value=storm;uniforms.snow.value=snow

  sun.position.copy(sun.target.position).addScaledVector(direction,23)
  sun.color.setHex(0xff8e43).lerp(gold,smooth(y,.02,.28)).lerp(noon,smooth(y,.21,.61)).lerp(overcast,grey)
  sun.intensity=4.64*smooth(y,-.009,.195)*(1-.98*cloud**1.25)*grade.sun
  if(y<-.065){
   sun.position.copy(sun.target.position).add(moon)
   sun.color.setHex(0x92baff)
   sun.intensity=.445*(1-smooth(y,-.31,-.065))*(1-.57*cloud)*grade.sun
  }
  // Daylight is split into direct sun, cool skylight and a softer warm
  // ground return. In cloud, the sky becomes the main source of light.
  scene.environmentIntensity=(.063+day*(.32-.093*storm))*grade.sky
  hemi.color.setHex(0x7aa5dc).lerp(skylight,day).lerp(overcast,day*grey)
  hemi.groundColor.setHex(0x263552).lerp(bounce,day).lerp(wetGround,day*grey).lerp(snowHorizon,day*snow)
  hemi.intensity=(.245+.30*blue+day*(.345+.66*grey-.29*storm+.36*snow))*grade.sky
  scene.fog.color.copy(nightHorizon).lerp(duskHorizon,blue).lerp(clearHorizon,day)
   .lerp(sunsetHorizon,.78*rose).lerp(rainHorizon,(.43*grey+.57*storm)*day).lerp(snowHorizon,snow*day)
  mist=.003*rose+.002*grey+(kind==='fog'?.05:kind==='snow'?.022:.014)*storm
  return day
 }
 // Limit haze in front of the subject when a narrow portrait camera
 // backs away, while preserving the falloff beyond the lot.
 const airDensity=distance=>Math.min(.012,.153/Math.max(1,distance))+mist*Math.min(1,14/Math.max(1,distance))
 return {illuminate,airDensity}
}
