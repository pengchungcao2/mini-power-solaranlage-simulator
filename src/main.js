import {eventControl} from './event-target.js'
import './style.css'
import './atelier.css'
import './photo.css'
import './studio.css'
import './house-editor.css'
import './economics.css'
import './material-list.css'
import {supplierLinks,saveMaterialList,installedActions} from './material-list.js'
import {studio} from './studio.js'
import {setHouse,HOUSE_TYPES,canMount,houseAt} from './house-types.js'
import {copyShape,changeShape,canUndoShape,undoShape,updateShape,syncShape} from './house-editor.js'
import {openHouseStudio} from './house-studio.js'
import {ensureHouseDesign,houseDesignIssue} from './house-design.js'
import {bindCompass} from './compass.js'
import {quote,pay,euros,restoreOffer,branchName} from './purchase.js'
import {resetMeter,installedMeter} from './smart-meter.js'
import {acStation,bindAC,needsMeter,readyForAC,restoreAC,wiredForAC} from './ac-connection.js'
import './ac-connection.css'
import {newBench,doBench,cableStation,crimpMotion} from './cable-bench.js'
import {autoSave,gameSlots,gameMode,playable,progressLabel,slots,slotName,slotDetail} from './game-saves.js'
import {saveFile,readSaveFile,modeName} from './game-transfer.js'
import './game-saves.css'
import './cable-bench.css'
import {radio} from './radio.js'
import {openLab,labHandoff,labIsOpen} from './lab-ui.js'
import {syncLabAccess} from './lab-home-catalog.js'
import {labUnlocked,labPass} from './lab-unlocks.js'
import {claimMilestones} from './rules.js'
import {supports,initialRig} from './rules.js'
import {celebrate} from './celebrate.js'
import {makePhoto} from './photo.js'
import {makeAtelierUI} from './atelier-ui.js'
import {saveWires,snapshotDevice,attachInfo,setWire,isAC,portLabel,groupedInputs,bothMicros} from './wiring.js'
import {leadRows,nextLead,routeLead,seatLead,resetIncompatibleInputs,portFromKey,prepareBranch,threeWayWarning} from './lead-installation.js'
import {sxtWarning,isSXT} from './bank-spec.js'
import {surfaces,normalizeDevice,fixedAnchor,presetLabels,indoors} from './surfaces.js'
import {refreshObjects,placementIssue} from './parcel.js'
import {footprint,panelLimit,fitQuantity,allowsPanel} from './layout.js'
import {makeDaylight} from './daylight.js'
import {quoteTest} from './lab-upgrade-quote.js'
import {restoreRetrofit,retrofitStep,retrofitBudget,retrofitTowers,persistSwap} from './retrofit.js'
import {currentUpgradeQuote,retrofitAction,retrofitView,paintRetrofit,finishSwapEdit} from './retrofit-ui.js'
import {wirePanelMap} from './retrofit-planner-ui.js'
import {beginScenery,finishScenery} from './live-scenery.js'
import './retrofit-ui.css'
import {makeMonitor} from './monitor.js'
import {wireRoomEditor} from './home-editor.js'
import {enterHome} from './room-plan.js'
import {ensure,problems,addPanel,attachNearest,position,totals,pinned,rotatable,fitModel,regular} from './layout.js'
import {ballast,preparation,pendingRoofHooks} from './construction.js'
import {hookPose,hookSeat,hookSeconds,hookIntro} from './roof-hooks.js'
import {placementDuration} from './retrofit-pv-scene.js'
import {canFinishArray,finishArray,arrayShortcut} from './array-completion.js'
import {batch,partName,isFix,byBack,byBand,kindName,description,tally,restoreBalconyFix} from './assembly.js'
import {fasteningMotion} from './hardware.js'
import './phone.css'
import './compact-play.css'
import './solar-park.css'
import {parkUI} from './solar-park-ui.js'
import {makeWorld} from './world.js'
import {MOUNTS} from './mounts.js'
import {simulate} from './energy.js'
import {weatherSite,weatherSource,wireSites} from './weather-site-ui.js'
import './weather-site-ui.css'
import {mountPhone} from './phone.js'
import {byID as $, PROJECTS as SITES,PANELS,DEVICES,GOODS,SOLARPARK,parkUnlocked,parkPlan,site,mod,device,num,free,defaultPlan,capacity,ready,config,reward,assessment,buy,restorePark,managePark,parkWatts} from './rules.js'
import './orbit-core.css'
import './orbit-house.css'
import './orbit-build.css'
import './orbit-live.css'
import './orbit-upgrade.css'
import {bindSettings} from './game-settings.js'
import {installLanguages,languagePicker,sourceText} from './languages.js'
import {settingsButton,settingsOpen} from './settings-session.js'
import {bindAudioMute,toggleEffectsMute} from './audio-settings.js'
import {sound,stopLift,prepareEffects} from './sound-effects.js'
import {Sun,ArrowRight,ArrowLeft,ChevronLeft,ChevronRight,ChevronUp,ChevronDown,Play,Store,Trophy,House,Volume2,VolumeX,Maximize,Minimize,HelpCircle,Rotate3d,Lock,Check,Coins,Footprints,Focus,Compass,X,ShieldCheck,ArrowUpFromLine,Mountain,Drill,Scan,BatteryCharging,Smartphone,ChartNoAxesColumn,MapPin,Move,SunMedium,Zap,PanelTop,Settings2,Wrench,Construction,CalendarDays,ArrowUpRight,Leaf,PlugZap,Wind,Menu,Pause,Trees,TreeDeciduous,TreePine,Factory,Copy,Trash2,Undo2,Repeat2,Route,Scissors,Map,Camera,Download,Link} from 'lucide'
const icons={Sun,ArrowRight,ArrowLeft,ChevronLeft,ChevronRight,ChevronUp,ChevronDown,Play,Store,Trophy,House,Volume2,VolumeX,Maximize,Minimize,HelpCircle,Rotate3d,Lock,Check,Coins,Footprints,Focus,Compass,X,ShieldCheck,ArrowUpFromLine,Mountain,Drill,Scan,BatteryCharging,Smartphone,ChartNoAxesColumn,MapPin,Move,SunMedium,Zap,PanelTop,Settings2,Wrench,Construction,CalendarDays,ArrowUpRight,Leaf,PlugZap,Wind,Menu,Pause,Trees,TreeDeciduous,TreePine,Factory,Copy,Trash2,Undo2,Repeat2,Route,Scissors,Map,Camera,Download,Link}
const svg=([tag,attrs,children=[]])=>'<'+tag+' '+Object.entries(attrs).map(([k,v])=>k+'="'+v+'"').join(' ')+'>'+children.map(svg).join('')+'</'+tag+'>'
const I=name=>name?svg(icons[name]||Sun).replace('<svg ','<svg aria-hidden="true" '):''
const B=(a,t,ic='',style='',off=false,label='')=>'<button type="button" class="bt '+style+'" data-do="'+a+'" '+(label?'aria-label="'+label+'" title="'+label+'" ':'')+(off?'disabled':'')+'>'+I(ic)+(t?'<span>'+t+'</span>':'')+'</button>'
const ico=(a,ic,l)=>B(a,'',ic,'round',false,l),go=(a,t,i='ArrowRight',off=false)=>B(a,t,i,'main',off)
const MONTHS='Januar Februar März April Mai Juni Juli August September Oktober November Dezember'.split(' ')
const ui=$('ui'),overlay=$('overlay'),notice=$('message'),hs=$('hotspots'),display=$('phone')
installLanguages()
const storageKey='mp.solarwerk.europa.v1'
const autosave=autoSave(storageKey,{profile:free(),ongoing:{},muted:false}),data=autosave.data
let storage=!autosave.error
const archive=gameSlots(storageKey)
let saveTab='free',slotList=[],selectedSlot,pendingFile
let houseStudio
const meterExercise=false
let acTask
let profile=data.profile, g,screen='home',menuPage='',preview=5,phone=null,hold=null,tm=0,staged=null,paused=false
syncLabAccess(profile)
const priorBonus=claimMilestones(profile)
if(priorBonus)storage=autosave.write()
const w=makeWorld($('world'))
const status=()=>gameMode(g),remaining=()=>g.built.filter(x=>!x).length
const save=mode=>{
 const before=storage
 storage=autosave.write(mode)
 if(storage!==before){
  showSaveState()
  tell(storage?'Automatischer Spielstand gespeichert.':'Nicht gespeichert. Im Spielmenü erneut versuchen oder exportieren.',storage)
 }
 return storage
}
const checkpoint=()=>{if(screen==='play'&&!g.demo){
 const tag=status(),old=data.ongoing[tag]
 if(old?.plan?.id==='park'&&g.plan.id!=='park')(data.retired??={})[tag]=old
 data.ongoing[tag]=persistSwap(g);data.lastMode=tag;return save(tag)
}}
const photo=makePhoto({w,B,ico,phase,current:()=>g,tell,months:MONTHS})
const sunView=makeDaylight({w,B,I,months:MONTHS,save:checkpoint})
const indexText=n=>[n,SITES.length].map(x=>String(x).padStart(2,'0')).join(' / ')
const flyer=()=>profile.completed>=SITES.length?'Karriere abgeschlossen':indexText(profile.completed+1)
const money=n=>'<strong class="cash">'+I('Coins')+num(n)+'</strong>'
const badge=(s)=>'<span class="micro">'+s+'</span>', H=(title,desc='')=>'<h2>'+title+'</h2>'+(desc?'<p>'+desc+'</p>':'')
const mount=p=>MOUNTS[byBand(p)?'fence':p.id==='park'?'garden':p.id]
const actionRow=(arr)=>'<div class="row">'+arr.join('')+'</div>'
const list=(items,selected)=>items.map(([id,n])=>'<option value="'+id+'" '+(id==selected?'selected':'')+'>'+n+'</option>').join('')
const workshop=makeAtelierUI({current:()=>g,w,B,I,H,go,ico,list,actionRow,points:(...a)=>points(...a),phase,render,checkpoint,sound,tell,closeMenu,ui})
const monitor=makeMonitor({current:()=>g,w,B,I,ico,H,badge,phase,render,save:checkpoint,tell,sound})
function tell(msg,ok=false){clearTimeout(tm);notice.className=ok?'yes':'no';notice.textContent=msg;tm=setTimeout(()=>{notice.textContent=''},3700)}
bindAudioMute(data,()=>{
 for(const button of document.querySelectorAll('[data-do="sound"]')){
  button.innerHTML=I(data.muted?'VolumeX':'Volume2')
  button.title=data.muted?'Effekte an':'Effekte aus'
  button.setAttribute('aria-label',button.title)
 }
 return save()
})
const city=p=>weatherSite(p.city).name
const projects=['Platz am Zaun','Balkon am Hof','Sonnenfassade','Garten','Flachdach','Ziegeldach']
const idx=id=>SITES.findIndex(s=>s.id===id)
const owned=id=>labPass(id)?labUnlocked(profile,id):profile.owned.includes(id)||!GOODS.some(x=>x.id===id)
const power=()=>g.built.reduce((s,x)=>s+(x?mod(x.model).wp:0),0)
const brand='<div class="brand"><i><b></b><b></b><b></b></i>MINI<span>POWER</span></div>'
function toolbar(){
 let play=screen==='play'
 return '<div class="toolbar">'+(play?ico('pause','Pause','Spielmenü'):'')+settingsButton()+ico('help','HelpCircle','Spielhilfe')+radio('game')+ico('sound',data.muted?'VolumeX':'Volume2',data.muted?'Effekte an':'Effekte aus')+(document.fullscreenEnabled?ico('zoom',document.fullscreenElement?'Minimize':'Maximize','Vollbild'):'')+'</div>'
}
function init(p){
 ensure(p)
 return {plan:{...p,scenery:(p.scenery||[]).map(o=>({...o})),layout:p.layout.map(a=>({...a}))},assemblyVersion:3,railReady:[],edit:0,snap:true,history:[],tracks:[],bends:[],routeBends:[],floorView:false,fitting:null,phase:p.career&&!p.flow?'safety':'layout',built:Array(p.count).fill(null),miss:{safety:0,fix:0,wire:0},cables:Array(p.count).fill(null),fixed:[],step:0,pick:null,pickModel:null,dev:null,loc:null,bolt:null,checked:false,ac:false,activeCable:null,readyAC:false,settings:{},rows:1}
}
function setMode(m){screen=m;document.body.dataset.screen=m;w.recenter()}
function home(dir=0,leave=false){
 if(g?.phase==='day')sunView.stop()
 if(screen==='play'&&!g.demo&&!checkpoint()&&!leave)return sheet('pause')
 stop();closeMenu();killPhone();setMode('home');preview=(preview+dir+SITES.length)%SITES.length
 const s=SITES[preview];g=init(defaultPlan(s.id));g.phase='home'
 w.setPhase(g,'home',true);render()
}
function previewDay(){
 const p=screen==='plan'?{...g.plan,career:false}:defaultPlan(SITES[preview].id)
 if(!p.houseType)setHouse(p,houseAt(p.id))
 if(screen!=='plan'&&p.id!=='fence')p.model='aiko'
 g=init(p);g.demo=true;g.settings.weather='clear'
 g.built=p.layout.map((v,i)=>({model:v.model,shade:i===0&&p.count>1?.12:0}))
 g.dev=p.id==='pitch'?'solix4':p.count>2?'hms4':'hms';g.loc=0;g.cables=p.layout.map((_,i)=>i+1);g.ac=true
 setMode('play');phase('day',true)
}
function landing(){
 const s=SITES[preview],p=g.plan
 return '<header>'+brand+languagePicker()+toolbar()+'</header><section class="landing"><h1 class="gameTitle"><span class="gameSub"><i></i>Mini Power</span>Solaranlage<br><em>Simulator 2027</em></h1><div class="gameMenu">'+
 B('free','<b>Freies Spiel</b><small>Planen und bauen</small>','Compass','start')+B('career','<b>Karriere</b><small>'+flyer()+'</small>','ArrowRight','start alt')+
 B('labor','Freier Test','ChartNoAxesColumn','start alt')+saveMenu('Copy')+B('demo','Sonnenlauf ansehen','SunMedium','previewSun')+
 '<div class="shopbar">'+B('shop','Shop','Store','bare')+B('medals','Erfolge','Trophy','bare')+money(profile.wallet)+'</div></div><small class="mp-motto">Mini Power · <span>Solarstrom für dein Zuhause</span></small>'+supplierLinks+'</section>'+
 '<div class="panorama">'+ico('prev','ChevronLeft','Voriger Schauplatz')+'<div><span>'+I('MapPin')+city(p)+' &nbsp;·&nbsp; '+indexText(preview+1)+'</span><strong>'+projects[preview]+'</strong></div>'+ico('next','ChevronRight','Nächster Schauplatz')+'</div>'+
 '<div class="footer">'+I('Rotate3d')+' Ziehen zum Umsehen</div>'
}
function back(text){return '<header><div class="back">'+ico('home','ArrowLeft','Hauptmenü')+badge(text)+'</div>'+toolbar()+'</header>'}
function career(){
 let index=Math.min(profile.completed,SITES.length-1)
 g=init(defaultPlan(SITES[index].id,true));g.phase='menu';setMode('career');w.setPhase(g,'plan',true);render()
}
const ongoing=tag=>{let a=data.ongoing[tag];return playable(a,tag)?B('resume:'+tag,'<b>Fortsetzen'+(autosave.temporary(tag)?' · nur in diesem Tab':'')+'</b><small>'+progressLabel(a)+'</small>','Play','resume'):''}
const parkTitle=()=>playable(data.ongoing.park,'park')?'Solarpark fortsetzen':'Solarpark starten'
function solarpark(){
 const plan=parkPlan(profile)
 if(!plan)return sheet('shop')
 if(screen==='play')checkpoint()
 const game=data.ongoing.park
 if(game)return resumeGame('park',game)
 staged=plan
 startGame()
}
function jobs(){
 return back('Karriere')+'<section class="dock chooser"><div class="trow"><h2>Deine Aufträge</h2>'+money(profile.wallet)+'</div>'+ongoing('career')+'<div class="jobs">'+SITES.map((s,i)=>{
 let r=profile.records[s.id],lock=i>profile.completed
 return B('job:'+s.id,'<span class="ord">'+String(i+1).padStart(2,'0')+'</span><span class="jname"><strong>'+s.name+'</strong><small>'+s.title+'</small></span>'+(r?'<strong class="aqua">'+r.score+'<small> P.</small></strong>':I(lock?'Lock':'ChevronRight')),'',r?'won':lock?'':'available',lock)
 }).join('')+'</div>'+B('solarpark',parkUnlocked(profile)?parkTitle():'Solarpark · '+SOLARPARK.price+' Münzen',parkUnlocked(profile)?'Sun':'Lock','tertiary')+actionRow([B('shop','Shop','Store'),B('medals','Erfolge','Trophy')])+'</section>'
}
let shapeWarning
function showShapeWarning(issue){
 if(issue)tell(issue)
 else if(shapeWarning&&sourceText(notice)===shapeWarning){clearTimeout(tm);notice.textContent=''}
 shapeWarning=issue
}
function fitHouse(p){
 if(!p.houseDesign)return ''
 ensureHouseDesign(p)
 const issue=houseDesignIssue(p)
 if(issue)tell(issue)
 return issue
}
// The same isolated plan editor is available after device placement.
// Only the AC endpoint can change here; a cancelled gesture never touches the order.
function planConnection(){
 const p=g.plan
 if(houseStudio||screen!=='play'||g.phase!=='wire'||!g.planning||g.receipt||p.id==='park'||!g.dev||g.loc==null)return
 clearMovement()
 houseStudio=openHouseStudio({ui,w,I,plan:p,proposal:snapshotDevice(g),outletOnly:true,close(draft){
  houseStudio=null
  if(draft){
   p.houseDesign=draft.houseDesign
   g.wireUndo=null
   g.studyPrevious=null
   g.recreate=true
  }
  phase('wire',true)
  ui.querySelector('[data-do="planConnection"]')?.focus({preventScroll:true})
 }})
}
function designHome(p){
 if(screen!=='plan'||g.specs||p.career||houseStudio)return
 const scroll=ui.querySelector('.studioFields')?.scrollTop||0
 g.houseEditorOpen=ui.querySelector('.houseEditor')?.open
 clearMovement()
 houseStudio=openHouseStudio({ui,w,I,plan:p,close(draft){
  houseStudio=null
  if(draft){
   p.houseDesign=draft.houseDesign
   p.facade=draft.facade
  }
  g.recreate=true
  w.setPhase(g,'plan',true);render()
  const fields=ui.querySelector('.studioFields')
  if(fields)fields.scrollTop=scroll
  ui.querySelector('[data-do="houseStudio"]')?.focus({preventScroll:true})
 }})
}
function planner(id,job=false,other=null){
 if(idx(id)<0)return
 const p=defaultPlan(id,job)
 p.flow=1;p.street=other?.street??true;p.budget=clamp(other?.budget??50000,0,50000)
 const key=canMount(other?.houseType,id)?other.houseType:houseAt(id)
 setHouse(p,key)
 if(other){
  for(const k of ['city','azimuth','rate','demand','facade'])if(other[k]!=null)p[k]=other[k]
  copyShape(p,other)
  p.scenery=(other.scenery||[]).filter(o=>o.face!=='rail'&&o.face!=='fence'||other.id===id).map(o=>({...o}))
  refreshObjects(p)
 }
 p.count=Math.max(1,Math.min(p.count,capacity(p)))
 if(p.scenery?.length)p.layout=regular(p)
 fitHouse(p)
 setMode('plan');g=init(p);g.phase='plan'
 w.setPhase(g,'plan',true);render()
}
function chooseBuilding(id){
 const p=g.plan,h=HOUSE_TYPES.find(h=>h.id===id)
 if(!h||p.houseType===id||p.career&&!canMount(id,p.id))return
 if(p.houseDesign?.custom&&!confirm('Für den neuen Haustyp wird ein passender Grundriss mit Einrichtung erstellt. Den bisherigen Entwurf ersetzen?'))return
 if(!canMount(id,p.id)){
  const carry=g.adjusting
  planner(h.site,false,p);g.adjusting=carry
 }
 const model=g.plan.model
 setHouse(g.plan,id)
 if(p.houseDesign)g.plan.houseDesign=p.houseDesign
 fitHouse(g.plan)
 if(model!==g.plan.model||g.plan.count!==g.plan.layout?.length){
  fitQuantity(g.plan)
  g.plan.layout=regular(g.plan)
 }
 refreshObjects(g.plan)
 if(!g.adjusting)g.plan.layout=regular(g.plan)
 w.setPhase(g,'plan',true);render()
}
const select=(key,title,opts,locked=false)=>'<label>'+title+'<select data-param="'+key+'" '+(locked?'disabled':'')+'>'+list(opts,g.plan[key])+'</select></label>'
const input=(key,title,low,hi,step)=>'<label>'+title+'<input type="number" step="'+step+'" min="'+low+'" max="'+hi+'" data-param="'+key+'" value="'+g.plan[key]+'"></label>'
const studioUI=studio({B,go,ico,badge,H,select,input,actionRow,ongoing,toolbar,mount,owned})
wireSites(ui,()=>g.plan)
function setup(){
 const editor=ui.querySelector('.houseEditor')
 if(editor)g.houseEditorOpen=editor.open
 return studioUI.plan(g)
}
bindCompass(ui,(az,gesture)=>{
 if(screen!=='plan')return
 changeShape(g.plan,'azimuth',az,false,gesture)
 const undo=ui.querySelector('[data-do="undoShape"]')
 if(undo)undo.disabled=!canUndoShape(g.plan)
 w.invalidate()
})

