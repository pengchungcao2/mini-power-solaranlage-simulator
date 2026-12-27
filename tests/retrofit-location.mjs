import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config,device,mod} from '../src/rules.js'
import {ensure,footprint} from '../src/layout.js'
import {setHouse} from '../src/house-types.js'
import {resetHouseDesign} from '../src/house-design.js'
import {surfaces,deviceAnchor,shellMetrics,defaultAnchor} from '../src/surfaces.js'
import {placementIssue} from '../src/parcel.js'
import {positionOutlet,outletWorld} from '../src/ac-outlet.js'
import {acPreview,acTrace} from '../src/ac-preview.js'
import {quote,pay,cablePlan,mc4PairCents} from '../src/purchase.js'
import {newOperation} from '../src/operation.js'
import {retrofitOptions,swapQuote,beginSwapLocation,finishSwapLocation,persistSwap,
 retrofitOrder,retrofitStep,restoreRetrofit,retrofitSpent,startPanelPlan,panelQuote,previewRetrofit} from '../src/retrofit.js'
import {swapPreview,swapSurvey} from '../src/retrofit-location.js'
import {placementStudy,storeyRuns} from '../src/location.js'
import {installedPose,installedDevice} from '../src/retrofit-layout.js'
import {installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {wiring} from '../src/wiring.js'
import {beginScenery,finishScenery} from '../src/live-scenery.js'
import {saveFile,readSaveFile} from '../src/game-transfer.js'

const copy=g=>JSON.parse(JSON.stringify(g))
function apartment(dc=[1,52],net=1){
 const plan=setHouse({...defaultPlan('balcony'),count:2,budget:50000,flow:1},'apartment')
 ensure(plan)
 const home=resetHouseDesign(plan,'empty')
 home.outlet=positionOutlet(plan,{x:160,z:-100},0,'floor')
 const dev='hms',offer=quote(plan,dev,{complete:true,net,dc})
 const receipt=pay({phase:'order',planning:true,plan,offer:{...offer,checked:true},dev})
 const custom=deviceAnchor(plan,surfaces(plan).balcony,device(dev),0,0)
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:3,custom,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[2,1]}
 g.operation=newOperation({...config(g),weather:'clear'})
 return g
}
function move(g,x=-2){
 assert.ok(beginSwapLocation(g,'solix'))
 assert.equal(g.swapLocation.model,'solix')
 g.custom=deviceAnchor(g.plan,surfaces(g.plan).floor2,device('solix'),x,0,90)
 return finishSwapLocation(g)
}
function finish(g){
 for(let i=0;i<20&&g.retrofit.order;i++){
  const o=g.retrofit.order
  assert.ok(retrofitStep(g,o.phase,o.connected),o.phase)
 }
 assert.equal(g.retrofit.order,null)
 assert.ok(restoreRetrofit(copy(g)))
}
test('Large houses retain the installed port numbers from site comparison to the invoice and the restored floor',()=>{
 for(const [house,site,targets] of [
  ['duplex','garden',['floor0','floor1','ground','yardBack']],
  ['apartment','balcony',['balcony','floor2']]
 ]){
  const p=setHouse({...defaultPlan(site),count:2,budget:50000,flow:1},house)
  Object.assign(p,{houseWidth:17,houseDepth:24,scenery:[]})
  const h=resetHouseDesign(p,'empty'),wx=shellMetrics(p),faces=surfaces(p,wx)
  h.outlet=positionOutlet(p,{height:120,x:-500,z:-300},house==='duplex'?1:0,'floor')
  const points=ensure(p).map(s=>panelTerminal(installedPanel(p,s,mod(s.model)),false,site))
  const ac=outletWorld(p,wx),dev='hms'
  const offer=quote(p,dev,{complete:true,net:6,dc:[4,4]})
  const receipt=pay({phase:'order',planning:true,plan:p,offer:{...offer,checked:true},dev})
  const old=defaultAnchor(p,faces.wall,device(dev))
  for(const name of targets){
   const g={phase:'operation',plan:p,dev,receipt,custom:old,loc:3,cables:[2,1],ac:true,checked:true,
    built:p.layout.map(({model})=>({model,shade:0})),tracks:[],bends:[],acBends:[]}
   g.operation=newOperation({...config(g),weather:'clear'})
   g.retrofitCart={id:'swap-solix',extraPack:'bp2700',extraPacks:2}
   assert.ok(beginSwapLocation(g,'solix'))
   const d=installedDevice(g),f=faces[name]
   g.custom=deviceAnchor(p,f,d,...({ground:[4,0],balcony:[1.65,0],yardBack:[0,0]}[name]||[0,0,45]))
   const study=placementStudy(p,faces,d,wx,points,ac.point,swapSurvey(g,faces))
   const predicted=study.evaluate(g.custom)
   const q=finishSwapLocation(g)
   assert.ok(q.ok,q.reason)
   assert.deepEqual(predicted.ports,[2,1])
   assert.equal(predicted.total,q.lengths.total)
   assert.ok(retrofitOrder(g,q.id,q))
   assert.equal(g.dev,'hms')
   assert.deepEqual(g.custom,old)
   finish(g)
   const restored=copy(g)
   assert.ok(restoreRetrofit(restored))
   const {pose,anchor}=installedPose(restored,faces)
   assert.deepEqual(anchor,q.anchor)
   assert.equal(restored.dev,'solix')
   assert.equal(restored.receipt.model,'hms')
   assert.deepEqual(restored.cables,[2,1])
   const loom=wiring(restored,wx,points,ac.point,pose,anchor,installedDevice(restored))
   const run=loom.run('ac')
   assert.equal(Math.ceil(run.meters*1000-1e-8)/1000,q.lengths.net)
   const onFloor=id=>storeyRuns(run,faces[id],wx.floorRise)
   assert.deepEqual(onFloor(ac.face).at(-1).pts.at(-1),ac.point)
   const preview=acPreview(p,restored)
   assert.equal(preview.route.meters,run.meters)
   const markup=acTrace(p,preview,ac.level)
   const start=onFloor(ac.face)[0].pts[0]
   assert.ok(markup.includes('M'+(100*start.x).toFixed(2)+' '+(100*(start.z+wx.extent/2)).toFixed(2)))
   assert.equal(markup.includes('<circle'),name===ac.face)
   if(name==='floor0'){
    assert.deepEqual(onFloor('floor0')[0].pts[0],pose.ac)
    assert.ok(onFloor('floor0')[0].pts.every(v=>v.y<faces.floor1.origin.y))
    assert.ok(onFloor('floor1')[0].pts.every(v=>v.y>=faces.floor1.origin.y))
   }else if(house==='duplex')assert.deepEqual(onFloor('floor0'),[])
  }
 }
})
test('Reselecting the same location still surveys custom AC bends, while a move starts a fresh route',()=>{
 const g=apartment(),p=g.plan,wx=shellMetrics(p),faces=surfaces(p,wx)
 const points=p.layout.map(s=>panelTerminal(installedPanel(p,s,mod(s.model)),false,p.id))
 g.acBends=[{face:'floor2',x:-4,y:faces.floor2.origin.y,z:-6}]
 const original=swapQuote(g,'solix',true)
 assert.ok(beginSwapLocation(g,'solix'))
 const study=placementStudy(p,faces,installedDevice(g),wx,points,outletWorld(p,wx).point,swapSurvey(g,faces))
 assert.equal(study.evaluate(g.custom).total,original.lengths.total)
 g.custom=deviceAnchor(p,faces.balcony,installedDevice(g),.2,0)
 const proposed=study.evaluate(g.custom),quote=finishSwapLocation(g)
 assert.ok(quote.relocated)
 assert.equal(proposed.total,quote.lengths.total)
 assert.ok(proposed.total<original.lengths.total)
 assert.equal(g.acBends.length,1)
})
test('Relocating the HMS on an apartment balcony is reversible, even when the new case cannot fit in place',()=>{
 const g=apartment()
 g.custom=deviceAnchor(g.plan,surfaces(g.plan).balcony,device('hms'),50,0)
 assert.equal(placementIssue(g.plan,g.custom,device('hms'),footprint),'')
 assert.ok(retrofitOptions(g).some(o=>o.id==='swap-solix'))
 const q=swapQuote(g,'solix',true)
 assert.equal(q.ok,false)
 assert.equal(q.anchor.face,'balcony')
 assert.equal(retrofitOrder(g,q.id),false)
 const before=copy(g)
 assert.ok(beginSwapLocation(g,'solix'))
 assert.equal(beginSwapLocation(g,'solix'),false)
 assert.equal(g.phase,'deviceXY')
 assert.equal(g.dev,'solix')
 assert.deepEqual(copy(persistSwap(g)),before)
 assert.equal(retrofitOrder(g,q.id),false)
 finishSwapLocation(g,false)
 assert.deepEqual(copy(g),before)
 const newSite=move(g)
 assert.ok(newSite.ok,newSite.reason)
 assert.equal(swapQuote(g,'solix',true).ok,false)
 assert.equal(retrofitSpent(g),g.receipt.cents)
 assert.deepEqual(g.custom,before.custom)
 assert.equal(g.dev,'hms')
 assert.equal(g.phase,'operation')
})
test('Rewire only short leads, preserve the custom AC outlet and commit exactly once at the final test',()=>{
 let g=apartment(),before=copy(g)
 const q=move(g)
 assert.ok(q.ok,q.reason)
 assert.equal(q.anchor.face,'floor2')
 assert.equal(q.relocated,true)
 assert.deepEqual(q.replacedDC,[1])
 assert.equal(q.replacedAC,Math.ceil(q.lengths.net*2)/2)
 assert.equal(q.wiringCents,cablePlan([q.lengths.dc[0]]).cents+2*mc4PairCents+100*q.replacedAC)
 assert.equal(q.cents,q.price-q.credit+q.wiringCents)
 const preview=swapPreview(g,q),wx=shellMetrics(g.plan)
 const {anchor,pose}=installedPose(preview,surfaces(g.plan))
 assert.deepEqual(anchor,q.anchor)
 const points=g.plan.layout.map(s=>panelTerminal(installedPanel(g.plan,s,mod(s.model)),false,'balcony'))
 const ac=outletWorld(g.plan)
 assert.equal(ac.face,'floor2')
 const loom=wiring(preview,wx,points,ac.point,pose,anchor,device(q.dev))
 assert.equal(Math.ceil(loom.run('ac').meters*1000)/1000,q.lengths.net)
 assert.equal(loom.run('ac').pts.at(-1).distanceTo(ac.point)<1e-6,true)
 assert.equal(retrofitOrder(g,q.id,{...q,cents:q.cents-1}),false)
 assert.equal(retrofitOrder(g,q.id,q),true)
 assert.equal(retrofitOrder(g,q.id,q),false)
 assert.equal(beginSwapLocation(g,'solix'),false)
 const cost=before.receipt.cents+q.cents
 for(let i=0;i<20&&g.retrofit.order;i++){
  g=copy(g)
  assert.ok(restoreRetrofit(g))
  assert.equal(retrofitSpent(g),cost)
  assert.equal(g.dev,'hms')
  assert.deepEqual(g.custom,before.custom)
  const o=g.retrofit.order,phase=o.phase,connected=o.connected
  assert.ok(retrofitStep(g,phase,connected))
  assert.equal(retrofitStep(g,phase,connected),false)
 }
 assert.equal(g.dev,'solix')
 assert.deepEqual(g.custom,q.anchor)
 assert.deepEqual(g.cables,before.cables)
 assert.deepEqual(g.receipt,before.receipt)
 assert.deepEqual(g.plan.houseDesign.outlet,before.plan.houseDesign.outlet)
 assert.equal(g.retrofit.history.length,1)
 assert.equal(retrofitSpent(g),cost)
 assert.ok(restoreRetrofit(copy(g)))
 assert.ok(!retrofitOrder(g,'swap-solix'))
 assert.ok(beginScenery(g))
 g.phase='scenery'
 g.plan.scenery.push({kind:'tree',face:'ground',x:10,y:0,z:6,scale:1,yaw:0})
 assert.ok(finishScenery(g))
 g.phase='operation'
 assert.ok(restoreRetrofit(copy(g)))
 assert.equal(g.retrofit.surveys[0].through,1)
})

