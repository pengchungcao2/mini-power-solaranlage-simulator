import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group} from 'three'
import {defaultPlan,config} from '../src/rules.js'
import {ensure,footprint,fitQuantity} from '../src/layout.js'
import {setHouse} from '../src/house-types.js'
import {surfaces,deviceAnchor,machinePose,shellMetrics} from '../src/surfaces.js'
import {placementIssue,findPlacement} from '../src/parcel.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation} from '../src/operation.js'
import {stringMap,wiring} from '../src/wiring.js'
import {outletWorld} from '../src/ac-outlet.js'
import {maxMount,maxWallLimit,maxStudyPose} from '../src/max-stand.js'
import {maxPitch} from '../src/solarbank-max.js'
import {installedDevice,installedPose,maxSiteMount,maxSiteWarning} from '../src/retrofit-layout.js'
import {retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit} from '../src/retrofit.js'
import {swapPreview} from '../src/retrofit-location.js'
import {fromGame,newRig} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import catalog from '../src/lab-home-catalog.js'
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {retrofitAction,retrofitView,currentUpgradeQuote}=await import('../src/retrofit-ui.js')
const {pvFrame}=await import('../src/retrofit-pv-placement.js')
const {makeRetrofitScene}=await import('../src/retrofit-scene.js')
hooks.deregister()

