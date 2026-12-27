// Exercise the real purchase, retrofit and comparison pipeline without a
// browser, renderer, saved game fixture or external product services.
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {config,defaultPlan,legacyRig} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {simulate,dayModel} from '../src/energy.js'
import {retrofitBudget,retrofitOrder,retrofitStep,restoreRetrofit,startPanelPlan,panelQuote} from '../src/retrofit.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {makeLabHardware} from '../src/lab-hardware.js'
import {compare,residual,generate} from '../src/lab-energy.js'
import {spatialPlan,surveyedRuns,energyPanels} from '../src/lab-spatial.js'
import {copyThree,projectFor} from '../src/lab-variation.js'
import {candidate} from '../src/lab-bench.js'
import {overview,systems,conditions} from '../src/lab-view.js'

const read=value=>JSON.parse(JSON.stringify(value))
const reopen=p=>normalize(read(p),catalog)
const resolve=(p,i=0)=>resolveScenario(projectFor(p,p.rigs[i]),p.rigs[i],catalog)
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' ≠ '+y)
function install({dev,orders,site='garden',surface={},ports,loc=1}){
 const plan={...defaultPlan(site),...surface}
 ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:plan.layout.map((_,i)=>[4,3,5,6][i]??3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:ports||plan.layout.map((_,i)=>i+1)}
 g.operation=newOperation(config(g))
 for(const [id,,area=site] of orders){
  if(id.startsWith('panel-')){
   assert.ok(startPanelPlan(g,area,Number(id.split('-')[2]??1)))
   const offer=panelQuote(g)
   assert.ok(offer?.ok,offer?.reason)
   assert.equal(offer.id,id)
  }
  assert.ok(retrofitOrder(g,id),id)
  for(let n=0;n<16&&g.retrofit.order;n++){
   const {phase,connected}=g.retrofit.order
   assert.ok(retrofitStep(g,phase,connected),phase)
  }
  assert.equal(g.retrofit.order,null)
 }
 return g
}

// Independent totals include accessories. The HMS swap credits only the
// original 139 EUR inverter, the two additional heads each bring one hub.
const dock={dev:'hms',orders:[['swap-solix',94900-6950],['pack-bp2700',60800],['parallel-solix4',159900+28390]],
 cap:10.4,hub:'dock',primary:'sb3pro',secondary:'sb4pro',pack:'bp2700',n:1}
const gateway={dev:'eco5',orders:[['pack-stream5000',119900],['parallel-eco5',139900+39900],['pack-stream5000',119900]],
 cap:20.096,hub:'gateway',primary:'stream5000',secondary:'stream5000',pack:'stream5000ext',n:2}
const cable={dev:'eco',orders:[['parallel-eco',76900+1990]],cap:3.84,hub:'cable',primary:'streamultra',secondary:'streamultra',n:0}
const ac={dev:'hiAC',orders:[['pack-hb4020s',69900]],cap:8.04,primary:'hb4020ac',pack:'hb4020s',n:1}

for(const fixture of [dock,gateway,cable,ac])test((fixture.hub||'AC')+' — commissioned equipment and invoice survive game and bench reloads',()=>{
 const {orders,cap,hub,primary,secondary,pack,n}=fixture
 const game=read(install(fixture))
 assert.ok(restoreRetrofit(game))
 const expected=game.receipt.cents+orders.reduce((sum,[,cents])=>sum+cents,0)
 assert.equal(retrofitBudget(game),game.receipt.start-expected)
 const before=structuredClone(game)
 const p=fromGame(game,config(game),catalog)
 assert.equal(p.rigs.length,3)
 assert.equal(p.rigs[0].installed,true)
 assert.ok(p.rigs.slice(1).every(r=>!r.installed))
 assert.equal(p.spent,expected/100)
 assert.equal(p.rigs[0].price,null)
 assert.deepEqual(p.spatial.rig.hosts,secondary?[0,1]:[0,0])
 assert.equal(p.spatial.rig.hub,hub||null)
 assert.equal(!!p.spatial.rig.box,['dock','gateway'].includes(hub))
 assert.equal(!!p.spatial.rig.second,!!secondary)
 const saved=reopen(reopen(p))
 assert.deepEqual(saved,p)
 const v=resolve(saved)
 assert.deepEqual(v.errors,[])
 assert.equal(v.installed,true)
 assert.equal(!!v.fleet,!!secondary)
 assert.equal(v.cap,cap)
 near(v.usable,cap*.9)
 assert.equal(v.ac,800)
 assert.equal(v.dischargeLimit,800)
 const units={[primary]:1}
 if(secondary)units[secondary]=(units[secondary]||0)+1
 if(pack)units[pack]=n
 assert.deepEqual(v.units,units)
 const hw=makeLabHardware(v)
 try{
  assert.deepEqual(hw.battery.userData.units,units)
  const columns=[{key:primary,packs:Array(n).fill(pack)}]
  if(secondary)columns.push({key:secondary,packs:[]})
  assert.deepEqual(hw.battery.userData.columns,columns)
  assert.equal(hw.inverter?.userData.id,fixture===ac?'hms16004wb':undefined)
 }finally{hw.dispose()}
 // An individually purchased fleet has no shop group or kit link.
 assert.equal(p.rigs[0].group,undefined)
 const html=systems({p:saved,index:0})
 assert.ok(html.includes(v.label))
 assert.ok(!html.includes('href="undefined"'))
 assert.deepEqual(game,before)
})

