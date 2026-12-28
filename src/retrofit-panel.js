// One order, one pallet, up to eight panels. Search on a copy: only a
// successful test may commit the entire batch to the live plant.
import {maxPorts} from './solarbank-max-spec.js'
import {device,mod,isBankMPPT,bankLimit,seriesCount} from './rules.js'
import {addPanel,regular,footprint,problems,panelLimit,rotatable} from './layout.js'
import {placementIssue,panelZone} from './parcel.js'
import {shellMetrics,surfaces,wallObstacles,deckWidth} from './surfaces.js'
import {retrofitSurface,retrofitSites} from './retrofit-surfaces.js'
import {installedDevice,installedPose} from './retrofit-layout.js'
import {installedPanel,panelTerminal} from './lab-spatial.js'
import {survey,replacements} from './retrofit-location.js'
import {collectorCuts} from './pv-collector.js'
import {wiring,setWire,stringMap} from './wiring.js'
import {quote,cablePlan,branchPurchase} from './purchase.js'
import {retrofitInputs,initialTowerCount,bankGroups} from './retrofit-towers.js'
import {MOUNTS} from './mounts.js'
import {tigoLayoutOK} from './tigo.js'

const modelFor=(p,site)=>site==='fence'||site==='balcony'&&p.unitBalcony&&p.model==='flex'?'flex':
 p.layout.findLast(s=>s.model!=='flex')?.model??'joly'
const positionOf=({site,model,u,v,yaw})=>({site,model,u,v,yaw})
const atSite=(plan,slot)=>slot.site??plan.id
function areaIssue(p,area,slot,windows){
 if(!area.retrofitShell)return ''
 const f=footprint(area,slot)
 if(area.id==='wall'){
  const y=area.retrofitShell.wallY+area.depth/2+slot.v
  for(const win of windows??wallObstacles(p).wall){
   if(Math.abs(slot.u-win.x)<(f.u+win.w)/2+.05&&Math.abs(y-win.y)<(f.h+win.h)/2+.05)
    return 'Fenster, Türen und Fensterläden freihalten.'
  }
 }
 if(area.id==='garden'){
  const z=panelZone(area,slot,f).z
  if(Math.abs(slot.u)<1.12+f.u/2)return 'Den Weg zum Hauseingang freihalten.'
  if(p.houseType==='duplex'&&Math.abs(slot.u-area.retrofitShell.bw*2/5.14)<.84+f.u/2&&z-f.h/2<3.41)
   return 'Den zweiten Hauseingang freihalten.'
  if(p.id==='balcony'&&Math.abs(slot.u)<deckWidth(p)/2+f.u/2+.1&&z-f.h/2<2.2)
   return 'Abstand zum Balkon lassen.'
 }
 return ''
}

// Editable positions never change the paid layout. A blocked candidate
// stays selectable so that the player can move it or choose another area.
export function newPanelPlan(g,site,qty){
 if(!retrofitSites(g).includes(site)||!Number.isInteger(qty)||qty<1||qty>8)return null
 const p=g.plan,area=retrofitSurface(p,site),model=modelFor(p,site),slots=[]
 const frames=surfaces(p),d=installedDevice(g),{anchor}=installedPose(g,frames,d)
 const windows=site==='wall'&&area.retrofitShell?wallObstacles(p).wall:null
 const accepts=s=>!areaIssue(p,area,s,windows)&&!placementIssue({...p,layout:[...p.layout,{...s,site}]},anchor,d,footprint,frames)
 // On a vacant surface centre the whole array. A first module centred
 // alone can block a perfectly feasible second row on a sloping roof.
 if(!area.count&&qty>1&&qty<=panelLimit(area)){
  const layout=regular({...area,count:qty,model})
  if(!problems(area,layout).bad.size&&layout.every(accepts))
   return {site,qty,model,slots:layout.map(s=>({...s,site})),selected:0}
 }
 let full=!!placementIssue(p,anchor,d,footprint,frames)
 for(let i=0;i<qty;i++){
  if(!full)full=!addPanel(area,model,area.count-1,accepts)
  const s=full?{model,u:0,v:0,yaw:0}:area.layout.at(-1)
  slots.push({...s,site})
 }
 return {site,qty,model,slots,selected:0}
}

