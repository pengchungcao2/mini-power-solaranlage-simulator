import {eventControl} from './event-target.js'
import {grade,gradeLinearFog,gradeCanvas} from './scene-grade.js'
import {sourceText} from './languages.js'
import {settingsOpen} from './settings-session.js'
import {configureDisplay,displayShadow,requestedQuality,resizeDisplay,sampleDisplay} from './display-settings.js'
import * as T from 'three'
import {buildEstate} from './lab-estate.js'
import {batteryCase} from './lab-hardware-models.js'
import {mountGarage} from './lab-garage-scene.js'
import {spatialPlan} from './lab-spatial.js'
import {playback} from './lab-playback.js'
import {precipitation} from './lab-precipitation.js'
import {conditionText,nextWetHour} from './lab-precip-record.js'

const {max,min,sin,cos,PI}=Math,deg=PI/180,clamp=T.MathUtils.clamp
const tags='ABCD',vec=()=>new T.Vector3()
const formats=[0,1,2,3].map(d=>new Intl.NumberFormat('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}))
const fmt=(x,d=0)=>Number.isFinite(x)?formats[d].format(x):'–'
const pad=t=>String(t).padStart(2,'0')
function write(el,t){if(el&&sourceText(el)!==t)el.textContent=t}
const noon=new T.Color(0xbad9ed),night=new T.Color(0x1d344c)
// At reset, keep every installed stack and the controller in frame. Fit
// their actual corners once in camera space. Orbiting never changes zoom.
function storageFrame(items,center,yaw,tilt,fov){
 const inverse=new T.Quaternion().setFromEuler(new T.Euler(-tilt*deg,yaw*deg,0,'YXZ')).invert()
 const tan=Math.tan(fov*deg/2)*.84,corners=[]
 for(const item of items){
  const {x:w,y:h,z:d}=item.userData.size
  const lead=item.userData.mc4?.119:0
  for(const x of [-w/2-lead,w/2+lead])for(const y of [0,h+(lead?.044:0)])for(const z of [-d/2,d/2+lead*.32]){
   const point=item.localToWorld(new T.Vector3(x,y,z)).sub(center).applyQuaternion(inverse)
   corners.push([Math.abs(point.x)/tan,Math.abs(point.y)/tan,point.z])
  }
 }
 return aspect=>{
  let distance=.18
  for(const [x,y,z] of corners)distance=max(distance,z+max(x/aspect,y))
  return distance
 }
}
export function sceneFor(el,p,i,run,lane=null){
 const clock=lane||playback(p,i,run),plan=spatialPlan(clock.p)
 const body=buildEstate(clock.p,run.rig,plan)
 const garage=mountGarage(body,plan,clock.p)
 const scene=new T.Scene(),eye=new T.PerspectiveCamera(36,1,.024,250)
 const storage=[...body.towers,body.hub].filter(Boolean)
 const focusUnit=body.battery||body.inverter
 const stacked=!!focusUnit?.userData.columns?.[0]?.packs.length
 const hms=!!focusUnit?.userData.mc4
 const storageYaw=(hms?-11:stacked?-18:12)+(plan.battery?.yaw??plan.device?.yaw??0),storageTilt=hms?7:stacked?11:16
 const units=[...new Set([...storage,body.inverter,body.battery].filter(Boolean))]
 const fit=units.length&&(lane||run.rig.installed&&(plan.rig||run.rig.acStorage))?
  storageFrame(units,body.focus.battery.center,storageYaw,storageTilt,eye.fov):null
 const fullHeight=focusUnit?.userData.size.y||0
 const headHeight=stacked?min(fullHeight,batteryCase(focusUnit.userData.id)[1]):fullHeight
 const headX=stacked&&focusUnit.userData.id==='tbat58v2'?(batteryCase('tbat58v2')[0]-focusUnit.userData.size.x)*.5:0
 const detail=focusUnit?.localToWorld(vec().set(headX,fullHeight-headHeight*.39,focusUnit.userData.size.z*.21))
 const aim=vec()
 const sky=new T.HemisphereLight(0xfffcf8,0xc3b9ad,1.9)
 const sun=new T.DirectionalLight(0xffefd7,2)
 const fill=new T.DirectionalLight(0xc9dfff,.7)
 sun.castShadow=true;sun.shadow.mapSize.set(1024,1024)
 // This directional light is fixed in world space. Camera orbit, indicators,
 // energy pulses and falling drops never move a shadow caster.
 sun.shadow.autoUpdate=false
 const previousSun=vec(),previousAim=vec()
 let shadowView,shadowLevel,shadowAway
 sun.shadow.bias=-.00015;sun.shadow.normalBias=.008;sun.shadow.radius=1.5
 scene.fog=new T.Fog(0xd0e2e8,33,96)
 scene.background=new T.Color()
 scene.add(body.root,sky,sun,sun.target,fill,fill.target)
 const weather=precipitation(scene,body,clock.p)
 const panel=el.querySelector('.v-field'),pins=el.querySelector('.v-pins')
 const cells=Object.fromEntries([...el.querySelectorAll('[data-val]')].map(a=>[a.dataset.val,a]))
 const totals=lane?[]:[...el.closest('article').querySelectorAll('[data-ytd^="'+i+'-"]')]
 const known=run.year&&run.rig.has
 let frame,stamp=-1,pinKey=''
 function values(f){
  if(!run.year)return
  const x=f.trace
  if(cells.garage&&clock.p.ev?.enabled){
   const percent=clamp(x.evSoc/clock.p.ev.capacity*100,0,100)
   const where=x.evAway?'Unterwegs':'Zu Hause'
   write(cells.garage,where+' · '+fmt(percent)+' % · '+fmt(x.evW)+' W · davon '+fmt(x.evPv)+' W PV')
   cells.garage.title='Wallbox · '+fmt(x.evGrid)+' W Netzbezug · '+fmt(x.evPv)+' W Solarstrom'
  }
  write(cells.pv,fmt(x.available)+' W')
  write(cells.load,fmt(x.load)+' W')
  if(cells.garage)cells.load.title='Haus '+fmt(x.load-x.evW)+' W · Wallbox '+fmt(x.evW)+' W'
  // A car can finish part-way through a 5-minute bin with import and
  // export in successive fractions. Keep both readings on those bins.
  const both=clock.p.ev?.enabled&&!f.outage&&x.grid>.5&&x.feed>.5
  write(cells.direction,both?'Bezug / Abgabe':f.outage?(x.short?'Fehlend':'Netzausfall'):x.feed>.5?'Ins Netz':'Bezug')
  write(cells.grid,(both?fmt(x.grid)+' / '+fmt(x.feed):fmt(x.short||x.feed||x.grid))+' W')
  write(cells.status,known?x.out>.5?'Entlädt':x.charge>.5?'Lädt':'Akku':'Ohne Akku')
  const percent=run.rig.usable?clamp(x.soc/run.rig.usable*100,0,100):0
  write(cells.soc,known?((x.out||x.charge)>.5?fmt(x.charge||x.out)+' W · ':'')+fmt(percent)+' %':'–')
  cells.soc.title=fmt(x.soc,3)+' kWh oberhalb der Reserve'
  write(cells.sum,fmt(f.euros,2)+' €')
  write(cells.saving,fmt(f.savedPerHour,3)+' €/h')
  write(cells.bill,fmt(f.used,1)+' kWh selbst')
  for(const td of totals){
   const key=td.dataset.ytd.split('-')[1]
   write(td,fmt(f[key],2)+(key==='bill'?' €':' kWh'))
  }
 }
 function update(s,params,t){
  const k=s.day*288+s.step
  if(lane)frame=lane.frame
  else if(k!==stamp){stamp=k;frame=clock.at(s.day,s.step);values(frame)}
  const {view,level}=params
  body.update({...frame,view,level,t,displaySOC:lane?.soc})
  garage?.update(frame,params,t)
  return frame
 }
 function orient(params,aspect,t){
  const {view,level}=params
  const home=view==='home',equipment=view==='battery',parking=view==='garage'&&garage
  const focus=home&&body.focus.levels?.[level]||body.focus[view]||(view==='garage'?body.focus.house:body.focus.installation)
  const {radius}=focus
  // With an AC-coupled inverter and a store, their combined centre lies
  // in empty air. Ease a close pinch towards the battery in all lanes.
  const center=equipment&&lane&&detail?aim.copy(focus.center).lerp(detail,
    1-T.MathUtils.smoothstep(params.zoom,.38,.98)):focus.center
  let yaw=0,tilt=24,scale=.89
  if(home){yaw=10;tilt=42;scale=.88}
  else if(equipment){yaw=storageYaw;tilt=storageTilt;scale=aspect>1.3?.5:.63}
  else if(view==='house'||view==='garage'&&!garage){yaw=26;tilt=18;scale=.88}
  else if(parking){yaw=garage.yaw;tilt=garage.tilt;scale=garage.scale*clamp(1.17/aspect,1,1.14)}
  else if(view==='panels'){
   tilt=clamp(90-plan.panels[0].tilt,9,81);yaw=plan.panels[0].yaw||0;scale=1.01
  }else if(plan.site==='balcony'){tilt=41;yaw=12;scale=aspect>1.3?.76:.84}
  else if(plan.site==='flat'||plan.site==='pitch'){tilt=48;yaw=12;scale=.96}
  else if(plan.site==='fence'){tilt=18;yaw=plan.panels[0].yaw||0}
  else{tilt=26;yaw=13}
  const turn=parking?clamp(params.turn,garage.minTurn,garage.maxTurn):params.turn
  const phi=(yaw+turn)*deg
  eye.aspect=aspect
  const distance=params.zoom*(equipment&&fit?fit(aspect):radius*scale/sin(Math.atan(Math.tan(eye.fov*deg/2)*min(1,aspect))))
  const alpha=clamp(tilt+params.pitch,parking?garage.minTilt(phi,distance): -8,88)*deg
  const range=max(0,distance+radius-33)
  scene.fog.near=33+range;scene.fog.far=96+range
  eye.far=max(250,distance+3*radius);eye.updateProjectionMatrix()
  eye.position.set(sin(phi)*cos(alpha),sin(alpha),cos(phi)*cos(alpha)).multiplyScalar(distance).add(center)
  eye.lookAt(center);eye.updateMatrixWorld()
  const light=frame.sun
  sky.intensity=(home||equipment?2.08:.69+light.light*1.14)*light.sky*grade.sky
  sky.color.setRGB(.61+light.light*.35,.72+light.light*.24,1)
  sun.target.position.copy(center);fill.target.position.copy(center)
  fill.position.copy(eye.position).add(new T.Vector3(1,2,0));fill.intensity=(home||equipment?.89:.48)*grade.sky
  sun.position.set(light.x,max(light.y,.04),light.z).multiplyScalar(44).add(center)
  sun.intensity=light.y<0?0:light.light*light.beam*(home?.58:2.16)*grade.sun
  const width=max(equipment?1.8:3,radius*1.3)
  Object.assign(sun.shadow.camera,{left:-width,right:width,top:width,bottom:-width,near:1,far:90})
  sun.shadow.camera.updateProjectionMatrix()
  if(home)scene.background.set(0x162e40);else scene.background.lerpColors(night,noon,light.light)
  scene.fog.color.copy(scene.background)
  const away=frame.trace?.evAway
  if(!sun.shadow.map||shadowView!==view||shadowLevel!==level||shadowAway!==away||
    !previousSun.equals(sun.position)||!previousAim.equals(center)){
   sun.shadow.needsUpdate=true
   previousSun.copy(sun.position);previousAim.copy(center)
   shadowView=view;shadowLevel=level;shadowAway=away
  }
  const moving=weather.update(frame,params.weatherFX,t,eye,center,sky,sun)
  gradeLinearFog(scene.fog)
  return moving
 }
 function annotate(params,width,height){
  const show=(lane?frame.perPanel?.length&&width>=270:run.year&&width>=205)&&body.panelRoot.visible&&!['home','house','garage'].includes(params.view)
  const ids=show?body.panels.length<=4&&width>=270?body.panels.map((_,j)=>j):[params.panel]:[]
  if(pinKey!==ids.join(',')){
   pinKey=ids.join(',');pins.replaceChildren(...ids.map(()=>document.createElement('span')))
  }
  let last=[]
  ids.forEach((j,k)=>{
   const panel=body.panels[j],el=pins.children[k]
   const v=panel.getWorldPosition(vec())
   const facing=vec().set(0,0,1).applyQuaternion(panel.getWorldQuaternion(new T.Quaternion())).dot(eye.position.clone().sub(v))>0
   v.project(eye)
   const x=(v.x+1)*width/2,y=(1-v.y)*height/2
   el.hidden=!facing||v.z>1||x<21||x>width-21||y<12||y>height-12||last.some(a=>Math.abs(a.x-x)<61&&Math.abs(a.y-y)<25)
   if(el.hidden)return
   last.push({x,y})
   el.style.left=x+'px';el.style.top=y+'px'
   el.classList.toggle('v-chosen',j===params.panel)
   write(el,fmt(frame.perPanel[j])+' W')
  })
 }
 function pick(x,y,params){
  if(params.view==='garage')return null
  const caster=new T.Raycaster()
  caster.setFromCamera({x,y},eye)
  if(params.view==='home'){
   const a=caster.intersectObjects((body.appliances||[]).filter(a=>a?.visible),false)[0]
   return a?{appliance:a.object.userData.applianceIndex}:null
  }
  if(params.view==='battery')return {battery:true}
  const b=storage[0]?.parent?.visible&&caster.intersectObjects(storage,true)[0]
  const hit=caster.intersectObjects(body.panels,true)[0]
  if(b&&(!hit||b.distance<hit.distance))return {battery:true}
  return hit?{panel:hit.object.userData.panelIndex}:null
 }
 function dispose(){weather.dispose();garage?.dispose();sun.shadow.dispose();body.dispose();scene.clear()}
 return {scene,sun,eye,el,panel,body,plan,garage,pick,dispose,annotate,orient,update,run}
}
let renderer
export function getRenderer(view='lab'){
 if(renderer&&!renderer.getContext().isContextLost()){
  configureDisplay(renderer,view)
  return renderer
 }
 const saving=requestedQuality()==='eco'
 const canvas=document.createElement('canvas'),options={antialias:!saving,alpha:true,powerPreference:'low-power'}
 const context=canvas.getContext('webgl2',options)
 if(!context)throw Error('WebGL 2 nicht verfügbar')
 renderer=new T.WebGLRenderer({canvas,context,...options})
 renderer.autoClear=false
 configureDisplay(renderer,view)
 renderer.shadowMap.type=T.PCFShadowMap
 renderer.toneMapping=T.ACESFilmicToneMapping
 renderer.toneMappingExposure=1.1
 renderer.domElement.className='v-image'
 gradeCanvas(renderer.domElement)
 renderer.domElement.setAttribute('aria-hidden','true')
 return renderer
}
export function disposeLabRenderer(){
 if(renderer){renderer.dispose();if(!renderer.getContext().isContextLost())renderer.forceContextLoss();renderer=null}
}
// Keep compiled programs warm between sessions, but never keep a hidden
// multisampled 4K framebuffer alive behind the main game.
export function parkLabRenderer(gl){
 if(!gl)return
 gl.renderLists.dispose()
 if(!gl.domElement.isConnected&&!gl.getContext().isContextLost())gl.setDrawingBufferSize(1,1,1)
}
export const initialCamera=()=>({turn:0,pitch:0,zoom:1,panel:0,view:'installation',level:0,weatherFX:'auto'})


export function mountScene(root,s,{fail,save,edit}){
 const pick=q=>root.querySelector(q),deck=pick('.v-grid')
 if(!deck)return null
 const a=s.camera
 a.panel=clamp(a.panel,0,s.p.panels.length-1)
 const scenes=[],all=new AbortController()
 const on=(el,key,fn,opt={})=>el.addEventListener(key,fn,{...opt,signal:all.signal})
 const gl=getRenderer(),canvas=gl.domElement
 const weatherPicker=pick('#v-weather-fx'),motion=matchMedia('(prefers-reduced-motion: reduce)')
 let falling=false
 let playing=false,gone=false,raf=0,resize,dirty=true,last=0,previous=0,rest=0,resizing=true,current=true
 let width=0,height=0,tiles=[],watch,previousDay=s.day
 const arr=q=>[...root.querySelectorAll(q)]
 const play=pick('#v-play'),day=pick('#v-day'),time=pick('#v-clock'),date=pick('#v-date'),floor=pick('#v-floor')
 const watts=arr('#v-watts b')
 function stop(saveState=true){
  if(gone)return
  playing=false
  write(play,'▶');play.setAttribute('aria-label','Zeit starten')
  if(saveState)save()
 }
 function toggle(){
  if(playing){stop();return}
  if(s.day===364&&s.step===287){s.day=0;s.step=0}
  rest=0;previous=performance.now();playing=true;dirty=true
  write(play,'Ⅱ');play.setAttribute('aria-label','Zeit anhalten')
 }
 function dispose(){
  if(gone)return
  gone=true;cancelAnimationFrame(raf);all.abort();resize?.disconnect();watch?.disconnect()
  canvas.remove();scenes.forEach(q=>q.dispose())
  parkLabRenderer(gl)
 }
 function reshape(){
  const rect=deck.getBoundingClientRect()
  if(!rect.width||!rect.height)return false
  width=Math.round(rect.width);height=Math.round(rect.height)
  resizeDisplay(gl,width,height)
  for(const q of scenes)displayShadow(q.sun,gl)
  tiles=scenes.map(({panel})=>{
   const r=panel.getBoundingClientRect()
   return {x:Math.round(r.left-rect.left),y:Math.round(rect.bottom-r.bottom),w:Math.round(r.width),h:Math.round(r.height)}
  })
  resizing=false;return true
 }
 function paint(ms){
  if(resizing&&!reshape())return
  if(gl.adaptive)sampleDisplay(gl,playing?ms:0)
  const d=new Date(Date.UTC(2023,0,s.day+1))
  write(date,d.getUTCDate()+'. '+['Jan','Feb','Mär','Apr','Mai','Jun','Jul','Aug','Sep','Okt','Nov','Dez'][d.getUTCMonth()])
  write(pick('#v-time'),pad(Math.floor(s.step/12))+':'+pad(s.step%12*5))
  time.value=s.step;day.value=s.day
  write(pick('#v-index'),'M'+(a.panel+1)+' / '+s.p.panels.length)
  floor.hidden=a.view!=='home'||scenes[0].body.levels<2
  write(floor,a.level?'1. OG ↕':'EG ↕')
  for(const z of arr('[data-cam]'))z.setAttribute('aria-pressed',String(z.dataset.cam===a.view))
  const hint=a.view==='home'?'Gerät antippen · Zeitplan oder Leistung ändern':
   a.view==='garage'?(scenes[0].garage?'Ziehen zum Drehen · Grün bedeutet Laden':'Kein freier Stellplatz im Modell'):
   a.view==='battery'?'Speicher antippen zum Wechseln':'Ziehen zum Drehen · Modul antippen'
  const condition=a.view==='home'?'':conditionText(s.p,s.day,s.step*5,a.weatherFX)
  write(pick('#v-note'),(condition?condition+' · ':'')+hint+(scenes[0].plan.approximate?' · Lage angenähert':'')+(a.view==='battery'?' · Leitungswege schematisch, keine Anschlussanleitung':s.p.origin==='UE5'?' · AC-Weg schematisch':''))
  gl.setScissorTest(false)
  gl.setClearColor(0,0);gl.clear(true,true,true);gl.setScissorTest(true)
  falling=false
  for(const [i,q] of scenes.entries()){
   const {x,y,w,h}=tiles[i]
   if(!w||!h)continue
   const f=q.update(s,a,ms/1000)
   falling=q.orient(a,w/h,motion.matches?1:ms/1000)||falling
   gl.setViewport(x,y,w,h);gl.setScissor(x,y,w,h)
   gl.render(q.scene,q.eye)
   q.annotate(a,w,h)
   write(watts[i],tags[i]+' '+fmt(f.perPanel[a.panel])+' W')
  }
  gl.setScissorTest(false);dirty=false;last=ms
 }
 function tick(ms){
  if(gone)return
  if(!root.isConnected){dispose();return}
  if(!document.hidden&&root.open&&!settingsOpen()){
   if(playing){
    rest+=max(0,ms-previous)*s.tempo/300000
    if(rest>=1){
     let step=s.day*288+s.step+Math.floor(rest)
     rest%=1
     if(step>=105119){step=105119;stop(false)}
     s.day=Math.floor(step/288);s.step=step%288;dirty=true
     if(!playing||s.day!==previousDay&&s.day%14===0)save()
     previousDay=s.day
    }
   }
   if(dirty||current&&ms-last>(falling&&!motion.matches?47:playing?90:410)){
    try{paint(ms)}catch(err){dispose();fail(err);return}
   }
  }
  previous=ms;raf=requestAnimationFrame(tick)
 }
 function focus(view){
  Object.assign(a,{view,turn:0,pitch:0,zoom:1});dirty=true
 }
 function zoom(dir){if(dir===0)focus(a.view);else a.zoom=clamp(a.zoom*Math.pow(.84,dir),.33,2.4);dirty=true}
 function select(j){a.panel=(j+s.p.panels.length)%s.p.panels.length;dirty=true}
 function moveDay(change){
  stop(false)
  if(change===0){s.day=0;s.step=0}
  else s.day=clamp(s.day+change,0,364)
  dirty=true;save()
 }
 function moveCamera(dx,dy){
  const garage=a.view==='garage'&&scenes[0].garage
  if(garage){
   a.turn=clamp(a.turn-dx*.38,garage.minTurn,garage.maxTurn)
   a.pitch=clamp(a.pitch+dy*.32,1-garage.tilt,88-garage.tilt)
  }else{
   a.turn=(a.turn-dx*.38)%360;a.pitch=clamp(a.pitch+dy*.32,-70,70)
  }
  dirty=true
 }
 function interact(q,i,e){
  const r=q.panel.getBoundingClientRect(),hit=q.pick((e.clientX-r.left)*2/r.width-1,1-(e.clientY-r.top)*2/r.height,a)
  if(hit?.panel!=null)select(hit.panel)
  else if(hit?.battery)q.el.querySelector('.b-change').click()
  else if(hit?.appliance!=null){stop();edit(i,hit.appliance)}
 }
 function listen(q,i){
  const area=q.panel,pointers=new Map()
  let pinched=false,activate=false
  const span=()=>{
   const [u,v]=pointers.values()
   return Math.max(1,Math.hypot(u.x-v.x,u.y-v.y))
  }
  on(area,'pointerdown',e=>{
   if(e.button!==0)return
   area.setPointerCapture(e.pointerId)
   pointers.set(e.pointerId,{x:e.clientX,y:e.clientY,move:0})
   pinched=pointers.size>1;activate=false
  })
  on(area,'pointermove',e=>{
   const drag=pointers.get(e.pointerId)
   if(!drag)return
   const before=pointers.size===2?span():0,dx=e.clientX-drag.x,dy=e.clientY-drag.y
   drag.move+=Math.hypot(dx,dy);drag.x=e.clientX;drag.y=e.clientY
   if(before){a.zoom=clamp(a.zoom*before/span(),.33,2.4);dirty=true}
   else if(!pinched&&drag.move>=5)moveCamera(dx,dy)
  })
  on(area,'pointerup',e=>{
   const point=pointers.get(e.pointerId)
   activate=!!point&&!pinched&&point.move<5&&Math.hypot(e.clientX-point.x,e.clientY-point.y)<5
   pointers.delete(e.pointerId)
  })
  on(area,'lostpointercapture',e=>pointers.delete(e.pointerId))
  // Finish the originating click before rendering a new dialog over the tap.
  on(area,'click',e=>{
   e.stopPropagation()
   if(activate){activate=false;interact(q,i,e)}
  })
  on(area,'wheel',e=>{if(e.ctrlKey||innerWidth<761)return;e.preventDefault();zoom(-Math.sign(e.deltaY))},{passive:false})
  on(area,'keydown',e=>{
   const action={ArrowLeft:()=>moveCamera(20,0),ArrowRight:()=>moveCamera(-20,0),ArrowUp:()=>moveCamera(0,20),
    ArrowDown:()=>moveCamera(0,-20),Home:()=>focus(a.view),'+':()=>zoom(1),'-':()=>zoom(-1),' ':toggle,Enter:()=>q.el.querySelector('.b-change').click()}
   if(Object.hasOwn(action,e.key)){e.preventDefault();action[e.key]()}
  })
 }
 try{
  const elements=arr('.v-cell')
  s.result.runs.forEach((r,i)=>{
   const q=sceneFor(elements[i],s.p,i,r);scenes.push(q);listen(q,i)
  })
  deck.append(canvas)
  on(window,'mp-display-change',()=>{
   configureDisplay(gl,'lab')
   resizing=dirty=true
   if(!gone&&root.open)try{paint(performance.now())}catch(error){dispose();fail(error)}
  })
  on(canvas,'webglcontextlost',event=>{event.preventDefault();dispose();fail(Error('WebGL-Kontext verloren'))})
  on(floor,'click',()=>{a.level=(a.level+1)%scenes[0].body.levels;focus('home')})
  on(play,'click',toggle)
  on(pick('#v-rate'),'change',e=>{s.tempo=Number(e.target.value);save()})
  if(weatherPicker){
   weatherPicker.value=a.weatherFX||'auto'
   on(weatherPicker,'change',()=>{
    const choice=weatherPicker.value
    if(choice.startsWith('jump-')){
     stop(false)
     const at=nextWetHour(s.p,s.day,s.step,choice.slice(5))
     if(at){s.day=at.day;s.step=at.step;save()}
     if(a.view==='home')focus('house')
     weatherPicker.value='auto'
    }
    a.weatherFX=weatherPicker.value;dirty=true
   })
  }
  on(pick('#v-next'),'click',()=>select(a.panel+1));on(pick('#v-back'),'click',()=>select(a.panel-1))
  on(date,'click',()=>{
   const pane=pick('#v-calendar')
   pane.hidden=!pane.hidden;date.setAttribute('aria-expanded',String(!pane.hidden))
  })
  for(const el of arr('[data-day]'))on(el,'click',()=>moveDay(+el.dataset.day))
  for(const el of arr('[data-cam]'))on(el,'click',()=>focus(el.dataset.cam))
  for(const el of arr('[data-zoom]'))on(el,'click',()=>zoom(+el.dataset.zoom))
  for(const [el,key] of [[day,'day'],[time,'step']]){
   on(el,'input',()=>{stop(false);s[key]=Number(el.value);dirty=true})
   on(el,'change',save)
  }
  on(document,'visibilitychange',()=>{if(document.hidden&&playing)stop()})
  on(root,'click',e=>{if(eventControl(e,'[data-change],[data-act]')&&playing)stop()},{capture:true})
  resize=new ResizeObserver(()=>{resizing=dirty=true})
  resize.observe(deck);scenes.forEach(q=>resize.observe(q.panel))
  watch=new IntersectionObserver(entries=>{current=entries[0].isIntersecting;dirty=current},{root:pick('main')})
  watch.observe(deck)
  raf=requestAnimationFrame(tick)
  return {dispose,stop}
 }catch(err){dispose();throw err}
}
