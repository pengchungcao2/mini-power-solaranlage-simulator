// Real money never changes hands here. The paid project receipt is kept
// separate from this journal of in-game purchases. Prices are integer cents,
// capacities are Wh, gross weights are estimates (research/garage27/upgrades.md).
import {device,mod,supports,retrofitCapacity,assessment,initialHubs,legacyRig,groupedPV,isMicroPair} from './rules.js'
import {acRetrofits,acStorage} from './ac-retrofit.js'
import {acSurvey} from './lab-spatial.js'
import {noACSpace,acSite,sameACSite,validACSite} from './retrofit-ac-layout.js'
import {tigoIndices,tigoReason,tigoLayoutOK} from './tigo.js'
import {deviceCents} from './purchase.js'
import {installedMeter,meterIdOf,meterOptions,meterKey} from './smart-meter.js'
import {snapshotDevice} from './wiring.js'
import {wh,packs,head,applyTo,target,history,initialTowerCount,retrofitInputs,retrofitTowers,bankGroups,validBankGroups} from './retrofit-towers.js'
import {panelOffers,commissionPanel,validStrings,newPanelPlan} from './retrofit-panel.js'
import {beginLocation,endLocation,swapPreview,locationOffer,sameAnchor} from './retrofit-location.js'
import {expansionSite,liveLayout,oldRoofSurvey} from './retrofit-layout.js'
import {oldMaxSurvey,maxWallLimit,maxShelfPacks} from './max-stand.js'
import {maxPackOffer,sameMaxSurvey} from './max-rewire.js'
import {furniture,maxItems} from './room-plan.js'
export {persistSwap} from './retrofit-location.js'
export {retrofitSurface,retrofitSites} from './retrofit-surfaces.js'
export {movePanel} from './retrofit-panel.js'
export {retrofitTowers,retrofitPacks,retrofitParallel} from './retrofit-towers.js'
export {retrofitCapacity}

const mainKg={solix:33,solix4:55,hiX:47,zen:26,eco:27,eco5:51,sxt500:58,sxt500pro:58,sf2400pro:28}
const anker=['solix','solix4'],bp=['bp2700','bp5000']
const standalone=['hms','hms4','hms2000']
// Estimated packed weights for the game's shipping tiers. The 2400 AC
// kit is one paid set with one AB3000X. The AC+ has its own battery.
const acKg={streamac5000:50,sf2400ac:42,sf2400acplus:32,sbmaxac:77}
const stacks={sbmax:['bp7000'],solix:bp,solix4:bp,hiX:['hb4020s'],hiAC:['hb4020s'],zen:['ab2000l'],eco5:['stream5000'],sxt500:['sxtb500'],sxt500pro:['sxtb500'],sf2400pro:['ab3000l']}
const hubs={
 dock:[initialHubs.dock.name,initialHubs.dock.cents,14,anker,4],
 gateway:[initialHubs.gateway.name,initialHubs.gateway.cents,9,['eco5'],3],
 cable:['EcoFlow STREAM Parallelkabel 0,55 m',1990,1,['eco'],2]
}
// The game limits the complete plant to three heads even on a four-way Dock.
const gameHeads=3
const maxOrders=80
const route=['unread','delivery','unpack','isolate','place','connect','test']
const replacement=['unread','delivery','collect','approach','unpack','isolate','disconnect','remove','place','connect','grid','test']
const steps=kind=>kind==='swap'?replacement:route
export const retrofitShipping=kg=>kg<40?'parcel':'pallet'
const part=(name,price,kg)=>({name,price,kg,ship:retrofitShipping(kg),estimated:true})
const main=id=>part(device(id).name,deviceCents(id),mainKg[id])
const paid=n=>Number.isSafeInteger(n)&&n>=0
export const retrofitSpent=g=>(g.receipt?.cents??0)+history(g).reduce((s,x)=>s+x.cents,0)+(g.retrofit?.order?.cents??0)
export const retrofitBudget=g=>(g.receipt?.start??Math.round((g.plan?.budget??0)*100))-retrofitSpent(g)

export const tigoUnit=3090
export const tigoName='Tigo TS4-A-O 725 W'
function optimizerOffer(g,selection,left,capacity){
 const requested=[...new Set(Array.isArray(selection)?selection:[selection])].sort((a,b)=>a-b)
 const targets=new Set()
 let reason=requested.length?'':'Modul auswählen.'
 for(const i of requested){
  if(!Number.isInteger(i)||i<0||i>=g.built.length){reason='Ungültige Modulnummer.';break}
  reason=tigoReason(g,i)
  if(reason)break
  for(const index of tigoIndices(g,i))targets.add(index)
 }
 const indices=[...targets].sort((a,b)=>a-b)
 const qty=indices.length,cents=tigoUnit*qty
 if(!reason&&cents>left)reason='Restbudget reicht nicht.'
 return {kind:'tigo',id:'tigo-'+indices.map(i=>i+1).join('-'),name:tigoName,
  requested,indices,qty,unit:tigoUnit,cents,left:left-cents,
  dev:g.dev,wh:capacity,watts:device(g.dev)?.watts,connections:1,parts:[],ok:!reason&&qty>0,reason}
}