function adjust(el){
 let key=el.dataset.param,p=g.plan
 if(key==='id'){if(p.career||!canMount(p.houseType,el.value))return
  const changing=g.adjusting;planner(el.value,p.career,p);g.adjusting=changing;return}
 if(key==='budget')return
 const editor=el.closest('.houseEditor')
 let val=['model','city','facade','houseRoof'].includes(key)?el.value:Number(el.value)
 if(!Number.isFinite(val)&&typeof val!=='string')return
 if(el.tagName==='INPUT'){
  if(!el.value||!el.checkValidity()){
   tell('Bitte einen Wert zwischen '+el.min.replace('.',',')+' und '+el.max.replace('.',',')+' eingeben.')
   if(editor){el.value=el.defaultValue;syncShape(editor,p)}else el.value=p[key]
   return
  }
 }
 if(editor){
  const issue=changeShape(p,key,val,g.adjusting)
  showShapeWarning(issue)
  if(!issue)w.setPhase(g,'plan',true)
  syncShape(editor,p);return
 }
 // A dimension change must not turn a mixed, hand-placed array back into
 // a row of identical panels. Reflow only layouts that were still automatic.
 const size=['width','depth','tilt'].includes(key)
 const manual=size&&g.adjusting&&JSON.stringify(p.layout)!==JSON.stringify(regular(p))
 if(key==='model'&&!allowsPanel(p,val))return
 if(size||key==='azimuth'){
  const issue=changeShape(p,key,key==='tilt'&&byBand(p)?90:val,manual)
  showShapeWarning(issue)
  if(issue){el.value=p[key];return}
 }else p[key]=val
 if(byBand(p))p.tilt=90
 if(key==='model'&&p.count>panelLimit(p))p.count=panelLimit(p)
 if(key==='count'||key==='model')fitQuantity(p)
 if(key==='model'||key==='count'){
  fitHouse(p)
  refreshObjects(p)
  p.layout=regular(p)
 }
 g.built=Array(p.count).fill(null)
 w.setPhase(g,'plan',true);render()
}
const tools={fence:'Bänder',balcony:'Balkonhaken',wall:'Wanddreiecke',flat:'Ballastträger',pitch:'Dachhaken',garden:'Ballastträger',park:'Ballastträger'}
const toolFor=p=>byBand(p)?tools.fence:tools[p.id]
const systemName=(p,id)=>{
 const rig=initialRig(p,id,g.receipt)
 return (rig?rig.count+' × ':'')+device(id).name
}
const infoBox=(ic,name,t)=>'<div class="hint">'+I(ic)+'<span><b>'+name+'</b><small>'+t+'</small></span></div>'
const points=(n,label,hide=[],active=null)=>'<div class="row points">'+Array.from({length:n},(_,i)=>B('spot:'+(i+1),label+' '+(i+1),'',active===i?'sel':'',!!hide[i])).join('')+'</div>'
function action(toolName,verb,ic,manual=false){
 return '<div class="gauge '+(manual?'manual':'')+'"><i id="progress"></i>'+(manual?'<b></b>':'')+'</div>'+
 B('hold',toolName,ic,'main hold')+'<small class="control">'+verb+'</small>'
}
function deviceLocations(){
 const floors=Object.values(w.atelier.faces).filter(f=>indoors(f.id))
 const inside=floors.length?'<div class="indoorChoice">'+badge('Im Haus aufstellen')+
  actionRow(floors.map(f=>B('inside:'+f.id,f.label.replace(/^Innen · /,''),'House','indoorFloor',false,f.label)))+'</div>':''
 return inside+go('custom','In 3D platzieren','Move')+badge('Schnellauswahl')
}
function instructions(){
 const p=g.plan,m=mount(p),f=byBand(p),hooks=p.id==='balcony'&&!f,n=p.count,r=g.built.filter(Boolean).length
 switch(g.phase){
 case 'safety':return H('Baustelle sichern','Was muss vor der Montage geklärt sein?')+B('safe','Team, Tragfähigkeit und Schutz geprüft','ShieldCheck','choice')+B('unsafe','Sofort mit dem Aufbau beginnen','Play','choice')+'<small class="control">Simulation · keine Montageanleitung. Arbeiten in Höhe und Elektrik nur durch Fachkräfte.</small>'
 case 'access':return H('Leiter aufnehmen','Die Leiter liegt direkt neben dem Werkzeugkoffer. Die grüne Kontur zeigt ihren Stellplatz.')+action('Leiter nehmen','E oder die markierte Leiter antippen','ArrowUpFromLine')
 case 'ladder':
  if(g.ladder===1)return H('Leiter zum Gerüst tragen','Folge dem grünen Pfeil. Eingang und Materialweg müssen frei bleiben.')+
   '<div class="gauge"><i id="progress"></i></div>'+go('spot:2','2 · Zum grünen Stellplatz','Footprints')+
   actionRow([B('spot:1','1 · Lager'),B('spot:3','3 · Eingang')])+'<small class="control">W oder E · Zum Stellplatz gehen</small>'
  if(g.ladder===2)return H('Leiter aufstellen','Setze die Leiter in die grüne Kontur. Das Team sichert den Aufstieg.')+action('Leiter aufstellen','E oder antippen','ArrowUpFromLine')
  return H('Leiter gesichert','Das Team hat den Zugang freigegeben. Du steigst mit freien Händen auf.')+go('ascend','E · An die Leiter treten','Footprints')
 case 'layout':return editorCard()
 case 'scenery':return workshop.plotCard(g)
 case 'climb':return H('Hinaufsteigen','Der Lift bringt die Module später einzeln nach oben.')+'<div class="bars">'+Array.from({length:8},(_,i)=>'<i class="'+(g.step>i?'done':'')+'"></i>').join('')+'</div>'+go('up','Weitersteigen · '+g.step+'/8','ChevronUp')+B('down','Einen Schritt zurück','ChevronDown','',!g.step)+'<small class="control">W / S oder Schaltflächen</small>'
 case 'slot':return H('Platz wählen','Markiere die nächste Position in der Ansicht.')+points(n,'',g.built)+infoBox('PanelTop',r+' von '+n+' montiert',num(power())+' Wp')
 case 'model':return H('Modul auswählen','Platz '+(g.pick+1)+' · '+m.name)+PANELS.filter(a=>allowsPanel(p,a.id,true)).map(a=>{
 let fit=fits(a)
 return B('panel:'+a.id,'<b>'+a.name+' · '+a.wp+' Wp</b><small>'+a.model+' · '+String(a.l).replace('.',',')+' m</small>'+(!fit?'<small>Passt nicht ins geplante Raster</small>':''),!owned(a.id)?'Lock':'PanelTop','choice',!fit||!owned(a.id))}).join('')+B('slot','Platz wechseln','ArrowLeft','bare')
 case 'rack':if(p.id==='pitch'&&g.railReady[g.pick])return H('Gemeinsame Schienen','Das Profil liegt schon. Lege '+mod(g.pickModel).name+' auf die freie Stelle.')+go('mount:Dachhaken','Vorhandene Schienen nutzen','Wrench')+B('slot','Platz wechseln','ArrowLeft','bare')
 return H('Halterung zuordnen',mod(g.pickModel).name+' · Welche Aufnahme passt hier?')+
 [...new Set([toolFor(p),'Ballastträger',f?'Balkonhaken':'Bänder','Dachhaken'])].sort().map((t)=>B('mount:'+t,t,'Wrench','choice')).join('')
 case 'install':{
  const a=preparation(g),q=a.q
  return H(a.title,a.desc)+'<div class="trow taskmeta" data-stage="'+q.kind+'"><span>'+q.label+'</span><b>'+(a.index+1)+' / '+a.count+'</b></div>'+
  action(a.verb,'Markierung antippen oder E halten',q.kind==='joints'?'Drill':q.kind==='leads'?'PlugZap':'ArrowUpFromLine')+
  actionRow([B('detail',g.prep.focus?'Übersicht':'Detail','Focus'),a.count>1?B('assist','Alle erledigen · '+(a.count-a.index),'Construction','tertiary'):''])
 }
 case 'lift':return H(hooks?'Modul mit Haken anheben':raised(p)?'Materiallift':'Modul anheben',hooks?'Beide J-Haken sind am Modul befestigt. Das Team hebt es zum Geländer.':m.name+' · '+mod(g.pickModel).name+' '+mod(g.pickModel).wp+' Wp')+action('Anheben','Gedrückt halten oder kurz antippen · E','ArrowUpFromLine')
 case 'align':return H(hooks?'Haken ausrichten':'Modul ausrichten',w.alignView?'Ziehe zum Drehen der Ansicht. Mit den Pfeilen bewegst du das Modul.':hooks?'Richte beide Haken über dem Handlauf aus. Ziehe das Modul oder nutze die Pfeile.':'Ziehe das Modul in die türkisen Ecken oder nutze die Pfeile.')+'<div class="alignrow"><b id="offset"></b>'+actionRow(['ChevronLeft','ChevronUp','ChevronDown','ChevronRight'].map((ic,i)=>ico('nudge:'+i,ic,['Links','Hoch','Runter','Rechts'][i])))+'</div>'+(owned('laser')?B('snap','Laser ausrichten','Scan'):'')+go('align',hooks?'Am Geländer einhängen':'Einsetzen','Check')
 case 'fix':case 'wallAnchor':case 'brace':case 'balconyBase':return fixCard()
 case 'device':return studioUI.devices(g)
 case 'unitFix':return H('Technik am Planpunkt befestigen',systemName(p,g.dev))+go('fitDevice','Montage bestätigen','Wrench')
 case 'place':return H('Gerät platzieren',p.career?'Wähle einen gut belüfteten, geschützten Standort.':systemName(p,g.dev))+
  (p.career&&!g.planning?'':deviceLocations())+
 presetLabels(p).map((x,i)=>{
  const warning=w.atelier.quickIssue(i)
  return B('spot:'+(i+1),(i+1)+' · '+x+(warning?'<small>'+warning+'</small>':''),'MapPin','choice',!!warning)
 }).join('')+B('devices','Andere Technik','ArrowLeft','bare')+
  (g.moveFrom?B('restoreDevice','Zur bisherigen Anlage','Undo2','tertiary'):'')
 case 'deviceXY':return workshop.deviceCard(g)
 case 'wire':case 'route':case 'wirePlan':{
  if(!g.assemblyDevice)return workshop.wiringCard(g)
  if(g.readyAC)return H('Netzseite übergeben','Alle Module sind verbunden. Übergib die Anlage zur Prüfung an die simulierte Fachkraft.')+go('spot:AC','Übergabe bestätigen','PlugZap')
  const lead=nextLead(g),d=device(g.dev)
  if(!lead)return H('Verkabelung prüfen','Die Eingänge stimmen nicht mit dem Montageplan überein.')
  const pv=portLabel(g,lead.port),source=lead.label.split(' · ')[0]
  const rows=leadRows(g),bank=initialRig(p,g.dev,g.receipt)
  const pair=lead.branch&&branchName(lead.branch)
  const warning=lead.branch===3?threeWayWarning:lead.branch===2&&isSXT(g.dev)?sxtWarning:''
  if(g.receipt?.lengths?.junctions?.length)return workshop.branchCard(g,lead,pair,warning)
  return H(!lead.prepared?'Abzweig einsetzen':lead.loose?'Stecker einrasten':'Leitung verlegen',d.acOnly?'HMS-1600-4WB · Speicher auf der AC-Seite':bank?bank.count+' × '+d.short:d.name)+
   (bank||d.micros?'<div class="trow amount"><span>'+source+' / '+rows.length+'</span><b>'+pv+'</b></div>':
    rows.map(({label,last})=>'<div class="trow amount"><span>'+label+'</span><b>'+(g.cables[last]?'✓ ':last===lead.last?'→ ':'')+portLabel(g,p.design.cables[last])+'</b></div>').join(''))+
   (pair&&lead.prepared?'<small>✓ '+pair+' · '+pv+'</small>':'')+
   (warning?'<p class="branchWarning">'+warning+'</p>':'')+
   (!lead.prepared?go('branchLead:'+lead.branch,pair+' einsetzen','PlugZap'):
    lead.loose?go('spot:'+lead.port,'In '+pv+' einstecken','PlugZap'):go('attachLead',source+' zu '+pv+' führen','Route'))
 }
 case 'fault':return faultCard()
 default:return ''
 }}
