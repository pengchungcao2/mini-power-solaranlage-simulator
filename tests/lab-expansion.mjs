import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {defaultLab,newRig,normalize} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {packMenu,withPack} from '../src/lab-expansion.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {liveView} from '../src/lab-live-ui.js'
import {runDay,trial,residual,compare} from '../src/lab-energy.js'
import {benchCard} from '../src/lab-bench.js'
const p=defaultLab(catalog)
const resolve=r=>resolveScenario(p,r,catalog)
const base=(id,inv='hms8002wb')=>newRig(inv,id)
const hybrid=catalog.inverters.find(x=>x.kind==='hybrid'&&x.bus==='hv')?.id
const stacks=[
 ['sb2pro','bp2700',5,15.04],['sb3pro','bp1600',5,10.688],['sb3pro','bp2700',5,16.128],
 ['sb4pro','bp5000',5,30.144],['sbmax','bp7000',5,42],['sbmaxac','bp7000',5,42],
 ['stream5000','stream5000ext',2,15.072],['streamac5000','stream5000ext',2,15.072],
 ['hb4020x','hb4020s',3,16.08],['hb4020ac','hb4020s',3,16.08],
 ['sf2400ac','ab3000x',5,17.28,1],['sf2400pro','ab3000l',5,16.8],['sf2400acplus','ab3000l',5,16.8],
 ['sf800pro2','ab2000l',5,11.52],['sf800','ab2000x',5,11.52,1],['sf800plus','ab2000x',5,11.52],
 ['sf1600acplus','ab2000x',5,11.52],['hyper2000','ab2000x',3,7.68,1],['pvhub2000s','ab2000s',2,7.68,2],
 ['venusd','venusdext',5,15.36],['venusa','venusaext',5,12.72],['jupitercplus','jupitercplusext',3,10.24],
 ['luna5s0','luna5e0',2,15],['luna7s1','luna5e1',2,16.9],['luna14s1','luna7e1',1,20.7],
 ['apx10p','apx50pb1',4,30],['tbat58v2','hv11550v2',3,23]
]
test('A stack adds only the documented modules, never another inverter or an included module twice',()=>{
 for(const [bat,id,n,total,included=0] of stacks){
  const b=catalog.batteries.find(x=>x.id===bat)
  const r=base(bat,b.kind==='rack'?hybrid:undefined),v=resolve(r)
  for(let k=1;k<=n;k++){
   const next=withPack(r,v,catalog,id+':'+k)
   assert.ok(next,bat+' '+id+' × '+k)
   const x=resolve(next)
   assert.equal(x.expansion.count,k)
   assert.equal(x.ac,v.ac)
   assert.deepEqual(x.units,{[bat]:1,[id]:k+included})
   if(k===n)assert.equal(x.nominal,total,bat)
   assert.equal(resolve(withPack(next,x,catalog,'')).cap,v.cap)
  }
  assert.equal(withPack(r,v,catalog,id+':'+(n+1)),null)
 }
})

test('The three live systems replay only the changed lane at the same instant, and save exact pack IDs',()=>{
 const project={...p,rigs:[base('sb3pro'),base('sb4pro'),base('stream5000')]}
 const live=createLiveCompare(project,catalog,null,true)
 const [a,b,c]=live.lanes
 live.jump(3)
 const first=a.frame
 const elapsed=live.elapsed
 assert.ok(live.change(1,'pack','bp5000:2'))
 assert.ok(live.change(2,'pack','stream5000ext:2'))
 assert.equal(live.elapsed,elapsed)
 assert.equal(a.frame,first)
 assert.deepEqual(live.lanes.map(x=>x.capacity),[2.688,15.072,15.072])
 assert.equal(live.change(2,'pack','stream5000:1'),false)
 assert.equal(live.change(1,'pack','bp5000:6'),false)
 assert.equal(live.change(1,'bat','bp5000'),false)
 assert.ok(live.change(0,'pack','bp2700:1'))
 assert.equal(a.capacity,5.376)
 assert.equal(a.run.rig.usable,5.376*(1-p.reserve/100))
 const html=liveView({p:project,liveTest:live,camera:{view:'battery'}})
 assert.equal((html.match(/data-live-rig="pack"/g)||[]).length,3)
 assert.match(html,/BP2700 × 1 · 5,376 kWh/)
 const saved=normalize(JSON.parse(JSON.stringify({...project,rigs:live.lanes.map(x=>x.rig)})),catalog)
 assert.deepEqual(saved.rigs.map(r=>resolve(r).cap),[5.376,15.072,15.072])
 assert.deepEqual(saved.rigs.map(r=>r.pack),['bp2700:1','bp5000:2','stream5000ext:2'])
 assert.ok(live.change(1,'bat','hb4020x'))
 assert.equal(b.capacity,4.02)
 assert.equal(b.rig.pack,undefined)
 assert.equal(live.change(1,'pack','bp5000:1'),false)
 assert.ok(live.change(2,'pack',''))
 assert.equal(c.capacity,5.024)
 assert.ok(live.change(2,'bat',''))
 assert.equal(c.pack.disabled,true)
 assert.equal(live.change(2,'pack','stream5000ext:1'),false)
 assert.equal(project.rigs[0].pack,undefined)
})

