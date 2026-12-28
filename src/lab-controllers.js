// A read-only turntable. Use the same triangle and label renderer as
// assembly close-ups, including on machines without a WebGL context.
import * as T from 'three'
import {assemblyView} from '../web-trial-20261225/bench.js'
import {workshop} from './lab-hardware-geometry.js'
import {pvController} from './lab-advanced-models.js'
import {inverterModel,lunaController,bosController,huaweiBadge} from './lab-hardware-models.js'
import {controllerFor,controllerMM} from './controller-spec.js'
import {aceCase,dockCase,gatewayCase,powerHub,hiBoxCase,smartGuardCase} from './controller-cases.js'

export function controllerModel(item){
 const id=controllerFor(item)
 if(!id)return null
 const s=workshop('controller'),[w,h,d]=controllerMM[id].map(mm=>mm/1000)
 switch(id){
  // This offer is the MST-HI-2200 controller alone, with no battery.
  case 'venusdinv':inverterModel(s,{id});break
  case 'lunac1':case 'lunac0':lunaController(s,id==='lunac1');break
  case 'bosgpdu2':bosController(s);break
  case 'hibox63t':hiBoxCase(s,w,h,d);break
  case 'smartguardt0':case 'smartguards0':
   smartGuardCase(s,w,h,d,id==='smartguardt0')
   huaweiBadge(s,0,h*.493,d/2-.00015,2,true)
   break
  case 'pvhub2000':pvController(s,id,w,h,d,0);break
  case 'ace1500':aceCase(s,w,h,d);break
  // Reserve the depth of the raised indicators inside the catalogue
  // envelope. Installed controls project forward from a fixed backplate.
  case 'dock':dockCase(s,w,h,d-.0011);break
  case 'gateway':gatewayCase(s,w,h,d);break
  default:powerHub(s,w,h,d-.0015,id==='powerhub3p')
 }
 const model=s.finish({id,variant:item.id})
 return {id,model,dispose:s.dispose}
}