const raised=p=>['flat','pitch','wall'].includes(p.id)
function fits(a){return fitModel(g,g.pick,a.id)}
function fixCard(){
 const arr=batch(g),q=g.bolt==null?null:arr[g.bolt],s=g.plan.id
 if(!arr.length)return H('Modul in Position','Das Team hält das Modul. Die Mittelklemmen werden eingesetzt, sobald das Nachbarmodul auf beiden Schienen liegt.')+go('defer','Nächstes Modul','ChevronRight')
 const [label,detail]=description(g)
 const count=g.fixed.length+' / '+arr.length
 const skip=arr.length>1?B('assist','Alle befestigen · '+(arr.length-g.fixed.length),'Construction','tertiary'):''
 if(!q){
  const kinds=[...new Set(arr.map(a=>a.kind))]
  return H(label,detail)+'<div class="trow taskmeta"><span>'+kinds.map(t=>arr.filter(a=>a.kind===t).length+' × '+(arr[0].hook?'J-Haken':kindName[t])).join(' · ')+'</span><b>'+count+'</b></div>'+
  '<div class="row points many">'+arr.map((v,i)=>B('spot:'+(i+1),g.fixed.includes(i)?'✓':String(i+1),'','',g.fixed.includes(i),partName(v)+' '+(i+1))).join('')+'</div>'+
  skip+'<small class="control">'+(s==='pitch'?'Wähle die Klemmstelle auf der Schiene.':byBand(g.plan)?'Spielmodell mit 12 Randöffnungen.':'Wähle die markierte Verbindung.')+'</small>'
 }
 const isClamp=['mid','end'].includes(q.kind),band=q.kind==='strap'
 const choose=isClamp&&g.fitting!==q.kind
 const msg={mid:'Zwei Rahmen liegen auf der Schiene. Die Laschen greifen auf beide Ränder, die Schraube sitzt im Spalt.',end:'Hier endet die Reihe. Die Lasche liegt auf dem Rahmen, die Schraube außen in der Schiene.',bolt:'Rückseite · Richte die Aufnahme am vorhandenen Montageloch im Rahmen aus.',anchor:'Durch den Schlitz in die Fassade bohren. Dann den Spreizanker einsetzen und festziehen.',brace:'Sichere das Gelenk zwischen Wandschenkel und Teleskoparm.',strap:'Die Schlaufe greift durch die Randöffnung.'}
 const detailText=q.hook?'Befestige den J-Haken oben an der Rückseite des Modulrahmens.':
  g.phase==='balconyBase'?(isClamp?'Die Endklemme hält den unteren Modulrand an der Kurzschiene.':'Sichere die untere Verbindung am Teleskoparm.'):msg[q.kind]
 return H(choose?'Welche Klemme?':partName(q),detailText)+(choose?
 actionRow([B('choose:end','Endklemme'),B('choose:mid','Mittelklemme')]):
 action(band?'Band spannen':q.kind==='anchor'?'Bohren und verankern':q.kind==='brace'?'Gelenk sichern':isClamp?'Klemme befestigen':'Schraube anziehen',count+' · '+((owned('drive')&&!band)?'Autostopp aktiv · E':'E kurz tippen oder bei Grün loslassen'),band?'Move':'Drill',true))+
  skip+B('unbolt','Zur Übersicht','ArrowLeft','bare')
}
function coordinateInputs(p){
 const field=(k,label)=>'<label>'+label+'<input aria-label="'+label+'" type="number" step="'+(k==='yaw'?1:.1)+'" data-pos="'+k+'"></label>'
 return '<div id="coords" class="coords form">'+field('u','X · cm')+(pinned(p)?'':field('v','Y · cm'))+(rotatable(p)?field('yaw','Winkel · °'):'')+'</div>'
}
function exactPosition(el){
 const v=el.valueAsNumber,k=el.dataset.pos,p=g.plan,a=p.layout[g.edit]
 if(Number.isFinite(v)){
  remember()
  if(k==='yaw'&&rotatable(p))a.yaw=((Math.round(v)%360+540)%360)-180
  position(p,g.edit,k==='u'?v/100:a.u,k==='v'?v/100:a.v,false)
  w.updateLayout();checkpoint()
 }
 refreshEditor()
}
function editorCard(){
 const p=g.plan,m=ensure(p)[g.edit],bad=problems(p).bad.size
 return (p.id==='park'?H('Musterfeld planen','Dein Muster liefert die Ertragsdaten für die 600er-Felder im Park.'):H('Frei anordnen'))+
 actionRow([B('scenery','Umgebung'+(p.scenery?.length?' · '+p.scenery.length:''),'Trees','tertiary'),studioUI.street(p)])+
 '<div class="row points">'+p.layout.map((a,i)=>B('edit:'+i,String(i+1),'',g.edit===i?'sel':'')).join('')+B('plus','+','','',p.count>=panelLimit(p),'Modul hinzufügen')+B('minus','−','','',p.count===1,'Modul entfernen')+'</div>'+
 '<div class="form full"><label>Modul '+(g.edit+1)+'<select data-ui="piece">'+list(PANELS.filter(a=>allowsPanel(p,a.id,true)).map(a=>[a.id,a.name+' · '+a.wp+' Wp']),m.model)+'</select></label></div>'+
 coordinateInputs(p)+
 '<div class="row edit-arrows">'+['ChevronLeft','ChevronUp','ChevronDown','ChevronRight'].map((ic,i)=>B('shift:'+i,'',ic,'',pinned(p)&&(i===1||i===2),['Links','Hoch','Runter','Rechts'][i])).join('')+'</div>'+
 (rotatable(p)?actionRow([B('rotate:-15','−15°'),B('rotate:15','+15°'),B('rotate:90','+90°')]):'')+
 actionRow([B('snapmode',g.snap?'Rasten an':'Rasten aus','Focus',g.snap?'sel':''),B('join','Anlegen','Link','',p.count<2,'An das nächste passende Modul anschließen'),B('undo','Zurück','ArrowLeft','',!g.history?.length)])+
 '<div class="editorMessage" id="layoutMsg"></div>'+go('confirmPlan','Technik und Leitungen','ArrowRight',bad)+
 '<small class="control">Ziehen zum Einrasten · Umschalt frei · Pfeile 5 cm. Anlegen schließt Lücken bis zur Halterung.</small>'
}
function refreshEditor(){
 if(!$('coords'))return
 let p=g.plan,a=p.layout[g.edit],msg=problems(p).msg,ts=totals(p)
 for(const field of $('coords').querySelectorAll('input')){
  const k=field.dataset.pos
  field.value=k==='yaw'?a.yaw:Math.round(a[k]*1000)/10
 }
 $('layoutMsg').textContent=msg||(p.id==='pitch'?ts.end+' Endklemmen  ·  '+ts.mid+' Mittelklemmen':mount(p).name+' · '+num(p.layout.reduce((n,k)=>n+mod(k.model).wp,0))+' Wp')
 $('layoutMsg').className='editorMessage '+(msg?'warn':'aqua')
 let btn=ui.querySelector('[data-do="confirmPlan"]')
 if(btn)btn.disabled=!!msg
 const trial=ui.querySelector('[data-do="trial"]');if(trial)trial.disabled=!!msg
 const sel=ui.querySelector('[data-ui="piece"]')
 sel.value=a.model;sel.parentElement.firstChild.textContent='Modul '+(g.edit+1)
 ui.querySelectorAll('[data-do^="edit:"]').forEach((el,i)=>el.classList.toggle('sel',i===g.edit))
 const undo=ui.querySelector('[data-do="undo"]');if(undo)undo.disabled=!g.history?.length
}
function remember(){
 const h=g.history??=[]
 h.push({layout:g.plan.layout.map(x=>({...x})),edit:g.edit});if(h.length>35)h.shift()
}
function editorUpdate(){
 const p=g.plan
 g.built=Array(p.count).fill(null);g.cables=Array(p.count).fill(null);g.railReady=[]
 g.plan.model=g.plan.layout[0].model
 phase('layout',true)
}
function changeLayout(k,v){
 let p=g.plan,a=p.layout[g.edit],i=Number(v)
 if(k==='edit'){g.edit=i;w.updateLayout();refreshEditor();checkpoint();return}
 if(k==='undo'){let state=g.history.pop();if(!state)return;p.layout=state.layout;g.edit=state.edit;p.count=p.layout.length;editorUpdate();return}
 if(k==='snapmode'){g.snap=!g.snap;render();checkpoint();return}
 remember()
 if(k==='join'){
  if(!attachNearest(p,g.edit,true)){g.history.pop();sound('reject');return tell('Kein freier Anschluss. Prüfe Kanten und Hindernisse.')}
  sound('seat')
  w.updateLayout();refreshEditor();checkpoint();return
 }
 if(k==='rotate'&&rotatable(p))a.yaw=((a.yaw+i+540)%360)-180
 if(k==='piece'){a.model=v;editorUpdate();return}
 if(k==='plus'){
  if(!addPanel(p,a.model,g.edit)){g.history.pop();sound('reject');return tell('Dafür fehlt Platz. Verschiebe zuerst ein Modul.')}
  sound('seat')
  g.edit=p.count-1;editorUpdate();return
 }
 if(k==='minus'&&p.count>1){p.layout.splice(g.edit,1);p.count--;g.edit=Math.min(g.edit,p.count-1);editorUpdate();return}
 if(k==='shift')position(p,g.edit,a.u+[-.05,0,0,.05][i],a.v+[0,.05,-.05,0][i],false)
 if(k==='rotate')position(p,g.edit,a.u,a.v,false)
 w.updateLayout();refreshEditor();checkpoint()
}
function lockCable(){
 setWire(g,g.activeCable,g.pendingPort,g.routeX,g.routeBends||[])
 sound('plug');phase('wire')
}
// The non-scored study lets a visitor try a location and its route before
// doing the installation. Retain the electrical proposal when returning.
function storeDesign(){
 if(!g.trial||!g.dev&&!g.moveFrom)return
 g.plan.design=g.moveFrom||snapshotDevice(g)
}
function useDesign(reveal=false){
 if(g.receipt)return takeFromPlan(reveal)
 const b=g.plan.design,d=b&&device(b.dev)
 if(!supports(g.plan,d))return false
 g.dev=b.dev;g.loc=b.loc;g.custom=b.custom&&{...b.custom}
 resetMeter(g.plan,g.dev)
 if(g.loc!=null){
  const faces=surfaces(g.plan)
  if(g.loc===3)g.custom=normalizeDevice(g.plan,faces,g.custom,d)
  const spot=g.loc===3?g.custom:fixedAnchor(g.plan,faces,g.loc,d)
  if(placementIssue(g.plan,spot,d,footprint,faces))g.loc=null
 }
 if(b.cables.length===g.plan.count)attachInfo(g,saveWires(b))
 resetIncompatibleInputs(g)
 phase(g.loc==null?'place':'wire',true,reveal)
 return true
}
function startTrial(){
 if(g.receipt||g.phase!=='layout'||!ready(g.plan))return
 g.planning=true;g.trial=true;g.built=g.plan.layout.map(m=>({model:m.model,shade:0}))
 if(!useDesign())phase('device',true)
}
function endTrial(){
 if(!g.trial)return
 storeDesign()
 const p=g.plan;g=init(p)
 phase('layout',true)
}
function placePanel(){
 const p=g.plan,i=g.pick,layout=ensure(p)
 const shade=0
 g.built[i]={model:g.pickModel,shade}
 layout[i].model=g.pickModel
 g.pick=null;g.pickModel=null;g.legacyBack=false;g.fixed=[];g.bolt=null;g.tool=null;g.fitting=null
 delete g.hookStage
 sound('mount');if(remaining()||!useDesign())phase(remaining()?'slot':'device')
}
function beginAssembly(ph){
 if(ph==='fix'&&g.plan.id==='balcony'&&byBack(g.plan))g.hookStage=true
 g.fixed=[];g.bolt=null;g.fitting=null;phase(ph,true)
}
function lockPoint(){
 g.fixed.push(g.bolt);g.bolt=null;g.fitting=null
 if(g.fixed.length<batch(g).length){phase(g.phase,true);return}
 const p=g.plan
 g.fixed=[]
 if(g.phase==='wallAnchor')beginAssembly('brace')
 else if(g.phase==='fix'&&(byBack(p)||g.legacyBack))phase('lift')
 else placePanel()
}
function permitTool(){
 if(!isFix(g.phase)||g.bolt==null)return false
 const q=batch(g)[g.bolt]
 return !!q&&(!['mid','end'].includes(q.kind)||g.fitting===q.kind)
}

