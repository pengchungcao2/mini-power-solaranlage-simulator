// Both renderers use the same camera, project coordinates and gameplay model.
import {drawPlan} from './plan.js'
import {configureDisplay,requestedQuality} from '../src/display-settings.js'

const yieldFrame=()=>new Promise(resolve=>requestAnimationFrame(()=>setTimeout(resolve,0)))
// Three r170's compileAsync keeps polling a disposed material cache if the
// context disappears during startup. Check the same linked programs, but
// stop immediately when this scene has moved to its software canvas.
export async function queueTrial(r,scene,camera){
 if(r.diagram||!r.extensions?.has('KHR_parallel_shader_compile'))return false
 await yieldFrame()
 if(r.diagram||r.getContext().isContextLost())return false
 const gl=r.getContext()
 r.compile(scene,camera)
 gl.flush()
 return true
}
export async function warmTrial(r,scene,camera,next,build,onQueued){
 if(!await queueTrial(r,scene,camera)){
  onQueued?.()
  return
 }
 if(onQueued){
  await yieldFrame()
  onQueued()
  if(r.diagram||r.getContext().isContextLost())return
 }
 if(next)await r.prefetchDelivery(scene,camera,next,build)
 await finishPrograms(r)
}
async function finishPrograms(r,current=()=>true){
 const active=()=>current()&&!r.diagram&&!r.getContext().isContextLost()
 while(active()&&r.info.programs.some(program=>!program.isReady())){
  await new Promise(resolve=>setTimeout(resolve,8))
 }
 if(!active())return
 // ANGLE still needs to reflect active uniforms and attributes after
 // linking. Keep Three's diagnostics, but avoid doing all of this in draw().
 let deadline=performance.now()+7
 for(const p of r.info.programs.slice()){
  if(performance.now()>deadline){
   await yieldFrame()
   if(!active())return
   deadline=performance.now()+7
  }
  if(p.program)p.getUniforms()
 }
}

// Compile only the additional shader variants used by the van, decals,
// visors, rigged faces and eyelids. No geometry is uploaded or drawn.
// In particular, waiting until a first blink makes the driver link a new
// morph-target program in the middle of an otherwise smooth camera move.
function primeDelivery(r,T,scene,camera){
 const current=new Set(r.info.programs)
 const geo=new T.BufferGeometry(),rig=new T.Group()
 const face=new T.MeshStandardMaterial({vertexColors:true})
 rig.add(new T.SkinnedMesh(geo,face))
 for(const count of [3,1]){
  const morph=new T.BufferGeometry()
  morph.morphAttributes.position=Array(count).fill(new T.Float32BufferAttribute([0,0,0],3))
  rig.add(new T.Mesh(morph,face))
 }
 if(r.shadowMap.enabled){
  // Three renders the matching back faces to a linear target without fog.
  const depth=new T.MeshDepthMaterial({depthPacking:T.RGBADepthPacking,side:T.BackSide})
  const lights=new T.Group()
  scene.traverseVisible(o=>{if(o.isLight)lights.add(o.clone(false))})
  const target=new T.WebGLRenderTarget(1,1),before=r.getRenderTarget()
  try{
   rig.children.forEach(o=>o.material=depth)
   r.setRenderTarget(target)
   r.compile(rig,camera,lights)
  }finally{
   r.setRenderTarget(before);target.dispose()
   rig.children.forEach(o=>o.material=face)
  }
 }
 const glass=new T.MeshStandardMaterial({transparent:true})
 const label=new T.MeshStandardMaterial({map:new T.Texture()})
 rig.add(new T.InstancedMesh(geo,face,1),new T.InstancedMesh(geo,glass,1),
  new T.Mesh(geo,new T.MeshStandardMaterial({vertexColors:true,transparent:true})),
  new T.Mesh(geo,label),new T.Mesh(geo,new T.MeshStandardMaterial({map:label.map,transparent:true})))
 // The first ballast placement uses two different bump shaders, and its
 // placement markers draw with and without tone mapping. Link them while
 // the receipt or delivery is on screen, even for a resumed shipment.
 const bumpMap=new T.Texture()
 rig.add(new T.Mesh(geo,new T.MeshStandardMaterial({bumpMap})),
  new T.Mesh(geo,new T.MeshStandardMaterial({bumpMap,map:label.map})),
  new T.Mesh(geo,new T.MeshBasicMaterial()),
  new T.Mesh(geo,new T.MeshBasicMaterial({toneMapped:false})))
 r.compile(rig,camera,scene)
 r.getContext().flush()
 const pending=r.info.programs.filter(p=>!current.has(p))
 function resolve(){
  if(!pending.length||r.getContext().isContextLost()||!r.domElement.isConnected)return
  const p=pending[0]
  if(!p.program)pending.shift()
  else if(p.isReady()){
   p.getUniforms()
   p.getAttributes()
   pending.shift()
  }
  setTimeout(resolve,16)
 }
 setTimeout(resolve,16)
}

