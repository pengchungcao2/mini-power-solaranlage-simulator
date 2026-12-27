// Endurance check. Every product/variant, nine measured weather years and
// three measured household profiles. Other than identical rigs, run separately.
import fs from 'node:fs'
import assert from 'node:assert/strict'
import {defaultLab,newRig} from '../src/lab-project.js'
import {products,caseFor} from '../src/lab-products.js'
import {generate,residual,trial} from '../src/lab-energy.js'
import cat from '../src/lab-catalog.json' with {type:'json'}
const output=process.argv[2]
assert.ok(output)
const limits=[2713.371,2798.230,2153.384]
const start=performance.now()
const log=(row)=>fs.appendFileSync(output,JSON.stringify({...row,t:(performance.now()-start)/1000,at:new Date().toISOString()})+'\n')
const years=[2019,2022,2024],cities=['munich','berlin','hamburg']
const n=Number(process.argv[3]||9)
for(let step=0;step<n;step++){
 const city=cities[step%3],year=years[step%3+Math.floor(step/3)>2?step%3+Math.floor(step/3)-3:step%3+Math.floor(step/3)],profile=(step*2+Math.floor(step/3))%3
 const sky=new Map(),sample=new Map()
 const p=Object.assign(defaultLab(cat),{city,weather:'dwd'+year,profile:'ops'+(2016+profile),limit:step%3===0?800:step%3===1?1600:30000,
  exportLimit:step%3===0?0:100000,azimuth:[-45,0,45][profile],tilt:[20,35,75][profile],tariff:step%3===0?0:.08,
  reserve:[5,10,20][profile],incident:['none','wifi','outage','heat','shade','snow'][step%6]})
 let dataOnly=0,invalid=0,warnings=0,ok=0,worst=0
 const errors=[],uniqueInv=new Set(),uniqueBat=new Set()
 log({step,city,year,profile,start:true})
 for(const x of products().values()){
  const tryPlan={...p,rigs:[newRig('hms8002wb')]}
  let ex=caseFor(x,tryPlan)
  if(!ex){dataOnly++;continue}
  // A nominal battery tower is not a micro-inverter. The companion is an
  // explicit test fixture, not an offer or a manufacturer pairing.
  if(!x.inv&&ex.resolved.b?.kind==='rack'){
    tryPlan.rigs[0]=newRig(ex.resolved.b.bus==='lv'?'hit10lg3s':'sun10map0')
    ex=caseFor(x,tryPlan)
  }
  const {plan,rig,resolved}=ex
  if(resolved.errors.length){invalid++;errors.push([x.id,resolved.errors]);continue}
  if(resolved.voltage?.caution)warnings++
  const header=[x.m.wp,x.m.count].join('-')
  const token=JSON.stringify([header,rig,plan.limit,x.m.units])
  if(!sample.has(token)){
   if(!sky.has(header))sky.set(header,generate(plan))
   const r=trial(plan,resolved,sky.get(header))
   assert.equal(r.days.length,365)
   assert.ok(r.year&&Number.isFinite(r.year.euros),x.id)
   const e=r.year
   for(const [k,v] of Object.entries(e))assert.ok(Number.isFinite(v)&&(k==='euros'||v>=-1e-8),[k,v,x.id])
   assert.ok(Math.abs(e.load-limits[profile])<1e-6,[x.id,e.load,limits[profile]])
   const net=(e.direct+e.out-e.idle+Math.min(e.idle,0))*p.rate+e.feed*p.tariff
   assert.ok(Math.abs(net-e.euros)<1e-6)
   const sum=r.months.reduce((s,m)=>s+m.euros,0)
   assert.ok(Math.abs(sum-e.euros)<1e-6)
   for(const d of r.days)assert.ok(d.start>=-1e-7&&d.end<=resolved.usable+1e-7)
   worst=Math.max(worst,r.high,Math.abs(residual(e)))
   assert.ok(worst<2e-6,[x.id,worst])
   sample.set(token,e.euros)
   if(sample.size%250===0)log({step,city,year,unique:sample.size,worst,heap:process.memoryUsage().heapUsed})
  }
  if(x.inv)uniqueInv.add(x.inv.id)
  if(x.bat)uniqueBat.add(x.bat.id)
  ok++
 }
 log({step,city,year,done:true,profile,ok,invalid,errors:errors.slice(0,5),warnings,dataOnly,unique:sample.size,fields:sky.size,inv:uniqueInv.size,bat:uniqueBat.size,worst,heap:process.memoryUsage().heapUsed})
 assert.equal(invalid,0)
 assert.equal(ok+dataOnly,4045)
 console.log(city,year,sample.size,ok,dataOnly,worst)
}
log({complete:true})