test('A → B/C copies keep one purchase cost and independent devices, settings and energy ledgers',()=>{
 const g=install(dock),before=structuredClone(g)
 const p=fromGame(g,config(g),catalog)
 const spent=p.spent
 p.rigs[0].study={panels:[{index:0,wp:420}]}
 p.rigs=copyThree(p.rigs)
 const initial=compare(p,catalog).runs
 assert.deepEqual(initial.map(r=>r.rig.price),[null,0,0])
 const reference=structuredClone(initial[0].year)
 for(const run of initial){
  assert.equal(run.rig.installed,true)
  assert.deepEqual(run.year,reference)
  assert.equal(run.plan.spent,spent)
  assert.ok(run.high<1e-8)
 }
 initial[1].plan.spatial.rig.hosts[0]=1
 initial[2].rig.units.bp2700=99
 assert.deepEqual(initial[0].plan.spatial.rig.hosts,[0,1])
 assert.equal(initial[0].rig.units.bp2700,1)
 p.rigs[1].study.panels[0].wp=270
 p.rigs[1].study.reserve=35
 p.rigs[1].price=46.95
 p.rigs[2]=candidate(p,2,'sf800pro2')
 assert.equal(p.rigs[2].price,null)
 p.rigs[2].price=399.10
 const saved=reopen(p),runs=compare(saved,catalog).runs
 assert.deepEqual(runs.map(r=>r.rig.price),[null,46.95,399.10])
 assert.deepEqual(runs.map(r=>r.plan.panels[0].wp),[420,270,420])
 assert.deepEqual(runs.map(r=>r.plan.reserve),[10,35,10])
 assert.deepEqual(runs.map(r=>r.rig.cap),[10.4,10.4,1.92])
 assert.deepEqual(runs.map(r=>!!r.rig.installed),[true,true,false])
 assert.equal(runs[2].rig.plant,undefined)
 assert.equal(runs[2].rig.b.id,'sf800pro2')
 assert.deepEqual(runs[0].year,reference)
 assert.notEqual(runs[1].year.solar,reference.solar)
 const restarted=compare(reopen(saved),catalog).runs
 for(const [i,run] of restarted.entries()){
  assert.equal(run.plan.spent,spent)
  assert.equal(run.rig.price,runs[i].rig.price)
  assert.deepEqual(run.year,runs[i].year)
  near(residual(run.year),0)
 }
 assert.deepEqual(g,before)
})

test('changing the reference or importing an incompatible connector cannot resurrect a fleet by capacity',()=>{
 const g=install(gateway),p=fromGame(g,config(g),catalog)
 p.rigs=copyThree(p.rigs)
 p.rigs[0]=candidate(p,0,'sb4pro')
 const changed=reopen(p)
 assert.ok(!resolve(changed).installed)
 assert.equal(resolve(changed).cap,5.024)
 assert.equal(resolve(changed,1).cap,20.096)
 assert.equal(resolve(changed,2).plant.hub,'EcoFlow STREAM Gateway')
 const raw=read(changed)
 raw.spatial.rig.hub='dock'
 const invalid=reopen(raw)
 assert.ok(!resolve(invalid,1).installed)
 assert.ok(!resolve(invalid,1).fleet)
 assert.deepEqual(reopen(invalid),invalid)
 const manual=read(changed)
 delete manual.rigs[1].installed
 assert.ok(!resolve(reopen(manual),1).fleet)
})

