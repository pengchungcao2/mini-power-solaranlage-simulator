// All journal amounts are cents. Presenters receive euros and years. A
// missing invoice is unknown, never a free installation.
import {config,device,mod} from './rules.js'
import {baseLoad,powerCalendar} from './energy.js'
import {isOn,watts} from './room-plan.js'
import {appliances,operatingReserve,minuteBalance,nextStorage,operationMonthDays,operationYear,operationYearDays} from './operation.js'
import {commissionPanel} from './retrofit-panel.js'
import {acStorage} from './ac-retrofit.js'

const cents=n=>Number.isSafeInteger(n)&&n>=0
const nonnegative=n=>Number.isFinite(n)&&n>=0
const positive=n=>Number.isFinite(n)&&n>0
const years=(cost,saving)=>positive(cost)&&positive(saving)&&saving>=.005?cost/saving:null
const minute=1/60000
export function investmentCents(g){
 const initial=g.receipt?.cents,history=g.retrofit?.history??[]
 if(!cents(initial)||initial===0||!Array.isArray(history)||g.retrofit?.invalid)return null
 let total=initial
 for(const o of history){
  // Swap cents already include the credit. Price, credit and the individual
  // parts are explanatory lines, not additional transactions.
  if(!cents(o?.cents)||o.phase&&o.phase!=='done')return null
  total+=o.cents
 }
 // Only commissioned equipment belongs to the running installation.
 // A reservation is reported separately until the acceptance test.
 return cents(total)?total:null
}

function memo(limit){
 const data=new Map()
 return (key,calculate)=>{
  if(data.has(key))return data.get(key)
  const value=calculate()
  if(data.size>=limit)data.delete(data.keys().next().value)
  data.set(key,value)
  return value
 }
}
const skies=memo(3),forecasts=memo(36)
function demandProfile(c,s){
 const profile=Float64Array.from({length:1440},(_,t)=>baseLoad(t,c.demand))
 if(!s.home){
  const draw=appliances.reduce((sum,[id,,w])=>sum+(s.active?.includes(id)?w:0),0)
  if(draw)for(let t=0;t<1440;t++)profile[t]+=draw
  return profile
 }
 const state={active:s.active??[],minute:0}
 for(const a of s.home){
  const draw=watts(a)
  if(!draw)continue
  for(state.minute=0;state.minute<1440;state.minute++)if(isOn(state,a))profile[state.minute]+=draw
 }
 return profile
}
const schedule=s=>[s.active,s.home?.map(a=>[a.id,a.type,a.program,a.from,a.to,a.watts])]
// Same daily weather, clipping, demand, charge/discharge limits and minute
// balance as liveMeter. A forecast excludes unscheduled service outages.
// Adjacent identical representative days may only be collapsed when the
// battery returns to exactly its opening charge.
function forecast(c,s,origin){
 const {month,date,minute:start,stored}=origin
 const year=operationYear(origin)
 if(!positive(c.rate)||!positive(c.watts)||!nonnegative(c.kwh)||!nonnegative(c.demand)||
   !nonnegative(stored)||!Number.isInteger(month)||month<0||month>11||
   !Number.isInteger(date)||date<1||date>operationMonthDays(origin)||!Number.isInteger(start)||start<0||start>1439)return null
 const sky={city:c.city,azimuth:c.azimuth,tilt:c.tilt,panels:c.panels,scenery:c.scenery,physics:c.physics,
  series:c.series,watts:c.watts,weather:s.weather??c.weather,inputLimitW:c.inputLimitW,dcInputW:c.dcInputW}
 const skyKey=JSON.stringify(sky)
 const key=JSON.stringify([skyKey,c.demand,c.rate,c.mode,c.kwh,operatingReserve(c),c.batteryLimitW,c.batteryChargeLimitW,c.batteryEta,c.dcChargeW,schedule(s),origin.calendar,year,month,date,start,stored])
 return forecasts(key,()=>{
  const pv=skies(skyKey,()=>powerCalendar(sky))
  const draw=demandProfile(c,s)
  const balance=minuteBalance(c)
  let soc=Math.min(c.kwh,stored),used=0,load=0,ac=0
  // Split the anniversary projection into months, including both parts
  // of the start month. Do not restart the battery at calendar boundaries.
  const months=Array.from({length:12},()=>({ac:0,load:0,used:0,feed:0}))
  function run(m,first,end,days,firstDate=1){
   for(let d=0;d<days;d++){
    const curve=pv(m,d+firstDate)
    const opening=soc
    let self=0,production=0,demand=0,exported=0
    for(let i=first;i<end;i++){
     const net=balance(curve.ac[i],curve.surplus?.[i]??0,draw[i],soc)
     soc=nextStorage(c.kwh,soc,net)
     self+=net.used*minute
     exported+=net.feed*minute
     production+=net.pv*minute
     demand+=net.demand*minute
    }
    let repeats=1
    if(soc===opening)while(d+repeats<days&&pv(m,d+firstDate+repeats)===curve)repeats++
    used+=self*repeats;load+=demand*repeats;ac+=production*repeats
    months[m].used+=self*repeats
    months[m].load+=demand*repeats
    months[m].ac+=production*repeats
    months[m].feed+=exported*repeats
    d+=repeats-1
   }
  }
  run(month,start,1440,1,date)
  run(month,0,1440,operationMonthDays(origin)-date,date+1)
  for(let offset=1;offset<12;offset++){
   const m=(month+offset)%12
   run(m,0,1440,operationMonthDays(origin,m,year+(m<month?1:0)))
  }
  const finalDate=Math.min(date,operationMonthDays(origin,month,year+1))
  run(month,0,1440,finalDate-1)
  run(month,0,start,1,finalDate)
  const feed=months.reduce((sum,m)=>sum+m.feed,0)
  const result={used,load,ac,feed,grid:Math.max(0,load-used),annual:used*c.rate}
  if(!Object.values(result).every(nonnegative))return null
  return {...result,days:operationYearDays(origin),months:months.map(m=>({...m,grid:Math.max(0,m.load-m.used),saved:m.used*c.rate}))}
 })
}