const high={x:1.15,y:4,z:0,face:'wall',yaw:0},id='pack-bp7000'
const reload=g=>JSON.parse(JSON.stringify(g))
function project(){
 const plan=setHouse({...defaultPlan('pitch'),count:8,model:'joly'},'family')
 fitQuantity(plan);ensure(plan);plan.flow=1
 const dev='sbmax',cables=stringMap(8,dev).map(s=>s+1)
 const g={phase:'order',planning:true,plan,dev,cables,loc:3,custom:{...high},
  built:plan.layout.map(x=>({model:x.model,shade:0}))}
 plan.design={dev,loc:3,custom:{...high},cables}
 const wx=shellMetrics(plan),d=installedDevice(g),{pose}=installedPose(g,surfaces(plan),d)
 const starts=plan.layout.map(({model},i)=>pvFrame(plan,i,model).at(.05,-.2,-.032))
 const loom=wiring(g,wx,starts,outletWorld(plan,wx).point,pose,{face:pose.f.id},d)
 const offer=quote(plan,dev,loom.lengths())
 offer.checked=true
 g.receipt=pay({...g,offer})
 assert.ok(g.receipt)
 Object.assign(g,{phase:'operation',planning:false,ac:true,checked:true,readyAC:true,result:{ok:true,grades:[]}})
 g.operation=newOperation(config(g),'civil')
 return g
}
function buy(g,n){
 g.retrofitCart={id,quantity:n}
 const choice=retrofitOptions(g).find(q=>q.id===id)
 assert.ok(choice?.ok,choice?.reason)
 assert.ok(retrofitOrder(g,id,choice))
 return g.retrofit.order
}
function install(g){
 for(let i=0;i<7;i++){
  const o=g.retrofit.order
  assert.ok(restoreRetrofit(reload(g)))
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
 assert.equal(g.retrofit.order,null)
 assert.ok(restoreRetrofit(reload(g)))
}
test('real support determines the limit and the restraint levels for each model',()=>{
 const g=project(),p=g.plan,faces=surfaces(p)
 for(let n=0;n<=5;n++){
  const d=installedDevice({...g,retrofit:{history:n?[{kind:'pack',pack:'bp7000',quantity:n}]:[]}})
  const onWall=maxMount(machinePose(faces.wall,high,d),n)
  assert.equal(onWall.type,'wall')
  assert.equal(onWall.supported,n<=3)
  assert.equal(placementIssue(p,high,d,footprint,faces),n>3?maxWallLimit:'')
  const anchors=n>3?[n*maxPitch,3*maxPitch]:n?[n*maxPitch]:[]
  for(const f of [faces.left,faces.right,faces.back,faces.wall]){
   const low=deviceAnchor(p,f,d,0,.2+d.size[1]/2-f.origin.y)
   const m=maxMount(machinePose(f,low,d),n)
   assert.ok(m.supported)
   assert.equal(m.type,'floor')
   assert.equal(m.wallGap,.031)
   assert.deepEqual(m.anchors,anchors)
  }
  const acPose=maxStudyPose({battery:{face:'ground',x:0,y:.072,z:2}},n,'sbmaxac')
  acPose.base=0
  const ac=maxMount(acPose,n,'sbmaxac')
  assert.ok(ac.supported)
  assert.equal(ac.wallGap,null)
  assert.equal(ac.floor,0)
  assert.deepEqual(ac.anchors,anchors)
  assert.equal(maxMount(machinePose(faces.wall,high,d),n,'sbmaxac').supported,false)
 }
 const rail=maxStudyPose({device:{...high,face:'railIn'}},0)
 assert.equal(maxMount(rail).supported,false)
})
test('low side positions remain eligible for a full expansion without leaving the selected wall',()=>{
 const g=project(),p=g.plan,faces=surfaces(p)
 const d=installedDevice({...g,retrofit:{history:[{kind:'pack',pack:'bp7000',quantity:5}]}})
 const sides=[]
 for(const f of [faces.left,faces.right,faces.back]){
  const proposal=deviceAnchor(p,f,d,0,4-f.origin.y)
  const result=findPlacement(p,f,d,proposal,footprint,faces)
  if(placementIssue(p,result,d,footprint,faces))continue
  const mount=maxMount(machinePose(f,result,d),5)
  assert.ok(mount.supported&&mount.stand)
  assert.equal(mount.type,'floor')
  assert.equal(mount.wallGap,.031)
  sides.push(f.id)
 }
 assert.ok(sides.length)
})
test('3 to 4 BP7000 changes from a wall base to a floor base in the reviewed quote, installation and lab',()=>{
 const g=project()
 const first=buy(g,3)
 assert.equal(first.siteVersion,3)
 assert.deepEqual(first.installedAt,high)
 install(g)
 assert.equal(maxSiteMount(g).type,'wall')
 const study=fromGame(g,config(g),catalog)
 const trial=n=>resolveScenario(study,{...newRig('hms8002wb','sbmax'),pack:'bp7000:'+n},catalog)
 assert.deepEqual(trial(3).errors,[])
 assert.ok(trial(4).errors.includes(maxWallLimit))
 assert.ok(retrofitAction(g,'retrofit:open'))
 assert.ok(retrofitAction(g,'retrofit:offer:'+id))
 assert.match(retrofitView(g),/Für 4 oder 5 BP7000 wechselt die Anlage auf einen Bodensockel/)
 assert.ok(retrofitAction(g,'retrofit:buy:'+id))
 const moved=g.retrofit.order.installedAt
 assert.notDeepEqual(moved,high)
 install(g)
 assert.equal(maxSiteWarning(g),'')
 assert.equal(maxSiteMount(g).type,'floor')
 assert.equal(config(g).kwh,35)
 const pose=installedPose(g,surfaces(g.plan))
 assert.deepEqual(pose.anchor,moved)
 assert.deepEqual(g.custom,high)
 assert.equal(placementIssue(g.plan,moved,installedDevice(g),footprint),'')
 const lab=fromGame(g,config(g),catalog)
 assert.deepEqual(resolveScenario(lab,lab.rigs[0],catalog).errors,[])
})
test('switching review quantities shows the quoted tower at its surveyed site without moving or charging the paid unit',()=>{
 const g=project(),before=structuredClone(g.receipt)
 assert.ok(retrofitAction(g,'retrofit:open'))
 assert.ok(retrofitAction(g,'retrofit:offer:'+id))
 for(const n of [1,3,5,4,2]){
  assert.ok(retrofitAction(g,'retrofit:packs:bp7000:'+n))
  const q=currentUpgradeQuote(g)
  assert.ok(q?.ok)
  const proposal=swapPreview(g,g.retrofitChoice)
  const {pose,anchor}=installedPose(proposal,surfaces(g.plan))
  assert.equal(pose.rig.first.packCount,n)
  assert.equal(maxMount(pose).type,n>3?'floor':'wall')
  assert.deepEqual(anchor,q.installedAt)
  assert.equal(maxSiteMount(g).packs,0)
  assert.deepEqual(g.receipt,before)
  assert.equal(g.retrofit,undefined)
 }
 assert.ok(retrofitAction(g,'retrofit:back'))
 assert.equal(g.retrofitChoice,undefined)
 assert.deepEqual(installedPose(g,surfaces(g.plan)).anchor,high)
})
test('five-pack wall journals stay readable with warnings, while a changed v3 location is rejected',()=>{
 const g=project(),o=buy(g,5)
 assert.equal(o.siteVersion,3)
 assert.ok(maxSiteMount(g,o).supported)
 const corrected=reload(g)
 install(corrected)
 assert.equal(config(corrected).kwh,42)
 assert.equal(maxSiteWarning(corrected),'')
 o.installedAt={...high}
 assert.equal(restoreRetrofit(reload(g)),false)
 // Restore the pre-survey invoice fields, which covered batteries only.
 o.left+=o.wiringCents;o.price-=o.wiringCents;o.cents-=o.wiringCents
 o.parts=o.parts.filter(p=>!p.lead)
 for(const key of ['wiringCents','cuts','replacedDC','replacedAC','finalCuts','installedCuts','installedAC','lengths','tileSeat'])delete o[key]
 o.siteVersion=1
 assert.ok(restoreRetrofit(reload(g)))
 assert.equal(maxSiteWarning(g),maxWallLimit)
 install(g)
 const old=reload(g)
 assert.ok(restoreRetrofit(old))
 assert.equal(config(old).kwh,42)
 assert.deepEqual(installedPose(old,surfaces(old.plan)).anchor,high)
 assert.equal(maxSiteWarning(old),maxWallLimit)
 assert.ok(retrofitAction(old,'retrofit:open'))
 assert.match(retrofitView(old),/Alter Spielstand · Montage prüfen/)
 const lab=fromGame(old,config(old),catalog)
 const v=resolveScenario(lab,lab.rigs[0],catalog)
 assert.equal(v.installed,true)
 assert.deepEqual(v.errors,[])
 assert.ok(v.notices.includes(maxWallLimit))
})
test('the service bench releases its brackets during the lift and secures the new stack before reconnection',()=>{
 const g=project()
 buy(g,3);install(g)
 const o=buy(g,2)
 const original=globalThis.document
 const ctx=new Proxy({createLinearGradient:()=>({addColorStop(){}}),measureText:()=>({width:8})},
  {get(target,key){return target[key]??(()=>{})}})
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 let scene
 try{
  scene=makeRetrofitScene(new Group(),g)
  for(const [phase,progress,n] of [['isolate',.2,2],['place',.5,0],['connect',.5,4],['test',1,4],['place',.2,0]]){
   Object.assign(o,{phase,progress})
   scene.update(g)
   const plates=[]
   scene.root.traverseVisible(mesh=>{if(mesh.name==='BP7000 · Winkel')plates.push(mesh)})
   assert.equal(plates.length,n)
  }
 }finally{
  scene?.dispose()
  if(original===undefined)delete globalThis.document
  else globalThis.document=original
 }
})
