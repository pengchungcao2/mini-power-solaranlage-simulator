import test from 'node:test'
import {strict as assert} from 'node:assert'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay,cablePlan} from '../src/purchase.js'
import {stringMap} from '../src/wiring.js'
import {newOperation} from '../src/operation.js'
import {retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,startPanelPlan,panelQuote,previewRetrofit} from '../src/retrofit.js'
import {spatialFromGame} from '../src/lab-spatial.js'
function measured(g){
 const result=spatialFromGame(g)
 const dc=result.wires.filter(w=>w.kind==='dc').map(w=>w.metres)
 assert.equal(dc.length,g.plan.count)
 return {dc,mppt:[...g.cables],net:result.wires.find(w=>w.kind==='ac').points.slice(1).reduce((n,v,i)=>{const a=result.wires.find(w=>w.kind==='ac').points[i];return n+Math.hypot(v.x-a.x,v.y-a.y,v.z-a.z)},0),complete:true,entryVersion:2}
}
function buy(g,o){
 assert.ok(retrofitOrder(g,o.id,o))
 for(let i=0;g.retrofit.order&&i<30;i++){
  const q=g.retrofit.order
  assert.ok(retrofitStep(g,q.phase,q.connected))
 }
 assert.ok(!g.retrofit.order)
 assert.ok(restoreRetrofit(structuredClone(g)))
}
function source(loc,count=8,site='garden'){
 const dev='sbmax',plan={...defaultPlan(site),count,width:15,depth:12}
 ensure(plan)
 const cables=stringMap(count,dev).map(s=>[3,1,2][s])
 plan.design={dev,loc,cables:[...cables]}
 const g={phase:'order',planning:true,plan,dev,ac:true,checked:true,tracks:[],bends:[],loc,built:plan.layout.map(x=>({model:x.model,shade:0})),cables}
 const offer=quote(plan,dev,measured(g))
 offer.checked=true
 const receipt=pay({...g,offer})
 assert.ok(receipt)
 Object.assign(g,{phase:'operation',planning:false,receipt,operation:newOperation(config(g)),result:{ok:true,grades:[]}})
 return g
}

test('Max: the string quote reaches the terminals of the paid five-pack tower',()=>{
 const g=source(0)
 g.retrofitCart={id:'pack-bp7000',quantity:5}
 buy(g,retrofitOptions(g).find(q=>q.id==='pack-bp7000'))
 assert.equal(config(g).kwh,42)
 startPanelPlan(g,'garden',4)
 const q=panelQuote(g)
 assert.ok(q.ok)
 const {dc}=measured(previewRetrofit(g,q))
 const mm=dc.map(x=>Math.ceil(x*1000))
 const groups=stringMap(12,g.dev),original=stringMap(8,g.dev),total=[0,0,0],added=[0,0,0]
 for(const [i,index] of groups.entries()){
  total[index]+=mm[i]
  const end=index!==groups[i+1],wasEnd=original[i]!==original[i+1]
  if(i>=8||end!==wasEnd||end&&g.cables[i]!==q.cablesAfter[i])added[index]+=mm[i]
 }
 assert.deepEqual(q.cuts,added.filter(Boolean).map(n=>n/1000))
 assert.deepEqual(q.finalCuts,total.map(n=>n/1000))
 assert.ok(q.cuts.at(-1)>15)
 assert.equal(cablePlan(q.cuts).cents,6490)
 buy(g,q)
 assert.deepEqual(measured(g).dc,dc)
})