const faults={
 shadow:['Verschattung','Das erste Modul liefert zu wenig. Was hilft?','Schattenverlauf prüfen und Standort neu planen','Noch einen Speicher kaufen','Der virtuelle Montagedienst hat die Verschattung beseitigt.'],
 offline:['Keine Daten','Die Anzeige ist grau. Ein Datenfehler ist möglich.','WLAN und App-Verbindung prüfen','Alle Module austauschen','Datenverbindung wiederhergestellt.'],
 heat:['Übertemperatur','Das Gerät regelt bei starker Sonne ab.','Standort und Belüftung fachlich prüfen lassen','Drosselung ignorieren','Der Service hat die Kühlung geprüft.'],
 trip:['Schutzabschaltung','Die Anlage meldet einen Sicherheitsfehler.','Abstand halten und Fachbetrieb beauftragen','Warnung ausblenden','Die Fachkraft hat die Anlage im Spiel geprüft und freigegeben.']
}
function faultCard(){
 const [name,question,good,bad]=faults[g.fault]
 let options=[B('resolve',good,'Wrench','choice'),B('wrong',bad,'Wrench','choice')]
 if(['trip','offline'].includes(g.fault))options.reverse()
 return H(name,g.inspected?question:'Finde den markierten Bereich in der 3D-Ansicht.')+(g.inspected?options.join(''):go('spot:!','Befund ansehen','Scan'))+B('noRepair','Zurück zur App','ArrowLeft','bare')
}
function stats(arr){return '<div class="stats">'+arr.map(([k,n,unit])=>'<div><small>'+k+'</small><b>'+n+' <small>'+unit+'</small></b></div>').join('')+'</div>'}
function finalPanel(){
 let r=g.result,p=g.plan,i=idx(p.id)
 const equipment=retrofitTowers(g).map(t=>device(t.dev).short).join(' + ')+(g.checked&&installedMeter(g)?' · '+installedMeter(g):'')
 const onward=g.trial?go('endTrial','Zurück zur Montage','ArrowLeft'):!r.ok?go('retry','Neuer Versuch','Rotate3d'):p.id==='park'?go('park','Solarpark ausbauen','Sun'):!p.career?go('monitor:start','Zurück zur Anlage','ArrowLeft'):SITES[i+1]?go('job:'+SITES[i+1].id,'Weiter · '+SITES[i+1].name):go('career','Karriere abgeschlossen','Trophy')
 return '<section class="dock results">'+(g.trial?'':'<div class="score" style="--pct:'+r.score+'%"><div>'+r.score+'<small>/100</small></div></div>')+
 badge(g.trial?'Techniktest · ohne Wertung':p.id==='park'?'Solarpark · Musterfeld':p.career?'Auftrag 0'+(i+1):'Freies Spiel')+H(g.trial?'Dein Entwurf':r.ok?(p.career?'Auftrag erfüllt':'Anlage läuft'):'Noch einmal',num(r.power)+' Wp · '+equipment)+
 (g.receipt?'<div class="trow amount"><span>Restbudget</span><b>'+euros(retrofitBudget(g)/100)+'</b></div>':'')+
 (g.trial?'':'<div class="grades">'+r.grades.map(([k,a,b])=>'<div>'+k+'<b>'+a+' / '+b+'</b></div>').join('')+'</div>')+
 (p.career||!Number.isFinite(w.loom?.lengths().total)?'':'<div class="trow taskmeta"><span>DC + AC · Weglänge</span><b>'+num(w.loom.lengths().total,2)+' m</b></div>')+
 stats([['Erzeugung',num(r.annual),'kWh'],['Strom gespart',num(r.euro,2),'€'],['CO₂-Vergleich',num(r.co2,1),'kg'],['Eigenverbrauch',num(r.self*100),'%']])+
 (r.shadeLoss!=null?'<div class="trow taskmeta"><span>Verschattung vor AC-Limit</span><b>−'+num(100*r.shadeLoss,1)+' %</b></div>':'')+
 '<small class="control">Modelljahr · Stromwert ohne Anschaffungskosten</small>'+
 (!g.trial&&(p.career||r.credit>0)?'<div class="trow gain">'+(r.milestone?'Mit '+num(r.milestone)+' Bonusmünzen':r.ok?(r.first?'Erfolg · '+site(p.id).name:'Rekordbonus'):'Ziel · 70 Punkte')+money(r.credit)+'</div>':'')+
 (g.operation?'<div class="trow amount"><span>Seit Beginn gespart</span><b>'+num(g.operation.used,2)+' kWh</b></div>':'')+
 (r.ok&&!g.trial?actionRow([p.id==='park'?'':B('labor','Testen','ChartNoAxesColumn','tertiary'),B('saves','Spielstände','Copy','tertiary')]):'')+
 (p.career&&p.id!=='park'&&r.ok&&!g.trial?B('monitor:start',g.operation?'Dauerbetrieb · Tag '+(g.operation.days+1):'Dauerbetrieb starten','Play','tertiary'):'')+
 (p.career?B('day','Tagesverlauf & Vergleich','SunMedium','previewSun'):actionRow([B('day','Tagesverlauf & Vergleich','SunMedium','previewSun'),ico('photo','Camera','Fotoansicht')]))+
 actionRow([B('app','Solar-App','Smartphone'),B('report','12 Monate','ChartNoAxesColumn')])+installedActions(g)+onward+actionRow([p.career?B('shop','Shop','Store','bare'):B('modify','Umbauen','Wrench','bare'),B('home','Hauptmenü','House','bare')])+'</section>'
}
function report(){
 const c=config(g),r=simulate(c),peak=Math.max(...r.months.map(m=>m.pv),1)
 return '<section class="sheet report"><div class="trow">'+H('Dein Solarjahr')+ico('summary','X','Zur Bilanz')+'</div><p>'+city(g.plan)+' · '+num(power())+' Wp · '+num(c.rate,4)+' €/kWh · typisches Wetter</p>'+
 '<div class="monthgrid head"><span>Monat</span><span>kWh</span><span>PR</span><span>Autarkie</span><span>Wert €</span><span>kg CO₂</span></div>'+
 [...r.months,r.year].map((m,i)=>'<div class="monthgrid" style="--val:'+Math.round(m.pv/peak*100)+'%"><b>'+(MONTHS[i]?.slice(0,3)||'Jahr')+'</b><strong>'+num(m.pv,1)+'</strong><span>'+num(m.pr*100)+' %</span><span>'+num(m.supply*100)+' %</span><span>'+num(m.used*c.rate,2)+'</span><span>'+num(m.used*.344,1)+'</span></div>').join('')+
 '<small class="control">PR vergleicht den Stromertrag mit dem theoretischen Ertrag bei der Einstrahlung auf die Modulfläche. Autarkie ist der selbst gedeckte Teil des Bedarfs. CO₂ und Wert beziehen sich auf selbst genutzten Strom. <span translate="no">'+weatherSource(c,false)+' · 0,344 kg CO₂/kWh.</span> Die App testet andere Szenarien separat.</small>'+go('app','Tagesverlauf ansehen','Smartphone')+installedActions(g)+'</section>'
}
function hud(){
 const p=g.plan,ph=g.phase
 if(ph==='photo')return photo.card()
 if(ph==='report')return report()
 if(ph==='phone')return ''
 const bar='<header><div class="back">'+ico('home','House',g.demo?'Hauptmenü':'Speichern und zum Menü')+'<div>'+badge((g.demo?'Vorschau':g.planning?'Planung':p.id==='park'?'Großprojekt':p.career?'Auftrag 0'+(idx(p.id)+1):'Freies Spiel')+' · '+city(p))+'<strong>'+site(p.id).name+'</strong></div></div>'+toolbar()+'</header>'
 if(ph==='order')return bar+studioUI.shop(g)
 if(ph==='dispatch')return bar+studioUI.dispatch(g)
 if(ph==='cableBench')return bar+cableStation(g,B)
 if(ph==='check')return bar+acStation(g)
 if(ph==='operation')return bar+(retrofitting()?retrofitView(g):monitor.card())
 if(ph==='delivery')return bar+studioUI.dock(g,reviewingDelivery())
 let lens='<div class="lens">'+(ph==='align'&&!w.walkActive?B('alignView',w.alignView?'Modul bewegen':'Ansicht drehen',w.alignView?'Move':'Rotate3d',w.alignView?'sel':''):'')+
 (!g.demo&&!p.career&&!w.walkActive&&['layout','scenery'].includes(ph)?ico('photo','Camera','Fotoansicht'):'')+ico('recenter','Focus','Ansicht zentrieren')+
 (!g.demo&&!g.receipt&&(!p.career||p.flow)&&!w.walkActive?(ph==='layout'?(p.id==='park'?'':ico('measure','Settings2','Fläche ändern')):ph==='scenery'?'':g.trial?ico('endTrial','ArrowLeft','Zurück zum Entwurf'):ico('replan','Move','Anordnung ändern')):'')+
 (['layout','deviceXY','route','wirePlan','scenery','access','ladder','climb'].includes(ph)?'':ico('walk',w.walkActive?'Rotate3d':'Footprints','Rundgang · WASD'))+'</div>'
 if(w.walkActive)return bar+lens+'<div class="walkbox">'+actionRow([B('outwalk','Rundgang beenden','ArrowLeft'),...['KeyA','KeyW','KeyS','KeyD'].map((k,i)=>ico('walkkey:'+k,['ChevronLeft','ChevronUp','ChevronDown','ChevronRight'][i],k.slice(3)))])+'</div>'
 if(ph==='layout')return bar+'<section class="dock task edit">'+instructions()+'</section>'+lens
 if(ph==='scenery')return bar+'<section class="dock task design'+(['operation','plan'].includes(g.plotReturn)?' livePlot':'')+'">'+instructions()+'</section>'+lens
 if(ph==='deviceXY'&&g.swapLocation)return bar+'<section class="dock task design rt-placement">'+badge('Gerätetausch · Neuer Standort')+instructions()+'</section>'+lens
 if(ph==='day')return bar+sunView.card(g)+lens
 if(ph==='summary')return bar+finalPanel()+lens
 if(ph==='park')return bar+parkUI(g,parkWatts(g))
 const group=ph==='fault'?4:['safety','access','ladder','climb'].includes(ph)?0:['device','place','deviceXY','unitFix'].includes(ph)?2:['wire','route','check','wirePlan'].includes(ph)?3:1
 let label=g.planning?'03 · Geräte und Leitungen':['06 · Vorbereitung','07 · Montage · Modul '+(p.count-remaining()+1)+' / '+p.count,'08 · Technik','09 · Inbetriebnahme','Service'][group]
 const designer=['deviceXY','route','wirePlan','wire'].includes(ph)
 const shortcut=arrayShortcut(g)
 const heading=shortcut?'<div class="trow">'+badge('Modul '+(p.count-remaining()+1)+' / '+p.count)+shortcut+'</div>':badge(label)
 return bar+'<section class="dock task'+(designer?' design':'')+'"><div class="steps">'+[0,1,2,3,4].map(i=>'<b class="'+(i<=group?'on':'')+'"></b>').join('')+'</div>'+heading+instructions()+'</section>'+lens
}
function render(){
 if(houseStudio)return
 if(arrayCut){
  if(g===arrayCut.owner&&screen==='play'&&g.phase===arrayCut.phase){
   document.body.dataset.phase='arrayShot'
   document.body.dataset.arrayCut='on'
   ui.innerHTML='<button class="arrayCut" data-do="endArrayCut"><span>'+g.built.length+
    ' Module · '+num(power())+' Wp</span></button>'
   return
  }
  arrayCut=null
  delete document.body.dataset.arrayCut
 }
 const parkScroller='#parkDesk[data-page="'+(g.parkTab||0)+'"] .sp-scroll'
 const parkScroll=g.phase==='park' ? ui.querySelector(parkScroller)?.scrollTop : 0
 const studioScroll=screen==='plan'&&ui.querySelector('.houseEditor')&&!g.specs?ui.querySelector('.studioFields')?.scrollTop:0
 const planScroll=screen==='plan'&&g.specs&&ui.querySelector('[data-do="launch"]')?ui.querySelector('.dock')?.scrollTop:0
 document.body.dataset.phase=screen==='play'||g.phase==='scenery'?g.phase:'menu'
 ui.innerHTML=screen==='home'?landing():screen==='career'?jobs():screen==='plan'&&g.phase!=='scenery'?setup():hud()
 showSaveState()
 if(screen==='play'&&g.phase==='park'){
  const list=ui.querySelector(parkScroller)
  if(list&&parkScroll)list.scrollTop=parkScroll
  w.parkFrame?.()
 }
 acTask=mountAC(g)
 if(studioScroll&&ui.querySelector('.studioFields'))ui.querySelector('.studioFields').scrollTop=studioScroll
 if(planScroll)ui.querySelector('.dock').scrollTop=planScroll
 if(screen==='play'&&g.phase==='delivery'&&g.arrival===1)w.shipment(1,g.opening)
 if(g.phase==='day')sunView.paint()
 if(g.phase==='operation'){
  if(retrofitting()){
   if(!g.retrofit?.order||g.retrofit.order.phase==='unread')monitor.paint()
   paintRetrofit(g,ui);w.retrofitFrame()
  }
  else monitor.paint()
 }
 refreshPanelPreview()
 if(g.phase==='layout'){g.dragStart=remember;g.refreshEditor=refreshEditor;refreshEditor()}
 workshop.update(g)
 if(g.phase==='align'){g.alignUI=refreshOffset;refreshOffset()}
}
function refreshOffset(){
 const a=$('offset');if(a){a.textContent='X '+Math.round(g.dx*100)+' cm   /   Y '+Math.round(g.dy*100)+' cm';a.className=aligned()?'aqua':''}
}
const aligned=()=>Math.max(Math.abs(g.dx),Math.abs(g.dy))<=(owned('laser')?.043:.025)
function showSaveState(){
 const inPlay=screen==='play'&&!g.demo
 const label=ui.querySelector(inPlay?'header .back .micro':'.gameMenu [data-do="saves"] span')
 if(!label)return
 if(!storage){
  label.dataset.original??=label.textContent
  label.textContent=inPlay?'Nicht gespeichert':'Spielstände · Warnung'
 }else if(label.dataset.original)label.textContent=label.dataset.original
 label.classList.toggle('saveAlert',!storage)
 if(inPlay){
  const homeButton=ui.querySelector('header [data-do="home"]')
  if(homeButton){
   homeButton.title=storage?'Speichern und zum Menü':'Spielmenü · nicht gespeichert'
   homeButton.setAttribute('aria-label',homeButton.title)
  }
 }
}
const liveMode=()=>screen==='play'?status():saveTab
const liveGame=()=>screen==='play'&&!g.demo?persistSwap(g):data.ongoing[saveTab]
const exportNow=()=>B('exportNow','Stand exportieren','Download','tertiary')
function saveWarning(mode,loading=false){
 if(storage)return ''
 const reason={full:'Browserspeicher voll.',invalid:'Der alte Spielstand ist nicht lesbar und bleibt erhalten.',
  changed:'Ein anderer Spielstand liegt vor und bleibt erhalten.',disabled:'Browserspeicher nicht verfügbar.'}[autosave.error]
 const temporary=autosave.temporary(mode)
 return '<div class="saveWarning" role="alert"><b>'+(temporary?'Nur in diesem Tab':'Automatisches Speichern pausiert')+'</b>'+
  '<small>'+reason+(temporary?(loading?' Beim Laden gehen die ungesicherten Änderungen in diesem Modus verloren.':' Beim Neuladen gehen ungesicherte Änderungen verloren.'):'')+'</small>'+
  actionRow([B('retrySave','Erneut versuchen','Repeat2'),temporary?exportNow():''])+'</div>'
}
const saveModes=()=>parkUnlocked(profile)?['free','career','park']:['free','career']
const safeName=name=>slotName(name).replaceAll('&','&amp;').replaceAll('"','&quot;').replaceAll("'",'&#39;')
const slotTitle=(index,name)=>name?index+' · '+safeName(name):'Spielstand '+index
const slotInput=(id,index,name='',act='')=>'<input type="text" class="slotName" id="'+id+'" maxlength="40" aria-label="Name für Spielstand '+index+
 '" placeholder="Name (optional)" autocomplete="off" spellcheck="false" value="'+safeName(name)+'"'+(act?' data-slot-enter="'+act+'"':'')+'>'