import {compareLink} from '../src/lab-link-trial.js'
for(const item of [dock,gateway,cable,ac])test((item.hub||'AC')+' — isolate head two and its link on the same roof',()=>{
 const game=read(install(item))
 const p=fromGame(game,config(game),catalog)
 const draft=normalize(read(p),catalog),before=structuredClone(draft)
 const t=compareLink(draft,catalog)
 if(!item.secondary){assert.equal(t,null);return}
 assert.ok(t&&!t.error,t?.error)
 assert.deepEqual(draft,before)
 assert.equal(t.cost,item.orders.find(([id])=>id.startsWith('parallel-'))[1]/100)
 assert.ok(Math.abs(t.pair.kwh-item.cap)<1e-6)
 assert.ok(Math.abs(t.single.kwh-({dock:5.376,gateway:15.072,cable:1.92}[item.hub]))<1e-6)
 assert.ok(Number.isFinite(t.saving))
 const ref=compare(draft,catalog).runs[0]
 assert.equal(t.pair.end,ref.days.at(-1).end)
 assert.ok(t.single.end>=0&&t.pair.end>=0)
 assert.equal(t.above,ref.days.filter(d=>d.peakStored>t.single.usable+.001).length)
 for(const row of [t.single,t.pair])assert.ok(row.peak>=row.end-1e-7&&row.peak<=row.usable+1e-7)
 assert.ok(Math.abs(t.single.bill-t.pair.bill-t.saving)<1e-6)
 delete draft.spatial.rig.linkCostCents
 const legacy=compareLink(draft,catalog)
 assert.equal(legacy.cost,null)
 assert.equal(legacy.years,null)
 assert.equal(t.saving,legacy.saving)
})

