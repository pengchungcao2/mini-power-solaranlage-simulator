import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'
import {gameSlots,playable} from '../src/game-saves.js'
import {readSaveFile,saveFile} from '../src/game-transfer.js'
import {defaultPlan} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {ensureHouseDesign} from '../src/house-design.js'
import {pay,quote} from '../src/purchase.js'

function shipment(){
 const plan={...defaultPlan('garden'),houseType:'duplex',count:2}
 fitQuantity(plan);ensure(plan);ensureHouseDesign(plan)
 const dev='solix',cables=[1,2]
 plan.design={dev,cables}
 const offer=quote(plan,dev,{complete:true,dc:[5,5],net:4,mppt:cables})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,dev,cables,offer})
 assert.ok(receipt)
 return {assemblyVersion:3,plan,phase:'delivery',built:[null,null],cables:[null,null],dev:null,
  receipt,arrival:1,opening:1,openTarget:1,delay:false,pace:1}
}
function fixture(){
 const data=new Map()
 const table=gameSlots('scope',()=>({getItem:key=>data.get(key)??null,setItem:(k,v)=>data.set(k,v)}))
 return {table,data}
}
test('paid deliveries survive a slot and file round trip at each reachable unpacking boundary',async()=>{
 const g=shipment()
 for(const change of [
  {phase:'dispatch',arrival:0,opening:0,openTarget:0},
  {arrival:.5,opening:0,openTarget:0,delay:true,pace:4},
  {opening:0,openTarget:0},{opening:0,openTarget:1},{opening:.25,openTarget:1},
  {opening:1,openTarget:1},{opening:3,openTarget:4},{opening:3.25,openTarget:4},{opening:4,openTarget:4}
 ]){
  const game={...g,...change},{table}=fixture()
  assert.ok(table.write('free',1,game,null))
  const slot=table.read('free',1)
  const copy=await readSaveFile(saveFile('free',slot),'free')
  assert.deepEqual(copy.game,JSON.parse(JSON.stringify(game)))
 }
 // Older paid receipts retain their price, even when the catalog changes.
 const q=g.receipt
 q.pricing='old';q.items[0].cents-=100;q.cents-=100;q.left+=100
 delete g.delay;delete g.pace
 assert.ok(playable(g,'free'))
 assert.ok(playable({plan:g.plan,phase:'layout'},'free'))
})
test('damaged shipment progress, receipts and installed components cannot replace a good save',async()=>{
 const game=shipment(),{table,data}=fixture()
 assert.ok(table.write('free',1,game,null))
 const good=table.read('free',1)
 const exported=JSON.parse(await saveFile('free',good).text())
 const faults=[
  {openTarget:undefined},{assemblyVersion:undefined,openTarget:undefined},{opening:undefined},{opening:2},{opening:-.1},{openTarget:3},
  {openTarget:5,opening:4},{openTarget:1.5},{opening:'1'},{arrival:undefined},{arrival:null},
  {arrival:-1},{arrival:1.01},{arrival:.5},{delay:true},{delay:'false'},{pace:-1},
  {phase:'dispatch'},{phase:'dispatch',arrival:0,opening:0,openTarget:0,delay:true},
  {receipt:null},{dev:'solix'},{readyAC:true},{built:[{model:'joly'},null]},{cables:[1,null]},
  {freightView:5},{freightRow:game.receipt.items.length},{receipt:{...game.receipt,cuts:'bad'}},
  ...[{model:'missing'},{model:'hms'},{items:null},{items:[null]},{items:[]},{checked:false},{left:0},
   {items:game.receipt.items.map(i=>i.group===0?{...i,qty:1}:i)}].map(changes=>({receipt:{...game.receipt,...changes}}))
 ]
 for(const fault of faults){
  const bad={...game,...fault}
  assert.equal(playable(bad,'free'),false,JSON.stringify(fault))
  assert.equal(table.write('free',1,bad,good.raw),false)
  assert.equal(table.read('free',1).raw,good.raw)
  data.set('scope.slot.free.2',JSON.stringify({version:1,saved:12345,game:bad}))
  assert.ok(table.read('free',2).invalid)
  assert.ok(table.overview('free',2).invalid)
  assert.ok((await readSaveFile(new Blob([JSON.stringify({...exported,game:bad})]),'free')).error)
 }
})
test('loaded packages advance from 1 to 3 in the actual delivery loop and can finish',async()=>{
 const {table}=fixture()
 const imported=await readSaveFile(saveFile('free',{game:shipment(),saved:12345}),'free')
 assert.ok(table.write('free',1,imported.game,null))
 const {game:g}=table.read('free',1),noop=()=>{}
 const main=readFileSync(new URL('../src/main.js',import.meta.url),'utf8')
 const tick=main.slice(main.indexOf('function shipTick('),main.indexOf('\n}',main.indexOf('function shipTick('))+2)
 const unbox=main.slice(main.indexOf("case 'unbox':"),main.indexOf("case 'secure':"))
 const state={g,reviewingDelivery:()=>false,render:noop,checkpoint:noop,sound:noop,w:{shipment:noop,recenter:noop}}
 runInNewContext(tick+'\nfunction unbox(){switch("unbox"){'+unbox+'}}',state)
 for(let i=0;i<480;i++){
  if(i===240)assert.deepEqual([g.opening,g.openTarget],[3,3])
  if(i%30===0)state.unbox()
  state.shipTick(1/60)
  assert.ok(playable(g,'free'))
 }
 assert.deepEqual([g.opening,g.openTarget],[4,4])
})