export function movePanel(g,index,u,v,yaw){
 const draft=g.retrofitPlan,s=draft?.slots?.[index]
 if(!s||g.retrofit?.order||!Number.isInteger(index)||![u,v,yaw??s.yaw].every(Number.isFinite))return false
 Object.assign(s,{u,v,yaw:yaw??s.yaw})
 draft.selected=index
 return true
}

function planIssue(g,draft,area){
 const p=g.plan,{slots,model,site}=draft
 if(area.count+slots.length>panelLimit(area))return 'Zu viele Module für diese Montagefläche.'
 const plan={...area,count:area.count+slots.length,layout:[...area.layout,...slots]}
 for(const s of slots){
  if(s?.model!==model||s?.site!==site||![s.u,s.v,s.yaw].every(Number.isFinite))
   return 'Position oder Modell prüfen.'
  if(Math.abs(s.yaw)>360||(!rotatable(area)&&s.yaw!==0)||s.yaw%15!==0)
   return 'Drehung auf dieser Montagefläche prüfen.'
 }
 const issue=problems(plan)
 if(issue.bad.size)return issue.msg
 for(const s of slots){
  const conflict=areaIssue(p,area,s)
  if(conflict)return conflict
 }
 const frames=surfaces(p),d=installedDevice(g),{anchor}=installedPose(g,frames,d)
 return placementIssue({...p,layout:[...p.layout,...slots]},anchor,d,footprint,frames)
}

// The original catalogue gives the per-panel mounting bill including
// ballast and straps. Share whole cable rolls across the new DC cuts only.
function materials(p,slots,kg,cuts,extensions=slots.length){
 const qty=slots.length,slot=slots[0]
 const q=quote({...p,count:1,layout:[slot]},'hms',{complete:true,net:0,dc:[1]})
 if(!q)return []
 const items=q.items.filter(x=>x.cents>0),kits=items.filter(x=>x.group===1)
 const module=items.find(x=>x.group===0),mc4=items.find(x=>x.sku==='31002')
 const rolls=cuts.length?cablePlan(cuts):{cents:0,rolls:[]}
 if(!rolls||!mc4||!kits.length)return []
 const qtyLabel=qty===1?'':qty+' × '
 const wire='NEUT 6 mm² · Rot/Schwarz '+rolls.rolls.map(x=>'2 × '+x.metres+' m').join(' + ')
 // One pallet. Split the estimated packed weight across the three lines.
 const panelKg=(slot.model==='flex'?7:25)*qty
 const part=(name,price,kg)=>({name,price,kg,estimated:true,ship:'pallet'})
 return [part(qtyLabel+module.label,module.cents*qty,panelKg),
  part(kits.map(x=>(qty===1&&x.qty===1?'':qty*x.qty+' × ')+x.label).join(' + '),
   kits.reduce((s,x)=>s+x.cents,0)*qty,kg-panelKg-5*qty),
  part(extensions?wire+' + '+mc4.qty*extensions+' × MC4-EVO 2 · Paar':'Vorhandene DC-Leitungen weiterverwenden',
   rolls.cents+mc4.cents*extensions,5*qty)]
}

