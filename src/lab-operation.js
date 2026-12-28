// A live copy of a running installation uses the game's meter. Standalone
// files, custom lab studies and observed weather retain the lab model.
import {baseLoad,dayModel,daysInMonth,powerCalendar} from './energy.js'
import {weatherDay,weatherKind} from './weather-history.js'
import {minuteBalance,nextStorage,storageLoss} from './operation.js'
import {acStorage} from './ac-retrofit.js'
import {active} from './lab-project.js'
import {frameReader} from './lab-playback.js'
import {passForModel} from './lab-home-catalog.js'
import {inputWatts} from './bank-spec.js'
import {maxArray} from './solarbank-max-spec.js'
import {maxSeries} from './lab-spatial.js'
import {device,seriesCount} from './rules.js'
import {map0Pair} from './huawei-map0.js'
import {makeEV} from './ev-charge.js'

const minute=1/60000
const monthByDay=Array.from({length:12},(_,m)=>Array(daysInMonth(m)).fill(m)).flat()

function configuration(p,v){
 const panels=p.panels.map(a=>({...a,azimuth:p.azimuth+a.angle}))
 const dev=v.integrated&&v.b?.id==='sbmax'?'sbmax':p.dev
 const series=dev==='sbmax'?v.integrated&&v.b?.id==='sbmax'&&maxArray(panels.length):device(dev)?.strings&&panels.length>=5
 const dc=v.route==='dc'&&Number.isFinite(v.pvMax)
 // On workshop and MAP0 inverters replace the bundled loss estimate with
 // the study's other losses and tested or documented EU conversion.
 // dayModel still applies the single game factor after AC clipping.
 const physics=!v.integrated&&(passForModel(v.i?.id)||map0Pair(v.i?.id))?
  {otherLoss:100*(1-(1-p.otherLoss/100)*v.direct.at(0))}:undefined
 return {city:p.city,azimuth:p.azimuth,tilt:p.tilt,weather:p.weather,panels,scenery:p.scenery,
  physics,
  series:series?seriesCount(panels.length,dev):0,inputLimitW:inputWatts(v.integrated?v.b?.id:null),
  seriesPanels:series&&dev==='sbmax'?maxSeries(p.spatial,panels.length)?.map(r=>r.indices):undefined,
  watts:v.ac,kwh:v.cap,reserve:p.reserve/100,mode:p.storageMode??'auto',
  batteryEta:v.route==='ac'?acStorage(v.b?.id)?.eta:undefined,
  ...(v.acStorage==='sbmaxac'?{batteryChargeLimitW:v.chargeLimit}:{}),
  dcInputW:dc?v.pvMax:0,dcChargeW:dc?v.chargeLimit:0,batteryLimitW:v.dischargeLimit}
}

