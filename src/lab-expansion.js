// Maximum ADDITIONAL modules on one base. A preassembled base already
// contains its first module(s). Do not count controllers, complete batteries
// on a parallel bus or similarly-sized shop bundles as expansion modules.
import {maxBatteryPower} from './solarbank-max-spec.js'
const series=new Map()
function allow(hosts,id,name,max,source,included=0){
 for(const host of hosts.split(' ')){
  if(!series.has(host))series.set(host,[])
  series.get(host).push({id,name,max,source,included})
 }
}
const banks='sb2pro sb2plus sb2ac sb3pro sb4pro'
const anker='https://www.ankersolix.com/de/products/'
allow(banks,'bp2700','BP2700',5,anker+'a17c53z1-85sr')
allow(banks,'bp5000','BP5000',5,anker+'ae1033z1-85')
allow(banks,'bp1600','BP1600',5,'https://support.ankersolix.com/s/articlemanual?pn=AE103')
// The AE111-specific guide §8 explicitly lists 0–5 BP7000, 7 through 42 kWh.
allow('sbmax','bp7000','BP7000',5,'https://support.ankersolix.com/s/articlemanual?pn=AE111')
allow('sbmaxac','bp7000','BP7000',5,anker+'a17e23z1-80-hes')
allow('stream5000 streamac5000','stream5000ext','STREAM 5000',2,'https://www.ecoflow.com/de/support/faq?category=ecoflow-stream-expansion-battery-5000')
allow('hb4020x hb4020ac','hb4020s','HB-4020-S',3,'https://de.hoymiles.com/products/hibattery-4020-erweiterungsbatterie')
allow('sxt500 sxt500pro','sxtb500','B500',5,'https://sunenergyxt.com/details-500-series')
const zendure='https://www.zendure.de/products/'
allow('sf800','ab2000x','AB2000X',5,zendure+'solarflow-800',1)
allow('sf800pro','ab2000x','AB2000X',5,zendure+'solarflow-800-pro')
allow('sf800plus','ab2000x','AB2000X',5,zendure+'solarflow-800-plus')
allow('sf800pro2','ab2000l','AB2000L',5,zendure+'zendure-solarflow-800-pro-2')
allow('sf1600acplus','ab2000x','AB2000X',5,'https://www.zendure.de/blogs/news/zendure-solarflow-1600-ac-plus-produkt-guide')
allow('sf2400ac','ab3000x','AB3000X',5,zendure+'zendure-solarflow-2400-ac',1)
allow('sf2400acplus','ab3000l','AB3000L',5,zendure+'zendure-solarflow-2400-ac-plus')
allow('sf2400pro','ab3000l','AB3000L',5,'https://www.zendure.de/blogs/news/solarflow-2400-pro-ultimative-produkt-guide')
const hub=zendure+'zendure-solarflow-batterie-ab2000s-ab1000s'
allow('hyper2000','ab2000x','AB2000X',3,hub,1)
allow('pvhub1200 pvhub2000ab1000','ab1000','AB1000',3,zendure+'zendure-solarflow-ab2000-batterie',1)
allow('pvhub2000 pvhub1200ab2000','ab2000','AB2000',3,zendure+'zendure-solarflow-ab2000-batterie',1)
allow('pvhub2000s','ab2000s','AB2000S',2,hub,2)
allow('jupitercplus','jupitercplusext','MST-E2.5ST',3,'https://marstekenergy.com/pages/marstek-jupiter-c-plus-all-in-one')
allow('venusd','venusdext','MST-E2.5ST-D',5,'https://de.marstekenergy.com/products/venus-d-erweiterungsakku')
allow('venusa','venusaext','MST-E2.0ST',5,'https://marstekenergy.com/en-de/blogs/news/plug-in-battery-leads-the-new-trend-in-energy-storage%E4%B8%A8marstek-solar-storage-live-london-2026')
for(const [host,max] of [['luna5s0',2],['luna10s0',1]])
 allow(host,'luna5e0','LUNA 5-E0',max,'https://solar.huawei.com/en/products/LUNA2000-5-10-15-S0/specs/')
for(const [host,max] of [['luna7s1',2],['luna14s1',1]]){
 const source='https://solar.huawei.com/en/products/LUNA2000-7-14-21-S1/specs.html'
 allow(host,'luna7e1','LUNA 7-E1',max,source)
 allow(host,'luna5e1','LUNA 5-E1',max,source)
}
allow('tbat58v2','hv11550v2','HV11550 V2',3,'https://www.solaxpower.com/uploads/file/t-bat-sys-hv-5.8-user-manual-en.pdf#page=10')
for(const [host,max] of [['apx5p',5],['apx10p',4],['apx15p',3]])
 allow(host,'apx50pb1','APX 5.0P-B1',max,'https://de.growatt.com/upload/file/APX_HV_Batteriesystem_Datenblatt_DE_202304.pdf#page=2')