function invoice(g){
 const r=g.receipt
 if(!r?.checked||!device(r.model)||!paid(r.cents)||!paid(r.start)||!paid(r.left)||r.start-r.cents!==r.left
   ||!Array.isArray(r.items)||!r.items.every(x=>paid(x?.cents))||r.items.reduce((s,x)=>s+x.cents,0)!==r.cents)return null
 // Only the original standalone HMS can be redeemed. An AC-coupled
 // HiBattery still needs the inverter listed on its two-line invoice.
 const tech=r.items.filter(x=>x.group===2&&!x.meter)
 if(standalone.includes(r.model)&&(tech.length!==1||tech[0].qty!==1||!tech[0].cents))return null
 const count=r.items.reduce((s,x)=>x.group===0?s+x.qty:s,0)
 if(!Number.isInteger(count)||count<1||count>40)return null
 const required=r.rig?legacyRig({count},r.model):null
 if(required?Object.entries(required).some(([k,v])=>r.rig?.[k]!==v):r.rig!=null)return null
 if(required&&tech.reduce((sum,t)=>sum+t.cents,0)!==deviceCents(r.model)+required.linkCostCents)return null
 const initial=initialTowerCount(g)
 return {count,towers:Array.from({length:initial},(_,i)=>head(r.model,i)),original:tech[0]?.cents??0,
  left:r.left,wh:initial*wh(r.model),hub:r.rig?.hub??null,grouped:!r.rig&&groupedPV({count},r.model)}
}

function packChoices(dev,t,only){
 return (stacks[dev]??[]).flatMap(id=>{
  if(only&&only!==id||t?.pack&&t.pack!==id)return []
  const [name,wh,price,kg,limit]=packs[id],max=limit-(t?.packs??0)
  return max>0?[{id,name,wh,price,kg,max}]:[]
 })
}

// Each head owns its own pack count and type. A new head starts with an
// empty stack even if its neighbour already has all possible modules.
export function retrofitChoices(g,q){
 if(q?.kind==='ac'&&q.acStorage==='sbmaxac'){
  const [name,wh,price,kg,limit]=packs.bp7000,max=limit-(g.plan.acPacks??0)
  return max>0?[{id:'bp7000',name,wh,price,kg,max}]:[]
 }
 if(q?.kind==='pack'){
  const t=retrofitTowers(g)[target(q)]
  return t?.dev===q.dev?packChoices(t.dev,t,q.pack):[]
 }
 return q?.kind==='parallel'||q?.kind==='swap'?packChoices(q.dev):[]
}

// A17E2 is a separate AC station. BP7000 can ship with the station or
// later, without buying a second head, meter or set of PV inputs.
function acOffer(a,base,cart){
 const primary=a.towers[0].dev,adding=!!a.acStorage
 const id=adding?'pack-bp7000':base.id
 const selected=cart?.id===id?cart:null
 const qty=adding?selected?.quantity??1:selected?.extraPacks??0
 if(!Number.isInteger(qty)||qty<(adding?1:0))return
 if(adding?(selected?.extraPack||selected?.extraPacks||selected?.meterId):
    (selected?.quantity>1||qty&&selected?.extraPack!=='bp7000'||!qty&&selected?.extraPack))return
 const ac=acStorage(base.id,(a.acPacks??0)+qty)
 if(!ac)return
 const parts=adding?[]:[part(base.name,base.cents,acKg[base.id])]
 const order={}
 if(qty){
  const [name,,price,kg]=packs.bp7000
  for(let i=0;i<qty;i++)parts.push({...part(name,price,kg),pack:'bp7000'})
  if(adding)Object.assign(order,{pack:'bp7000',quantity:qty})
  else Object.assign(order,{extraPack:'bp7000',extraPacks:qty})
  order.acPacks=ac.packs
 }
 const cents=parts.reduce((s,p)=>s+p.price,0),kg=parts.reduce((s,p)=>s+p.kg,0),left=a.left-cents
 const name=adding?(qty>1?qty+' × ':'')+parts[0].name:ac.name
 return {kind:'ac',id,acStorage:base.id,...order,sku:adding?'10014':base.sku,name,from:primary,dev:primary,
  parts,kg,estimated:true,ship:retrofitShipping(kg),price:cents,original:0,credit:0,cents,left,wh:ac.wh,
  watts:device(primary).watts,connections:1,ok:left>=0,reason:left<0?'Restbudget reicht nicht.':''}
}