// Cache the minute inputs once per calendar day across identical lanes.
// The full panel curves are needed only at the displayed instant.
function skyFor(c,skies){
 const {city,azimuth,tilt,weather,panels,scenery,series,inputLimitW,watts,dcInputW}=c
 const key=JSON.stringify([city,azimuth,tilt,weather,panels,scenery,series,c.seriesPanels,inputLimitW,watts,dcInputW,c.physics])
 if(skies.has(key))return skies.get(key)
 let current,day
 function curve(m,d){
  const index=32*m+weatherDay(m,d,weather)
  if(current!==index){day=dayModel(c,m,d);current=index}
  return day
 }
 const sky={read:(m,d,t)=>curve(m,d).at(t),profile:powerCalendar(c)}
 if(skies.size>=3)skies.delete(skies.keys().next().value)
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
 const car=makeEV(p.ev,p.chargeWindow,1)
 const rate=car&&p.ev.mode==='cheap'?p.ev.cheapRate:p.rate
 const tariff=p.tariff??0
 const today=(new Date(start.start).getUTCDay()+6)%7
 const appliances=p.home.filter(a=>a.on&&(!car||a.type!=='wallbox'))
 const load=Float64Array.from({length:1440},(_,t)=>{
  let draw=t<420||t>=1320?p.night:0
  for(const a of appliances)if(active(a,(t+1440-p.shift)%1440))draw+=a.w*p.loadScale/100
  return baseLoad(t,p.demand)+draw
 })
 // New installations follow the civil calendar. Older saves continue
 // with the original 365-day weather cycle and keep their opening charge.
 const date=new Date(start.start),m=date.getUTCMonth()
 const firstDay=monthByDay.indexOf(m)+Math.min(date.getUTCDate(),daysInMonth(m))-1
 function dayOfRun(i){
  if(civil){
   const day=new Date(start.start+i*86400000)
   return [day.getUTCMonth(),day.getUTCDate()]
  }
  const doy=(firstDay+i)%365,month=monthByDay[doy]
  return [month,doy-monthByDay.indexOf(month)+1]
 }
 const seed=Math.max(0,Math.min(capacity,Number.isFinite(initial)?initial:reserve))
 const openings=[{stored:seed,pv:0,load:0,used:0,grid:0,feed:0,charge:0,out:0,loss:0,
  ...(car?{car:car.initial,evGrid:0,evPv:0,evAc:0,evDrive:0,evUnmet:0}: {})}]
 // The vehicle receives the residual AC export, never a second claim on
 // energy already used by the home or flowing into the stationary battery.
 function withCar(net,index,t,row){
  const ev=car.step(today+index,t,row.car,net.feed)
  net.demand+=ev.w
  net.used+=ev.pv
  net.grid+=ev.grid
  net.feed-=ev.pv
  return ev
 }
 function advance(row,index,from,end){
  const {ac,surplus}=sky.profile(...dayOfRun(index))
  for(let t=from;t<end;t++){
   const net=flow(ac[t],surplus?.[t]??0,load[t],row.stored)
   if(car){
    const ev=withCar(net,index,t,row)
    row.car=ev.soc
    row.evGrid+=ev.grid*minute
    row.evPv+=ev.pv*minute
    row.evAc+=ev.w*minute
    row.evDrive+=ev.drive
    row.evUnmet+=ev.unmet
   }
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
  const [month,date]=dayOfRun(index)
  const sample=sky.read(month,date,t),net=flow(sample.ac,sample.dcSurplus,load[t],row.stored)
  const ev=car&&withCar(net,index,t,row)
  const available=sample.ac+sample.limited
  const pvAC=net.pv-(v.route==='dc'?net.charge:0)
  const stored=row.stored,locked=p.storageMode==='direct'?stored:Math.min(stored,reserve)
  const trace={w:available,available,pvAC,ac:pvAC+net.discharge,charge:net.charge,out:net.discharge,
   used:net.used,grid:net.grid,feed:net.feed,load:net.demand,short:0,outage:false,cable:0,
   curtailed:Math.max(0,available-net.pv),soc:stored-locked,
   ...(ev?{evW:ev.w,evPv:ev.pv,evGrid:ev.grid,evSoc:row.car,evAway:ev.away,evCheap:ev.cheap,evRate:rate,
    evPower:ev.power,evFraction:ev.fraction,evDeparture:ev.departure,evDrive:ev.drive,
    evMiss:ev.miss,evUnmet:ev.unmet,evGain:ev.gain,evLoss:ev.loss}:{})}
  const delta=rate-p.rate
  const euros=row.used*p.rate+row.feed*tariff+(row.evPv??0)*delta
  const bill=row.grid*p.rate-row.feed*tariff+(row.evGrid??0)*delta
  const ordinal=weatherDay(month,date,c.weather)
  const frame=read(ordinal<0?calendar.profile:ordinal,t,month,{...row,trace,euros,bill,weather:weatherKind(c.city,month,date,c.weather),
   netPerHour:(net.grid*p.rate-net.feed*tariff+(ev?.grid??0)*delta)/1000,
   savedPerHour:(net.used*p.rate+net.feed*tariff+(ev?.pv??0)*delta)/1000},sample.panels)
  return {frame,watts:net.pv,kWh:row.pv,euros,stored,locked,capacity,soc:capacity?stored/capacity*100:0}
 }
 return Object.assign(at,{prepare})
}