test('A combined replacement uses the full stack for placement and cable survey on the new floor',async()=>{
 const g=apartment(),before=copy(g)
 const single=move(g)
 g.retrofitCart={id:'swap-solix',extraPack:'bp2700',extraPacks:4}
 assert.ok(beginSwapLocation(g,'solix'))
 assert.equal(installedDevice(g).rig.first.packCount,4)
 assert.deepEqual(copy(persistSwap(g)),before)
 const q=finishSwapLocation(g)
 assert.ok(q.ok,q.reason)
 assert.equal(q.relocated,true)
 assert.notDeepEqual(q.lengths,single.lengths)
 assert.equal(q.cents,q.price+q.wiringCents-q.credit)
 const preview=previewRetrofit(g,q)
 assert.ok(preview&&restoreRetrofit(preview))
 assert.deepEqual(g.custom,before.custom)
 assert.ok(retrofitOrder(g,q.id,q))
 const transfer=async game=>{
  const blob=saveFile('free',{saved:Date.now(),game:persistSwap(game)})
  const result=await readSaveFile(blob,'free')
  assert.ok(result.game,result.error)
  return result.game
 }
 const mailed=await transfer(g)
 assert.equal(mailed.retrofit.order.extraPacks,4)
 finish(mailed)
 const imported=await transfer(mailed)
 assert.equal(installedDevice(imported).rig.first.packCount,4)
 finish(g)
 assert.deepEqual(copy(g.retrofit),copy(imported.retrofit))
 assert.deepEqual(copy(g.retrofit),copy(preview.retrofit))
 assert.deepEqual(installedPose(g,surfaces(g.plan)).anchor,q.anchor)
 assert.equal(installedDevice(g).rig.first.packCount,4)
})
test('A module bought before relocation retains its original cut and later additions use the new equipment position',()=>{
 const plan=setHouse({...defaultPlan('garden'),count:1,width:9,depth:6,flow:1},'duplex')
 ensure(plan)
 resetHouseDesign(plan,'empty')
 const dev='hms',offer=quote(plan,dev,{complete:true,net:6,dc:[3]})
 const receipt=pay({phase:'order',planning:true,plan,offer:{...offer,checked:true},dev})
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[1]}
 g.operation=newOperation({...config(g),weather:'clear'})
 function add(){
  assert.ok(startPanelPlan(g,'garden',1))
  const q=panelQuote(g)
  assert.ok(q.ok,q.reason)
  assert.ok(retrofitOrder(g,q.id))
  finish(g)
 }
 add()
 const old=copy(g.retrofit.history[0])
 assert.ok(beginSwapLocation(g,'solix'))
 g.custom=deviceAnchor(plan,surfaces(plan).floor1,device('solix'),-3,1)
 const q=finishSwapLocation(g)
 assert.ok(q.ok,q.reason)
 assert.equal(q.lengths.dc.length,2)
 assert.ok(retrofitOrder(g,q.id,q))
 finish(g)
 assert.deepEqual(copy(g.retrofit.history[0]),old)
 add()
 assert.equal(g.plan.count,3)
 assert.equal(g.custom.face,'floor1')
 assert.ok(restoreRetrofit(copy(g)))
})
test('Same location and sufficiently long installed leads do not incur a second cable purchase',()=>{
 const g=apartment([55,61],42),q=swapQuote(g,'solix')
 assert.ok(q.ok,q.reason)
 assert.equal(q.wiringCents,0)
 assert.equal(q.relocated,false)
 const other=move(g)
 assert.ok(other.ok,other.reason)
 assert.deepEqual(other.replacedDC,[])
 assert.equal(other.replacedAC,0)
 assert.equal(other.cents,q.cents)
 delete g.retrofitSwap
 assert.ok(retrofitOrder(g,q.id,q))
 finish(g)
 assert.deepEqual(g.custom,q.anchor)
 const old=copy(g)
 for(const key of ['locationVersion','relocated','anchor','loc','label','lengths','wiringCents','replacedDC','replacedAC'])
  delete old.retrofit.history[0][key]
 assert.ok(restoreRetrofit(old))
})