test('A legacy custom value, a parallel fleet and a commissioned stack cannot be confused',()=>{
 const bad={...base('sb4pro'),pack:'bp2700:3'}
 for(const patch of [{pack:'bp2700:3.0'},{pack:'stream5000ext:2'},{pack:'bp5000:-1'},{capacity:55},{pack:{id:'bp2700',count:3}}]){
  assert.throws(()=>normalize({...p,rigs:[{...bad,...patch}]},catalog),/Zusatzakku/)
 }
 const custom={...base('sb4pro'),capacity:10.048}
 assert.equal(packMenu(custom,resolve(custom),catalog).value,'keep')
 const sku={...base('sb3pro'),kit:'51594499359067'}
 assert.equal(packMenu(sku,resolve(sku),catalog).value,'bp2700:1')
 assert.equal(packMenu(custom,{...resolve(custom),fleet:true},catalog).disabled,true)
 const data={...p,dev:'solix4',spatial:{rig:{primary:'solix4',pack:'bp5000',count:1}}}
 const r={...custom,installed:true},v=resolveScenario(data,r,catalog)
 assert.equal(packMenu(r,v,catalog).value,'bp5000:1')
 const changed=withPack(r,v,catalog,'bp2700:2')
 assert.equal(resolveScenario(data,changed,catalog).cap,10.4)
 assert.equal(v.plant.kwh,10.048)
 assert.equal(changed.installed,undefined)
})

test('Surplus is stored once on AC and DC, then offsets night consumption without adding PV',()=>{
 const row=f=>Float64Array.from({length:288},(_,i)=>f(i))
 const day={m:0,date:1,gross:row(i=>i<120?1800:0),load:row(i=>i<120?0:700),wire:new Float64Array(288)}
 for(const route of ['ac','dc']){
  const r={...base('sb3pro'),route}
  const pair=[r,{...r,pack:'bp2700:1'}].map(x=>trial(p,resolve(x),{series:[day]}))
  const [a,b]=pair.map(x=>x.year)
  assert.equal(a.solar,b.solar)
  assert.ok(b.out>a.out&&b.grid<a.grid&&b.euros>a.euros)
  assert.ok(pair[1].curve(0)[119].soc>pair[0].curve(0)[119].soc)
  for(const x of [a,b])assert.ok(Math.abs(residual(x))<1e-8)
 }
})

test('A nearly empty imported battery can reach 100% after expansion without a free reserve',()=>{
 const project={...p,weather:'clear',reserve:40,loadScale:0,demand:0,
  panels:Array.from({length:6},()=>({wp:500,angle:0,shade:0})),rigs:[base('sb3pro')]}
 const live=createLiveCompare(project,catalog,{operation:{year:2027,month:5,date:21,minute:0,stored:.3}})
 assert.ok(live.change(1,'pack','bp2700:1'))
 const [a,b]=live.lanes
 assert.equal(b.stored,.3)
 live.jump(1)
 assert.ok(Math.abs(a.stored-2.688)<1e-10)
 assert.ok(Math.abs(b.stored-5.376)<1e-10)
 assert.ok(Math.abs(b.soc-100)<1e-10)
 assert.ok(b.frame.feed<a.frame.feed)
 live.reset()
 assert.equal(b.stored,.3)
})

test('Refilling the missing reserve balances across midnight, including an AC companion',()=>{
 const row=x=>new Float64Array(288).fill(x)
 const day=(gross,load)=>({m:0,date:1,gross:row(gross),load:row(load),wire:row(0)})
 for(const r of [{...base('sb4pro'),pack:'bp5000:2'},{...base('streamultra'),group:'52918717776219'}]){
  const project={...p,reserve:40},v=resolveScenario(project,r,catalog)
  v.reserveGap=v.cap-v.usable
  let state={end:0,secondary:0}
  const step=(gross,load)=>{
   state=runDay(project,v,day(gross,load),state.end,false,state.secondary)
   assert.ok(Math.abs(residual(state.e))<1e-8)
  }
  step(20,0)
  assert.ok(state.end>0&&state.end<v.reserveGap)
  const partial=state.end
  step(0,800)
  assert.equal(state.e.out,0)
  assert.equal(state.end,partial)
  step(3000,0)
  assert.ok(Math.abs(state.end-v.cap)<1e-8)
  step(0,800)
  assert.ok(Math.abs(state.end-v.reserveGap)<1e-8)
 }
})