// MAP0 has one input on each of two trackers. Older HIT and MB0 projects
// keep their original four-input grouping.
// Retain the original choice of sockets. Reuse an existing length only
// when both of its endpoints still match after rebalancing.
export function validStrings(cables,id){
 if(id==='sbmax')return maxPorts(cables)
 const ports=[...new Set(cables)],limit=device(id)?.ports??4
 return ports.length===seriesCount(cables.length,id)&&ports.every(v=>Number.isInteger(v)&&v>0&&v<=limit)&&
  stringMap(cables.length,id).every((s,i)=>cables[i]===ports[s])
}
function stringPlan(g,next,slots){
 const plan=next.plan,wx=shellMetrics(plan),frames=surfaces(plan,wx)
 // The strings end at the top unit. Each installed BP7000 raises
 // the terminal row by 275 mm and may change which cable roll fits.
 const d=g.dev==='sbmax'?installedDevice(next):device(g.dev)
 const {anchor,pose}=installedPose(next,frames,d)
 const before=stringMap(g.plan.count,g.dev),after=stringMap(plan.count,g.dev)
 const ports=[...new Set([...g.cables,...Array.from({length:d.ports},(_,i)=>i+1)])]
 const cablesAfter=after.map(s=>ports[s]),cuts=Array(after.at(-1)+1).fill(0),finalCuts=cuts.slice()
 const points=plan.layout.map(slot=>panelTerminal(installedPanel(plan,slot,mod(slot.model)),false,atSite(plan,slot)))
 const loom=wiring({...next,cables:cablesAfter},wx,points,null,pose,anchor,d)
 for(const [i,s] of after.entries()){
  const path=loom.run(i)
  if(!path.available||!Number.isFinite(path.meters)||path.meters<=0)return null
  const mm=Math.ceil(path.meters*1000)
  finalCuts[s]+=mm
  const added=i>=before.length,end=loom.terminal(i),oldEnd=before[i]!==before[i+1]
  if(added||end!==oldEnd||end&&g.cables[i]!==cablesAfter[i])cuts[s]+=mm
  if(added)Object.assign(slots[i-before.length],{port:cablesAfter[i],cable:cablesAfter[i],metres:mm/1000})
 }
 return {cablesBefore:g.cables.slice(),cablesAfter,cuts:cuts.filter(Boolean).map(x=>x/1000),finalCuts:finalCuts.map(x=>x/1000)}
}

// The added panels may turn a direct run into a shared home run. Reuse
// paid lengths only on the same input and quote only the new pieces.
function bankPlan(g,next,slots){
 const p=next.plan,wx=shellMetrics(p),frames=surfaces(p,wx),d=installedDevice(next)
 const {anchor}=installedPose(next,frames,d)
 const lengths=survey(next,wx,frames[anchor.face],anchor,d)
 if(!lengths)return null
 const bill=replacements(g,lengths)
 if(!bill)return null
 slots.forEach((s,i)=>s.metres=lengths.dc[g.plan.count+i])
 return {lengths,cuts:bill.cuts,finalCuts:collectorCuts(lengths,next.cables)?.cuts??lengths.dc,
  replacedDC:bill.replacedDC}
}

function findSpace(g,model,port,chosen){
 const p={...g.plan,layout:g.plan.layout.slice()},n=p.count
 const wx=shellMetrics(p),frames=surfaces(p,wx)
 const next={...g,plan:p,cables:[...g.cables,port]}
 const d=installedDevice(next),{anchor,pose}=installedPose(next,frames,d)
 const points=Array(n+1)
 let metres=null,reason='Kein freier Platz auf der Montagefläche.'
 const accept=slot=>{
  const plan={...p,count:n+1,layout:[...p.layout,slot]}
  if(placementIssue(plan,anchor,d,footprint,frames))return false
  points[n]=panelTerminal(installedPanel(plan,slot,mod(model)),false,atSite(plan,slot))
  const path=wiring({...next,plan},wx,points,null,pose,anchor,d).run(n)
  if(!path.available||!Number.isFinite(path.meters)||path.meters<=0||path.meters>200){
   reason='Kein passender Leitungsweg zum freien PV-Eingang.'
   return false
  }
  metres=Math.ceil(path.meters*1000)/1000
  return true
 }
 if(chosen)return accept(chosen)?{slot:chosen,metres,reason:''}:{reason}
 return addPanel(p,model,n-1,accept)?{slot:p.layout[n],metres,reason:''}:{reason}
}

