import test from 'node:test'
import assert from 'node:assert/strict'
import {setHouse} from '../src/house-types.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {device,devicesFor,defaultPlan,config,supports,mod} from '../src/rules.js'
import {quote,pay,deviceCents,restoreOffer} from '../src/purchase.js'
import {meterFor,meterOptions} from '../src/smart-meter.js'
import {stringMap,stringRows} from '../src/wiring.js'
import {validStrings} from '../src/retrofit-panel.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {resolveRig} from '../src/lab-efficiency.js'
import {compare} from '../src/lab-energy.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {studio} from '../src/studio.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}

const ratings=[[5,9000,5500],[6,11000,6600],[8,14600,8800],[10,18000,11000],[12,22000,12000]]
const suffixes=['','b','b2','b3']
const model=(kw,n)=>'huawei'+kw+'map0'+suffixes[n]
function project(count,model='joly'){
 const p=setHouse({...defaultPlan('pitch'),flow:1,count,model},'family')
 fitQuantity(p)
 ensure(p)
 return p
}
const paths=n=>({complete:true,dc:Array(n).fill(3),net:1})
const reload=v=>JSON.parse(JSON.stringify(v))

test('MAP0 choices start at 12 panels and respect PV power across real module ratings',()=>{
 for(const panel of ['ulica','aiko','joly'])for(let n=11;n<=40;n++){
  const p=project(n,panel),wp=n*mod(panel).wp
  const available=devicesFor(p).filter(d=>d.map0)
  const expected=ratings.filter(([,pv])=>n>=12&&wp<=pv)
  assert.equal(available.length,expected.length*4,panel+' × '+n)
  assert.equal(new Set(available.map(d=>d.id)).size,available.length)
  const preferred=expected.find(([kw])=>wp<=kw*1500)??expected.at(-1)
  if(expected.length)assert.equal(available[0].ac,preferred[0]*1000)
  for(const [kw,pv] of ratings)for(const [i] of suffixes.entries()){
   const d=device(model(kw,i)),ok=n>=12&&wp<=pv
   assert.equal(supports(p,d),ok)
   if(!ok)assert.equal(quote(p,d.id,paths(n)),null)
  }
 }
 const mixed=project(19)
 mixed.layout.slice(0,10).forEach(a=>a.model='ulica')
 assert.ok(supports(mixed,device('huawei5map0b3')))
 mixed.layout[0].model='joly'
 assert.ok(!supports(mixed,device('huawei5map0b3')))
})

test('Recommended 500 W sizing opens first and all compatible storage variants stay selectable',()=>{
 const ui=studio({H:s=>s,badge:s=>s,B:(id,t)=>'<button data-do="'+id+'">'+t+'</button>'})
 for(const [count,kw] of [[12,5],[15,5],[18,6],[24,8],[30,10],[36,12],[40,12]]){
  const plan=project(count),html=ui.devices({plan})
  const first=html.match(/<details class="map0" open>(.*?)<\/details>/g)
  assert.equal(first?.length,1)
  assert.ok(first[0].includes('SUN2000-'+kw+'K-MAP0'))
  for(const d of devicesFor(plan).filter(d=>d.map0))assert.ok(html.includes('data-do="dev:'+d.id+'"'))
  for(const text of ['6,9 kWh','13,8 kWh','20,7 kWh','Ohne Speicher'])assert.ok(first[0].includes(text))
  assert.ok(html.includes('dev:huawei15b'))
 }
})

