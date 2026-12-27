import {garageFAQ} from './lab-garage-faq.js'
import {normalizeEV} from './ev-charge.js'
import {loadItem} from './lab-project.js'
import {compare,netBill} from './lab-energy.js'
import {reading} from './lab-profiles.js'

export const actions={
 garage:['Laden einstellen',3],pvonly:['Nur Überschuss testen',3,'solar'],reserve:['Abfahrt absichern',3,'reserve'],
 night:['Nachtstrom testen',3,'cheap'],home:['Geräte einplanen',3],backup:['Laufzeit schätzen',8],devices:['Technik prüfen',1],
 outage:['Stromausfall ansehen',4,318,228],snow:['Schnee ansehen',4,11,144],shade:['Schatten ansehen',4,165,204],
 wifi:['WLAN-Ausfall ansehen',4,165,144],heat:['Hitze ansehen',4,191,144],site:['Standort wählen',2]
}
export const questions=garageFAQ
export function prepareTrial(p,action){
 const target=actions[action]
 if(!target)throw Error('Unbekannte Übung')
 const [,tab,x,step]=target
 const copy=structuredClone(p)
 if(tab===3&&action!=='home')copy.ev=normalizeEV({...p.ev,enabled:true,...(x?{mode:x}:{})})
 if(tab===4)copy.incident=action
 return {plan:copy,tab,...(tab===4?{day:x,step}:{})}
}
// Keep every other household load, car, roof and tariff unchanged. The two
// hypothetical 2 h cycles replace one dishwasher in variant A only.
export function dishTest(p,catalog,hour=13){
 const begin=Math.max(8,Math.min(19,Math.trunc(hour)))
 const plans=[19,begin].map(h=>{
  const q=structuredClone(p)
  q.rigs=q.rigs.slice(0,1)
  const i=q.home.findIndex(a=>a.type==='dish')
  if(i<0&&q.home.length>=60)return null
  const idx=i<0?q.home.length:i
  const rig=q.rigs[0]
  if(rig.study?.home)rig.study.home=rig.study.home.filter(a=>a.index!==idx)
  const offset=rig.study?.shift??q.shift
  const original=q.home[idx]??loadItem('dish')
  const watts=i<0?480:original.w
  const from=(h*60-offset+1440)%1440
  q.home[idx]={...original,on:true,w:watts,from,to:(from+120)%1440,manual:false}
  return q
 })
 if(!plans[0]||reading(p)&&!p.addHome)return {error:'Für diesen Test braucht A einen freien Geräteplatz und einen Haushalt ohne bereits eingerechneten Spülgang. Prüfe das Lastprofil unter Haushalt.'}
 const [before,after]=plans.map(q=>compare(q,catalog).runs[0])
 if(before.error||after.error)return {error:'Bitte zuerst die Technik von A prüfen.'}
 const a=before.year,b=after.year
 const sameTrips=(x,y)=>!p.ev.enabled||Math.abs(x.evEnd-y.evEnd)<.01&&Math.abs(x.evDrive-y.evDrive)<.01&&x.evShort===y.evShort
 const valid=Math.abs(a.load-b.load)<.01&&Math.abs(a.short-b.short)<.01&&Math.abs(a.change-b.change)<.01&&sameTrips(a,b)
 const summary=before.days.map((d,i)=>netBill(d.e,p)-netBill(after.days[i].e,p))
 const power=after.plan.home.find(a=>a.type==='dish').w*after.plan.loadScale/100
 if(!(power>0))return {error:'Bitte eine positive Leistung für den Geschirrspüler einstellen.'}
 return {before,after,begin,power,valid,summary,year:netBill(a,p)-netBill(b,p),pvGain:a.grid-b.grid}
}

// No appliance or household energy is borrowed to cover an unmade trip.
// The final battery state must be shown next to net costs before ranking.
export function compareCharging(p,catalog){
 if(!p.ev?.enabled)return []
 return ['fixed','solar','reserve','cheap'].map(mode=>{
  const q={...p,ev:{...p.ev,mode},rigs:[p.rigs[0]]}
  const run=compare(q,catalog).runs[0]
  if(run.error)return {mode,error:run.error}
  const {evPv,evGrid,evAc,evDrive,evDepartures,evShort,evUnmet,evEnd,evCost,bill,change,short}=run.year
  const gap=run.days.findIndex(day=>day.e.evUnmet>1e-6)
  return {mode,evPv,evGrid,evAc,evDrive,evDepartures,evShort,evUnmet,evEnd,evCost,bill,change,short,gap}
 })
}
export function eventTime(run,day,step,kind){
 if(!run?.year)return
 const track=kind==='pvcharge'?'evPv':'evAc'
 if(kind!=='arrival'&&run.year[track]<.000001)return
 if(kind==='arrival'&&run.year.evDepartures===0)return
 // Skip whole days whenever the ledger rules out a matching interval.
 const test=x=>kind==='arrival'?!x.evAway:kind==='pvcharge'?x.evPv>.001:x.evW>.001
 const at=run.curve(day)[step]
 let ready=!!at&&!test(at)
 for(let k=0;k<=365;k++){
  const d=(day+k)%365
  if(kind!=='arrival'&&run.days[d].e[track]<=0){ready=true;continue}
  if(kind==='arrival'&&!ready&&!run.days[d].e.evDepartures)continue
  const frames=run.curve(d)
  const begin=k===0?step+1:0,end=k===365?step+1:288
  for(let i=begin;i<end;i++){
   const x=frames[i]
   const on=test(x)
   if(ready&&on)return {day:d,step:i}
   ready=!on
  }
 }
}
