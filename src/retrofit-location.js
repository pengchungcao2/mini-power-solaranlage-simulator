// Preview and commissioning use the same terminals, without moving the
// operating equipment when the player opens a quotation or a parcel.
import {device,mod} from './rules.js'
import {shellMetrics,surfaces,normalizeDevice,machinePose,indoors,fixedAnchor} from './surfaces.js'
import {installedPose,installedDevice,terminalPose,oldRoofSurvey} from './retrofit-layout.js'
import {footprint} from './layout.js'
import {placementIssue} from './parcel.js'
import {installedPanel,panelTerminal} from './lab-spatial.js'
import {outletWorld} from './ac-outlet.js'
import {wiring} from './wiring.js'
import {cablePlan,mc4PairCents} from './purchase.js'
import {collectorCuts} from './pv-collector.js'

export function swapPreview(g,order){
 const after={...g,dev:order.dev,retrofit:{history:[...g.retrofit?.history||[],order],order:null}}
 if(order.anchor){
  after.loc=order.loc
  after.custom={...order.anchor}
  if(order.relocated)Object.assign(after,{bends:[],tracks:[],acBends:[],acTrack:null})
 }
 return after
}

// Keep the paid installation and original clock visible to checkpoints.
export function persistSwap(g){
 if(!g.swapLocation&&!g.retrofitSwap&&!g.retrofitCart&&g.retrofitChoice?.kind!=='swap')return g
 // The review contains serialized comparison keys, not a transaction.
 // Never export them or a temporary replacement as an installed device.
 const {swapLocation,retrofitSwap,retrofitChoice,retrofitCart,...copy}=g
 if(copy.retrofitScreen==='review')delete copy.retrofitScreen
 if(!swapLocation)return copy
 return {...copy,...swapLocation.before,operation:{...g.operation,paused:swapLocation.paused}}
}
const replacement=(g,model,q)=>q?.extraPacks?installedDevice(swapPreview(g,q)):device(model)
export function beginLocation(g,model,order){
 const {plan:p}=g,faces=surfaces(p),d=replacement(g,model,order)
 const original=installedPose(g,faces).anchor
 const initial=g.retrofitSwap?.model===model?g.retrofitSwap.custom:original
 const before={}
 for(const key of ['phase','dev','loc','custom','scanFace','orbitEdit','detailUnit','studyPrevious','floorView','wireUndo','moveFrom'])before[key]=g[key]
 g.swapLocation={model,before,paused:g.operation.paused,...(order?.extraPacks?{order}:{})}
 g.operation.paused=true
 Object.assign(g,{phase:'deviceXY',dev:model,loc:3,custom:normalizeDevice(p,faces,initial,d),
  scanFace:false,orbitEdit:false,detailUnit:false,studyPrevious:null,floorView:false})
 return true
}
export function endLocation(g){
 const session=g.swapLocation
 if(!session)return null
 const draft={model:session.model,loc:3,custom:{...g.custom}}
 Object.assign(g,session.before)
 g.operation.paused=session.paused
 delete g.swapLocation
 return draft
}

const mm=m=>Math.ceil(m*1000-1e-8)/1000
const acLength=m=>Math.max(1,Math.ceil(m*2)/2)
export const sameAnchor=(a,b)=>a&&b&&['x','y','z','face','yaw','level'].every(k=>a[k]===b[k])
function installedAnchor(g,faces){
 const old={...installedPose(g,faces).anchor}
 if(indoors(old.face))old.level=faces[old.face].level
 return old
}
// A replacement keeps the numbered DC leads. Returning to the original
// site also keeps its custom waypoints. Use the invoice's mm rounding.
export function swapSurvey(g,faces){
 if(!g.swapLocation)return null
 const original=persistSwap(g),old=installedAnchor(original,faces)
 const moved={cables:original.cables}
 const evaluate=(loom,anchor)=>{
  const record=sameAnchor(anchor,old)?original:moved
  const lengths=measureLeads(loom,record)
  return lengths&&{anchor:{...anchor},total:lengths.total,ports:[...record.cables]}
 }
 // Placement comparison and checkout must survey the same entry geometry.
 evaluate.receipt=original.receipt
 return evaluate
}
export function survey(g,wx,f,anchor,d){
 const p=g.plan,ports=d.rig?.ports?.length??d.ports
 if(!Array.isArray(p.layout)||p.layout.length!==p.count||g.cables.length!==p.count||
  !p.layout.every((s,i)=>mod(s.model)&&[s.u,s.v,s.yaw??0].every(Number.isFinite)&&
    Number.isInteger(g.cables[i])&&g.cables[i]>=1&&g.cables[i]<=ports))return null
 const starts=p.layout.map(s=>panelTerminal(installedPanel(p,s,mod(s.model)),false,s.site??p.id))
 const loom=wiring(g,wx,starts,outletWorld(p,wx).point,terminalPose(machinePose(f,anchor,d,g[oldRoofSurvey]),d),anchor,d)
 return measureLeads(loom,g)
}
function measureLeads(loom,record){
 // One measured tail per module, but only one home run per collector.
 const runs=loom.lengths(record),valid=x=>Number.isFinite(x)&&x>0
 if(!runs.complete||!runs.dc.every(valid)||!valid(runs.net)||runs.junctions?.some(j=>!valid(j.meters)))return null
 const dc=runs.dc.map(mm),net=mm(runs.net)
 const junctions=runs.junctions?.map(j=>({...j,meters:mm(j.meters)}))
 const pv=Math.round((dc.reduce((s,n)=>s+n,0)+(junctions?.reduce((s,j)=>s+j.meters,0)??0))*1000)/1000
 return {dc,pv,net,total:Math.round((pv+net)*1000)/1000,...(junctions?{junctions,mppt:runs.mppt}:{})}
}