// On ANGLE a linked program can still incur driver work the first time
// its vertex buffers are bound. Exercise the real models on one pixel and
// restore the receipt's full scene before the browser presents this frame.
function uploadDelivery(r,T,scene,camera,job){
 const rehearsal=new T.Scene(),lens=camera.clone()
 const shot=job.builder.finish().pose(0,0,camera.aspect,camera.fov)
 lens.position.copy(shot.eye);lens.lookAt(shot.target)
 rehearsal.environment=scene.environment;rehearsal.fog=scene.fog
 scene.traverseVisible(o=>{if(o.isLight){
  const light=o.clone(false)
  if(light.castShadow)light.shadow.mapSize.set(32,32)
  rehearsal.add(light)
 }})
 rehearsal.add(job.load)
 const scissor=r.getScissor(new T.Vector4()),enabled=r.getScissorTest()
 try{
  r.setScissorTest(true);r.setScissor(0,0,1,1)
  r.shadowMap.needsUpdate=true
  r.render(rehearsal,lens)
 }finally{
  r.setScissor(scissor);r.setScissorTest(enabled)
  rehearsal.remove(job.load)
  rehearsal.children.forEach(o=>o.shadow?.dispose())
  r.render(scene,camera)
 }
}

export function trialRenderer(canvas,T,getState){
 // Keep a stable handle for the world, camera and weather. Each actual
 // renderer owns its own context and must receive its own methods' calls.
 const plan=requestedQuality()==='plan'
 let active=!plan&&webgl(canvas,T)
 if(!active){
  // WebGL initialization may have locked the original surface even if
  // the driver then failed. Never request 2D on that canvas.
  const next=plan?canvas:canvas.cloneNode(false)
  active=planRenderer(next,T,getState)
  if(next!==canvas)canvas.replaceWith(next)
 }
 function mark(){
  document.body.dataset.renderer=active.diagram?'canvas2d':active.economy?'webgl2-lite':'webgl2'
  return active.domElement
 }
 function swap(next){
  discard()
  const previous=active
  next.outputColorSpace=previous.outputColorSpace
  next.toneMapping=previous.toneMapping
  next.toneMappingExposure=previous.toneMappingExposure
  next.shadowMap.type=previous.shadowMap.type
  next.shadowMap.autoUpdate=previous.shadowMap.autoUpdate
  next.localClippingEnabled=previous.localClippingEnabled
  previous.domElement.replaceWith(next.domElement)
  active=next
  previous.dispose()
  // A detached 3D canvas will never be reused. Release the WebGL context
  // promptly, before repeated 2D/3D switches hit the browser's context cap.
  if(!previous.diagram&&!previous.getContext().isContextLost())previous.forceContextLoss()
  return mark()
 }
 mark()
 const prepared=new WeakMap()
 // The loader restores a copy of the archive and can migrate it. Only
 // reuse models if the actual design, device and paid items still match.
 const shipmentKey=g=>JSON.stringify([g.receipt,g.plan,g.dev])
 let staged
 const lost=r=>!r.diagram&&r.getContext().isContextLost()
 function discard(){staged?.resolve?.(false);staged?.builder.dispose();staged=null}
 const controls={
  discardDelivery:discard,
  hasShipment:(game,job=staged)=>!!job?.ready&&job===staged&&
   (job.match?job.match===shipmentKey(game):job.game===game&&job.receipt===game.receipt),
  async finishShipment(){
   const r=active,job=staged
   if(job?.ready&&!r.diagram&&r.extensions.has('KHR_parallel_shader_compile'))
    await finishPrograms(r,()=>active===r&&staged===job)
  },
  async prefetchDelivery(scene,camera,game,build){
   const r=active
   if(lost(r))return null
   // A click can beat the first frame of the receipt. Join that build
   // instead of draining the remaining steps in takeDelivery().
   if(game.phase==='dispatch'){
    if(staged?.game!==game||staged.receipt!==game.receipt)
     controls.prepareDelivery(scene,camera,game,build)
    return staged.pending
   }
   const load=new T.Group()
   discard()
   const job={game,load,match:shipmentKey(game)}
   // Inspection focus changes on the restored game after the hand-off.
   const view={...game,get freightView(){return job.game.freightView},get freightRow(){return job.game.freightRow}}
   try{
    job.builder=build(load,view)
    staged=job
    const parallel=!r.diagram&&r.extensions.has('KHR_parallel_shader_compile')
    if(parallel&&!prepared.get(r)?.has(r.shadowMap.enabled)){
     await yieldFrame()
     if(staged!==job||active!==r||lost(r))return false
     primeDelivery(r,T,scene,camera)
     prepared.set(r,new Set([r.shadowMap.enabled]))
    }
    for(;;){
     await yieldFrame()
     if(staged!==job||active!==r||lost(r))return false
     if(job.builder.advance())break
    }
    if(parallel){
     r.compile(load,camera,scene)
     r.getContext().flush()
    }
    job.ready=true
    return job
   }catch(error){
    if(staged===job)discard()
    console.warn('Anlieferung',error)
    return null
   }
  },
  prepareDelivery(scene,camera,game,build){
   const r=active
   if(staged?.match&&game.phase==='delivery'&&shipmentKey(game)===staged.match){
    staged.game=game;staged.receipt=game.receipt
   }
   if(staged&&!(staged.game===game&&staged.receipt===game.receipt&&game.phase==='delivery')){
    discard()
   }
   if(game.phase==='dispatch'){
    const load=new T.Group()
    const job=staged={game,receipt:game.receipt,load,builder:build(load,game)}
    job.pending=new Promise(resolve=>job.resolve=resolve)
    function advance(){
     if(active!==r||staged!==job)return
     if(lost(r))return discard()
     try{
      if(!job.builder.advance())return requestAnimationFrame(advance)
      if(!r.diagram&&r.extensions.has('KHR_parallel_shader_compile')){
       r.compile(load,camera,scene)
       r.getContext().flush()
      }
     }catch(error){
      job.resolve(null)
      discard()
      console.warn('Anlieferung',error)
      return
     }
     job.ready=true
     job.resolve(job)
     if(!r.diagram)requestAnimationFrame(upload)
    }
    function upload(){
     if(active!==r||staged!==job||r.getContext().isContextLost())return
     // Never let the rehearsal consume the first shadow update of the
     // house. The receipt camera also needs its first draw before reuse.
     if(r.shadowMap.enabled&&r.shadowMap.needsUpdate||
        r.info.programs.some(p=>!p.isReady()))return requestAnimationFrame(upload)
     uploadDelivery(r,T,scene,camera,job)
    }
    requestAnimationFrame(()=>setTimeout(advance,0))
   }
   if(!['layout','device','order','dispatch','delivery','safety'].includes(game.phase))return
   if(r.diagram||!r.extensions.has('KHR_parallel_shader_compile'))return
   const modes=prepared.get(r)??new Set()
   if(modes.has(r.shadowMap.enabled))return
   modes.add(r.shadowMap.enabled)
   prepared.set(r,modes)
   // Restoring directly into unloading skips the receipt. Compile here,
   // so launchWorld can wait for these programs before first presentation.
   if(game.phase==='delivery'&&game.arrival===1){
    if(!r.getContext().isContextLost())primeDelivery(r,T,scene,camera)
   }else requestAnimationFrame(()=>setTimeout(()=>{
    if(active===r&&!r.getContext().isContextLost())primeDelivery(r,T,scene,camera)
   },0))
  },
  takeDelivery(stage,game,build){
   const ready=staged
   staged=null
   if(!ready)return build(stage,game)
   const truck=ready.builder.finish()
   stage.add(...ready.load.children.slice())
   return truck
  },
  usePlan(){
   if(active.diagram)return null
   return swap(planRenderer(active.domElement.cloneNode(false),T,getState))
  },
  use3D(){
   if(!active.diagram){configureDisplay(active);return mark()}
   // A failed probe must leave the working 2D canvas and controls intact.
   const next=webgl(active.domElement.cloneNode(false),T)
   if(!next)return null
   return swap(next)
  }
 }
 return new Proxy(controls,{
  get(target,key){
   if(Object.hasOwn(target,key))return target[key]
   const value=active[key]
   return typeof value==='function'?value.bind(active):value
  },
  set(target,key,value){active[key]=value;return true}
 })
}
function webgl(canvas,T){
 let gl=null
 try{gl=canvas.getContext('webgl2',{alpha:false,antialias:false,powerPreference:'low-power'})}catch{}
 if(gl&&!gl.isContextLost()){
  try{
   const r=new T.WebGLRenderer({canvas,context:gl,alpha:false,antialias:false,powerPreference:'low-power'})
   // Query optional capabilities alongside context creation. On ANGLE a
   // first extension query can otherwise wait for preceding texture uploads.
   r.extensions.has('KHR_parallel_shader_compile')
   r.capabilities?.getMaxAnisotropy()
   configureDisplay(r)
   return r
  }catch{/* WebGL may be exposed but fail during initialization. */}
 }
 return null
}
function planRenderer(canvas,T,getState){
 canvas.dataset.quality='plan'
 canvas.dataset.shadowSize='0'
 delete canvas.dataset.resolution
 const ctx=canvas.getContext('2d',{alpha:false})
 if(!ctx)throw Error('Canvas ist in diesem Browser nicht verfügbar.')
 let dpr=1,idle
 return {
  domElement:canvas,diagram:true,economy:true,pixelBudget:1350000,shadowMap:{},
  dispose(){clearTimeout(idle)},
  setPixelRatio(val){dpr=val},
  setSize(w,h){clearTimeout(idle);canvas.width=Math.floor(w*dpr);canvas.height=Math.floor(h*dpr)},
  render(scene,camera){
   clearTimeout(idle)
   camera.updateMatrixWorld()
   scene.updateMatrixWorld()
   const state=getState()
   drawPlan(ctx,T,state,camera)
   // Refine only a stationary interior. Reuse the current camera and cutaway
   // without building the models again, and cancel on navigation or motion.
   const preview=state.housePreview
   const room=preview?.floor>=0||state.stageCode==='operation'&&state.game?.operation?.view==='inside'&&state.game.plan.houseDesign
   if(room&&canvas.width*canvas.height>280000)idle=setTimeout(()=>{
    const current=getState()
    if(current.game!==state.game||current.stageCode!==state.stageCode||
      current.stage.userData.housePreview!==preview||!preview&&current.game.operation?.view!=='inside')return
    drawPlan(ctx,T,{...current,roomDetail:true},camera)
   },195)
  }
 }
}
