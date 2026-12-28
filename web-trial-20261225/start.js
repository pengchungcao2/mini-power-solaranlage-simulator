let prevTime=0,lastDraw=0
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
 if(settingsOpen()){prevTime=lastDraw=ms;requestAnimationFrame(tick);return}
 if(!document.hidden&&!labIsOpen()&&screen!=='home'&&!busy&&!menuPage){
   progress(ms)
   const dt=Math.max(0,(ms-prevTime)/1000)
   tickArrayCut(dt)
   const renderDue=ms-lastDraw>=(w.renderer.economy?40:16)
   if(g.phase==='delivery')shipTick(Math.min(.25,dt),renderDue)
   if(g.phase==='day')sunView.tick(Math.min(.5,dt))
   if(retrofitting())runUpgrade(Math.min(.25,dt))
   else if(g.phase==='operation')monitor.tick(Math.min(.5,dt))
   // Preserve elapsed time for interaction and simulation. Throttle only the renderer.
   if(renderDue){
    w.draw(Math.min(.32,(ms-lastDraw)/1000))
    lastDraw=ms
   }
 }
 prevTime=ms
 requestAnimationFrame(tick)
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
  if(navigator.userActivation?.hasBeenActive)prepareEffects()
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
  busy=false
  launching=true
  try{route(action)}finally{launching=false}
  // The initial house and lighting are ready. Submit their shaders together
  // while the loading layer still owns the screen, before the first draw.
  if(action==='free'||g.phase==='delivery'||g.phase==='safety'||g.phase==='install'){
   busy=true
   try{await w.warm()}finally{busy=false}
  }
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

