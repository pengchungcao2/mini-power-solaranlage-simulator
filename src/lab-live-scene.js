// The three views share one projection controller, a clock and a drawing
// surface. Only a hardware change needs to rebuild an estate.
import * as T from 'three'
import {settingsOpen} from './settings-session.js'
import {sceneFor,getRenderer,disposeLabRenderer,parkLabRenderer,initialCamera} from './lab-scene.js'
import {assemblyView} from '../web-trial-20261225/bench.js'
import {releaseBuffers} from './context-loss.js'
import {drawWeather} from './weather-canvas.js'
import {weatherFrame} from './lab-precipitation.js'
import {configureDisplay,displayShadow,requestedQuality,resizeDisplay,sampleDisplay} from './display-settings.js'

const clamp=T.MathUtils.clamp
export function mountLiveScene(root,s,paintLive,fail,notice){
 const live=s.liveTest,deck=root.querySelector('.v-grid'),cells=[...deck.querySelectorAll('.v-cell')]
 const a=s.camera,scenes=[],events=new AbortController(),cache=new Map()
 const on=(el,key,fn,opt)=>el.addEventListener(key,fn,{...opt,signal:events.signal})
 const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches
 let gl=null
 if(document.body.dataset.renderer!=='canvas2d'&&requestedQuality()!=='plan'){
  try{gl=getRenderer('live')}catch{}
 }
 let canvas=gl?.domElement??document.createElement('canvas')
 let ctx=gl?null:canvas.getContext('2d')
 if(!gl&&!ctx)throw Error('Kein Zeichenbereich verfügbar')
 canvas.className='v-image';canvas.setAttribute('aria-hidden','true')
 canvas.dataset.engine=gl?'webgl2':'cpu3d'
 let width,height,tiles,observer,raf=0,dirty=true,reshape=true,gone=false,prev=0,last=0,animate=false
 const rebuild=i=>{
  const lane=live.lanes[i]
  scenes[i]?.dispose()
  cells[i].querySelector('.v-pins').replaceChildren()
  scenes[i]=sceneFor(cells[i],lane.p,i,lane.run,lane)
  if(gl)displayShadow(scenes[i].sun,gl)
  cache.delete(i)
 }
 function dispose(){
  if(gone)return
  gone=true;events.abort();observer?.disconnect();cancelAnimationFrame(raf)
  canvas.remove();cache.clear()
  scenes.forEach(o=>o.dispose())
  parkLabRenderer(gl)
 }
 function layout(){
  const area=deck.getBoundingClientRect()
  if(!area.width||!area.height)return false
  width=Math.round(area.width);height=Math.round(area.height)
  if(gl)resizeDisplay(gl,width,height)
  else{canvas.width=width;canvas.height=height}
  tiles=scenes.map(({panel})=>{
   const b=panel.getBoundingClientRect()
   return {x:Math.round(b.left-area.left),y:Math.round(b.top-area.top),w:Math.round(b.width),h:Math.round(b.height)}
  })
  reshape=false;return true
 }
 // Without WebGL, rasterize the same camera and triangle meshes with a
 // software depth buffer. Keep the labels and selectors at native resolution.
 function software(i,q,{x,y,w,h},time){
  if(!cache.has(i))cache.set(i,document.createElement('canvas').getContext('2d'))
  const target=cache.get(i),size=Math.min(1,Math.sqrt(118000/(w*h)))
  const cw=Math.round(w*size),ch=Math.round(h*size)
  if(target.canvas.width!==cw||target.canvas.height!==ch){target.canvas.width=cw;target.canvas.height=ch}
  target.fillStyle=q.scene.background.getStyle();target.fillRect(0,0,cw,ch)
  q.scene.updateMatrixWorld()
  assemblyView(target,T,q.scene,q.eye)
  if(a.view!=='home'){
   const {p,frame}=live.lanes[i],wx=weatherFrame(p,frame,a.weatherFX)
   const sky=a.weatherFX&&a.weatherFX!=='auto'?a.weatherFX:frame.weather??p.weather
   drawWeather(target,wx.fall?(wx.snow?'snow':'rain'):sky,time,wx.fall)
  }
  ctx.drawImage(target.canvas,x,y,w,h)
 }
 function draw(ms){
  if(reshape&&!layout())return
  if(gl){
   if(gl.adaptive)sampleDisplay(gl,live.playing&&!settingsOpen()?ms:0)
   gl.setScissorTest(false);gl.setClearColor(0,0);gl.clear(true,true,true);gl.setScissorTest(true)
  }else ctx.clearRect(0,0,width,height)
  animate=false
  const time=reduced?1:ms/1000
  for(const [i,q] of scenes.entries()){
   const tile=tiles[i],{x,y,w,h}=tile
   if(w<2||h<2)continue
   q.update(live,a,time)
   animate=q.orient(a,w/h,time)||animate
   if(gl){
    gl.setViewport(x,height-y-h,w,h);gl.setScissor(x,height-y-h,w,h)
    gl.render(q.scene,q.eye)
   }else software(i,q,tile,time)
   q.annotate(a,w,h)
  }
  gl?.setScissorTest(false)
  canvas.dataset.view=a.view
  dirty=false;last=ms
 }
 function paint(){paintLive(root,s);dirty=true}
 function scene(view){
  Object.assign(a,initialCamera(),{view});paint()
 }
 function refresh(i){
  prev=0
  if(Number.isInteger(i))rebuild(i)
  else live.lanes.forEach((_,j)=>rebuild(j))
  reshape=true
  // Keep the shared viewing angle and zoom while comparing replacements.
  if(a.view==='battery')paint()
  else scene('battery')
 }
 function tick(ms){
  if(gone)return
  if(!root.isConnected)return dispose()
  try{
   if(root.open&&!document.hidden&&!settingsOpen()){
    if(prev&&live.playing&&live.tick(Math.max(0,ms-prev)/1000))paint()
    if(dirty||!reduced&&(animate||live.playing)&&ms-last>(!gl?380:gl.economy?165:65))draw(ms)
    prev=ms
   }else prev=0
   raf=requestAnimationFrame(tick)
  }catch(error){dispose();fail(error)}
 }
 function listen(el){
  const points=new Map()
  function span(){
   const [u,v]=points.values()
   return Math.max(1,Math.hypot(u.x-v.x,u.y-v.y))
  }
  function move(dx,dy){
   a.turn=(a.turn-dx*.4)%360
   a.pitch=clamp(a.pitch+dy*.32,-70,70);dirty=true
  }
  function zoom(factor){a.zoom=clamp(a.zoom*factor,.3,2.4);dirty=true}
  on(el,'pointerdown',e=>{
   if(e.button!==0)return
   el.setPointerCapture(e.pointerId)
   points.set(e.pointerId,{x:e.clientX,y:e.clientY})
  })
  on(el,'pointermove',e=>{
   const prev=points.get(e.pointerId)
   if(!prev)return
   const before=points.size===2?span():0,dx=e.clientX-prev.x,dy=e.clientY-prev.y
   prev.x=e.clientX;prev.y=e.clientY
   if(before)zoom(before/span())
   else move(dx,dy)
  })
  on(el,'lostpointercapture',e=>points.delete(e.pointerId))
  on(el,'wheel',e=>{
   if(e.ctrlKey||innerWidth<761)return
   e.preventDefault();zoom(Math.pow(1.15,Math.sign(e.deltaY)))
  },{passive:false})
  on(el,'dblclick',()=>scene(a.view))
  on(el,'keydown',e=>{
   const fn={ArrowLeft:()=>move(18,0),ArrowRight:()=>move(-18,0),ArrowUp:()=>move(0,18),ArrowDown:()=>move(0,-18),
    Home:()=>scene(a.view),'+':()=>zoom(.85),'-':()=>zoom(1.15),' ':()=>{live.toggle();paint()}}
   if(Object.hasOwn(fn,e.key)){e.preventDefault();fn[e.key]()}
  })
 }
 try{
  live.lanes.forEach((_,i)=>{rebuild(i);listen(scenes[i].panel)})
  deck.append(canvas)
  observer=new ResizeObserver(()=>{reshape=dirty=true})
  observer.observe(deck);scenes.forEach(q=>observer.observe(q.panel))
  on(document,'visibilitychange',()=>{prev=0})
  function useSoftware(e){
   e?.preventDefault()
   if(!gl||e&&e.target!==canvas)return
   try{
    const next=canvas.cloneNode(false)
    ctx=next.getContext('2d')
    if(!ctx)throw Error('Kein Zeichenbereich verfügbar')
    // Keep the three lanes, their clocks and the existing input handlers.
    next.dataset.engine='cpu3d'
    next.dataset.quality='plan'
    delete next.dataset.shadowSize
    delete next.dataset.resolution
    canvas.replaceWith(next);canvas=next
    for(const lane of scenes)releaseBuffers(lane.scene)
    disposeLabRenderer();gl=null
    dirty=reshape=true
    if(e)notice?.('3D-Ansicht vereinfacht. Deine Auswahl bleibt erhalten.')
   }catch(error){dispose();fail(error)}
  }
  if(gl)on(canvas,'webglcontextlost',useSoftware,{once:true})
  on(window,'mp-display-change',()=>{
   if(requestedQuality()==='plan')useSoftware()
   else if(!gl){
    try{gl=getRenderer('live')}catch{return}
    canvas.replaceWith(gl.domElement)
    canvas=gl.domElement
    canvas.dataset.engine='webgl2'
    ctx=null
    on(canvas,'webglcontextlost',useSoftware,{once:true})
   }else configureDisplay(gl,'live')
   if(gl)for(const q of scenes)displayShadow(q.sun,gl)
   dirty=reshape=true
   // The settings dialog pauses the clock. Preview exactly one frame,
   // without advancing the simulation or waiting for the dialog to close.
   if(!gone&&root.open)try{draw(performance.now())}catch(error){dispose();fail(error)}
  })
  raf=requestAnimationFrame(tick)
  // Time spent computing an explicit jump is not additional playback time.
  return {dispose,paint:()=>{prev=0;paint()},scene,refresh}
 }catch(error){dispose();throw error}
}
