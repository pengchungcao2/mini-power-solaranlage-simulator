import {layoutCap,ensure,problems,panelLimit,widthLimit,allowsPanel} from './layout.js'
import {MOUNTS} from './mounts.js'
import {simulate,bankInputs} from './energy.js'
import {newFarm,operateFarm,validFarm,farmBatches} from './solar-park.js'
import {bankGroups,retrofitPacks} from './retrofit-towers.js'
import {occluders,panelSurface} from './shadows.js'
import {retrofitSurface} from './retrofit-surfaces.js'
import {tigoLayoutOK} from './tigo.js'
import {labPasses,labPass,labUnlocked} from './lab-unlocks.js'
import {acStorage} from './ac-retrofit.js'
import {inputWatts,maxBranches,isSXT} from './bank-spec.js'
import {nepSize} from './nep-bdm600x.js'
import {map0Device,map0Options} from './huawei-map0.js'
import {solarbankMax,maxArray,maxStrings,maxBatteryPower,maxBackupW} from './solarbank-max-spec.js'
export const byID=id=>document.getElementById(id)
export const SITES=[
 {id:'fence',name:'Gartenzaun',title:'Die erste Kilowattstunde',icon:'fence',count:1,width:3.1,depth:1.55,desc:'Ein flexibles Modul außen am Gartenzaun neben der Einfahrt.'},
 {id:'balcony',name:'Balkon',title:'Über dem Innenhof',icon:'blinds',count:2,width:4.7,depth:1.6,desc:'Zwei Module mit Haken an der Balkonbrüstung.'},
 {id:'wall',name:'Hauswand',title:'Die Sonnenfassade',icon:'brick-wall',count:2,width:5.2,depth:2.7,desc:'Wandmontage mit zwei verstellbaren Dreiecksträgern je Modul.'},
 {id:'garden',name:'Garten',title:'Am Gartenhaus',icon:'trees',count:2,width:6.4,depth:3.8,desc:'Aufständerung auf einer ebenen, festen Fläche im Garten.'},
 {id:'flat',name:'Flachdach',title:'Hoch hinaus',icon:'building',count:3,width:8.8,depth:5,desc:'Dein erster Höhenauftrag mit Gerüst und Materiallift.'},
 {id:'pitch',name:'Steildach',title:'Über den Dächern',icon:'house',count:4,width:7.8,depth:3.8,desc:'Vier gerahmte Module auf einem geneigten Ziegeldach.'},
 {id:'park',name:'Solarpark',title:'Vom Dach zum Kraftwerk',icon:'land-plot',count:4,width:9.6,depth:4.5,desc:'Baue das Musterfeld. Erweitere deinen Park mit Solarfeldern und Speichern.'}
]
export const PROJECTS=SITES.filter(s=>s.id!=='park')
export const PANELS=[
 {id:'flex',name:'RENEPV Flex',model:'RFMM10NH6-250',wp:250,l:1.159,h:1.009,th:.0025,price:0,kind:'Flexibel'},
 {id:'ulica',name:'Ulica',model:'UL-450M-108BDGN',wp:450,l:1.762,h:1.134,th:.03,price:0,kind:'Glas-Glas'},
 {id:'joly',name:'Jolywood',model:'JW-HD108N-R2',wp:500,l:1.960,h:1.134,th:.03,price:0,kind:'Glas-Glas'},
 {id:'aiko',name:'AIKO',model:'A480-MCE54Db',wp:480,l:1.762,h:1.134,th:.03,price:0,kind:'Glas-Glas'}
]
export const DEVICES=[
 {id:'hms',name:'Hoymiles HMS-800-2WB',short:'HMS-800-2WB',ports:2,watts:800,kwh:0,price:0},
 {id:'hms4',name:'Hoymiles HMS-1600-4WB',short:'HMS-1600-4WB',ports:4,watts:800,kwh:0,price:0},
 {id:'solix',name:'Anker SOLIX Solarbank 3 E2700 Pro',short:'Solarbank 3',ports:4,watts:800,kwh:2.688,price:0},
 {id:'solix4',name:'Anker SOLIX Solarbank 4 E5000 Pro',short:'Solarbank 4 Pro',size:[.46,.355,.305],ports:4,watts:800,kwh:5.024,price:0,euro:1599},
 {id:'sxt500',name:'SunEnergyXT 500',short:'SunEnergyXT 500',size:[.536,.307,.379],ports:4,watts:800,kwh:5.024,price:0,euro:1299,sku:'29001',minPanels:4},
 {id:'sxt500pro',name:'SunEnergyXT 500 PRO',short:'SunEnergyXT 500 PRO',size:[.536,.307,.379],ports:4,watts:800,kwh:5.024,price:0,euro:1349,sku:'29002',minPanels:4},
 {id:'hiX',name:'Hoymiles HiBattery 4020 X',short:'HiBattery 4020 X',size:[.520,.384,.199],ports:4,watts:800,kwh:4.02,price:175},
 // In AC retrofit mode the DC terminals belong to the paired inverter.
 {id:'hiAC',name:'Hoymiles HiBattery 4020 AC',short:'HiBattery 4020 AC',size:[.520,.685,.199],ports:4,watts:800,kwh:4.02,price:165,acOnly:true},
 {id:'eco',name:'EcoFlow STREAM Ultra',short:'STREAM Ultra',size:[.255,.458,.284],ports:4,watts:800,kwh:1.92,price:125},
 {id:'zen',name:'Zendure SolarFlow 800 Pro 2',short:'SolarFlow 800 Pro 2',ports:4,watts:800,kwh:1.92,price:0,euro:479,sku:'12009'},
 {id:'sf2400pro',name:'Zendure SolarFlow 2400 Pro',short:'SolarFlow 2400 Pro',size:[.326,.294,.251],ports:4,watts:800,kwh:2.4,price:0,euro:649,sku:'12007'},
 {id:'eco5',name:'EcoFlow STREAM 5000',short:'STREAM 5000',size:[.295,.489,.298],ports:4,watts:800,kwh:5.024,price:125,euro:1399},
 {id:'hms2000',name:'Hoymiles HMS-2000-4WB',short:'HMS-2000-4WB',ports:4,watts:800,kwh:0,price:0,euro:249,sku:'11009'}
]
// EU kit 82450. The 650 VA peak is not the sustained simulation limit.
// The game prices the standalone inverter (SKU 82001) and modules separately.
const flexMicro={id:'bdm600x',name:'NEP BDM-600X',short:'BDM-600X',brand:'NEP',sku:'82001',
 size:nepSize,kg:2.9,ports:2,mppt:2,watts:600,acPeakVA:650,pvWatts:900,kwh:0,price:0,euro:49}