// Keep the main menu compact. Only populated slots appear in the quick
// picker, and choosing one uses the same load confirmation as the archive.
const quickRecords=new globalThis.Map()
function saveMenu(icon){
 quickRecords.clear()
 const manage=B('saves','Spielstände',icon,'start alt')
 const options=saveModes().map(mode=>{
  const auto=data.ongoing[mode]
  const resume=playable(auto,mode)?'<option value="'+mode+':0">Automatisch · '+slotDetail(auto)+'</option>':''
  const entries=slots.map(index=>{
   const slot=archive.overview(mode,index)
   if(!slot.detail)return ''
   const id=mode+':'+index
   quickRecords.set(id,slot.raw)
   return '<option value="'+id+'"'+(slot.name?' translate="no"':'')+'>'+slotTitle(index,slot.name)+' · '+slot.detail+'</option>'
  }).join('')
  return resume||entries?'<optgroup label="'+modeName(mode)+'">'+resume+entries+'</optgroup>':''
 }).join('')
 return options?'<div class="saveMenu">'+manage+
  '<select id="quickSlot" aria-label="Spielstand direkt laden"><option selected disabled value="">Laden …</option>'+options+'</select></div>':manage
}
function quickLoad(select){
 if(screen!=='home'||menuPage||!select.value)return
 const id=select.value,[mode,number]=id.split(':'),index=Number(number)
 select.value=''
 if(!saveModes().includes(mode))return
 if(!index)return route('resume:'+mode)
 if(!slots.includes(index))return
 const slot=archive.read(mode,index)
 if(!slot.game||quickRecords.get(id)!==slot.raw){
  render();return tell('Spielstand geändert. Bitte erneut auswählen.')
 }
 saveTab=mode;slotList=[];slotList[index-1]=slot
 saveAction('loadSlot',index)
}
function savesPanel(){
 const play=screen==='play'&&!g.demo
 const tabs=saveModes()
 const switcher=play?'':actionRow(tabs.map(tag=>B('saves:'+tag,modeName(tag),'',saveTab===tag?'sel':'')))
 const auto=data.ongoing[saveTab]
 slotList=slots.map(index=>archive.overview(saveTab,index))
 const rows=slotList.map(({detail,saved,invalid,name},i)=>{
  const index=i+1
  const info=invalid?'Nicht lesbar':detail?detail+'<br>'+new Date(saved).toLocaleString('de-DE'):'Frei'
  const transfer=invalid?'':detail?B('exportSlot:'+index,'Export','Download','bare',false,'Spielstand '+index+' exportieren'):
   B('importSlot:'+index,'Import','ArrowUpFromLine','bare',false,'Spielstand '+index+' aus Datei importieren')
  const rename=detail?B('renameSlot:'+index,'Umbenennen','','slotRename'):''
  const details=!detail&&!invalid&&play?slotInput('slotName'+index,index,'','saveSlot:'+index):'<small>'+info+'</small>'
  return '<div class="saveRow" id="slotRow'+index+'"><div><div class="slotTitle"><b'+(name?' translate="no"':'')+'>'+slotTitle(index,name)+'</b>'+rename+'</div>'+details+'</div>'+transfer+
   (play?B('saveSlot:'+index,'Speichern','','',!!invalid):'')+
   (detail?B('loadSlot:'+index,'Laden','','tertiary'):'')+'</div>'
 }).join('')
 return switcher+saveWarning(saveTab)+'<div role="status" id="saveFileStatus"></div>'+
  (play?'<p>'+slotDetail(g)+'</p>':ongoing(saveTab)||'<small>'+(auto?'Automatischer Spielstand nicht lesbar.':'Noch kein automatischer Spielstand.')+'</small>')+
  '<div>'+rows+'</div><small class="control">'+(storage?'Speichert in diesem Browser. ':'')+
  'Gerätewechsel per JSON-Datei bis 1 MiB. Import nur auf freie Plätze. Profil und Münzen bleiben hier.</small>'
}
function downloadSave(mode,index,record){
 try{
  const url=URL.createObjectURL(saveFile(mode,record))
  const link=document.createElement('a')
  link.href=url;link.download='Solarwerk-'+mode+'-'+index+'-'+new Date(record.saved).toISOString().slice(0,10)+'.json'
  document.body.append(link);link.click();link.remove()
  setTimeout(()=>URL.revokeObjectURL(url),30000)
 }catch{tell('Export nicht möglich. Spielstand oder Dateigröße prüfen.')}
}
function saveRecovery(action){
 if(!['pause','saves','loadSlot'].includes(menuPage)||g.demo)return
 if(action==='exportNow')return downloadSave(liveMode(),'aktuell',{game:liveGame(),saved:Date.now()})
 if(screen==='play')checkpoint()
 else save()
 sheet(menuPage)
 if(!storage)tell('Noch nicht gespeichert. Bitte den Browserspeicher prüfen.')
}
function fileAction(k,index){
 if(!slots.includes(index))return
 const slot=slotList[index-1],mode=saveTab
 if(!slot||slot.invalid)return
 const message=text=>{$('saveFileStatus').textContent=text}
 if(k==='acceptFile'){
  if(menuPage!=='acceptFile'||pendingFile?.index!==index||pendingFile.mode!==mode)return
  // Re-read on confirmation. A slot filled since the file was picked must
  // remain untouched. Import never starts a game or replaces the autosave.
  const ok=archive.write(mode,index,pendingFile.game,null,$('slotNameEdit').value)
  sheet('saves')
  if(screen==='home')render()
  return message(ok?'Spielstand '+index+' importiert. Mit „Laden“ öffnen.':'Import fehlgeschlagen. Freien Platz und Browserspeicher prüfen.')
 }
 if(menuPage!=='saves')return
 if(k==='exportSlot'&&slot.detail){
  const current=archive.read(mode,index)
  if(!current.game||current.raw!==slot.raw)return message('Spielstand geändert. Bitte neu auswählen.')
  downloadSave(mode,index,current)
 }else if(k==='importSlot'&&slot.raw===null){
  const input=document.createElement('input'),sheetElement=$('saveFileStatus')
  input.type='file';input.accept='.json,application/json';input.hidden=true
  sheetElement.replaceChildren(input)
  input.onchange=async()=>{
   if(!input.files.length)return
   const result=await readSaveFile(input.files[0],mode)
   if(!input.isConnected||menuPage!=='saves'||saveTab!==mode)return
   if(result.error)return message(result.error)
   pendingFile={...result,mode,index}
   sheet('acceptFile')
  }
  input.click()
 }
}
function openSaves(tag){
 if(screen==='play'&&g.demo)return
 saveTab=screen==='play'?status():[tag,data.lastMode].find(t=>t==='free'||t==='career'||t==='park'&&parkUnlocked(profile))||
  (data.ongoing.career&&!data.ongoing.free?'career':'free')
 selectedSlot=null
 if(screen==='play')checkpoint()
 sheet('saves')
}
function confirmSaved(index,message){
 const row=$('slotRow'+index)
 const status=document.createElement('span')
 status.className='aqua'
 status.setAttribute('role','status')
 status.textContent=message+' · '
 row.querySelector('small').prepend(status)
 row.scrollIntoView({block:'nearest'})
}
function saveAction(k,index){
 if(!slots.includes(index))return
 const write=k==='saveSlot'||k==='overwrite'
 let slot=slotList[index-1]
 if(!slot||slot.invalid||write&&(screen!=='play'||g.demo||status()!==saveTab))return
 if(slot.detail&&['loadSlot','saveSlot','renameSlot'].includes(k)){
  const fresh=archive.read(saveTab,index)
  if(!fresh.game||fresh.raw!==slot.raw){
   openSaves(saveTab)
   return tell('Spielstand geändert oder nicht lesbar. Bitte erneut auswählen.')
  }
  slot=slotList[index-1]=fresh
 }
 if(!write&&!slot.game)return
 if(k==='renameSlot'){
  if(menuPage!=='saves')return
  selectedSlot=index
  return sheet('renameSlot')
 }
 if(k==='setSlotName'){
  if(menuPage!=='renameSlot'||selectedSlot!==index)return
  const ok=archive.rename(saveTab,index,slot.raw,$('slotNameEdit').value)
  openSaves(saveTab)
  if(screen==='home')render()
  return ok?confirmSaved(index,'Name gespeichert'):tell('Nicht umbenannt. Speicherplatz und Auswahl prüfen.')
 }
 if(k==='loadSlot'||k==='saveSlot'&&slot.game){
  selectedSlot=index
  return sheet(write?'overwrite':'loadSlot')
 }
 if(k!=='saveSlot'&&(selectedSlot!==index||menuPage!==(write?'overwrite':'loadSlot')))return
 if(write){
  const ok=archive.write(saveTab,index,persistSwap(g),slot.raw,$(slot.game?'slotNameEdit':'slotName'+index).value)
  openSaves(saveTab)
  if(ok)confirmSaved(index,'Gespeichert')
  else{
   const notice=$('saveFileStatus')
   notice.textContent='Platz '+index+' nicht gespeichert. Speicherplatz und Auswahl prüfen.'
   if(storage)notice.insertAdjacentHTML('beforeend',exportNow())
   notice.scrollIntoView({block:'nearest'})
  }
 }else{
  const fresh=archive.read(saveTab,index)
  if(!fresh.game||fresh.raw!==slot.raw){
   openSaves(saveTab)
   return tell('Spielstand geändert oder nicht lesbar. Bitte erneut auswählen.')
  }
  resumeGame(saveTab,fresh.game)
 }
}
function sheet(kind){
 stop();menuPage=kind
 if(kind!=='acceptFile')pendingFile=null
 const shop=kind==='shop',medals=kind==='medals',ask=kind==='replace'
 const completed=SITES.map(s=>profile.records[s.id]).filter(Boolean)
 let title={shop:'Werkstatt',medals:'Deine Erfolge',help:'So spielst du',pause:'Pause',replace:'Neu beginnen?',rebuild:'Anordnung ändern?',modify:'Anlage ändern'}[kind],body=''
 if(shop)body='<div class="trow"><p>Werkzeuge, Solarpark und 3D-Vergleich</p>'+money(profile.wallet)+'</div><div class="goods">'+GOODS.map(a=>{
 const has=owned(a.id),park=a===SOLARPARK
 const button=a.lab&&has?B('labTrial:'+a.id,'Testen','Play','price'):
  park&&has?B('solarpark',data.ongoing.park?'Weiter':'Start','Play','price'):B('buy:'+a.id,has?'Besitzt du':num(a.price),has?'Check':'Coins',has?'bare':'price',has||profile.wallet<a.price)
 return '<article>'+I(a.lab?a.icon:park?'Sun':a.id==='laser'?'Scan':a.id==='drive'?'Drill':'ArrowUpFromLine')+'<div><b>'+a.name+'</b><small>'+a.kind+'</small></div>'+button+'</article>'
 }).join('')+'</div><small class="control">Je 1.000 Münzen für den ersten Erfolg und die ersten 100 Punkte pro Auftrag sowie die erste Ersparnis pro Standort im freien Spiel. Jeder Euro zusätzlich zum bisherigen Jahresbestwert bringt eine Münze. Geräte für die Montage bezahlst du aus dem Projektbudget.</small>'
 else if(medals)body=stats([['Aufträge',Math.min(profile.completed,SITES.length),'/ '+SITES.length],['CO₂ im Modelljahr',num(completed.reduce((s,x)=>s+x.co2,0)),'kg'],['Strom gespart',num(completed.reduce((s,x)=>s+x.euro,0)),'€'],['Fälle gelöst',profile.fixed.length,'/ 4']])+
 '<div class="medals">'+[...GOODS.map(a=>[a.name,owned(a.id),owned(a.id)?'Freigeschaltet':a.price+' Münzen']),...SITES.map((s,i)=>[s.title,i<profile.completed,s.name]),['Präzisionsarbeit',profile.trophies.includes('Präzisionsarbeit'),'95 Punkte'],['Servicemeister',profile.fixed.length===4,'4 Fälle'],['Parkleitung',parkUnlocked(profile)&&profile.trophies.includes('Parkleitung'),'Musterfeld in Betrieb'],['Sonnenfeld',parkUnlocked(profile)&&profile.trophies.includes('Sonnenfeld'),'5 Felder im Solarpark']].map(([t,on,d])=>'<article class="'+(on?'aqua':'still')+'">'+I(on?'Trophy':'Lock')+'<div><b>'+t+'</b><small>'+d+'</small></div></article>').join('')+'</div>'+go('shop','Zur Werkstatt','Store')
 else if(kind==='saves'){title='Spielstände 1–10';body=savesPanel()}
 else if(kind==='renameSlot'){
  const slot=slotList[selectedSlot-1]
  title='Spielstand '+selectedSlot+' umbenennen'
  body='<p>'+slotDetail(slot.game)+'</p>'+slotInput('slotNameEdit',selectedSlot,slot.name,'setSlotName:'+selectedSlot)+
   go('setSlotName:'+selectedSlot,'Name speichern','Check')+B('saves:'+saveTab,'Abbrechen')
 }
 else if(kind==='acceptFile'){
  const {mode,index,game,saved}=pendingFile
  title='Auf Platz '+index+' importieren?'
  body='<p>'+modeName(mode)+' · '+slotDetail(game)+'<br>'+new Date(saved).toLocaleString('de-DE')+'</p>'+
   slotInput('slotNameEdit',index,pendingFile.name)+
   '<p>Der automatische Spielstand bleibt unverändert. Nur eigene Dateien verwenden.</p>'+
   go('acceptFile:'+index,'Importieren','ArrowUpFromLine')+B('saves:'+mode,'Abbrechen')
 }
 else if(kind==='overwrite'||kind==='loadSlot'){
  const writing=kind==='overwrite',slot=slotList[selectedSlot-1]
  const unsaved=!writing&&autosave.temporary(saveTab)
  title='Spielstand '+selectedSlot+(writing?' überschreiben?':' laden?')
  body='<p class="slotSummary"><b'+(slot.name?' translate="no"':'')+'>'+slotTitle(selectedSlot,slot.name)+'</b><br>'+modeName(saveTab)+' · '+slotDetail(slot.game)+'<br>'+new Date(slot.saved).toLocaleString('de-DE')+'</p>'+
   (writing?slotInput('slotNameEdit',selectedSlot,slot.name):unsaved?saveWarning(saveTab,true):'<p>Der automatische Zwischenstand in diesem Modus wird ersetzt. Deine Spielstände bleiben erhalten.</p>')+
   go((writing?'overwrite:':'readSlot:')+selectedSlot,writing?'Überschreiben':unsaved?'Trotzdem laden':'Laden',writing?'Copy':'Play')+B('saves:'+saveTab,'Abbrechen')
 }
 else if(kind==='modify')body=B('scenery','Umgebung ändern','Trees','choice')+B('editWires',g.receipt?'Neues Projekt aus dem Plan':'Anschlüsse und Gerät','PlugZap','choice')+B(g.trial?'endTrial':'replan',g.receipt?'Module neu anordnen':'Module umsetzen','Move','choice')+B('close','Zurück zur Bilanz')
 else if(kind==='rebuild')body='<p>Die Positionen deiner Module bleiben erhalten. Du beginnst ein neues Projekt mit dem bisherigen Entwurf und dem ursprünglichen Budget.</p>'+go('rebuild','Umbau starten','Move')+B('close','Abbrechen')
 else if(ask)body='<p>Der letzte Zwischenstand in diesem Modus wird ersetzt. Erfolge, Shop und Rekorde bleiben erhalten.</p>'+go('begin','Neues Projekt starten')+B('close','Abbrechen')
 else if(kind==='pause')body=(g.demo?'':saveWarning(status()))+go('close','Weiterspielen','Play')+(g.demo?'':B('saves','Spielstände','Copy'))+settingsButton(true)+B('help','Spielhilfe','HelpCircle')+B('home',g.demo?'Hauptmenü':storage?'Speichern und beenden':'Ungesichert zum Menü','House')
 else body='<div class="helps">'+[
 ['Play','Spielmodi','Karriere: Erreiche 70 Punkte, um weiterzukommen. Freies Spiel: Wähle Fläche, Stadt und Module ohne Sperren. Jeder Modus hat einen automatischen Zwischenstand und zehn benennbare Speicherplätze. Unter „Laden …“ im Hauptmenü kannst du direkt weiterspielen.' ],
 ['Rotate3d','3D-Ansicht','Ziehe zum Drehen, scrolle zum Zoomen. Das Fußsymbol startet den Rundgang mit WASD. Das Fadenkreuz setzt die Kamera zurück.'],
 ['Move','Freies Spiel','Ziehe jedes Modul einzeln. Mit zwei Fingern kannst du zoomen und den Bildausschnitt verschieben. Mit Umschalt ziehst du beim Planen ohne Einrasten. Außerhalb der Modulplanung drehst du damit die Ansicht.'],
 ['Trees','Umgebung','Blende die Straße und die Nachbarschaft mit einem Klick aus. Wähle Putz, Klinker oder Holz am Haus. Setze Bäume, Nachbarhäuser, Kamine und Dachfenster. Bei einem Konflikt hilft „Freien Platz suchen“.'],
 ['Camera','Fotoansicht','Öffne die Kamera im freien Spiel. Wähle Monat und Uhrzeit. Der Pfeil nach unten speichert deine Ansicht ohne Menü.'],
 ['Store','Einkauf und Lieferung','Prüfe die vier Materialgruppen und bestätige den Einkauf. Die Lieferung lässt sich beschleunigen. Öffne alle vier Pakete und baue nach deinem Plan.'],
  ['MapPin','Technik planen','Ziehe das Gerät oder gib die Position ein. „Kürzere Wege“ sucht auf derselben Fläche. Mit „3D-Wahl“ und „Flächen vergleichen“ kannst du Alternativen am ganzen Haus ausprobieren.'],
 ['Route','Leitungswege','Setze und verschiebe die nummerierten Punkte auf der gewählten Fläche. Vergleiche einzelne PV- und AC-Wege oder alle Leitungen zusammen. Gemessen wird je ein Weg im Modell, ohne Rückleiter und Reserve.'],
 ['Construction','Unterkonstruktion','Auf dem Ziegeldach folgen auf die Haken die Schienen, Verbinder und Leitungen. Auf dem Flachdach kommen erst die Träger und der Ballast. Wechsle zwischen Detail und Übersicht.'],
 ['Wrench','Befestigung','An einer gemeinsamen Schiene klemmen die Mittelklemmen zwei benachbarte Rahmen. Die Endklemmen sitzen außen. Bei Wandhaltern beginnst du auf der Rückseite.'],
 ['Move','Montage','Tippe auf die Markierungen oder die passenden Nummern. Steige mit W und S. Halte E zum Heben und Schrauben, lass im grünen Bereich los. Kurzes Tippen hilft. Richte das Modul per Ziehen oder mit den Pfeiltasten aus.'],
 ['SunMedium','Sonnenlauf','Ziehe auf der Kurve oder starte den Zeitraffer. Wähle Monat, Wetter und Zeitraum. Auf dem Handy öffnest du die Einstellungen über die grüne Zeile. Gleiche Start- und Endzeit ergibt 24 Stunden.'],
 ['PanelTop','Modulvergleich','Vergleichen zeigt zwei Einzelmodule am selben Platz. Gold und Grün gehören zu den beiden Modellen. Die Markierungen im Bild zeigen immer die installierten Module. Bei typischem Wetter wird die AC-Grenze vor der Mittelung angewendet.'],
 ['Smartphone','Simulation','In der Solar-App kannst du Wetter, Verbrauch und Störungen testen. PV enthält auch direkt gespeicherten Solarstrom. Die AC-Grenze gilt am Hausnetz. Alle Erträge sind Schätzungen.'],
 ['ShieldCheck','Sicherheit','Keine Bau- oder Anschlussanleitung. Die Modelle zeigen vereinfachte Spielabläufe. Lass Statik, Montage, Absturzschutz, Geräte und elektrische Arbeiten fachlich prüfen.']
 ].map(([ic,t,d])=>infoBox(ic,t,d)).join('')+'</div>'
 overlay.innerHTML='<div class="shade" data-do="close"></div><section class="sheet '+kind+'" role="dialog" aria-modal="true" aria-label="'+title+'"><div class="trow"><h2>'+title+'</h2>'+ico('close','X','Schließen')+'</div>'+body+'</section>'
 ui.inert=true;hs.inert=true;overlay.querySelector('button').focus({preventScroll:true})
}
function closeMenu(){pendingFile=null;overlay.innerHTML='';ui.inert=false;hs.inert=false;menuPage=''}
function killPhone(){phone?.destroy();phone=null;display.replaceChildren()}
function app(){
 phase('phone')
 phone=mountPhone(display,{...config(g),...g.settings,fault:'none'},{close:()=>{killPhone();phase('summary')},change:x=>{g.settings={...g.settings,...x};checkpoint()},fault:id=>{if(!faults[id])return;killPhone();g.fault=id;g.inspected=false;phase('fault')}})
}
// The preview is a camera cut, never a saved installation step. Reopening
// a checkpoint during the shot resumes directly at the equipment.
let arrayCut=null
// The standalone build and the web trial run different animation loops.
function tickArrayCut(dt){
 if(!arrayCut)return
 arrayCut.time+=Math.max(0,Math.min(.1,dt))
 const extra=arrayCut.hooks?hookIntro:0
 if(extra&&arrayCut.time<extra+.11)w.update(Math.min(1,arrayCut.time/extra))
 if(arrayCut.time>=extra+1.55)endArrayCut()
 else if(arrayCut.time>extra+1.31)document.body.dataset.arrayCut='exit'
}
function endArrayCut(){
 if(!arrayCut)return
 const {owner,phase:next}=arrayCut
 arrayCut=null
 delete document.body.dataset.arrayCut
 if(g===owner&&screen==='play'&&g.phase===next){
  document.body.dataset.phase=next
  w.setPhase(g,'play',true)
  render()
 }
}
function phase(ph,snap=false,reveal=false){
 if(g.phase==='day'&&ph!=='day')sunView.stop()
 stop();g.phase=ph
 if(reveal&&screen==='play'){
  const hooks=reveal.hooks
  arrayCut={owner:g,phase:ph,time:0,hooks}
  w.setPhase({...g,phase:'arrayShot',dev:null,loc:null,pendingHooks:hooks},'play',true)
  checkpoint()
  render()
  return
 }
 document.body.dataset.phase=ph
 if(ph==='operation')w.onGardenConflict?.(tell)
 w.setPhase(g,screen==='plan'&&ph==='plan'?'plan':'play',snap);render();checkpoint()
}
function resumeGame(tag,state){
 if(tag==='park'&&!parkUnlocked(profile))return sheet('shop')
 if(!playable(state,tag))return tell('Spielstand nicht lesbar.')
 const previous=g,from=screen
 try{
  if(g.phase==='day')sunView.stop()
  startGame(tag,JSON.parse(JSON.stringify(state)))
 }catch{
  g=previous;setMode(from)
  if(from==='home')home()
  else{w.setPhase(g,from==='play'?'play':'plan',true);render()}
  tell('Laden fehlgeschlagen. Der Spielstand bleibt erhalten.')
 }
}
function startGame(which,state){
 closeMenu();setMode('play')
 if(which){
  g=state
  if(which==='park'&&g.result?.ok&&!restorePark(profile,g))throw Error('Solarpark nicht lesbar')
  if(!g.assemblyVersion){
   ensure(g.plan)
   if(!g.result){g=init(g.plan);tell('Dein Montageplan wurde übernommen. Die neuen Halterungen starten mit der Vorbereitung.')}
   else{g.tracks=[];g.assemblyVersion=2;g.phase='summary'}
  }
  if(resetIncompatibleInputs(g))tell('Bitte die Eingänge für dieses Gerät neu planen.')
  if(restoreOffer(g)==='remeasure')tell('Y-Stecker am Modulfeld. Bitte die neuen Leitungslängen vor dem Einkauf prüfen.')
  restoreAC(g,meterExercise)
  if(g.phase==='fix'&&g.plan.id==='balcony'&&byBack(g.plan))restoreBalconyFix(g)
  delete g.retrofitPlan
  delete g.retrofitSwap
  delete g.retrofitCart
  delete g.retrofitCategory
  delete g.tigoShop
  delete g.retrofitChoice
  delete g.retrofitPanelQty
  if(!restoreRetrofit(g)){
   g.retrofitScreen=''
   tell('Beleg nicht lesbar. Weitere Käufe sind gesperrt.')
  }else if(g.retrofit?.order)g.retrofitScreen=g.retrofit.order.phase==='unread'?'notice':'work'
  else if(g.retrofitScreen!=='done')g.retrofitScreen=''
  if(g.phase==='phone')g.phase='summary'
  if(g.phase==='operation'&&g.operation){
   if(retrofitting())monitor.load()
   else enterHome(g.operation,g.plan)
  }
  if(g.assemblyVersion<3){
   if(g.phase==='anchor'){g.prep={step:0,focus:true};g.phase='install'}
   if(ballast(g.plan)&&['fix','lift','align'].includes(g.phase))g.legacyBack=true
   g.assemblyVersion=3
  }
  g.bends??=[];g.routeBends??=[];g.railReady??=[]
  g.plan.scenery??=[];g.pinFace??='ground'
 }else g=init(staged||g.plan)
 staged=null;phase(g.phase,true)
}
function fail(key,msg){g.miss[key]++;sound('reject');tell(msg);checkpoint()}
function pickDot(id){
 if(screen!=='play'||menuPage||w.walkActive||hold||retrofitting())return
 let i=Number(id)-1,n=g.plan.count
 const slotOK=Number.isInteger(i)&&i>=0&&i<n
 switch(g.phase){
 case 'access':if(id==='Leiter')beginHold();break
 case 'ladder':
  if(g.ladder===1&&i!==1)return fail('safety',i===0?'Der Materialweg muss frei bleiben.':'Halte den Eingang frei.')
  if(i===1&&g.ladder<=2)beginHold()
  else if(i===1&&g.ladder===3)phase('climb')
  break
 case 'operation':if(g.operation.view==='inside'){
  if(id?.drop)monitor.action('room','drop',id.drop)
  else if(g.operation.home[i]){
   const item=g.operation.home[i]
   // Inspect an automatic appliance without cancelling its timer.
   if(item.program)monitor.action('room','focus',item.id)
   else monitor.action('appliance',item.id)
  }
 }break
 case 'slot':if(!slotOK||g.built[i])return;g.pick=i
 if(g.plan.career&&!g.receipt)phase('model')
 else {g.pickModel=g.plan.layout[i].model;phase('rack')}
 break
 case 'install':if(i===0){beginHold();if(hold)hold.auto=true}break
 case 'fix':case 'wallAnchor':case 'brace':case 'balconyBase':
 if(g.bolt==null&&i>=0&&i<batch(g).length&&!g.fixed.includes(i)){g.bolt=i;g.fitting=null;phase(g.phase,true)}break
 case 'place':{
  if(!Number.isInteger(i)||i<0||i>2)return
  const reason=w.atelier.quickIssue(i)
  if(reason){sound('reject');return tell(reason)}
  sound('seat')
  g.wireUndo=g.moveFrom||null;g.moveFrom=null
  g.loc=i
  if(i===2&&g.plan.id!=='park')tell('Direkte Sonne bedeutet im Spiel Abzüge.')
  phase('wire');break
 }
 case 'wire':
 if(g.readyAC){if(id!=='AC')return
   if(!bothMicros(g))return tell('Bitte jedem Mikrowechselrichter mindestens ein Modul zuordnen.')
   if(g.planning)return review()
   if(!g.plan.career&&!Number.isFinite(w.loom.lengths().total))return tell('Bitte zuerst die blockierten Verbindungen prüfen.')
   if(!wiredForAC(g))return tell('Bitte die Montage und die Leitungswege prüfen.')
   g.gridApprovedFor=g.dev;g.ac=false
   sound('lock');phase(needsMeter(g,meterExercise)?'meter':'check',true);break}
 if(g.assemblyDevice){
  const lead=nextLead(g)
  if(lead&&!lead.prepared)return tell('Setze zuerst das Y-Stecker-Paar ein.')
  if(!lead?.loose)return tell('Führe die Leitung zuerst zum Gerät.')
  if(i+1!==lead.port){sound('reject');return tell('Der Stecker gehört an '+portLabel(g,lead.port)+'.')}
  hold={plug:lead.port,t:performance.now(),length:820,auto:true}
  return
 }
 if(device(g.dev).strings||groupedInputs(g))return
 if(g.activeCable==null){if(!slotOK||g.cables[i])return;g.activeCable=i}
 else{
 if(!Number.isInteger(i)||i<0||i>=(w.atelier.installed.rig?.ports.length??device(g.dev).ports)||g.cables.includes(i+1))return fail('wire','Wähle einen freien Eingang.')
 if(device(g.dev).micros&&g.cables.filter(c=>!c).length===1&&
  !bothMicros({...g,cables:g.cables.map((c,j)=>j===g.activeCable?i+1:c)})){
  return tell('Wähle für dieses Modul den anderen Wechselrichter.')
 }
 g.pendingPort=i+1;g.routeX=g.tracks?.[g.activeCable]??null;g.pinFace='ground';g.orbitEdit=false
 g.floorView=false;g.routeBends=g.bends?.[g.activeCable]?.map(b=>({...b}))||[]
 if(!g.plan.career||g.planning)return phase('route',true)
 return lockCable()
 }
 phase('wire');break
 case 'fault':g.inspected=true;render();checkpoint();break
 }
}
function mountAC(game){
 if(!ui.querySelector('[data-ac]'))return null
 const swap=game.phase==='operation'?game.retrofit?.order:null
 const active=()=>screen==='play'&&game===g&&!menuPage&&!settingsOpen()&&!w.walkActive&&!document.hidden&&
  (swap?g.retrofit?.order===swap&&swap.kind==='swap'&&swap.phase==='grid'&&swap.progress>=1:readyForAC(g,meterExercise))
 return bindAC(ui,{active,seated:!swap&&game.ac,connect(){
  if(!active())return false
  sound('plug')
  if(swap){
   updateUpgrade('retrofit:next:grid:'+swap.connected,true)
   return swap.phase==='test'
  }
  g.ac=true;checkpoint()
  return true
 },finished:()=>{if(!swap&&active()&&g.ac)finishAC()}})
}
function finishAC(){
 delete g.gridApprovedFor
 g.checked=true
 g.result=reward(profile,g);storeDesign()
 sound(g.result.credit>0?'credit':'relay')
 phase('summary');if(g.result.ok&&!g.trial)celebrate(document.body,g.result.power)
}
function pickWorldDot(id){return id==='AC'&&g.phase==='wire'&&g.planning&&!g.receipt&&g.plan.id!=='park'?planConnection():pickDot(id)}
w.onDot(pickWorldDot)
function nudge(i){g.dx=clamp(g.dx+[-.02,0,0,.02][i],-.54,.54);g.dy=clamp(g.dy+[0,.02,-.02,0][i],-.46,.46);refreshOffset();w.update(0);checkpoint()}
const clamp=(v,min,max)=>Math.max(min,Math.min(v,max))
function step(change){
 g.step=clamp(g.step+change,0,8);sound('step');phase(g.step===8?'slot':'climb')
}
function stop(){
 if(!hold)return
 if(hold.lift)stopLift()
 if(hold.label)hold.label.textContent=hold.idle
 if(hold.hook){
  setHookIcon('ArrowUpFromLine')
  if(hold.group)hold.group.row.innerHTML=hold.group.idle
 }
 if(hold.crimp)crimpMotion(ui,0)
 hold=null;w.update(0)
 if($('progress'))$('progress').style.width='0%'
}
function setHookIcon(name){
 const icon=hold.label?.previousElementSibling
 if(icon&&hold.icon!==name){
  icon.outerHTML=I(name)
  hold.icon=name
 }
}
function beginHold(){
 if(hold||menuPage||w.walkActive||screen!=='play')return
 if(g.phase==='cableBench'){
  if(g.bench?.phase===3){
   sound('crimp')
   hold={crimp:true,t:performance.now(),length:720,auto:false}
  }
  return
 }
 if(g.phase==='access'||g.phase==='ladder'){
  const stage=g.phase==='access'?0:g.ladder
  if(stage<0||stage>2)return
  sound(stage===1?'step':'lock')
  hold={access:true,t:performance.now(),length:[760,1270,1410][stage],auto:true}
  return
 }
 if(g.phase==='install'){
  const {q}=preparation(g)
  const hook=q.kind==='hooks',label=hook?ui.querySelector('.bt.hold span'):null
  if(!hook)sound(q.kind==='joints'?'tool':'lock')
  hold={prep:true,hook,label,idle:label?.textContent,t:performance.now(),
    length:hook?hookSeconds*1000:q.kind==='stones'?850:q.kind==='joints'?1280:q.seats?1020:710,auto:false}
  return
 }
 const lift=g.phase==='lift'
 if(!lift&&!permitTool())return
 const kind=lift?null:batch(g)[g.bolt].kind
 const label=!lift&&kind!=='strap'?ui.querySelector('.bt.hold span'):null
 // Initialising audio on the first input can block longer than the entire
 // tap window. Start timing once the game can respond to the release.
 sound(lift?'lift':byBand(g.plan)?'lock':'tool')
 hold={lift,t:performance.now(),length:lift?(owned('lift')?980:2020):kind==='anchor'?3140:kind==='strap'?1360:1730,auto:false,kind,label,idle:label?.textContent}
}
function release(){
 if(!hold||hold.auto)return
 let time=performance.now()-hold.t,ratio=time/hold.length
 if(time<240){hold.auto=true;return}
 if(hold.crimp){if(ratio>.98)finish();else{stop();tell('Bis zum Anschlag halten oder einmal kurz tippen.')}return}
 if(hold.hook&&ratio>.9){hold.auto=true;return}
 if(hold.prep){if(ratio>.9)finish();else stop();return}
 if(hold.lift){if(ratio>=.98)return finish();stop();tell('Beim nächsten Hub bis oben halten oder kurz tippen.');return}
 if(ratio>=.52&&(ratio<=.93||owned('drive')&&!byBand(g.plan)))finish()
 else{stop();fail('fix',ratio<.52?'Noch zu locker. Im grünen Feld loslassen.':'Zu weit. Versuche es erneut.')}
}
function finish(){
 const {lift,prep,access,crimp,plug,allHooks}=hold;hold=null
 if(plug){
  if(seatLead(g,plug)){
   sound('plug');phase('wire',true)
   tell(portLabel(g,plug)+' · Stecker eingerastet.',true)
  }
  return
 }
 if(access){
  g.ladder=g.phase==='access'?1:g.ladder+1
  sound('lock');phase('ladder');return
 }
 if(crimp)return advanceBench('crimp')
 if(prep){
  return advancePreparation(!!allHooks)
 }
 if(lift){stopLift();g.dx=.12;g.dy=-.06;phase('align');return}
 lockPoint()
}
function advancePreparation(all){
 const a=preparation(g)
 g.prep.step+=all?a.count-a.index:1
 if(g.prep.step===a.total){
  if(g.plan.id==='pitch')for(const i of a.slots)g.railReady[i]=true
  g.prep=null;phase('lift')
 }else phase('install',!g.prep.focus||all||preparation(g).q.kind!==a.q.kind)
}
function assist(){
 if(g.phase==='install'&&preparation(g).count>1){
  // Keep the entire hook group in the same animation and save transaction.
  if(preparation(g).q.kind==='hooks'){
   beginHold()
   if(hold?.hook){
    hold.allHooks=hold.auto=true
    const a=preparation(g),row=ui.querySelector('.taskmeta[data-stage="hooks"]')
    if(row&&!hold.group&&a.index+1<a.count){
     hold.group={row,idle:row.innerHTML}
     row.querySelector('span').textContent='Dachhaken'
     row.querySelector('b').textContent=(a.index+1)+'–'+a.count+' / '+a.count
    }
   }
   return
  }
  sound('lock');advancePreparation(true)
 }else if(isFix(g.phase)&&batch(g).length>1){
  // Use the ordinary final-fastener transition. Wall anchors, braces,
  // lifting and commissioning still start in their own stages.
  const n=batch(g).length
  g.fixed=Array.from({length:n-1},(_,i)=>i);g.bolt=n-1
  sound('lock');lockPoint()
 }
}
function progress(t){
 acTask?.tick(t)
 if(!hold)return
 const elapsed=clamp((t-hold.t)/hold.length,0,1)
 // A slow frame must not hide an entire lift, seat or return.
 const v=hold.hook?Math.min(elapsed,(hold.lastPose??0)+.1):elapsed
 if(hold.hook){
  if(v>=hookSeat&&(hold.lastPose??0)<hookSeat)sound('lock')
  hold.lastPose=v
 }
 if($('progress'))$('progress').style.width=v*100+'%'
 if(hold.crimp){crimpMotion(ui,v);if(v>=1)finish();return}
 if(hold.label){
  const hook=hold.hook&&hookPose(v)
  if(hook)setHookIcon(hook.icon)
  const verb=hook?hook.verb:v>=.52&&(hold.auto||owned('drive'))?'Sitzt fest':fasteningMotion(hold.kind,v).verb
  if(verb!==sourceText(hold.label))hold.label.textContent=verb
 }
 w.update(v,hold.allHooks)
 if(hold.prep||hold.access||hold.plug){if(v>=1)finish();return}
 if(v>=(hold.lift?1:.7)&&(hold.lift||hold.auto||owned('drive')&&!byBand(g.plan)))finish()
 else if(v>=1){stop();fail('fix','Zu fest. Lass im grünen Bereich los.')}
}
function review(){
 if(!g.planning||!g.readyAC||g.loc==null||g.phase!=='wire'||!w.loom)return
 const lengths=w.loom.lengths()
 if(!Number.isFinite(lengths.total)||!lengths.complete)return tell('Bitte prüfe die Leitungswege.')
 const q=quote(g.plan,g.dev,lengths)
 if(!q)return tell('Bitte prüfe die Mengen und die Gerätewahl.')
 storeDesign()
 g.offer=q;phase('order',true)
}
function checkout(){
 if(!bothMicros(g))return tell('Bitte jedem Mikrowechselrichter mindestens ein Modul zuordnen.')
 const receipt=pay(g)
 if(!receipt)return
 const p=g.plan
 g=init(p)
 clearTimeout(tm);notice.textContent=''
 Object.assign(g,{receipt,arrival:0,openTarget:0,opening:0,pace:1,delay:false})
 sound('stamp');phase('dispatch',true)
}
// Keep a short close-up of the leads, then fit all four trays before
// enabling installation. Buttons and Enter cannot skip the return flight.
let shipmentReview=null
const reviewingDelivery=()=>shipmentReview?.owner===g&&g.opening===4
function inspectManually(e){
 if(!shipmentReview||shipmentReview.owner!==g||e.target.id!=='world')return
 shipmentReview=null
 if(g.opening===4)render()
}
for(const name of ['pointerdown','wheel'])addEventListener(name,inspectManually,{capture:true,passive:true})
function shipTick(dt,renderDue=true){
 if(g.delay||dt<=0)return
 const t=g.arrival,n=g.openTarget,opening=g.opening
 if(reviewingDelivery()){
  shipmentReview.seconds-=dt
  if(shipmentReview.seconds<=.76&&g.freightView===4){
   g.freightView=0;g.freightRow=-1
   w.recenter();render();checkpoint()
  }
  if(shipmentReview.seconds<=0){shipmentReview=null;render()}
 }
 if(t>=1&&opening>=n)return
 if(t<1){
  g.arrival=Math.min(1,t+dt*(g.pace||1)/w.shipmentSeconds)
  const bar=$('arrivalBar')
  if(bar)bar.style.width=(g.arrival*100)+'%'
  const label=$('arrivalText'),title=studioUI.unloading(g.arrival)
  if(label&&sourceText(label)!==title)label.textContent=title
 }else g.opening=Math.min(n,opening+dt/(n===1?2.9:1.75))
 // Always advance simulation and checkpoint boundaries. Compute the pose only
 // for a drawn frame or the endpoint that enables the next action.
 if(renderDue||(t<1&&g.arrival===1)||(opening<n&&g.opening>=n))w.shipment(g.arrival,g.opening)
 if(t<1&&g.arrival===1)sound('brake')
 if((t<1&&g.arrival>=1)||(opening<n&&g.opening>=n)){render();checkpoint()}
 else if(Math.floor(g.arrival*8)!==Math.floor(t*8))checkpoint()
}
function takeFromPlan(reveal=false){
 const b=g.plan.design
 if(!b||g.receipt?.model!==b.dev)return false
 g.dev=b.dev
 g.loc=b.loc;g.custom=b.custom&&{...b.custom};g.assemblyDevice=true
 attachInfo(g,saveWires(b))
 g.cables=Array(g.plan.count).fill(null);g.readyAC=false;g.loosePort=null;g.branchPort=null
 phase('unitFix',true,reveal);return true
}
function advanceBench(action){
 if(!doBench(g,action))return
 sound('lock')
 if(g.bench.phase===6){
  phase('wire',true)
  const lead=nextLead(g)
  tell(lead?.branch&&!lead.prepared&&g.receipt?.lengths?.junctions?.length?
   'Leitungen vorbereitet. Zuerst das Y-Paar am Modulfeld einsetzen.':'Alle Kabelenden sind vorbereitet. Jetzt am Gerät anschließen.',true)
 }else{render();checkpoint()}
}