// Break a paid cut list back into individual leads. A shared roll cut
// includes the extra tails, so it is not itself the reusable trunk length.
function leads(lengths,cuts){
 const {dc,junctions,mppt}=lengths??{}
 if(!junctions){
  const spans=cuts??dc
  if(!Array.isArray(spans)||dc&&dc.length!==spans.length||!spans.every(m=>Number.isFinite(m)&&m>0))return null
  return new Map(spans.map((m,i)=>[i,m]))
 }
 if(!Array.isArray(mppt)||!Array.isArray(dc)||mppt.length!==dc.length||!dc.every(n=>n>0&&Number.isFinite(n))||
   !collectorCuts(lengths,mppt))return null
 const lines=new Map(),joined=new Set()
 for(const {port,panels,meters} of junctions){
  lines.set('mppt'+port,meters)
  for(const i of panels){
   joined.add(i)
   if(dc[i]>1+1e-7)lines.set('tail'+i,dc[i]-1)
  }
 }
 dc.forEach((m,i)=>{if(!joined.has(i))lines.set(i,m)})
 return lines
}
// Each finished lead stays on its module if long enough. A short lead
// must be cut again in full, never extended using a price difference.
export function replacements(g,lengths,ports=g.cables){
 const r=g.receipt
 if(!Array.isArray(ports)||!Number.isFinite(r?.lengths?.net)||r.lengths.net<0||!Number.isFinite(lengths?.net)||lengths.net<0)return null
 const paid=leads(r.lengths,r.cuts),needed=leads(lengths)
 if(!paid||!needed)return null
 let count=r.lengths.dc?.length??paid.size,ac=acLength(r.lengths.net)
 // One former direct lead can become the common run of its own port.
 // Once reassigned it cannot also be reused as a separate module lead.
 function promote(next){
  for(const {port,panels} of next.junctions??[]){
   const key='mppt'+port
   if(paid.has(key))continue
   const usable=panels.filter(i=>ports[i]===port&&paid.has(i))
   if(!usable.length)continue
   const old=usable.reduce((i,j)=>paid.get(i)>=paid.get(j)?i:j)
   paid.set(key,paid.get(old))
   paid.delete(old)
  }
 }
 for(const o of g.retrofit?.history??[])if(o.kind==='panel'||o.kind==='swap'&&o.relocated){
  if(o.kind==='panel'&&!o.lengths){
   for(const slot of o.slots??[o])paid.set(count++,slot.metres)
   continue
  }
  if(!o.lengths)continue
  const installed=leads(o.lengths)
  if(!installed)return null
  promote(o.lengths)
  for(const [id,m] of installed)paid.set(id,Math.max(paid.get(id)??0,m))
  if(o.replacedAC>0)ac=Math.max(ac,o.replacedAC)
  count=o.lengths.dc.length
 }
 if(count!==ports.length||count>lengths.dc.length||![...paid.values()].every(m=>Number.isFinite(m)&&m>0))return null
 promote(lengths)
 const replacedDC=[],cuts=new Map()
 for(const [id,m] of needed){
  if(mm(m)<=mm(paid.get(id)??0))continue
  replacedDC.push(typeof id==='number'?id+1:id)
  // Match collectorCuts: keep extra lengths on the same roll as their
  // home run while counting the plugs on each replaced piece separately.
  const key=typeof id==='string'&&id.startsWith('tail')?'mppt'+lengths.mppt[Number(id.slice(4))]:id
  cuts.set(key,mm((cuts.get(key)??0)+m))
 }
 const rolls=cuts.size?cablePlan([...cuts.values()]):{cents:0}
 if(!rolls)return null
 const replacedAC=lengths.net>ac?acLength(lengths.net):0
 return {replacedDC,replacedAC,cuts:[...cuts.values()],wiringCents:rolls.cents+replacedDC.length*2*mc4PairCents+replacedAC*100}
}

export function locationOffer(g,base,draft){
 const p=g.plan,d=replacement(g,base.dev,base),wx=shellMetrics(p),faces=surfaces(p,wx)
 const old=installedAnchor(g,faces)
 const at=draft?draft.custom:old,f=faces[at?.face]
 const q={...base,locationVersion:1,anchor:at,label:f?.label||'',loc:3,relocated:!sameAnchor(old,at),
  replacedDC:[],replacedAC:0,wiringCents:0}
 const reject=reason=>({...q,ok:false,reason})
 if(!f||!Object.hasOwn(faces,at.face)||![at.x,at.y,at.z,at.yaw].every(Number.isFinite)||
    !sameAnchor(at,normalizeDevice(p,faces,at,d)))return reject('Das Gerät passt hier nicht. Anderen Standort wählen.')
 q.anchor=normalizeDevice(p,faces,at,d)
 if(!q.relocated&&[0,1,2].includes(g.loc)&&sameAnchor(q.anchor,fixedAnchor(p,faces,g.loc,d)))q.loc=g.loc
 const issue=placementIssue(p,q.anchor,d,footprint,faces)
 if(issue)return reject(issue)
 const next=swapPreview(g,q)
 const lengths=survey(next,wx,f,q.anchor,d)
 if(!lengths)return reject('Kein durchgehender Leitungsweg. Anderen Standort wählen.')
 q.lengths=lengths
 if(q.relocated){
  const leads=replacements(g,lengths)
  if(!leads)return reject('Leitungslängen oder Kabelrollen prüfen.')
  q.replacedDC=leads.replacedDC
  q.replacedAC=leads.replacedAC
  q.wiringCents=leads.wiringCents
  q.cents+=q.wiringCents
  q.left-=q.wiringCents
  if(q.left<0)return reject('Restbudget reicht nicht.')
 }
 return q
}
