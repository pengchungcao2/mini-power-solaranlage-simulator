import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config,device,mod} from '../src/rules.js'
import {regular,problems} from '../src/layout.js'
import {setHouse} from '../src/house-types.js'
import {surfaces,shellMetrics,deviceAnchor} from '../src/surfaces.js'
import {installedPose} from '../src/retrofit-layout.js'
import {installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {outletWorld} from '../src/ac-outlet.js'
import {wiring} from '../src/wiring.js'
import {quote,pay,mc4PairCents,cablePlan,restoreOffer} from '../src/purchase.js'
import {cableStation,newBench} from '../src/cable-bench.js'
import {newOperation} from '../src/operation.js'
import {nextLead,prepareBranch,routeLead,seatLead} from '../src/lead-installation.js'
import {startPanelPlan,panelQuote,retrofitOrder,retrofitStep,restoreRetrofit} from '../src/retrofit.js'

function plant(count,columns,kind='pitch'){
 const plan=setHouse({...defaultPlan(kind),flow:1,count,width:8,depth:count>7?6.6:5,scenery:[]},'family')
 plan.layout=regular(plan,columns)
 if(count===4)plan.layout.forEach(s=>s.v-=1)
 assert.equal(problems(plan).msg,'')
 const wx=shellMetrics(plan),frames=surfaces(plan,wx),d=device('solix4')
 const g={plan,dev:d.id,custom:deviceAnchor(plan,frames.floor0,d,-3,0),cables:Array(count).fill(null),loc:3,
  tracks:[],bends:[],built:plan.layout.map(x=>({model:x.model,shade:0})),phase:'order',planning:true}
 const {anchor,pose}=installedPose(g,frames,d)
 const points=plan.layout.map(s=>panelTerminal(installedPanel(plan,s,mod(s.model)),false,plan.id))
 const loom=wiring(g,wx,points,outletWorld(plan,wx).point,pose,anchor,d)
 const prop=loom.optimize()
 assert.ok(prop)
 const {after,plan:design}=prop
 g.plan.design=design
 Object.assign(g,design)
 g.offer=quote(plan,g.dev,after)
 assert.ok(g.offer)
 g.offer.checked=true
 g.receipt=pay(g)
 assert.ok(g.receipt)
 return {g,loom,after,points,pose}
}

for(const count of [5,6,7,8,9,10,11,12]){
 test(count+' panels: physical Y branches to four paid cuts and four plug actions',()=>{
  const {g,loom,after,points,pose}=plant(count,count===8?3:4)
  assert.equal(after.junctions.length,Math.min(4,count-4))
  assert.equal(g.receipt.cuts.length,4)
  const expected=after.dc.reduce((s,n)=>s+n,0)+after.junctions.reduce((s,j)=>s+j.meters,0)
  assert.ok(Math.abs(expected-after.pv)<1e-8)
  const included=after.junctions.flatMap(j=>j.panels).reduce((s,i)=>s+Math.min(1,after.dc[i]),0)
  assert.ok(Math.abs(g.receipt.cuts.reduce((s,c)=>s+c,0)+included-expected)<1e-8)
  for(const node of after.junctions){
   const legs=node.panels.map(i=>loom.run(i))
   assert.ok(legs.every((leg,k)=>leg.pts[0].equals(points[node.panels[k]])&&leg.pts.at(-1).distanceTo(legs[0].trunk.pts[0])<1e-9))
   assert.equal(new Set(legs.map(l=>l.trunk)).size,1)
   assert.ok(legs[0].trunk.pts.at(-1).distanceTo(pose.port(node.port-1))<1e-6)
  }
  g.phase='wire';g.assemblyDevice=true;g.cables=Array(count).fill(null)
  for(let n=0;n<4;n++){
   const {port,branch}=nextLead(g)
   if(branch)assert.ok(prepareBranch(g,branch))
   assert.ok(routeLead(g))
   assert.ok(seatLead(g,port))
  }
  assert.ok(g.readyAC)
  assert.deepEqual(g.cables,after.mppt)
 })
}

test('4 to 8, remeasure the array once per upgrade and restore only the quoted group geometry',()=>{
 const {g}=plant(4,4)
 Object.assign(g,{phase:'operation',ac:true,checked:true,planning:false})
 g.operation=newOperation({...config(g),weather:'clear'})
 const initial=structuredClone(g.receipt)
 for(const n of [1,1,2]){
  startPanelPlan(g,'pitch',n)
  const q=panelQuote(g)
  assert.ok(q?.ok,q?.reason)
  assert.equal(q.lengths.junctions.length,g.plan.count+n-4)
  assert.equal(q.finalCuts.length,4)
  assert.equal(q.parts[2].price,(q.cuts.length?cablePlan(q.cuts).cents:0)+q.replacedDC.length*2*mc4PairCents)
  assert.ok(retrofitOrder(g,q.id))
  const o=g.retrofit.order
  for(let i=0;i<20&&g.retrofit.order;i++)assert.ok(retrofitStep(g,o.phase,o.connected))
  assert.equal(o.phase,'done')
  assert.ok(restoreRetrofit(JSON.parse(JSON.stringify(g))))
  assert.deepEqual(g.receipt,initial)
 }
 const edited=structuredClone(g)
 edited.retrofit.history[0].lengths.junctions[0].meters+=1
 assert.equal(restoreRetrofit(edited),false)
})

test('MC4 stock follows the delivered pairs and the bench cuts only the main lead first',()=>{
 const {g}=plant(12,4)
 const {cuts,items,lengths}=g.receipt
 const first=lengths.junctions.find(j=>j.panels[0]===0)
 const qty=items.find(i=>i.sku==='31002').qty
 assert.ok(qty>cuts.length*2)
 g.bench=newBench(g.receipt)
 g.bench.phase=5
 const text=cableStation(g,(_,msg)=>msg)
 assert.ok(text.includes('Steckerpaare im Auftrag</span><b>'+qty+'</b>'))
 assert.ok(text.includes('DC 1 · Rot · '+first.meters.toFixed(2).replace('.',',')+' m'))
 assert.match(text,/Y-Stecker am Modulfeld/)
})

test('only an unpaid pre-collector design returns to measurement, keeping the chosen sockets',()=>{
 const {g}=plant(8,4)
 const design=structuredClone(g.plan.design)
 const paid=structuredClone(g.receipt)
 delete g.receipt.lengths.entryVersion
 delete paid.lengths.entryVersion
 restoreOffer(g)
 assert.deepEqual(g.receipt,paid)
 g.receipt=null
 restoreOffer(g)
 assert.equal(g.phase,'order')
 delete g.offer.lengths.entryVersion
 assert.equal(restoreOffer(g),'remeasure')
 assert.equal(g.phase,'wire')
 assert.equal(g.offer,null)
 assert.deepEqual(g.plan.design,design)
})