// The two microinverters remain separate pieces of equipment. Logical
// input numbers follow the devices in the same order as the invoice.
const microPairs=[
 {id:'hmsduo',name:'2 × Hoymiles HMS-2000-4WB',short:'2 × HMS-2000',micros:['hms2000','hms2000'],ports:8,watts:800,kwh:0,price:0},
 {id:'hmsmix',name:'Hoymiles HMS-800-2WB + HMS-2000-4WB',short:'HMS-800 + HMS-2000',micros:['hms','hms2000'],ports:6,watts:800,kwh:0,price:0}
]
export const isMicroPair=id=>microPairs.some(d=>d.id===id)
// HIT family nameplate ratings: Hoymiles HIT-(5-20)L-G3, manual p. 69.
// Grouping, prices and the optional generic battery are game assumptions.
const cabinets=[[10,1349],[12,1529],[15,1699],[20,1899]].flatMap(([kw,euro])=>
 [false,true].map(storage=>({
  id:'hit'+kw+(storage?'b':''),strings:true,ports:4,watts:kw*1000,
  kwh:storage?10:0,price:0,euro:euro+(storage?1799:0),
  name:'Hoymiles HIT-'+kw+'L-G3'+(storage?' + 10 kWh':''),short:'HIT-'+kw+'L-G3',
  size:storage?[.57,1.26,.33]:[.539,.696,.232]
 })))
