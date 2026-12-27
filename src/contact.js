import * as T from 'three'

// Short-range contact darkening on solid geometry. This is a still-photo pass.
// It uses the actual depth/normal field of the chosen camera, not painted marks
// on the windows or modules. Never run this loop during touch or time lapse.
const vertexShader=`
 varying vec2 st;
 void main(){st=uv;gl_Position=vec4(position.xy,0.,1.);}
`
const shared=`
 varying vec2 st;
 uniform sampler2D zView;
 uniform vec2 pitch;
 uniform mat4 unproject;
 vec3 positionAt(vec2 uv){
  float z=textureLod(zView,uv,0.).r;
  vec4 v=unproject*vec4(vec3(uv,z)*2.-1.,1.);
  return v.xyz/v.w;
 }
`
const ambient=shared+`
 uniform sampler2D normals;
 uniform float radiusPx;
 void main(){
  vec3 p=positionAt(st);
  float away=-p.z;
  if(away>42.){gl_FragColor=vec4(0.);return;}
  vec3 n=normalize(textureLod(normals,st,0.).xyz*2.-1.);
  float radius=clamp(away*.029,.085,.38);
  float footprint=clamp(radiusPx*radius/away,3.,56.);
  // Interleave sparse disk directions across adjacent pixels. Reject
  // occluders beyond the chosen scene distance and nearly tangent samples.
  float phi=6.2831853*fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
  vec2 dir=vec2(cos(phi),sin(phi));
  float sum=0.;
  for(int j=0;j<16;j++){
   float t=(float(j)+.75)/16.;
   vec2 uv=st+pitch*floor(dir*(1.+footprint*t*t)+.5);
   vec3 delta=positionAt(uv)-p;
   float len=max(length(delta),.0001);
   float facing=max(0.,(dot(delta,n)-.0018)/len-.075);
   sum+=facing*(1.-smoothstep(.15,1.,len/radius));
   dir=mat2(-.73737,.67549,-.67549,-.73737)*dir;
  }
  float obstruction=min(.36,sum*.079)*(1.-smoothstep(25.,42.,away));
  gl_FragColor=vec4(vec3(obstruction),1.);
 }
`
const resolve=shared+`
 uniform sampler2D darkening;
 void main(){
  float z=positionAt(st).z;
  float weight=0.,shadow=0.;
  for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
   vec2 uv=st+vec2(float(x),float(y))*pitch;
   float dz=abs(positionAt(uv).z-z);
   float w=(1.-smoothstep(.002,-z*.006+.006,dz))/(1.+float(x*x+y*y));
   weight+=w;
   shadow+=w*textureLod(darkening,uv,0.).r;
  }
  gl_FragColor=vec4(.025,.028,.034,shadow/max(.01,weight));
 }
`
export function photoContact(renderer,scene,camera){
 let view,shade,blocked=false
 const size=new T.Vector2(),normal=new T.MeshNormalMaterial({side:T.DoubleSide})
 const uniforms={normals:{value:null},zView:{value:null},darkening:{value:null},pitch:{value:new T.Vector2()},
  radiusPx:{value:0},unproject:{value:camera.projectionMatrixInverse}}
 const projection=new T.OrthographicCamera(-1,1,1,-1,0,1)
 const pass=fragmentShader=>new T.ShaderMaterial({vertexShader,fragmentShader,uniforms,
  transparent:fragmentShader===resolve,depthWrite:false,depthTest:false,toneMapped:false})
 const gather=pass(ambient),blur=pass(resolve),card=new T.Mesh(new T.PlaneGeometry(2,2),gather)
 card.frustumCulled=false
 function release(){
  view?.dispose();shade?.dispose()
  view=shade=uniforms.zView.value=uniforms.normals.value=uniforms.darkening.value=null
 }
 function run(){
  if(blocked||!renderer.capabilities.isWebGL2)return
  renderer.getDrawingBufferSize(size)
  const scale=Math.min(1,Math.sqrt((size.x<size.y?580000:1280000)/(size.x*size.y)))
  const w=Math.max(2,Math.round(size.x*scale)),h=Math.max(2,Math.round(size.y*scale))
  if(!view||view.width!==w||view.height!==h){
   release()
   view=new T.WebGLRenderTarget(w,h,{depthTexture:new T.DepthTexture(w,h),
    minFilter:T.NearestFilter,magFilter:T.NearestFilter})
   // The bilateral resolve only reads the scalar occlusion channel.
   shade=new T.WebGLRenderTarget(w,h,{depthBuffer:false,format:T.RedFormat})
   uniforms.zView.value=view.depthTexture
   uniforms.normals.value=view.texture
   uniforms.darkening.value=shade.texture
   uniforms.pitch.value.set(1/w,1/h)
  }
  uniforms.radiusPx.value=h*.5*camera.projectionMatrix.elements[5]
  const skip=[],auto=renderer.autoClear,override=scene.overrideMaterial,bg=scene.background
  const screen=renderer.getRenderTarget()
  try{
   scene.traverseVisible(obj=>{
    // Exclude the sky, contact decals and the transparent parts of foliage.
    if(obj.material&&(!obj.isMesh||obj.material.alphaTest||!obj.material.depthWrite||obj.material.transparent)){
     skip.push(obj);obj.visible=false
    }
   })
   scene.background=null;scene.overrideMaterial=normal
   renderer.setRenderTarget(view)
   renderer.render(scene,camera)
   renderer.setRenderTarget(shade);card.material=gather
   renderer.render(card,projection)
   renderer.setRenderTarget(screen);renderer.autoClear=false;card.material=blur
   renderer.render(card,projection)
  }catch(e){
   blocked=true;release()
   console.warn('Photo contact pass disabled',e)
  }finally{
   renderer.setRenderTarget(screen);renderer.autoClear=auto
   scene.overrideMaterial=override;scene.background=bg
   for(const obj of skip)obj.visible=true
  }
 }
 return {run,release}
}
