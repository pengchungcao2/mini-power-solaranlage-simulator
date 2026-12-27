// The live experiment owns its own schedule. No furniture, trips, readings or
// positions are added to the original project, its save or the upgrade quote.
import {furniture,titleFor} from './room-plan.js'
import {active,loadItem} from './lab-project.js'
import {reading} from './lab-profiles.js'
import {normalizeEV} from './ev-charge.js'

const clock=t=>(t+1440)%1440
const span=(start,end)=>clock(end-start)||1440
const timestamp=t=>Number.isInteger(t)&&t>=0&&t<1440
const frozen=rows=>Object.freeze(rows.map(row=>Object.freeze(row)))

function initialPlan(p){
 const ev=normalizeEV(p.ev),included=!reading(p)||p.addHome
 function row(a,index){
  const installed=index!=null
  const start=clock(a.from+(installed?p.shift:0))
  const duration=a.manual&&a.on?1440:span(a.from,a.to)
  return {id:installed?'home-'+index:'add-'+a.type,type:a.type,installed,ev:false,
   name:installed?titleFor(a,p.home):furniture[a.type][0],
   watts:installed&&p.loadScale>0?a.w*p.loadScale/100:a.w,
   enabled:!!(installed&&included&&a.on&&p.loadScale>0&&!(ev.enabled&&a.type==='wallbox')),
   start,duration,end:clock(start+duration)}
 }
 const rows=p.home.map(row)
 const used=new Set(rows.map(r=>r.type))
 for(const [type,[,w]] of Object.entries(furniture))if(w>0&&!used.has(type))rows.push(row(loadItem(type)))
 rows.push({id:'ev',type:'ev',name:'E-Auto',ev:true,dynamic:true,installed:ev.enabled,enabled:ev.enabled,
  watts:ev.limit,start:0,end:0,duration:1440,mode:ev.mode})
 return frozen(rows)
}

// Retain the five-minute solar and meter samples. Split only bins crossed
// by a switch or by the experiment's anniversary. A one-minute appliance
// then never starts early or gets diluted into a five-minute load.
export function liveLoadSlices(p,minute){
 if(!p.chargeWindow)return null
 const boundaries=new Set([minute])
 const enabled=p.home.filter(a=>a.on)
 for(const a of enabled){boundaries.add(a.from);boundaries.add(a.to)}
 if(p.ev.enabled){
  const {start,duration}=p.chargeWindow
  boundaries.add(start);boundaries.add(clock(start+duration))
 }
 const partial=[...boundaries].filter(t=>t%5)
 if(!partial.length)return null
 const slices=[]
 const power=t=>enabled.reduce((sum,a)=>sum+(active(a,t)?a.w:0),0)
 for(let begin=0;begin<1440;begin+=5){
  const ends=partial.filter(t=>t>begin&&t<begin+5).sort((a,b)=>a-b)
  let average=0
  if(ends.length)for(let t=begin;t<begin+5;t++)average+=power(t)/5
  let from=begin
  for(const end of [...ends,begin+5]){
   slices.push({step:begin/5,begin:from,end,adjust:ends.length?power(from)-average:0})
   from=end
  }
 }
 return slices
}

function revise(rows,changes){
 if(!Array.isArray(changes))return null
 const edits=new Map()
 for(const edit of changes){
  if(!edit||edits.has(edit.id)||!rows.some(r=>r.id===edit.id))return null
  if(Object.keys(edit).some(k=>!['id','enabled','start','end','duration'].includes(k)))return null
  if('enabled' in edit&&typeof edit.enabled!=='boolean')return null
  if('start' in edit&&!timestamp(edit.start)||'end' in edit&&!timestamp(edit.end))return null
  if('duration' in edit&&(!Number.isInteger(edit.duration)||edit.duration<=0||edit.duration>1440))return null
  if('end' in edit&&'duration' in edit&&span(edit.start??rows.find(r=>r.id===edit.id).start,edit.end)!==edit.duration)return null
  edits.set(edit.id,edit)
 }
 // The detailed vehicle model already owns its charger. Turning on a
 // standalone wallbox instead switches that model off, and vice versa.
 const standalone=rows.some(r=>r.type==='wallbox'&&edits.get(r.id)?.enabled)
 const useEV=edits.get('ev')?.enabled??(!standalone&&rows.at(-1).enabled)
 return frozen(rows.map(r=>{
  const edit=edits.get(r.id),start=edit?.start??r.start
  const duration=edit?.end!=null?span(start,edit.end):edit?.duration??r.duration
  const enabled=r.ev?useEV:r.type==='wallbox'&&useEV?false:edit?.enabled??r.enabled
  return {...r,start,duration,end:clock(start+duration),enabled}
 }))
}

export function attachLiveLoads(live,projects,replay){
 const original=projects.map(({home,ev,night,shift,loadScale,addHome})=>({home,ev,night,shift,loadScale,addHome}))
 const initial=initialPlan(projects[0])
 let current=initial
 Object.defineProperty(live,'loadPlan',{get:()=>current})
 function apply(next){
  if(!next||live.upgrade)return false
  const base=original[0]
  const car=next.at(-1)
  for(const [i,p] of projects.entries()){
   if(next===initial){
    Object.assign(p,original[i])
    delete p.chargeWindow
   }else{
    p.home=[]
    next.forEach((row,index)=>{
     if(row.ev||!row.installed&&!row.enabled)return
     const a=row.installed?base.home[index]:loadItem(row.type)
     p.home.push({...a,w:row.watts,from:row.start,to:row.end,on:row.enabled,manual:false})
    })
    // The visible rows already include the reference lane's time shift and
    // effective wattage. A/B/C must not apply individual modifiers again.
    p.shift=0;p.loadScale=100;p.night=base.night
    p.addHome=base.addHome||!!reading(p)&&p.home.some(a=>a.on)
    p.ev={...base.ev,enabled:car.enabled}
    p.chargeWindow={start:car.start,duration:car.duration}
   }
  }
  current=next
  return replay()
 }
 live.setLoads=changes=>Array.isArray(changes)&&!changes.length?true:apply(revise(current,changes))
 live.setLoad=(id,change)=>!!change&&typeof change==='object'&&live.setLoads([{...change,id}])
 live.resetLoads=()=>apply(initial)
}