function offers(g,a,cart=null,replay=false){
 const primary=a.towers[0].dev,options=[]
 function add(kind,dev,parts,extra,pack=null,hub=null,tower=0){
  const from=kind==='pack'?dev:primary
  const suffix=tower>(kind==='parallel'?1:0)?'-'+(tower+1):''
  const id=kind+'-'+(pack||dev)+suffix
  const selection=cart?.id===id?cart:null
  if(selection&&(pack?selection.extraPacks||selection.extraPack:selection.quantity>1))return
  const count=pack?selection?.quantity??1:selection?.extraPacks??0
  const battery=pack||selection?.extraPack
  const bundled=count>(pack?1:0)
  if(!Number.isInteger(count)||count<(pack?1:0))return
  const units={}
  let name=parts.map(x=>x.name).join(' + ')
  if(bundled){
   const type=packChoices(dev,pack?a.towers[tower]:null).find(x=>x.id===battery)
   if(!type||count>type.max)return
   if(pack){
    units.quantity=count
    parts=[]
    extra=0
   }else{
    units.extraPack=battery
    units.extraPacks=count
   }
   name=(pack?'':name+' + ')+(count>1?count+' × ':'')+type.name
   for(let i=0;i<count;i++)parts.push({...part(type.name,type.price,type.kg),pack:battery})
   extra+=count*type.wh
  }
  const price=parts.reduce((s,x)=>s+x.price,0),original=kind==='swap'?a.original:0
  const credit=Math.floor(original/2),cents=price-credit,left=a.left-cents
  // New combined storage orders share one load. Previous head + hub
  // purchases keep their original, separately delivered parcel weights.
  const kg=bundled?parts.reduce((s,x)=>s+x.kg,0):Math.max(...parts.map(p=>p.kg))
  const connections=kind==='swap'?a.count:kind==='parallel'?tower+1:1
  const reason=left<0?'Restbudget reicht nicht.':kind==='parallel'&&a.count<connections?
   (connections===2?'Zwei':'Drei')+' Module im Spiel erforderlich.':''
  options.push({id,kind,from,dev,pack,hub,tower,parts,name,...units,
   kg,estimated:true,ship:retrofitShipping(kg),price,original,credit,cents,left,wh:a.wh+extra,
   watts:device(from).watts,connections,ok:!reason&&paid(cents),reason})
 }
 // A commissioned AC unit shares the original microinverter's AC bus.
 // It neither redeems the old unit nor creates a new set of PV inputs.
 if(a.acStorage){
  const q=a.acStorage==='sbmaxac'&&acOffer(a,acRetrofits.sbmaxac,cart)
  return q?[q]:[]
 }
 if(standalone.includes(primary)||isMicroPair(primary)||primary==='bdm600x'){
  for(const base of Object.values(acRetrofits)){
   if(primary==='bdm600x'&&base.id!=='sbmaxac')continue
   const q=acOffer(a,base,cart)
   if(q)options.push(q)
  }
 }
 if(standalone.includes(primary)){
  for(const id of Object.keys(mainKg))if(supports({count:a.count},device(id))){
   const unit=main(id)
   // Before the catalogue update paid 800 Pro 2 swaps cost €699. Rebuild
   // that exact historic invoice only when replaying the paid journal.
   if(replay&&id==='zen'&&cart?.dev===id&&cart.parts?.[0]?.price===69900)unit.price=69900
   add('swap',id,[unit],wh(id))
  }
 }else{
  // Each head has its own battery type and pack limit.
  for(const t of a.towers)for(const pack of stacks[t.dev]||[]){
   const [name,extra,price,kg,max]=packs[pack]
   if(t.packs<max&&(!t.pack||t.pack===pack))add('pack',t.dev,[part(name,price,kg)],extra,pack,null,t.tower)
  }
  const next=a.towers.length
  for(const [hub,[name,price,kg,family,limit]] of Object.entries(hubs)){
   if(!family.includes(primary)||next>=Math.min(gameHeads,limit)||(a.hub&&a.hub!==hub))continue
   for(const id of family){
    if(a.grouped&&id!==primary)continue
    const label=hub==='dock'&&[primary,id].includes('solix4')?name+' (Solarbank 4)':name
    // The second purchase includes a compatible hub. The third reuses it.
    const parts=a.hub?[main(id)]:[main(id),part(label,price,kg)]
    add('parallel',id,parts,wh(id),null,hub,next)
   }
  }
  // Show the full cost of a MAX expansion even when the packs alone
  // exceed the remaining budget. Checkout still requires a funded offer.
  if(!replay)for(const o of options)if((o.kind==='pack'||o.kind==='parallel')&&
     (o.ok||o.dev==='sbmax'&&o.left<0)){
   const view={...g,plan:liveLayout(g)},at=expansionSite(view,o)
   if(at){
    o.siteVersion=o.dev==='sbmax'?3:1
    o.installedAt=at
    if(o.siteVersion===3)Object.assign(o,maxPackOffer(view,o))
   }
   else{
    o.ok=false
    o.reason=o.dev==='sbmax'&&a.towers[0].packs+(o.quantity??1)>maxShelfPacks?maxWallLimit:'Kein Platz für Gerät und Halterung.'
   }
  }
 }
 // One free meter for the new system. The previous meter stays active until
 // commissioning and its paid receipt stays immutable. Old journals had no
 // meter field, so replay must not invent an item for those transactions.
 for(const o of options){
  if(o.kind!=='swap'&&o.kind!=='ac'&&o.hub!=='dock')continue
  const choice=cart?.id===o.id?cart.meterId:null
  if(replay&&choice==null&&o.acStorage!=='sbmaxac')continue
  const model=o.acStorage||o.dev,allowed=meterOptions(model,o.hub)
  if(!allowed.length)continue
  const active=o.hub==='dock'&&!replay?meterIdOf(installedMeter(g)):null
  if(choice!=null&&!meterKey(model,choice,o.hub)){
   o.ok=false;o.reason='Dieser Zähler passt nicht zur gewählten Anlage.'
  }else if(!choice&&active&&!allowed.includes(active)){
   o.meterRequired=true
  }else o.meterId=choice||active||allowed[0]
 }
 return options
}

