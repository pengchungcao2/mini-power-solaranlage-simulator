import {upgradeReturn} from './lab-upgrade.js'
import {generate,runDay,netBill} from './lab-energy.js'
import {newRig,homeRig,labSpeeds as speeds} from './lab-project.js'
import {commercialStorage,lockedStorage,storageHint,passForModel} from './lab-home-catalog.js'
import {projectFor} from './lab-variation.js'
import {detailsOf} from './lab-offers.js'
import {resolveScenario} from './lab-fleet.js'
import {packMenu,withPack} from './lab-expansion.js'
import {frameReader} from './lab-playback.js'
import {makeEV} from './ev-charge.js'
import {operationYear} from './operation.js'
import {weatherOptions} from './weather-scenarios.js'
import {observedWeatherFor} from './lab-weather.js'
import {CITIES} from './energy.js'
import {operatingSimulator} from './lab-operation.js'
import {acApprovals,liveRating} from './lab-ac.js'
import {comparisonInput} from './bank-spec.js'
import {attachLiveLoads,liveLoadSlices} from './lab-live-loads.js'

const dayMs=86400000
const clamp=(v,lo,hi)=>Math.min(hi,Math.max(lo,v))
const ordinal=(year,month,date)=>(Date.UTC(year,month,date)-Date.UTC(year,0,1))/dayMs
const febEnd=year=>new Date(Date.UTC(year,2,0)).getUTCDate()
// Use civil UTC dates throughout. A jump counts forward from the visible
// date, including February 29 and clamping a missing day to month end.
function nextDate(stamp,span){
 if([1,3,5,7].includes(span))return stamp+span*dayMs
 const d=new Date(stamp),y=d.getUTCFullYear(),m=d.getUTCMonth()+(span==='month'?1:12)
 return Date.UTC(y,m,Math.min(d.getUTCDate(),new Date(Date.UTC(y,m+1,0)).getUTCDate()))
}
function origin(p,game){
 const o=game?.operation
 // Operation's usual start date is 1 June. Its older saves store the
 // elapsed days and month/day but no civil year.
 const year=o?operationYear(o):p.cursor?.year??2027
 const month=o?.month??0,date=o?.date??(p.cursor?.day??165)+1
 const start=Date.UTC(year,month,date),when=new Date(start)
 const m=when.getUTCMonth(),d=when.getUTCDate(),y=when.getUTCFullYear()
 const end=Date.UTC(y+1,m,m===1?Math.min(d,febEnd(y+1)):d)
 return {start,yearDays:(end-start)/dayMs,minute:clamp(Math.floor(o?.minute??(p.cursor?.step??144)*5),0,1439)}
}
function calendar(start,offset){
 const time=new Date(start+offset*dayMs)
 const year=time.getUTCFullYear(),m=time.getUTCMonth(),date=time.getUTCDate()
 // The existing weather and meter datasets have 365 daily rows. Retain
 // the civil leap day and reuse February 28's profile for that one date.
 return {year,month:m+1,date,day:ordinal(year,m,date),weekday:(time.getUTCDay()+6)%7,
  profile:ordinal(2023,m,m===1?Math.min(date,28):date)}
}