test('Each of the twenty MAP0 setups preserves two physical inputs, exact SKUs, a single meter and its Lab variants',()=>{
 for(const [kw,pv,discharge] of ratings)for(const [n] of suffixes.entries()){
  const id=model(kw,n),d=device(id),count=Math.min(40,Math.floor(pv/500))
  const plan=project(count),inv=catalog.inverters.find(x=>x.id==='sun'+kw+'map0')
  const bat=catalog.batteries.find(x=>x.id==='luna'+(7*n)+'s1')
  const kwh=[0,6.9,13.8,20.7][n]
  assert.deepEqual([d.ac,d.pvWatts,d.ports,d.mppt,d.phaseCount,d.s1Modules,d.kwh],[1000*kw,pv,2,2,3,n,kwh])
  const cables=stringMap(count,id).map(s=>s+1)
  assert.ok(validStrings(cables,id))
  assert.ok(!validStrings(cables.map(s=>s===1?1:3),id))
  assert.deepEqual(stringRows(plan,id).map(s=>s.size),[Math.ceil(count/2),Math.floor(count/2)])
  plan.meterId=meterOptions(id)[n]
  const offer=quote(plan,id,paths(count))
  assert.ok(offer,id)
  assert.equal(offer.cuts.length,2)
  assert.equal(offer.cuts.reduce((a,b)=>a+b),count*3)
  const tech=offer.items.filter(item=>item.group===2)
  assert.deepEqual(tech.filter(x=>x.meter).map(x=>x.label),[meterFor(id,plan.meterId)])
  assert.deepEqual(tech.filter(x=>!x.meter).map(x=>[x.sku,x.qty]),[inv,bat].filter(Boolean).map(x=>[x.sku,1]))
  const cents=(inv.price+(bat?.price??0))*100
  assert.equal(deviceCents(id),cents)
  assert.equal(tech.reduce((a,x)=>a+x.cents,0),cents)
  offer.checked=true
  const g={dev:id,plan,offer,planning:true,phase:'order',built:plan.layout,cables,loc:2,ac:true,checked:true}
  g.receipt=pay(g)
  assert.deepEqual(g.receipt,offer)
  const saved=reload(g)
  restoreOffer(saved)
  assert.deepEqual(saved.receipt,offer)
  const c=config(saved)
  assert.deepEqual([c.series,c.watts,c.kwh],[2,d.ac,kwh])
  assert.ok(Math.abs((1-c.physics.otherLoss/100)-.95*inv.euroEfficiency/100)<1e-10)
  if(n)assert.deepEqual([c.dcInputW,c.dcChargeW,c.batteryLimitW],[pv,3500*n,Math.min(discharge,3500*n)])
  const p=fromGame(saved,c,catalog)
  const bridge=normalize({...p,origin:'UE5',rigs:undefined},catalog)
  assert.deepEqual(bridge.rigs,p.rigs)
  assert.deepEqual([p.dev,p.strings,p.rigs[0].inv,p.rigs[0].bat],[id,2,inv.id,bat?.id??''])
  assert.deepEqual(normalize(reload(p),catalog).rigs,p.rigs)
  assert.deepEqual(new Set(p.rigs.map(r=>r.bat)),new Set(['','luna7s1','luna14s1','luna21s1']))
  for(const r of p.rigs){
   const q=resolveRig(p,r,catalog)
   assert.deepEqual(q.errors,[],id)
   assert.equal(q.ac,d.ac)
   assert.equal(q.cap,catalog.batteries.find(b=>b.id===r.bat)?.usable??0)
   assert.ok(!q.notices.some(s=>s.includes('Rechenvergleich')||s.includes('Herstellerfreigabe separat')))
   if(r.bat){
    assert.equal(q.chargeLimit,q.b.dcCharge)
    assert.equal(q.dischargeLimit,Math.min(d.ac,q.b.dcDischarge))
    const changed=resolveRig(p,{...r,capacity:22},catalog)
    assert.ok(changed.notices.some(s=>s.includes('Herstellerfreigabe separat')))
   }
  }
 }
})

test('Annual comparison balances all MAP0 and S1 combinations imported from the game',()=>{
 for(const [kw] of ratings){
  const count=3*kw,plan=project(count),dev=model(kw,2)
  const g={dev,plan,built:plan.layout,cables:stringMap(count,dev).map(s=>s+1),loc:2,ac:true,checked:true}
  const p=fromGame(g,config(g),catalog)
  const {runs}=compare(p,catalog)
  assert.equal(runs.length,4)
  for(const run of runs){
   assert.ok(!run.error,run.error)
   assert.equal(run.days.length,365)
   assert.ok(run.high<1e-7)
   assert.ok(run.year.solar>0)
   assert.equal(run.year.out>0,!!run.rig.cap)
  }
 }
})

test('A commissioned MAP0 plant and its live Lab copy yield the same generation, battery and bill',()=>{
 for(const [kw] of ratings)for(const n of [0,1,2,3]){
  const count=3*kw,plan=project(count),dev=model(kw,n)
  const g={dev,plan,built:plan.layout,cables:stringMap(count,dev).map(s=>s+1),loc:2,ac:true,checked:true}
  const c=config(g)
  g.operation={...newOperation(c,'civil'),autoEvents:false}
  const live=createLiveCompare(fromGame(g,c,catalog),catalog,g)
  live.jump(1)
  liveMeter(c,g.operation).advance(1440)
  const lane=live.lanes[0],s=g.operation
  for(const [actual,expected] of [[lane.kWh,s.ac],[lane.stored,s.stored],[lane.frame.bill,s.grid*plan.rate]]){
   assert.ok(Math.abs(actual-expected)<1e-7,dev+' '+actual+' ≠ '+expected)
  }
 }
})
