import {device,groupedPV,bankLimit} from './rules.js'
export const packs={
 bp7000:['Anker SOLIX BP7000',7000,126634,63,5],
 bp2700:['Anker SOLIX BP2700',2688,60800,27,5],
 bp5000:['Anker SOLIX BP5000',5024,97900,46,5],
 hb4020s:['Hoymiles HB-4020-S',4020,69900,40,3],
 ab2000l:['Zendure AB2000L',1920,39900,21,5],
 ab3000l:['Zendure AB3000L',2880,46900,27,5],
 sxtb500:['SunEnergyXT B500',5024,99900,44,5],
 stream5000:['EcoFlow STREAM Erweiterungsbatterie 5000',5024,119900,44,2]
}
export const wh=id=>Math.round(device(id).kwh*1000)
export const history=g=>Array.isArray(g.retrofit?.history)?g.retrofit.history:[]
// Old v1 receipts have no tower field. Packs then always belonged to the
// first head, and the sole parallel order always installed the second.
export const target=o=>Object.hasOwn(o,'tower')?o.tower:o.kind==='parallel'?1:0
export const head=(dev,tower)=>({tower,dev,pack:null,packs:0,wh:wh(dev)})
// Once paid, adding panels can never silently add another main unit.
export function initialTowerCount(g){
 return [2,3].includes(g.receipt?.rig?.count)?g.receipt.rig.count:1
}
// Old projects with a paid bundle, or a link installed before the fifth
// panel, retain their individual sockets. A later link keeps MPPT groups
// intact, including a player's non-sequential choice of input numbers.
export function bankGroups(g){
 if(g.receipt?.rig||!groupedPV(g.plan,g.dev))return false
 const link=history(g).find(o=>o.kind==='parallel')
 return !link||link.hosts?.length>4
}
export function validBankGroups(cables,id){
 const loads=[0,0,0,0],limit=bankLimit(id)/4
 for(const c of cables)if(!Number.isInteger(c)||c<1||c>4||++loads[c-1]>limit)return false
 return loads.every(n=>n>0)
}
export function applyTo(towers,o){
 // A separate AC battery never changes the original PV head or its inputs.
 if(o.kind==='ac')return
 if(o.kind==='swap')towers[0]=head(o.dev,0)
 if(o.kind==='parallel')towers.push(head(o.dev,towers.length))
 const pack=o.kind==='pack'?o.pack:o.extraPack
 const qty=o.kind==='pack'?o.quantity??1:o.extraPacks
 if(pack&&qty){
  const t=towers[target(o)]
  t.pack=pack;t.packs+=qty;t.wh+=qty*packs[pack][1]
 }
}
export function retrofitTowers(g){
 if(!device(g.dev))return []
 const towers=Array.from({length:initialTowerCount(g)},(_,i)=>head(g.dev,i))
 for(const o of history(g))applyTo(towers,o)
 return towers
}
export const retrofitPacks=(g,tower)=>retrofitTowers(g).reduce((n,t)=>n+(tower==null||t.tower===tower?t.packs:0),0)
// Cable IDs remain unique across the installation. Keep the four original
// socket numbers, including a hand-wired permutation. Further branches take
// the first unused socket on their assigned head, not a fictional PV 5.
export function retrofitInputs(cables,headCount,bundled=false,grouped=false){
 if(grouped)return cables.map(cable=>Number.isInteger(cable)&&cable>0&&cable<=4?
  {tower:(cable-1)%headCount,port:1+Math.floor((cable-1)/headCount),cable}:
  {tower:0,port:null,cable})
 // In older bundled projects every connector was chosen explicitly by
 // the player. Preserve its physical position even when adding a third head.
 if(bundled)return cables.map((cable,i)=>{
  const valid=Number.isInteger(cable)&&cable>0&&cable<=headCount*4
  return valid?{tower:Math.floor((cable-1)/4),port:1+(cable-1)%4,cable}:
   {tower:Math.min(headCount-1,Math.floor(i/4)),port:null,cable}
 })
 const available=Array.from({length:headCount},()=>[1,2,3,4])
 return cables.map((cable,i)=>{
  const tower=i%headCount,free=available[tower]
  const port=free.includes(cable)?cable:free[0]
  if(port)free.splice(free.indexOf(port),1)
  return {tower,port:port??null,cable}
 })
}
export function retrofitParallel(g){
 const o=history(g).findLast(x=>x.kind==='parallel')??null
 const initial=initialTowerCount(g)
 if(initial>1){
  const count=o?target(o)+1:initial
  const base=o??{kind:'parallel',tower:count-1,connections:count,dev:g.dev,from:g.dev,
   hub:g.receipt?.rig?.hub??(g.dev==='eco5'?'gateway':'dock'),cents:g.receipt?.rig?.linkCostCents??0}
  const inputs=retrofitInputs(g.cables??Array(g.plan.count).fill(null),count,true)
  return {...base,hosts:inputs.map(s=>s.tower)}
 }
 if(o&&bankGroups(g)){
  const inputs=retrofitInputs(g.cables,target(o)+1,false,true)
  return {...o,hosts:inputs.map(s=>s.tower)}
 }
 // The link receipt retains the number of modules present when it was
 // installed. Continue its round-robin assignment for subsequent panels.
 if(!o||!(o.hosts?.length<g.cables?.length))return o
 return {...o,hosts:g.cables.map((_,i)=>o.hosts[i]??i%(target(o)+1))}
}
