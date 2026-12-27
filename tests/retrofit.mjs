import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config,device} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,retrofitSpent,retrofitBudget,
 retrofitCapacity,retrofitPacks,retrofitParallel,retrofitTowers,retrofitShipping,
 retrofitChoices,previewRetrofit,swapQuote,persistSwap} from '../src/retrofit.js'
import {installedDevice} from '../src/retrofit-layout.js'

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
const reload=g=>JSON.parse(JSON.stringify(g))
const option=(g,id)=>retrofitOptions(g).find(q=>q.id===id)
function install(g,id){
 assert.equal(retrofitOrder(g,id),true,id)
 const o=g.retrofit.order
 for(let i=0;i<15&&g.retrofit.order;i++)assert.equal(retrofitStep(g,o.phase,o.connected),true,o.phase)
 assert.equal(o.phase,'done')
 assert.ok(restoreRetrofit(g))
 return o
}
function balanced(s){
 const delta=s.ac+s.grid+s.initialStored-s.stored-s.feed-s.loss-s.load+s.shortfall
 assert.ok(Math.abs(delta)<1e-8,'meter imbalance '+delta)
}

test('HMS credit uses only the paid inverter line and each order is booked exactly once',()=>{
 let g=project('hms4',4)
 g.receipt.items.push({group:2,label:'Smart Meter',qty:1,price:0,cents:0,meter:true})
 const item=g.receipt.items.find(x=>x.group===2)
 // Earlier customer paid a different price for this specific inverter.
 item.cents+=200;item.price+=2;g.receipt.cents+=200;g.receipt.left-=200
 const receipt=structuredClone(g.receipt),previous=g.cables.slice()
 const q=option(g,'swap-solix')
 assert.equal(q.original,23100)
 assert.equal(q.credit,11550)
 assert.equal(q.cents,94900-11550)
 assert.equal(q.left,receipt.left-q.cents)
 assert.equal(option(g,'swap-hiAC'),undefined)
 assert.equal(retrofitOrder(g,q.id),true)
 assert.equal(retrofitOrder(g,q.id),false)
 const meter=liveMeter(config(g),g.operation)
 meter.advance(500)
 assert.equal(g.operation.minute,0)
 const phases=['unread','delivery','collect','approach','unpack','isolate','disconnect','remove','place','connect','connect','connect','connect','grid','test']
 for(const phase of phases){
  g.retrofit.order.progress=.55
  g=reload(g)
  assert.equal(restoreRetrofit(g),true)
  const o=g.retrofit.order
  assert.equal(o.phase,phase);assert.equal(o.progress,.55)
  assert.equal(g.dev,'hms4');assert.equal(config(g).kwh,0)
  assert.equal(retrofitBudget(g),q.left)
  assert.equal(retrofitSpent(g),receipt.cents+q.cents)
  assert.deepEqual(retrofitOptions(g),[])
  if(phase!=='test')assert.equal(retrofitStep(g,'test'),false)
  const i=o.connected
  assert.equal(retrofitStep(g,phase,i),true)
  assert.equal(retrofitStep(g,phase,i),false,'duplicate step '+phase)
 }
 assert.equal(g.dev,'solix')
 assert.equal(config(g).kwh,2.688)
 assert.equal(g.operation.stored,0)
 assert.deepEqual(g.receipt,receipt)
 assert.deepEqual(g.cables,previous)
 assert.equal(g.retrofit.history[0].before.dev,'hms4')
 assert.equal(retrofitBudget(g),q.left)
 assert.ok(retrofitOptions(g).every(o=>!o.credit&&o.kind!=='swap'))
})

test('all storage is accessible without workshop coins and charged to the project budget',()=>{
 const g=project()
 const before=retrofitBudget(g),price=option(g,'swap-eco5').cents
 assert.ok(price>0)
 assert.equal(option(g,'swap-solix').ok,true)
 assert.equal(option(project('hiAC'),'pack-hb4020s').ok,true)
 assert.equal(option(g,'swap-eco').ok,true)
 assert.equal(retrofitOrder(g,'swap-eco5'),true)
 assert.equal(retrofitBudget(g),before-price)
 assert.equal(restoreRetrofit(g),true)
 assert.equal(retrofitStep(g,'unread'),true)
})

