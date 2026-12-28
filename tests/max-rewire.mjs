import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config,mod} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {setHouse} from '../src/house-types.js'
import {surfaces,shellMetrics} from '../src/surfaces.js'
import {quote,pay,acOrderMetres} from '../src/purchase.js'
import {newOperation} from '../src/operation.js'
import {wiring} from '../src/wiring.js'
import {outletWorld} from '../src/ac-outlet.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,panelQuote,startPanelPlan,
 retrofitSpent,retrofitBudget} from '../src/retrofit.js'
import {retrofitAction,currentUpgradeQuote,retrofitView} from '../src/retrofit-ui.js'
import {materialList} from '../src/material-list.js'
import {operationReport} from '../src/operation-report.js'
import {fromGame} from '../src/lab-project.js'
import {panelTerminal,installedPanel,surveyedRuns} from '../src/lab-spatial.js'
import catalog from '../src/lab-home-catalog.js'
import {saveFile,readSaveFile} from '../src/game-transfer.js'

const id='pack-bp7000',unit=126634
function geometry(g){
 const plan=g.plan,wx=shellMetrics(plan),d=installedDevice(g),{pose,anchor}=installedPose(g,surfaces(plan),d)
 const points=plan.layout.map(s=>panelTerminal(installedPanel(plan,s,mod(s.model)),false,s.site??plan.id))
 return wiring(g,wx,points,outletWorld(plan,wx).point,pose,anchor,d)
}
function project(loc=3){
 const plan=setHouse({...defaultPlan('pitch'),count:8,model:'joly',flow:1},'family')
 fitQuantity(plan);ensure(plan)
 const dev='sbmax',custom=loc===3?{x:1.15,y:4,z:0,face:'wall',yaw:0}:undefined
 const g={phase:'order',planning:true,plan,dev,cables:Array(8).fill(null),loc,custom,
  built:plan.layout.map(x=>({model:x.model,shade:0})),assemblyVersion:3}
 const opt=geometry(g).optimize()
 Object.assign(g,opt.plan)
 plan.design={...opt.plan,dev,loc,custom}
 const offer=quote(plan,dev,opt.after)
 offer.checked=true
 g.receipt=pay({...g,offer})
 assert.ok(g.receipt)
 Object.assign(g,{phase:'operation',planning:false,ac:true,checked:true,readyAC:true,result:{ok:true,grades:[]}})
 g.operation=newOperation(config(g),'civil')
 return g
}
const choose=(g,quantity)=>{
 g.retrofitCart={id,quantity}
 return retrofitOptions(g).find(q=>q.id===id)
}
async function reload(g){
 const game=(await readSaveFile(saveFile('free',{game:g,saved:12345}),'free')).game
 assert.ok(restoreRetrofit(game))
 return game
}
function complete(g){
 let steps=0
 while(g.retrofit.order){
  const o=g.retrofit.order
  assert.ok(++steps<32)
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
 return g.retrofit.history.at(-1)
}
function verify(g){
 const {dc,pv,net,mppt}=geometry(g).lengths(),o=g.retrofit.history.at(-1)
 assert.deepEqual(o.lengths.dc,dc)
 assert.deepEqual(o.lengths.mppt,mppt)
 assert.equal(o.lengths.pv,pv)
 assert.equal(o.lengths.net,net)
 assert.ok(o.installedAC>=net)
 assert.ok(o.installedCuts.every((m,i)=>m>=o.finalCuts[i]))
 const p=fromGame(g,config(g),catalog),runs=surveyedRuns(p.spatial,g.plan.count)
 assert.equal(p.spent,retrofitSpent(g)/100)
 assert.equal(runs.length,o.finalCuts.length)
 // The lab displays tracker numbers in ascending order. The planner may
 // choose the opposite port order to shorten the original home runs.
 const ports=[...new Set(mppt)]
 runs.forEach(run=>assert.ok(Math.abs(run.metres-o.finalCuts[ports.indexOf(run.mppt)])<1e-8))
 assert.ok(Math.abs(p.metres-pv/runs.length)<1e-8)
}
function invoice(g,order){
 const pdf=Buffer.from(materialList(g,order,!order)).toString('latin1')
 const content=Buffer.from(pdf.match(/^%MPQUOTE1:([a-zA-Z0-9+/=]+)$/m)[1],'base64').toString('utf8')
 return order?content.split('Bisherige Käufe')[0]:content.split('Bisherige Käufe · Erweiterung 1').at(-1)
}
for(const loc of [0,3])test('Moving MAX from wall '+loc+' bills two DC runs, connectors and the AC lead once',async()=>{
 let g=project(loc)
 const receipt=JSON.stringify(g.receipt)
 assert.equal(acOrderMetres(g.receipt.lengths.net),loc?3.5:2)
 const action=s=>retrofitAction(g,'retrofit:'+s)
 action('open');action('category:storage');action('offer:'+id);action('packs:bp7000:5')
 const q=currentUpgradeQuote(g)
 assert.ok(q?.ok,q?.reason)
 assert.equal(q.siteVersion,3)
 assert.equal(q.installedAt.face,'ground')
 assert.deepEqual(q.replacedDC,[1,2])
 assert.equal(q.replacedAC,5)
 assert.equal(q.wiringCents,12106)
 assert.equal(q.cents,5*unit+q.wiringCents)
 assert.equal(q.parts.reduce((sum,p)=>sum+p.price,0),q.cents)
 const html=retrofitView(g),items=invoice(g,q),leads=q.parts.filter(p=>p.lead)
 assert.deepEqual(leads.map(p=>[p.lead,p.metres]),[['dc',40],['mc4',undefined],['ac',5]])
 assert.match(html,/Leitungswege/)
 assert.match(html,/Neue Leitungen · 121,06/)
 for(const p of leads){
  assert.ok(html.includes(p.name),p.name)
  assert.ok(items.includes(p.name),p.name)
 }
 action('buy:'+id)
 g=await reload(g)
 assert.equal(g.retrofit.order.cents,q.cents)
 assert.equal(retrofitSpent(g),g.receipt.cents+q.cents)
 assert.equal(retrofitBudget(g),q.left)
 complete(g)
 verify(g)
 g=await reload(g)
 verify(g)
 assert.equal(config(g).kwh,42)
 assert.equal(JSON.stringify(g.receipt),receipt)
 assert.equal(retrofitSpent(g),g.receipt.cents+q.cents)
 const paid=invoice(g)
 for(const p of leads)assert.ok(paid.includes(p.name),p.name)
 if(loc===3){
  const report=new TextDecoder().decode(operationReport(g))
  for(const value of ['37,350 m','4,675 m','130 m','6.452,76','11,16','104,90'])assert.ok(report.includes(value),value)
  assert.ok(!report.includes('den neuen Standort'))
 }
})
test('Unmoved MAX accounts for taller terminals and does not buy an adequate AC lead twice',async()=>{
 let g=project(2)
 const q=choose(g,1)
 assert.ok(q.ok,q.reason)
 assert.equal(q.replacedAC,0)
 assert.equal(q.installedAC,6.5)
 assert.equal(q.parts.some(p=>p.lead==='ac'),false)
 assert.ok(retrofitOrder(g,id,q))
 complete(g)
 verify(g)
 const next=choose(g,4)
 assert.equal(next.replacedAC,8)
 assert.deepEqual(next.installedAt,q.installedAt)
 assert.ok(retrofitOrder(g,id,next))
 complete(g)
 g=await reload(g)
 verify(g)
})
test('The budget includes wiring, and stale surveys or altered receipts cannot authorize work',()=>{
 const g=project(),short=structuredClone(g)
 short.receipt.left=5*unit
 short.receipt.start=short.receipt.cents+short.receipt.left
 const over=choose(short,5)
 assert.equal(over.ok,false)
 assert.equal(over.left,-over.wiringCents)
 assert.equal(retrofitOrder(short,id,over),false)
 assert.equal(retrofitSpent(short),short.receipt.cents)
 short.receipt.left--
 short.receipt.start--
 const under=choose(short,5)
 assert.equal(under.cents,over.cents)
 assert.equal(under.left,over.left-1)
 assert.equal(under.ok,false)
 const q=choose(g,5),stale=structuredClone(q)
 stale.lengths.dc[0]+=.001
 assert.equal(retrofitOrder(g,id,stale),false)
 assert.ok(retrofitOrder(g,id,q))
 complete(g)
 for(const change of [x=>x.lengths.net-=1,x=>x.installedAC=3,x=>x.installedCuts[0]+=1,
  x=>x.parts.at(-1).metres=4,x=>x.wiringCents=0,x=>x.siteVersion=2]){
  const altered=structuredClone(g)
  change(altered.retrofit.history[0])
  assert.equal(restoreRetrofit(altered),false)
 }
})
test('A v2 wall-to-floor order stays paid at its old price and grants no free leads on the next upgrade',async()=>{
 let g=project()
 const before=choose(g,4)
 assert.ok(retrofitOrder(g,id,before))
 // v2 reserved the new ground position but billed batteries only.
 const old=g.retrofit.order
 old.siteVersion=2
 old.cents=old.price=4*unit
 old.left=g.receipt.left-old.cents
 old.parts=old.parts.filter(p=>!p.lead)
 for(const key of ['tileSeat','lengths','installedCuts','installedAC','wiringCents','cuts',
  'finalCuts','replacedDC','replacedAC'])delete old[key]
 g=await reload(g)
 complete(g)
 g=await reload(g)
 assert.equal(retrofitSpent(g),g.receipt.cents+4*unit)
 const measured=geometry(g).lengths(),p=fromGame(g,config(g),catalog)
 assert.ok(Math.abs(p.metres-measured.pv/2)<1e-8)
 const next=choose(g,1)
 assert.deepEqual(next.replacedDC,[1,2])
 assert.equal(next.replacedAC,5)
 assert.equal(next.wiringCents,12106)
 assert.ok(retrofitOrder(g,id,next))
 complete(g)
 g=await reload(g)
 verify(g)
 assert.equal(retrofitSpent(g),g.receipt.cents+5*unit+next.wiringCents)
})
test('A later 2-to-3 string rebalance cannot change the measured route of an earlier pack order',async()=>{
 let g=project()
 const before=choose(g,2)
 assert.ok(retrofitOrder(g,id,before))
 complete(g)
 verify(g)
 assert.ok(startPanelPlan(g,'garden',1))
 const extension=panelQuote(g)
 assert.ok(extension?.ok,extension?.reason)
 assert.ok(retrofitOrder(g,extension.id,extension))
 complete(g)
 g=await reload(g)
 assert.deepEqual(g.retrofit.history[0].finalCuts,before.finalCuts)
 const damaged=structuredClone(g)
 damaged.retrofit.history.at(-1).cents++
 assert.equal(restoreRetrofit(damaged),false)
 assert.equal(damaged.retrofit.history.length,1)
 assert.equal(damaged.plan.count,8)
 verify(damaged)
 assert.equal(restoreRetrofit(damaged),false)
 assert.equal(damaged.retrofit.history.length,1)
 assert.deepEqual(damaged.cables,before.lengths.mppt)
 assert.deepEqual(retrofitOptions(damaged),[])
 const after=choose(g,3)
 assert.equal(after?.finalCuts.length,3)
 assert.ok(retrofitOrder(g,id,after))
 complete(g)
 g=await reload(g)
 verify(g)
 assert.equal(retrofitSpent(g),g.receipt.cents+before.cents+extension.cents+after.cents)
})