function stack(b,s,count,c){
 const pack=c.batteries.find(x=>x.id===s.id&&x.kind==='expansion')
 if(!(pack?.nominal>0&&b.nominal>0))return null
 const nominal=pack.nominal
 // At some capacities the complete stack has a separate manufacturer rating.
 // In particular, rounded individual SolaX labels cannot be added together.
 const combo=count===1?{...pack.hostSpecs?.[b.id]}:{}
 if(b.id==='sbmax'&&s.id==='bp7000')Object.assign(combo,maxBatteryPower(count))
 if(s.id==='hv11550v2'){
  // https://www.solaxpower.com/uploads/file/t-bat-sys-hv-5.8-datasheet-en.pdf#page=2
  combo.nominal=[0,11.5,17.3,23][count]
  combo.usable=[0,10.4,15.5,20.7][count]
 }
 if(s.id==='luna7e1'||s.id==='luna5e1'){
  combo.dcCharge=combo.dcDischarge=3500*(count+(b.id==='luna7s1'?1:2))
 }
 if(s.id==='luna5e0')combo.dcDischarge=5000
 if(s.id==='apx50pb1')combo.dcDischarge=2500*(count+b.nominal/5)
 const total=combo.nominal??(Math.round(b.nominal*1000)+Math.round(nominal*1000)*count)/1000
 return {...s,nominal,total,count,combo}
}

// Persist an exact model and integer count, never user-supplied kWh or limits.
export function expansionOf(r,c){
 // A separate AC stack has no PV tower record. Its paid BP7000 count
 // travels with the battery, independently of the original inverter.
 if(typeof r.pack!=='string'||r.installed&&!(r.bat==='sbmaxac'&&r.route==='ac')||r.group||r.offerVariant||r.kit||r.host||r.capacity)return null
 const b=c.batteries.find(x=>x.id===r.bat)
 if(!b)return null
 for(const s of series.get(b.id)||[]){
  for(let n=1;n<=s.max;n++)if(r.pack===s.id+':'+n)return stack(b,s,n,c)
 }
 return null
}