test('A portable save exports the paid equipment during position review and keeps a committed pending order',async()=>{
 const g=apartment()
 const transfer=async()=>{
  const blob=saveFile('free',{saved:Date.now(),game:persistSwap(g)})
  const imported=await readSaveFile(blob,'free')
  assert.ok(imported.game,imported.error)
  return imported.game
 }
 const q=move(g)
 g.retrofitScreen='review'
 g.retrofitChoice={kind:'swap',location:JSON.stringify(q.anchor)}
 assert.ok(beginSwapLocation(g,'solix'))
 const selecting=await transfer()
 assert.equal(selecting.phase,'operation')
 assert.equal(selecting.dev,'hms')
 assert.equal(selecting.retrofitChoice,undefined)
 finishSwapLocation(g,false)
 assert.equal((await transfer()).retrofitSwap,undefined)
 assert.ok(retrofitOrder(g,q.id,q))
 const paid=await transfer()
 assert.equal(paid.dev,'hms')
 assert.deepEqual(paid.retrofit.order.anchor,q.anchor)
 finish(paid)
 assert.equal(paid.dev,'solix')
 assert.deepEqual(paid.custom,q.anchor)
})
test('Insufficient funds, a stale draft, an obstructed outlet and altered invoices cannot buy a replacement',()=>{
 const g=apartment(),q=move(g)
 assert.ok(q.ok)
 const short=copy(g)
 short.receipt.left=q.cents-1
 short.receipt.start=short.receipt.cents+short.receipt.left
 assert.equal(retrofitOrder(short,q.id),false)
 assert.equal(short.retrofit,undefined)
 const changed=copy(g)
 move(changed,-3)
 assert.equal(retrofitOrder(changed,q.id,q),false)
 changed.retrofitSwap.custom.x=100
 assert.equal(retrofitOrder(changed,q.id),false)
 assert.ok(beginSwapLocation(changed,'solix'))
 const outlet=outletWorld(changed.plan)
 changed.custom={...q.anchor,x:outlet.point.x,z:outlet.point.z}
 assert.match(finishSwapLocation(changed).reason,/AC-Anschlusspunkt/)
 assert.equal(retrofitOrder(changed,q.id),false)
 assert.ok(retrofitOrder(g,q.id,q))
 for(const alter of [o=>o.wiringCents++,o=>o.anchor.x++,o=>o.lengths.dc[0]++,o=>o.replacedAC++,o=>o.replacedDC.pop(),o=>delete o.locationVersion]){
  const broken=copy(g)
  alter(broken.retrofit.order)
  assert.equal(restoreRetrofit(broken),false)
  assert.equal(broken.dev,'hms')
  assert.equal(retrofitSpent(broken),g.receipt.cents)
 }
})
