import test from 'node:test'
import assert from 'node:assert/strict'
import {config,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {dayModel,simulate,batteryEfficiency} from '../src/energy.js'
import {GAME_PV_FACTOR} from '../src/yield-factor.js'
import {newOperation,liveMeter,minuteBalance} from '../src/operation.js'
import {comparisonEconomics,operationEconomics,investmentCents} from '../src/economics.js'
import {retrofitOptions,previewRetrofit} from '../src/retrofit.js'
import catalog from '../src/lab-home-catalog.js'

const near=(x,y,tol=1e-8)=>assert.ok(Number.isFinite(x)&&Math.abs(x-y)<tol,x+' ≠ '+y)
function house(dev='solix',count=4){
 const plan={...defaultPlan('garden'),count,width:9,depth:6,rate:.38,demand:2400,budget:50000}
 ensure(plan)
 const g={plan,dev,phase:'operation',ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:plan.layout.map((x,i)=>i+1)}
 g.operation={...newOperation(config(g)),weather:'clear',autoEvents:false}
 return g
}
function purchased(){
 const g=house()
 const offer=quote(g.plan,g.dev,{complete:true,net:6,dc:[3,3,3,3]})
 offer.checked=true
 g.receipt=pay({...g,phase:'order',planning:true,offer})
 assert.ok(g.receipt)
 return g
}
function conserved(s){
 near(s.ac+s.initialStored,s.used+s.feed+s.stored+s.loss)
 near(s.load,s.used+s.grid+s.shortfall)
 near(s.loss,s.charged*(1-batteryEfficiency)+s.discharged*(1/batteryEfficiency-1))
}
test('DC routing follows the commissioned heads. Extra batteries are not extra converters',()=>{
 for(const [id,key] of [['solix','sb3pro'],['solix4','sb4pro'],['zen','sf800pro2'],['eco','streamultra'],['eco5','stream5000'],['hiX','hb4020x']]){
  const c=config(house(id)),entry=catalog.batteries.find(b=>b.id===key)
  assert.equal(c.dcInputW,entry.pvMax)
  assert.equal(c.dcChargeW,entry.dcCharge||entry.nominal*500)
 }
 for(const id of ['hiAC','hms','hms4','hmsduo','hmsmix','huawei15','hit10'])assert.equal(config(house(id)).dcInputW,undefined)
 for(const [id,key] of [['hit10b','hit10lg3s'],['hit20b','hit20lg3s'],['huawei15b','sun15mb0']]){
  const c=config(house(id))
  assert.equal(c.dcInputW,catalog.inverters.find(b=>b.id===key).pvMax)
  assert.equal(c.dcChargeW,c.batteryLimitW||c.kwh*500)
 }
 const g=purchased()
 g.retrofitCart={id:'parallel-solix4',extraPack:'bp5000',extraPacks:5}
 const joined=previewRetrofit(g,retrofitOptions(g).find(q=>q.id==='parallel-solix4'))
 const c=config(joined)
 assert.deepEqual([c.dcInputW,c.dcChargeW,c.watts],[8600,4312,800])
 near(c.kwh,2.688+6*5.024)
})

test('Captured DC before the AC ceiling has one yield factor, preserves the original AC curve and respects the PV ceiling',()=>{
 const c={...config(house()),weather:'clear'}
 const day=dayModel(c),noStorage=dayModel({...c,dcInputW:0}),limited=dayModel({...c,dcInputW:900})
 const x=day.at(780)
 assert.ok(x.dcSurplus>100)
 near(x.ac,800*GAME_PV_FACTOR)
 near(x.ac+x.dcSurplus,x.panels.reduce((s,n)=>s+n,0))
 near(limited.at(780).dcSurplus,100*GAME_PV_FACTOR)
 near(limited.minuteSurplus(780),100*GAME_PV_FACTOR)
 near(noStorage.minuteSurplus(780),0)
 assert.deepEqual(day.energy(0,1440),noStorage.energy(0,1440))
 for(let i=0;i<1440;i++)near(day.minutePower(i),noStorage.minutePower(i))
 const available=Array.from({length:1440},(_,i)=>day.minutePower(i)+day.minuteSurplus(i))
 near(available.reduce((s,n)=>s+n,0)/60000,day.energy(0,1440).panels.reduce((s,n)=>s+n,0))
})

test('AC, full, paused and outage flows admit only actual energy and never exceed the house AC limit',()=>{
 const c=config(house()),ac=config(house('hiAC')),pv=config(house('hms4'))
 const model=minuteBalance(c)
 const noon=model(756,1500,300,1)
 assert.equal(noon.charge,1800)
 assert.equal(noon.pv,2256)
 assert.equal(noon.feed,156)
 const full=model(756,1500,300,c.kwh)
 assert.equal(full.pv,756)
 assert.equal(full.charge,0)
 const last=model(756,1500,300,c.kwh-.001)
 near(last.charge,.001*60000/batteryEfficiency)
 near(last.pv,756+last.charge)
 near(last.feed,456)
 for(const v of [ac,pv,{...c,mode:'direct'}]){
  const run=minuteBalance(v)
  assert.deepEqual(run(756,1500,300,0),run(756,0,300,0))
 }
 for(const down of [true,false])for(const w of [0,300,756,1100]){
  for(const stored of [0,.5,c.kwh-.001,c.kwh]){
   const net=model(756,1100,w,stored,down)
   assert.ok(net.used+net.feed<=800+1e-8)
   near(net.pv+net.discharge,net.used+net.feed+net.charge)
   near(w,net.grid+net.used+net.shortfall)
   assert.equal(net.charge*net.discharge,0)
   if(down)assert.equal(net.feed+net.grid,0)
  }
 }
})

test('A commissioned DC upgrade matches the minute meter, cash ledger and payback through a saved midyear restart',()=>{
 const g=purchased()
 g.operation.stored=g.operation.initialStored=1.27
 const q=retrofitOptions(g).find(x=>x.id==='pack-bp2700')
 const proposal=comparisonEconomics(g,q),after=previewRetrofit(g,q)
 const measured=[g,after].map((t,index)=>{
  const e=operationEconomics(t),c=config(t),cost=investmentCents(t)
  assert.equal(c.dcChargeW,1800)
  const s=structuredClone(t.operation)
  const half=151*1440+755
  liveMeter(c,s,cost).advance(half)
  const restored=JSON.parse(JSON.stringify(s))
  liveMeter(c,restored,cost).advance(365*1440-half)
  conserved(restored)
  near(e.projection.ac,restored.ac)
  near(e.projection.feed,restored.feed)
  near(e.projection.grid,restored.grid)
  near(e.annual,restored.used*c.rate)
  near(e.annual,index?proposal.after:proposal.before)
  near(e.payback,cost/100/e.annual)
  return restored.used*c.rate
 })
 near(measured[1]-measured[0],proposal.annual)
 near(proposal.payback,q.cents/100/proposal.annual)
 assert.ok(proposal.annual>90&&proposal.annual<94)
})

test('Old AC history is never re-priced. DC, AC and PV-only ledgers close across weather and outages',()=>{
 for(const id of ['hiAC','hms4','eco','solix','solix4','hiX','zen','eco5']){
  const c=config(house(id)),s=newOperation(c)
  s.autoEvents=false
  const old={...c}
  delete old.dcInputW
  delete old.dcChargeW
  liveMeter(old,s).advance(1440)
  const before=structuredClone(s)
  const meter=liveMeter(c,s)
  for(const name of ['ac','charged','used','feed','stored','loss'])near(s[name],before[name])
  s.weather='clear'
  meter.advance(780)
  s.fault='outage'
  const feed=s.feed,grid=s.grid
  meter.advance(73)
  near(s.feed,feed)
  near(s.grid,grid)
  s.fault=null;s.weather='cloudy'
  meter.advance(1551)
  conserved(s)
  assert.ok(s.stored>=0&&s.stored<=c.kwh)
 }
})

test('Phone and solar-day ledgers split real DC charging from AC output without reusing the inverter cap',()=>{
 const c={...config(house()),weather:'clear',demand:5200}
 const comparison={...c,dcInputW:0,dcChargeW:0}
 const base=simulate(comparison),full=simulate(c)
 assert.ok(full.year.pv>base.year.pv)
 near(full.year.pv+full.year.clipped,base.year.pv+base.year.clipped)
 for(const m of full.months)for(const h of m.hours){
  near(h.pv+h.battery+h.grid,h.load+h.feed)
  assert.ok(h.pv+h.battery<=c.watts+1e-8 && h.clipped>=0)
  near(h.battery,h.discharge-h.charge)
  assert.ok(h.captured>=0&&h.captured<=h.charge+1e-8&&h.captured<=h.dcSurplus+1e-8)
  assert.ok(h.pv-h.captured+h.discharge<=c.watts+1e-8)
 }
 const day=dayModel(c),end=day.today(1440)
 near(end.ac,dayModel(comparison).today(1440).ac)
 assert.ok(end.captured>0)
 near(end.ac+end.captured,end.used+end.feed+end.loss)
 let captured=0
 for(let i=0;i<1440;i++){
  const row=day.today(i)
  assert.ok(row.captureW>=0&&row.captureW<=day.minuteSurplus(i)+1e-8)
  near(row.captured,captured)
  captured+=row.captureW/60000
 }
 near(captured,end.captured)
 for(const alt of [comparison,{...c,mode:'direct'},{...c,kwh:0},{...c,fault:'trip'}]){
  near(dayModel(alt).today(1440).captured,0)
  if(alt.mode==='direct')near(simulate(alt).year.pv,base.year.pv)
 }
})
