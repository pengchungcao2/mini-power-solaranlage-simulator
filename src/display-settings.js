// Display preferences belong to this browser, independently of any save slot.
const storageKey='mp.solarwerk.display.v1'
const quality=[['auto','Auto'],['eco','Niedrig'],['high','Hoch'],['ultra','Maximal'],['plan','2D-Plan']]
const resolutions={auto:0,'720p':1280*720,'1080p':1920*1080,'1440p':2560*1440,'2160p':3840*2160}
const choices={quality,resolution:Object.keys(resolutions).map(k=>[k,k==='auto'?'Auto':k])}
const valid=(key,value)=>Object.hasOwn(choices,key)&&choices[key].some(([k])=>k===value)
const state={quality:'auto',resolution:'auto'}
try{
 const saved=JSON.parse(localStorage.getItem(storageKey))
 for(const k of Object.keys(state))if(valid(k,saved?.[k]))state[k]=saved[k]
}catch{}
const hash=globalThis.location?.hash
if(hash==='#eco'||hash==='#plan')state.quality=hash.slice(1)

let apply,isPlan
export function connectDisplay(update,diagram){
 apply=update
 isPlan=diagram
}
export const requestedQuality=()=>state.quality
export function displayOptions(){
 return Object.entries(choices).map(([key,list])=>({
  key,label:key==='quality'?'Grafikqualität':'3D-Auflösung',
  options:list.map(([value,label])=>({value,label})),
  value:key==='quality'&&isPlan?.()?'plan':state[key]
 }))
}
export function setDisplayOption(key,value){
 if(!valid(key,value))return false
 const previous=state[key]
 state[key]=value
 if(apply?.(key,state.quality)===false){
  state[key]=previous
  return false
 }
 try{localStorage.setItem(storageKey,JSON.stringify(state))}catch{}
 globalThis.dispatchEvent?.(new Event('mp-display-change'))
 return true
}

const limits=new WeakMap(),buffers=new WeakMap()
function hardware(gl){
 if(limits.has(gl))return limits.get(gl)
 let software=false
 try{
  const debug=gl.getExtension('WEBGL_debug_renderer_info')
  software=debug&&/swiftshader|llvmpipe|basic render|software/i.test(gl.getParameter(debug.UNMASKED_RENDERER_WEBGL))
 }catch{}
 const max=Math.min(gl.getParameter(gl.MAX_RENDERBUFFER_SIZE),gl.getParameter(gl.MAX_TEXTURE_SIZE),
  ...gl.getParameter(gl.MAX_VIEWPORT_DIMS))
 const info={max,weak:!!software||navigator.hardwareConcurrency<=4||navigator.deviceMemory<=4}
 limits.set(gl,info)
 return info
}