import {packMenu,withPack} from '../src/lab-expansion.js'
const triples=[
 {hub:'dock',dev:'solix4',orders:['parallel-solix','pack-bp2700-2','parallel-solix4-3','pack-bp2700-3','pack-bp2700-2','pack-bp5000'],
  towers:[{key:'sb4pro',packs:['bp5000']},{key:'sb3pro',packs:['bp2700','bp2700']},{key:'sb4pro',packs:['bp2700']}],
  units:{sb4pro:2,sb3pro:1,bp5000:1,bp2700:3},kwh:25.824,first:10.048,pv:13600,charge:6824,watts:6200,
  add:94900+28390+159900+3*60800,primaryPacks:97900},
 {hub:'gateway',dev:'eco5',orders:['pack-stream5000','parallel-eco5','pack-stream5000-2','parallel-eco5-3',
   'pack-stream5000-3','pack-stream5000-2','pack-stream5000','pack-stream5000-3'],
  towers:Array.from({length:3},()=>({key:'stream5000',packs:['stream5000ext','stream5000ext']})),
  units:{stream5000:3,stream5000ext:6},kwh:45.216,first:15.072,pv:15000,charge:7500,watts:7500,
  add:139900*2+39900+4*119900,primaryPacks:2*119900}
]
for(const f of triples)test(f.hub+' — three installed towers, individual stacks, one hub and one household limit',()=>{
 const game=read(install({site:'pitch',dev:f.dev,orders:f.orders.map(id=>[id])}))
 assert.ok(restoreRetrofit(game))
 const original=structuredClone(game)
 const p=fromGame(game,config(game),catalog)
 const {rig}=p.spatial
 assert.equal(rig.hub,f.hub)
 assert.deepEqual(rig.hosts,[0,1,2,0])
 assert.ok(rig.third&&rig.box)
 assert.deepEqual([rig.count,rig.secondaryCount,rig.tertiaryCount],f.towers.map(t=>t.packs.length))
 assert.equal(p.spent,(game.receipt.cents+f.add+f.primaryPacks)/100)
 assert.equal(rig.linkCostCents,f.add)
 assert.equal(config(game).kwh,f.kwh)
 assert.deepEqual(reopen(reopen(p)),p)
 // Native imports supply the physical survey but no saved bench variants.
 const raw=read(p)
 raw.origin='UE5'
 delete raw.rigs
 const q=reopen(raw),v=resolve(q)
 assert.deepEqual(v.errors,[])
 assert.deepEqual(v.plant.towers,f.towers)
 assert.deepEqual(v.units,f.units)
 assert.equal(v.cap,f.kwh)
 near(v.usable,f.kwh*.9)
 assert.equal(v.trackers,12)
 assert.equal(v.pvMax,f.pv)
 near(v.chargeLimit,f.charge)
 assert.equal(v.ac,800)
 assert.equal(v.dischargeLimit,800)
 const higher=resolve({...q,limit:16000})
 assert.equal(higher.ac,f.watts)
 assert.equal(higher.dischargeLimit,f.watts)
 const hw=makeLabHardware(v)
 try{
  assert.deepEqual(hw.battery.userData.columns,f.towers)
  assert.deepEqual(hw.battery.userData.units,f.units)
 }finally{hw.dispose()}
 const t=compareLink(q,catalog)
 assert.ok(t&&!t.error,t?.error)
 assert.equal(t.cost,f.add/100)
 assert.equal(t.heads,3)
 assert.equal(t.single.kwh,f.first)
 assert.equal(t.pair.kwh,f.kwh)
 const result=compare(q,catalog),run=result.runs[0]
 near(residual(run.year),0)
 assert.ok(run.high<1e-8)
 assert.ok(run.days.every(d=>d.peakStored<=v.usable+1e-8))
 assert.ok(run.curve(165).every(row=>row.ac<=800+1e-8))
 const html=overview({p:q,result,linkTest:t,day:0,step:0,metric:'euros'})
 assert.match(html,/Alle drei Geräte/)
 assert.match(html,/Geräte 2 und 3 mit/)
 assert.doesNotMatch(html,/Zweites Gerät mit|NaN|undefined/)
 assert.match(systems({p:q,index:0}),/3 Hauptgeräte/)
 // Editing a tower is an experiment only. The physical installation and the
 // paid journal survive saving, loading, switching the tower and resetting.
 const rigBefore=structuredClone(q.spatial.rig)
 const changed=withPack(q.rigs[0],v,catalog,f.hub==='dock'?'tower:1:bp5000:2':'tower:2:stream5000ext:0')
 const saved=reopen({...q,rigs:[changed]})
 const edited=resolve(saved)
 near(edited.cap,f.kwh+(f.hub==='dock'?10.048:-10.048))
 assert.equal(edited.ac,v.ac)
 assert.equal(edited.chargeLimit,v.chargeLimit)
 assert.deepEqual(saved.spatial.rig,rigBefore)
 assert.equal(saved.spent,q.spent)
 assert.deepEqual(edited.plant.towers[0].packs,v.plant.towers[0].packs)
 assert.deepEqual(edited.plant.towers[f.hub==='dock'?1:2].packs,f.hub==='dock'?['bp2700','bp2700','bp5000','bp5000']:[])
 assert.ok(packMenu(changed,edited,catalog).changed)
 assert.ok(compareLink(saved,catalog).error)
 assert.match(systems({p:saved,index:0}),/Zusatzakkus je Turm/)
 const reset=withPack(saved.rigs[0],edited,catalog,'tower:reset')
 assert.deepEqual(resolve(reopen({...saved,rigs:[reset]})).plant,v.plant)
 assert.deepEqual(game,original)
 for(const change of [{tertiaryCount:6},{secondaryCount:-1},{third:null},{secondaryPack:'ab2000l'},
   {secondary:null},{tertiary:f.hub==='dock'?'eco5':'solix4'}]){
  const invalid=read(raw)
  Object.assign(invalid.spatial.rig,change)
  assert.ok(!resolve(reopen(invalid)).installed)
 }
})