// Timestamp-local frames are cheap. Retain just one detailed day and the
// balances at each midnight, so a year jump need not retain 105,120 frames.
function simulator(p,rig,weather,start,initial){
 const slices=liveLoadSlices(p,start.minute)
 const read=frameReader(p,slices?1:5),ev=makeEV(p.ev,p.chargeWindow)
 const car=ev?{...ev,rate:p.ev.mode==='cheap'?p.ev.cheapRate:p.rate}:null
 const capacity=rig.cap||0,reserve=capacity-rig.usable
 const seed=clamp(Number.isFinite(initial)?initial:reserve,0,capacity)
 const floor=Math.min(seed,reserve),energy=seed-floor
 // Keep the actual initial kWh, even after a larger stack raises its reserve.
 // The missing reserve must be filled from PV before it can serve the home.
 const dayRig=seed<reserve?{...rig,reserveGap:reserve-seed}:rig
 const refill=dayRig.reserveGap??0,auxFloor=rig.aux&&refill?refill*rig.aux.cap/capacity:0
 const first={stored:energy,aux:rig.usable?energy*(rig.aux?.usable??0)/rig.usable:0,
  car:car?.initial??0,pv:0,euros:0,grid:0,feed:0,used:0,load:0,bill:0}
 const openings=[first]
 let last=-1,frames=[]
 function simulate(index,detail){
  const c=calendar(start.start,index),from=index===0?start.minute:0,b= openings[index]
  const day={...weather.series[c.profile],d:c.weekday,date:c.date,slices}
  const r=runDay(p,dayRig,day,b.stored,detail,b.aux,car,b.car,index,from),e=r.e
  openings[index+1]={stored:r.end,aux:r.secondary,car:e.evEnd??0,
   pv:b.pv+e.solar-e.derate-e.wire-e.clipped-e.converter,euros:b.euros+e.euros,
   grid:b.grid+e.grid,feed:b.feed+e.feed,load:b.load+e.load,used:b.used+e.direct+e.out,bill:b.bill+netBill(e,p)}
  if(!detail)return
  last=index;frames=[]
  let state=b
  const firstStep=slices?slices.findIndex(s=>s.begin===from):Math.floor(from/5)
  for(const [j,x] of r.data.entries()){
   const step=firstStep+j,slice=slices?.[step]
   const begin=slice?.begin??Math.max(from,step*5),duration=(slice?.end??(step+1)*5)-begin
   const delta=(x.evRate??p.rate)-p.rate
   const cost=x.grid*p.rate-x.feed*p.tariff+(x.evGrid??0)*delta
   const benefit=(x.load-x.short)*p.rate+(x.evW??0)*delta-cost
   // Photovoltaic output includes direct DC charging exactly once, and
   // excludes battery discharge, curtailed power, wire and conversion losses.
   const watts=x.pvAC+(rig.route==='dc'?x.charge-(x.ain??0):0)
   const rates={pv:watts,euros:benefit,grid:x.grid,feed:x.feed,used:x.used,load:x.load,bill:cost}
   const next={stored:x.soc,aux:x.secondary??0,car:x.evSoc??0}
   for(const key in rates)next[key]=state[key]+rates[key]*duration/60000
   const frame={state,next,x,begin,duration,watts,netPerHour:cost/1000,savedPerHour:benefit/1000}
   if(slices)for(let t=begin;t<begin+duration;t++)frames[t]=frame
   else frames[step]=frame
   state=next
  }
 }
 function prepare(index){
  for(let i=openings.length-1;i<index;i++)simulate(i,false)
 }
 function at(index,c,minute){
  prepare(index)
  if(last!==index)simulate(index,true)
  const step=Math.floor(minute/5)
  const {state,next,x,begin,duration,watts,netPerHour,savedPerHour}=frames[slices?Math.floor(minute):step]
  const share=clamp((minute-begin)/duration,0,1)
  const value=key=>state[key]+(next[key]-state[key])*share
  const trace={...x,soc:value('stored'),...(car?{evSoc:value('car')}:{})}
  const perPanel=weather.series[c.profile].byPanel.map(row=>row[step])
  const gross=perPanel.reduce((s,n)=>s+n,0)
  if(gross)for(let i=0;i<perPanel.length;i++)perPanel[i]*=x.available/gross
  const frame=read(c.profile,Math.floor(minute),c.month-1,{trace,netPerHour,savedPerHour,weather:weather.series[c.profile].weather,
   pv:value('pv'),euros:value('euros'),used:value('used'),grid:value('grid'),feed:value('feed'),
   load:value('load'),bill:value('bill')},perPanel)
  const stored=clamp(floor+trace.soc,0,capacity)
  // Each AC companion must refill its own reserve before it can discharge.
  // Its empty reserve cannot lock up the main battery's available energy.
  const aux=value('aux')
  const held=floor+Math.min(aux,auxFloor)+Math.min(trace.soc-aux,refill-auxFloor)
  const locked=p.storageMode==='direct'?stored:clamp(held,0,stored)
  return {frame,watts,kWh:frame.pv,euros:frame.euros,stored,locked,capacity,soc:capacity?stored/capacity*100:0}
 }
 return Object.assign(at,{prepare})
}