test('insufficient budget, incomplete installation, outside operation and service faults block purchases',()=>{
 const g=project('hms',2,800)
 assert.equal(option(g,'swap-solix').ok,false)
 assert.equal(retrofitOrder(g,'swap-solix'),false)
 assert.equal(g.retrofit,undefined)
 for(const patch of [{phase:'summary'},{demo:true},{trial:true},{planning:true},{receipt:null},
  {operation:null},{checked:false},{ac:false},{cables:[1,1]},{built:[null,null]},{dev:'hms4'}]){
  assert.deepEqual(retrofitOptions({...project(),...patch}),[])
 }
 const failed=project()
 failed.operation.fault='outage'
 assert.deepEqual(retrofitOptions(failed),[])
 assert.ok(restoreRetrofit(failed))
 assert.equal(option(project('solix',1),'parallel-solix4').ok,false)
})

test('same-family expansion counts, dedicated hubs and shipment thresholds',()=>{
 assert.equal(retrofitShipping(39.999),'parcel')
 assert.equal(retrofitShipping(40),'pallet')
 for(const [id,pack,max,wh] of [['solix','bp2700',5,2688],['solix4','bp5000',5,5024],
  ['zen','ab2000l',5,1920],['hiAC','hb4020s',3,4020],['hiX','hb4020s',3,4020],['eco5','stream5000',2,5024]]){
  const g=project(id),base=Math.round(device(id).kwh*1000),stored=g.operation.stored
  assert.equal(retrofitOrder(g,'pack-invalid'),false)
  assert.equal(retrofitOrder(g,'swap-solix'),false)
  for(let n=1;n<=max;n++){
   const o=install(g,'pack-'+pack)
   assert.equal(o.wh,base+n*wh)
   assert.equal(o.credit,0)
   assert.equal(g.operation.stored,stored)
   assert.equal(retrofitPacks(g),n)
   assert.equal(retrofitCapacity(g),o.wh/1000)
   assert.ok(retrofitOptions(g).every(x=>!x.pack||x.pack===pack))
  }
  assert.equal(retrofitOrder(g,'pack-'+pack),false)
 }
 for(const [id,second,hub,price,kg] of [['solix','solix','dock',123290,33],['solix','solix4','dock',188290,55],
  ['solix4','solix','dock',123290,33],['solix4','solix4','dock',188290,55],
  ['eco','eco','cable',78890,27],['eco5','eco5','gateway',179800,51]]){
  const g=project(id,4),before=g.operation.stored
  const o=install(g,'parallel-'+second)
  assert.equal(retrofitParallel(g).hub,hub)
  assert.equal(o.price,price)
  assert.equal(o.kg,kg)
  assert.equal(o.ship,kg<40?'parcel':'pallet')
  assert.equal(o.parts[1].ship,'parcel')
  assert.equal(g.dev,id)
  assert.deepEqual(o.hosts,[0,1,0,1])
  assert.equal(config(g).watts,800)
  assert.equal(g.operation.stored,before)
  const third=retrofitOptions(g).filter(x=>x.kind==='parallel')
  assert.equal(third.length,hub==='cable'?0:hub==='dock'?2:1)
  assert.ok(third.every(x=>x.ok&&x.hub===hub&&x.tower===2&&x.parts.length===1))
 }
 assert.equal(retrofitOrder(project('eco'),'parallel-eco5'),false)
 assert.equal(retrofitOrder(project('eco5'),'parallel-eco'),false)
})

