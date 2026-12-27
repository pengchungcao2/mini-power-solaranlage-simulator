import {device,initialRig} from './rules.js'
import {validBankGroups} from './retrofit-towers.js'
import {groupedInputs,stringRows,bothMicros} from './wiring.js'

export const threeWayWarning='Nur im Spiel. Bei drei der 500-W-Module an einem Eingang ist der Strom zu hoch. Nicht nachbauen!'

// One connector per planned input. Parallel MPPT groups are independent
// of the series string layout used for the larger inverters.
export function leadRows(g){
 if(device(g.dev).strings)return stringRows(g.plan,g.dev)
 if(groupedInputs(g)){
  const ports=g.receipt?g.plan.design?.cables:g.cables
  if(ports?.length===g.plan.count&&validBankGroups(ports,g.dev)){
   return [...new Set(ports)].map(port=>{
    const panels=ports.flatMap((p,i)=>port===p?[i]:[])
    return {panels,first:panels[0],last:panels.at(-1),size:panels.length,
     label:(panels.length===1?'Modul ':'Module ')+panels.map(i=>i+1).join(' + ')}
   })
  }
 }
 if(groupedInputs(g))return stringRows(g.plan,g.dev).map(row=>({...row,label:row.first===row.last?
  'Modul '+(row.first+1):'Module '+(row.first+1)+'–'+(row.last+1)}))
 return g.cables.map((_,i)=>({first:i,last:i,label:'Modul '+(i+1)}))
}

// An unpaid plan can refer to an earlier multi-unit offer or to a different
// type of input layout. Keep the chosen location and request a fresh route.
export function resetIncompatibleInputs(g){
 const d=device(g.dev)
 if(g.receipt||!d||!(groupedInputs(g)||d.strings||d.micros))return false
 const pending=d.micros?g.cables.every(Boolean)&&!bothMicros(g):g.activeCable!=null&&g.activeCable!=='ac'
 if(!pending&&!g.cables.some(Boolean))return false
 const used=new Set()
 for(const {first,last,panels} of leadRows(g)){
  const port=g.cables[last]
  if(pending||port&&(!Number.isInteger(port)||port<1||port>d.ports||used.has(port))||
   !(panels?panels.map(i=>g.cables[i]):g.cables.slice(first,last+1)).every(c=>c===port)){
   g.cables.fill(null)
   g.tracks=[];g.bends=[];g.routeBends=[]
   g.activeCable=g.pendingPort=g.wireUndo=g.offer=null
   g.readyAC=false
   if(['order','route','wirePlan'].includes(g.phase))g.phase='wire'
   return true
  }
  if(port)used.add(port)
 }
 return false
}

// The physical PV label starts at one on each housing. Mixed HMS systems
// have two inputs on the first unit and four on the second.
export function portFromKey(g,n){
 const pair=device(g.dev)?.micros
 if(pair){
  const first=device(pair[0]).ports
  if(g.loosePort>first)return first+n
  return n<=first?n:0
 }
 return 4*Math.floor((g.loosePort-1)/4)+n
}

export function nextLead(g){
 if(!g.assemblyDevice||g.phase!=='wire'||g.readyAC||g.bench&&g.bench.phase!==6)return
 const first=g.cables.findIndex(c=>!c)
 const row=leadRows(g).find(r=>r.first===first)
 if(!row)return
 const port=g.plan.design.cables[row.last]
 const limit=initialRig(g.plan,g.dev,g.receipt)?.ports??device(g.dev).ports
 if(!Number.isInteger(port)||port<1||port>limit||g.cables.includes(port))return
 if(!(row.panels?row.panels.map(i=>g.plan.design.cables[i]):g.plan.design.cables.slice(first,row.last+1)).every(c=>c===port))return
 const branch=groupedInputs(g)&&row.size>1?row.size:0
 // Paid saves from before the separate line item include a fitted pair.
 const needsPair=branch&&(g.receipt?.branchVersion||g.receipt?.items?.some(item=>item.branch))
 const prepared=!needsPair||g.branchPort===port
 return {...row,port,branch,prepared,loose:prepared&&g.loosePort===port}
}

export function prepareBranch(g,kind){
 const lead=nextLead(g)
 if(!lead||lead.prepared||lead.branch!==kind)return false
 const supplied=g.receipt.items?.find(item=>item.branch===kind)?.qty??0
 const used=leadRows(g).filter(row=>row.size===kind&&g.cables[row.last]).length
 if(!Number.isInteger(supplied)||supplied<=used)return false
 g.branchPort=lead.port
 return true
}

export function routeLead(g){
 const lead=nextLead(g)
 if(!lead?.prepared||lead.loose)return false
 g.loosePort=lead.port
 return true
}

// The loose end survives pause/reload. The animation never counts as a
// connection until its last frame, even when interrupted by leaving the tab.
export function seatLead(g,port){
 const lead=nextLead(g)
 if(!lead?.loose||lead.port!==port)return false
 if(lead.panels)for(const i of lead.panels)g.cables[i]=port
 else g.cables.fill(port,lead.first,lead.last+1)
 g.loosePort=null;g.branchPort=null
 g.readyAC=g.cables.every(Boolean)
 return true
}
