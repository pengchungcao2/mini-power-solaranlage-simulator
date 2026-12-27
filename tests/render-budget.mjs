import test from 'node:test'
import assert from 'node:assert/strict'
import {DirectionalLight,WebGLRenderTarget} from 'three'
import {setDisplayOption,configureDisplay,displayShadow,resizeDisplay,sampleDisplay,requestedQuality} from '../src/display-settings.js'

// Model WebGL limits independently of Chrome and of the machine running CI.
function renderer({limit=8192,software=false}={}){
 const context={
  MAX_VIEWPORT_DIMS:1,MAX_TEXTURE_SIZE:2,MAX_RENDERBUFFER_SIZE:3,
  getExtension:()=>({UNMASKED_RENDERER_WEBGL:4}),
  getParameter:key=>key===1?[limit,limit]:key===4?(software?'SwiftShader':'Test GPU'):limit
 }
 return {
  getContext:()=>context,domElement:{dataset:{}},shadowMap:{},allocations:0,
  getPixelRatio(){return this.ratio},
  setViewport(...args){this.viewport=args},
  setDrawingBufferSize(w,h,ratio){
   this.allocations++;this.ratio=ratio
   this.domElement.width=Math.floor(w*ratio)
   this.domElement.height=Math.floor(h*ratio)
   this.setViewport(0,0,w,h)
  }
 }
}
function configure(r,quality,resolution,view='world'){
 assert.equal(setDisplayOption('quality',quality),true)
 assert.equal(setDisplayOption('resolution',resolution),true)
 configureDisplay(r,view)
}
test('Ultra fixed modes retain their pixel budgets on software WebGL',()=>{
 const r=renderer({software:true})
 for(const [preset,w,h] of [['720p',1280,720],['1080p',1920,1080],['1440p',2560,1440],['2160p',3840,2160]]){
  configure(r,'ultra',preset)
  resizeDisplay(r,1280,720)
  for(let i=0;i<200;i++)sampleDisplay(r,i*121)
  assert.deepEqual([r.domElement.width,r.domElement.height],[w,h])
  assert.equal(r.shadowSize,2048)
  assert.equal(r.adaptive,null)
  assert.equal(requestedQuality(),'ultra')
 }
 assert.equal(r.allocations,4)
})
test('Repeated resize restores the viewport but only reallocates changed or cleared buffers',()=>{
 const r=renderer()
 configure(r,'ultra','1080p','live')
 resizeDisplay(r,1280,720)
 r.setViewport(225,100,100,50)
 for(let i=0;i<20;i++)resizeDisplay(r,1280,720)
 assert.equal(r.allocations,1)
 assert.deepEqual(r.viewport,[0,0,1280,720])
 resizeDisplay(r,0,0)
 assert.equal(r.allocations,1)
 r.domElement.width=1
 resizeDisplay(r,1280,720)
 assert.equal(r.allocations,2)
 resizeDisplay(r,720,1280)
 assert.equal(r.allocations,3)
 assert.deepEqual([r.domElement.width,r.domElement.height],[1080,1920])
})
test('Quality switches free previous shadow targets once and keep unchanged maps',()=>{
 const r=renderer(),sun=new DirectionalLight()
 let released=0
 for(const [q,size,count] of [['ultra',2048,0],['ultra',2048,0],['high',1536,1],['eco',0,2],['ultra',2048,2],['plan',0,3]]){
  configure(r,q,'auto')
  r.diagram=q==='plan'
  displayShadow(sun,r)
  assert.equal(sun.castShadow,!!size)
  assert.equal(released,count)
  if(!size){assert.equal(sun.shadow.map,null);continue}
  assert.deepEqual(sun.shadow.mapSize.toArray(),[size,size])
  if(!sun.shadow.map){
   sun.shadow.map=new WebGLRenderTarget(size,size)
   sun.shadow.map.addEventListener('dispose',()=>released++)
  }
 }
})
test('A 2048-pixel hardware limit constrains only the oversized dimension and preserves aspect',()=>{
 const r=renderer({limit:2048,software:true})
 configure(r,'ultra','2160p')
 resizeDisplay(r,1920,1080)
 assert.deepEqual([r.domElement.width,r.domElement.height],[2048,1152])
 assert.equal(r.shadowSize,2048)
 assert.equal(r.domElement.dataset.resolution,'2160p')
 assert.equal(r.adaptive,null)
})