// Fixed modes keep the chosen 16:9 pixel budget and the actual aspect ratio.
// HTML controls are always drawn at the browser's native density.
export function configureDisplay(r,view='world'){
 const {max,weak}=hardware(r.getContext())
 const {quality:q,resolution}=state
 const saving=q==='eco'||q==='plan',economy=saving||q==='auto'&&weak
 const auto=view==='world'?(weak?420000:1140000):view==='live'&&weak?780000:1760000
 const low=view==='world'?220000:view==='live'?320000:400000
 const budget=saving?low:q==='high'?2073600:q==='ultra'?3686400:auto
 r.pixelBudget=resolutions[resolution]||budget
 r.maxSide=max
 r.fixedResolution=resolution!=='auto'
 r.adaptive=!r.fixedResolution&&(q==='ultra'||q==='high')&&(view==='world'||view==='live'||view==='lab')
  ?{live:view==='live',lab:view==='lab',fraction:1,initial:weak?(q==='ultra'?1140000:800000):0,last:0,ms:0,n:0,fast:0}:null
 r.saving=saving
 r.economy=economy
 r.shadowSize=economy?0:Math.min(max,q==='ultra'?2048:q==='high'?1536:view==='world'?768:1024)
 r.shadowMap.enabled=!!r.shadowSize
 r.shadowMap.needsUpdate=true
 r.minDensity=q==='ultra'?1.5:q==='high'?1.15:0
 r.maxDensity=q==='ultra'?2:q==='high'?1.65:view==='world'?1.15:saving?1.2:1.6
 const data=r.domElement.dataset
 data.quality=q
 data.resolution=resolution
 data.shadowSize=r.shadowSize
}
export function resizeDisplay(r,w,h){
 if(!(w>0&&h>0))return
 const density=Math.min(r.maxDensity??1.15,Math.max(r.minDensity??0,globalThis.devicePixelRatio||1))
 const limit=Math.min(r.fixedResolution?Infinity:density,
  Math.sqrt(r.pixelBudget/(w*h)),(r.maxSide||Infinity)/Math.max(w,h))
 const a=r.adaptive
 if(a){
  // Start small on integrated/low memory devices. Recover the full preset
  // when there is headroom, without recalculating the camera or the UI.
  if(a.initial){
   a.fraction=Math.max(.5,Math.min(1,Math.sqrt(a.initial/(w*h))/limit))
   a.initial=0
  }
  a.w=w;a.h=h
 }
 const ratio=limit*(a?.fraction??1)
 if(r.setDrawingBufferSize){
  // Assigning either canvas dimension clears the backing store, even when
  // it has not changed. ResizeObserver and settings previews can coincide.
  const canvas=r.domElement,previous=buffers.get(canvas)
  if(previous?.w===w&&previous.h===h&&previous.ratio===ratio&&
     r.getPixelRatio?.()===ratio&&canvas.width===Math.floor(w*ratio)&&canvas.height===Math.floor(h*ratio)){
   r.setViewport(0,0,w,h)
   return
  }
  r.setDrawingBufferSize(w,h,ratio)
  buffers.set(canvas,{w,h,ratio})
 }
 else{r.setPixelRatio(ratio);r.setSize(w,h,false)}
}
// Sample only frames the 3D view actually draws. Discard gaps from tabs,
// dialogs, hidden scenes and shader compilation. Never change user settings.
export function sampleDisplay(r,now){
 const a=r.adaptive
 if(!a)return
 const dt=a.last?now-a.last:0
 a.last=now
 if(dt<=0||dt>2000||globalThis.document?.hidden){a.stalls=a.ms=a.fast=a.n=0;return}
 // Ignore isolated gaps, but keep sampling a device that repeatedly stalls.
 a.stalls=dt>350?(a.stalls||0)+1:0
 if(a.stalls&&a.stalls<6){a.fast=0;return}
 a.ms+=Math.min(350,dt);a.n++
 if(a.ms<750||a.n<5)return
 const mean=a.ms/a.n
 a.ms=a.n=0
 // The three comparison cameras intentionally redraw at about 15 Hz.
 a.fast=mean<(a.live?74:a.lab?101:23.5)?a.fast+1:0
 const next=mean>(a.live?102:a.lab?135:35)?Math.max(.5,a.fraction*.83):a.fast>=3?Math.min(1,a.fraction+.08):a.fraction
 if(next===a.fraction||!a.w||!a.h)return
 a.fraction=next;a.fast=0;a.last=0
 resizeDisplay(r,a.w,a.h)
}
export function displayShadow(light,r){
 const shadow=light?.shadow
 if(!shadow)return
 const size=r.diagram?0:r.shadowSize
 light.castShadow=!!size
 if(!size||shadow.mapSize.x!==size||shadow.mapSize.y!==size){
  shadow.map?.dispose()
  shadow.map=null
  if(size)shadow.mapSize.set(size,size)
  shadow.needsUpdate=true
 }
 if(size&&!shadow.map)r.shadowMap.needsUpdate=true
}