// Replay a short, versioned journal on load and before any payment or step.
// No transaction is charged on replay. The pending order reserves money but
// does not add a single Wh to the running plant.
function sameSiteQuote(q,x){
 const a=q?.lengths,b=x?.lengths
 return !!(q?.ok&&x?.ok&&sameAnchor(q.anchor,x.anchor)&&q.id===x.id&&q.loc===x.loc&&
  q.relocated===x.relocated&&q.wiringCents===x.wiringCents&&q.cents===x.cents&&q.left===x.left&&
  a&&b&&['pv','net','total'].every(k=>a[k]===b[k])&&Array.isArray(b.dc)&&
  a.dc.length===b.dc.length&&a.dc.every((m,i)=>m===b.dc[i])&&
  JSON.stringify(a.junctions)===JSON.stringify(b.junctions)&&JSON.stringify(a.mppt)===JSON.stringify(b.mppt))
}
// A later furniture move must not invalidate an already paid quotation.
// Snapshot only changed geometry, never timers, energy or appliance state.
const roomItems=home=>home.map(({type,x,z,turn,level})=>({type,x,z,turn,level}))
function paidView(view,o){
 const {plan:p}=view
 let plan=o.siteHome?{...p,houseDesign:{...p.houseDesign,home:o.siteHome}}:p
 // Preserve historic cabinet locations, including subsequent paid panel
 // work. v2 added bearing-surface checks. v3 also remeasures the leads.
 if(view.dev==='sbmax'&&(o.siteVersion===1||o.kind==='panel'))plan={...plan,[oldMaxSurvey]:true}
 return {...view,plan,[oldRoofSurvey]:!o.tileSeat}
}
function ledger(g,prefix=false){
 const a=invoice(g),r=g.retrofit,n=g.plan?.count
 const original=device(g.receipt?.model),strings=original?.strings
 if(!a||!Number.isInteger(n)||n<a.count||n>(strings?original.maxPanels??40:gameHeads*4))return null
 if(strings&&(!Array.isArray(g.plan.layout)||g.plan.layout.length!==n||
   !g.plan.layout.every(x=>mod(x?.model))||!Array.isArray(g.cables)||!validStrings(g.cables,g.dev)))return null
 if(!supports({id:g.plan.id,model:g.plan.model,count:a.count,layout:g.plan.layout?.slice(0,a.count)},original))return null
 if(r!=null&&(r.v!==1||r.invalid||!Array.isArray(r.history)||r.history.length>maxOrders))return null
 if(r?.surveys!=null&&(!Array.isArray(r.surveys)||r.surveys.length>maxOrders||
  !r.surveys.every((s,i)=>Number.isInteger(s?.through)&&s.through>(r.surveys[i-1]?.through??0)&&s.through<=maxOrders&&
   Array.isArray(s.scenery)&&s.scenery.length<=36&&s.scenery.every(c=>c&&[c.x,c.y,c.z,c.scale].every(Number.isFinite)))))return null
 let previousStrings
 if(original?.id==='sbmax'){
  // Replay from the original sockets. Rebalancing from two to three
  // strings changes even the first eight entries of today's cables.
  // A damaged later panel entry can also be absent during prefix recovery.
  const first=history(g).find(o=>o?.kind==='panel'||o?.siteVersion===3)
  previousStrings=g.receipt.lengths?.mppt??(n===a.count?g.cables:
   first?.kind==='panel'?first.cablesBefore:first?.lengths?.mppt)
  if(previousStrings!=null&&(!Array.isArray(previousStrings)||previousStrings.length!==a.count||
     !validStrings(previousStrings,g.dev)))return null
 }
 const swapIndex=history(g).findIndex(o=>o?.kind==='swap'&&o.locationVersion===1)
 const originalSite=history(g)[swapIndex]?.before
 const sceneryAt=index=>r?.surveys?.find(s=>s.through>index)?.scenery??g.liveScenery?.scenery??g.plan.scenery
 const optimized=new Set()
 a.optimized=optimized
 const checked=(x,index)=>{
  if(x?.tileSeat!=null&&x.tileSeat!==1)return false
  if(x?.siteHome!=null&&(!g.plan.houseDesign||!Array.isArray(x.siteHome)||x.siteHome.length>maxItems||
    !x.siteHome.every(i=>i&&Object.hasOwn(furniture,i.type)&&[i.x,i.z,i.level,i.turn].every(Number.isFinite))))return false
  // Replay each purchase against its original input count and equipment.
  // A subsequent panel may now occupy a port that was free at this step.
  let q
  if(x?.kind==='tigo'){
   if(index==null||!strings||!Array.isArray(x.requested)||!Array.isArray(g.built)||g.built.length!==n)return false
   const view={dev:a.towers[0].dev,plan:{...g.plan,count:a.count,layout:g.plan.layout.slice(0,a.count)},
    built:g.built.slice(0,a.count).map((b,i)=>({...b,tigo:optimized.has(i)}))}
   q=optimizerOffer(view,x.requested,a.left,a.wh)
   // Older saves used the reference product label. All payment and module fields still have to match.
   if(x.name==='Tigo TS4-A-O 700 W')q.name=x.name
   for(const i of q.indices)optimized.add(i)
  }else if(x?.kind==='panel'){
   if(![g.plan.layout,g.cables,g.built].every(l=>Array.isArray(l)&&l.length===n))return false
   if(strings&&(!Array.isArray(x.cablesBefore)||x.cablesBefore.length!==a.count||!validStrings(x.cablesBefore,g.dev)))return false
   if(!strings&&('cablesBefore' in x||('cablesAfter' in x)!==(x.bankGroups===true)))return false
   if(x.bankGroups&&(strings||!Array.isArray(x.cablesAfter)))return false
   if(Object.hasOwn(x,'branchVersion')&&(!x.bankGroups||x.branchVersion!==1))return false
   if(x.bankGroups&&!x.branchVersion&&(g.receipt.branchVersion||history(g).slice(0,index).some(o=>o.branchVersion)))return false
   const scenery=sceneryAt(index)
   const view=index==null?g:{...g,dev:a.towers[0].dev,
    ...(index<swapIndex&&originalSite?{loc:originalSite.loc,custom:originalSite.custom}:{}),
    plan:{...g.plan,count:a.count,layout:g.plan.layout.slice(0,a.count),scenery},
    cables:strings?previousStrings??x.cablesBefore:g.cables.slice(0,a.count),
    built:g.built.slice(0,a.count).map((b,i)=>({...b,tigo:optimized.has(i)})),
    retrofit:{history:history(g).slice(0,index)}}
   if(!Object.hasOwn(x,'site')&&Array.isArray(x.slots)&&x.slots.some(s=>s?.site!=null))return false
   // Paid orders retain the port counts and branch pricing of their era.
   q=panelOffers(paidView(view,x),a,x.qty??1,Object.hasOwn(x,'site')?x:null,x)[0]
   if(!!x.bankGroups!==!!q?.bankGroups||JSON.stringify(q?.lengths)!==JSON.stringify(x.lengths))return false
   if(!q?.ok)return false
   if(!strings&&!Object.hasOwn(x,'qty')&&!Object.hasOwn(x,'slots')){
    // Original one-panel receipts predate the quantity selector.
    for(const k of ['qty','slots','mounts','mountName','addedWp'])delete q[k]
    q.parts[1].name=q.parts[1].name.replace(/\d+ × /g,'')
   }else if(!Array.isArray(x.slots)||x.slots.length!==q.slots.length||
     !q.slots.every((slot,i)=>Object.keys(slot).every(k=>x.slots[i]?.[k]===slot[k])))return false
   if(strings)previousStrings=q.cablesAfter
  }else{
   q=offers(g,a,x,true).find(o=>o.id===x?.id)
   if(q&&('siteVersion' in x||'installedAt' in x)){
    if(!q.ok||!['pack','parallel'].includes(q.kind))return false
    if(x.siteVersion!==1&&!([2,3].includes(x.siteVersion)&&q.dev==='sbmax'&&q.kind==='pack'))return false
    // Rebuild using only the paid rows and plot known on this date.
    // Original v1 expansion receipts did not record the resolved position.
    const view=index==null?g:{...g,dev:a.towers[0].dev,
     plan:{...g.plan,count:a.count,layout:g.plan.layout?.slice(0,a.count),scenery:sceneryAt(index)},
     ...(x.siteVersion===3?{built:Array.isArray(g.built)?g.built.slice(0,a.count):null,
      cables:(previousStrings??g.cables).slice(0,a.count)}:{}),
     retrofit:{history:history(g).slice(0,index)}}
    try{
     const paid=paidView(view,x),at=expansionSite(paid,q)
     if(!sameAnchor(at,x.installedAt))return false
     if(x.siteVersion===3){
      q=maxPackOffer(paid,{...q,siteVersion:3,installedAt:at})
      if(x.tileSeat!==1||!sameMaxSurvey(q,x))return false
     }
    }catch{return false}
   }
   if(q?.dev==='sbmax'&&q.kind==='pack'&&x.siteVersion!==3&&
      ['lengths','installedCuts','installedAC','wiringCents','cuts','finalCuts','replacedDC','replacedAC'].some(k=>k in x))return false
   if(q?.kind==='swap'){
    if(x.locationVersion===1){
     let view=g
     if(index!=null){
      const old=x.before
      if(!old||old.dev!==q.from||!Array.isArray(old.cables)||old.cables.length!==a.count||
         old.cables.some((v,i)=>v!==g.cables?.[i])||!Array.isArray(g.plan.layout)||
         g.loc!==x.loc||x.loc===3&&!sameAnchor(g.custom,x.anchor))return false
      view={...g,dev:old.dev,loc:old.loc,custom:old.custom,cables:old.cables,
       tracks:old.tracks,bends:old.bends,acBends:old.acBends,acTrack:old.acTrack,
       plan:{...g.plan,count:a.count,layout:g.plan.layout.slice(0,a.count),scenery:sceneryAt(index)},
       retrofit:{history:history(g).slice(0,index)}}
     }
     try{q=locationOffer(paidView(view,x),q,x.relocated?{custom:x.anchor}:null)}catch{return false}
     if(!sameSiteQuote(q,x))return false
    }else if(['locationVersion','relocated','anchor','loc','lengths','wiringCents','replacedDC','replacedAC'].some(k=>k in x))return false
   }
  }
  if(!q?.ok)return false
  // Absent quantities encode a single legacy pack or a bare head. Never
  // accept an extra journal field that the reconstructed order did not buy.
  for(const key of ['quantity','extraPack','extraPacks','acStorage','acPacks','meterId'])if(x[key]!==q[key])return false
  if(q.kind==='ac'){
   if(q.pack!==x.pack)return false
   if(x.acAt!==undefined&&(!validACSite(x.acAt)||a.acAt&&!sameACSite(x.acAt,a.acAt)))return false
  }
  for(const [k,v] of Object.entries(q)){
   if(k==='parts'||k==='slots'||q.kind==='panel'&&k==='lengths'||q.kind==='swap'&&(k==='anchor'||k==='lengths')||
      q.siteVersion===3&&(k==='installedAt'||k==='lengths'))continue
   if(Array.isArray(v)){
    if(!Array.isArray(x[k])||x[k].length!==v.length||v.some((item,i)=>item!==x[k][i]))return false
   }else if((k==='tower'?target(x):x[k])!==v)return false
  }
  return Array.isArray(x.parts)&&x.parts.length===q.parts.length&&
   q.parts.every((p,i)=>p.branch===x.parts[i]?.branch&&p.pack===x.parts[i]?.pack&&p.lead===x.parts[i]?.lead&&
    Object.keys(p).every(k=>x.parts[i]?.[k]===p[k]))
 }
 for(const [index,x] of history(g).entries()){
  if(!checked(x,index)||x.phase!=='done'||x.connected!==x.connections)return null
  applyTo(a.towers,x)
  if(x.kind==='ac'){a.acStorage=x.acStorage;a.acPacks=x.acPacks;a.acAt??=x.acAt}
  if(x.kind==='parallel'){
   if(!Array.isArray(g.cables)||g.cables.length<a.count)return null
   const inputs=retrofitInputs(g.cables.slice(0,a.count),a.towers.length,initialTowerCount(g)>1,a.grouped)
   if(!Array.isArray(x.hosts)||x.hosts.length!==a.count||x.hosts.some((v,i)=>v!==inputs[i]?.tower))return null
   a.hub=x.hub
  }
  if(x.kind==='panel')for(const s of x.slots??[x]){
   const i=a.count++,slot=g.plan.layout[i]
   if(!strings&&g.cables[i]!== (x.slots?s.cable:s.port)||g.built[i]?.model!==s.model||['model','u','v','yaw','site'].some(k=>slot?.[k]!==s[k]))return null
  }
  if(x.kind==='panel')a.grouped=!!x.bankGroups&&a.count>4
  a.wh=x.wh;a.left=x.left
 }
 if(a.towers[0].dev!==g.dev||!prefix&&(a.count!==n||a.acStorage!==g.plan.acStorage||a.acPacks!==g.plan.acPacks))return null
 if(a.grouped&&(!Array.isArray(g.cables)||!validBankGroups(g.cables.slice(0,a.count),g.dev)))return null
 if(!prefix&&previousStrings?.some((v,i)=>g.cables[i]!==v))return null
 if(prefix&&original?.id==='sbmax')a.verifiedPorts=previousStrings
 if(!prefix&&(optimized.size||g.built?.some(b=>b?.tigo))&&
   (!g.built?.every((b,i)=>!!b?.tigo===optimized.has(i))||!tigoLayoutOK(g)))return null
 const o=r?.order
 if(o!=null){
  if(!checked(o)||!steps(o.kind).includes(o.phase)||!Number.isInteger(o.connected)||o.connected<0
    ||(['test','grid'].includes(o.phase)?o.connected!==o.connections:o.phase==='connect'?o.connected>=o.connections:o.connected!==0))return null
 }
 if((a.acAt||o?.kind==='ac'&&o.acAt)&&!verifiedACSite(g,a,o))return null
 return a
}