test('one hub for three heads, independent stacks, unchanged panel count and AC limit',()=>{
 for(const [model,pack,max,headCents,packCents,hubCents,full] of [
  ['solix','bp2700',5,94900,60800,28390,48.384],
  ['solix4','bp5000',5,159900,97900,28390,90.432],
  ['eco5','stream5000',2,139900,119900,39900,45.216]
 ]){
  const g=project('hms4',4),invoice=structuredClone(g.receipt)
  const credit=Math.floor(invoice.items.find(x=>x.group===2&&!x.meter).cents/2)
  install(g,'swap-'+model)
  install(g,'parallel-'+model)
  install(g,'pack-'+pack+'-2')
  assert.equal(retrofitPacks(g,0),0)
  assert.equal(retrofitPacks(g,1),1)
  assert.equal(retrofitOrder(g,'pack-'+pack+'-3'),false)
  const order=install(g,'parallel-'+model+'-3')
  assert.equal(order.price,headCents)
  assert.equal(order.parts.length,1)
  assert.equal(order.connections,3)
  assert.deepEqual(retrofitParallel(g).hosts,[0,1,2,0])
  assert.equal(retrofitOrder(g,'parallel-'+model+'-4'),false)
  for(const [tower,suffix] of [[2,'-3'],[0,''],[1,'-2']]){
   for(let i=retrofitPacks(g,tower);i<max;i++){
    const o=install(g,'pack-'+pack+suffix)
    assert.equal(o.tower,tower)
    assert.equal(retrofitPacks(g,tower),i+1)
   }
   assert.equal(retrofitOrder(g,'pack-'+pack+suffix),false)
  }
  assert.equal(g.retrofit.history.length,3+3*max)
  assert.ok(restoreRetrofit(reload(g)))
  assert.deepEqual(retrofitOptions(g).map(q=>q.kind),Array(8).fill('panel'))
  assert.equal(retrofitPacks(g),3*max)
  assert.deepEqual(retrofitTowers(g),[0,1,2].map(tower=>({tower,dev:model,pack,packs:max,wh:Math.round(full*1000/3)})))
  const c=config(g)
  assert.equal(c.kwh,full)
  assert.equal(c.watts,800)
  assert.equal(c.panels.length,4)
  assert.equal(c.model,[device(model).name,device(model).short,device(model).short].join(' + '))
  assert.deepEqual(g.receipt,invoice)
  assert.equal(retrofitBudget(g),invoice.left+credit-3*headCents-hubCents-3*max*packCents)
  assert.equal(g.operation.stored,0)
  liveMeter(c,g.operation).advance(1440*3)
  balanced(g.operation)
 }
})

test('one multi-pack invoice reserves the whole load and survives every saved step',()=>{
 for(const [model,pack,limit,weight] of [['solix','bp2700',5,27],['solix4','bp5000',5,46],
  ['zen','ab2000l',5,21],['eco5','stream5000',2,44],['hiAC','hb4020s',3,40],['hiX','hb4020s',3,40]]){
  let g=project(model)
  const start=retrofitBudget(g),base=retrofitCapacity(g),id='pack-'+pack
  const [type]=retrofitChoices(g,option(g,id))
  assert.equal(type.max,limit)
  g.retrofitCart={id,quantity:limit}
  const q=option(g,id)
  assert.equal(q.quantity,limit)
  assert.equal(q.parts.length,limit)
  assert.equal(q.price,limit*type.price)
  assert.equal(q.kg,limit*weight)
  assert.equal(q.ship,'pallet')
  const before=structuredClone(g),next=previewRetrofit(g,q)
  assert.deepEqual(g,before)
  assert.ok(next&&restoreRetrofit(next))
  assert.equal(persistSwap(g).retrofitCart,undefined)
  assert.ok(retrofitOrder(g,id,q))
  assert.equal(g.retrofitCart,undefined)
  for(let i=0;i<10&&g.retrofit.order;i++){
   g=reload(g)
   assert.ok(restoreRetrofit(g))
   assert.equal(retrofitCapacity(g),base)
   assert.equal(retrofitBudget(g),start-limit*type.price)
   const o=g.retrofit.order
   assert.ok(retrofitStep(g,o.phase,o.connected))
  }
  assert.equal(retrofitPacks(g),limit)
  assert.equal(retrofitCapacity(g),Math.round(base*1000+limit*type.wh)/1000)
  assert.equal(installedDevice(g).rig.first.packCount,limit)
  assert.deepEqual(retrofitTowers(g),retrofitTowers(next))
  assert.deepEqual(reload(g.retrofit),reload(next.retrofit))
  assert.deepEqual(retrofitChoices(g,q),[])
  assert.equal(option(g,id),undefined)
  assert.ok(restoreRetrofit(reload(g)))
 }
})

