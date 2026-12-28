// Portable test bench. Only numeric geometry, model IDs and appliance settings
// cross the boundary. Importing an experiment cannot overwrite a game save.
import {furniture,makeItem,watts} from './room-plan.js'
import {detailsOf,kitsFor} from './lab-offers.js'
import {expansionOf,towerPlan} from './lab-expansion.js'
import {commercialStorage,commercialVariant,commercialTitle,passForModel,lockedStorage} from './lab-home-catalog.js'
import {labPass} from './lab-unlocks.js'
import {acStorage} from './ac-retrofit.js'
import {map0Devices,map0Device} from './huawei-map0.js'
import {installedParts,asBuilt} from './lab-installed.js'
import {retrofitSpent} from './retrofit.js'
import {installedMeter} from './smart-meter.js'
import {groupOffer,materialOffer} from './lab-fleet.js'
import {normalizeSpatial,spatialFromGame,surveyedRuns} from './lab-spatial.js'
import {observedWeatherFor} from './lab-weather.js'
import {normalizeEV} from './ev-charge.js'
import {normalizeMeter} from './lab-profiles.js'
import {normalizeStudy,studyLimits} from './lab-variation.js'
import {CITIES,bankInputs} from './energy.js'
import {maxBranches,isSXT,sb3ComparisonWatts} from './bank-spec.js'
import {maxArray,maxStrings} from './solarbank-max-spec.js'
import {appliances,operatingReserve} from './operation.js'
export const version='solar-lab/1'
export const num=(v,min,max,d=0)=>Number.isFinite(v)?Math.min(max,Math.max(min,v)):d
const choice=(v,options,fallback)=>options.includes(v)?v:fallback
const clean=(v,n=60)=>typeof v==='string'?v.replace(/[\x00-\x1f<>]/g,'').trimStart().slice(0,n).trimEnd():''
const list=(v,n)=>Array.isArray(v)?v.slice(0,n):[]
const defaults={
  azimuth:0,tilt:30,otherLoss:5,albedo:20,offset:0,wind:1.5,shadow:0,shadowFrom:840,shadowTo:1080,
  rate:.35,tariff:0,demand:2400,limit:800,reserve:10,etaAC:82,etaDC:84,etaInv:95,standby:0,
  metres:10,section:6,voltage:38,strings:2,shift:0,spread:0,night:0,lossYear:0,year:1,
  exportLimit:500000,loadScale:100
}
export const limits={
 ...studyLimits,otherLoss:[0,50],albedo:[0,100],offset:[-25,25],wind:[0,25],
 shadowFrom:[0,1439],shadowTo:[0,1439],rate:[0,3],tariff:[0,3],demand:[0,100000],
 etaAC:[30,100],etaDC:[30,100],etaInv:[50,100],section:[1,240],voltage:[1,1500],strings:[1,48],
 spread:[0,180],lossYear:[0,10],year:[1,35],exportLimit:[0,500000]
}
export const mapDevice={hms:['hms8002wb',''],hms4:['hms16004wb',''],solix:['hms8002wb','sb3pro'],
 bdm600x:['bdm600x',''],
 sbmax:['hms8002wb','sbmax'],
 hms2000:['hms20004wb',''],hmsduo:['hms20004wb',''],hmsmix:['hms20004wb',''],
 sxt500:['hms8002wb','sxt500'],sxt500pro:['hms8002wb','sxt500pro'],sf2400pro:['hms8002wb','sf2400pro'],
 huawei15:['sun15mb0',''],huawei15b:['sun15mb0','luna14s1'],
 ...Object.fromEntries(map0Devices.map(d=>[d.id,[d.labInverter,d.labBattery]])),
 solix4:['hms8002wb','sb4pro'],hiX:['hms8002wb','hb4020x'],hiAC:['hms16004wb','hb4020ac'],eco:['hms8002wb','streamultra'],eco5:['hms8002wb','stream5000'],zen:['hms8002wb','sf800pro2']}
