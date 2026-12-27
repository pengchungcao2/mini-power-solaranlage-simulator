// A live copy of a running installation uses the game's meter. Standalone
// files, custom lab studies and observed weather retain the lab model.
import {baseLoad,dayModel,daysInMonth} from './energy.js'
import {minuteBalance,minuteProfile,nextStorage,storageLoss} from './operation.js'
import {acStorage} from './ac-retrofit.js'
import {active} from './lab-project.js'
import {frameReader} from './lab-playback.js'
import {passForModel} from './lab-home-catalog.js'
import {inputWatts} from './bank-spec.js'
import {device,seriesCount} from './rules.js'
import {map0Pair} from './huawei-map0.js'

const minute=1/60000
const monthByDay=Array.from({length:12},(_,m)=>Array(daysInMonth(m)).fill(m)).flat()

function configuration(p,v){
 const panels=p.panels.map(a=>({...a,azimuth:p.azimuth+a.angle}))
 const series=device(p.dev)?.strings&&panels.length>=5
 const dc=v.route==='dc'&&Number.isFinite(v.pvMax)
 // On workshop and MAP0 inverters replace the bundled loss estimate with
 // the study's other losses and tested or documented EU conversion.
 // dayModel still applies the single game factor after AC clipping.
 const physics=!v.integrated&&(passForModel(v.i?.id)||map0Pair(v.i?.id))?
  {otherLoss:100*(1-(1-p.otherLoss/100)*v.direct.at(0))}:undefined
 return {city:p.city,azimuth:p.azimuth,tilt:p.tilt,weather:p.weather,panels,scenery:p.scenery,
  physics,
  series:series?seriesCount(panels.length,p.dev):0,inputLimitW:inputWatts(v.integrated?v.b?.id:null),
  watts:v.ac,kwh:v.cap,reserve:p.reserve/100,mode:p.storageMode??'auto',
  batteryEta:v.route==='ac'?acStorage(v.b?.id)?.eta:undefined,
  dcInputW:dc?v.pvMax:0,dcChargeW:dc?v.chargeLimit:0,batteryLimitW:v.dischargeLimit}
}

// Keep only the minute inputs for a representative day of each visited
// month. The full panel curves are needed only at the displayed instant.
function skyFor(c,skies){
 const {city,azimuth,tilt,weather,panels,scenery,series,inputLimitW,watts,dcInputW}=c
 const key=JSON.stringify([city,azimuth,tilt,weather,panels,scenery,series,inputLimitW,watts,dcInputW,c.physics])
 if(skies.has(key))return skies.get(key)
 const profiles=[]
 let current,day
 function curve(m){
  if(current!==m){day=dayModel(c,m);current=m}
  return day
 }
 const sky={read:(m,t)=>curve(m).at(t),profile:m=>profiles[m]??=minuteProfile(curve(m),dcInputW>watts)}
 if(skies.size>=6)skies.delete(skies.keys().next().value)
 skies.set(key,sky)
 return sky
}

export function operatingSimulator(p,v,skies,start,initial,civil){
 const c=configuration(p,v),capacity=c.kwh,reserve=c.reserve*capacity
 // An AC battery has its own output. The PV curve still clips at the
 // external inverter's rating, while discharge shares the house limit.
 const balance=v.acMeterLimit?{...c,watts:v.acMeterLimit}:c
 const cycle=passForModel(v.b?.id)?v.cycle:null
 const flow=minuteBalance(balance,cycle),read=frameReader(p,1),sky=skyFor(c,skies)
 const load=Float64Array.from({length:1440},(_,t)=>{
  let draw=0
  for(const a of p.home)if(active(a,t))draw+=a.w
  return baseLoad(t,p.demand)+draw
 })
 // New installations follow the civil calendar. Older saves continue
 // with the original 365-day weather cycle and keep their opening charge.
 const date=new Date(start.start),m=date.getUTCMonth()
 const firstDay=monthByDay.indexOf(m)+Math.min(date.getUTCDate(),daysInMonth(m))-1
 const month=i=>civil?new Date(start.start+i*86400000).getUTCMonth():monthByDay[(firstDay+i)%365]
 const seed=Math.max(0,Math.min(capacity,Number.isFinite(initial)?initial:reserve))
 const openings=[{stored:seed,pv:0,load:0,used:0,grid:0,feed:0,charge:0,out:0,loss:0}]
 function advance(row,index,from,end){
  const {ac,surplus}=sky.profile(month(index))
  for(let t=from;t<end;t++){
   const net=flow(ac[t],surplus?.[t]??0,load[t],row.stored)
   row.stored=nextStorage(capacity,row.stored,net)
   row.pv+=net.pv*minute
   row.load+=net.demand*minute
   row.used+=net.used*minute
   row.grid+=net.grid*minute
   row.feed+=net.feed*minute
   row.charge+=net.charge*minute
   row.out+=net.discharge*minute
   row.loss+=storageLoss(net)
  }
 }
 let cursor=-1,from=0,row
 function prepare(index){
  for(let i=openings.length-1;i<index;i++){
   const next={...openings[i]}
   advance(next,i,i?0:start.minute,1440)
   openings.push(next)
  }
 }
 function at(index,calendar,time){
  prepare(index)
  const t=Math.floor(time)
  if(cursor!==index||from>t){
   cursor=index;from=index?0:start.minute;row={...openings[index]}
  }
  advance(row,index,from,t)
  from=t
  const sample=sky.read(month(index),t),net=flow(sample.ac,sample.dcSurplus,load[t],row.stored)
  const available=sample.ac+sample.limited
  const pvAC=net.pv-(v.route==='dc'?net.charge:0)
  const stored=row.stored,locked=p.storageMode==='direct'?stored:Math.min(stored,reserve)
  const trace={w:available,available,pvAC,ac:pvAC+net.discharge,charge:net.charge,out:net.discharge,
   used:net.used,grid:net.grid,feed:net.feed,load:net.demand,short:0,outage:false,cable:0,
   curtailed:Math.max(0,available-net.pv),soc:stored-locked}
  const euros=row.used*p.rate
  const frame=read(calendar.profile,t,month(index),{...row,trace,euros,bill:row.grid*p.rate,
   netPerHour:net.grid*p.rate/1000,savedPerHour:net.used*p.rate/1000},sample.panels)
  return {frame,watts:net.pv,kWh:row.pv,euros,stored,locked,capacity,soc:capacity?stored/capacity*100:0}
 }
 return Object.assign(at,{prepare})
}