// Verify the recorded bay itself, including its bearing surface, equipment,
// scenery and cable clearance. A different free bay cannot validate it.
// Ignore draft scenery and any damaged tail excluded by prefix recovery.
function verifiedACSite(g,a,o){
 const ac=o?.kind==='ac'?o:a
 try{
  let view=g
  if(g.liveScenery||a.count<g.plan.count){
   view={...g,plan:{...g.plan,count:a.count,layout:g.plan.layout.slice(0,a.count),
    scenery:g.liveScenery?.scenery??g.plan.scenery},
    built:g.built.slice(0,a.count),cables:g.cables.slice(0,a.count)}
  }
  if(o?.kind==='panel')view=withNewPanels(view,o)
  const site=acSurvey(view)?.(ac.acStorage,ac.acPacks??0)
  return sameACSite(site,ac.acAt??a.acAt)
 }catch{return false}
}

function operational(g){
 const n=g.plan?.count,d=device(g.dev),s=g.operation
 return g.phase==='operation'&&!g.demo&&!g.trial&&!g.planning&&g.ac&&g.checked&&s&&s.fault!=='outage'
  &&Number.isFinite(s.stored)&&s.stored>=0&&s.stored<=retrofitCapacity(g)+1e-8
  &&Array.isArray(g.built)&&g.built.length===n&&g.built.every(x=>mod(x?.model))
  &&Array.isArray(g.cables)&&g.cables.length===n
  &&(d.strings?validStrings(g.cables,g.dev):bankGroups(g)?validBankGroups(g.cables,g.dev):new Set(g.cables).size===n
   &&g.cables.every(p=>Number.isInteger(p)&&p>0&&p<=d.ports*(initialTowerCount(g)+history(g).filter(x=>x.kind==='parallel').length)))
}