export const labSpeeds=[600,3600,10800,36000,108000,360000,10800000]
export const newRig=(inv,bat='',custom=0)=>({inv,bat,route:'auto',capacity:custom,charge:0,discharge:0,price:null,margin:0,manual:0})
// Pre-filter projects can contain an industrial cabinet in any column.
// Preserve the inverter and site study, but remove every battery override
// so the former capacity, power and price cannot affect a household run.
export const homeRig=r=>commercialStorage(r?.bat)?{...newRig(r.inv),study:r.study}:r
const isLoad=a=>typeof a?.type==='string'&&Object.hasOwn(furniture,a.type)&&furniture[a.type][1]>0
export function loadFrom(a,s){
 const program=a.program===true,active=Array.isArray(s?.active)&&a.id!=null&&s.active.includes(a.id)
 return {type:a.type,w:watts(a),from:a.from,to:a.to,on:program||!!active,manual:!program,level:a.level,x:a.x,z:a.z,turn:a.turn}
}
export const loadItem=type=>loadFrom({...makeItem(type,0,0),program:true})
function shape(s){
 const vals=['x','y','z','yaw','w','h','radius','opacity']
 const v={}
 for(const k of vals)if(Number.isFinite(s?.[k]))v[k]=num(s[k],-2000,2000)
 if(s?.planes)v.planes=list(s.planes,32).filter(p=>Array.isArray(p)&&p.length===4&&p.every(Number.isFinite)).map(p=>p.map(x=>num(x,-5000,5000)))
 return v
}
const geometry=s=>['x','y','z'].every(k=>Number.isFinite(s?.[k]))
// User-placed props from the UE5 scene use a simplified envelope in this test.
// Fixed decorative scenery never influences the measured comparison.
function blockers(objects){
 return list(objects,32).filter(o=>geometry(o)&&[o.h,o.w,o.d].every(n=>Number.isFinite(n)&&n>0&&n<100)).map(o=>{
   const tree=o.tree===true,a=o.w*.5,b=o.h*(tree?o.fir?.45:.34:.5),c=o.d*.5
   const slope=num(o.slope,-4,4,0),roof=(o.h-num(o.eaves,0,o.h,o.h))/c
   const planes=[[1,0,0,a],[-1,0,0,a],[0,-1,-slope||0,b],[0,0,1,c],[0,0,-1,c]]
   if(roof>0)planes.push([0,1,roof,b],[0,1,-roof,b])
   else planes.push([0,1,slope,b])
   return {x:o.x,y:o.y+o.h-b,z:o.z,opacity:tree?o.fir?.9:.8:1,radius:Math.hypot(a,b+Math.abs(slope)*c,c),planes}
 })
}
const siteKeys=['balcony','pitch','flat','wall','garden','fence']
const zero={wp:500,shade:0,angle:0}
export class LockedModel extends Error{}
export function normalize(raw,catalog){
 if(raw?.version!==version||!Array.isArray(raw?.panels)||!raw.panels.length||raw.panels.length>48||
    Array.from(raw.panels).some(p=>!Number.isFinite(p?.wp)||p.wp<1||p.wp>1500))throw Error('Keine gültige Anlage. Bitte eine gespeicherte Testdatei mit 1–48 Modulen öffnen.')
 const dev=clean(raw.dev),m=dev.match(/^hit(10|12|15|20)(b?)$/)
 const pair=Object.hasOwn(mapDevice,dev)?mapDevice[dev]:mapDevice.hms
 const inv=m?'hit'+m[1]+'lg3s':pair[0], bat=m?.[2]?'custom':pair[1]
 const spatial=normalizeSpatial(raw.spatial)
 const plant=installedParts(spatial,dev,catalog)
 const ac=(raw.origin==='Spiel'||raw.origin==='UE5'&&raw.acStorage==='sbmaxac')&&
  (['hms','hms4','hms2000','hmsduo','hmsmix'].includes(dev)||
  dev==='bdm600x'&&raw.acStorage==='sbmaxac')&&acStorage(raw.acStorage,raw.acPacks)
 const installed=newRig(inv,ac?.id||bat,m?.[2]?10:plant?.kwh||0)
 if(ac){installed.route='ac';installed.installed=true}
 if(ac?.packs)installed.pack='bp7000:'+ac.packs
 const paired=(dev==='hmsmix'||dev==='hmsduo')&&spatial?.rig?.microPair
 if(plant||paired)installed.installed=true
 // Keep the installed configuration in A. An explicit saved comparison always takes precedence.
 const fromInstallation=['UE5','Spiel'].includes(raw.origin)
 const map0=map0Device(dev)
 const large=fromInstallation&&(raw.panels.length>12||raw.panels.length===12&&inv==='sun15mb0')
 const fourGroups=fromInstallation&&!large&&raw.panels.length>8
 const adjacent=fourGroups?['sb4pro','stream5000']:['sb3pro','sb4pro','sf2400acplus']
 const baseVariants=[installed,...adjacent.filter(id=>id!==installed.bat).slice(0,2).map(id=>{
   const r=newRig(inv,id)
   if(fromInstallation&&!fourGroups&&(!bat||bat==='hiAC'||bat==='hb4020ac')&&catalog.batteries.find(b=>b.id===id)?.acIn)r.route='ac'
   return r
 })]
 // Never suggest a bank with only eight allowed modules for a twelve-panel
 // installation. Keep paid or hand-edited scenarios intact on reload.
 if(fourGroups&&baseVariants.length===2)baseVariants.push({...installed,study:{reserve:raw.reserve===80?10:80}})
 if(fromInstallation&&dev==='sbmax'){
  // Keep the installed tower intact in A. Vary only the count of BP7000
  // packs, avoiding four-input products on a three-string installation.
  const variants=[0,1,2].filter(n=>n!==(plant?.n??0)).slice(0,2)
  baseVariants.splice(1,2,...variants.map(n=>({...newRig(inv,bat),...(n?{pack:'bp7000:'+n}:{})})))
 }else if(fromInstallation&&map0){
  // Keep the installed configuration in A. All three alternatives use
  // the same inverter and replace only the complete S1 tower.
  const others=map0Devices.filter(d=>d.inverterId===map0.inverterId&&d.id!==dev)
  baseVariants.splice(1,2,...others.map(d=>newRig(inv,d.labBattery)))
 }else if(large&&(m||dev==='huawei15'||dev==='huawei15b')){
  const withPack=inv==='sun15mb0'?newRig(inv,'luna14s1'):newRig(inv,'custom',10)
  const alternate=bat?newRig(inv):withPack
  baseVariants.splice(1,2,alternate,{...withPack,study:{reserve:raw.reserve===80?10:80}})
 }
 const ids=new Set(catalog.inverters.map(x=>x.id)), batteries=new Set(['','custom',...catalog.batteries.map(x=>x.id).filter(id=>!commercialStorage(id))])
 // Keep references to the original row, even if an old file contains furniture,
 // unknown appliances or two identical devices on either side of a bad entry.
 const homeIndices=new Map(),home=[]
 list(raw.home,60).forEach((a,i)=>{
  if(!isLoad(a))return
  homeIndices.set(i,home.length)
  home.push({
   type:a.type,w:num(a.w,1,22000,furniture[a.type][1]),from:Math.trunc(num(a.from,0,1439)),to:Math.trunc(num(a.to,0,1439)),on:a.on===true,
   manual:a.manual===true,level:num(a.level,0,1),x:num(a.x,-999,999),z:num(a.z,-999,999),turn:num(a.turn,0,3)
  })
 })
 const rigs=Array.from(Array.isArray(raw.rigs)&&raw.rigs.length?list(raw.rigs,4):baseVariants,source=>{
   const x=homeRig(source)
   if(!ids.has(x?.inv)||!batteries.has(x?.bat)){
    const pass=passForModel(!ids.has(x?.inv)?x?.inv:x?.bat)
    if(pass)throw new LockedModel('Zuerst „'+pass.name+'“ in der Werkstatt freischalten. Die Datei bleibt erhalten.')
    throw Error('Eine Modellnummer fehlt im aktuellen Katalog. Die Datei wurde nicht geändert.')
   }
   if(x.group&&!groupOffer(x.group,x.bat))throw Error('Keine passende Setnummer für diese Kombination.')
   const kit=kitsFor(x.bat).some(k=>k.variant===x.kit)?x.kit:''
   // Derive the group from the stored capacity, so opening the same legacy
   // kit twice cannot switch a single pack into a multi-unit installation.
   const capacity=num(x.capacity,0,500)
   const group=x.group||(!capacity&&kit&&groupOffer(kit,x.bat)?kit:null)
   const offer=materialOffer(x,catalog)?{offerVariant:x.offerVariant}:{}
   const activePair=x.installed&&x.inv===inv&&((paired&&!x.bat)||(ac&&x.bat===ac.id&&x.route==='ac'))
   if(x.pack&&!expansionOf(x,catalog))throw Error('Ungültiger Zusatzakku oder zu viele Module für dieses Grundgerät.')
   const original=asBuilt({spatial,dev},{...x,capacity},catalog)
   const edited=x.towerPacks!=null&&towerPlan(original||groupOffer(group,x.bat),x.towerPacks,catalog)
   if(x.towerPacks!=null&&(!edited||x.pack))throw Error('Ungültige Verteilung der Zusatzakkus auf die Geräte.')
   const singleSB3=!group&&!original?.multi&&detailsOf(x,catalog).b?.id==='sb3pro'
   return {inv:x.inv,bat:x.bat,...(x.pack?{pack:x.pack}:{}),...(activePair||original?{installed:true}:{}),...normalizeStudy(x.study,{panels:raw.panels,home},limits,homeIndices),...(group?{group}:{}),...offer,kit,host:batteries.has(x.host)?x.host:'',route:choice(x.route,['ac','dc','auto'],'auto'),capacity,
    ...(edited?.changed?{towerPacks:edited.towers.map(t=>t.packs)}:{}),
    charge:num(x.charge,0,500000),discharge:num(x.discharge,0,singleSB3?sb3ComparisonWatts:500000),price:Number.isFinite(x.price)?num(x.price,0,999999):null,
    manual:x.manual?num(x.manual,1,100):0,margin:num(x.margin,-1,1)}
 })
 const inputs=Object.fromEntries(Object.entries(defaults).map(([k,d])=>[k,num(raw[k],...limits[k],d)]))
 if(dev==='sbmax'&&maxArray(raw.panels.length)&&!Number.isFinite(raw.strings))inputs.strings=maxStrings(raw.panels.length)
 for(const k of ['strings','shadowFrom','shadowTo','year','shift'])inputs[k]=Math.trunc(inputs[k])
 const ports=raw.panels.map(a=>a.mppt)
 const survey=surveyedRuns(spatial,raw.panels.length)
 if(!Number.isFinite(raw.metres)&&(survey?.[0]?.branches||dev==='sbmax'&&survey?.[0]?.mppt))
  inputs.metres=survey.reduce((a,b)=>a+b.metres,0)/survey.length
 if(survey?.[0]?.branches){
  for(const run of survey)for(const branch of run.branches)ports[branch.index]=run.mppt
  if(!Number.isFinite(raw.strings))inputs.strings=survey.length
 }
 const mppt=isSXT(dev)||['solix','solix4','eco5'].includes(dev)&&ports.some(Boolean)?
  bankInputs(raw.panels.length,ports,maxBranches(dev)):null
 const panels=raw.panels.map((p,i)=>{
  const surface=shape(p.surface)
  const placed=spatial?.panels[i]
  const site=choice(p.site,siteKeys,placed?.site)
  const other=site&&site!==raw.site
  const tilt=num(p.tilt,0,90,other?(placed?.tilt??null):null)
  return {wp:p.wp,shade:num(p.shade,0,1),angle:num(p.angle,-360,360),model:clean(p.model,35),
   ...(mppt?{mppt:mppt[i]}:{}),
   ...(m&&p.tigo===true&&[450,480,500].includes(p.wp)?{tigo:true}:{}),
   ...(site?{site}:{}),...(Number.isFinite(tilt)?{tilt}:{}),
   ...(geometry(surface)&&surface.w>0&&surface.h>0&&Number.isFinite(surface.yaw)?{surface}:{})}
 })
 // One editable object can have up to four convex shadow volumes.
 const scenery=list(raw.scenery??blockers(raw.objects),36*4).map(shape).filter(s=>geometry(s)&&s.radius>0&&s.planes?.length&&s.opacity>=0&&s.opacity<=1)
 const h=raw.backup||{}
 const backup={start:Math.floor(num(h.start,0,1439,1080)),startPct:num(h.startPct,0,100,100),minPct:num(h.minPct,0,100,5),
   eff:num(h.eff,30,100,85),idle:num(h.idle,0,250,10),w:num(h.w,0,20000,0),
   loads:Array.isArray(h.loads)?[...new Set(h.loads.filter(i=>homeIndices.has(i)).map(i=>homeIndices.get(i)))]:home.flatMap((a,i)=>a.on&&(a.type==='fridge'||a.type==='tv')?[i]:[])}
 const picks=[...new Set(list(raw.picks,4).filter(id=>typeof id==='string'&&/^\d{7,18}$/.test(id)&&!commercialVariant(id)))]
 const title=clean(raw.name)
 const city=choice(raw.city,CITIES.map(s=>s.id),'munich')
 return {version,backup,picks,...normalizeMeter(raw),cursor:{...(raw.cursor?.live===true?{live:true}:{}),day:Math.floor(num(raw.cursor?.day,0,364,165)),step:Math.floor(num(raw.cursor?.step,0,287,144)),tempo:choice(raw.cursor?.tempo,labSpeeds,3600)},flush:raw.flush===true,name:title&&!commercialTitle(title)?title:'Meine Anlage',site:choice(raw.site,siteKeys,'balcony'),
   origin:choice(raw.origin,['UE5','Spiel','Test'],'Test'),city,
   ...(raw.storageMode==='direct'?{storageMode:'direct'}:{}),
   weather:choice(raw.weather,['normal','clear','cloudy','rain','snow',...observedWeatherFor(city).map(a=>a[0])],'normal'),incident:choice(raw.incident,['none','snow','outage','wifi','heat','shade'],'none'),
   dev,...(ac?{acStorage:ac.id}:{}),...(ac?.packs?{acPacks:ac.packs}:{}),ev:normalizeEV(raw.ev),meter:clean(raw.meter),spent:num(raw.spent,0,1e6),...inputs,panels,home,scenery,rigs,...(spatial?{spatial}:{})}
}
export function defaultLab(catalog){
 return normalize({version,name:'Balkon',panels:[zero,zero],home:['fridge','tv','dish'].map(loadItem),dev:'hms'},catalog)
}
// In the three live lanes a storage trial always starts with PV alone in
// A. Switch the matched pairs in B/C rather than silently dropping a fifth
// variant when the editor saves its four-slot project.
export function workshopTrial(catalog,id){
 const pass=labPass(id)
 if(!pass)return
 if(pass.pairs[0].models.some(key=>passForModel(key)!==pass||lockedStorage(key)||!catalog.batteries.some(b=>b.id===key)))return
 const inv='hms8002wb'
 const rigs=id==='labInverters'?pass.inverters.flatMap(pair=>pair.models.map(key=>newRig(key))):
  [newRig(inv),...pass.pairs[0].models.map(bat=>newRig(inv,bat))]
 // In this sample the household appliances are added to a 1,000 kWh
 // base load. Sunny afternoons leave surplus to charge the batteries.
 return normalize({...defaultLab(catalog),name:pass.name,demand:1000,rigs},catalog)
}
export function fromGame(g,c,catalog){
 const s=g.operation,count=c.panels.length
 // Old projects only have the six appliance switches. An explicitly empty
 // household is different: the player has removed all appliances.
 const home=s?.home??appliances.filter(([id])=>s?.active?.includes(id)).map(([id])=>({id,type:id}))
 // Copy the active grid-connected policy. Project reserve remains an editable
 // percentage. Pausing storage freezes both directions, even below reserve.
 const settings={...c,...g.settings}
 const reserve=operatingReserve({...settings,reserve:num(settings.reserve,0,1,.1)})
 // Each micro-inverter panel adds one branch. A reconfigured HIT string
 // instead replaces the entire previous cable survey. The order total and
 // incremental purchase lengths are never extra branches.
 let cuts=Array.isArray(g.receipt?.cuts)?[...g.receipt.cuts]:null
 let stackedMax=false
 for(const o of g.retrofit?.history||[]){
  if(o.kind==='pack'&&g.dev==='sbmax'){
   stackedMax=true
   if(Array.isArray(o.finalCuts))cuts=[...o.finalCuts]
  }
  if(o.kind!=='panel')continue
  if(Array.isArray(o.finalCuts))cuts=[...o.finalCuts]
  else for(const slot of o.slots??[o])cuts?.push(slot.metres)
 }
 const spatial=spatialFromGame(g),rig=spatial?.rig
 const runs=surveyedRuns(spatial,count)
 // Existing single-site orders retain their estimate until the cabinet
 // moves or its terminal height changes, including legacy pack orders.
 const paidMax=g.dev==='sbmax'&&!stackedMax&&cuts?.length&&!spatial?.panels.some(a=>a.site&&a.site!==spatial.site)
 if(runs&&!paidMax)cuts=runs.map(x=>x.metres)
 const measured=Array.isArray(cuts)&&cuts.length>0&&cuts.length<=count&&
  Array.from(cuts).every(x=>Number.isFinite(x)&&x>=0)
 const n=measured?cuts.length:c.series??count
 // Three full model names overflow the 60-character project title.
 const name=rig?.tertiary?(rig.hub==='gateway'?'STREAM Gateway':'Power Dock')+' · 3 Geräte · '+count+' Module':
  (c.model||'Anlage')+' · '+count+' Module'
 return normalize({version,origin:'Spiel',name,site:g.plan?.id,dev:g.dev,city:c.city,acStorage:c.acStorage,acPacks:c.acPacks,
   rate:c.rate,demand:c.demand,azimuth:c.azimuth,tilt:c.tilt,panels:c.panels.map((p,i)=>({...p,model:g.built?.[i]?.model??p.model,angle:p.azimuth-c.azimuth})),
   spatial,ev:s?.ev,scenery:c.scenery,home:list(home,60).filter(isLoad).map(a=>loadFrom(a,s)),spent:retrofitSpent(g)/100,
   limit:c.watts,strings:n,metres:measured?cuts.reduce((a,b)=>a+b,0)/n:10,voltage:runs?.[0]?.branches?38:38*count/n,weather:s?.weather||g.settings?.weather,reserve:reserve*100,storageMode:settings.mode,
   meter:installedMeter(g)},catalog)
}
export function active(a,t){
 return a.on&&(a.manual||a.from===a.to||(a.from<a.to?t>=a.from&&t<a.to:t>=a.from||t<a.to))
}
export function dailyWh(a){
 return a.on?a.w*(a.manual?24:((a.to-a.from+1440)%1440||1440)/60):0
}
