// A forward-only, serializable meter. Looking at a chart never advances it.
// One dated DWD curve drives both the live preview and minute ledger.
import {isOn,toggle,watts,furniture,emptyRemovalLog} from './room-plan.js'
import {dayModel,baseLoad,batteryEfficiency,storageEfficiency,daysInMonth} from './energy.js'
import {restoreEvents,startEvent,reportIncident} from './run-events.js'
import {trackToday,archiveToday} from './operation-today.js'
import {lightSnowLoss,weatherTrial,stopWeatherTrial} from './weather-scenarios.js'
import {weatherDay} from './weather-history.js'
export {reportIncident}
// Older saves contain the original six switches only. Once the household
// exists its individual devices replace this fallback entirely.
export const appliances=['tv','pc','fan','fridge','washer','kettle'].map(id=>[id,...furniture[id].slice(0,2)])
const minute=1/60000
// The additional charge kept for backup becomes usable on a power cut.
export const backupTarget=c=>Number.isFinite(c.backupReserve)?Math.max(.1,Math.min(.9,c.backupReserve)):.8
export const operatingReserve=c=>c.mode==='backup'?Math.max(backupTarget(c),c.reserve):c.reserve
const batteryLimit=c=>c.mode==='direct'?0:Math.min(c.watts,c.batteryLimitW||c.kwh*500)
const backupLimit=c=>c.mode!=='direct'&&c.kwh>0&&c.backupLimitW>0?c.backupLimitW:batteryLimit(c)
// One grid/battery balance for the minute ledger and the shop forecast.
// Both power inputs are already adjusted by the PV factor. The portion
// above the inverter limit can only go into a DC-connected battery.
export function minuteBalance(c,cycle=null){
 // Workshop comparisons can supply measured round-trip curves. Ordinary
 // game ledgers keep their fixed charge/discharge efficiency.
 const limit=batteryLimit(c),reserve=operatingReserve(c),socketLimit=backupLimit(c)
 const etaIn=cycle?Math.max(cycle.peak,Math.sqrt(cycle.at(Math.min(limit,800)))):storageEfficiency(c)
 const dc=limit>0&&c.dcInputW>c.watts&&c.dcChargeW>0
 const acCharge=limit>0&&c.batteryChargeLimitW>0?c.batteryChargeLimitW:limit
 const chargeLimit=dc?c.dcChargeW:acCharge
 return (ac,surplus,demand,stored,down=false)=>{
  // The MAX simulation assigns the active loads to its separate socket.
  // As in the no-PV estimate, only stored energy is available. Overload
  // trips the whole outlet until the load drops, even with a full pack.
  const socket=down&&c.backupLimitW>0
  // The added AC store cannot keep the grid-tied PV inverter running.
  // Only previously stored energy serves the game's emergency loads.
  if(down&&(!limit||c.acStorage||socket))ac=0
  const extra=dc&&!socket?surplus:0
  const charge=Math.max(0,Math.min(Math.max(0,ac-demand)+extra,chargeLimit,(c.kwh-stored)/etaIn/minute))
  const usable=stored-c.kwh*(down?c.reserve:reserve)
  // A full DC battery must not empty and refill on alternating minutes
  // while the PV inputs are already above the inverter ceiling.
  const request=socket?(demand<=socketLimit?demand:0):
   charge>0||extra>0?0:Math.max(0,Math.min(demand-ac,limit,c.watts-ac))
  const eta=cycle&&request>0?cycle.at(request)/etaIn:etaIn
  const discharge=Math.max(0,Math.min(request,usable*eta/minute))
  // Meter only captured surplus. Once the store is full the remainder
  // stays curtailed, never exported or counted as household consumption.
  const pv=ac+Math.min(charge,extra)
  const used=Math.min(demand,ac+discharge),spare=Math.max(0,pv-used-charge)
  return {demand,used,charge,discharge,eta,pv:down?pv-spare:pv,feed:down?0:spare,grid:down?0:demand-used,shortfall:down?demand-used:0}
 }
}
export function nextStorage(capacity,stored,flow){
 const eta=flow.eta??batteryEfficiency
 const change=(flow.charge*eta-flow.discharge/eta)*minute
 return Math.max(0,Math.min(capacity,stored+change))
}
export const storageLoss=({charge,discharge,eta=batteryEfficiency})=>((1-eta)*charge+(1/eta-1)*discharge)*minute
// Share the integrated minute inputs between the operating forecast and
// the comparison of two commissioned installations. Do not sample at noon
// or interpolate the result of a day that started with a different charge.
export function minuteProfile(day,dc){
 const ac=Float64Array.from({length:1440},(_,i)=>day.minutePower(i))
 const surplus=dc?Float64Array.from({length:1440},(_,i)=>day.minuteSurplus(i)):null
 return {ac,surplus}
}
// Constant household demand, no PV. For a hypothetical outage only the
// minimum discharge floor applies, even while the grid is still available.
export function backupEstimate(c,stored,demand,minimum=c.reserve){
 const limit=backupLimit(c),overload=demand>limit
 const usable=Math.max(0,Math.min(stored,c.kwh)-c.kwh*minimum)
 const backupReason=!c.kwh?'absent':c.mode==='direct'?'paused':
  ![stored,demand,limit,minimum].every(Number.isFinite)||demand<0?'unknown':
  !demand?'idle':overload?'overload':usable<1e-10?'reserve':null
 return {runtime:backupReason?0:usable*storageEfficiency(c)*1000/demand,overload,backupReason}
}
export function newOperation(c,calendar){
 return {...(calendar==='civil'?{calendar}:{}),days:0,year:2027,month:5,date:1,minute:0,speed:90,active:[],stored:c.kwh*c.reserve,initialStored:c.kwh*c.reserve,
  start:{year:2027,month:5,date:1,minute:0},charged:0,discharged:0,removedDevices:emptyRemovalLog(),
  ac:0,used:0,grid:0,feed:0,loss:0,shortfall:0,load:0,weather:c.weather||'normal',fault:null,notice:null,
  events:[],autoEvents:true,issues:[],eventOpen:false,eventFocus:null,eventChecked:false,resolved:0,view:'outside',phone:false,paused:false}
}
// Older saves counted days from June 1 without storing a year.
export const operationYear=s=>s.year??2027+Math.floor(((s.days||0)+151)/365)
// Civil dates are opt-in. The old counter and unmarked saves continue
// their 365-day years without altering any archived date or reading.
export function operationMonthDays(s,month=s.month,year=operationYear(s)){
 return month===1&&s.calendar==='civil'&&year%4===0&&(year%100!==0||year%400===0)?29:daysInMonth(month)
}
export function operationYearDays(s){
 if(s.calendar!=='civil')return 365
 const year=operationYear(s),m=s.month,d=s.date
 const end=Math.min(d,operationMonthDays(s,m,year+1))
 return (Date.UTC(year+1,m,end)-Date.UTC(year,m,d))/86400000
}
export function resetOperation(g,year,month,date,time){
 const s=g?.operation
 if(!s||s.retrofitting||g.retrofit?.order||![year,month,date,time].every(Number.isInteger)||
   year<1900||year>9998||month<1||month>12||date<1||date>operationMonthDays(s,month-1,year)||time<0||time>=1440)return false
 // Preserve the installed system, battery, schedules, weather and room layout.
 // Their current stored energy is the new opening balance, not a PV gain.
 Object.assign(s,{year,month:month-1,date,minute:time,days:0,paused:true,phone:false,
  start:{year,month:month-1,date,minute:time},charged:0,discharged:0,removedDevices:emptyRemovalLog(),
  initialStored:s.stored,ac:0,used:0,grid:0,feed:0,loss:0,shortfall:0,load:0,
  notice:null,fault:null,events:[],issues:[],eventOpen:false,eventFocus:null,eventChecked:false,resolved:0})
 stopWeatherTrial(s)
 delete s.monthRun
 delete s.outageEnd
 delete s.lastRemote
 delete s.paybackDay
 delete s.paybackCents
 delete s.firstPayback
 delete s.solarDay
 delete s.solarHistory
 for(const a of s.home??[])if('energy' in a)a.energy=0
 return true
}
// The initial outage and events recur on a synthetic 365-day year.
// A repair is an in-game action and never contacts a real service.
const timetable=[[43,12*60,'wifi'],[90,18*60,'outage'],[119,10*60,'app'],[149,15*60,'hail'],[206,3*60,'snow'],[242,11*60,'api'],[278,8*60,'fog'],[334,12*60,'shade']]
const appointments=new Map(timetable.map(row=>[row[0],row]))
const now=s=>s.days*1440+s.minute
export function toggleAppliance(s,id){
 if(s.home){toggle(s,s.home.find(a=>a.id===id));return}
 if(!appliances.some(a=>a[0]===id))return
 if(s.active.includes(id))s.active=s.active.filter(k=>k!==id)
 else s.active.push(id)
}
export function liveMeter(c,s,investment=null){
 restoreEvents(s)
 const recordPV=trackToday(s)
 s.year=operationYear(s)
 const threshold=Number.isSafeInteger(investment)&&investment>0&&c.rate>0?investment/100/c.rate:Infinity
 if(Number.isFinite(threshold)&&s.paybackCents!==investment){
  // Preserve the first break-even record even after a later purchase
  // raises the threshold. Old saves can supply the day but not the time.
  if(!s.firstPayback&&Number.isSafeInteger(s.paybackDay)&&s.paybackDay>0&&
     s.paybackDay<=s.days+1&&Number.isSafeInteger(s.paybackCents)&&s.paybackCents>0)
   s.firstPayback={day:s.paybackDay,cents:s.paybackCents}
  delete s.paybackDay
  s.paybackCents=investment
 }
 // Recover the opening balance of a pre-upgrade save from its counters.
 // Current capacity and reserve may both have changed since that day.
 if(s.initialStored==null){
  const initial=s.stored+s.used+s.feed+s.loss-s.ac
  if(Number.isFinite(initial))s.initialStored=Math.max(0,initial)
 }
 const curves=new Map(),floor=()=>s.fault==='outage'||c.backupLimitW>0?c.reserve:operatingReserve(c)
 const balance=minuteBalance(c)
 const sky=()=>weatherTrial(s)?.weather??s.weather
 const curve=(weather=sky())=>{
  const key=s.month+'-'+weather+'-'+weatherDay(s.month,s.date,weather)
  if(!curves.has(key)){
   if(curves.size>=6)curves.delete(curves.keys().next().value)
   curves.set(key,dayModel({...c,weather},s.month,s.date))
  }
  return curves.get(key)
 }
 // At midnight the same weather setting may select a different curve.
 let lastProfile,lastMonth,lastWeather,lastDate
 const wattsByMinute=new Float64Array(1440)
 const extraByMinute=c.dcInputW>c.watts&&c.mode!=='direct'?new Float64Array(1440):null
 function pvMinute(weather,demand){
  if(lastMonth!==s.month||lastDate!==s.date||lastWeather!==weather){
   const next=curve(weather)
   if(next!==lastProfile)wattsByMinute.fill(-1)
   lastProfile=next;lastMonth=s.month;lastDate=s.date;lastWeather=weather
  }
  const i=s.minute
  if(wattsByMinute[i]<0){
   wattsByMinute[i]=lastProfile.minutePower(i)
   if(extraByMinute)extraByMinute[i]=lastProfile.minuteSurplus(i)
  }
  const impact=factor(weather)
  return balance(wattsByMinute[i]*impact,extraByMinute?extraByMinute[i]*impact:0,demand,s.stored,s.fault==='outage')
 }
 const running=[]
 function devices(){
  running.length=0
  if(!s.home)return appliances.reduce((sum,[id,,w])=>sum+(s.active.includes(id)?w:0),0)
  let draw=0
  for(const a of s.home)if(isOn(s,a)){draw+=watts(a);running.push(a)}
  return draw
 }
 // A mild scenario only. Keep the intact panel curve for hail.
 const factor=weather=>{
  const n=s.notice
  if(!n||n.key==='hail')return 1
  const rest=Math.min(1,Math.max(0,(n.end-now(s))/(n.end-n.start)))
  if(n.key==='snow')return weather==='snow'?1:1-lightSnowLoss*rest
  if(n.key==='fog')return 1-.35*rest
  if(n.key==='shade')return .88
  return 1
 }
 function read(){
  const weather=sky(),sample=curve(weather).at(s.minute),impact=factor(weather)
  const net=balance(sample.ac*impact,sample.dcSurplus*impact,baseLoad(s.minute,c.demand)+devices(),s.stored,s.fault==='outage')
  return {sample,net,...backupEstimate(c,s.stored,net.demand,floor()),factor:impact}
 }
 function advance(minutes){
  let changed=false,until=0,draw=0,trial=weatherTrial(s)
  for(let i=0;i<Math.floor(minutes)&&!s.paused&&!s.retrofitting;i++){
   // During a synchronous chunk only a scheduled switch or midnight can
   // change the active appliances. Re-check on every new user interaction.
   if(!s.minute||s.minute>=until){
    draw=devices()
    until=1440
    for(const a of s.home??[])if(a.program){
     if(a.from>s.minute)until=Math.min(until,a.from)
     if(a.to>s.minute)until=Math.min(until,a.to)
    }
   }
   const weather=trial?.weather??s.weather
   const net=pvMinute(weather,baseLoad(s.minute,c.demand)+draw)
   if(s.home){
    const served=net.demand>0?Math.max(0,1-net.shortfall/net.demand):0
    for(const a of running)a.energy+=watts(a)*minute*served
   }
   s.stored=nextStorage(c.kwh,s.stored,net)
   recordPV(net.pv*minute)
   s.ac+=net.pv*minute;s.used+=net.used*minute;s.load+=net.demand*minute
   if(s.charged!=null)s.charged+=net.charge*minute
   if(s.discharged!=null)s.discharged+=net.discharge*minute
   if(s.used>=threshold&&s.used-net.used*minute<threshold&&s.paybackDay==null){
    s.paybackDay=s.days+1
    s.firstPayback??={day:s.paybackDay,cents:investment}
   }
   s.loss+=storageLoss(net)
   s.feed+=net.feed*minute;s.grid+=net.grid*minute;s.shortfall+=net.shortfall*minute
   if(++s.minute===1440){
    archiveToday(s)
    s.minute=0;s.days++
    if(++s.date>operationMonthDays(s)){s.date=1;s.month=(s.month+1)%12;if(s.month===0)s.year++}
   }
   if(trial&&now(s)>=trial.end){stopWeatherTrial(s);trial=null;changed=true}
   if(s.notice&&s.notice.end<=now(s)){s.notice=null;changed=true}
   if(s.outageEnd<=now(s)&&reportIncident(s,'outage'))changed=true
   const appointment=appointments.get(s.days%365+1)
   if(s.autoEvents&&appointment?.[1]===s.minute&&startEvent(s,appointment[2],true,net.pv))changed=true
  }
  return changed
 }
 function advanceFrame(elapsed){
  if(!Number.isFinite(elapsed)||elapsed<0)return {updated:false,remaining:0}
  const end=now(s)+Math.floor(elapsed),deadline=performance.now()+5
  let updated=false
  while(now(s)<end&&!s.paused&&!s.retrofitting){
   if(advance(Math.min(180,end-now(s))))updated=true
   if(performance.now()>=deadline)break
  }
  const pending=s.paused||s.retrofitting?0:end-now(s)
  return {updated,remaining:pending+elapsed%1}
 }
 return {read,advance,advanceFrame}
}
