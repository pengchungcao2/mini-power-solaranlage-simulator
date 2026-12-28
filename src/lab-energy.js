import {laboratoryIrradiation,baseLoad,daysInMonth} from './energy.js'
import {observationYear} from './lab-weather.js'
import {reading} from './lab-profiles.js'
import {active} from './lab-project.js'
import {projectFor} from './lab-variation.js'
import {resolveScenario} from './lab-fleet.js'
import {energyPanels,surveyedRuns,maxSeries} from './lab-spatial.js'
import {hitSeries} from './tigo.js'
import {map0Device} from './huawei-map0.js'
import {makeEV,normalizeEV} from './ev-charge.js'
import {GAME_PV_FACTOR} from './yield-factor.js'
import {lightSnowLoss} from './weather-scenarios.js'
import {weatherKind} from './weather-history.js'
import {inputWatts,comparisonInput} from './bank-spec.js'
import {solarbankMax,maxArray,maxStrings} from './solarbank-max-spec.js'

// W over five minutes -> kWh. At a time boundary the household profile is
// integrated minute by minute, including e.g. a four-minute toaster cycle.
const dt=1/12000, min=Math.min, max=Math.max
const epsilonW=1e-8,epsilonKWh=1e-12
const blank=()=>({solar:0,load:0,wire:0,clipped:0,converter:0,direct:0,charge:0,out:0,loss:0,feed:0,grid:0,short:0,idle:0,change:0,euros:0,limited:0,derate:0})
const keys=Object.keys(blank())
const vehicleTotals=()=>({evAc:0,evPv:0,evGrid:0,evGain:0,evLoss:0,evDrive:0,evMiss:0,evUnmet:0,evCost:0,evDepartures:0,evShort:0,bill:0})
const vehicleKeys=Object.keys(vehicleTotals())
// The vehicle grid cost is already priced separately. Remove those kWh
// before pricing the household to avoid counting the same purchase twice.
export const netBill=(e,p)=>(e.grid-(e.evGrid??0))*p.rate+(e.evCost??0)-e.feed*p.tariff
function merge(dst,src){
 for(const k of keys)dst[k]+=src[k]
 if(src.evAc===undefined)return
 if(dst.evAc===undefined)Object.assign(dst,vehicleTotals(),{evInitial:src.evInitial})
 for(const k of vehicleKeys)dst[k]+=src[k]
 dst.evEnd=src.evEnd
}
const inside=(t,from,to)=>from===to||(from<to?t>=from&&t<to:t>=from||t<to)
export function demandCurve(p){
 const demand=new Float64Array(288)
 const home=p.ev?.enabled===true?p.home.filter(a=>a.type!=='wallbox'):p.home
 for(let t=0;t<1440;t++){
  let use=(reading(p)?0:baseLoad(t,p.demand))+(t<420||t>=1320?p.night:0)
  if(!reading(p)||p.addHome)for(const a of home)if(active(a,(t+1440-p.shift)%1440))use+=a.w*p.loadScale/100
  demand[Math.floor(t/5)]+=use/5
 }
 return demand
}
export function generate(p,inputLimitW=inputWatts(p.dev)){
 const maxHead=inputLimitW===solarbankMax.inputWatts&&maxArray(p.panels.length)
 const strings=maxHead?maxStrings(p.panels.length):min(p.panels.length,p.strings)
 // H1Z2Z2-K tinned copper at 20 °C, 4 / 6 mm². Other gauges use a
 // proportional approximation. Length is one way per parallel string.
 const perMetre=(p.section===4?5.09:p.section===6?3.39:20.34/p.section)*.002
 const R=perMetre*p.metres
 // Different slopes peak at different times. Use measured lengths and
 // simultaneous current on each branch until a user overrides the survey.
 const linked=maxHead&&maxSeries(p.spatial,p.panels.length)
 const runs=maxHead&&!linked?null:surveyedRuns(p.spatial,p.panels.length)
 const branches=runs?.length===strings&&Math.abs(runs.reduce((s,x)=>s+x.metres,0)/strings-p.metres)<.002?
  runs.map(x=>x.branches?{
   leads:x.branches.map(b=>({index:b.index,resistance:b.metres*perMetre})),
   resistance:x.trunkMetres*perMetre,voltage:p.voltage
  }:{...x,resistance:x.metres*perMetre,voltage:p.voltage*x.indices.length*strings/p.panels.length}):null
 const observations=observationYear(p)
 const profiles=laboratoryIrradiation({observations,city:p.city,azimuth:p.azimuth,tilt:p.tilt,
  weather:p.weather,panels:energyPanels(p),series:(maxHead||hitSeries(p.dev)||/^huawei15b?$/.test(p.dev)||map0Device(p.dev))&&p.panels.length>=5&&strings<=4?strings:0,
  inputLimitW,seriesPanels:linked?linked.map(r=>r.indices):undefined,
  scenery:p.scenery,physics:{albedo:p.albedo/100,offset:p.offset,wind:p.wind,otherLoss:p.otherLoss,flush:p.flush}})
 const load=demandCurve(p),meter=reading(p), ageing=(1-p.lossYear/100)**(p.year-1)
 const field=p.panels.map(()=>0)
 let largestDrop=0
 const calendar=profiles.map(groups=>groups.map(g=>{
  const gross=new Float64Array(288),wire=new Float64Array(288)
  for(let t=0;t<288;t++){
   const scale=ageing*(inside(t*5+2.5,p.shadowFrom,p.shadowTo)?1-p.shadow/100:1)
   for(let j=0;j<g.byPanel.length;j++){
    const watts=g.byPanel[j][t]*scale
    field[j]+=watts*dt*g.days
    gross[t]+=watts
   }
   if(branches){
    for(const line of branches){
     let watts=0,loss=0,drop=0
     if(line.leads){
      // Parallel leads carry their own module current. Only the common
      // descent carries the combined current, even for crossed inputs.
      for(const lead of line.leads){
       const power=g.byPanel[lead.index][t]*scale,amps=power/line.voltage
       watts+=power
       loss+=amps*amps*lead.resistance
       drop=max(drop,amps*lead.resistance)
      }
     }else for(const j of line.indices)watts+=g.byPanel[j][t]*scale
     const current=watts/line.voltage
     wire[t]+=min(watts,loss+current*current*line.resistance)
     largestDrop=max(largestDrop,(drop+current*line.resistance)/line.voltage)
    }
   }else{
    const current=gross[t]/strings/p.voltage
    wire[t]=min(gross[t],strings*current*current*R)
    if(gross[t]>0)largestDrop=max(largestDrop,current*R/p.voltage)
   }
  }
  return {gross,wire,byPanel:g.byPanel,days:g.days}
 }))
 const series=[]
 let d=0
 for(let m=0;m<12;m++){
  const groups=calendar[m],days=daysInMonth(m)
  // Both NASA normals and DWD years have one row per day. An explicit
  // weather scenario uses the selected single curve for the entire month.
  for(let j=0;j<days;j++){
   const day=groups.length===1?groups[0]:groups[j]
   const demand=meter?load.map((value,k)=>value+4*meter[d*96+Math.floor(k/3)]):load
   series.push({...day,load:demand,m,date:j+1,d:d++,weather:weatherKind(p.city,m,j+1,p.weather)})
  }
 }
 return {field,series,largestDrop}
}
export function runDay(p,rig,day,start,capture=false,auxStart=0,car=null,evSoc=0,index=0,firstMinute=0){
 const {gross,wire,load,m,date}=day
 const {has,route,pvMax,ac,usable,chargeLimit,dischargeLimit,cycle,direct}=rig
 const dc=route==='dc', idle=has?p.standby:0
 // A paused store retains its actual charge. A 100% reserve would still
 // divert PV into it. Apply the pause to the AC companion as well.
 const activeStore=has&&p.storageMode!=='direct'
 const e=blank(), data=capture?[]:null
 if(car)Object.assign(e,vehicleTotals(),{evInitial:evSoc})
 // Available storage excludes the selected reserve. No gifted charge.
 // Split the reference round trip symmetrically; losses at other loads
 // go to the discharge side. The product is always the selected RTE.
 const etaIn=max(cycle.peak,Math.sqrt(cycle.at(min(dischargeLimit,800))))
 // In live comparisons an imported battery may start below the configured
 // reserve. Include this deficit in the charging space and the energy ledger,
 // but never allow discharge from it. Both banks retain their own reserve.
 const aux=rig.aux,refill=rig.reserveGap??0
 const auxFloor=aux&&refill?refill*aux.cap/rig.cap:0,mainFloor=refill-auxFloor
 const auxLimit=(aux?.usable||0)+auxFloor,mainLimit=usable-(aux?.usable||0)+mainFloor
 const etaAC=aux?max(aux.cycle.peak,Math.sqrt(aux.cycle.at(min(ac,800)))):1
 let secondary=auxStart,stored=start-auxStart,empty=0,full=0,peakStored=start
 const slices=day.slices
 const first=slices?slices.findIndex(s=>s.begin===firstMinute):Math.floor(firstMinute/5)
 for(let j=first;j<(slices?.length??288);j++){
  const slice=slices?.[j],t=slice?.step??j
  // A live comparison may start partway through the first metering bin.
  const fraction=slice?(slice.end-slice.begin)/5:Math.min(1,t+1-firstMinute/5),dt=fraction/12000
  const h=t/12,cut=p.incident==='outage'&&m===10&&date===15&&h>=18&&h<22
  // The chosen snow scenario already includes light cover. On a day
  // with heavier snow, apply only the difference to that coverage.
  const factor=p.incident==='snow'&&m===0&&date>=12&&date<15?
    Math.min(1,(1-(15-date)*lightSnowLoss)/(p.weather==='snow'?1-lightSnowLoss:1)):
    p.incident==='heat'&&m===6&&date>=10&&date<15&&h>=11&&h<16?.75:
    p.incident==='shade'&&m>=3&&m<=8&&h>=16?.55:1
  const after=gross[t]*factor, cable=wire[t]*factor*factor
  const pv=after-cable, demand=slice?max(0,load[t]+slice.adjust):load[t]
  // Grid-tied system: no island function assumed, no phantom export during a power cut.
  const allowed=cut?0:min(pv,pvMax)
  let eta=direct.at(min(allowed,ac))
  // Feedback uses PV power actually converted at the AC terminals, after
  // DC charging, grid limits and curtailment. Commit storage only once.
  for(let turn=0; ;turn++){
  // Apply the game adjustment after PV conversion and clipping. The battery
  // can still discharge into any remaining headroom of the full AC rating.
  const pvCeiling=min(ac,rig.inverterMax*eta)
  const toAC=min(allowed*eta,pvCeiling)*GAME_PV_FACTOR
  const needed=cut?0:demand, own=min(needed,toAC)
  // Subtract on the AC side first so fully consumed PV leaves exactly zero.
  // DC charging bypasses the inverter. Debit the same adjusted PV budget,
  // while AC charging (including an AC companion) already uses adjusted AC.
  const rest=dc?max(0,allowed*eta*GAME_PV_FACTOR-own)/eta:toAC-own
  const input=cut||!activeStore||rest<epsilonW||mainLimit-stored<epsilonKWh?0:min(rest,chargeLimit,(mainLimit-stored)/etaIn/dt)
  const gap=max(0,needed-own)
  const requested=cut||!activeStore||input>0?0:min(gap,dischargeLimit,max(0,(dc?pvCeiling:p.limit)-own))
  const etaOut=cycle.at(requested)/etaIn, output=requested<epsilonW||stored-mainFloor<epsilonKWh?0:min(requested,(stored-mainFloor)*etaOut/dt)
  const pre=dc?min(max(0,(rest-input)*eta),toAC-own):max(0,rest-input)
  // AC companions can only charge from real AC surplus. The two stores have
  // separate capacities, conversion paths and state, even across midnight.
  // Use the same thresholds as the main battery. A rounding remainder must
  // neither block the companion's discharge nor switch off standby.
  const ain=!aux||!activeStore||cut||pre<epsilonW||auxLimit-secondary<epsilonKWh?0:min(pre,aux.chargeLimit,(auxLimit-secondary)/etaAC/dt)
  const req=aux&&activeStore&&!cut&&ain+input<=0?min(max(0,gap-output),aux.dischargeLimit,max(0,ac-own-output)):0
  const aeta=req>0?aux.cycle.at(req)/etaAC:1
  const aout=req<epsilonW||secondary-auxFloor<epsilonKWh?0:min(req,(secondary-auxFloor)*aeta/dt)
  const standby=cut||input+ain>0||output+aout>0?0:idle
  const available=pre-ain
  const selfIdle=min(standby,available), surplus=available-selfIdle
  // The wallbox gets only real AC surplus after home loads, storage and
  // standby. Its remaining demand is supplied directly from the grid.
  const ev=car?.step(day.d??index,t,evSoc,surplus,cut,fraction,slice?(slice.begin-t*5)/5:undefined)
  const evPV=ev?.pv??0,exportable=surplus-evPV
  // An early finish can cause import, then export, within a single bin.
  // Apply the export ceiling to each portion, not the five-minute average.
  const feed=ev&&ev.fraction>0&&ev.fraction<1?
   min(exportable,ev.fraction*min(max(0,surplus-ev.power),p.exportLimit)+(1-ev.fraction)*min(surplus,p.exportLimit)):
   min(exportable,p.exportLimit)
  const net=max(0,needed-own-output-aout+standby-selfIdle)+(ev?.grid??0), shortage=cut?demand:0
  const pvAC=own+selfIdle+feed+evPV+(dc?ain:input)
  // Recover the physical converter operating point for the efficiency curve
  // and loss ledger. Only accepted PV incurs the adjustment, never discharge.
  const converted=pvAC/GAME_PV_FACTOR
  if(direct.pts.length>1&&turn<10){
   const next=direct.at(converted)
   if(Math.abs(eta-next)>1e-10){eta=next;continue}
  }
  const switched=converted/eta,chargedDC=dc?input/GAME_PV_FACTOR:0
  const scenarioLoss=(converted+chargedDC)*(1-GAME_PV_FACTOR)
  if(ev){
   // Only the accepted converter solution advances the vehicle.
   evSoc=ev.soc
   e.evAc+=ev.w*dt;e.evPv+=ev.pv*dt;e.evGrid+=ev.grid*dt
   e.evGain+=ev.gain;e.evLoss+=ev.loss;e.evDrive+=ev.drive
   e.evMiss+=ev.miss;e.evUnmet+=ev.unmet
   if(ev.departure)e.evDepartures++
   if(ev.miss>0)e.evShort++
  }
  const discarded=max(0,pv-switched-chargedDC)
  const conversion=switched*(1-eta), loss=input*(1-etaIn)+output*(1/etaOut-1)
  stored=max(0,min(mainLimit,stored+(input*etaIn-output/etaOut)*dt))
  if(aux)secondary=max(0,min(auxLimit,secondary+(ain*etaAC-aout/aeta)*dt))
  peakStored=max(peakStored,stored+secondary)
  if(usable>0&&stored<=mainFloor+1e-8&&secondary<=auxFloor+1e-8)empty+=fraction
  if(usable>0&&stored+secondary>=usable+refill-1e-8)full+=fraction
  const totalLoad=demand+(ev?.w??0)
  e.solar+=gross[t]*dt;e.load+=totalLoad*dt;e.wire+=cable*dt;e.derate+=(gross[t]-after+scenarioLoss)*dt
  e.clipped+=discarded*dt;e.converter+=conversion*dt;e.direct+=(own+evPV)*dt;e.charge+=(input+ain)*dt;e.out+=(output+aout)*dt
  e.loss+=(loss+ain*(1-etaAC)+aout*(1/aeta-1))*dt;e.feed+=feed*dt;e.grid+=net*dt;e.short+=shortage*dt;e.idle+=standby*dt
  e.limited+=(exportable-feed)*dt
  if(data)data.push({w:gross[t],available:after-scenarioLoss,used:own+output+aout+evPV,cable,curtailed:discarded,pvAC,ac:pvAC+output+aout,load:totalLoad,grid:net,feed,charge:input+ain,out:output+aout,soc:stored+secondary,short:shortage,outage:cut,
   ...(aux?{ain,aout,secondary,stored}:{}),
   ...(ev?{evW:ev.w,evPv:ev.pv,evGrid:ev.grid,evSoc:evSoc,evAway:ev.away,evCheap:ev.cheap,evRate:car.rate,
    evPower:ev.power,evFraction:ev.fraction,evDeparture:ev.departure,evDrive:ev.drive,evMiss:ev.miss,evUnmet:ev.unmet,evGain:ev.gain,evLoss:ev.loss}:{})})
  break
  }
 }
 e.change=stored+secondary-start
 e.euros=(e.load-e.short-e.grid)*p.rate+e.feed*p.tariff
 if(car){
  e.evEnd=evSoc;e.evCost=e.evGrid*car.rate;e.bill=netBill(e,p)
  // Value avoided grid imports at the price of the same delivered service.
  // Cheaper charging by itself must not be reported as a PV saving.
  e.euros+=e.evPv*(car.rate-p.rate)
 }
 return {e,data,peakStored,empty:empty/12,full:full/12,start,end:stored+secondary,auxStart,secondary,m,date,weather:day.weather}
}
export const residual=e=>e.solar+e.grid+e.short-e.load-e.idle-e.feed-e.wire-e.clipped-e.converter-e.derate-e.loss-e.change
export function trial(p,rig,weather){
 if(rig.errors.length)return {rig,error:rig.errors.join(' ')}
 const year=blank(),months=Array.from({length:12},blank),days=[]
 const ev=p.ev?.enabled===true?normalizeEV(p.ev):null
 const car=ev?{...makeEV(ev),rate:ev.mode==='cheap'?ev.cheapRate:p.rate}:null
 let evSoc=car?.initial??0
 let stored=0,aux=0,empty=0,full=0,high=0
 for(const day of weather.series){
  const r=runDay(p,rig,day,stored,false,aux,car,evSoc,days.length);aux=r.secondary
  if(car)evSoc=r.e.evEnd
  stored=r.end;empty+=r.empty;full+=r.full
  merge(year,r.e);merge(months[r.m],r.e);days.push(r)
  high=max(high,Math.abs(residual(r.e)))
 }
 const self=year.direct+year.out,autonomy=year.load?self/year.load:0
 return {rig,year,months,days,empty,full,high,stored,self,autonomy,
  curve:index=>runDay(p,rig,weather.series[index],days[index].start,true,days[index].auxStart,car,days[index].e.evInitial,index).data}
}
export function compare(p,catalog,weather=generate(p)){
 const skies=new Map([['',weather]])
 const runs=p.rigs.map((source,i)=>{
  // projectFor isolates each variant. Keep that same snapshot for playback.
  const q=projectFor(p,source),r=q.rigs[i],v=resolveScenario(q,r,catalog)
  let key=r.study?JSON.stringify(r.study):''
  // A different head on the same four inputs can have a different
  // clipping threshold. Do not reuse the original clipped power curve.
  const limit=comparisonInput(q,v)
  if(limit!==inputWatts(q.dev))key+='@'+limit
  if(!skies.has(key))skies.set(key,generate(q,limit))
  const sky=skies.get(key),run=trial(q,v,sky)
  return {...run,plan:q,field:sky.field,drop:sky.largestDrop,
   panelWatts(day,step,total){
    const panels=sky.series[day].byPanel
    const sum=panels.reduce((v,row)=>v+row[step],0),scale=sum>0?total/sum:0
    return panels.map(row=>row[step]*scale)
   }}
 })
 return {runs,field:runs[0].field,drop:max(...runs.map(r=>r.drop))}
}

// Controlled repeats only: replace the weather, retain the actual household
// trace, connection cap, manual overrides, installation and simulation year.
export async function repeatWeather(p,catalog,active=()=>true){
 const years=[2019,2022,2024],results=[]
 for(const year of years){
  await new Promise(resolve=>setTimeout(resolve,15))
  if(!active())return null
  const {runs}=compare({...p,weather:'dwd'+year},catalog)
  results.push({year,values:runs.map(r=>!r.year||r.rig.voltage?.caution?null:r.year.euros)})
 }
 return results
}
