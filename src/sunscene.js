import * as T from 'three'
import {grade} from './scene-grade.js'
import {V,Y,rad,litWindows} from './art.js'
import {makePrecipitation} from './weather-field.js'

// The roof faces local +Z, positive azimuth turns it westward. Use the same
// solar vector as the production model for the light, sky and moving shadows.
export function makeSunClock(scene,sun,invalidate,renderer){
 const weatherField=makePrecipitation(scene,renderer)
 const hemi=scene.children.find(c=>c.isHemisphereLight)
 const original={sun:sun.position.clone(),tint:sun.color.clone(),power:sun.intensity,
  sky:scene.background,env:scene.environmentIntensity,ambient:hemi.intensity,
  hcolor:hemi.color.clone(),gcolor:hemi.groundColor.clone(),fog:scene.fog.color.clone()}
 let active=false,mist=0
 const rainHorizon=new T.Color(0x99aab5),snowHorizon=new T.Color(0xd0d8dd)
 const direction=V(),warm=new T.Color(0xff9a52),midday=new T.Color(0xfff2df)
 const evening=new T.Color(0xffba86),night=new T.Color(0x293d68),cool=new T.Color(0x9dbcff)
 const uniforms={sunDir:{value:direction},ambient:{value:1},haze:{value:0},cloud:{value:0},sky:{value:original.sky},storm:{value:0},snow:{value:0}}
 const dome=new T.Mesh(new T.SphereGeometry(110,44,22),new T.ShaderMaterial({
  uniforms,depthWrite:false,side:T.BackSide,
  vertexShader:`
    varying vec3 eye;
    void main(){
     eye=position;
     gl_Position=(projectionMatrix*vec4(mat3(viewMatrix)*position,1.)).xyww;
    }`,
  fragmentShader:`
    uniform sampler2D sky;
    uniform vec3 sunDir;
    uniform float ambient,haze,cloud,storm,snow;
    varying vec3 eye;
    float star(vec3 v) {
     vec3 tile=v*260.;
     vec3 c=floor(tile);
     float n=fract(sin(dot(c,vec3(127.1,311.7,74.7)))*43758.5453);
     return step(.984,n)*pow(max(0.,1.-length(fract(tile)-.5)*2.),2.);
    }
    void main(){
     vec3 v=normalize(eye);
     float y=max(v.y,0.);
     float glow=clamp(dot(v,sunDir)*.5+.5,0.,1.);
     vec2 st=vec2(fract(atan(v.z,v.x)/6.2831853+.5-.36287),asin(v.y)/3.141593+.5);
     vec3 skyTex=min(texture2D(sky,st).rgb,vec3(2.4));
     vec3 skyDay=mix(skyTex,vec3(dot(skyTex,vec3(.2126,.7152,.0722))),cloud*.65);
     // Keep a milky horizon, with cooler clear air above the rooftops.
     // Leave the cloud highlights and the storm palette intact.
     float clearAir=(1.-cloud)*smoothstep(.0,.48,y)*(1.-smoothstep(.58,1.42,skyTex.r));
     skyDay*=mix(vec3(1.),vec3(.57,.84,1.21),clearAir);
     float overcast=clamp(dot(skyTex,vec3(.18,.66,.16)),0.,1.4);
     vec3 slate=mix(vec3(.48,.57,.65),vec3(.17,.23,.31),smoothstep(.0,.75,y));
     skyDay=mix(skyDay,slate*(.68+.46*overcast+.48*snow),storm);
     vec3 dark=mix(vec3(.038,.065,.115),vec3(.003,.008,.032),smoothstep(0.,.61,y));
     dark+=vec3(.64,.77,1.)*star(v)*smoothstep(.0,.24,y)*(1.-cloud);
     vec3 col=mix(dark,skyDay,ambient);
     col+=haze*vec3(1.,.32,.08)*exp(-5.*y)*(.16+1.66*pow(glow,6.));
     col+=vec3(1.,.75,.43)*pow(glow,350.)*(1.-cloud)*ambient;
     col+=vec3(5.,3.2,2.)*smoothstep(.99995,.999992,glow)*(1.-cloud)*smoothstep(-.04,.02,sunDir.y);
     gl_FragColor=vec4(col,1.);
     #include <tonemapping_fragment>
     #include <colorspace_fragment>
    }`
 }))
 dome.frustumCulled=false;dome.renderOrder=-10;dome.visible=false;scene.add(dome)
 function set(solar,azimuth,weather,preview){
  if(!active){active=true;dome.visible=true;scene.background=null}
  direction.set(solar.west,solar.up,solar.south).normalize().applyAxisAngle(Y,-rad(azimuth))
  const y=direction.y,smooth=T.MathUtils.smoothstep,day=smooth(y,-.15,.22)
  const rose=smooth(y,-.18,.015)*(1-smooth(y,.015,.32)),noon=smooth(y,.02,.57)
  const view=preview||{kind:weather},kind=view.kind
  const snow=kind==='snow'?1:0
  const storm=snow?view.fall:kind==='rain'||kind==='hail'?1:kind==='fog'?view.mist:0
  const sky=storm?weather:kind==='snow'?weather:kind
  const cloud=T.MathUtils.lerp(sky==='cloudy'?.86:sky==='normal'?.29:.04,1,storm)
  uniforms.storm.value=storm;uniforms.snow.value=snow
  mist=(kind==='fog'?.05:snow?.022:.014)*storm
  if(preview)weatherField.set(view,day)
  else weatherField.clear()
  uniforms.ambient.value=day*(.98-.48*cloud)
  uniforms.haze.value=rose*(1-.57*cloud);uniforms.cloud.value=cloud
  sun.position.copy(sun.target.position).addScaledVector(direction,23)
  sun.color.copy(warm).lerp(midday,noon)
  sun.intensity=3.48*smooth(y,-.01,.31)*(1-.93*cloud)*grade.sun
  // A low blue fill keeps the mounting edges readable in the night scene.
  if(y<-.065){
   sun.position.copy(sun.target.position).add(V(-12,14,9))
   sun.color.setHex(0x98baff)
   sun.intensity=.43*(1-smooth(y,-.32,-.065))*(1-.55*storm)*grade.sun
  }
  // Preserve directional skylight in the shade. Diffuse fill increases as
  // the sky closes over, without changing the simulation's solar inputs.
  scene.environmentIntensity=(.105+day*(.625-.18*cloud))*grade.sky
  hemi.color.copy(cool).lerp(original.hcolor,day)
  hemi.groundColor.copy(night).lerp(original.gcolor,day)
  hemi.intensity=(.32+(.31*cloud-.10)*day)*grade.sky
  scene.fog.color.copy(night).lerp(original.fog,day).lerp(evening,rose*.74)
  scene.fog.color.lerp(snow?snowHorizon:rainHorizon,storm*day)
  litWindows(1-day);invalidate()
 }
 function reset(){
  if(!active)return
  active=false;dome.visible=false;scene.background=original.sky
  weatherField.clear();mist=0
  scene.environmentIntensity=original.env;scene.fog.color.copy(original.fog)
  sun.intensity=original.power;sun.position.copy(original.sun);sun.color.copy(original.tint)
  hemi.color.copy(original.hcolor);hemi.groundColor.copy(original.gcolor);hemi.intensity=original.ambient
  litWindows(0);invalidate()
 }
 return {set,reset,tick:weatherField.tick,reframe:weatherField.reframe,get mist(){return mist}}
}
