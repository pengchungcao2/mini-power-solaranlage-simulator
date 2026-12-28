// AE111 can change both site and terminal height when adding batteries.
// The receipt is immutable. A paid cut stays on its own string if long
// enough. A short pair must be replaced as a whole, not spliced to scraps.
import {acOrderMetres,cablePlan,mc4PairCents} from './purchase.js'
import {maxCableSurvey} from './lab-spatial.js'
import {stringMap} from './wiring.js'
import {maxArray,maxPorts} from './solarbank-max-spec.js'

const usable=m=>Number.isFinite(m)&&m>0
const same=(a,b)=>Array.isArray(a)&&Array.isArray(b)&&a.length===b.length&&a.every((v,i)=>v===b[i])
function stringCuts(dc){
 const map=stringMap(dc.length,'sbmax')
 const cuts=Array(map.at(-1)+1).fill(0)
 dc.forEach((v,i)=>{cuts[map[i]]+=v})
 return cuts
}

function existingLeads(g){
 const r=g.receipt
 if(!Array.isArray(r?.lengths?.dc)||!maxArray(r.lengths.dc.length)||!r.lengths.dc.every(usable)||!Array.isArray(r.cuts)||
    !same(stringCuts(r.lengths.dc),r.cuts)||!Number.isFinite(r.lengths.net)||r.lengths.net<0)return null
 let dc=r.cuts,ac=acOrderMetres(r.lengths.net)
 for(const o of g.retrofit?.history??[]){
  if(o.kind==='pack'&&o.siteVersion===3){
   dc=o.installedCuts
   ac=o.installedAC
  }else if(o.kind==='panel'){
   // A panel order may have rebalanced the strings. Its cuts are just
   // the new pieces. finalCuts records the complete surveyed runs, but
   // a fresh measurement alone must not extend an unchanged paid lead.
   if(!Array.isArray(o.finalCuts)||!Array.isArray(o.cablesBefore)||!Array.isArray(o.cablesAfter))return null
   const before=o.cablesBefore,after=o.cablesAfter
   const ports=[...new Set(after)]
   dc=o.finalCuts.map((metres,i)=>{
    const port=ports[i]
    return before.indexOf(port)===after.indexOf(port)&&before.lastIndexOf(port)===after.lastIndexOf(port)?
     dc[i]:metres
   })
  }
 }
 return dc?.every(usable)&&usable(ac)?{dc,ac}:null
}

export function maxPackOffer(g,base){
 const reject=reason=>({...base,ok:false,reason})
 if(!maxPorts(g.cables))return reject('Leitungslängen oder Kabelrollen prüfen.')
 const next={...g,retrofit:{history:[...g.retrofit?.history??[],base]}}
 const runs=maxCableSurvey(next),paid=existingLeads(g)
 if(!runs?.complete||!runs.dc.every(usable)||!usable(runs.net)||!same(g.cables,runs.mppt))
  return reject('Kein durchgehender Leitungsweg. Anderen Standort wählen.')
 const finalCuts=stringCuts(runs.dc)
 if(!paid||paid.dc.length!==finalCuts.length)return reject('Leitungslängen oder Kabelrollen prüfen.')
 const replacedDC=[],cuts=[],installedCuts=paid.dc.slice()
 for(const [i,m] of finalCuts.entries()){
  if(m<=paid.dc[i])continue
  replacedDC.push(i+1)
  installedCuts[i]=m
  cuts.push(m)
 }
 const stock=cuts.length?cablePlan(cuts):{rolls:[]}
 if(!stock)return reject('Leitungslängen oder Kabelrollen prüfen.')
 const replacedAC=runs.net>paid.ac?acOrderMetres(runs.net):0
 const leads=stock.rolls.map(({metres,cents,sku})=>({
  lead:'dc',metres,sku,name:'NEUT 6 mm² · Rot/Schwarz 2 × '+metres+' m',price:cents
 }))
 if(cuts.length)leads.push({lead:'mc4',sku:'31002',name:2*cuts.length+' × Stäubli MC4-EVO 2 · Paar',price:2*cuts.length*mc4PairCents})
 if(replacedAC)leads.push({lead:'ac',metres:replacedAC,
  name:'AC-Leitung zum Haus · '+String(replacedAC).replace('.',',')+' m',price:replacedAC*100})
 const wiringCents=leads.reduce((sum,p)=>sum+p.price,0),left=base.left-wiringCents
 const {dc,pv,net,total,mppt}=runs
 return {...base,parts:[...base.parts,...leads],price:base.price+wiringCents,
  cents:base.cents+wiringCents,left,wiringCents,replacedDC,replacedAC,
  cuts,finalCuts,installedCuts,installedAC:replacedAC||paid.ac,lengths:{dc,pv,net,total,mppt},
  ok:left>=0,reason:left>=0?'':'Restbudget reicht nicht.'}
}

export function sameMaxSurvey(a,b){
 if(!a?.lengths||!b?.lengths||!a.installedAt||!b.installedAt)return false
 const x=a.lengths,y=b.lengths
 return ['pv','net','total'].every(k=>x[k]===y[k])&&['dc','mppt'].every(k=>same(x[k],y[k]))&&
  ['cuts','finalCuts','installedCuts','replacedDC'].every(k=>same(a[k],b[k]))&&
  ['siteVersion','installedAC','replacedAC','wiringCents'].every(k=>a[k]===b[k])
}