// Each additional module has its own cable route. Do not disturb a
// commissioned module just to make its group contiguous in the array.
function nextGroup(cables,capacity){
 const loads=[0,0,0,0]
 for(const c of cables)loads[c-1]++
 const lowest=Math.min(...loads)
 return lowest>=capacity/4?null:loads.indexOf(lowest)+1
}

export function panelOffers(g,a,requested=null,draft=null,replay=null){
 if(requested!==null&&(!Number.isInteger(requested)||requested<1||requested>8))return []
 const p=g.plan,n=p.count,heads=a.towers.length
 if(draft&&(!retrofitSites(g).includes(draft.site)||draft.qty!==requested||
   !Array.isArray(draft.slots)||draft.slots.length!==requested||draft.model!==modelFor(p,draft.site)))return []
 const area=draft?retrofitSurface(p,draft.site):p
 const m=mod(draft?.model??g.built?.[n-1]?.model)
 if(!m||!Array.isArray(g.cables)||!Array.isArray(p.layout)||p.layout.length!==n||
    !p.layout.every((s,i)=>s?.model===g.built?.[i]?.model&&mod(s.model)&&
      [s.u,s.v,s.yaw??0].every(Number.isFinite)))return []
 const model=m.id,wp=m.wp,installedWp=g.built.reduce((s,b)=>s+mod(b.model).wp,0)
 const kit=MOUNTS[area.id==='park'?'garden':area.id]
 const mountName=model==='flex'?'Haltebänder':area.id==='wall'?kit.name:'KSENG '+kit.sku
 const each=model==='flex'?30:['flat','garden','park'].includes(area.id)?55:40
 const next={...g,plan:{...p,layout:p.layout.slice()},cables:g.cables.slice()}
 const bundled=initialTowerCount(g)>1
 const legacy=replay&&!replay.bankGroups&&n+requested<=4
 const grouped=!legacy&&((heads===1&&isBankMPPT(g.dev))||bankGroups(g))
 const chargeBranches=grouped&&(!replay||replay.branchVersion===1)
 let firstCable=1
 while(g.cables.includes(firstCable))firstCable++
 const limit=bankLimit(g.dev)
 const tower=grouped?((nextGroup(g.cables,limit)??1)-1)%heads:bundled?Math.min(heads-1,Math.floor((firstCable-1)/4)):n%heads
 const rows=[],planned=[],dev=a.towers[tower].dev,d=device(dev)
 const capacity=d.strings?d.maxPanels??40:grouped?limit:a.towers.reduce((s,t)=>s+device(t.dev).ports,0)
 const bankFull='Maximal '+limit+' Module in vier MPPT-Gruppen im Spiel.'
 const freePorts=d.strings?d.ports-new Set(g.cables).size:capacity-n
 const pvLimit=d.pvWatts??d.watts
 const freeWp=d.strings?Math.max(0,pvLimit-installedWp):null
 let blocked='',firstPort=null
 if(draft){
  if(requested+n>capacity||freeWp!==null&&requested*wp>freeWp)
   blocked=d.strings?'Leistungs- oder Stranggrenze des Wechselrichters im Spiel erreicht.':
    grouped?bankFull:'Zu wenige freie PV-Eingänge für diese Anzahl.'
  else blocked=planIssue(g,draft,area)
 }
 for(let qty=1;qty<=(requested??8);qty++){
  if(!blocked){
   let cable=1
   while(next.cables.includes(cable))cable++
   if(grouped)cable=nextGroup(next.cables,limit)
   else if(d.strings)cable=seriesCount(n+qty,d.id)
   const input=d.strings||d.micros?{cable,port:cable,tower:0}:retrofitInputs([...next.cables,cable],heads,bundled,grouped).at(-1)
   if(d.strings&&(n+qty>capacity||installedWp+qty*wp>pvLimit)){
    blocked='Leistungs- oder Stranggrenze des Wechselrichters im Spiel erreicht.'
   }else if(cable>capacity||!input.port){
    blocked=grouped?bankFull:
     capacity===2?'Kein freier PV-Eingang. Wechselrichter tauschen, um weitere Module anzuschließen.':
     'Freie PV-Eingänge im Spiel: '+(capacity-n)+'.'
   }else{
    if(qty===1)firstPort=input.port
    const {slot,metres,reason}=findSpace(next,model,cable,draft&&positionOf(draft.slots[qty-1]))
    if(!slot)blocked=reason
    else{
     next.plan.layout.push(slot);next.plan.count++;next.cables.push(cable)
     planned.push({...slot,...input,dev:a.towers[input.tower].dev,metres})
    }
   }
  }
  if(requested!==null&&qty!==requested)continue
  const incompatible=!blocked&&d.strings&&g.built.some(b=>b.tigo)&&
   !tigoLayoutOK({...next,built:[...g.built,...planned.map(s=>({model:s.model}))]})
  const slots=blocked||incompatible?[]:planned.map(s=>({...s})),first=slots[0]
  const strings=d.strings&&first?stringPlan(g,next,slots):null
  const shared=grouped&&first&&next.plan.count>4&&g.receipt?.lengths?.entryVersion===2
  const bank=shared?bankPlan(g,next,slots):null
  const cuts=strings?.cuts??bank?.cuts??slots.map(s=>s.metres)
  const kg=10+each*qty,parts=first&&(!d.strings||strings)&&(!shared||bank)
   ?materials(area,slots,kg,cuts,bank?.replacedDC.length):[]
  if(chargeBranches&&parts.length){
   // The cable line already covers the packed accessory weight. Each
   // additional branch line buys a complete pair and uses integer cents.
   for(const {branch,label,qty,cents} of branchPurchase(g,g.dev,next.cables))
    parts.push({name:qty+' × '+label,branch,qty,price:cents,kg:0,ship:'pallet',estimated:true})
  }
  const cents=parts.reduce((s,x)=>s+x.price,0),left=a.left-cents
  const reason=blocked||(incompatible?'Der neue Strang passt nicht zur vorhandenen Tigo-Belegung. Anzahl oder Fläche ändern.':
   d.strings&&!strings?'Kein freier Leitungsweg für die Stränge.':
   !cents?'Materialkosten nicht verfügbar.':left<0?'Restbudget reicht nicht.':'')
  const metres=first?Math.round(cuts.reduce((sum,m)=>sum+m,0)*1000)/1000:null
  rows.push({id:'panel-'+model+(qty===1?'':'-'+qty),kind:'panel',qty,slots,mounts:qty,mountName,...strings,...bank,
   ...(grouped?{bankGroups:true,cablesAfter:first?next.cables.slice():g.cables.slice()}:{}),
   ...(chargeBranches?{branchVersion:1}:{}),
   ...(draft?{site:area.id,freePorts,freeWp}:{}),
   model,wp,addedWp:qty*wp,totalWp:installedWp+qty*wp,nextCount:n+qty,port:first?.port??(qty===1?firstPort:null),tower,metres,
   u:first?.u??null,v:first?.v??null,yaw:first?.yaw??null,from:dev,dev,pack:null,hub:null,
   parts,name:(qty===1?'':qty+' × ')+m.name+' '+wp+' Wp',kg,estimated:true,ship:'pallet',price:cents,original:0,credit:0,cents,left,
   wh:a.wh,watts:d.watts,connections:qty,ok:!reason,reason})
 }
 return rows
}

export function commissionPanel(g,o){
 for(const {model,u,v,yaw,port,cable} of o.slots??[o]){
  const index=g.plan.count++
  g.plan.layout.push({model,u,v,yaw,...(o.site?{site:o.site}:{})})
  g.built.push({model,shade:0})
  if((o.site??g.plan.id)==='pitch')(g.railReady??=[])[index]=true
  setWire(g,index,o.slots?cable:port,null,[])
 }
 if(o.cablesAfter)g.cables=o.cablesAfter.slice()
 g.moveFrom=null
}