test('A three-tower retail comparison keeps each head, mixed module order and invoices independent',()=>{
 const group='54516395999579'
 const project={...p,spent:3580,rigs:[{...base('sb4pro'),group}]}
 const original=structuredClone(project)
 const live=createLiveCompare(project,catalog)
 const [a,b,c]=live.lanes
 assert.equal(b.pack.towers.length,3)
 const first=a.run.rig
 live.jump(1)
 const frame=a.frame,time=live.elapsed
 assert.ok(live.change(1,'pack','tower:0:bp5000:2'))
 assert.ok(live.change(1,'pack','tower:0:bp1600:1'))
 assert.ok(live.change(1,'pack','tower:0:bp2700:2'))
 assert.ok(live.change(1,'pack','tower:2:bp2700:2'))
 assert.ok(live.change(2,'pack','tower:1:bp1600:4'))
 assert.equal(live.elapsed,time)
 assert.equal(a.frame,frame)
 assert.equal(a.capacity,11.648)
 assert.equal(b.capacity,34.048)
 assert.equal(c.capacity,18.048)
 assert.equal(b.run.rig.ac,first.ac)
 assert.equal(b.run.rig.chargeLimit,first.chargeLimit)
 assert.deepEqual(b.rig.towerPacks,[['bp1600','bp2700','bp2700','bp5000','bp5000'],[],['bp2700','bp2700']])
 assert.deepEqual(b.run.rig.plant.towers.map(t=>t.key),['sb4pro','sb4pro','sb2pro'])
 assert.deepEqual(b.run.rig.units,{sb4pro:2,sb2pro:1,bp1600:1,bp2700:4,bp5000:2})
 assert.equal(b.pack.count,7)
 for(const bad of ['tower:0:bp1600:2','tower:3:bp2700:1','tower:1:stream5000ext:1','tower:1:bp7000:3','tower:2:bp2700:2.5','bp2700:1'])
  assert.equal(live.change(1,'pack',bad),false)
 const copy=normalize(JSON.parse(JSON.stringify({...project,rigs:live.lanes.map(x=>x.rig)})),catalog)
 assert.deepEqual(copy.rigs.map(r=>resolve(r).cap),[11.648,34.048,18.048])
 assert.equal(copy.spent,3580)
 assert.deepEqual(project,original)
 for(const towerPacks of [[[]],[[],['bp7000'],[]],[[],['sb4pro'],[]],[[],Array(6).fill('bp1600'),[]],['',[],[]],{length:3}]){
  assert.throws(()=>normalize({...copy,rigs:[{...b.rig,towerPacks}]},catalog),/Verteilung/)
 }
 assert.ok(live.change(1,'pack','tower:reset'))
 assert.equal(b.capacity,a.capacity)
 assert.equal(b.rig.towerPacks,undefined)
 assert.equal(c.pack.count,4)
})

test('STREAM AC has two slots per head and legacy unallocated loose packs remain read-only',()=>{
 const duo={...base('streamac5000'),group:'54203626455387'}
 const one=withPack(duo,resolve(duo),catalog,'tower:1:stream5000ext:2')
 assert.equal(resolve(one).cap,20.096)
 assert.equal(withPack(one,resolve(one),catalog,'tower:1:stream5000ext:3'),null)
 const both=withPack(one,resolve(one),catalog,'tower:0:stream5000ext:2')
 assert.equal(resolve(both).cap,30.144)
 assert.deepEqual(resolve(both).units,{streamac5000:2,stream5000ext:4})
 for(const group of ['51766494593371','51770178634075']){
  const ambiguous={...base('sb3pro'),group}
  assert.equal(packMenu(ambiguous,resolve(ambiguous),catalog).disabled,true)
  assert.equal(withPack(ambiguous,resolve(ambiguous),catalog,'tower:0:bp2700:1'),null)
  const project={...p,rigs:[ambiguous]}
  assert.match(benchCard(compare(project,catalog).runs[0],0,project,'#fff'),/2 Geräte/)
 }
})

test('A two-column quote has no tower editor, and cannot be mutated through the comparison API',()=>{
 const group='51166714659163',rig={...base('sb3pro'),group}
 const project={...p,rigs:[rig]},proposed={...p,rigs:[{...rig,towerPacks:[[],['bp2700']]}]}
 const live=createLiveCompare(project,catalog,null,false,{kind:'pack',initial:183000,cents:60800,proposed})
 assert.deepEqual(live.lanes.map(l=>l.capacity),[5.376,8.064])
 assert.equal(live.change(1,'pack','tower:reset'),false)
 assert.equal(live.change(0,'pack','tower:1:bp2700:1'),false)
 const html=liveView({p:project,liveTest:live,camera:{view:'battery'}})
 assert.doesNotMatch(html,/lv-towers|data-live-rig|data-pack-model/)
 assert.equal((html.match(/class="lv-installed"/g)||[]).length,2)
})