test('swap and hub orders carry their own packs and charge one hub for three stacks',()=>{
 for(const [first,second,pack,n,hub] of [['solix','solix4','bp5000',3,'dock'],['eco5','eco5','stream5000',2,'gateway']]){
  let g=project('hms4',4)
  g.loc=2 // Ground pad. The full stack does not fit under the window.
  const start=retrofitBudget(g),stored=g.operation.stored
  let paid=0
  for(let t=0;t<3;t++){
   const dev=t?second:first,id=t?'parallel-'+dev+(t===2?'-3':''):'swap-'+dev
   const alone=option(g,id),type=retrofitChoices(g,alone).find(b=>b.id===pack)
   g.retrofitCart={id,extraPack:pack,extraPacks:n}
   const q=t?option(g,id):swapQuote(g,dev)
   assert.ok(q?.ok,q?.reason)
   assert.equal(q.hub,t?hub:null)
   assert.equal(q.parts.length,n+(t===1?2:1))
   assert.equal(q.parts.filter(p=>p.pack===pack).length,n)
   assert.equal(q.kg,q.parts.reduce((s,p)=>s+p.kg,0))
   assert.equal(q.cents,alone.cents+n*type.price)
   assert.equal(q.credit,t?0:Math.floor(q.original/2))
   assert.equal(retrofitOrder(g,id,alone),false,'stale quote rejected')
   const preview=previewRetrofit(g,q)
   assert.ok(preview&&restoreRetrofit(preview))
   const committed=install(g,id)
   assert.equal(committed.cents,q.cents)
   paid+=q.cents
   g=reload(g)
   assert.ok(restoreRetrofit(g))
   assert.deepEqual(retrofitTowers(g),retrofitTowers(preview))
   assert.equal(config(g).kwh,q.wh/1000)
   assert.equal(retrofitBudget(g),start-paid)
   assert.equal(g.operation.stored,stored)
   assert.equal(retrofitPacks(g,t),n)
   assert.equal(retrofitPacks(g),(t+1)*n)
   assert.equal(installedDevice(g).rig.towers[t].packCount,n)
  }
 }
})

test('remaining stack limit, incompatible chemistry, stale prices and damaged quantities fail closed',()=>{
 const g=project('solix',4),id='pack-bp2700'
 g.retrofitCart={id,quantity:3}
 install(g,id)
 const [rest]=retrofitChoices(g,option(g,id))
 assert.equal(rest.max,2)
 assert.equal(option(g,'pack-bp5000'),undefined)
 for(const quantity of [0,-1,.3,3,2000,'2']){
  g.retrofitCart={id,quantity}
  assert.equal(retrofitOrder(g,id),false)
 }
 g.retrofitCart={id:'parallel-solix',extraPack:'stream5000',extraPacks:1}
 assert.equal(retrofitOrder(g,'parallel-solix'),false)
 g.retrofitCart={id,quantity:2}
 const q=option(g,id)
 g.receipt.start-=q.left+1;g.receipt.left-=q.left+1
 g.retrofit.history[0].left-=q.left+1
 assert.equal(option(g,id).left,-1)
 assert.equal(retrofitOrder(g,id),false)
 assert.equal(previewRetrofit(g,q),null)
 for(const corrupt of [o=>o.quantity=4,o=>o.parts[0].pack='bp5000',o=>o.extraPack='bp2700',
   o=>o.extraPacks=1,o=>o.parts.pop(),o=>o.cents--]){
  const broken=reload(g)
  corrupt(broken.retrofit.history[0])
  assert.equal(restoreRetrofit(broken),false)
  assert.equal(retrofitPacks(broken),0)
 }
})