export function previewController(root,item){
 const unit=controllerModel(item)
 if(!unit)return
 const {id,model}=unit
 const dialog=document.createElement('dialog')
 dialog.className='l-controller'
 dialog.setAttribute('aria-labelledby','l-controller-name')
 dialog.innerHTML='<div class="lc-title"><div><strong id="l-controller-name" translate="no"></strong>'+
  '<div class="l-dim"><span>Gehäuse</span> <span translate="no"></span></div></div><button type="button" class="l-exit" aria-label="Schließen">×</button></div>'+
  '<canvas tabindex="0" aria-label="Drehen mit Pfeiltasten" autofocus></canvas>'+
  '<div class="lc-nav"><span>Ziehen zum Drehen</span><button type="button" aria-label="Verkleinern">−</button>'+
  '<button type="button" aria-label="Ansicht zurücksetzen">↺</button><button type="button" aria-label="Vergrößern">+</button></div>'
 dialog.querySelector('strong').textContent=id==='venusdinv'?item.controller.name:item.name
 const f=new Intl.NumberFormat(document.documentElement.lang||'de')
 dialog.querySelector('.l-dim span:last-child').textContent=controllerMM[id].map(v=>f.format(v)).join(' × ')+' mm · '+item.sku
 const canvas=dialog.querySelector('canvas'),ctx=canvas.getContext('2d')
 const camera=new T.PerspectiveCamera(29,1,.005,10)
 const [close,minus,reset,plus]=dialog.querySelectorAll('button')
 const home=['gateway','powerhub3p','hibox63t','smartguardt0'].includes(id)?.57:-.57
 const center=new T.Vector3(),bounds=new T.Box3().setFromObject(model)
 bounds.getCenter(center)
 const size=bounds.getSize(new T.Vector3()).multiplyScalar(.5)
 const corners=[]
 for(const x of [-1,1])for(const y of [-1,1])for(const z of [-1,1])corners.push(new T.Vector3(x,y,z).multiply(size))
 let yaw,tilt,zoom,raf=0
 function draw(){
  raf=0
  const width=canvas.clientWidth,height=canvas.clientHeight
  if(!width||!height)return
  // Keep the full-detail pass for still views, as in the room inspector.
  // Supersampling makes the small silk-screen lettering legible.
  model.roomDetail=!fingers.size
  const scale=Math.min(Math.max(1.75,devicePixelRatio),Math.sqrt(1100000/(width*height)))
  const w=Math.round(width*scale),h=Math.round(height*scale)
  if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h}
  camera.aspect=w/h;camera.zoom=zoom;camera.updateProjectionMatrix()
  const dir=new T.Vector3().setFromSphericalCoords(1,Math.PI/2-tilt,yaw)
  const right=new T.Vector3().crossVectors(camera.up,dir).normalize()
  const up=new T.Vector3().crossVectors(dir,right)
  const k=Math.tan(T.MathUtils.degToRad(camera.fov/2))
  const distance=Math.max(...corners.map(v=>v.dot(dir)+1.15*Math.max(Math.abs(v.dot(right))/camera.aspect,Math.abs(v.dot(up)))/k))
  camera.position.copy(center).addScaledVector(dir,distance)
  camera.lookAt(center);camera.updateMatrixWorld()
  ctx.clearRect(0,0,w,h)
  assemblyView(ctx,T,model,camera)
 }
 function change(x,y,z=1){
  yaw+=x;tilt=T.MathUtils.clamp(tilt+y,-1.56,1.56)
  zoom=T.MathUtils.clamp(zoom*z,.64,3)
  minus.disabled=zoom===.64;plus.disabled=zoom===3
  if(!raf)raf=requestAnimationFrame(draw)
 }
 function start(){
  yaw=home;tilt=['gateway','hibox63t','smartguardt0','smartguards0'].includes(id)?-.23:.20;zoom=1
  change(0,0)
 }
 const fingers=new Map()
 canvas.onpointerdown=e=>{
  canvas.setPointerCapture(e.pointerId)
  fingers.set(e.pointerId,e);canvas.focus()
 }
 canvas.onlostpointercapture=e=>{fingers.delete(e.pointerId);change(0,0)}
 canvas.onpointermove=e=>{
  const prev=fingers.get(e.pointerId)
  if(!prev)return
  fingers.set(e.pointerId,e)
  const other=[...fingers.values()].find(p=>p.pointerId!==e.pointerId)
  if(other){
   const gap=p=>Math.max(1,Math.hypot(p.clientX-other.clientX,p.clientY-other.clientY))
   change(0,0,gap(e)/gap(prev))
  }else change((prev.clientX-e.clientX)*.013,(e.clientY-prev.clientY)*.011)
 }
 canvas.onwheel=e=>{e.preventDefault();change(0,0,Math.exp(-e.deltaY*.0015))}
 canvas.onkeydown=e=>{
  const move={ArrowRight:[-.24,0],ArrowLeft:[.24,0],ArrowUp:[0,.20],ArrowDown:[0,-.20],'+':[0,0,1.18],'-':[0,0,1/1.18]}
  if(e.key==='Home')start()
  else if(Object.hasOwn(move,e.key))change(...move[e.key])
  else return
  e.preventDefault()
 }
 close.onclick=()=>dialog.close()
 minus.onclick=()=>change(0,0,1/1.25)
 plus.onclick=()=>change(0,0,1.25)
 reset.onclick=canvas.ondblclick=start
 const observer=new ResizeObserver(()=>change(0,0))
 const dispose=()=>{
  observer.disconnect();cancelAnimationFrame(raf)
  unit.dispose();dialog.remove()
  root.removeEventListener('close',dispose)
 }
 root.addEventListener('close',dispose)
 dialog.addEventListener('close',dispose,{once:true})
 root.append(dialog);dialog.showModal()
 start();observer.observe(canvas)
}
