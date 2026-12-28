import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {defaultPlan,config,device,devicesFor,supports,seriesCount,groupedPV,mod} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {setHouse} from '../src/house-types.js'
import {operationReport} from '../src/operation-report.js'
import {materialList} from '../src/material-list.js'
import {quote,pay,deviceCents,restoreOffer,chooseMeter,partsList} from '../src/purchase.js'
import {meterOptions,installedMeter} from '../src/smart-meter.js'
import {stringMap,stringRows,wiring} from '../src/wiring.js'
import {shellMetrics,surfaces} from '../src/surfaces.js'
import {outletWorld} from '../src/ac-outlet.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit} from '../src/retrofit.js'
import {maxCase,maxTerminals} from '../src/solarbank-max.js'
import {installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {validStrings} from '../src/retrofit-panel.js'
import {leadRows,nextLead,routeLead,seatLead} from '../src/lead-installation.js'
import {specialist,wiredForAC} from '../src/ac-connection.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {makeLabHardware} from '../src/lab-hardware.js'
import {compare} from '../src/lab-energy.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {laboratoryIrradiation} from '../src/energy.js'
import {saveFile,readSaveFile} from '../src/game-transfer.js'
import {playable} from '../src/game-saves.js'
import {studio} from '../src/studio.js'
import {maxPorts,maxWarning} from '../src/solarbank-max-spec.js'

const dev='sbmax',d=device(dev),entry=catalog.batteries.find(b=>b.id===dev)
const copy=value=>JSON.parse(JSON.stringify(value))
const paths=n=>({complete:true,dc:Array(n).fill(3),net:5})
const project=(count,model='joly')=>{
 const p=setHouse({...defaultPlan('pitch'),flow:1,count,model},'family')
 fitQuantity(p)
 ensure(p)
 return p
}
function ordering(n){
 const plan=project(n)
 const cables=stringMap(n,dev).map(i=>[3,1,2][i])
 plan.design={dev,loc:0,cables}
 const offer=quote(plan,dev,paths(n))
 return {dev,plan,offer,cables,planning:true,phase:'order',assemblyVersion:3,loc:0,
  built:plan.layout.map(({model})=>({model,shade:0}))}
}
function installed(n){
 const g=ordering(n)
 g.offer.checked=true
 const receipt=pay(g)
 assert.ok(receipt)
 delete g.offer
 Object.assign(g,{planning:false,phase:'operation',ac:true,readyAC:true,checked:true,receipt,result:{ok:true,grades:[]}})
 g.operation={...newOperation(config(g),'civil'),autoEvents:false}
 return g
}
test('MAX purchase report identifies the separate simulated meter',()=>{
 const pdf=Buffer.from(operationReport(installed(8))).toString('latin1')
 assert.match(pdf,/Smart Meter Gen 2.{0,12}separat/)
 assert.match(pdf,/im Spiel/)
})
function compareFirstDay(g,c,p){
 const live=createLiveCompare(p,catalog,g)
 live.jump(1)
 const state=copy(g.operation)
 liveMeter(c,state).advance(1440)
 const lane=live.lanes[0]
 for(const [a,b] of [[lane.kWh,state.ac],[lane.stored,state.stored],[lane.frame.bill,state.grid*g.plan.rate]])
  assert.ok(Math.abs(a-b)<1e-7,a+' vs '+b)
}

test('AE111 is a single fixed-connection device for exactly 8–20 modules, never the AC-only retrofit',()=>{
 assert.deepEqual(d.size,maxCase.sbmax)
 assert.deepEqual([d.kwh,d.sku,d.euro,d.watts,d.pvWatts,d.ports,d.mppt,d.dcCharge,d.dcDischarge],
  [entry.nominal,entry.sku,entry.price,entry.acOut,entry.pvMax,3,entry.mppt,3500,3500])
 assert.equal(deviceCents(dev),191900)
 const ui=studio({H:s=>s,badge:s=>s,B:(id,t)=>'<button data-do="'+id+'">'+t+'</button>'})
 for(const model of ['ulica','aiko','joly'])for(let n=1;n<=40;n++){
  const plan=project(n,model),yes=n>=8&&n<=20,opts=devicesFor(plan)
  assert.equal(opts.filter(v=>v.id===dev).length,+yes,model+' × '+n)
  assert.equal(opts.some(v=>v.id==='sbmaxac'),false)
  assert.equal(supports(plan,d),yes)
  assert.equal(groupedPV(plan,dev),false)
  assert.equal(!!quote(plan,dev,paths(n)),yes)
  const html=ui.devices({plan})
  assert.equal((html.match(/data-do="dev:sbmax"/g)||[]).length,+yes)
  assert.equal(html.includes('Auf dem Boden oder auf einem geeigneten Sockel aufstellen'),yes)
  if(yes)assert.match(html,/7 kWh · 3 MPPT.*4,6 kW AC · Festanschluss durch Fachbetrieb/)
 }
 assert.equal(supports({...project(8),acStorage:'sbmaxac'},d),false)
})

test('A complete invoice has only the purchased head and one meter, cuts for each occupied string, and no Y connectors',()=>{
 assert.deepEqual(meterOptions(dev),['gen2','anker','pro','shelly'])
 for(let n=8;n<=20;n++){
  const g=ordering(n),k=n===8?2:3
  assert.equal(seriesCount(n,dev),k)
  assert.ok(validStrings(g.cables,dev))
  const sizes=stringRows(g.plan,dev).map(s=>s.size)
  assert.equal(sizes.length,k)
  assert.equal(Math.max(...sizes),Math.ceil(n/k))
  assert.equal(Math.min(...sizes),Math.floor(n/k))
  assert.deepEqual(g.offer.cuts,sizes.map(s=>s*3))
  assert.ok(g.offer.items.every(x=>!x.branch))
  assert.ok(chooseMeter(g,n%2?'pro':'gen2'))
  assert.equal(chooseMeter(g,'ir'),false)
  const items=g.offer.items.filter(x=>x.group===2)
  assert.deepEqual(items.filter(x=>!x.meter).map(x=>[x.sku,x.label,x.qty,x.cents]),[['10121',d.name,1,191900]])
  assert.equal(items.filter(x=>x.meter).length,1)
  assert.match(partsList(g.offer,2),/0 € im Spiel/)
  assert.match(Buffer.from(materialList(g)).toString('latin1'),/separat/)
  g.offer.checked=true
  const saved=copy(g)
  restoreOffer(saved)
  assert.deepEqual(pay(saved),g.offer)
  const bad={...g,cables:g.cables.map(()=>1)}
  assert.equal(pay(bad),false)
  assert.equal(quote(g.plan,dev,{...paths(n),mppt:bad.cables}),null)
  const reordered=g.cables.map(v=>v%3+1)
  const stale={...g,offer:{...g.offer,lengths:{...g.offer.lengths,mppt:reordered}}}
  assert.equal(pay(stale),false)
  assert.equal(restoreOffer(stale),'remeasure')
  assert.equal(stale.phase,'wire')
  assert.equal(maxPorts(g.cables.map(x=>x===3?4:x)),false)
  assert.equal(playable(bad,'free'),false)
 }
})

test('The 5 kW per-tracker cap applies after series mismatch without cutting a weaker third string',()=>{
 // Synthetic overproduction stress test outside the game catalogue.
 const panels=Array.from({length:20},(_,i)=>({wp:i<14?1500:450,shade:i===0?.12:0}))
 function peaks(inputLimitW){
  const sky=laboratoryIrradiation({weather:'clear',series:3,inputLimitW,panels})
  const highest=[0,0,0]
  for(const {byPanel} of sky.flat())for(let j=0;j<288;j++){
   const sums=[0,0,0]
   byPanel.forEach((v,i)=>sums[Math.floor(i*3/20)]+=v[j])
   sums.forEach((v,i)=>highest[i]=Math.max(v,highest[i]))
  }
  return highest
 }
 const [shaded,clear,small]=peaks(),limited=peaks(d.inputWatts)
 assert.ok(clear>shaded&&shaded>5000&&small<5000&&small>0)
 assert.ok(limited.slice(0,2).every(w=>Math.abs(w-5000)<1e-6))
 assert.equal(limited[2],small)
})

test('The automatic cable planner routes real module links, then each string is seated at its own physical socket',()=>{
 for(const n of [8,9,13,20]){
  const g=ordering(n),p=g.plan,k=seriesCount(n,dev)
  g.cables=Array(n).fill(null)
  const wx=shellMetrics(p),frames=surfaces(p,wx),{anchor,pose}=installedPose(g,frames,d)
  const points=p.layout.map(s=>panelTerminal(installedPanel(p,s,mod(s.model)),false,p.id))
  const loom=wiring(g,wx,points,outletWorld(p,wx).point,pose,anchor,d)
  const planned=loom.optimize()
  assert.ok(planned&&planned.after.complete)
  const cables=planned.plan.cables
  assert.ok(maxPorts(cables))
  p.design={...planned.plan,dev,loc:g.loc}
  const invoice=quote(p,dev,planned.after)
  assert.ok(invoice)
  assert.equal(invoice.cuts.length,k)
  assert.deepEqual(invoice.lengths.mppt,cables)
  assert.notEqual(invoice.lengths.mppt,planned.after.mppt)
  for(const [i,port] of cables.entries()){
   const run=loom.run(i,planned.plan)
   assert.ok(run.available&&run.meters>0)
   assert.ok(!run.branch&&!run.trunk)
   const end=loom.terminal(i)?pose.port(port-1):points[i+1]
   assert.ok(end.distanceTo(run.pts.at(-1))<.001)
   if(loom.terminal(i))assert.equal(run.mc4.pitch,.014)
  }
  Object.assign(g,{planning:false,phase:'wire',assemblyDevice:true,bench:{phase:6},receipt:invoice})
  assert.equal(leadRows(g).length,k)
  for(let i=0;i<k;i++){
   const lead=nextLead(g)
   assert.ok(lead&&!lead.branch)
   assert.ok(routeLead(g))
   assert.ok(seatLead(g,lead.port))
  }
  assert.deepEqual(g.cables,cables)
  assert.ok(specialist(g)&&wiredForAC(g))
  assert.ok(!wiredForAC({...g,cables:cables.map(()=>1)}))
 }
})

test('Saved games and imported lab comparisons preserve the paid DC strings, meter and one-converter limits',async()=>{
 for(const n of [8,9,20]){
  const g=installed(n),k=seriesCount(n,dev),c=config(g)
  assert.deepEqual([c.series,c.watts,c.kwh,c.inputLimitW,c.dcInputW,c.dcChargeW,c.batteryLimitW],[k,4600,7,5000,10000,3500,3500])
  assert.ok(c.panels.every(p=>!p.mppt&&!p.tigo))
  const file=saveFile('free',{game:g,saved:12345})
  const restored=await readSaveFile(file,'free')
  assert.deepEqual(restored.game,copy(g))
  const p=fromGame(restored.game,c,catalog)
  assert.deepEqual([p.dev,p.strings,p.meter],[dev,k,installedMeter(g)])
  assert.deepEqual(normalize(copy(p),catalog),p)
  assert.deepEqual(p.spatial.wires.filter(w=>w.kind==='dc'&&w.toPanel==null).map(w=>w.mppt),[3,1,2].slice(0,k))
  assert.equal(p.spatial.wires.filter(w=>w.toPanel!=null).length,n-k)
  const scenarios=p.rigs.map(r=>resolveScenario(p,r,catalog))
  assert.deepEqual(scenarios.map(v=>[v.cap,v.chargeLimit,v.dischargeLimit]),[[7,3500,3500],[14,7000,4600],[21,10000,4600]])
  for(const v of scenarios)assert.ok(v.integrated&&v.b.id===dev&&!v.errors.length&&v.notices.includes(maxWarning))
  if(n!==20)continue
  const {runs}=compare(p,catalog)
  for(const run of runs)assert.ok(!run.error&&run.days.length===365&&run.high<1e-7&&run.year.solar>0)
  compareFirstDay(g,c,p)
 }
})

test('A commissioned stack restores physical terminals and the correct BP7000 limits in both project formats',async()=>{
 for(const [n,packs] of [[8,1],[9,2],[13,3],[19,4],[20,5]]){
  const game=installed(n),original=copy(game.receipt),key='pack-bp7000'
  game.retrofitCart={id:key,quantity:packs}
  const choice=retrofitOptions(game).find(x=>x.id===key)
  assert.ok(choice?.ok,choice?.reason)
  assert.equal(choice.cents,packs*126634+choice.wiringCents)
  assert.equal(choice.wiringCents,choice.parts.filter(p=>p.lead).reduce((sum,p)=>sum+p.price,0))
  assert.ok(retrofitOrder(game,key,choice))
  const order=game.retrofit.order
  for(let i=0;game.retrofit.order;i++){
   assert.ok(i<20)
   assert.equal(config(game).kwh,7)
   assert.ok(retrofitStep(game,order.phase,order.connected))
  }
  const {game:g}=await readSaveFile(saveFile('free',{game,saved:12345}),'free')
  assert.ok(restoreRetrofit(g))
  assert.deepEqual(g.receipt,original)
  const c=config(g),capacity=7*(1+packs)
  assert.deepEqual([c.kwh,c.watts,c.dcChargeW,c.batteryLimitW],[capacity,4600,packs===1?7000:10000,4600])
  const wx=shellMetrics(g.plan),frames=surfaces(g.plan,wx),unit=installedDevice(g)
  const {anchor,pose}=installedPose(g,frames,unit)
  const points=g.plan.layout.map(s=>panelTerminal(installedPanel(g.plan,s,mod(s.model)),false,g.plan.id))
  const loom=wiring(g,wx,points,outletWorld(g.plan,wx).point,pose,anchor,unit)
  const {ac,pv}=maxTerminals(dev,packs)
  const terminal=([x,y,z])=>pose.local(pose.center.clone().set(x,y-pose.size.height*.5,z))
  for(let i=0;i<3;i++)assert.ok(pose.port(i).distanceTo(terminal(pv[i]))<1e-6)
  assert.ok(pose.ac.distanceTo(terminal(ac))<1e-6)
  for(const [i,port] of g.cables.entries()){
   const run=loom.run(i),end=loom.terminal(i)?terminal(pv[port-1]):points[i+1]
   assert.ok(run.available&&end.distanceTo(run.pts.at(-1))<.001)
  }
  assert.ok(terminal(ac).distanceTo(loom.run('ac').pts[0])<.001)
  const p=fromGame(g,c,catalog)
  if(packs===1||packs===5)compareFirstDay(g,c,p)
  const native=copy(p)
  delete native.rigs
  native.origin='UE5'
  native.spatial.rig={primary:dev,pack:'bp7000',count:packs}
  for(const file of [p,native]){
   const project=normalize(file,catalog)
   assert.deepEqual(normalize(copy(project),catalog),project)
   assert.deepEqual(project.spatial.device,project.spatial.battery)
   assert.ok(Math.abs(project.spatial.device.h-pose.size.height)<.001)
   const scenario=resolveScenario(project,project.rigs[0],catalog)
   assert.deepEqual(scenario.errors,[])
   assert.deepEqual(scenario.units,{sbmax:1,bp7000:packs})
   assert.deepEqual([scenario.cap,scenario.ac,scenario.chargeLimit,scenario.dischargeLimit],
    [capacity,c.watts,c.dcChargeW,c.batteryLimitW])
   if(file===p){
    const hardware=makeLabHardware(scenario),{ports}=hardware.battery.userData
    try{
     assert.ok(!hardware.inverter&&!ports.pv3)
     for(let i=0;i<3;i++)assert.ok(terminal(ports['pv'+i]).distanceTo(pose.port(i))<.001)
     assert.ok(terminal(ports.ac).distanceTo(pose.ac)<.001)
    }finally{hardware.dispose()}
   }
  }
 }
})
