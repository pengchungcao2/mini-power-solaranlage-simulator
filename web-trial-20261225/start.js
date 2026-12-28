let prevTime=0,lastDraw=null,nextDraw=0,pendingRead=null
connectDisplay((key,mode)=>{
 if(busy||window.trialHalted)return false
 if(w&&!(key==='resolution'&&w.renderer.diagram)&&!switchGraphics(mode)){
  notice2D(false,true)
  return false
 }
 if(key==='quality'){
  explicitPlan=mode==='plan'
  graphicsPreference(mode)
  const field=$('trial-graphics')
  if(field)field.value=mode
 }
 return true
},()=>w?.renderer.diagram)
ui.addEventListener('change',e=>{
 if(e.target.id!=='trial-graphics')return
 e.target.blur()
 chooseGraphics(e.target.value)
})
function tick(ms){
 if(window.trialHalted)return
 if(pendingRead&&!pendingRead.current())cancelRead()
 if(settingsOpen()){prevTime=lastDraw=ms;nextDraw=0;requestAnimationFrame(tick);return}
 if(!document.hidden&&!labIsOpen()&&screen!=='home'&&!busy&&!menuPage){
   progress(ms)
   const dt=Math.max(0,(ms-prevTime)/1000)
   tickArrayCut(dt)
   // Preserve the fractional refresh interval on 75, 90 and 144 Hz screens.
   // RAF times can be rounded, so allow a half millisecond of jitter.
   const interval=w.renderer.economy?40:1000/60
   const renderDue=ms+.5>=nextDraw
   if(g.phase==='delivery')shipTick(Math.min(.25,dt),renderDue)
   if(g.phase==='day')sunView.tick(Math.min(.5,dt))
   if(retrofitting())runUpgrade(Math.min(.25,dt))
   else if(g.phase==='operation')monitor.tick(Math.min(.5,dt))
   // Preserve elapsed time for interaction and simulation. Throttle only the renderer.
   if(renderDue){
    w.draw(Math.max(0,Math.min(.32,(ms-(lastDraw??prevTime))/1000)))
    lastDraw=ms
    // Drop missed deadlines after a stall without a burst of catch-up draws.
    nextDraw=(nextDraw&&ms-nextDraw<interval?nextDraw:ms)+interval
   }
 }else nextDraw=0
 prevTime=ms
 requestAnimationFrame(tick)
}
function cancelRead(){
 // Closing a save dialog discards its preview. A receipt still owns its
 // queued delivery when the player opens Pause before it finishes.
 if(pendingRead?.action!=='readDispatch')w.renderer.discardDelivery()
 pendingRead=null
}
// When the world already exists, keep the current screen interactive while
// preparing a different shipment. Leaving the confirmation cancels the job.
async function switchShipment(action,mode,next,index){
 const owner=g,from=screen,page=menuPage,canvas=w.renderer.domElement
 const dispatch=action==='readDispatch',receipt=next.receipt
 const job=pendingRead={action,current:()=>!window.trialHalted&&!settingsOpen()&&!labIsOpen()&&
  g===owner&&screen===from&&menuPage===page&&canvas===w.renderer.domElement&&
  (dispatch?g.phase==='dispatch'&&g.receipt===receipt:
   index?saveTab===mode&&selectedSlot===index&&slotList[index-1]?.game===next:data.ongoing[mode]===next)}
 try{
  for(;;){
   // A resize can rebuild the previous layout and dispose of our preview.
   // Only hand off the exact job we awaited, requeue if it was displaced.
   const ready=await w.previewShipment(next)
   if(pendingRead!==job||!job.current())return
   if(ready===null)return tell('Laden fehlgeschlagen. Der Spielstand bleibt erhalten.')
   if(!ready)continue
   await w.renderer.finishShipment()
   if(pendingRead!==job||!job.current())return
   if(w.renderer.hasShipment(next,ready))break
  }
  if(dispatch){pendingRead=null;return route(action)}
  // Use the ordinary final checks, including a fresh slot read and comparison
  // with the exact bytes selected before any asynchronous work.
  if(index)saveAction('readSlot',index)
  else resumeGame(mode,data.ongoing[mode])
 }finally{
  if(pendingRead===job)cancelRead()
 }
}
function notice2D(lost=false,failed=false){
 const message=lost?'3D unterbrochen. Du kannst in 2D weiterspielen und mit „3D“ erneut starten.':
  location.hash==='#plan'&&!failed?'2D-Planansicht aktiv. Mit „3D“ wechselst du die Ansicht.':
  'WebGL 2 ist gerade nicht verfügbar. Dein Spiel läuft in 2D weiter. Mit „3D“ erneut versuchen.'
 const studio=ui.querySelector('.hd-status')
 if(studio)studio.textContent=message
 else tell(message,true)
}
function switchGraphics(mode){
 const r=w.renderer
 if(mode==='plan'){
  if(!r.diagram)w.replaceCanvas(r.usePlan())
  if(screen!=='home')w.draw(0)
  return true
 }
 try{
  const next=r.use3D()
  if(!next)return false
  w.replaceCanvas(next)
  if(screen!=='home')w.draw(0)
  return !r.diagram
 }catch(error){
  console.warn('3D',error)
  if(!r.diagram)w.replaceCanvas(r.usePlan())
  return false
 }
}
async function launchWorld(action){
 busy=true
 const loading=$('loading')
 loading.hidden=false
 $('loadText').textContent='Baustelle wird vorbereitet …'
 try{
  await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))
  // Opening the audio device can block the main thread in a fresh browser.
  // Let the GPU start linking first. Keep both jobs under the loading screen.
  const warmEffects=()=>{if(navigator.userActivation?.hasBeenActive)prepareEffects()}
  w=makeWorld($('world'))
  /*controllers*/
  w.onDot(pickWorldDot)
  let recovered=false
  window.trialRecover=()=>{
   if(window.trialHalted||w.renderer.diagram)return false
   w.replaceCanvas(w.renderer.usePlan())
   const field=$('trial-graphics')
   if(field)field.value='plan'
   recovered=true
   if(!busy){
    if(screen!=='home')w.draw(0)
    notice2D(true)
   }
   return true
  }
  await w.ready
  const [command,value]=action.split(':')
  const reading=command==='resume'||command==='readSlot'
  const mode=command==='readSlot'?saveTab:command==='resume'?value:command
  const next=command==='readSlot'?slotList[Number(value)-1]?.game:data.ongoing[mode]
  const shipment=next?.phase==='delivery'&&next.receipt&&playable(next,mode)?next:null
  // The sky and streets are ready before the saved house and its hardware.
  // Link their shaders while the saved view and any cargo are assembled.
  if(reading)await w.previewSite()
  if(!w.renderer.diagram||reading&&shipment){
   // Direct loads do not pass through the receipt. Split the van, cargo
   // and animated workers over frames before entering the saved scene.
   await new Promise(resolve=>requestAnimationFrame(()=>setTimeout(resolve,0)))
   if(reading&&shipment)await w.previewShipment(shipment)
  }
  busy=false
  launching=true
  try{route(action)}finally{launching=false}
  if(reading&&screen==='home'){
   // The slot may have changed in another tab while the renderer was
   // starting. Keep the refreshed selector and wait for a new selection.
   w.renderer.discardDelivery()
   if(!window.trialHalted)loading.hidden=true
   prevTime=performance.now()
   requestAnimationFrame(tick)
   return
  }
  // Use time spent compiling the plan to build the pending shipment for
  // "Fortsetzen". Loading a slot still goes through the normal checks above.
  if(reading||command==='free'||shipment||g.phase==='safety'){
   busy=true
   try{await w.warm(reading?null:shipment,warmEffects)}finally{busy=false}
  }else warmEffects()
  w.draw(.016)
  prevTime=performance.now()
  if(!window.trialHalted)loading.hidden=true
  if(w.renderer.diagram)notice2D(recovered)
  requestAnimationFrame(tick)
 }catch(e){window.trialFailure('Die Ansicht konnte nicht geladen werden. '+e.message);console.error(e)}
}
home()
labHandoff()
if(!window.trialHalted)$('loading').hidden=true
if(!storage)tell('Speichern gesperrt. Dein Fortschritt bleibt nur hier geöffnet.')
else if(priorBonus)tell(num(priorBonus)+' Bonusmünzen für deine bisherigen Erfolge',true)