test('a bare first tower, a single pack on tower two and an uncommissioned order leave the first tower untouched',()=>{
 const game=install({dev:'solix',orders:[['parallel-solix4'],['pack-bp5000-2']]})
 const p=fromGame(game,config(game),catalog),t=compareLink(p,catalog)
 assert.equal(t.single.kwh,2.688)
 assert.equal(t.pair.kwh,12.736)
 assert.equal(t.cost,(159900+28390+97900)/100)
 assert.ok(retrofitOrder(game,'pack-bp5000-2'))
 const staged=fromGame(game,config(game),catalog)
 assert.deepEqual(staged.spatial,p.spatial)
 assert.deepEqual(resolve(staged).plant.towers,[{key:'sb3pro',packs:[]},{key:'sb4pro',packs:['bp5000']}])
})
test('a fully populated Power Dock counts fifteen packs, with power from the three heads only',()=>{
 const packs=['','-2','-3'].flatMap(suffix=>Array(5).fill(['pack-bp5000'+suffix]))
 const game=install({site:'flat',dev:'solix4',orders:[['parallel-solix4'],['parallel-solix4-3'],...packs]})
 assert.ok(restoreRetrofit(game))
 const p=reopen(fromGame(game,config(game),catalog)),v=resolve(p)
 assert.deepEqual(v.units,{sb4pro:3,bp5000:15})
 assert.equal(v.cap,90.432)
 assert.equal(v.chargeLimit,3*2512)
 assert.deepEqual(v.plant.towers.map(t=>t.packs.length),[5,5,5])
 assert.equal(p.spatial.rig.linkCostCents,159900*2+28390+97900*10)
})
test('old second units are bare and an Ultra cable cannot carry a third head',()=>{
 const legacy=install(gateway),old=fromGame(legacy,config(legacy),catalog)
 delete old.spatial.rig.secondaryCount
 delete old.spatial.rig.secondaryPack
 const restored=resolve(reopen(old))
 assert.equal(restored.cap,20.096)
 assert.deepEqual(restored.plant.towers[1].packs,[])
 const game=install(cable),raw=fromGame(game,config(game),catalog)
 delete raw.rigs
 Object.assign(raw.spatial.rig,{tertiary:'eco',third:raw.spatial.rig.second})
 assert.ok(!resolve(reopen(raw)).installed)
})

test('one eight-panel delivery adds eight measured DC runs and eight mounts, including all inputs after PV 4',()=>{
 const g=install({dev:'solix',surface:{count:3,width:9,depth:6},ports:[3,1,2],
  orders:[['parallel-solix'],['parallel-solix-3'],['panel-joly-8']]})
 assert.ok(restoreRetrofit(g))
 const order=g.retrofit.history.at(-1),before=read(g)
 assert.equal(order.mounts,8)
 const p=fromGame(g,config(g),catalog)
 assert.deepEqual(read(g),before)
 assert.deepEqual(reopen(p),p)
 assert.equal(p.panels.length,11)
 assert.equal(p.panels.reduce((s,x)=>s+x.wp,0),5500)
 assert.equal(p.strings,11)
 assert.equal(p.voltage,38)
 near(p.metres*11,[...g.receipt.cuts,...order.slots.map(x=>x.metres)].reduce((s,x)=>s+x,0))
 const link=94900*2+28390
 assert.equal(p.spent,(g.receipt.cents+link+order.cents)/100)
 const {rig,wires,panels}=p.spatial
 assert.equal(rig.linkCostCents,link)
 assert.equal(panels.length,11)
 assert.equal(wires.length,12)
 assert.deepEqual(rig.hosts,[0,1,2,0,1,2,0,1,2,0,1])
 assert.deepEqual(rig.localPorts,[3,1,2,...order.slots.map(x=>x.port)])
 assert.equal(new Set(rig.hosts.map((h,i)=>h*4+rig.localPorts[i])).size,11)
 const run=compare(p,catalog).runs[0]
 assert.equal(run.rig.trackers,12)
 assert.equal(run.rig.ac,800)
 assert.equal(run.field.length,11)
 near(run.field.reduce((s,x)=>s+x,0),run.year.solar)
 near(residual(run.year),0)
 assert.ok(run.curve(165).every(row=>row.ac<=800+1e-8))
 assert.match(compareLink(p,catalog).error,/11 Stränge.*PV-Eingänge/)
 const hw=makeLabHardware({b:run.rig.b,integrated:true,units:{sb3pro:1}})
 try{
  for(const [i,index] of rig.hosts.entries()){
   const tower=[p.spatial.battery,rig.second,rig.third][index]
   const socket=hw.battery.userData.ports['pv'+(rig.localPorts[i]-1)]
   const endpoint=new Vector3(...socket).applyAxisAngle(new Vector3(1,0,0),-tower.tilt*Math.PI/180)
    .applyAxisAngle(new Vector3(0,1,0),tower.yaw*Math.PI/180).add(tower)
   const wire=wires.find(w=>w.kind==='dc'&&w.index===i)
   assert.ok(endpoint.distanceTo(wire.points.at(-1))<.000002,'PV '+(i+1))
  }
 }finally{hw.dispose()}
})