// Keep preview changes out of the installation, including layout repairs
// performed by config() and cable routing during panel commissioning.
function snapshot(g,offer){
 const p=structuredClone(g.plan),dev=offer?.model??g.dev
 if(!p||!device(dev)||!Array.isArray(p.layout)||p.layout.length!==p.count)return null
 const built=p.layout.map((a,i)=>({...g.built?.[i],model:g.built?.[i]?.model??a.model}))
 if(!built.every(a=>mod(a.model)))return null
 return {plan:p,dev,built,receipt:offer??g.receipt,cables:[...(offer?.lengths?.mppt??g.cables??[])],
  retrofit:{history:[...(g.retrofit?.history??[])]}}
}
function settings(view,g){
 const c=config(view)
 return {...c,...g.settings,weather:g.operation?.weather??g.settings?.weather??c.weather}
}
export function planEconomics(g,offer=g.offer){
 if(!cents(offer?.cents)||!offer.cents)return null
 const view=snapshot(g,offer)
 if(!view)return null
 const c=settings(view,g),cost=offer.cents/100
 const value=forecast(c,view.plan.houseDesign??{}, {calendar:g.operation?g.operation.calendar:'civil',year:2027,month:5,date:1,minute:0,stored:c.kwh*c.reserve})
 const annual=value?.annual??null
 return {cost,investment:cost,annual,days:value?.days,payback:years(cost,annual),net:annual==null?null:annual-cost}
}
export const planningEconomics=planEconomics

function annualOrigin(s,c){
 return {...(s.start??{year:2027,month:5,date:1,minute:0}),calendar:s.calendar,stored:s.initialStored??c.kwh*c.reserve}
}
export function operationEconomics(g){
 const s=g.operation
 if(!s)return null
 const amount=investmentCents(g)
 const view=snapshot(g)
 const c=view?settings(view,g):null
 const rate=c?.rate??g.plan?.rate
 const value=c?forecast(c,s,annualOrigin(s,c)):null
 return {...currentEconomics(s,rate,amount,value?.annual),
  projection:value?{...value,rate,weather:c.weather,demand:c.demand,watts:c.watts,kwh:c.kwh,mode:c.mode,
   reserve:operatingReserve(c)}:null,
  reserved:cents(g.retrofit?.order?.cents)?g.retrofit.order.cents/100:0}
}