const kWh=x=>String(x).replace('.',',')+' kWh'
// A commissioned system already records the assignment. A retail set can
// establish an equally unambiguous layout only when its bill of materials
// consists entirely of supported heads. Never distribute a set of loose
// modules by guessing which of several heads they belong to.
const heads={sb2pro:'SB 2 Pro',sb3pro:'SB 3 Pro',sb4pro:'SB 4 Pro',stream5000:'STREAM 5000',streamac5000:'STREAM AC 5000'}
export function towerSource(plant){
 if(!plant?.multi)return null
 if(plant.towers)return plant.towers.length>=2&&plant.towers.length<=3&&plant.towers.every(t=>Object.hasOwn(heads,t.key))?plant:null
 const towers=[]
 for(const [key,n] of Object.entries(plant.units||{})){
  if(!Object.hasOwn(heads,key)||!Number.isInteger(n)||n<1||n>3)return null
  for(let i=0;i<n;i++)towers.push({key,packs:[]})
 }
 return towers.length>=2&&towers.length<=3?{...plant,towers}:null
}
// BP modules may share one tower, with a combined maximum of five. Order
// the list from bottom to top as in the manufacturer's stacking guidance.
// https://www.ankersolix.com/uk/products/ae1033z1-85-uk-pps
const stackOrder=['bp1600','bp2700','bp5000']
export function towerPlan(source,lists,c){
 const initial=towerSource(source)
 if(!initial||!Array.isArray(lists)||lists.length!==initial.towers.length)return null
 const units={},towers=[],capacities=[]
 let wh=0,changed=false
 for(const [index,t] of initial.towers.entries()){
  const head=c.batteries.find(b=>b.id===t.key)
  const row=lists[index],choices=series.get(t.key)
  if(!head?.nominal||!choices?.length||!Array.isArray(row)||row.length>choices[0].max)return null
  const packs=[]
  let total=Math.round(head.nominal*1000)
  units[t.key]=(units[t.key]||0)+1
  for(const id of row){
   const spec=choices.find(a=>a.id===id)
   const battery=spec&&c.batteries.find(x=>x.id===id&&x.kind==='expansion')
   if(!battery?.nominal||row.length>spec.max)return null
   total+=Math.round(1000*battery.nominal)
   units[id]=(units[id]||0)+1
   packs.push(id)
  }
  packs.sort((a,b)=>stackOrder.indexOf(a)-stackOrder.indexOf(b))
  if(packs.join()!==t.packs.join())changed=true
  towers.push({key:t.key,packs})
  capacities.push(total/1000)
  wh+=total
 }
 return {...initial,towers,units,capacities,kwh:wh/1000,changed,original:initial,
  pack:towers[0].packs[0]??null,n:towers[0].packs.length}
}
function towerMenu(plant,c){
 if(!plant?.towers)return null
 const installed=plant.original||plant
 const plan=towerPlan(installed,plant.towers.map(t=>t.packs),c)
 if(!plan)return null
 const towers=plan.towers.map(({key,packs},i)=>{
  const rows=series.get(key).filter(s=>c.batteries.some(b=>b.id===s.id&&b.kind==='expansion')).map(s=>{
   const count=packs.filter(id=>id===s.id).length
   const limit=s.max-packs.length+count
   const items=Array.from({length:limit+1},(_,n)=>({id:'tower:'+i+':'+s.id+':'+n,name:String(n),n}))
   return {id:s.id,name:s.name,count,items,value:items[count].id}
  })
  return {name:heads[key],capacity:kWh(plan.capacities[i]),rows}
 })
 return {towers,total:kWh(plan.kwh),changed:plan.changed,count:plan.towers.reduce((n,t)=>n+t.packs.length,0)}
}
export function packMenu(r,v,c){
 const b=v.b,items=[]
 const multi=v.fleet&&towerMenu(v.plant,c)
 if(multi)return {value:'',disabled:false,items:[],...multi}
 if(!v.fleet&&!r.group&&b)for(const s of series.get(b.id)||[]){
  for(let n=1;n<=s.max;n++){
   const x=stack(b,s,n,c)
   if(x)items.push({id:s.id+':'+n,name:s.name+' × '+n+' · '+kWh(x.total),pack:x})
  }
 }
 if(!items.length){
  const loose=v.fleet&&Object.keys(v.units||{}).some(id=>c.batteries.some(b=>b.id===id&&b.kind==='expansion'))
  return {value:'',disabled:true,items:[{id:'',name:loose?'Zuordnung fehlt':v.fleet?'Verbund · fest':!v.has?'Ohne Speicher':'Keine Auswahl'}],
   reason:loose?'Das Set weist die Akkus keinem bestimmten Turm zu. Die Bestückung bleibt unverändert.':''}
 }
 // An existing purchase or imported tower counts only when the parts list
 // names a specific module. Never infer the battery type from its capacity.
 let value=v.expansion?r.pack:''
 const nominal=r.capacity||v.nominal
 if(!value&&nominal!==b.nominal){
  const found=items.find(({pack:x})=>Math.abs(x.total-nominal)<1e-6&&
   (v.units?.[x.id]===x.count+x.included||v.extra&&v.selected.id===x.id&&x.count===1))
  value=found?.id??'keep'
 }
 items.unshift({id:'',name:'0 · '+kWh(b.nominal)})
 if(value==='keep')items.unshift({id:value,name:(r.capacity?'Eigener Wert':'Set')+' · '+kWh(nominal)})
 return {value,disabled:false,items}
}
export function withPack(r,v,c,id){
 const menu=packMenu(r,v,c)
 if(menu.towers){
  const rows=v.plant.towers.map(t=>[...t.packs]),original=v.plant.original||v.plant
  const reset=id==='tower:reset'
  if(reset&&!menu.changed)return r
  let found=reset
  for(const [i,tower] of menu.towers.entries())for(const row of tower.rows){
   const item=row.items.find(a=>a.id===id)
   if(!item)continue
   if(item.n===row.count)return r
   rows[i]=rows[i].filter(k=>k!==row.id).concat(Array(item.n).fill(row.id))
   found=true
  }
  if(!found)return null
  const plan=towerPlan(original,rows,c)
  if(!plan)return null
  const next={...r,price:null}
  if(!reset&&plan.changed)next.towerPacks=plan.towers.map(t=>t.packs)
  else delete next.towerPacks
  return next
 }
 if(menu.disabled||!menu.items.some(a=>a.id===id))return null
 if(menu.value===id)return r
 const next={...r,bat:v.b.id,capacity:0,kit:'',host:'',price:null}
 // An A17E2 pack edit changes the simulated AC stack only. Keep the
 // installed PV inverter(s), including the assignment of both HMS units.
 if(v.acStorage!=='sbmaxac')delete next.installed
 for(const key of ['group','offerVariant','pack','towerPacks'])delete next[key]
 if(id)next.pack=id
 return next
}
