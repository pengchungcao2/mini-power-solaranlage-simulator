import test from 'node:test'
import assert from 'node:assert/strict'
import {autoSave,gameSlots,slots} from '../src/game-saves.js'
import {maxSaveBytes,saveFile,readSaveFile} from '../src/game-transfer.js'
import {config,defaultPlan,free} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {dayModel} from '../src/energy.js'
import {weatherPreview,visualWeather} from '../src/weather-view.js'
import {weatherTrial} from '../src/weather-scenarios.js'
import {readPeriod} from '../src/operation-today.js'
import {enterHome} from '../src/room-plan.js'
import {ensureHouseDesign} from '../src/house-design.js'
import {quote} from '../src/purchase.js'
import {stringMap} from '../src/wiring.js'

function archive(){
 const map=new Map()
 return gameSlots('local',()=>({getItem:k=>map.get(k)??null,setItem:(k,v)=>map.set(k,v)}))
}
function installed(dev='solix',count=2){
 const plan={...defaultPlan('garden'),houseType:'duplex',count}
 fitQuantity(plan);ensure(plan);ensureHouseDesign(plan)
 plan.houseDesign.levels[1].rooms[0].label="Tom's Zimmer"
 const cables=dev.startsWith('huawei')?stringMap(count,dev).map(s=>s+1):
  Array.from({length:count},(_,i)=>dev.startsWith('hms')?i+1:1+Math.floor(i*Math.min(count,4)/count))
 const receipt=quote(plan,dev,{complete:true,dc:Array(count).fill(5),net:4,mppt:cables})
 const g={assemblyVersion:3,dev,plan,receipt,cables,phase:'operation',ac:true,settings:{mode:'backup',backupReserve:.89},
  built:plan.layout.map(({model})=>({model,shade:0})),result:{ok:true,grades:[]}}
 const c={...config(g),...g.settings}
 const s=g.operation=newOperation(c)
 enterHome(s,plan)
 liveMeter(c,s).advance(2201)
 return g
}
function manual(game){
 const here=archive()
 assert.ok(here.write('free',1,game,null))
 return here.read('free',1)
}