// Reading these counters on animation frames never prepares an energy curve.
function elapsedYears(s){
 const age=s.days*1440+s.minute-(s.start?.minute??0)
 if(s.calendar!=='civil'||!s.start)return age/525600
 const {year,month,date}=s.start
 const anniversary=y=>Date.UTC(y,month,Math.min(date,operationMonthDays(s,month,y)))
 const end=anniversary(year)+age*60000
 let last=operationYear(s)
 if(end<anniversary(last))last--
 const from=anniversary(last)
 return last-year+(end-from)/(anniversary(last+1)-from)
}
export function currentEconomics(s,rate,amount,projection){
 const investment=cents(amount)&&amount>0?amount/100:null
 const annual=nonnegative(projection)?projection:null
 const saved=nonnegative(s.used)&&positive(rate)?s.used*rate:null
 const net=investment==null||saved==null?null:saved-investment
 const paid=net==null?null:net>=0
 const elapsed=elapsedYears(s)
 return {investment,saved,net,years:nonnegative(elapsed)?elapsed:null,annual,payback:years(investment,annual),
  paid,remaining:paid?0:net==null?null:years(-net,annual),
  firstPayback:Number.isSafeInteger(s.firstPayback?.day)&&s.firstPayback.day>0&&s.firstPayback.day<=s.days+1&&
   cents(s.firstPayback.cents)&&s.firstPayback.cents>0&&s.firstPayback.cents!==amount&&investment!=null?
   {day:s.firstPayback.day,investment:s.firstPayback.cents/100}:null,
  paybackDay:paid&&amount===s.paybackCents&&Number.isInteger(s.paybackDay)?s.paybackDay:null}
}

export function comparisonEconomics(g,option,{fromStart=false}={}){
 const s=g.operation,o=option
 if(!s||!o||o.ok===false||!cents(o.cents)||!['swap','parallel','tigo','pack','panel','appliance','ac'].includes(o.kind))return null
 const view=snapshot(g)
 if(!view)return null
 const beforeConfig=settings(view,g)
 let beforeHome=s,afterHome=s
 if(o.kind==='appliance'){
  if(!o.item||!s.home||!o.item.id)return null
  beforeHome={...s,home:s.home.filter(a=>a.id!==o.item.id)}
  afterHome={...s,home:[...beforeHome.home,o.item]}
 }else{
  if(!nonnegative(o.wh)||!device(o.dev))return null
  if(o.kind==='swap')view.dev=o.dev
  if(o.kind==='ac'){
   const ac=acStorage(o.acStorage,o.acPacks)
   if(!ac||ac.wh!==o.wh||o.dev!==view.dev)return null
   if(o.pack){
    if(o.pack!=='bp7000'||beforeConfig.acStorage!==ac.id||o.acPacks!==(beforeConfig.acPacks??0)+o.quantity)return null
   }else if(beforeConfig.kwh)return null
   view.plan.acStorage=ac.id
   if(ac.packs)view.plan.acPacks=ac.packs
  }
  if(o.kind==='panel'){
   if(!(o.slots??[o]).every(a=>mod(a.model)))return null
   commissionPanel(view,o)
  }
  if(o.kind==='tigo'){
   if(!o.indices?.length||!o.indices.every(i=>view.built[i]))return null
   for(const i of o.indices)view.built[i].tigo=true
  }
  view.retrofit.history.push(o)
 }
 const afterConfig=settings(view,g)
 // Printed scenarios use the same opening SOC and date as the annual chart.
 // The shop, in contrast, quotes an upgrade as of the purchase instant.
 const origin=fromStart?annualOrigin(s,beforeConfig):s
 const a=forecast(beforeConfig,beforeHome,origin),b=forecast(afterConfig,afterHome,origin)
 if(!a||!b)return null
 const cost=o.cents/100,before=a.annual,after=b.annual
 const annual=after-before,extraBill=(b.grid-a.grid)*beforeConfig.rate
 return {cost,annual,days:a.days,net:-extraBill-cost,payback:years(cost,-extraBill),before,after,extraBill,
  gridBefore:a.grid,gridAfter:b.grid,loadBefore:a.load,loadAfter:b.load}
}
