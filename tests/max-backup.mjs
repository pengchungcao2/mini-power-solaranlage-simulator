import test from 'node:test'
import assert from 'node:assert/strict'
import {config,defaultPlan} from '../src/rules.js'
import {setHouse} from '../src/house-types.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {storageEfficiency} from '../src/energy.js'
import {backupEstimate,liveMeter,minuteBalance,newOperation,nextStorage,storageLoss} from '../src/operation.js'
import {backupText,operationApp} from '../src/operation-app.js'
import {startEvent,reportIncident} from '../src/run-events.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' ≠ '+y)
function installed(dev,packs){
 const ac=dev!=='sbmax',nep=dev==='bdm600x'
 const plan=setHouse({...defaultPlan(nep?'balcony':'pitch'),count:ac?2:8,model:nep?'flex':'joly'},'family')
 fitQuantity(plan)
 const built=ensure(plan).map(({model})=>({model,shade:0}))
 if(ac)Object.assign(plan,{acStorage:'sbmaxac',acPacks:packs})
 const wh=7000*(packs+1)
 const history=ac?[{kind:'ac',acStorage:'sbmaxac',wh}]:packs?[{kind:'pack',pack:'bp7000',quantity:packs,wh}]:[]
 return {phase:'operation',dev,plan,built,retrofit:{history}}
}

for(const dev of ['sbmax','hms','bdm600x'])test(dev+' grid limits and MAX socket rating are independent at every capacity',()=>{
 for(let n=0;n<=5;n++){
  const c=config(installed(dev,n)),flow=minuteBalance(c)
  const grid=dev==='sbmax'?(n?4600:3500):dev==='hms'?800:600
  assert.equal(c.kwh,(1+n)*7)
  assert.equal(c.backupLimitW,3500)
  assert.equal(flow(0,0,5000,c.kwh).discharge,grid)
  if(dev!=='sbmax')assert.equal(c.batteryChargeLimitW,3000)
  const plain=minuteBalance({...c,backupLimitW:undefined})
  for(const sample of [[0,0,4000,c.kwh],[c.watts,2700,150,c.kwh*.5],[600,0,2300,c.kwh*.1]])
   assert.deepEqual(flow(...sample),plain(...sample))
  for(const watts of [1500,3500,3500.01,4000]){
   const est=backupEstimate(c,c.kwh,watts),trip=watts>3500
   assert.equal(est.overload,trip)
   assert.equal(est.backupReason,trip?'overload':null)
   near(est.runtime,trip?0:c.kwh*.9*storageEfficiency(c)*1000/watts)
   for(const [ac,extra] of [[0,0],[c.watts,2500]]){
    const net=flow(ac,extra,watts,c.kwh,true)
    assert.equal(net.grid+net.feed+net.pv+net.charge,0)
    assert.equal(net.discharge,trip?0:watts)
    assert.equal(net.used,net.discharge)
    assert.equal(net.shortfall,trip?watts:0)
    near(nextStorage(c.kwh,c.kwh,net)+storageLoss(net)+net.used/60000,c.kwh)
   }
  }
  const paused={...c,mode:'direct'}
  assert.equal(backupEstimate(paused,c.kwh,1500).backupReason,'paused')
  assert.equal(minuteBalance(paused)(c.watts,2500,1500,c.kwh,true).shortfall,1500)
 }
})

for(const dev of ['sbmax','hms'])test(dev+' 14 kWh household trips at 4 kW, resumes at 1.5 kW and preserves the outage ledger',()=>{
 // Remove the statistical base load so the active appliance is the exact
 // socket demand. Reserve mode protects 90% only while the grid is up.
 const g=installed(dev,1),c={...config(g),demand:0,mode:'backup',backupReserve:.9}
 const s=g.operation=newOperation(c,'civil'),eta=storageEfficiency(c)
 s.initialStored=s.stored=14
 s.home=[{id:'kettle',type:'kettle',watts:4000,energy:0}]
 s.active=['kettle']
 const meter=liveMeter(c,s),app=operationApp(()=>'')
 app.action('app',g,c,meter)
 app.action('device',g,c,meter)
 assert.match(app.card(g,c),/Nur Geräte am Notstromanschluss · 3\.500 W im Spiel/)
 assert.equal(meter.read().net.discharge,dev==='sbmax'?4000:800)
 assert.equal(backupText(meter.read()),'0 min · Last zu hoch')
 assert.ok(startEvent(s,'outage'))
 meter.advance(30)
 assert.equal(meter.read().net.discharge,0)
 near(s.shortfall,2)
 near(s.stored,14)
 near(s.home[0].energy+s.used+s.grid+s.feed+s.loss,0)
 const restored=JSON.parse(JSON.stringify(s)),resumed=liveMeter(c,restored)
 restored.home[0].watts=1500
 const read=resumed.read()
 near(read.runtime,12.6*eta/1.5)
 assert.equal(read.net.discharge,1500)
 resumed.advance(60)
 near(restored.used,1.5)
 near(restored.home[0].energy,1.5)
 near(restored.stored,14-1.5/eta)
 near(restored.used+restored.shortfall,restored.load)
 near(restored.stored+restored.used+restored.loss,14)
 assert.ok(reportIncident(restored,'outage'))
 near(resumed.read().runtime,(restored.stored-1.4)*eta/1.5)
 assert.equal(resumed.read().net.discharge,0)
})

test('Final backup minute supplies only the energy remaining above the discharge floor',()=>{
 const c=config(installed('hms',1)),flow=minuteBalance(c),eta=storageEfficiency(c)
 const floor=c.kwh*c.reserve,stored=floor+750/60000/eta
 const net=flow(800,0,1500,stored,true)
 near(net.discharge,750)
 near(net.shortfall,750)
 near(nextStorage(c.kwh,stored,net),floor)
 assert.equal(backupEstimate(c,floor,1500).backupReason,'reserve')
 assert.equal(flow(800,0,1500,floor,true).used,0)
})

test('A daytime outage isolates the MAX socket from PV, clipped surplus and the grid',()=>{
 for(const dev of ['sbmax','hms']){
  const c={...config(installed(dev,1)),weather:'clear',demand:0}
  const s=newOperation(c),meter=liveMeter(c,s)
  s.minute=780
  s.initialStored=s.stored=7
  s.home=[{id:'kettle',type:'kettle',watts:4000,energy:0}]
  s.active=['kettle']
  assert.ok(meter.read().net.pv>0&&startEvent(s,'outage'))
  meter.advance(15)
  near(s.stored,7)
  near(s.shortfall,1)
  assert.equal(s.ac+s.charged+s.feed+s.grid+s.used+s.discharged,0)
  s.home[0].watts=3500
  assert.equal(meter.read().net.discharge,3500)
  meter.advance(15)
  near(s.used,.875)
  near(s.shortfall,1)
  near(s.stored+s.loss+s.used,7)
  assert.equal(s.ac+s.charged+s.feed+s.grid,0)
 }
})
