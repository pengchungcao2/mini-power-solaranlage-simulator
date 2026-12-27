// Endurance / numerical check only. No combination is certified by this test.
// Try every controller, kit and battery with each inverter on the paths in the UI.
import assert from 'node:assert/strict'
import fs from 'node:fs'
import cat from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,newRig,normalize} from '../src/lab-project.js'
import {kitsFor} from '../src/lab-offers.js'
import {resolveScenario,groupOffer} from '../src/lab-fleet.js'
import {trial,generate,residual} from '../src/lab-energy.js'
const out=process.argv[2]
assert.ok(out)
const cityNames=['munich','berlin','hamburg']
const ck=(ok,msg)=>{if(!ok)throw Error(msg)}
const event=o=>fs.appendFileSync(out,JSON.stringify({at:new Date().toISOString(),...o})+'\n')
const fixtures=[],bats=new Set(),invs=new Set()
for(const b of cat.batteries){
 const kits=kitsFor(b.id)
 for(const x of (kits.length?kits:[null])){
  const id=x?.variant||''
  const r={...newRig('hms8002wb',b.id),kit:id}
  if(groupOffer(id,b.id))r.group=id
  fixtures.push(r)
  const resolved=resolveScenario(defaultLab(cat),r,cat)
  if(resolved.route!=='ac'&&resolved.b?.acIn&&!r.group)fixtures.push({...r,route:'ac'})
 }
}
event({fixtures:fixtures.length,total:cat.inverters.length*fixtures.length})
for(let job=0;job<9;job++){
 const a=job%3,year=[2019,2022,2024][Math.floor(job/3)]
 const m=(a+Math.floor(job/3))%3
 const n=[2,4,30][m],strings=[2,4,3][m],city=cityNames[a]
 const p=normalize({...defaultLab(cat),city,weather:'dwd'+year,profile:'ops'+[2018,2016,2017][a],addHome:false,
  limit:[800,1600,20000][m],tilt:[90,22,36][m],azimuth:[0,-90,40][m],voltage:[36,40,360][m],strings,
  panels:Array.from({length:n},(_,i)=>({wp:[415,480,500][m],angle:0,shade:i%9===1?.06:0})),
  metres:[20,4,45][m],incident:['none','snow','wifi','outage','shade','heat','shade','none','outage'][job],
  reserve:[5,10,20][m],standby:[0,2,8][m],tariff:[0,0,.08][m],exportLimit:[0,600,10000][m]},cat)
 const weather=generate(p)
 let tested=0,blocked=0,checked=0,perInv=0,duplicate=0,worst=0
 const single=new Set(),issues={},why={}
 for(const inv of cat.inverters){
  for(const f of fixtures){
   const b={...f,inv:inv.id},r=resolveScenario(p,b,cat)
   const context=[job,inv.id,b.bat,b.kit,b.route].join(' ')
   bats.add(b.bat);invs.add(inv.id)
   if(r.errors.length){blocked++;why[r.errors[0]]=(why[r.errors[0]]||0)+1;continue}
   if(r.integrated){
    const key=[b.bat,b.kit,b.route,b.group].join('/')
    if(single.has(key)){duplicate++;continue}
    single.add(key)
   }
   if(r.voltage?.caution)checked++
   const x=trial(p,r,weather),e=x.year
   ck(Object.values(e).every(Number.isFinite),'invalid '+context)
   ck(x.autonomy>=0&&x.autonomy<=1+1e-8,'coverage '+context)
   ck(x.stored>=0&&x.stored<=r.usable+1e-7,'stored '+context)
   ck(Math.abs(e.euros-((e.load-e.short-e.grid)*p.rate+e.feed*p.tariff))<1e-6,'euro '+context)
   ck(e.feed<=e.solar+1e-7&&e.out<=e.charge+1e-7,'budget '+context)
   ck(e.loss>=-1e-7&&e.clipped>=-1e-7&&e.grid>=-1e-7,'loss '+context)
   const err=Math.max(Math.abs(residual(e)),x.high)
   ck(err<1e-6,'energy '+context)
   worst=Math.max(worst,err)
   for(const t of x.curve((13*tested+17)%365)){
    ck(t.soc>=0&&t.soc<=r.usable+1e-7,'soc '+context)
    ck(t.ac<=p.limit+1e-5,'AC cap '+context)
    ck(t.charge<1e-6||t.out<1e-6,'charge '+context)
    ck(t.feed<1e-6||t.grid<1e-6,'import '+context)
   }
   tested++
  }
  if(++perInv%15===0)event({job,perInv,tested,blocked,duplicate,checked,worst})
 }
 assert.equal(tested+blocked+duplicate,cat.inverters.length*fixtures.length)
 event({job,city,year,n,inv:invs.size,bat:bats.size,tested,blocked,duplicate,checked,worst,why,complete:true})
}
event({end:true})
