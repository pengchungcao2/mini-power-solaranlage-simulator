// Run with node tests/render-budget-browser.mjs. One offline Chrome instance.
// Timings include a synchronous one-pixel read, not presentation or vsync.
import assert from 'node:assert/strict'
import {build} from 'esbuild'
import {chromium} from 'playwright'
import {fileURLToPath} from 'node:url'

const root=fileURLToPath(new URL('../',import.meta.url))
const bundle=await build({stdin:{resolveDir:root,contents:`
 import * as T from 'three'
 import {defaultLab} from './src/lab-project.js'
 import catalog from './src/lab-catalog.json'
 import {resolveRig} from './src/lab-efficiency.js'
 import {sceneFor,getRenderer,disposeLabRenderer,parkLabRenderer,initialCamera} from './src/lab-scene.js'
 import {setDisplayOption,resizeDisplay,displayShadow} from './src/display-settings.js'
 import {trialRenderer} from './web-trial-20261225/renderer.js'
 import {bindSettings} from './src/game-settings.js'
 window.modules={T,defaultLab,catalog,resolveRig,sceneFor,getRenderer,disposeLabRenderer,parkLabRenderer,bindSettings,
  initialCamera,setDisplayOption,resizeDisplay,displayShadow,trialRenderer}
`},outfile:'render.js',bundle:true,format:'iife',platform:'browser',write:false,loader:{'.jpg':'dataurl','.hdr':'dataurl','.svg':'dataurl','.mp3':'dataurl','.wav':'dataurl','.woff2':'dataurl'}})
const browser=await chromium.launch({channel:'chrome',headless:true,
 args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
try{
 const page=await browser.newPage({offline:true})
 const errors=[]
 page.on('pageerror',e=>errors.push(e.message))
 page.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
 await page.addStyleTag({content:bundle.outputFiles.find(file=>file.path.endsWith('.css')).text})
 await page.addScriptTag({content:bundle.outputFiles.find(file=>file.path.endsWith('.js')).text})
 const report=await page.evaluate(()=>{
  const {T,defaultLab,catalog,resolveRig,sceneFor,getRenderer,disposeLabRenderer,parkLabRenderer,
   initialCamera,setDisplayOption,resizeDisplay,displayShadow,trialRenderer}=window.modules
  const p=defaultLab(catalog),rig=resolveRig(p,p.rigs[0],catalog),camera=initialCamera()
  const el=document.createElement('div')
  el.innerHTML='<div class="v-field"></div><div class="v-pins"></div>'
  const frame={day:172,minute:720,sun:{light:1,beam:1,x:.4,y:.8,z:.5,sky:1},trace:{},perPanel:[450,450]}
  const lane={p,frame,soc:0}
  setDisplayOption('quality','ultra')
  const r=getRenderer('live'),gl=r.getContext()
  const ext=gl.getExtension('WEBGL_debug_renderer_info')
  const engine=ext?gl.getParameter(ext.UNMASKED_RENDERER_WEBGL):gl.getParameter(gl.RENDERER)
  let shadowDraws=0,resizes=0,drawCalls=0
  for(const name of ['drawArrays','drawElements','drawArraysInstanced','drawElementsInstanced']){
   const draw=gl[name].bind(gl)
   gl[name]=(...a)=>{drawCalls++;return draw(...a)}
  }
  const original=r.setRenderTarget.bind(r)
  r.setRenderTarget=(target,...args)=>{
   if(target?.texture?.name.endsWith('.shadowMap'))shadowDraws++
   return original(target,...args)
  }
  const resize=r.setDrawingBufferSize.bind(r)
  r.setDrawingBufferSize=(...a)=>{resizes++;resize(...a)}
  const sample=new Uint8Array(4)
  const cases=[]
  for(const [resolution,w,h] of [['auto',1280,720],['1080p',1920,1080]]){
   setDisplayOption('resolution',resolution)
   getRenderer('live')
   resizes=0
   for(let i=0;i<6;i++)resizeDisplay(r,w,h)
   const q=sceneFor(el,p,0,{rig},lane)
   displayShadow(q.sun,r)
   r.setViewport(0,0,w,h)
   const draw=(angle,force=false)=>{
    camera.turn=angle
    q.update({},camera,1)
    q.orient(camera,w/h,1)
    if(force)q.sun.shadow.needsUpdate=true
    r.clear()
    r.render(q.scene,q.eye)
    gl.readPixels(0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,sample)
   }
   draw(0);draw(1)
   const measure=()=>({times:[],calls:0,redraws:0})
   const cached=measure(),full=measure()
   // Pair identical views and alternate order, so shader warm-up and system
   // load do not systematically favour one side of the comparison.
   for(let i=0;i<8;i++){
    for(const force of i%2?[false,true]:[true,false]){
     const run=force?full:cached
     shadowDraws=drawCalls=0
     const start=performance.now()
     draw(i*5,force)
     run.times.push(+(performance.now()-start).toFixed(2))
     run.redraws+=shadowDraws
     run.calls+=drawCalls
    }
   }
   for(const run of [cached,full]){
    const sorted=run.times.slice().sort((a,b)=>a-b)
    run.medianMs=+((sorted[3]+sorted[4])/2).toFixed(2)
   }
   const result={resolution,size:[gl.drawingBufferWidth,gl.drawingBufferHeight],
    resizes,shadow:q.sun.shadow.map?.width,full,cached}
   const capture=()=>{
    const pixels=new Uint8Array(gl.drawingBufferWidth*gl.drawingBufferHeight*4)
    gl.readPixels(0,0,gl.drawingBufferWidth,gl.drawingBufferHeight,gl.RGBA,gl.UNSIGNED_BYTE,pixels)
    return pixels
   }
   draw(25)
   const orbit=capture()
   draw(25,true)
   const forced=capture()
   result.identical=orbit.every((v,i)=>v===forced[i])
   result.hasImage=forced.some((v,i)=>i%4===0&&v!==forced[0])
   shadowDraws=0
   frame.sun.x*=-1;draw(25)
   camera.view='battery';draw(25)
   camera.view='installation';draw(25)
   result.invalidations=shadowDraws
   result.glError=gl.getError()
   let released=0
   q.sun.shadow.map.addEventListener('dispose',()=>released++)
   q.dispose()
   result.releasedShadowMaps=released
   parkLabRenderer(r)
   result.parked=[gl.drawingBufferWidth,gl.drawingBufferHeight]
   resizeDisplay(r,w,h)
   result.restored=[gl.drawingBufferWidth,gl.drawingBufferHeight]
   cases.push(result)
  }
  setDisplayOption('resolution','2160p')
  getRenderer('live')
  resizeDisplay(r,1920,1080)
  r.clear()
  const fixed4K=[gl.drawingBufferWidth,gl.drawingBufferHeight]
  parkLabRenderer(r)
  const parked4K=[gl.drawingBufferWidth,gl.drawingBufferHeight]
  disposeLabRenderer()
  const canvas=document.body.appendChild(document.createElement('canvas'))
  canvas.id='world'
  const world=trialRenderer(canvas,T,()=>({}))
  const contexts=[]
  for(let i=0;i<3;i++){
   contexts.push(world.getContext())
   world.usePlan();world.use3D()
  }
  resizeDisplay(world,1920,1080)
  window.modules.bindSettings({pause(){},resume(){},preview(){}}).open()
  return {engine,cases,fixed4K,parked4K,released:contexts.filter(gl=>gl.isContextLost()).length,
   active:!world.getContext().isContextLost()}
 })
 console.log(JSON.stringify(report))
 assert.deepEqual(errors,[])
 for(const c of report.cases){
  assert.equal(c.glError,0)
  assert.equal(c.shadow,2048)
  assert.equal(c.identical,true)
  assert.equal(c.hasImage,true)
  assert.equal(c.invalidations,3)
  assert.equal(c.cached.redraws,0)
  assert.equal(c.full.redraws,8)
  assert.ok(c.full.calls>c.cached.calls&&c.cached.calls>0)
  assert.deepEqual(c.parked,[1,1])
  assert.deepEqual(c.restored,c.size)
  assert.equal(c.releasedShadowMaps,1)
  assert.ok(c.resizes<=1)
 }
 assert.deepEqual(report.cases[1].size,[1920,1080])
 assert.deepEqual(report.fixed4K,[3840,2160])
 assert.deepEqual(report.parked4K,[1,1])
 assert.equal(report.released,3)
 assert.equal(report.active,true)
 for(const [width,height] of [[1280,720],[375,664],[812,375]]){
  await page.setViewportSize({width,height})
  const size=await page.locator('#mp-settings [data-buffer-size]').evaluate(n=>({
   text:n.textContent.trim(),fits:n.offsetWidth>=n.scrollWidth&&n.closest('.mp-video').scrollWidth<=n.closest('.mp-video').clientWidth
  }))
  assert.deepEqual(size,{text:'3840 × 2160 px',fits:true})
 }
 assert.deepEqual(errors,[])
}finally{await browser.close()}