export function startPanelPlan(g,site,qty){
 if(g.retrofit?.order||!ledger(g)||!operational(g))return null
 const draft=newPanelPlan(g,site,qty)
 if(draft)g.retrofitPlan=draft
 return draft
}

export function tigoQuote(g,selection){
 const a=ledger(g)
 const offer=optimizerOffer(g,selection,a?.left??0,a?.wh??0)
 if(!a||!operational(g)||g.retrofit?.order||g.liveScenery||g.operation.monthRun)
  return {...offer,ok:false,reason:'Nur für eine bezahlte Anlage im störungsfreien Betrieb.'}
 return offer
}

// The player confirms an in-game service including commissioning. Verify
// the whole selection and receipt again, then post a single charge.
export function tigoOrder(g,review){
 if(!review?.ok||!Array.isArray(review.requested))return false
 const q=tigoQuote(g,review.requested)
 if(!q.ok||q.id!==review.id||q.left!==review.left||q.cents!==review.cents||q.dev!==review.dev)return false
 const r=g.retrofit??={v:1,history:[],order:null}
 if(r.history.length>=maxOrders)return false
 for(const index of q.indices)g.built[index].tigo=true
 r.history.push({...q,phase:'done',progress:1,connected:1})
 if(g.result&&g.miss)Object.assign(g.result,assessment(g))
 return true
}

// Check the proposed panels and their cable runs against the original AC
// bay. Never recompute that cabinet's location as part of a PV purchase.
function withNewPanels(g,o){
 const next={...g,plan:{...g.plan,layout:g.plan.layout.slice()},built:g.built.slice(),
  cables:g.cables.slice(),tracks:g.tracks?.slice(),bends:g.bends?.slice(),railReady:g.railReady?.slice()}
 commissionPanel(next,o)
 return next
}
function plannedPanels(g,a,draft){
 const options=panelOffers(g,a,draft.qty,draft)
 if(!g.plan.acStorage)return options
 for(const o of options)if(o.ok){
  const place=acSurvey(withNewPanels(g,o))
  if(place&&!place(g.plan.acStorage)){o.ok=false;o.reason=noACSpace}
 }
 return options
}
export function panelQuote(g){
 const draft=g.retrofitPlan
 if(!draft||g.retrofit?.order)return null
 const a=ledger(g)
 if(!a||!operational(g))return null
 return plannedPanels(g,a,draft)[0]??null
}