export function createLiveCompare(source,catalog,game=null,useVariants=false,upgrade=null){
 const original=structuredClone(source),start=origin(original,game)
 const opening=game?.operation?.stored
 const commissioned=!!game?.operation&&original.origin==='Spiel'&&!useVariants
 const projects=upgrade?[original,structuredClone(upgrade.proposed)].map(p=>{
  const r=homeRig(p.rigs[0])
  const plan=projectFor(p,r)
  plan.rigs=[structuredClone(r)]
  return plan
 }):[0,1,2].map(i=>{
  const r=homeRig(useVariants?original.rigs[i]??original.rigs[0]:original.rigs[0])
  const p=projectFor(original,r)
  p.rigs=[structuredClone(r)]
  return p
 })
 const bases=projects.map(p=>structuredClone(p.rigs[0]))
 // An existing installation keeps its commissioned rating. Limits from
 // another study or a re-edited comparison cannot import an NPC signature.
 if(!upgrade)for(const p of projects)if(p.limit>800&&(useVariants||!game||p.origin!=='Spiel'||p.rigs[0].study?.limit||p.acStorage==='sbmaxac'||detailsOf(p.rigs[0],catalog).b?.id==='sb3pro')){
  p.limit=800
  p.rigs[0].study={...p.rigs[0].study,limit:p.limit}
 }
 // The detailed comparison retains a fourth rig. Its cost also refers
 // to A, even though only A, B and C run in the simultaneous 3D view.
 const extra=original.rigs.slice(3)
 // A saved one- or two-rig project only borrows A for the empty lanes.
 // Keep its size until the player actually edits one of those lanes.
 let editorCount=useVariants?original.rigs.length:projects.length+extra.length
 function rigChanged(i){
  editorCount=Math.max(editorCount,i+1)
  live.onRigChange?.()
 }
 function editorRigs(){
  return structuredClone([...lanes.map(lane=>lane.rig),...extra].slice(0,editorCount))
 }
 const sky=new Map(),simulators=new Map()
 const at=[],lanes=[]
 const live={lanes,city:original.city,civil:game?.operation?.calendar==='civil',weather:original.weather??'normal',playing:true,elapsed:0,period:1,days:1,duration:1440,ended:false,
  get operating(){return commissioned&&!this.weather.startsWith('dwd')},
  get yearDays(){return start.yearDays},
  speed:speeds.includes(original.cursor?.tempo)?original.cursor.tempo:3600}
 function startLabel(){
  const {year,month,date}=calendar(start.start,0)
  live.start={year,month,date,minute:start.minute}
 }
 startLabel()
 const ac=upgrade?null:acApprovals(live,(i,watts)=>{
  const {p,rig}=lanes[i]
  p.limit=watts
  load(i,{...rig,study:{...rig.study,limit:watts}},watts)
  seek(live.elapsed,i)
  rigChanged(i)
 })
 function load(i,r,approvedWatts=ac?.current(i)?.watts){
  const p=projects[i],v=resolveScenario(p,r,catalog)
  p.rigs[0]=r
  const error=v.errors.join(' ')
  const lane=lanes[i]??={}
  if(ac){
   lane.acMax=error?0:liveRating(p,r,catalog,v,approvedWatts)
   lane.acWatts=Math.min(lane.acMax,p.limit)
  }
  Object.assign(lane,{p,rig:r,run:{plan:p,rig:v,year:!error},error,integrated:v.integrated,name:v.label,pack:packMenu(r,v,catalog)})
  if(error){
   const read=frameReader(p)
   at[i]=(_,c,m)=>{
    const frame=read(c.profile,Math.floor(m))
    frame.trace={available:0,pvAC:0,ac:0,load:0,grid:0,feed:0,soc:0,charge:0,out:0,used:0}
    frame.perPanel=p.panels.map(()=>0)
    return {frame,watts:0,kWh:0,euros:0,soc:0,capacity:0,stored:0,locked:0}
   }
   return
  }
  const limit=comparisonInput(p,v)
  const key=(useVariants||upgrade?i:0)+'/'+limit
  const name=key+'/'+p.limit+'/'+JSON.stringify(r)
  if(!simulators.has(name)){
   if(simulators.size>=6)simulators.delete(simulators.keys().next().value)
   if(live.operating)simulators.set(name,operatingSimulator(p,v,sky,start,opening,live.civil))
   else{
    if(!sky.has(key))sky.set(key,generate(p,limit))
    // Cached solvers may be shared by identical lanes. Freeze the shared
    // meter's inputs before another lane changes its own connection limit.
    simulators.set(name,simulator({...p},v,sky.get(key),start,opening))
   }
  }
  at[i]=simulators.get(name)
  if(!live.operating)lane.run.field=sky.get(key).field
 }
 function seek(elapsed,only=-1){
  if(upgrade&&!live.annualReady){
   // Replay exactly one calendar year at the selected civil time, even
   // while the player is viewing a shorter or longer interval.
   const c=calendar(start.start,start.yearDays)
   const totals=lanes.map((lane,i)=>lane.error?null:at[i](start.yearDays,c,start.minute))
   live.returnYear=upgradeReturn(upgrade.cents,upgrade.initial,totals.map(t=>t?.euros))
   if(live.returnYear){
    live.returnYear.days=start.yearDays
    if(upgrade.kind==='pack'&&totals.every(t=>Number.isFinite(t?.frame?.grid)))
     live.returnYear.gridKWh=totals.map(t=>t.frame.grid)
   }
   live.annualReady=true
  }
  live.elapsed=clamp(elapsed,0,live.duration)
  live.ended=live.elapsed>=live.duration
  if(live.ended)live.playing=false
  const total=start.minute+live.elapsed,index=Math.floor(total/1440),minute=total-index*1440
  const c=calendar(start.start,index)
  Object.assign(live,c,{minute:Math.floor(minute),step:Math.floor(minute/5)})
  for(let i=0;i<projects.length;i++)if(only<0||only===i)Object.assign(lanes[i],at[i](index,c,minute))
  return true
 }
 function candidate(i,key,id){
  const current=lanes[i],r=current.rig
  if(key==='pack')return withPack(r,current.run.rig,catalog,id)
  if(r[key]===id)return r
  if(key==='inv'){
   const inv=catalog.inverters.find(a=>a.id===id)
   if(!inv||inv.kind==='battery')return null
   const v=current.run.rig
   // An integrated DC fleet resolves to its own inverters. A new external
   // inverter cannot keep that fleet or silently turn it into a bare tower.
   // Use the ordinary standalone selection and its existing removal notice.
   if(v.integrated&&v.fleet)return newRig(id)
   const revised={...r,inv:id,installed:false,price:null}
   if(v.installed&&v.plant&&!v.fleet&&current.pack.value&&current.pack.value!=='keep'){
    // Keep an identified commissioned module when changing the PV inverter.
    // A numeric capacity alone would discard its identity in the next edit.
    revised.pack=current.pack.value
    revised.capacity=0
   }
   if(current.integrated){
    if(v.b?.acIn)Object.assign(revised,{route:'ac',charge:0,discharge:0,manual:0})
    else return newRig(id)
   }
   return resolveScenario(current.p,revised,catalog).errors.length?newRig(id):revised
  }
  if(key!=='bat'||commercialStorage(id)||lockedStorage(id,r.bat))return null
  const b=catalog.batteries.find(a=>a.id===id)
  if(b&&['controller','expansion'].includes(b.kind)&&id!==bases[i].bat)return null
  if(id&&!b&&id!==bases[i].bat)return null
  if(id===bases[i].bat&&r.inv===bases[i].inv)return structuredClone(bases[i])
  const next=newRig(r.inv,id)
  // Match the detailed editor. Adding storage to a PV-only system keeps
  // the existing PV inverter when the selected battery has a rated AC input.
  const integratedHead=(passForModel(id)||['sb4pro','sbmax','stream5000','sxt500','sxt500pro','sf2400pro','sf800pro2'].includes(id))&&r.inv==='hms8002wb'
  if(!integratedHead&&b?.kind==='integrated'&&b.acIn&&(!r.bat||current.run.rig.route==='ac'))next.route='ac'
  return next
 }
 function options(i,key){
  const lane=lanes[i],r=lane.rig
  if(key==='pack')return lane.pack.items
  const list=key==='inv'?catalog.inverters.filter(x=>x.kind!=='battery'):
   [{id:'',name:'Ohne Speicher'},...catalog.batteries.filter(x=>!commercialStorage(x.id)&&!['controller','expansion'].includes(x.kind))]
  if(!list.some(x=>x.id===r[key]))list.unshift({id:r[key],name:lane.name||'Eigene Variante'})
  return list.map(x=>{
   const selected=x.id===r[key]
   if(key==='bat'&&lockedStorage(x.id,r.bat))return {id:x.id,name:x.name+' · '+storageHint(x.id),disabled:true}
   const name=selected&&key==='inv'&&lane.integrated?'Integriert · '+lane.run.rig.b.name:x.name
   const disabled=!selected&&key==='bat'&&x.kind==='rack'&&lane.run.rig.i?.kind!=='hybrid'
   return {id:x.id,name,disabled,group:passForModel(x.id)?.name}
  })
 }
 function change(i,key,id,preset=false){
  if(upgrade)return false
  if(!lanes[i]||!['inv','bat','pack'].includes(key)||typeof id!=='string')return false
  let next=candidate(i,key,id)
  if(preset&&next&&key!=='pack')next=key==='inv'?newRig(id):newRig('hms8002wb',id)
  if(!next||resolveScenario(lanes[i].p,next,catalog).errors.length)return false
  if(next!==lanes[i].rig){
   const {p,rig}=lanes[i]
   ac.clear(i)
   if(rig.study)next.study=structuredClone(rig.study)
   if(p.limit>800){
    p.limit=800
    next.study={...next.study,limit:800}
   }
   load(i,next)
   // Prices in B/C are additional costs against a specific reference A,
   // not catalogue prices. Drop stale differences without replaying B/C.
   if(i===0)for(const rig of extra)rig.price=null
   if(i===0)for(let j=1;j<lanes.length;j++){
    bases[j].price=null
    lanes[j].rig.price=null
    lanes[j].run.rig.price=null
   }
   rigChanged(i)
  }
  return seek(live.elapsed,i)
 }
 let pending=0
 function reset(){live.playing=false;return setPeriod(live.period)}
 function toggle(){pending=0;if(live.ended)reset();live.playing=!live.playing;return live.playing}
 function horizon(days){
  live.days=days
  live.duration=days*1440
  live.end=calendar(start.start,days)
 }
 function setPeriod(n){
  if(![1,3,5,7,30,365].includes(n))return false
  pending=0;live.period=n;horizon(n===365?start.yearDays:n)
  return seek(0)
 }
 function jump(span){
  if(![1,3,5,7,'month','year'].includes(span))return false
  const current=Date.UTC(live.year,live.month-1,live.date),next=nextDate(current,span)
  const target=live.elapsed+(next-current)/dayMs*1440
  if(next>=Date.UTC(10000,0,1))return false
  // A step past the automatic stop advances its boundary, not the origin.
  // Count anniversaries from the original date so a Feb 29 start returns
  // to Feb 29 in the next leap year, even after several manual jumps.
  if(target>=live.duration){
   const days=Math.floor(target/1440)
   if(live.period===365){
    const {year,month,date}=live.start
    let end=year+1
    const anniversary=y=>Date.UTC(y,month-1,month===2?Math.min(date,febEnd(y)):date)
    while(anniversary(end)<=start.start+days*dayMs)end++
    horizon((anniversary(end)-start.start)/dayMs)
   }else horizon((Math.floor(days/live.period)+1)*live.period)
  }
  pending=0
  return seek(target)
 }
 function finish(){pending=0;return seek(live.duration)}
 function setStart(year,month,date,minute){
  if(![year,month,date,minute].every(Number.isInteger)||year<1900||year>9998||
   month<1||month>12||date<1||date>31||minute<0||minute>=1440)return false
  const fresh=origin(original,{operation:{year,month:month-1,date,minute}})
  if(calendar(fresh.start,0).date!==date)return false
  Object.assign(start,fresh)
  startLabel()
  live.playing=false
  simulators.clear()
  live.annualReady=false
  for(let i=0;i<projects.length;i++)load(i,lanes[i].rig)
  return setPeriod(live.period)
 }
 function setSpeed(n){if(!speeds.includes(n))return false;pending=0;live.speed=n;return true}
 function setWeather(weather){
  if(![...weatherOptions,...observedWeatherFor(live.city)].some(([key])=>key===weather))return false
  if(live.weather===weather)return true
  live.weather=weather
  rebuildWeather()
  return setPeriod(live.period)
 }
 function setCity(city){
  if(!CITIES.some(site=>site.id===city))return false
  if(live.city===city)return true
  live.city=city
  if(live.weather.startsWith('dwd')&&!observedWeatherFor(city).some(([key])=>key===live.weather))live.weather='normal'
  rebuildWeather()
  return seek(live.elapsed)
 }
 function rebuildWeather(){
  pending=0
  live.annualReady=false
  // The installation and viewpoint do not change. Rebuild only the
  // irradiance series and balances for the same selected start and rigs.
  sky.clear();simulators.clear()
  for(let i=0;i<projects.length;i++){
   projects[i].weather=live.weather
   projects[i].city=live.city
   load(i,lanes[i].rig)
  }
 }
 function tick(dt){
  if(!live.playing||!Number.isFinite(dt)||dt<=0)return false
  const target=Math.min(live.duration,live.elapsed+pending+dt*live.speed/60)
  const day=Math.floor((start.minute+live.elapsed)/1440)
  const end=Math.floor((start.minute+target)/1440)
  // At 10,800,000× a slow frame can cover weeks. Advance whole days in
  // lockstep, yielding between days, and render only the last timestamp.
  if(end>day+1){
   const deadline=performance.now()+5
   for(let next=day+1;next<end;next++){
    for(const lane of at)lane.prepare?.(next)
    if(performance.now()>=deadline){
     const elapsed=next*1440-start.minute
     pending=target-elapsed
     return seek(elapsed)
    }
   }
  }
  pending=0
  return seek(target)
 }
 if(!upgrade)attachLiveLoads(live,projects,()=>{
  pending=0
  simulators.clear()
  // The lab weather series contains the imported meter and demand curve.
  // The operating simulator's sky holds irradiance alone.
  if(!live.operating)sky.clear()
  for(let i=0;i<projects.length;i++)load(i,lanes[i].rig)
  return seek(live.elapsed)
 })
 for(let i=0;i<projects.length;i++)load(i,projects[i].rigs[0])
 if(upgrade){
  live.upgrade=upgrade
  for(const [i,lane] of lanes.entries())lane.investment=upgrade.initial==null?null:(upgrade.initial+(i?upgrade.cents:0))/100
  live.period=365
  horizon(start.yearDays)
  finish()
 }else setPeriod(live.period)
 return Object.assign(live,{tick,reset,toggle,jump,setPeriod,setSpeed,setWeather,setCity,setStart,finish,change,options,editorRigs,ac})
}
