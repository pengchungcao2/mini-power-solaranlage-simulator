// The plot, the build, the offline drawing and the comparison all address
// the same swatches. An absent key keeps the house type's original material.
import {Color} from 'three'

export const paintSwatches={
 exterior:{sand:0xd9ae79,stone:0x899097,ivory:0xf2e5c7},
 roof:{terracotta:0xba5638,slate:0x434d5b,brown:0x664334},
 frame:{white:0xf4f3ec,anthracite:0x343b41,oak:0xab7346}
}
export function exteriorFinish(input){
 const result={}
 for(const [key,swatches] of Object.entries(paintSwatches)){
  const value=input?.[key]
  if(typeof value==='string'&&Object.hasOwn(swatches,value))result[key]=value
 }
 return Object.keys(result).length?result:null
}

// Keep the diffuse scan, the metric UV projection, the baked shadows and
// the original normal/roughness maps. Only the pigment changes. Cache by
// source material so switching houses never repaints the neighbouring ones.
const samples=new WeakMap()
export function stainedMaterial(source,hex,average){
 if(!hex||!source?.isMaterial)return source
 if(!samples.has(source))samples.set(source,new Map())
 const swatches=samples.get(source),key=hex+'/'+average
 if(swatches.has(key))return swatches.get(key)
 const m=source.clone(),original=source.onBeforeCompile.bind(source)
 const base=source.customProgramCacheKey(),tone=new Color(hex)
 const split=source.userData.boardStart
 const exposure=Number.isFinite(split)?'mix(.62,.26,step('+split.toFixed(5)+',wallPoint.y))':average.toFixed(5)
 m.userData.finishColor=hex
 m.customProgramCacheKey=()=>base+'-pigment-'+key
 m.onBeforeCompile=(shader,renderer)=>{
  original(shader,renderer)
  shader.uniforms.finishTone={value:tone}
  shader.fragmentShader='uniform vec3 finishTone;\n'+shader.fragmentShader.replace('#include <color_fragment>',`
   float reflectanceY=dot(diffuseColor.rgb,vec3(.2126,.7152,.0722));
   vec3 tintGrain=diffuseColor.rgb-vec3(reflectanceY);
   float grainLight=clamp(reflectanceY/${exposure},.04,2.4);
   diffuseColor.rgb=max(vec3(.002),finishTone*(.22+.78*grainLight)+.075*tintGrain);
   #include <color_fragment>
  `)
 }
 swatches.set(key,m)
 return m
}
export function paintedWall(base,style,finish){
 return stainedMaterial(base,paintSwatches.exterior[finish?.exterior],style==='putz'?.62:style==='klinker'?.16:.26)
}
export function paintedRoof(base,finish,flat=false){
 return stainedMaterial(base,paintSwatches.roof[finish?.roof],flat?.24:.13)
}

// 143 mm exposed courses on both the full shell and the instanced
// comparison geometry. The latter already has a metric projection matrix.
export function boardCladding(shader,scan,low=false,instanced=false){
 shader.uniforms.boardScan={value:scan}
 const projection=instanced?'vec3(axis.x>.7?point.z:point.x,point.y,0.)':'position'
 shader.vertexShader='varying vec3 wallPoint;\n'+shader.vertexShader.replace(
  '#include <begin_vertex>', '#include <begin_vertex>\nwallPoint='+projection+';')
 shader.fragmentShader='varying vec3 wallPoint;\nuniform sampler2D boardScan;\n'+
  shader.fragmentShader.replace('#include <map_fragment>',`
   #include <map_fragment>
   float y=wallPoint.y-${low?'0.33':'3.038'};
   float course=floor(y/.143);
   float t=fract(y/.143);
   float edge=max(.008,fwidth(y)/.143);
   vec3 grain=texture2D(boardScan,vec2(wallPoint.y*.97+.21*cos(course*9.),
                 wallPoint.x*.34+.43*sin(course*41.7))).rgb;
   // A narrow shadow gap is shared by adjacent boards. Fade the two
   // edges together when a course approaches one screen pixel.
   float jointWidth=min(.5,edge*.5);
   float seam=1.-smoothstep(.034-jointWidth,.034+jointWidth,min(t,1.-t));
   float cut=1.-.78*seam*min(1.,.092/edge);
   float lip=.12*max(0.,1.-abs(t-.947)*19.)*(1.-smoothstep(.06,.45,edge));
   float variation=1.+.081*sin(course*1.713)+.04*cos(course*11.37);
   vec3 slats=grain*vec3(3.34,3.87,2.99)*variation*(cut+lip);
   float joint=1.-.33*exp(-abs(y)*51.);
   diffuseColor.rgb=joint*mix(diffuseColor.rgb,slats,smoothstep(-.008,.001,y));
  `)
}
