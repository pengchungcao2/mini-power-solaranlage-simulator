import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation} from '../src/operation.js'
import {retrofitOptions,previewRetrofit,swapQuote,tigoQuote,startPanelPlan,panelQuote} from '../src/retrofit.js'


function project(dev='hms',count=2,budget=50000){
 const plan={...defaultPlan(count>2?'pitch':'garden'),count,budget}
 ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 assert.ok(receipt)
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:plan.layout.map((_,i)=>count-i)}
 g.operation=newOperation({...config(g),weather:'clear'})
 return g
}

const option=(g,id)=>retrofitOptions(g).find(q=>q.id===id)
import catalog from '../src/lab-home-catalog.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {fromGame} from '../src/lab-project.js'
import {upgradeReturn} from '../src/lab-upgrade.js'
import {quoteTest} from '../src/lab-upgrade-quote.js'
import {investmentCents} from '../src/economics.js'
function compare(g,q){
 assert.ok(q?.ok,q?.reason)
 const before=structuredClone(g)
 const next=previewRetrofit(g,q)
 assert.ok(next)
 const initial=investmentCents(g)
 assert.equal(investmentCents(next),initial+q.cents)
 const baseline=fromGame(g,config(g),catalog),proposed=fromGame(next,config(next),catalog)
 const l=createLiveCompare(baseline,catalog,g,false,{kind:q.kind,cents:q.cents,initial,proposed})
 assert.deepEqual(l.lanes.map(x=>x.error),['',''])
 assert.equal(l.ended,true)
 assert.equal(l.change(0,'bat',''),false)
 assert.equal(l.returnYear.cost,q.cents/100)
 const check=()=>{
  const [a,b]=l.lanes.map(x=>Math.round(x.euros*100))
  assert.deepEqual(l.returnYear.savings,[a/100,b/100])
  assert.equal(l.returnYear.delta,(b-a)/100)
  assert.equal(l.returnYear.rate,(b-a)*100/q.cents)
  assert.equal(l.returnYear.payback,b>a?q.cents/(b-a):null)
 }
 check()
 const shown=quoteTest(g,q)
 assert.deepEqual(shown,l.returnYear)
 const review=quoteTest(g,q,true)
 assert.equal(shown,review.live.returnYear)
 console.log(q.kind,'cost / annual delta',q.cents/100,shown.delta)
 for(const [i,p] of [baseline,proposed].entries()){
  const normal=createLiveCompare(p,catalog,g)
  normal.jump('year')
  const a=normal.lanes[0],b=l.lanes[i]
  for(const key of ['euros','kWh','stored','watts','capacity'])assert.equal(a[key],b[key],key)
 }
 assert.deepEqual(g,before)
 return {l,check}
}
test('swap and two batteries match standard test and preserve home and credit across date and weather changes',()=>{
 const g=project('hms4',4)
 g.loc=2
 g.retrofitCart={id:'swap-solix',extraPack:'bp2700',extraPacks:2}
 const {l,check}=compare(g,swapQuote(g,'solix'))
 assert.deepEqual(l.lanes.map(x=>x.capacity),[0,8.064])
 const original=l.returnYear
 assert.ok(l.setWeather('snow'))
 l.finish()
 check()
 assert.notDeepEqual(l.returnYear.savings,original.savings)
 assert.ok(l.setStart(2027,12,31,1437))
 assert.equal(l.days,366)
 l.finish()
 check()
 l.reset()
 assert.equal(l.elapsed,0)
 l.jump('month')
 assert.deepEqual([l.year,l.month,l.date,l.minute],[2028,1,31,1437])
})
test('pack only and additional tower plus packs use each physical configuration',()=>{
 const g=project('solix',4)
 g.operation.stored=1.27
 for(const [cart,kwh] of [[{id:'pack-bp2700',quantity:3},10.752],[{id:'parallel-solix4',extraPack:'bp5000',extraPacks:1},12.736]]){
  g.retrofitCart=cart
  const {l}=compare(g,option(g,cart.id))
  assert.deepEqual(l.lanes.map(x=>x.capacity),[2.688,kwh])
  l.reset()
  for(const a of l.lanes)assert.ok(Math.abs(a.stored-1.27)<1e-8)
 }
})
test('one optimizer on a supported string only changes the copy',()=>{
 const g=project('hit10',12)
 g.cables=Array.from({length:12},(_,i)=>i<6?1:2)
 const t=tigoQuote(g,[0])
 const {l}=compare(g,t)
 assert.deepEqual(l.lanes.map(x=>x.p.panels.filter(a=>a.tigo).length),[0,1])
})
test('extra module uses surveyed layout, not the old generation cache',()=>{
 const g=project('hms4',2)
 assert.ok(startPanelPlan(g,'garden',1))
 const {l}=compare(g,panelQuote(g))
 assert.deepEqual(l.lanes.map(x=>x.p.panels.length),[2,3])
 assert.ok(l.lanes[1].kWh>l.lanes[0].kWh)
})
test('return is calculated from displayed cents with no infinite payback',()=>{
 const a=upgradeReturn(5000,10000,[10.012,9.999])
 assert.equal(a.delta,-.01)
 assert.equal(a.rate,-.02)
 assert.equal(a.firstYear,-50.01)
 assert.equal(a.payback,null)
 assert.equal(upgradeReturn(0,null,[1,1]).change,null)
 assert.equal(upgradeReturn(0,null,[1,1]).rate,null)
 assert.equal(upgradeReturn(100,300,[3,NaN]),null)
})

test('purchase card identifies paused storage and the effective backup percentage',async()=>{
 const {upgradeFigures}=await import('../src/economics-ui.js')
 const g=project('solix',4)
 g.operation.stored=1.27
 const offer=option(g,'pack-bp2700')
 g.settings={mode:'direct',reserve:.1}
 const paused=upgradeFigures(g,offer)
 assert.match(paused,/Speicher pausiert/)
 assert.doesNotMatch(paused,/mittags Strom/)
 assert.equal(quoteTest(g,offer).delta,0)
 g.settings={mode:'backup',reserve:.1,backupReserve:.9}
 assert.match(upgradeFigures(g,offer),/Notstromreserve 90 %/)
 delete g.settings.backupReserve
 assert.match(upgradeFigures(g,offer),/Notstromreserve 80 %/)
 g.settings={mode:'auto',reserve:.1}
 assert.doesNotMatch(upgradeFigures(g,offer),/Notstromreserve|Speicher pausiert/)
})
