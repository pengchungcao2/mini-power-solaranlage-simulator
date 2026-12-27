import {daylight} from './lab-daylight.js'
import {solarVector} from './energy.js'
import {observationYear} from './lab-weather.js'
import {reading} from './lab-profiles.js'
import {active} from './lab-project.js'
import {projectFor} from './lab-variation.js'
import {netBill} from './lab-energy.js'
const kWh=1/12000
// Timestamps mark the beginning of each 5-minute bin. The counter reports the
// sum through the end of that bin, including the last interval on 31 December.
export function playback(source,i,r){
 // Replay the same appliance schedules and prices used for the annual run.
 const p=r.plan??projectFor(source,source.rigs[i]),frame=frameReader(p)
 const base=[{euros:0,pv:0,used:0,bill:0,grid:0,feed:0,load:0}]
 for(const {e} of r.days||[]){
  const b=base[base.length-1]
  base.push({euros:b.euros+e.euros,pv:b.pv+e.solar-e.derate,used:b.used+e.direct+e.out,
   bill:b.bill+netBill(e,p),grid:b.grid+e.grid,feed:b.feed+e.feed,load:b.load+e.load})
 }
 let cache=-1,frames=[]
 function traceDay(day){
  const values={...base[day]}
  frames=r.curve(day).map(x=>{
   const rateDelta=(x.evRate??p.rate)-p.rate
   const net=x.grid*p.rate-x.feed*p.tariff+(x.evGrid??0)*rateDelta
   const benefit=(x.load-x.short)*p.rate+(x.evW??0)*rateDelta-net
   values.euros+=benefit*kWh
   values.pv+=x.available*kWh
   values.used+=x.used*kWh
   values.grid+=x.grid*kWh
   values.feed+=x.feed*kWh
   values.load+=x.load*kWh
   values.bill+=net*kWh
   return {trace:x,weather:r.days[day].weather,netPerHour:net/1000,savedPerHour:benefit/1000,...values}
  })
  cache=day
 }
 function at(day,step){
  if(!r.days)return frame(day,step*5)
  if(cache!==day)traceDay(day)
  const f=frames[step]
  return frame(day,step*5,r.days[day].m,f,r.panelWatts(day,step,f.trace.available))
 }
 return {p,at}
}

// Both the annual replay and the synchronized live view use the same
// solar geometry and active appliance list for each displayed interval.
export function frameReader(p,interval=5){
 const observations=observationYear(p)
 const a=p.azimuth*Math.PI/180, ca=Math.cos(a),sa=Math.sin(a)
 const home=(!reading(p)||p.addHome)?p.home:[]
 return function(day,minute,month,frame,perPanel){
  const observation=observations?.[day]??(p.weather==='normal'?{normal:true,doy:day+1}:null)
  const {up,south,west}=solarVector(p.city,month??new Date(Date.UTC(2023,0,day+1)).getUTCMonth(),minute+(interval===1?0:interval/2),observation)
  const sun={x:west*ca-south*sa,y:up,z:south*ca+west*sa,light:Math.min(1,Math.max(0,(up+.06)*2))}
  Object.assign(sun,daylight(p,day,minute,sun))
  if(!frame)return {minute,day,sun,trace:{},perPanel:[],activeLoads:[]}
  const trace=frame.trace
  const activeLoads=[]
  if(!trace.outage&&!trace.short&&p.loadScale>0)home.forEach((v,index)=>{
   if(p.ev?.enabled===true&&v.type==='wallbox')return
   let ticks=0
   for(let j=0;j<interval;j++)if(active(v,(minute+1440+j-p.shift)%1440))ticks++
   if(ticks)activeLoads.push({...v,index,watts:v.w*p.loadScale/100*ticks/interval})
  })
  return {...frame,minute,day,sun,perPanel,activeLoads,outage:trace.outage}
 }
}