function swapOption(g,model){
 if(g.swapLocation||g.retrofit?.order||g.liveScenery||!operational(g))return null
 const a=ledger(g)
 return a&&offers(g,a,g.retrofitCart).find(o=>o.kind==='swap'&&o.dev===model)
}
export function beginSwapLocation(g,model){
 const q=swapOption(g,model)
 return !!q&&beginLocation(g,model,q)
}
export function finishSwapLocation(g,apply=true){
 const draft=endLocation(g)
 if(!draft||!apply)return null
 g.retrofitSwap=draft
 return swapQuote(g,draft.model)
}
export function swapQuote(g,model,original=false){
 const offer=swapOption(g,model)
 if(!offer)return null
 const draft=!original&&g.retrofitSwap?.model===model?g.retrofitSwap:null
 return locationOffer({...g,plan:liveLayout(g)},offer,draft)
}

export function retrofitOptions(g){
 if(g.retrofit?.order)return []
 const a=ledger(g)
 if(!a||!operational(g))return []
 const draft=g.retrofitPlan
 const orderRows=draft?plannedPanels(g,a,draft):panelOffers(g,a)
 const equipment=offers(g,a,g.retrofitCart)
 if(equipment.some(o=>o.kind==='ac'&&o.ok)){
  const place=acSurvey(g)
  if(place)for(const o of equipment)if(o.kind==='ac'&&o.ok){
   const bay=place(o.acStorage,o.acPacks)
   if(bay)o.acAt=acSite(bay)
   else{o.ok=false;o.reason=noACSpace}
  }
 }
 return [...orderRows,...equipment]
}

export function retrofitOrder(g,id,review=null){
 const swap=typeof id==='string'&&id.startsWith('swap-')
 const choice=swap?swapQuote(g,id.slice(5)):retrofitOptions(g).find(q=>q.id===id&&q.ok)
 if(!choice?.ok||choice.kind==='panel'&&!g.retrofitPlan||swap&&review&&!sameSiteQuote(choice,review))return false
 if(choice.kind==='ac'&&review&&(review.dev!==choice.dev||review.acStorage!==choice.acStorage||review.wh!==choice.wh||review.acPacks!==choice.acPacks||review.pack!==choice.pack))return false
 if(choice.kind==='ac'&&choice.acAt&&review&&!sameACSite(choice.acAt,review.acAt))return false
 if(choice.installedAt&&review&&!sameAnchor(choice.installedAt,review.installedAt))return false
 if(choice.siteVersion===3&&review&&(!sameMaxSurvey(choice,review)||JSON.stringify(choice.parts)!==JSON.stringify(review.parts)))return false
 if(choice.meterRequired||review&&['id','cents','left','quantity','extraPack','extraPacks','meterId'].some(k=>choice[k]!==review[k]))return false
 if(review&&choice.kind==='panel'&&choice.branchVersion){
  // A stale comparison can have the same grand total but different wiring
  // or a different number of positive/negative Y pairs.
  if(review.branchVersion!==choice.branchVersion||!Array.isArray(review.cablesAfter)||
     review.cablesAfter.length!==choice.cablesAfter.length||choice.cablesAfter.some((v,i)=>v!==review.cablesAfter[i])||
     !Array.isArray(review.parts)||review.parts.length!==choice.parts.length||
     choice.parts.some((p,i)=>['branch','qty','name','price'].some(k=>review.parts[i]?.[k]!==p[k])))return false
 }
 const r=g.retrofit??={v:1,history:[],order:null}
 if(r.history.length>=maxOrders)return false
 r.order={...choice,phase:'unread',progress:0,connected:0}
 if(swap||choice.kind==='panel'||choice.siteVersion===3)r.order.tileSeat=1
 if(swap||choice.installedAt){
  const live=liveLayout(g)
  if(live!==g.plan){
   const siteHome=roomItems(live.houseDesign.home)
   if(JSON.stringify(siteHome)!==JSON.stringify(roomItems(g.plan.houseDesign.home)))r.order.siteHome=siteHome
  }
 }
 delete g.retrofitPlan
 delete g.retrofitSwap
 delete g.retrofitCart
 g.operation.retrofitting=true
 return true
}

export function retrofitStep(g,expectedPhase,expectedConnection){
 const r=g.retrofit,o=r?.order
 if(!o||o.phase!==expectedPhase||!ledger(g)||!operational(g))return false
 const path=steps(o.kind)
 if(o.phase==='connect'){
  if(expectedConnection!=null&&expectedConnection!==o.connected)return false
  o.connected++;o.progress=0
  if(o.connected<o.connections)return true
 }
 if(o.phase!=='test'){
  o.phase=path[path.indexOf(o.phase)+1];o.progress=0
  return true
 }
 return commissionOrder(g,r,o)
}

function commissionOrder(g,r,o){
 // The simulated isolation, removal and reconnection are staged in order.
 // Commit atomically only after the test. Keep every meter counter and
 // absolute battery charge, even when it falls below the new reserve.
 if(o.kind==='swap'){
  o.before=snapshotDevice(g)
  if(o.locationVersion===1){
   const after=swapPreview(g,o)
   g.loc=after.loc;g.custom=after.custom
   if(o.relocated)Object.assign(g,{bends:after.bends,tracks:after.tracks,acBends:after.acBends,acTrack:after.acTrack})
  }
  g.dev=o.dev
  g.cables=[...o.before.cables]
  g.readyAC=g.ac=g.checked=true
  g.wireUndo=g.moveFrom=g.activeCable=g.pendingPort=null
 }
 if(o.kind==='parallel')o.hosts=retrofitInputs(g.cables,o.connections,initialTowerCount(g)>1,bankGroups(g)).map(s=>s.tower)
 if(o.kind==='ac'){
  g.plan.acStorage=o.acStorage
  if(o.acPacks)g.plan.acPacks=o.acPacks
 }
 if(o.kind==='panel')commissionPanel(g,o)
 o.phase='done';o.progress=1
 r.history.push(o);r.order=null
 delete g.operation.retrofitting
 return true
}