test('one slot travels without profile, preserving household, battery, meter, trends and continued production',async()=>{
 for(const [id,n] of [['solix',2],['solix4',12],['eco5',12],['hmsmix',6],['hmsduo',8],['huawei15b',40],
  ['huawei5map0',12],['huawei6map0b',18],['huawei8map0b2',24],['huawei12map0b3',40]]){
  const source=manual(installed(id,n))
  const file=saveFile('free',source)
  assert.equal(file.type,'application/json')
  assert.deepEqual(Object.keys(JSON.parse(await file.text())).sort(),['format','game','mode','saved','version'])
  const incoming=await readSaveFile(file,'free')
  assert.deepEqual(incoming.game,source.game)
  assert.equal(incoming.saved,source.saved)
  const there=archive()
  assert.equal(there.read('free',2).raw,null)
  assert.ok(there.write('free',2,incoming.game,null))
  const next=there.read('free',2).game
  for(const g of [source.game,next])liveMeter({...config(g),...g.settings},g.operation).advance(960)
  assert.deepEqual(next.operation,source.game.operation)
  assert.equal(there.write('free',2,next,null),false)
  assert.deepEqual(there.read('free',2).game,incoming.game)
 }
})
test('ten named commissioned systems coexist with an old slot and automatic progress',async()=>{
 const values=new Map([['local','original automatic progress']])
 const total=()=>Array.from(values.values()).reduce((size,value)=>size+value.length*2,0)
 const store={
  getItem:key=>values.get(key)??null,
  setItem(key,value){
   if(total()+2*(value.length-(values.get(key)?.length||0))>5*1024*1024)throw new DOMException('Full','QuotaExceededError')
   values.set(key,value)
  }
 }
 const archive=gameSlots('local',()=>store)
 const game=installed('eco5',12)
 const old=JSON.stringify({version:1,saved:12345,game})
 store.setItem('local.slot.free.1',old)
 assert.deepEqual(slots,[1,2,3,4,5,6,7,8,9,10])
 assert.equal(archive.read('free',1).name,'')
 assert.ok(archive.rename('free',1,old,'Altbau'))
 const renamed=archive.read('free',1)
 assert.equal(renamed.saved,12345)
 assert.equal(renamed.name,'Altbau')
 assert.equal(archive.rename('free',1,old,'stale'),false)
 assert.deepEqual(renamed.game,JSON.parse(old).game)
 // Exercise the packed path with a journal whose plain snapshots would
 // together exceed the simulated 5 MiB limit, including the household.
 game.history=Array.from({length:Math.ceil(340000/JSON.stringify(game.plan.layout).length)},()=>game.plan.layout)
 for(let i=2;i<=10;i++){
  game.operation.minute+=1
  assert.ok(archive.write('free',i,game,null,'  Haus '+i+' – "Süd" & West  '))
 }
 assert.equal(values.get('local'),'original automatic progress')
 assert.ok(total()<5*1024*1024)
 assert.equal(archive.read('free',1).raw,renamed.raw)
 for(let i=2;i<=10;i++){
  const entry=archive.read('free',i)
  assert.equal(entry.name,'Haus '+i+' – "Süd" & West')
  assert.deepEqual(entry.game.plan.houseDesign,game.plan.houseDesign)
  assert.deepEqual(entry.game.operation.home,game.operation.home)
  assert.equal(entry.game.operation.minute,game.operation.minute-(10-i))
  assert.equal(entry.game.operation.ac,game.operation.ac)
  assert.deepEqual(entry.game.receipt,JSON.parse(JSON.stringify(game.receipt)))
  assert.equal(entry.game.history.length,game.history.length)
 }
 const last=archive.read('free',10)
 const imported=await readSaveFile(saveFile('free',last),'free')
 assert.equal(imported.name,last.name)
 assert.deepEqual(imported.game,last.game)
 assert.equal(archive.write('free',10,game,null,'no confirmation'),false)
 assert.equal(archive.read('free',10).raw,last.raw)
})
test('a late tenth slot keeps the measured trial but restores the actual sky and can be renamed at quota',async()=>{
 const values=new Map()
 let quota=5*1024*1024
 const size=()=>Array.from(values).reduce((n,[k,v])=>n+2*(k.length+v.length),0)
 const store={getItem:k=>values.get(k)??null,setItem(k,v){
  if(size()+2*(v.length-(values.get(k)?.length??-k.length))>quota)throw new DOMException('Full','QuotaExceededError')
  values.set(k,v)
 }}
 const game=installed('solix4',12),s=game.operation,c={...config(game),...game.settings}
 const auto=autoSave('local',{profile:free(),ongoing:{free:game}},()=>store)
 const archive=gameSlots('local',()=>store),meter=liveMeter(c,s,game.receipt.cents)
 const view=weatherPreview()
 for(const i of slots){
  meter.advance(110*1440)
  if(i===10){
   view.controls(game,'monitor')
   assert.ok(view.change('view-snow')&&view.change('view-test'))
   meter.advance(20)
   s.view='list' // Lacks outdoor weather controls on the first frame after restore.
  }
  assert.ok(auto.write('free'))
  assert.ok(archive.write('free',i,game,null,'Haus '+i))
 }
 assert.equal(s.days,1101)
 assert.equal(s.solarHistory.length,30)
 assert.equal(s.events.length,12)
 assert.ok(weatherTrial(s))
 const last=archive.read('free',10),untouched=new Map(values)
 untouched.delete('local.slot.free.10')
 quota=size()
 assert.ok(archive.rename('free',10,last.raw,'Haus 10 mit Speicher'))
 assert.ok(size()<quota)
 const renamed=archive.read('free',10)
 assert.equal(renamed.saved,last.saved)
 assert.equal(renamed.name,'Haus 10 mit Speicher')
 assert.deepEqual(renamed.game,last.game)
 for(const [key,value] of untouched)assert.equal(values.get(key),value)
 const file=await readSaveFile(saveFile('free',renamed),'free')
 const resumed=autoSave('local',{},()=>store).data.ongoing.free
 for(const restored of [resumed,renamed.game,file.game]){
  assert.deepEqual(restored.operation,s)
  assert.equal(weatherTrial(restored.operation),undefined)
  assert.deepEqual(view.read(restored.operation,c.city),visualWeather(restored.operation,'auto',c.city))
  // Twelve modules can hit the same AC ceiling under both skies.
  // Check the restored curve before clipping against the dated reference.
  const normal=liveMeter(c,restored.operation).read().sample
  assert.deepEqual(normal,dayModel(c,s.month,s.date).at(s.minute))
  assert.notDeepEqual(normal.panels,meter.read().sample.panels)
 }
 // Even the compact form cannot fit into a completely full store.
 quota=size()
 assert.equal(archive.rename('free',10,renamed.raw,'Haus 10 mit Speicher im Obergeschoss'),false)
 assert.equal(archive.read('free',10).raw,renamed.raw)
})
test('a pre-chart save keeps lifetime totals and begins a partial day at the first new minute',async()=>{
 const old=installed()
 delete old.operation.solarDay
 delete old.operation.solarHistory
 const {game}=await readSaveFile(saveFile('free',manual(old)),'free')
 const s=game.operation
 assert.equal(s.ac,old.operation.ac)
 assert.equal(readPeriod(s,7).measured,false)
 liveMeter({...config(game),...game.settings},s).advance(810)
 const week=readPeriod(s,7)
 assert.ok(week.partial&&week.days===2)
 assert.equal(week.history.at(-2).from,old.operation.minute)
 assert.ok(Math.abs(week.ac-(s.ac-old.operation.ac))<1e-8)
})
test('a live project can be backed up without access to browser storage or a manual slot',async()=>{
 const game=installed()
 game.dragStart=()=>{}
 game.refreshEditor=()=>{}
 const file=saveFile('free',{game,saved:Date.now()})
 const restored=await readSaveFile(file,'free')
 assert.deepEqual(restored.game,JSON.parse(JSON.stringify(game)))
})
test('malformed, oversized, foreign-mode and unsafe files are rejected before restore',async()=>{
 const file=saveFile('free',manual(installed()))
 const raw=await file.text()
 assert.match((await readSaveFile(file,'career')).error,/Freies Spiel/)
 for(const text of ['{','null',raw.replace('solarwerk.slot','other'),raw.replace('"version":1','"version":2'),
  raw.replace('garden','bogus'),raw.replace('garden','<tag>'),'{"__proto__":{},'+raw.slice(1),
  raw.replace('"day":0','"day":1e999')]){
  assert.notEqual(text,raw)
  assert.ok((await readSaveFile(new Blob([text]),'free')).error)
 }
 const huge={size:maxSaveBytes+1,arrayBuffer:()=>assert.fail('read oversized file')}
 assert.match((await readSaveFile(huge,'free')).error,/1 MiB/)
})