test('new banks share four parallel inputs on a single unit, legacy invoices retain every purchased head',()=>{
 for(const dev of ['solix','solix4','eco5'])for(const count of dev==='solix'?[5,8]:[4,5,8,9,12]){
  const ports=Array.from({length:count},(_,i)=>4-i%4)
  const g=install({dev,site:'flat',surface:{count,width:12,depth:8},ports,orders:[]})
  const c=config(g),p=reopen(fromGame(g,c,catalog))
  assert.equal(c.watts,800)
  near(c.kwh,dev==='solix'?2.688:5.024)
  assert.equal(p.spatial.rig,undefined)
  assert.equal(p.strings,count)
  assert.equal(p.voltage,38)
  if(count>8)assert.ok(p.rigs.every(r=>r.bat!=='sb3pro'))
  if(count>4){
   assert.deepEqual(p.panels.map(x=>x.mppt),ports)
   assert.equal(c.inputLimitW,dev==='solix'?900:1250)
   const day=dayModel({...c,weather:'clear',panels:c.panels.map(m=>({...m,wp:1000}))})
   const noon=day.at(780)
   for(let k=1;k<=4;k++){
    const watts=noon.panels.reduce((s,n,i)=>s+(ports[i]===k?n:0),0)
    assert.ok(watts<=c.inputLimitW*.945+1e-7)
    if(count===(dev==='solix'?8:12))near(watts,c.inputLimitW*.945)
   }
  }
 }
 for(const dev of ['solix4','eco5'])for(const count of [4,5,8,9,12]){
  const ports=Array.from({length:count},(_,i)=>count-i)
  const g=install({dev,site:'flat',surface:{count,width:12,depth:8},ports,orders:[]})
  if(count>4)g.receipt.rig=legacyRig(g.plan,dev)
  const c=config(g),p=reopen(fromGame(g,c,catalog))
  const heads=Math.ceil(count/4)
  near(c.kwh,heads*5.024)
  assert.equal(c.watts,800)
  assert.equal(c.panels.length,count)
  assert.equal(c.series,undefined)
  assert.equal(g.receipt.cents/100,p.spent)
  assert.equal(p.strings,count)
  if(heads===1){assert.equal(p.spatial.rig,undefined); continue}
  const r=p.spatial.rig
  assert.deepEqual(r.hosts,ports.map(i=>Math.floor((i-1)/4)))
  assert.deepEqual(r.localPorts,ports.map(i=>1+(i-1)%4))
  assert.equal(r.linkCostCents,g.receipt.rig.linkCostCents)
  assert.equal(r.hub,dev==='solix4'?'dock':'gateway')
  const v=resolve(p)
  near(v.cap,c.kwh)
  assert.equal(v.plant.towers.length,heads)
  assert.equal(v.ac,800)
 }
})

test('HMS pairs retain independent plugs and a shared 800 W limit, Huawei retains its optional LUNA and meter',()=>{
 for(const [dev,count] of [['hms2000',4],['hmsmix',6],['hmsduo',8],['huawei15',14],['huawei15b',14]]){
  const micro=dev.startsWith('hms'),pair=micro&&count>4
  const ports=Array.from({length:count},(_,i)=>micro?count-i:1+Math.floor(i*2/count))
  const g=install({dev,site:'flat',surface:{count,width:12,depth:8},ports,orders:[]})
  const c=config(g),p=reopen(fromGame(g,c,catalog)),v=resolve(p)
  assert.equal(c.watts,micro?800:15000)
  assert.equal(p.rigs[0].inv,micro?'hms20004wb':'sun15mb0')
  assert.equal(v.ac,c.watts)
  assert.equal(v.errors.length,0)
  if(micro)assert.equal(p.meter,'')
  else assert.ok(p.rigs.every(r=>r.inv==='sun15mb0'&&(!r.bat||r.bat==='luna14s1')))
  if(pair){
   assert.equal(v.microPair.length,2)
   assert.equal(p.rigs[0].installed,true)
   assert.deepEqual(v.microPair.map(i=>i.id),[dev==='hmsmix'?'hms8002wb':'hms20004wb','hms20004wb'])
   assert.equal(p.spatial.battery,undefined)
   assert.deepEqual(p.spatial.rig.hosts,ports.map(i=>i>count-4?1:0))
   assert.deepEqual(p.spatial.rig.localPorts,ports.map(i=>i>count-4?i-(count-4):i))
  }
  if(dev==='huawei15b'){
   assert.equal(p.meter,'Huawei DTSU666-H')
   assert.equal(c.batteryLimitW,7000)
   assert.equal(v.cap,13.8)
   assert.equal(v.chargeLimit,7000)
   assert.equal(v.dischargeLimit,7000)
  }
 }
})

