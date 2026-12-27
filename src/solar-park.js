// Industrial operating model. Amounts are game points, power kW and energy
// kWh. Residential dispatch, household tariffs and career coins do not apply.
export const maxGroups=1_000_000_000
export const farmBatches=[1,10,100,1000]
export const farmCapacity=f=>215*f.cabinets+2032*f.containers
const start={
 month:0,years:0,groups:1,cabinets:1,containers:0,budget:1800000,health:1,
 generated:0,sold:0,stored:0,revenue:0,spent:0,
 lastSold:0,lastPV:0,lastRevenue:0,lastDischarge:0,lastLoss:0
}
const keys=Object.keys(start)
const asset=['','','groups','','cabinets','containers']
const days=[31,28,31,30,31,30,31,31,30,31,30,31]
const daylight=[8,10,12,14,16,16,16,14,12,10,8,8].map(hours=>{
 const weights=new Float64Array(24)
 let sum=0
 for(let j=0;j<hours;j++){
  const w=Math.sin(Math.PI*(j+.5)/hours)
  weights[12-hours/2+j]=w;sum+=w
 }
 return weights.map(w=>w/sum)
})
const sun=[1.45,.95,.60]
const eta=.95
const count=x=>Number.isSafeInteger(x)&&x>=0&&x<=maxGroups
export function validFarm(f){
 return !!f&&typeof f==='object'&&!Array.isArray(f)&&keys.every(k=>Number.isFinite(f[k])&&f[k]>=0&&f[k]<=Number.MAX_SAFE_INTEGER)&&
  Number.isInteger(f.month)&&f.month<12&&Number.isSafeInteger(f.years)&&
  count(f.groups)&&f.groups>=1&&count(f.cabinets)&&count(f.containers)&&
  f.health>=.55&&f.health<=1&&f.stored<=farmCapacity(f)
}
export function newFarm(raw=null){
 const f={...start}
 if(raw!==null){
  if(typeof raw!=='object'||Array.isArray(raw))return null
  for(const key of keys)if(Object.hasOwn(raw,key))f[key]=raw[key]
 }
 return validFarm(f)?f:null
}
export function farmCost(f,option,batch=1){
 if(!farmBatches.includes(batch))return Infinity
 if(asset[option]&&f[asset[option]]>maxGroups-batch)return Infinity
 switch(option){
  case 1:return 0
  case 2:return 150000*batch
  case 3:return 250*f.groups+40*f.cabinets+160*f.containers
  case 4:return 50000*batch
  case 5:return 350000*batch
  default:return Infinity
 }
}

// potential is the already calibrated monthly yield of four sample panels.
// The daily factors average exactly one, also in 28- and 31-day months.
// Only 24 time slots are needed regardless of the number of fields.
function settle(f,potential,watts){
 const n=days[f.month],weights=daylight[f.month]
 const perDay=potential*150/n*f.health,limit=Math.min(300,watts*.6),grid=150*f.groups
 const capacity=farmCapacity(f),pcs=108*f.cabinets+1000*f.containers
 const pv=new Float64Array(24),charge=new Float64Array(24)
 let stored=f.stored,total=0,sold=0,revenue=0,discharged=0,curtailed=0
 for(let d=0;d<n;d++){
  const day=perDay*(d<n-n%3?sun[d%3]:1)
  charge.fill(0)
  for(let h=0;h<24;h++){
   pv[h]=Math.min(limit,day*weights[h])*f.groups
   total+=pv[h]
  }
  // Reserve room first for surplus that would be curtailed. The second
  // pass moves other daytime generation into the evening tariff window.
  for(let pass=0;pass<2;pass++)for(let h=0;h<19;h++){
   const available=pass===0?Math.max(0,pv[h]-grid):pv[h]-charge[h]
   const input=Math.min(available,pcs-charge[h],(capacity-stored)/eta)
   charge[h]+=input
   stored=Math.min(capacity,Math.max(0,stored+input*eta))
  }
  for(let h=0;h<24;h++){
   const direct=Math.min(grid,pv[h]-charge[h]),peak=h>=19&&h<23
   const output=peak?Math.min(stored*eta,pcs,grid-direct):0
   stored=Math.min(capacity,Math.max(0,stored-output/eta))
   sold+=direct+output
   discharged+=output
   curtailed+=Math.max(0,pv[h]-charge[h]-direct)
   revenue+=(direct+output)*(peak?.23:.08)
  }
 }
 return {stored,generated:f.generated+total,sold:f.sold+sold,revenue:f.revenue+revenue,budget:f.budget+revenue,
  lastPV:total,lastSold:sold,lastLoss:curtailed,lastDischarge:discharged,lastRevenue:revenue,
  health:Math.max(.55,f.health-.01),month:(f.month+1)%12,years:f.years+(f.month===11?1:0)}
}
export function operateFarm(f,option,potential,watts=500,batch=1){
 if(!validFarm(f))return false
 const cost=farmCost(f,option,batch)
 if(cost>f.budget||option===3&&f.health===1)return false
 let update
 if(option===1){
  if(!Number.isFinite(potential)||!Number.isFinite(potential*150)||potential<0||!Number.isFinite(watts)||watts<=0)return false
  update=settle(f,potential,watts)
 }else{
  update={spent:f.spent+cost,budget:f.budget-cost}
  if(!(update.budget<f.budget&&update.spent>f.spent))return false
  if(option===3)update.health=1
  else update[asset[option]]=f[asset[option]]+batch
 }
 if(!validFarm({...f,...update}))return false
 Object.assign(f,update)
 return true
}
