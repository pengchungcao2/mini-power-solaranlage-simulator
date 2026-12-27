import test from 'node:test'
import assert from 'node:assert/strict'
import {autoSave,gameSlots,playable,progressLabel} from '../src/game-saves.js'
import {defaultPlan,config} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {quote} from '../src/purchase.js'
import {nextLead,routeLead,seatLead,prepareBranch} from '../src/lead-installation.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {enterHome} from '../src/room-plan.js'

function game(){
 const plan=defaultPlan('garden')
 plan.count=2
 ensure(plan)
 const g={assemblyVersion:3,plan,phase:'operation',dev:'solix4',loc:3,
  built:plan.layout.map(({model})=>({model,shade:0})),cables:[3,1],ac:true,
  receipt:{model:'solix4',cents:170000},custom:{face:'ground',x:3,y:0,z:2},settings:{reserve:.2},
  retrofit:{v:1,history:[{kind:'pack',pack:'bp5000',wh:10048}]},result:{ok:true,grades:[]}}
 const c={...config(g),...g.settings}
 g.operation=newOperation(c)
 enterHome(g.operation,plan)
 liveMeter(c,g.operation).advance(2467)
 return g
}
function fixture(){
 const map=new Map()
 const store={getItem:k=>map.get(k)??null,setItem:(k,v)=>map.set(k,v)}
 return {store,...gameSlots('test',()=>store)}
}
const initial=()=>({profile:{version:1,owned:[],fixed:[],trophies:[],records:{}},ongoing:{}})
test('auto-save verifies writes, retries after a quota failure and never touches manual slots',()=>{
 const a=fixture(),g=game()
 assert.ok(a.write('free',1,g,null))
 const slot=a.read('free',1).raw
 const auto=autoSave('test',initial(),()=>a.store)
 auto.data.ongoing.free=g
 assert.ok(auto.write('free'))
 const first=a.store.getItem('test'),write=a.store.setItem
 a.store.setItem=()=>{throw new DOMException('Full','QuotaExceededError')}
 g.operation.minute++
 assert.equal(auto.write('free'),false)
 assert.equal(auto.error,'full')
 assert.ok(auto.temporary('free'))
 assert.equal(auto.temporary('career'),false)
 assert.equal(a.store.getItem('test'),first)
 // An apparently successful write without a matching read-back must fail.
 a.store.setItem=()=>{}
 assert.equal(auto.write('free'),false)
 assert.equal(auto.error,'disabled')
 a.store.setItem=write
 assert.ok(auto.write())
 assert.equal(auto.temporary('free'),false)
 assert.equal(auto.error,'')
 assert.deepEqual(autoSave('test',initial(),()=>a.store).data.ongoing.free,g)
 assert.equal(a.read('free',1).raw,slot)
})
test('blocked storage can recover, while unreadable and concurrently changed profiles stay intact',()=>{
 const {store}=fixture()
 let enabled=false
 const load=()=>autoSave('test',initial(),()=>{
  if(!enabled)throw new DOMException('Blocked','SecurityError')
  return store
 })
 const pending=load()
 assert.equal(pending.error,'disabled')
 pending.data.ongoing.free=game()
 assert.equal(pending.write('free'),false)
 enabled=true
 assert.ok(pending.write('free'))
 const tab=load()
 tab.data.ongoing.free.operation.minute++
 assert.ok(tab.write('free'))
 const newer=store.getItem('test')
 assert.equal(pending.write('free'),false)
 assert.equal(pending.error,'changed')
 assert.equal(store.getItem('test'),newer)
 enabled=false
 const unseen=load()
 enabled=true
 assert.equal(unseen.write(),false)
 assert.equal(store.getItem('test'),newer)
 for(const raw of ['{','{"profile":{}}']){
  store.setItem('test',raw)
  const damaged=load()
  assert.equal(damaged.error,'invalid')
  assert.equal(damaged.write(),false)
  assert.equal(store.getItem('test'),raw)
 }
})
test('manual slots restore installed equipment, household and an independent advancing meter',()=>{
 const a=fixture(),g=game()
 g.operation.speed=1800 // 108,000 simulated seconds per second
 assert.ok(g.operation.ac>0)
 assert.equal(a.write('free',1,g,null),true)
 const old=structuredClone(g)
 liveMeter({...config(g),...g.settings},g.operation).advance(317)
 assert.equal(a.write('free',2,g,null),true)
 const copy=a.read('free',1).game
 assert.deepEqual(copy,old)
 assert.match(progressLabel(copy),/Tag 2.*kWh/)
 liveMeter({...config(copy),...copy.settings},copy.operation).advance(317)
 assert.deepEqual(copy,g)
 assert.deepEqual(a.read('free',1).game,old)
 assert.deepEqual(a.read('free',2).game,g)
 assert.equal(a.read('career',1).game,undefined)
 const seen=a.read('free',1).raw
 assert.equal(a.write('free',1,g,seen),true)
 assert.equal(a.write('free',1,old,seen),false)
 assert.deepEqual(a.read('free',1).game,g)
})
test('damaged, stale, unavailable and over-quota storage leave good saves untouched',()=>{
 const a=fixture(),g=game()
 assert.equal(a.write('free',1,g,null),true)
 const seen=a.read('free',1).raw
 a.store.setItem('test.slot.free.2','{')
 assert.ok(a.read('free',2).invalid)
 assert.equal(a.write('free',2,g,'{'),false)
 assert.equal(a.store.getItem('test.slot.free.2'),'{')
 assert.equal(a.write('career',1,g,null),false)
 g.operation.stored=NaN
 assert.equal(a.write('free',1,g,seen),false)
 g.operation.stored=0
 a.store.setItem=()=>{throw Error('quota')}
 assert.equal(a.write('free',1,g,seen),false)
 assert.equal(a.read('free',1).raw,seen)
 const denied=gameSlots('test',()=>{throw Error('disabled')})
 assert.equal(denied.read('free',1).invalid,true)
 assert.equal(denied.write('free',1,g,null),false)
 assert.equal(playable({plan:{id:'garden'}},'free'),false)
})
test('a live scenery edit resumes as an edit and retains the original clock',()=>{
 const a=fixture(),g=game()
 Object.assign(g,{phase:'scenery',plotReturn:'operation',liveScenery:{street:false}})
 g.plan.career=true
 assert.equal(a.write('career',3,g,null),true)
 assert.deepEqual(a.read('career',3).game,g)
})
test('new systems resume at a loose plug and retain their installed circuit and meter after commissioning',()=>{
 for(const [dev,count,meter] of [
  ['hmsmix',6,''],['hmsduo',8,''],['solix',8,'Anker SOLIX Smart Meter Gen 2'],
  ['solix4',12,'Anker SOLIX Smart Meter Gen 2'],['eco5',12,'EcoFlow Smart Meter'],
  ['huawei15',40,'Huawei DTSU666-H'],['huawei15b',40,'Huawei DTSU666-H']
 ]){
  const slots=fixture(),plan={...defaultPlan('garden'),count}
  fitQuantity(plan);ensure(plan)
  const cables=Array.from({length:count},(_,i)=>dev.startsWith('hms')?count-i:4-Math.floor(i*4/count))
  plan.design={dev,cables}
  const receipt=quote(plan,dev,{complete:true,dc:Array(count).fill(5),net:4,mppt:cables})
  assert.deepEqual(receipt.items.filter(i=>i.meter).map(i=>i.label),meter?[meter]:[],dev)
  const g={assemblyVersion:3,dev,plan,receipt,phase:'wire',assemblyDevice:true,bench:{phase:6},
   built:plan.layout.map(({model})=>({model,shade:0})),cables:Array(count).fill(null),readyAC:false}
  const prepare=game=>{
   const lead=nextLead(game)
   if(lead?.branch)assert.ok(prepareBranch(game,lead.branch))
   return routeLead(game)
  }
  assert.ok(prepare(g))
  assert.ok(slots.write('free',1,g,null))
  const loaded=slots.read('free',1).game
  assert.equal(nextLead(loaded).loose,true)
  assert.ok(seatLead(loaded,loaded.loosePort))
  while(prepare(loaded))assert.ok(seatLead(loaded,loaded.loosePort))
  assert.equal(loaded.readyAC,true)
  assert.deepEqual(loaded.cables,cables)
  Object.assign(loaded,{phase:'operation',ac:true,checked:true,result:{ok:true,grades:[]}})
  const c=config(loaded)
  loaded.operation=newOperation(c)
  liveMeter(c,loaded.operation).advance(910)
  assert.ok(loaded.operation.ac>0,dev)
  assert.ok(slots.write('free',2,loaded,null))
  const running=slots.read('free',2).game
  assert.deepEqual(config(running),c)
  assert.deepEqual(running.operation,loaded.operation)
  assert.deepEqual(running.cables,cables)
  assert.deepEqual(running.receipt,JSON.parse(JSON.stringify(receipt)))
  assert.equal(nextLead(slots.read('free',1).game).loose,true)
 }
})
