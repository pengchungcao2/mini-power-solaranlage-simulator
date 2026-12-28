import {sb3ComparisonWatts} from './bank-spec.js'
import {resolveScenario} from './lab-fleet.js'

export function liveRating(p,r,catalog,v,approvedWatts){
 // A dedicated circuit only changes the A17E2, not the retained PV
 // inverter(s). A saved project limit is never an in-game signature.
 if(v.acStorage==='sbmaxac'){
  const max=v.i.id==='bdm600x'?v.acPvLimit:v.b.acOut
  if(approvedWatts===p.limit&&approvedWatts>800&&approvedWatts<=max){
   v.chargeLimit=v.b.acIn
   v.dischargeLimit=v.acMeterLimit=approvedWatts
  }
  return max
 }
 const full=resolveScenario({...p,limit:500000},r,catalog)
 let pv=full.ac,discharge=full.dischargeLimit
 // The signed E2700 Pro comparison leaves the catalogue rating, Power
 // Dock model and any separate PV inverter unchanged.
 if(full.b?.id==='sb3pro'&&!full.fleet){
  const max=sb3ComparisonWatts
  if(full.integrated)pv=max
  discharge=Math.min(max,r.discharge||max)
  if(approvedWatts===p.limit&&approvedWatts>800&&approvedWatts<=Math.max(pv,discharge)){
   if(full.integrated)v.ac=Math.min(p.limit,pv)
   v.dischargeLimit=Math.min(p.limit,discharge)
  }
 }
 // Only the live game has this STREAM rule. Count identified modules, never
 // infer an expansion from a custom kWh entry or boost a separate PV inverter.
 if(full.b?.id==='stream5000'){
  const extra=full.fleet?full.plant?.towers?.filter(t=>t.key==='stream5000'&&t.packs.includes('stream5000ext')).length:
   Number(full.units?.stream5000ext>0||!!full.extra&&full.selected?.id==='stream5000ext')
  if(extra){
   if(full.integrated)pv+=500*extra
   if(!r.discharge)discharge+=500*extra
   v.ac=Math.min(p.limit,pv)
   v.dischargeLimit=Math.min(p.limit,discharge)
  }
 }
 // On an AC retrofit the PV inverter and storage have distinct ratings.
 // The adjustable limit is shared by the two paths at the house meter.
 if(v.route==='ac'&&v.dischargeLimit>v.ac)v.acMeterLimit=p.limit
 return Math.floor(v.route==='ac'?Math.max(pv,discharge):pv)
}

const npc='Mila · Elektrikerin (NPC)'
const heading='MINI POWER · SPIELSIMULATION · KEIN ECHTER NACHWEIS'
export const acDeviceName=v=>v.acStorage?v.label:[!v.integrated&&v.i?.name,v.has&&v.label].filter(Boolean).join(' + ')
function documentFor(lane,i,watts,date){
 const {p,run,acWatts}=lane,v=run.rig
 const towers=lane.pack.towers?.map((t,j)=>'Turm '+(j+1)+' · '+t.name+' · '+
  (t.rows.filter(r=>r.count).map(r=>r.name+' × '+r.count).join(', ')||'ohne Zusatzakku')).join('\n')
 const lines=[
  'Anlage '+'ABC'[i]+' · '+date+' (Spielzeit)',
  acDeviceName(v),towers,
  v.acStorage==='sbmaxac'&&'Eigener Stromkreis im Test',
  p.panels.length+' PV-Module · '+p.panels.reduce((s,x)=>s+x.wp,0)+' Wp',
  'AC-Grenze im Test · '+acWatts+' W → '+watts+' W',
  'Nur für diese Konfiguration im Spiel. Keine reale Unterschrift oder Anmeldung.'
 ].filter(Boolean).join('\n')
 return Object.freeze({i,watts,signed:false,lines,heading})
}
export function acFileText(doc){
 return [doc.heading,doc.lines,doc.signed?'Im Spiel unterschrieben von '+npc:'Unterschrift ausstehend · '+npc+'\nKeine Freigabe'].join('\n\n')
}

// Signatures are in-memory game actions. Only the exact document issued
// for this lane may be signed. A file read from disk confers no authority.
export function acApprovals(live,commit){
 const drafts=new Map(),approved=new Map()
 const valid=(i,w)=>{
  const lane=live.lanes[i]
  return Number.isInteger(i)&&lane&&!lane.error&&Number.isInteger(w)&&w>=1&&w<=lane.acMax
 }
 function request(i,w){
  if(!valid(i,w)||w<=800)return null
  const doc=documentFor(live.lanes[i],i,w,[live.date,live.month,live.year].join('.'))
  drafts.set(i,doc)
  return doc
 }
 function sign(doc){
  if(!doc||doc.signed||drafts.get(doc.i)!==doc||!valid(doc.i,doc.watts))return null
  const signed=Object.freeze({...doc,signed:true})
  drafts.set(doc.i,signed)
  return signed
 }
 function clear(i){drafts.delete(i);approved.delete(i)}
 function apply(i,w,doc){
  if(!valid(i,w))return false
  if(w>800&&(!doc?.signed||doc.i!==i||doc.watts!==w||drafts.get(i)!==doc))return false
  commit(i,w)
  clear(i)
  if(w>800)approved.set(i,doc)
  return true
 }
 return {request,sign,apply,clear,cancel:i=>drafts.delete(i),current:i=>approved.get(i)}
}