test('old paid saves resume on their original tower, then permit a mixed third head and packs',()=>{
 let g=project('solix',3)
 install(g,'pack-bp2700')
 assert.ok(retrofitOrder(g,'parallel-solix4'))
 delete g.retrofit.history[0].tower
 delete g.retrofit.order.tower
 const paid=retrofitSpent(g)
 g=reload(g)
 assert.ok(restoreRetrofit(g))
 while(g.retrofit.order)assert.ok(retrofitStep(g,g.retrofit.order.phase,g.retrofit.order.connected))
 assert.equal(retrofitSpent(g),paid)
 const second=install(g,'pack-bp5000-2')
 assert.equal(second.dev,'solix4')
 assert.equal(second.from,'solix4')
 assert.equal(option(g,'pack-bp2700-2'),undefined)
 assert.equal(option(g,'pack-bp5000'),undefined)
 assert.ok(retrofitOrder(g,'parallel-solix-3'))
 const reserved=retrofitBudget(g)
 while(g.retrofit.order){
  g=reload(g)
  assert.ok(restoreRetrofit(g))
  assert.equal(retrofitBudget(g),reserved)
  assert.equal(retrofitTowers(g).length,2)
  assert.equal(retrofitCapacity(g),15.424)
  assert.deepEqual(retrofitParallel(g).hosts,[0,1,0])
  const o=g.retrofit.order
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
 assert.equal(retrofitBudget(g),reserved)
 assert.deepEqual(retrofitParallel(g).hosts,[0,1,2])
 install(g,'pack-bp5000-3')
 assert.deepEqual(retrofitTowers(g),[
  {dev:'solix',tower:0,pack:'bp2700',packs:1,wh:5376},
  {dev:'solix4',tower:1,pack:'bp5000',packs:1,wh:10048},
  {dev:'solix',tower:2,pack:'bp5000',packs:1,wh:7712}
 ])
 assert.equal(retrofitCapacity(g),23.136)
})

test('third head respects available panels, hardware family and exact remaining budget',()=>{
 const pair=project('eco5',2)
 install(pair,'parallel-eco5')
 assert.equal(option(pair,'parallel-eco5-3').ok,false)
 assert.equal(retrofitOrder(pair,'parallel-eco5-3'),false)
 assert.ok(option(pair,'pack-stream5000-2').ok)
 const g=project('solix',3)
 g.receipt.start=g.receipt.cents+123290+159900-1
 g.receipt.left=g.receipt.start-g.receipt.cents
 const exact=reload(g)
 exact.receipt.start++;exact.receipt.left++
 install(g,'parallel-solix')
 assert.equal(retrofitOrder(g,'parallel-eco5-3'),false)
 assert.equal(retrofitOrder(g,'parallel-solix4-3'),false)
 assert.equal(retrofitBudget(g),159899)
 assert.ok(option(g,'parallel-solix-3').ok)
 install(exact,'parallel-solix')
 install(exact,'parallel-solix4-3')
 assert.equal(retrofitBudget(exact),0)
 assert.ok(retrofitOptions(exact).every(q=>['panel','pack'].includes(q.kind)&&!q.ok))
})

test('tampered tower, connection assignments or extra hub invalidate only the damaged suffix',()=>{
 const g=project('eco5',4)
 install(g,'parallel-eco5')
 for(const id of ['pack-stream5000','pack-stream5000-2'])for(let i=0;i<2;i++)install(g,id)
 install(g,'parallel-eco5-3')
 install(g,'pack-stream5000-3')
 install(g,'pack-stream5000-3')
 for(const mutate of [
  r=>{r[7].tower=1},r=>{delete r[7].tower},r=>{r[5].hosts[2]=0},
  r=>{r[5].parts.push(r[0].parts[1])},r=>{r[5].hub='dock'}
 ]){
  const broken=reload(g)
  mutate(broken.retrofit.history)
  assert.equal(restoreRetrofit(broken),false)
  const n=broken.retrofit.history.length
  assert.ok(n===7||n===5)
  assert.deepEqual(broken.retrofit.history,g.retrofit.history.slice(0,n))
  assert.equal(retrofitBudget(broken),g.retrofit.history[n-1].left)
  assert.deepEqual(retrofitOptions(broken),[])
  const saved=reload(broken)
  saved.retrofit.history.push({kind:'pack',tower:99})
  assert.equal(restoreRetrofit(saved),false)
  assert.deepEqual(saved.retrofit,broken.retrofit)
  assert.deepEqual(retrofitTowers(saved),retrofitTowers(broken))
 }
})

test('energy balances across a swap, battery, mixed dock, further battery and reload',()=>{
 let g=project('hms4',4),paid=g.receipt.cents
 const advance=n=>{
  liveMeter(config(g),g.operation).advance(n)
  balanced(g.operation)
 }
 advance(640)
 const upgrade=(id,total)=>{
  const before=structuredClone(g.operation)
  const o=install(g,id)
  paid+=o.cents
  assert.deepEqual(g.operation,before)
  assert.equal(retrofitSpent(g),paid)
  assert.equal(retrofitBudget(g),g.receipt.start-paid)
  g=reload(g)
  assert.ok(restoreRetrofit(g))
  assert.equal(config(g).kwh,total)
  balanced(g.operation)
 }
 upgrade('swap-solix',2.688)
 advance(280)
 assert.ok(g.operation.stored>0)
 upgrade('pack-bp5000',7.712)
 upgrade('parallel-solix4',12.736)
 upgrade('pack-bp5000',17.760)
 advance(1440*8)
 assert.ok(g.operation.stored>2.688,'meter can actually use the expanded capacity')
 assert.equal(retrofitPacks(g),2)
 assert.equal(retrofitParallel(g).dev,'solix4')
})

test('altered price, capacity, phase or saved transaction cannot be redeemed',()=>{
 const g=project()
 assert.ok(retrofitOrder(g,'swap-solix'))
 for(const patch of [{cents:1},{wh:99099},{phase:'test'},{credit:0},{from:'hms4'},{id:'swap-hiAC'}]){
  const broken=reload(g)
  Object.assign(broken.retrofit.order,patch)
  assert.equal(retrofitStep(broken,broken.retrofit.order.phase),false)
  assert.equal(restoreRetrofit(broken),false)
  assert.equal(restoreRetrofit(broken),false)
  assert.equal(broken.dev,'hms')
  assert.deepEqual(retrofitOptions(broken),[])
  assert.ok(broken.retrofit.damaged)
 }
})

test('a damaged pending order leaves a commissioned battery and historic meter intact',()=>{
 const g=project('solix')
 const initial=g.operation.stored
 liveMeter(config(g),g.operation).advance(750)
 delete g.operation.initialStored
 install(g,'pack-bp2700')
 const left=retrofitBudget(g),stored=g.operation.stored
 assert.equal(retrofitOrder(g,'parallel-solix4'),true)
 g.retrofit.order.parts[1].price=0
 assert.equal(restoreRetrofit(g),false)
 assert.equal(retrofitBudget(g),left)
 assert.equal(retrofitCapacity(g),5.376)
 assert.equal(g.operation.stored,stored)
 assert.deepEqual(retrofitOptions(g),[])
 liveMeter(config(g),g.operation).advance(180)
 assert.ok(Math.abs(g.operation.initialStored-initial)<1e-8)
 balanced(g.operation)
})
