// Meter-side AC in W, vehicle-side energy in usable kWh. One 5-minute
// interval at 1 W consumes 1/12000 kWh. No V2H and no transfer from storage.
const defaults={enabled:false,mode:'reserve',capacity:60,initial:50,target:80,
 km:40,consumption:18,eff:90,days:5,leave:450,back:1050,phases:1,limit:3680,
 cheapFrom:1320,cheapTo:360,cheapRate:.23}
export const evModes=['fixed','solar','reserve','cheap']
export const evLimits={capacity:[1,250],initial:[0,100],target:[0,100],km:[0,1500],
 consumption:[1,100],eff:[50,100],days:[1,7],leave:[0,1435],back:[0,1435],
 limit:[0,22000],cheapFrom:[0,1435],cheapTo:[0,1435],cheapRate:[0,3]}
// Fixed phase selection. This single-phase profile uses a 16 A onboard
// charger. The modelled 3-phase ceiling is 22 kW, not an installation rating.
export const evMinimum=phases=>phases===3?4140:1380
export const evMaximum=phases=>phases===3?22000:3680
export function normalizeEV(raw){
 const ev={...defaults,enabled:raw?.enabled===true,phases:raw?.phases===3?3:1}
 if(ev.phases===3)ev.limit=11000
 if(evModes.includes(raw?.mode))ev.mode=raw.mode
 for(const [key,[lo,hi]] of Object.entries(evLimits)){
  const x=raw?.[key]
  if(Number.isFinite(x))ev[key]=Math.max(lo,Math.min(x,hi))
 }
 for(const k of ['leave','back','cheapFrom','cheapTo'])ev[k]=Math.round(ev[k]/5)*5
 ev.days=Math.round(ev.days)
 ev.limit=Math.min(ev.limit,evMaximum(ev.phases))
 return ev
}

// Each call is independent. A solar conversion feedback pass may re-evaluate
// a step many times. Only the caller commits the final SoC once per interval.
export function makeEV(raw,window=null,minutes=5){
 if(raw?.enabled!==true)return null
 const e=normalizeEV(raw),eta=e.eff/100,threshold=evMinimum(e.phases)
 const perW=minutes/60000,steps=1440/minutes
 const initial=e.capacity*e.initial/100,target=e.capacity*e.target/100
 const trip=e.km*e.consumption/100,leave=e.leave/minutes,back=e.back/minutes
 const from=e.cheapFrom/minutes,to=e.cheapTo/minutes
 const maximum=e.limit>=threshold?e.limit:0
 // Integrate the daily connection window from its start. The difference
 // works across midnight and weekends, even for a partial first step.
 const limited=window?.duration<1440
 function connected(t){
  const elapsed=t*minutes-window.start
  const day=Math.floor(elapsed/1440)
  return (day*window.duration+Math.min(window.duration,elapsed-day*1440))/minutes
 }
 function step(day,t,soc,surplus,cut=false,portion=1,offset=1-portion){
  // Monday = day 0. A night shift belongs to its departure day, including
  // Friday night into Saturday. Equal trip endpoints mean 24 h away.
  const weekday=day%7,today=weekday<e.days,previous=(weekday+6)%7<e.days
  const departure=today&&t===leave&&offset===0
  const away=leave<back?today&&t>=leave&&t<back:(today&&t>=leave)||(previous&&t<back)
  const cheap=e.mode==='cheap'&&(from<to?t>=from&&t<to:t>=from||t<to)
  const before=Number.isFinite(soc)?Math.max(0,Math.min(soc,e.capacity)):initial
  const gap=Math.max(0,target-before)
  const drive=departure?Math.min(trip,before):0
  const unmet=departure?trip-drive:0
  const miss=departure&&gap>1e-10?gap:0
  const available=Number.isFinite(surplus)?Math.max(0,surplus):0
  let power=0
  const end=t+offset+portion
  const allowed=limited?Math.max(0,Math.min(portion,connected(end)-connected(t+offset))):portion
  if(allowed>1e-10&&!away&&!cut&&maximum&&gap>1e-10){
   if(e.mode==='fixed'||cheap)power=maximum
   else if(e.mode==='solar'||e.mode==='reserve'){
    if(available>=threshold)power=Math.min(maximum,available)
    if(e.mode==='reserve'){
     // Worst case after this step: no more PV. Wait while all remaining
     // energy can still be supplied before the next planned departure.
     const daysAhead=today&&t<leave?0:weekday+1<e.days?1:7-weekday
     const next=daysAhead*steps+leave
     const remaining=limited?connected(next)-connected(end):next-end
     const required=(gap/(eta*perW)-remaining*maximum)/allowed
     if(required>1e-7)power=Math.min(maximum,Math.max(threshold,power,required))
    }
   }
  }
  // A short final interval stops on reaching the target. During the active
  // fraction, use actual concurrent PV and enforce the minimum current.
  const fraction=power?Math.min(allowed/portion,gap/(power*eta*perW*portion)):0
  const w=power*fraction,pv=Math.min(power,available)*fraction,grid=w-pv
  const gain=Math.min(gap,w*perW*portion*eta)
  const loss=w*perW*portion-gain
  return {w,pv,grid,soc:Math.min(e.capacity,before-drive+gain),away,cheap,
   drive,miss,unmet,departure,gain,loss,power,fraction}
 }
 return {initial,step}
}