function retrofitting(){
 return g?.phase==='operation'&&!!(g.retrofitScreen||g.retrofit?.order)
}
let retrofitFocus=''
function refreshPanelPreview(){
 const latest=g?.retrofitScreen==='done'&&g.retrofit?.history?.at(-1)
 const installed=latest&&['swap','pack','parallel','panel','ac'].includes(latest.kind)
 const panel=screen==='play'&&retrofitting()&&ui.querySelector(installed?'.rt-done':'[data-retrofit-screen="shop"],.rt-planner,[data-retrofit-screen="review"]')
 const focus=panel?(g.retrofitPlan||latest?.kind==='panel'?'panels':'equipment'):''
 if(retrofitFocus!==focus){
  if(retrofitFocus==='panels')w.retrofitPreview(null)
  if(retrofitFocus==='equipment')w.retrofitEquipment(null)
  retrofitFocus=focus
 }
 if(!panel)return
 const rect=panel.getBoundingClientRect()
 const top=Math.min(.18,((ui.querySelector('header')?.getBoundingClientRect().bottom||66)+(installed?10:0))/innerHeight)
 const viewport=!installed&&rect.left>innerWidth*.26?[.025,top,rect.left/innerWidth-.02,.97]:
  [.025,top,.975,Math.max(top+.08,rect.top/innerHeight-.015)]
 if(focus==='equipment')w.retrofitEquipment(viewport)
 else if(latest?.kind==='panel'){
  const site=latest.site??latest.slots?.[0]?.site??g.plan.id
  w.retrofitPreview({site,slots:[],completed:true},0,viewport)
 }
 else w.retrofitPreview(g.retrofitPlan,g.retrofitPlan.selected,viewport)
}
wirePanelMap(ui,()=>screen==='play'&&!menuPage&&retrofitting()&&g.retrofitScreen==='plan'?g:null,finished=>{
 refreshPanelPreview()
 if(finished)checkpoint()
})
addEventListener('resize',()=>{if(retrofitFocus)requestAnimationFrame(refreshPanelPreview)})
function updateUpgrade(act,fromAC=false){
 if(screen!=='play'||g.phase!=='operation'||g.demo||g.trial||!g.operation||g.operation.phone||g.operation.fault==='outage')return
 const before=g.retrofit?.order?.phase
 const returnTo=act==='retrofit:back'&&g.retrofitChoice?.id
 const planning=g.retrofitScreen==='plan'
 const packEdit=act.startsWith('retrofit:packs:')
 const scroll=planning||packEdit||act.startsWith('retrofit:qty:')?ui.querySelector('.rt-scroll')?.scrollTop:null
 if(!retrofitAction(g,act,fromAC))return
 if(g.swapLocation)return phase('deviceXY',true)
 const after=g.retrofit?.order?.phase
 if(!before&&after==='unread')sound('stamp')
 if(before==='test'&&!after){
  if(g.result)g.result={...g.result,...assessment(g)}
  monitor.load()
  sound('relay')
 }
 if(before!==after || !retrofitting())w.setPhase(g,'play',true)
 render();checkpoint()
 if(returnTo)ui.querySelector('[data-do="retrofit:offer:'+CSS.escape(returnTo)+'"]')?.focus()
 if(planning&&g.retrofitScreen==='shop')ui.querySelector('[data-rt-plan]')?.focus()
 if(scroll!=null&&g.retrofitScreen===(planning?'plan':packEdit?'review':'shop')){
  const rail=ui.querySelector('.rt-scroll')
  if(rail)rail.scrollTop=scroll
  ui.querySelector('[data-do="'+CSS.escape(act)+'"]')?.focus({preventScroll:true})
 }
}
const upgradeDuration={delivery:12,unpack:2.4,isolate:1.55,remove:1.8,place:2.5,connect:1.6,test:2.15}
const swapDuration={...upgradeDuration,collect:.25,approach:2.9,disconnect:2.2,grid:1.65}
const panelDuration={...upgradeDuration,connect:2.8,test:3}
function runUpgrade(dt){
 const o=g.retrofit?.order
 if(o?.kind==='swap'&&o.phase==='test'&&o.progress>=1)return updateUpgrade('retrofit:next:test:'+o.connected,true)
 if(!o||o.phase==='unread'||o.progress>=1&&o.phase!=='delivery')return
 let seconds=(o.kind==='panel'?panelDuration:o.kind==='swap'?swapDuration:upgradeDuration)[o.phase]
 if(!seconds)return
 if(o.phase==='delivery'&&o.kind==='parallel'&&o.ship==='parcel'&&o.parts?.[1]&&!o.parts[1].pack)seconds+=12
 if(o.kind==='panel'&&o.qty>1&&o.phase==='unpack')seconds+=(o.qty-1)*.28
 if(o.kind==='panel'&&o.phase==='place')seconds=placementDuration(o.qty??o.slots?.length??1,o.site??o.slots?.[0]?.site??g.plan.id)
 o.progress=Math.min(1,(o.progress||0)+Math.max(0,dt)/seconds)
 w.retrofitFrame()
 paintRetrofit(g,ui)
 if(o.progress<1)return
 if(o.phase==='delivery'&&retrofitStep(g,'delivery')){
  sound('brake')
  render()
 }else if(o.phase==='connect')sound('plug')
 else if(o.phase==='unpack')sound('unbox')
 else if(o.phase==='place')sound('seat')
 else if(o.kind==='swap'&&o.phase==='grid')render()
 checkpoint()
}
function route(a){
 if(arrayCut)return endArrayCut()
 let [k,v]=a.split(':'),p=g.plan
 if(k==='materials'||k==='installedList'){
  if(screen!=='play'||menuPage||labIsOpen())return
  try{
   const installed=k==='installedList'
   if(installed&&(!['operation','summary','report'].includes(g.phase)||!installedActions(g)))return
   const first=g.phase==='order'&&g.offer&&!g.receipt
   const upgrade=installed||first?null:currentUpgradeQuote(g)
   if(!installed&&!first&&!upgrade)return tell('Bitte die Auswahl erneut prüfen.')
   saveMaterialList(g,upgrade,installed)
   tell('Materialliste erstellt. PDF für die Anfrage selbst anhängen.',true)
  }catch(error){console.warn('Materialliste',error);tell('Bitte Auswahl und Materialsumme prüfen.')}
  return
 }
 if(k==='retrofit'&&v==='compareQuote'){
  if(screen!=='play'||menuPage||labIsOpen())return
  const quote=currentUpgradeQuote(g)
  try{
   const preview=quoteTest(g,quote,true)
   if(!preview)return tell('Bitte das Angebot erneut prüfen.')
   clearMovement()
   openLab(g,null,null,'',false,false,preview)
  }catch(err){
   console.warn('Anlagenvergleich',err)
   tell('Vergleich nicht verfügbar. Die Anlage und das Budget bleiben unverändert.')
  }
  return
 }
 if(k==='retrofit'&&v==='compare'){
  if(g.retrofitScreen!=='done'||g.retrofit?.order||!g.retrofit?.history?.some(x=>x.kind==='parallel'))return
  updateUpgrade('retrofit:done')
  if(!retrofitting()){clearMovement();openLab(g,config(g),null,'',false,true)}
  return
 }
 if(k==='retrofit'&&v==='optimizer'&&g.retrofitScreen==='shop'&&!g.retrofit?.order&&g.operation?.view==='outside'){
  retrofitAction(g,'retrofit:close')
  g.tigoShop=true
  return monitor.action('monitor','modules')
 }
 if(k==='retrofit')return updateUpgrade(a)
 if(g.swapLocation&&g.phase==='deviceXY'&&(k==='useXY'||k==='backPlace')){
  const apply=k==='useXY'
  if(apply&&(g.scanFace||w.atelier.fieldIssue()))return void sound('reject')
  const issue=finishSwapEdit(g,apply)
  if(apply)sound(issue?'reject':'seat')
  phase('operation',true)
  if(issue)tell(issue)
  return
 }
 if(retrofitting()&&!menuPage&&!['home','sound','zoom','pause','help','close'].includes(k))return
 if(k==='scenery'&&g.phase==='operation'){
  if(!g.operation.monthRun&&beginScenery(g))phase('scenery',true)
  return
 }
 if((k==='finishPlot'||k==='cancelPlot')&&g.phase==='scenery'&&g.plotReturn==='operation'){
  const apply=k==='finishPlot'
  if(!finishScenery(g,apply))return tell(w.atelier.plotIssue()||'Position der Objekte prüfen.')
  monitor.load()
  phase('operation',true)
  if(apply)tell('Umgebung übernommen. Die neuen Schatten zählen ab jetzt.',true)
  return
 }
 if(k==='labor'){
  clearMovement()
  if(screen==='home')openLab()
  else if(g.built?.length&&g.built.every(Boolean)){
   checkpoint()
   openLab(g,config(g))
  }
  return
 }
 if(k==='finishArray'){
  if(screen!=='play'||menuPage||!canFinishArray(g))return
  stop()
  const reveal={hooks:pendingRoofHooks(g)}
  finishArray(g)
  sound('lock')
  if(!useDesign(reveal))phase('device',true,reveal)
  return
 }
 if(hold&&k!=='pause'&&k!=='home'&&k!=='help')return
 if(photo.actions(k,v)||workshop.controls(k,v))return
 switch(k){
  case 'room':case 'monitor':case 'appliance':case 'service':case 'tigo':
   if(k==='monitor'&&v==='exit'){
    if(g.demo)home()
    else phase('summary',true)
   }else{
    monitor.action(k,v,k==='tigo'?a:undefined)
    if(k==='tigo'&&v==='close'&&g.tigoShop){
     delete g.tigoShop
     return updateUpgrade('retrofit:open')
    }
   }
   break
  case 'house':if(screen==='plan')chooseBuilding(v);break
  case 'houseStudio':designHome(p);break
  case 'planConnection':planConnection();break
  case 'quickStart':if(screen==='plan'&&!g.specs&&!p.career)route('launch');break
  case 'undoShape':case 'resetShape':{
   if(screen!=='plan'||g.specs)return
   if(k==='undoShape'){if(!undoShape(p))return}
   else{
    const issue=changeShape(p,'reset',null,g.adjusting)
    if(issue)return showShapeWarning(issue)
   }
   showShapeWarning('')
   w.setPhase(g,'plan',true);render()
   ui.querySelector('[data-do="'+k+'"]')?.focus({preventScroll:true});break
  }
  case 'inside':if(g.phase==='place'&&indoors(v)&&w.atelier.faces[v]){
   g.scanFace=g.orbitEdit=g.detailUnit=false;g.studyPrevious=null
   w.atelier.chooseFace(v);phase('deviceXY',true)
  }break
  case 'specs':case 'toHouse':case 'streetView':
   if(screen!=='plan')return
   if(k==='streetView')g.wide=!g.wide
   else g.specs=k==='specs'
   w.setPhase(g,'plan',true);render();break
  case 'street':
   p.street=!p.street;g.recreate=true
   if(screen==='plan'){w.setPhase(g,'plan',true);render()}
   else phase(g.phase,true)
   break
  case 'pay':checkout();break
  case 'readDispatch':if(g.phase==='dispatch'&&g.receipt){g.dispatchRead=true;phase('delivery',true)}break
  case 'backToWires':if(g.phase==='order'){g.offer=null;phase('wire',true)}break
  case 'freeze':g.delay=!g.delay;render();checkpoint();break
  case 'rate':g.pace=({1:2,2:4,4:1})[g.pace]||1;render();checkpoint();break
  case 'arrived':case 'replay':
   if(g.phase!=='delivery'||g.openTarget)return
   if(k==='arrived'&&g.arrival<1)sound('brake')
   g.arrival=k==='replay'?0:1;g.delay=false;g.freightView=0;g.freightRow=-1
   w.recenter();w.shipment(g.arrival,0);render();checkpoint();break
  case 'parcel':case 'goods':{
   if(g.phase!=='delivery'||g.arrival!==1||!Number.isInteger(+v))return
   const rows=ui.querySelector('.parcelRows'),scroll=rows?.scrollTop||0
   if(k==='parcel'){
    if(+v<0||+v>4)return
    g.freightView=+v;g.freightRow=-1
   }else{
    const item=g.receipt.items[+v]
    if(!item||item.group+1>g.opening)return
    g.freightView=item.group+1;g.freightRow=g.freightRow===+v?-1:+v
   }
   shipmentReview=null
   w.recenter();render()
   if(k==='goods')ui.querySelector('.parcelRows').scrollTop=scroll
   checkpoint();break
  }
  case 'unbox':
   if(g.phase==='delivery'&&g.arrival===1&&g.opening===g.openTarget&&g.opening<4){
    g.freightView=++g.openTarget;g.freightRow=-1
    shipmentReview=g.openTarget===4?{owner:g,seconds:1.48}:null
    w.recenter();sound('unbox');render();checkpoint()
   }
   break
  case 'secure':if(g.phase==='delivery'&&g.opening===4&&!reviewingDelivery())phase('safety',true);break
  case 'fitDevice':if(g.phase==='unitFix'){
   sound('seat')
   g.bench=newBench(g.receipt)
   phase(g.bench?'cableBench':'wire',true)
  }break
  case 'bench':if(v!=='crimp')advanceBench(v);break
  case 'branchLead':if(prepareBranch(g,+v)){
   sound('plug');phase('wire',true)
   tell(branchName(v)+' eingesetzt.',true)
  }break
  case 'attachLead':if(routeLead(g))phase('wire',true);break
 case 'trial':startTrial();break
 case 'endTrial':closeMenu();endTrial();break
 case 'home':home(0,menuPage==='pause'&&!storage);break
 case 'career':career();break
 case 'solarpark':solarpark();break
 case 'next':case 'prev':home(k==='prev'?-1:1);break
 case 'free':planner(SITES[preview].id);break
 case 'job':if(idx(v)>=0&&idx(v)<=profile.completed)planner(v,true);break
 case 'launch':if(!capacity(p)&&!ready(p))return
 if(!p.career&&p.flow&&!p.houseDesign&&!g.adjusting)ensureHouseDesign(p)
 if(fitHouse(p))return
 if(g.adjusting){startGame();return}
 staged={...p};if(data.ongoing[status()]?.plan?.id!=='park'&&data.ongoing[status()]&&!data.ongoing[status()].result)sheet('replace');else startGame();break
 case 'begin':case 'retry':startGame();break
 case 'saves':openSaves(v);break
 case 'retrySave':case 'exportNow':saveRecovery(k);break
 case 'exportSlot':case 'importSlot':case 'acceptFile':fileAction(k,+v);break
 case 'saveSlot':case 'loadSlot':case 'overwrite':case 'readSlot':case 'renameSlot':case 'setSlotName':saveAction(k,+v);break
 case 'resume':resumeGame(v,data.ongoing[v]);break
 case 'close':closeMenu();staged=null;break
 case 'help':case 'shop':case 'medals':case 'pause':sheet(k);break
 case 'labTrial':
  if(menuPage==='shop'&&labUnlocked(profile,v))openLab(null,null,null,'',false,false,null,v)
  break
 case 'buy':{
  const pass=labPass(v)
  if(!buy(profile,v)){sound('reject');break}
  const saved=save()
  if(pass&&!saved){
   profile.wallet+=pass.price
   profile.owned.pop()
   sound('reject')
   tell('Freischaltung nicht gespeichert. Deine Münzen bleiben erhalten.')
   break
  }
  if(pass)syncLabAccess(profile)
  sound('unlock');render();sheet('shop');tell('Freigeschaltet: '+(pass||GOODS.find(x=>x.id===v)).name,true)
  break
 }
 case 'sound':toggleEffectsMute();if(!data.muted)sound('tap');break
 case 'zoom':(document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen()).catch(()=>tell('Vollbild hier nicht verfügbar.'));break
 case 'walk':case 'outwalk':w.walk();render();break
 case 'alignView':w.toggleAlignView();render();break
 case 'recenter':w.recenter();render();break
 case 'replan':if(!p.career){if(g.pick!=null||g.built.some(Boolean))sheet('rebuild');else startGame()}break
 case 'rebuild':if(!p.career)startGame();break
 case 'measure':
  if(g.receipt)return
  if(!canMount(p.houseType,p.id))setHouse(p,houseAt(p.id))
  p.budget=clamp(p.budget??50000,0,50000)
  setMode('plan');g=init(p);g.specs=true;g.adjusting=true;g.phase='plan'
  w.setPhase(g,'plan',true);render();break
 case 'edit':case 'undo':case 'rotate':case 'plus':case 'minus':case 'snapmode':case 'join':case 'shift':
  if(g.phase==='layout')changeLayout(k,v);break
 case 'confirmPlan':if(ready(p)){g.history=[];startTrial()}else tell(problems(p).msg||'Bitte Maße prüfen.');break
 case 'safe':if(g.phase==='safety')phase(raised(p)?'access':'slot');break
 case 'ascend':if(g.phase==='ladder'&&g.ladder===3)phase('climb');break
 case 'choose':{
  if(!isFix(g.phase)||g.bolt==null)return
  let q=batch(g)[g.bolt]
  if(v!==q.kind)return fail('fix',q.kind==='mid'?'Die Mittelklemme umfasst beide Rahmen.':'Außen liegt nur ein Rahmen auf der Schiene. Nimm die Endklemme.')
  clearTimeout(tm);notice.textContent='';g.fitting=v;sound('lock');phase(g.phase,true);break
 }
 case 'unbolt':g.bolt=null;g.fitting=null;phase(g.phase,true);break
 case 'defer':if(isFix(g.phase)&&!batch(g).length)placePanel();break
 case 'unsafe':fail('safety','Zuerst den Bereich sichern und vom Team prüfen lassen.');break
 case 'spot':pickDot(v);break
 case 'up':case 'down':if(g.phase==='climb')step(k==='up'?1:-1);break
 case 'slot':g.pick=null;phase('slot');break
 case 'panel':if(owned(v)&&fits(mod(v))){g.pickModel=v;p.layout[g.pick].model=v;phase('rack')}break
 case 'mount':{
  if(v!==toolFor(p))return fail('fix','Prüfe die Aufnahme für '+site(p.id).name+': '+mount(p).name+'.')
  g.tool=v;sound('lock')
  if(byBack(p))beginAssembly('fix')
  else if(ballast(p)||p.id==='pitch'&&!g.railReady[g.pick]){
   g.prep={step:0,focus:true};phase('install',true)
  }else phase('lift')
  break
 }
 case 'assist':assist();break
 case 'detail':if(g.phase==='install'){g.prep.focus=!g.prep.focus;phase('install',true)}break
 case 'nudge':nudge(+v);break
 case 'snap':if(owned('laser')){g.dx=0;g.dy=0;refreshOffset();w.update(0);checkpoint()}break
 case 'align':if(!aligned())return fail('fix','Noch nicht mittig. Bringe X und Y näher an 0.');sound('lock')
 if(p.id==='wall')beginAssembly('wallAnchor')
 else if(p.id==='balcony'&&byBack(p))beginAssembly('balconyBase')
 else if(byBack(p)||g.legacyBack)placePanel()
 else beginAssembly('fix')
 break
 case 'commitCable':if(g.phase==='route'&&g.lineMeters!=null&&((g.pendingPort&&g.activeCable!=null)||isAC(g)))lockCable();break
 case 'disconnect':g.wireUndo=null;g.cables[+v]=null;g.readyAC=false;phase('wire',true);break
 case 'rewire':
  g.moveFrom=snapshotDevice(g)
  if(g.loc!==3)g.custom=fixedAnchor(p,w.atelier.faces,g.loc,device(g.dev))
  g.wireUndo=null;g.loc=null;g.activeCable=null;phase('place');break
 case 'restoreDevice':
  if(g.moveFrom){attachInfo(g,g.moveFrom);g.moveFrom=null;phase('wire',true)}
  break
 case 'modify':if(!p.career)sheet(k);break
 case 'editWires':
  if(p.career)return
  if(g.receipt){closeMenu();startGame();startTrial();return}
  delete g.gridApprovedFor
  closeMenu();g.result=null;g.ac=false;g.checked=false;g.readyAC=g.cables.every(Boolean);phase('wire',true);break
 case 'devices':g.dev=null;phase('device');break
 case 'dev':if(supports(p,device(v))){
  if(g.dev!==v){delete g.gridApprovedFor;g.smartPage=0;g.ac=false}
  g.dev=v
  resetMeter(p,v)
  resetIncompatibleInputs(g)
  g.cables=g.cables.map(c=>c>device(v).ports?null:c);g.readyAC=g.cables.every(Boolean)
  phase('place')
 }break
 case 'unpick':g.activeCable=null;phase('wire');break
 case 'day':phase('day');break
 case 'demo':if(screen==='home')previewDay();break
 case 'solar':if(g.phase==='day')sunView.action(g,v);break
 case 'app':app();break
 case 'summary':phase('summary');break
 case 'report':phase('report');break
 case 'park':
  if(p.id==='park'&&parkUnlocked(profile)&&g.result?.ok&&restorePark(profile,g))phase('park',true)
  break
 case 'park-tab':case 'park-fold':case 'park-batch':case 'park-view':{
  if(g.phase!=='park'||!g.farm)return
  if(k==='park-tab')g.parkTab=g.parkTab?0:1
  if(k==='park-fold')g.parkFold=!g.parkFold
  if(k==='park-batch')g.parkBatch=({1:10,10:100,100:1000})[g.parkBatch||1]||1
  if(k==='park-view'){g.parkView=((g.parkView||0)+1)%3;phase('park',true)}
  else {render();checkpoint()}
  break}
 case 'park-1':case 'park-2':case 'park-3':case 'park-4':case 'park-5':case 'park-6':{
  if(g.phase!=='park'||p.id!=='park'||!g.farm)return
  const option=Number(k.slice(-1)),months=option===6?12-g.farm.month:1
  let ok=true
  for(let m=0;m<months;++m){
   if(!managePark(profile,g,option===6?1:option,option===2||option===4||option===5?g.parkBatch||1:1)){
    ok=false;break
   }
  }
  if(!ok)tell('Abrechnung oder Ausbau nicht möglich. Prüfe dein Parkguthaben.')
  else if(option!==1&&option!==6)sound('lock')
  phase('park',false)
  break}
 case 'wrong':tell('Das behebt die Ursache nicht. Prüfe den Befund.');break
 case 'resolve':if(p.career&&!profile.fixed.includes(g.fault))profile.fixed.push(g.fault)
 tell(faults[g.fault][4],true);sound('lock')
 case 'noRepair':g.fault=null;app();break
 }
}
wireRoomEditor(ui,()=>screen==='play'&&g?.phase==='operation'&&!g.operation?.phone&&!menuPage&&!labIsOpen()&&!settingsOpen()?g.operation:null,(key,value)=>monitor.action('room',key,value))
for(const container of [ui,overlay]){
 container.addEventListener('click',e=>{
 const map=eventControl(e,'[data-room-floor]')
 if(map&&g.phase==='operation'){
  const pos=map.createSVGPoint()
  pos.x=e.clientX;pos.y=e.clientY
  const p=pos.matrixTransform(map.getScreenCTM().inverse())
  const {width,height}=map.viewBox.baseVal
  return monitor.action('room','drop',{x:p.x-width/2,z:p.y-height/2})
 }
 let a=eventControl(e,'[data-do]')?.dataset.do
 if(!a)return
 if(a==='hold'){if(!e.detail){beginHold();if(hold)hold.auto=true}return}
 route(a)})
}
overlay.addEventListener('focusin',e=>{
 if(e.target.classList?.contains('slotName'))eventControl(e,'.saveRow')?.scrollIntoView({block:'nearest'})
})
ui.addEventListener('change',e=>{
 if(e.target.id==='quickSlot')return quickLoad(e.target)
 if(g.phase==='operation'&&e.target.dataset.home)return monitor.action('room',e.target.dataset.home,e.target.value)
 if(g.phase==='operation'&&e.target.dataset.run==='speed')return monitor.action('monitor','speed',Number(e.target.value))
 if(e.target.dataset.order==='accept'&&g.phase==='order'){
  g.offer.checked=e.target.checked;ui.querySelector('[data-do="pay"]').disabled=!g.offer.checked||g.offer.left<0
  checkpoint();return
 }
 if(g.phase==='photo'){photo.change(e.target);checkpoint();return}
 if(g.phase==='day')return sunView.change(g,e.target)
 workshop.change(e.target)
 if(e.target.dataset.param)adjust(e.target)
 if(e.target.dataset.pos&&g.phase==='layout')exactPosition(e.target)
 if(e.target.dataset.ui==='piece')changeLayout('piece',e.target.value)
})
ui.addEventListener('input',e=>{
 if(screen==='plan'&&eventControl(e,'.houseEditor')&&e.target.type==='number'&&e.target.validity.valid){
  const preview={...g.plan}
  updateShape(preview,e.target.dataset.param,e.target.valueAsNumber)
  syncShape(eventControl(e,'.houseEditor'),preview,true);return
 }
 if(screen==='plan'&&e.target.dataset.param==='budget'){
  g.plan.budget=clamp(e.target.valueAsNumber,0,50000)
  $('budgetReadout').textContent=num(g.plan.budget)+' €';return
 }
 if(g.phase==='photo'){photo.change(e.target);return}
 if(g.phase==='day'&&e.target.id==='sunseek')return sunView.seek(e.target)
 workshop.input(e.target)
 if(e.target.dataset.ui!=='route')return
 g.routeX=Number(e.target.value);$('trackX').textContent=num(g.routeX,2)+' m'
 w.updateRoute();checkpoint()
})
// Some touch browsers suppress the click following a finger drag. Complete a short
// tap once, leaving the normal scrolling, long press and keyboard paths alone.
let planTap=null
ui.addEventListener('touchstart',e=>{
 const button=eventControl(e,'button[data-do],button[data-hd]')
 planTap=button&&!button.disabled&&e.touches.length===1&&['plan','layout','route','deviceXY','scenery','wirePlan','photo','operation','delivery','align','unitFix'].includes(g.phase)?{button,t:e.touches[0],start:performance.now()}:null
},{passive:true})
ui.addEventListener('touchcancel',()=>planTap=null)
ui.addEventListener('touchend',e=>{
 const b=planTap;planTap=null
 if(!b||!e.cancelable||e.touches.length||performance.now()-b.start>480)return
 const t=e.changedTouches[0]
 if(!t||b.t.identifier!==t.identifier||Math.hypot(t.clientX-b.t.clientX,t.clientY-b.t.clientY)>9)return
 if(b.button===eventControl(e,'button[data-do],button[data-hd]')){e.preventDefault();b.button.click()}
},{passive:false})
ui.addEventListener('pointerdown',e=>{
 let b=eventControl(e,'button[data-do]'),k=b?.dataset.do
 if(!k||b.disabled)return
 if(k==='hold'||k.startsWith('walkkey:')){b.setPointerCapture(e.pointerId);if(k==='hold')beginHold();else w.keys[k.split(':')[1]]=true}
})
function clearMovement(){for(let k in w.keys)w.keys[k]=false}
const gameSettings=bindSettings({
 pause(){
  clearMovement();planTap=null
  if(hold&&!hold.auto)stop()
  acTask?.tick(performance.now())
 },
 resume(elapsed){
  if(hold)hold.t+=elapsed
  prevTime=performance.now()
 },
 preview:()=>sound('tap')
})
addEventListener('pointerup',e=>{if(e.target.closest?.('[data-do="hold"]'))release();if(w.walkActive)clearMovement();if(['align','layout','deviceXY','route','scenery'].includes(g?.phase))checkpoint()})
addEventListener('pointercancel',()=>{stop();clearMovement()})
addEventListener('blur',()=>{clearMovement();stop()})
addEventListener('keydown',e=>{
 if(e.target.closest?.('[data-settings-open]')&&['Space','Enter','NumpadEnter'].includes(e.code))return
 if(arrayCut){
  if(['KeyX','Space','KeyE','Enter','Escape'].includes(e.code)){
   e.preventDefault()
   if(!e.repeat)endArrayCut()
  }
  return
 }
 if(e.target.classList?.contains('slotName')&&!e.isComposing){
  if(e.key==='Escape'){e.preventDefault();e.target.blur();return}
  if(e.key==='Enter'&&e.target.dataset.slotEnter&&!e.repeat){e.preventDefault();route(e.target.dataset.slotEnter)}
  return
 }
 if(houseStudio)return houseStudio.key(e)
 if(labIsOpen())return
 if(g?.phase==='photo'&&e.code==='Escape'){route('leavePhoto');return}
 if(screen==='plan'&&g?.phase==='plan'&&!g.specs&&!menuPage&&!e.target.matches('input,select,textarea')&&
    (e.ctrlKey||e.metaKey)&&e.code==='KeyZ'&&!e.shiftKey&&canUndoShape(g.plan)){
  e.preventDefault();route('undoShape');return
 }
 if(!g||phone||['INPUT','SELECT'].includes(e.target.tagName)||e.ctrlKey||e.altKey||e.metaKey)return
 let key=e.code
 if(!menuPage&&acTask?.key(e))return
 if(!menuPage&&retrofitting()){
  if(key==='Escape'&&!g.retrofit?.order)route(['review','plan'].includes(g.retrofitScreen)?'retrofit:back':'retrofit:close')
  if(g.retrofitScreen==='plan'){
   if(key.startsWith('Arrow')){e.preventDefault();route('retrofit:move:'+key.slice(5).toLowerCase())}
   if(/^Digit[1-8]$/.test(key))route('retrofit:panel:'+(Number(key.at(-1))-1))
  }
  return
 }
 if(!menuPage&&key==='KeyB'&&!e.repeat&&ui.querySelector('[data-retrofit-open]:enabled')){route('retrofit:open');return}
 if(key==='Escape'){
 if(menuPage){closeMenu();return}
 if(w.walkActive){route('walk');return}
 if(g.phase==='day'){g.demo?home():phase('summary');return}
 if(g.phase==='scenery'&&g.plotReturn==='operation'){route('cancelPlot');return}
 if(g.phase==='deviceXY'&&g.swapLocation){route('backPlace');return}
 if(g.phase==='operation'&&g.operation.view==='modules'){route('tigo:close');return}
 if(g.phase==='operation'&&g.operation.eventOpen){route('monitor:closePhone');return}
 if(g.phase==='operation'&&g.operation.monthRun&&!g.operation.phone){route('monitor:stopMonth');return}
  if(g.phase==='operation'){route(g.operation.phone?'monitor:closePhone':'monitor:exit');return}
  if(g.phase==='report'){phase('summary');return}
 if(screen==='play'||screen==='home'){
  if(!e.repeat&&!e.defaultPrevented&&!document.querySelector('dialog[open]')&&
     !('showPopover' in HTMLElement.prototype&&document.querySelector('[popover]:popover-open'))){
   e.preventDefault();gameSettings.open()
  }
 }else home()
 return}
 if(menuPage)return
 if(screen==='play'&&(key==='KeyX'||e.key?.toLowerCase()==='x')&&canFinishArray(g)){
  e.preventDefault()
  if(!e.repeat&&!e.target.isContentEditable)route('finishArray')
  return
 }
 if(w.walkActive){w.keys[key]=true;return}
 if(screen==='home'&&['ArrowLeft','ArrowRight'].includes(key)){route(key==='ArrowLeft'?'prev':'next');return}
 if(screen!=='play')return
 if(g.phase==='delivery'&&g.arrival===1){
  if(/^Digit[0-4]$/.test(key)||key==='KeyV'||key==='KeyF'){
   e.preventDefault()
   if(!e.repeat)route('parcel:'+(key==='KeyF'?g.freightView??g.openTarget:key==='KeyV'?0:key.at(-1)))
   return
  }
 }
 if(key==='KeyF'&&!e.repeat&&ui.querySelector('[data-do="recenter"]')){
  e.preventDefault();route('recenter');return
 }
 if(g.phase==='day'&&key==='Space'&&!e.repeat&&e.target.tagName!=='BUTTON'){e.preventDefault();sunView.action(g,'play');return}
 if(g.phase==='operation'&&key==='Space'&&!g.operation.phone&&!e.repeat&&e.target.tagName!=='BUTTON'){e.preventDefault();monitor.action('monitor','play');return}
 if(g.phase==='cableBench'&&/^Digit[123]$/.test(key)){
  if(!e.repeat)route('bench:'+['4','6','10'][Number(key.at(-1))-1]);return
 }
 if(g.phase==='ladder'&&g.ladder===1&&['KeyW','ArrowUp'].includes(key)){
  e.preventDefault();if(!e.repeat)pickDot('2');return
 }
 if(g.phase==='climb'&&['KeyW','KeyS','ArrowUp','ArrowDown'].includes(key)){if(!e.repeat)step(['KeyW','ArrowUp'].includes(key)?1:-1);return}
 let i=['ArrowLeft','ArrowUp','ArrowDown','ArrowRight'].indexOf(key)
 if(g.phase==='layout'&&i>=0){e.preventDefault();changeLayout('shift',i);return}
 if(g.phase==='scenery'&&i>=0){e.preventDefault();route('objShift:'+i);return}
 if(g.phase==='deviceXY'&&i>=0){e.preventDefault();route('dshift:'+i);return}
 if(g.phase==='align'&&i>=0){e.preventDefault();nudge(i);return}
 if(e.repeat)return
 if(g.phase==='wire'&&g.assemblyDevice&&g.loosePort&&/^(Digit|Numpad)[1-4]$/.test(key)){
  // The number on the case is local to the highlighted unit.
  return pickDot(portFromKey(g,Number(key.at(-1))))
 }
 if(key.startsWith('Digit')&&(isFix(g.phase)||['slot','access','ladder','install','wire','place'].includes(g.phase)))pickDot(key.at(-1))
 if(key==='KeyE'){
 e.preventDefault()
 if($('progress'))beginHold()
 else ui.querySelector('button.main:not(:disabled)')?.click()
 }
})
addEventListener('keyup',e=>{w.keys[e.code]=false;if(e.code==='KeyE')release()})
// The lazy 3D world rebuilds its panel labels during resize.
addEventListener('resize',()=>{
 if(g?.phase==='day')requestAnimationFrame(()=>{if(g?.phase==='day')sunView.paint()})
})
document.addEventListener('fullscreenchange',()=>{if(g)render()})
document.addEventListener('visibilitychange',()=>{if(document.hidden){stop();clearMovement();checkpoint()}})
addEventListener('pagehide',()=>checkpoint())
const tick=ms=>{
 if(!document.hidden&&!labIsOpen()&&!settingsOpen()){
  progress(ms)
  const dt=(ms-prevTime)/1000
  if(!menuPage){
   tickArrayCut(dt)
   if(g.phase==='delivery')shipTick(Math.min(.25,dt))
   if(g.phase==='day')sunView.tick(Math.min(.5,dt))
   if(retrofitting())runUpgrade(Math.min(.25,dt))
   else if(g.phase==='operation')monitor.tick(Math.min(.5,dt))
  }
  w.draw(Math.min(.32,Math.max(0,dt)))
 }
 prevTime=ms;requestAnimationFrame(tick)
}
let prevTime=0
w.ready.then(()=>{
 home();w.draw(.016);$('loading').remove();requestAnimationFrame(tick);labHandoff()
 if(!storage)tell('Speichern gesperrt. Fortschritt bleibt nur hier geöffnet.')
 else if(priorBonus)tell(num(priorBonus)+' Bonusmünzen für deine bisherigen Erfolge',true)
}).catch(e=>{console.error(e);$('loading').textContent='Fehler beim Laden der 3D-Welt. '+e.message})