// Forecasts use the same purchase and commissioning code as the real
// installation. The live inverter, money and clock stay untouched.
export function previewRetrofit(g,q){
 if(!q?.ok||g.retrofit?.order||g.swapLocation)return null
 let next
 try{next=structuredClone(g)}
 catch{
  // Live render callbacks are optional and omitted by the save format.
  next=JSON.parse(JSON.stringify(g))
 }
 if(q.kind==='tigo')return tigoOrder(next,q)?next:null
 if(q.kind==='pack'||q.kind==='parallel'||q.kind==='swap'||q.kind==='ac'){
  const {id,quantity,extraPack,extraPacks,meterId}=q
  next.retrofitCart={id,quantity,extraPack,extraPacks,meterId}
 }
 if(q.kind==='swap'){
  if(q.relocated)next.retrofitSwap={model:q.dev,loc:3,custom:{...q.anchor}}
  else delete next.retrofitSwap
 }
 if(!retrofitOrder(next,q.id,q.kind==='swap'&&!q.locationVersion?null:q))return null
 const r=next.retrofit,o=r.order
 if(o.cents!==q.cents||o.left!==q.left)return null
 o.connected=o.connections
 commissionOrder(next,r,o)
 return next
}

// Older receipts did not save a location. Freeze the bay that the old
// save would display today, before another scenery or panel edit. Do
// not apply unconfirmed scenery or lose paid panel work still in transit.
function recoverACSite(g){
 const r=g.retrofit,o=r.order
 const original=r.history.find(x=>x.kind==='ac')??(o?.kind==='ac'?o:null)
 if(!original||original.acAt)return
 const view=g.liveScenery?{...g,plan:{...g.plan,scenery:g.liveScenery.scenery}}:g
 const id=original.acStorage
 const packs=o?.kind==='ac'?o.acPacks:g.plan.acPacks
 let site=acSurvey(view)?.(id,original===o?packs:g.plan.acPacks)
 if(original!==o&&(o?.kind==='panel'||o?.kind==='ac')){
  // Keep the pre-delivery position whenever possible. Some legacy orders
  // had already been paid for with only a different bay available.
  const next=o.kind==='panel'?withNewPanels(view,o):view
  const history=site&&r.history.map(x=>x===original?{...x,acAt:acSite(site)}:x)
  if(!history||!acSurvey({...next,retrofit:{...r,history}})?.(id,packs))site=acSurvey(next)?.(id,packs)
 }
 if(site)original.acAt=acSite(site)
}

export function restoreRetrofit(g){
 delete g.retrofitCart
 if(!g.retrofit){
  if(g.operation)delete g.operation.retrofitting
  if(g.plan){delete g.plan.acStorage;delete g.plan.acPacks}
  return true
 }
 if(!ledger(g)||g.retrofit.order&&!operational(g)){
  // A damaged pending order must not roll back an already commissioned
  // installation. Keep its verified prefix and the unmodified original
  // journal for recovery, and block further purchases.
  const previous=g.retrofit,items=history(g)
  // Recheck the surviving prefix even on later loads. A saved "invalid"
  // marker alone must never pass unchecked tower data to the scene.
  const damaged=previous.invalid&&previous.damaged||previous
  g.retrofit={v:1,history:[],order:null,damaged}
  if(g.plan){delete g.plan.acStorage;delete g.plan.acPacks}
  if(previous.v===1)for(let n=Math.min(maxOrders,items.length);n>=0;n--){
   g.retrofit.history=items.slice(0,n)
   if(Array.isArray(previous.surveys))g.retrofit.surveys=previous.surveys
   const kept=ledger(g,true)
   if(!kept)continue
   if(kept.acStorage)g.plan.acStorage=kept.acStorage
   if(kept.acPacks)g.plan.acPacks=kept.acPacks
   g.built?.forEach((b,i)=>{
    if(!b)return
    if(kept.optimized.has(i))b.tigo=true
    else delete b.tigo
   })
   // A bad panel receipt must neither erase an earlier verified storage
   // upgrade nor let an unverified extra panel continue generating power.
   if(kept.count<g.plan.count){
    const tail={}
    for(const [key,owner] of [['layout',g.plan],['built',g],['cables',g],['bends',g],['tracks',g],['railReady',g]]){
     if(!Array.isArray(owner[key]))continue
     tail[key]=owner[key].slice(kept.count)
     owner[key]=owner[key].slice(0,kept.count)
    }
    g.retrofit.damagedPanels=tail
    g.plan.count=kept.count
    const wiring=kept.verifiedPorts??g.retrofit.history.at(-1)?.cablesAfter??items[n]?.cablesBefore
    if(device(g.dev)?.strings&&Array.isArray(wiring)&&wiring.length===kept.count&&validStrings(wiring,g.dev))g.cables=wiring.slice()
   }else if(previous.damagedPanels)g.retrofit.damagedPanels=previous.damagedPanels
   break
  }
  g.retrofit.invalid=true
  if(g.operation)delete g.operation.retrofitting
  return false
 }
 recoverACSite(g)
 const o=g.retrofit.order
 if(o){
  o.progress=Number.isFinite(o.progress)?Math.min(1,Math.max(0,o.progress)):0
  g.operation.retrofitting=true
 }else if(g.operation)delete g.operation.retrofitting
 return true
}