// Catalogue sun15mb0, and the complete storage bundle (shop SKU 13229).
// The grouped routes are a schematic game layout for four physical inputs.
const huawei=[false,true].map(storage=>({
 id:storage?'huawei15b':'huawei15',brand:'Huawei',strings:true,ports:4,mppt:2,
 watts:15000,pvWatts:22500,kwh:storage?13.8:0,price:0,euro:storage?7789:2129,
 sku:storage?'13229':'13025',short:'SUN2000-15K-MB0',
 name:'Huawei SUN2000-15K-MB0'+(storage?' + LUNA2000-14-S1':''),
 ...(storage?{dcCharge:7000,dcDischarge:7000}:{}),
 size:storage?[.59,1.56,.255]:[.546,.46,.228]
}))
// Four independent MPPT groups in the game. This is a capacity estimate,
// not a string design or a check of a module's electrical compatibility.
export const bankLimit=id=>isSXT(id)||['solix','solix4','eco5'].includes(id)?maxBranches(id)*4:0
export const isBankMPPT=id=>bankLimit(id)>0
export const groupedPV=(p,id)=>Number.isInteger(p?.count)&&p.count>4&&p.count<=bankLimit(id)
// Only an existing receipt identifies a previously purchased bank.
export const initialRig=(p,id,receipt)=>receipt?.model===id?receipt?.rig??null:null
export const initialHubs={
 dock:{name:'Anker SOLIX Power Dock',cents:28390},
 gateway:{name:'EcoFlow STREAM Gateway',cents:39900}
}
export function legacyRig(p,id){
 if(!groupedPV(p,id)||!['solix4','eco5'].includes(id))return null
 const d=device(id),count=Math.ceil(p.count/d.ports),hub=id==='solix4'?'dock':'gateway'
 return {count,hub,ports:d.ports*count,kwh:Math.round(d.kwh*1000)*count/1000,
  linkCostCents:(count-1)*Math.round(d.euro*100)+initialHubs[hub].cents}
}
export function devicesFor(p){
 if(p.count<4){
  const list=DEVICES.filter(d=>!d.minPanels||p.count>=d.minPanels)
  // Inspect the actual slots too. A mixed layout or stale selection cannot
  // turn a single flexible panel into the two-panel package.
  if(p.count===2&&p.id!=='park'&&p.model==='flex'&&
     (!p.layout||p.layout.length===2&&p.layout[0]?.model==='flex'&&p.layout[1]?.model==='flex'))list.unshift(flexMicro)
  return list
 }
 if(p.count===4)return [...DEVICES,...microPairs]
 const wp=ensure(p).reduce((s,a)=>s+mod(a.model).wp,0)
 const rating=cabinets.find(d=>d.watts>=wp)?.watts
 const options=cabinets.filter(d=>d.watts===rating)
 if(maxArray(p.count)&&wp<=solarbankMax.pvWatts&&!p.acStorage)options.push(solarbankMax)
 if(p.count>=12&&p.count<=40)options.push(...map0Options(wp),...huawei.filter(d=>wp<=d.pvWatts))
 options.push(...microPairs.filter(d=>p.count<=d.ports))
 options.push(...DEVICES.filter(d=>groupedPV(p,d.id)))
 return options
}
export function supports(p,d){
 const entry=device(d?.id)
 if(!entry||!devicesFor(p).includes(entry))return false
 return entry.strings?p.count<=40:groupedPV(p,entry.id)||p.count<=entry.ports
}
export const BOOST=[{id:'laser',icon:'scan',name:'Kreuzlinienlaser',price:38,kind:'Größere Fangzone beim Ausrichten'},{id:'drive',icon:'drill',name:'Impulsschrauber',price:65,kind:'Automatischer Stopp im Zielbereich'},{id:'lift',icon:'arrow-up-from-line',name:'Elektrozug',price:90,kind:'Doppelte Hubgeschwindigkeit'}]
// Storage is paid for on the project invoice, never with workshop coins.
export const SOLARPARK={id:'solarpark',name:'Solarpark',icon:'sun',price:250,kind:'Großprojekt · Musterfeld bauen und einen Solarpark über viele Jahre betreiben'}
export const GOODS=[...BOOST,SOLARPARK,...labPasses]
// Old profiles may already contain park statistics or redeemed storage.
// Only the dedicated workshop purchase grants access.
export const parkUnlocked=p=>p?.owned?.includes(SOLARPARK.id)===true
export function parkPlan(profile){
 return parkUnlocked(profile)?{...defaultPlan('park',true),flow:1,street:false}:null
}
export const site=k=>SITES.find(s=>s.id===k), mod=k=>PANELS.find(p=>p.id===k)
export const device=k=>k===solarbankMax.id?solarbankMax:k===flexMicro.id?flexMicro:DEVICES.find(p=>p.id===k)||microPairs.find(p=>p.id===k)||cabinets.find(p=>p.id===k)||huawei.find(p=>p.id===k)||map0Device(k)
export const seriesCount=(n,id)=>id===solarbankMax.id?maxStrings(n):map0Device(id)?Math.min(n,2):Math.ceil(n/10)
export const num=(n,d=0)=>Number(n).toLocaleString('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d})
export const free=()=>({version:1,wallet:0,owned:[],records:{},park:{rows:1,next:0,income:0,reduced:0},trophies:[],fixed:[],completed:0})
export const defaultPlan=(id,career=false)=>{const s=site(id);return {id,city:'munich',azimuth:0,tilt:MOUNTS[id==='park'?'garden':id].angle,count:s.count,width:s.width,depth:s.depth,budget:50000,demand:3200,model:id==='fence'?'flex':career?'ulica':'joly',rate:.3797,career}}
export function capacity(p,k=p.model){return layoutCap({...p,model:k})}
export function ready(p){
 if(p.unitBalcony&&p.id==='balcony'&&(p.model==='flex'&&p.tilt!==90||
  !ensure(p).every(s=>allowsPanel(p,s.model,true))))return false
 return Number.isFinite(p.width)&&p.width>=1&&p.width<=widthLimit(p)&&p.depth>=.6&&p.depth<=12&&Number.isInteger(p.count)&&p.count>=1&&p.count<=panelLimit(p)&&p.rate>=.01&&p.rate<=1&&p.demand>=500&&p.demand<=20000&&!problems(p).bad.size
}
export const weatherDefault={weather:'normal',mode:'auto',reserve:.1,fault:'none'}
// Only commissioned orders enter history. The purchase receipt and the main
// unit's catalogue rating stay intact when extra storage comes online.
export function retrofitCapacity(g){
 const current=g.retrofit?.history?.at(-1)
 const rig=initialRig(g.plan,g.dev,g.receipt)
 return current?current.wh/1000:rig?.kwh??device(g.dev)?.kwh??0
}
// PV input / DC charge in W, matching the test bench. Where no separate
// charging power is recorded use the same half-C estimate for the base
// battery. Extra modules do not add conversion hardware.
const dcHeads={
 solix:[3600,1800],solix4:[5000,2512],hiX:[4000,2000],eco:[2000,960],
 eco5:[5000,2500],zen:[2640,1440],huawei15b:[22500,7000],sxt500:[2500,2400],sxt500pro:[2500,2400],sf2400pro:[3000,2400]
}
function storageInput(d,initial,extra,g){
 if(!d.kwh||d.acOnly)return {}
 if(d.id===solarbankMax.id){
  const {dcCharge,dcDischarge}=maxBatteryPower(retrofitPacks(g))
  return {dcInputW:d.pvWatts,dcChargeW:dcCharge,batteryLimitW:Math.min(dcDischarge,d.watts)}
 }
 if(d.map0)return {dcInputW:d.pvWatts,dcChargeW:d.dcCharge,batteryLimitW:d.dcDischarge}
 if(/^hit(10|12|15|20)b$/.test(d.id))return {dcInputW:2*d.watts,dcChargeW:d.kwh*500}
 const head=dcHeads[d.id]
 if(!head)return {}
 const count=initial?.count??1
 let dcInputW=head[0]*count,dcChargeW=head[1]*count
 for(const x of extra){
  const next=dcHeads[x.dev]
  if(next){dcInputW+=next[0];dcChargeW+=next[1]}
 }
 return {dcInputW,dcChargeW}
}
export function config(g){
 const d=device(g.dev),p=g.plan,layout=ensure(p)
 const series=d.strings&&g.built.length>=5,optimized=series&&tigoLayoutOK(g)
 const mppt=bankGroups(g)?bankInputs(g.built.length,g.cables,maxBranches(g.dev)):null
 const scenery=(!p.career||p.flow||p.liveScenery)&&p.scenery?.length?occluders(p):null
 const areas=new Map([[p.id,p]])
 const panels=g.built.map((x,i)=>{
  const a=mod(x.model),slot=layout[i]
  const site=slot.site??p.id
  if(!areas.has(site))areas.set(site,retrofitSurface(p,site))
  const area=areas.get(site)||p
  const panel={wp:a.wp,shade:x.shade??0,azimuth:p.azimuth+(slot.yaw||0)}
  if(mppt)panel.mppt=mppt[i]
  if(optimized&&x.tigo===true)panel.tigo=true
  if(area!==p){panel.site=area.id;panel.tilt=area.tilt}
  if(g.built.length>1||scenery?.length||area!==p)panel.surface=panelSurface(area,slot,a)
  return panel
 })
 // Each panel appears once and all heads share the project's AC limit.
 const extra=g.retrofit?.history?.filter(x=>x.kind==='parallel')||[]
 const initial=g.receipt?g.receipt.rig:initialRig(p,g.dev)
 const name=initial?initial.count+' × '+d.name+' + '+(initial.hub==='gateway'?'Gateway':'Power Dock'):d.name
 const kwh=retrofitCapacity(g)
 const ac=acStorage(p.acStorage,p.acPacks)
 const model=[name,...extra.map(x=>device(x.dev).short),ac?.name].filter(Boolean).join(' + ')
 return {city:p.city,azimuth:p.azimuth,tilt:p.tilt,panels,pvStep:'minute',...(scenery?.length?{scenery}:{}),
  // Match laboratory and native MAP0 values. A single loss term replaces
  // the generic 14% estimate with 5% other losses and EU efficiency.
  ...(d.map0?{physics:{otherLoss:100*(1-.95*(d.euroEfficiency/100))}}:{}),
  ...(mppt||isSXT(g.dev)||g.dev==='sf2400pro'||d.inputWatts?{inputLimitW:inputWatts(g.dev)}:{}),
  ...storageInput(d,initial,extra,g),...(g.dev==='huawei15b'?{batteryLimitW:7000}:{}),
  ...(g.dev===solarbankMax.id||ac?.id==='sbmaxac'?{backupLimitW:maxBackupW}:{}),
  ...(ac?{acStorage:ac.id,...(ac.packs?{acPacks:ac.packs}:{}),batteryEta:ac.eta,batteryLimitW:ac.watts,
   ...(ac.id==='sbmaxac'?{batteryChargeLimitW:ac.charge}:{})}:{}),
  ...(series?{series:seriesCount(panels.length,g.dev)}:{}),watts:d.watts,kwh,model,demand:p.demand,rate:p.rate,...weatherDefault}
}
export const assessment=g=>{
 const c=config(g),r=simulate(c),y=r.year
 // Only added scenery in free play affects this deduction. Compare before AC
 // clipping so the inverter cannot mask an otherwise shaded module.
 const bare=c.scenery?simulate({...c,scenery:null}).year:y
 const shadeLoss=bare.pv+bare.clipped>0?Math.max(0,1-(y.pv+y.clipped)/(bare.pv+bare.clipped)):0
 const penalty=Math.min(4,Math.round(12*shadeLoss))
 const grades=[['Vorbereitung',Math.max(0,20-5*g.miss.safety),20],['Sitz & Befestigung',Math.max(0,35-3*g.miss.fix),35],['Leitungswege',Math.max(0,25-3*g.miss.wire),25],['Standort & Schatten',Math.max(0,20-penalty-Math.round(50*c.panels.reduce((s,x)=>s+x.shade,0)/c.panels.length)-(g.loc===2&&g.plan.id!=='park'?6:0)),20]]
 const score=grades.reduce((s,x)=>s+x[1],0)
 return {score,grades,annual:y.pv,euro:y.used*c.rate,co2:y.used*.344,used:y.used,feed:y.feed,power:c.panels.reduce((s,x)=>s+x.wp,0),self:y.self,...(c.scenery?{shadeLoss}: {})}
}
// Recover the same one-time milestones on both old and new profiles.
// The record's credit remains the best annual saving, never the bonus.
export function claimMilestones(profile){
 if(!Number.isFinite(profile?.wallet))return 0
 const earned=new Set(Array.isArray(profile.milestones)?profile.milestones:[])
 const before=earned.size
 for(const {id} of SITES){
  const record=profile.records?.[id]
  if(record?.win===true){
   earned.add('career:'+id)
   if(record.score===100)earned.add('perfect:'+id)
  }
  if(id!=='park'&&Number.isFinite(profile.studio?.[id])&&profile.studio[id]>0)earned.add('free:'+id)
 }
 const amount=(earned.size-before)*1000
 if(amount){
  profile.milestones=[...earned]
  profile.wallet+=amount
 }
 return amount
}
export function reward(profile,g){
 const r=assessment(g),rec=profile?.records[g.plan.id]||{},ok=r.score>=70,first=!rec.win,credit=ok?Math.max(0,Math.floor(r.euro)- (rec.credit||0)):0
 if(!profile||g.demo||g.trial||g.plan.id==='park'&&!parkUnlocked(profile))return {...r,credit:0,ok,first}
 if(!g.plan.career&&g.receipt&&!g.demo&&!g.trial&&ok){
  const key=g.plan.id
  profile.studio??={}
  const saved=profile.studio[key]||0,amount=Math.floor(r.euro)
  const bonus=Math.max(0,amount-saved)
  profile.studio[key]=Math.max(saved,amount)
  profile.wallet+=bonus
  const milestone=claimMilestones(profile)
  return {...r,credit:bonus+milestone,milestone,ok,first:!saved}
 }
 if(g.plan.career){
  if(ok){profile.wallet+=credit;profile.records[g.plan.id]={win:true,score:Math.max(rec.score||0,r.score),credit:(rec.credit||0)+credit,co2:Math.max(rec.co2||0,r.co2),euro:Math.max(rec.euro||0,r.euro)}
  if(g.plan.id!=='park')profile.completed=Math.max(profile.completed,PROJECTS.findIndex(x=>x.id===g.plan.id)+1)
  if(r.score>=95&&!profile.trophies.includes('Präzisionsarbeit'))profile.trophies.push('Präzisionsarbeit')
  if(g.plan.id==='park'&&attachPark(profile,g)&&!profile.trophies.includes('Parkleitung'))profile.trophies.push('Parkleitung')}
 }
 const milestone=g.plan.career&&ok?claimMilestones(profile):0
 return {...r,credit:g.plan.career?credit+milestone:0,milestone,ok,first}
}
export function buy(p,id){
 const item=GOODS.find(x=>x.id===id)||labPass(id)
 if(!item||!Number.isFinite(p.wallet)||p.wallet<item.price||p.owned.includes(id)||labUnlocked(p,id))return false
 p.wallet-=item.price;p.owned.push(item.id);return true
}
// Old parks paid coins monthly. Recover their metered history and calendar,
// never pay it out again. The new operating budget is independent of coins.
function savedFarm(p,g){
 const raw=g?.farm??p?.farm
 if(raw!==undefined)return validFarm(raw)?newFarm(raw):null
 const next=p?.next??0,revenue=p?.income??0
 const sold=p?.reduced?p.reduced/.344:revenue/.08
 const last=p?.last?.kwh??0
 if(!Number.isSafeInteger(next)||next<0)return null
 return newFarm({groups:Math.max(p?.rows??1,g?.rows??1),years:Math.floor(next/12),month:next%12,
  generated:sold,sold,revenue,lastSold:last,lastPV:last,lastRevenue:last*.08})
}
function attachPark(profile,g){
 const farm=savedFarm(profile.park,g)
 if(!farm)return false
 const reference=config(g)
 // Older snapshots can contain fewer than four reference modules. The
 // concession uses the average of the installed panels in either case.
 if(!reference.panels.length||reference.panels.length>4)return false
 profile.park={...profile.park,config:reference,farm}
 g.farm=farm
 g.rows=profile.park.rows=Math.min(12,farm.groups)
 if(!farmBatches.includes(g.parkBatch))g.parkBatch=1
 if(![0,1,2].includes(g.parkView))g.parkView=0
 return true
}
export function restorePark(profile,g){
 return parkUnlocked(profile)&&g?.plan?.id==='park'&&!!g.plan.career&&!!g.result?.ok&&!g.demo&&!g.trial&&attachPark(profile,g)
}
export function parkWatts(g){
 const built=g.built?.filter(Boolean)
 return built?.length?built.reduce((n,x)=>n+mod(x.model).wp,0)/built.length:mod(g.plan.model)?.wp??500
}
const parkYears=new WeakMap()
export function parkPotential(c,month){
 if(!Array.isArray(c?.panels)||!c.panels.length||c.panels.length>4)return NaN
 let months=parkYears.get(c)
 if(!months){
  const count=c.panels.length
  // 300 kW per 600 panels. The residential inverter and battery belong to
  // the training exercise only. simulate already incorporates the PV factor.
  const model=simulate({...c,watts:500*count,kwh:0,demand:0})
  months=model.months.map(m=>m.pv*4/count)
  parkYears.set(c,months)
 }
 return months[month]
}
function applyPark(profile,farm,option,batch,watts){
 const p=profile.park
 if(!farm||!p?.config||!operateFarm(farm,option,option===1?parkPotential(p.config,farm.month):0,watts,batch))return false
 p.farm=farm
 p.rows=Math.min(12,farm.groups)
 if(farm.groups>=5&&!profile.trophies.includes('Sonnenfeld'))profile.trophies.push('Sonnenfeld')
 return true
}
export function managePark(profile,g,option,batch=1){
 if(g?.phase!=='park'||g.plan?.id!=='park'||!g.plan.career||!g.result?.ok||g.demo||g.trial||!parkUnlocked(profile))return false
 if(!applyPark(profile,g.farm,option,batch,parkWatts(g)))return false
 g.rows=profile.park.rows
 return true
}
// Compatibility for callers with the old boolean interface. This path
// shares the industrial ledger and cannot mint workshop coins.
export function advancePark(profile,expand=false){
 const p=profile.park,c=p?.config
 if(!parkUnlocked(profile)||!c?.panels?.length||typeof expand!=='boolean')return false
 const watts=c.panels.reduce((s,a)=>s+a.wp,0)/c.panels.length
 return applyPark(profile,p.farm??savedFarm(p),expand?2:1,1,watts)
}