test('a rebalanced HIT installation uses its final string survey once, not the original cuts and every purchased length',()=>{
 const g=install({dev:'hit10b',surface:{count:6,width:12,depth:8},ports:Array(6).fill(3),loc:2,
  orders:[['panel-joly'],['panel-joly-8']]})
 assert.ok(restoreRetrofit(g))
 const p=reopen(fromGame(g,config(g),catalog))
 const last=g.retrofit.history.at(-1),dc=p.spatial.wires.filter(w=>w.kind==='dc')
 assert.equal(p.panels.length,15)
 assert.equal(dc.length,15)
 assert.equal(dc.filter(w=>w.toPanel!=null).length,13)
 assert.equal(p.strings,2)
 assert.equal(p.voltage,38*15/2)
 near(p.metres*2,last.finalCuts[0]+last.finalCuts[1])
 assert.equal(p.spent,(g.receipt.start-retrofitBudget(g))/100)
 const run=compare(p,catalog).runs[0]
 assert.equal(run.field.length,15)
 assert.equal(run.rig.cap,10)
 near(residual(run.year),0)
})

test('garden, roof and fence retain their own pitch, position, power and DC losses across commissioning and reload',()=>{
 const fixture={dev:'solix',surface:{count:2,width:8,depth:4,street:false}}
 const old=install({...fixture,orders:[]}),before=fromGame(old,config(old),catalog)
 const g=read(install({...fixture,orders:[['panel-joly',null,'pitch'],['panel-flex',null,'fence']]}))
 assert.ok(restoreRetrofit(g))
 const c=config(g),p=fromGame(g,c,catalog),q=reopen(p)
 assert.deepEqual(q,p)
 assert.deepEqual(q.spatial.panels.slice(0,2),before.spatial.panels)
 assert.deepEqual(q.spatial.wires.slice(0,2),before.spatial.wires.slice(0,2))
 assert.equal(q.spatial.fences.length,2)
 assert.equal(q.spent,(g.receipt.start-retrofitBudget(g))/100)
 const geometry=[['garden',20,500],['garden',20,500],['pitch',31,500],['fence',90,250]]
 for(const field of [c.panels,q.panels,q.spatial.panels]){
  assert.deepEqual(field.map(v=>[v.site??q.site,v.tilt??q.tilt,v.wp]),geometry)
 }
 assert.deepEqual(spatialPlan(q),q.spatial)
 const changed=projectFor(q,{study:{tilt:35}})
 assert.deepEqual(spatialPlan(changed).panels.slice(2),q.spatial.panels.slice(2))
 assert.deepEqual(energyPanels(changed).map(v=>v.tilt??changed.tilt),[35,35,31,90])
 const runs=surveyedRuns(q.spatial,4)
 const html=conditions({p:q})
 assert.match(html,/M3 · Steildach · 31,0°/)
 assert.match(html,/M4 · Gartenzaun · 90,0°/)
 assert.match(html,/Mittlere Länge je Strang/)
 assert.equal(q.strings,4)
 near(q.metres*4,runs.reduce((n,r)=>n+r.metres,0))
 for(const [i,o] of g.retrofit.history.entries())near(o.slots[0].metres,Math.ceil(runs[i+2].metres*1000)/1000)
 const day=generate(q).series[164],t=144
 near(day.wire[t],runs.reduce((sum,r,i)=>sum+(day.byPanel[i][t]/q.voltage)**2*r.metres*.002*3.39,0))
 g.operation.minute=720
 const live=liveMeter(c,g.operation).read().sample
 // Measure the individual panels in place. Removing all other modules
 // would also remove their real shadows across the installation.
 const single=c.panels.map((v,i)=>({...c,tilt:geometry[i][1],panels:[{...v,tilt:undefined}],
  occludingPanels:c.panels.filter((_,k)=>k!==i).map(a=>({...a,tilt:a.tilt??c.tilt}))}))
 const {month,date,minute}=g.operation
 for(const [i,s] of single.entries())near(live.panels[i],dayModel(s,month,date).at(minute).panels[0])
 near(simulate({...c,watts:100000}).year.pv,single.reduce((s,v)=>s+simulate(v).year.pv,0))
})
