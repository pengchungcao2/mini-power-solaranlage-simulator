import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config,mod,legacyRig,initialHubs} from '../src/rules.js'
import {ensure,problems} from '../src/layout.js'
import {setHouse} from '../src/house-types.js'
import {shellMetrics} from '../src/surfaces.js'
import {installedDevice} from '../src/retrofit-layout.js'
import {maxTerminals} from '../src/solarbank-max.js'
import {sceneryFaces,objectAnchor} from '../src/parcel.js'
import {quote,pay,cablePlan,branchStock,branchNeeds} from '../src/purchase.js'
import {retrofitInputs,bankGroups,validBankGroups} from '../src/retrofit-towers.js'
import {stringMap} from '../src/wiring.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {beginScenery,finishScenery} from '../src/live-scenery.js'
import {retrofitOptions,retrofitOrder,retrofitStep,restoreRetrofit,retrofitBudget,
 startPanelPlan,panelQuote,movePanel,retrofitSites,retrofitSurface,tigoQuote,tigoOrder,previewRetrofit,
 retrofitCapacity,retrofitParallel,retrofitTowers} from '../src/retrofit.js'
import {fromGame} from '../src/lab-project.js'
import {tigoCard,tigoAction} from '../src/tigo-ui.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}

const reload=g=>JSON.parse(JSON.stringify(g))
const panel=g=>retrofitOptions(g).find(q=>q.kind==='panel')
function project(dev='hms',site='garden',count=1,change=()=>{}){
 const plan={...defaultPlan(site),count}
 ensure(plan)
 change(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
 offer.checked=true
 const cables=dev==='sbmax'?stringMap(count,dev).map(s=>[3,1,2][s]):plan.layout.map((_,i)=>count-i)
 const receipt=pay({phase:'order',planning:true,plan,offer,dev,...(dev==='sbmax'?{cables}:{})})
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables}
 g.operation=newOperation({...config(g),weather:'clear'})
 return g
}
function order(g,id){
 if(id.startsWith('panel-')&&!g.retrofitPlan)startPanelPlan(g,g.plan.id,Number(id.split('-')[2]??1))
 return retrofitOrder(g,id)
}
function install(g,id){
 assert.ok(order(g,id),id+' '+(panelQuote(g)?.reason??''))
 const o=g.retrofit.order
 for(let i=0;i<15&&g.retrofit.order;i++)assert.ok(retrofitStep(g,o.phase,o.connected))
 assert.equal(o.phase,'done')
 assert.ok(restoreRetrofit(reload(g)))
 return o
}

test('a reserved area blocks a cross-site roof upgrade before payment and persists after commissioning',()=>{
 const g=project('hms','garden')
 const f=sceneryFaces(g.plan).roof
 g.plan.scenery=[objectAnchor(g.plan,f,{kind:'zone',w:1.55,d:1.19,variant:0},0,0)]
 const snapshot=structuredClone(g.plan.scenery)
 startPanelPlan(g,'pitch',1)
 const auto=panelQuote(g)
 assert.ok(auto.ok,auto.reason)
 assert.ok(movePanel(g,0,0,0))
 assert.match(panelQuote(g).reason,/Sperrfläche/)
 assert.equal(order(g,auto.id),false)
 startPanelPlan(g,'pitch',1)
 install(g,auto.id)
 const loaded=reload(g)
 assert.ok(restoreRetrofit(loaded))
 assert.deepEqual(loaded.plan.scenery,snapshot)
 assert.equal(loaded.plan.layout[1].site,'pitch')
 assert.ok(beginScenery(loaded))
 loaded.phase='scenery'
 assert.ok(finishScenery(loaded,true))
 assert.deepEqual(loaded.plan.scenery,snapshot)
})

test('one pallet adds only one DC branch after test, including reload at every step',()=>{
 let g=project()
 const before=reload(g)
 const o=panel(g)
 assert.deepEqual(g,before)
 assert.equal(o.id,'panel-joly')
 assert.equal(o.ship,'pallet')
 assert.equal(o.kg,65)
 assert.ok(o.metres>0&&o.metres<10)
 assert.deepEqual(o.parts.map(p=>p.price),[9900,2990+4*500,3490+2*279])
 assert.equal(o.cents,18938)
 assert.equal(o.totalWp,1000)
 assert.equal(o.port,2)
 liveMeter(config(g),g.operation).advance(620)
 const counters=reload(g.operation)
 assert.ok(order(g,o.id))
 assert.equal(retrofitOrder(g,o.id),false)
 const left=before.receipt.left-o.cents
 for(const phase of ['unread','delivery','unpack','isolate','place','connect','test']){
  g=reload(g)
  assert.ok(restoreRetrofit(g))
  assert.equal(g.retrofit.order.phase,phase)
  assert.equal(retrofitBudget(g),left)
  assert.deepEqual(g.plan,before.plan)
  assert.deepEqual(g.built,before.built)
  assert.deepEqual(g.cables,before.cables)
  assert.equal(config(g).panels.length,1)
  liveMeter(config(g),g.operation).advance(60)
  assert.deepEqual(g.operation,{...counters,retrofitting:true})
  assert.ok(retrofitStep(g,phase,g.retrofit.order.connected))
  assert.equal(retrofitStep(g,phase),false)
 }
 assert.deepEqual(g.operation,counters)
 assert.deepEqual(g.receipt,before.receipt)
 assert.equal(g.plan.count,2)
 assert.deepEqual(g.plan.layout[0],before.plan.layout[0])
 assert.deepEqual(g.cables,[1,2])
 assert.deepEqual(g.bends[1],[])
 assert.equal(g.tracks[1],null)
 assert.equal(problems(g.plan).bad.size,0)
 assert.equal(retrofitBudget(g),left)
 assert.equal(retrofitCapacity(g),0)
 assert.equal(config(g).watts,800)
 const ref=reload(counters)
 liveMeter(config(before),ref).advance(160)
 liveMeter(config(g),g.operation).advance(160)
 assert.ok(g.operation.ac>ref.ac)
 assert.ok(g.operation.ac-counters.ac<=.8*160/60+1e-8)
})

test('old HMS panel count, trade credit and wiring survive an alternating panel and storage history',()=>{
 const g=project(),first=g.receipt.left
 install(g,'panel-joly')
 assert.equal(panel(g).port,null)
 assert.equal(retrofitOrder(g,'panel-joly'),false)
 const swap=install(g,'swap-solix')
 assert.equal(swap.connections,2)
 assert.equal(swap.credit,6950)
 install(g,'panel-joly')
 install(g,'pack-bp2700')
 install(g,'panel-joly')
 assert.equal(retrofitBudget(g),first-3*18938-87950-60800)
 assert.deepEqual(g.cables,[1,2,3,4])
 assert.equal(panel(g).bankGroups,true)
 assert.equal(retrofitOrder(g,'panel-joly'),false)
 assert.equal(config(g).panels.reduce((s,p)=>s+p.wp,0),2000)
 assert.equal(retrofitCapacity(g),5.376)
 assert.ok(restoreRetrofit(reload(g)))
})

test('the last installed model, physical space, mounting system and cable length determine the offer',()=>{
 for(const [site,kit] of [['wall',4200],['balcony',2990],['fence',1500],['flat',4990],['pitch',4990],['garden',4990]]){
  const g=project('hms',site,1,p=>{p.width=8})
  const o=panel(g)
  assert.equal(o.ok,true,site+' '+o.reason)
  assert.equal(o.parts[1].price,kit)
  assert.equal(o.parts[2].price,558+(o.metres<=10?3490:o.metres<=15?4990:6490))
  assert.equal(o.model,site==='fence'?'flex':'joly')
  install(g,o.id)
  assert.equal(problems(g.plan).bad.size,0)
  assert.equal(g.plan.width,8)
  if(site==='pitch')assert.equal(g.railReady[1],true)
 }
 const mixed=project('hiAC','garden',2,p=>{p.layout[1].model='aiko'})
 mixed.cables=[4,1]
 const o=panel(mixed)
 assert.equal(o.model,'aiko')
 assert.equal(o.wp,480)
 assert.equal(o.totalWp,1460)
 assert.equal(o.port,2)
 assert.equal(o.parts[0].price,11900)
 assert.equal(retrofitOrder(mixed,'panel-ulica'),false)
 install(mixed,o.id)
 assert.deepEqual(mixed.cables,[4,1,2])
 assert.equal(mixed.dev,'hiAC')
 assert.deepEqual(mixed.built.map(x=>mod(x.model).wp),[500,480,480])
})

test('no moving an existing panel, inventing roof space or spending a cent over budget',()=>{
 const tiny=project('hms','garden',1,p=>{p.width=2;p.depth=1.2})
 const old=reload(tiny)
 assert.equal(panel(tiny).u,null)
 assert.match(panel(tiny).reason,/Platz/)
 assert.equal(retrofitOrder(tiny,'panel-joly'),false)
 assert.deepEqual(tiny,old)
 const low=project()
 low.receipt.left=18937
 low.receipt.start=low.receipt.left+low.receipt.cents
 assert.equal(panel(low).ok,false)
 assert.match(panel(low).reason,/Restbudget/)
 assert.equal(retrofitOrder(low,'panel-joly'),false)
 low.receipt.left++;low.receipt.start++
 install(low,'panel-joly')
 assert.equal(retrofitBudget(low),0)
})

test('extra PV on a shared hub keeps original stacks, live panel assignments and lab cable count',()=>{
 const g=project('solix','garden',2)
 const two=install(g,'parallel-solix4')
 install(g,'pack-bp5000-2')
 const before=retrofitTowers(g)
 install(g,'panel-joly')
 assert.deepEqual(two.hosts,[0,1])
 assert.deepEqual(retrofitParallel(g).hosts,[0,1,0])
 assert.deepEqual(retrofitTowers(g),before)
 install(g,'parallel-solix-3')
 install(g,'panel-joly')
 assert.deepEqual(retrofitParallel(g).hosts,[0,1,2,0])
 const lab=fromGame(g,config(g),catalog)
 assert.equal(lab.panels.length,4)
 assert.equal(lab.strings,4)
 assert.deepEqual(lab.spatial.rig.hosts,[0,1,2,0])
 assert.equal(lab.spatial.wires.filter(w=>w.kind==='dc').length,4)
 assert.equal(lab.spatial.rig.linkCostCents,188290+97900+94900)
 assert.equal(lab.spent,(g.receipt.start-retrofitBudget(g))/100)
})

test('changed price, geometry, cable or panel model cannot be used to redeem a pending order',()=>{
 const g=project('solix')
 install(g,'pack-bp2700')
 const before=reload(g)
 assert.ok(order(g,'panel-joly'))
 for(const patch of [{cents:0},{u:100},{port:1},{metres:0},{model:'aiko'},{nextCount:4},{totalWp:9999},{wp:999}]){
  const bad=reload(g)
  Object.assign(bad.retrofit.order,patch)
  assert.equal(retrofitStep(bad,'unread'),false)
  assert.equal(restoreRetrofit(bad),false)
  assert.deepEqual(bad.built,before.built)
  assert.deepEqual(bad.operation,before.operation)
  assert.deepEqual(bad.retrofit.history,before.retrofit.history)
  assert.equal(retrofitBudget(bad),retrofitBudget(before))
 }
})

test('a damaged final panel leaves the previous commissioned panels, battery and meter intact',()=>{
 const g=project('solix')
 install(g,'panel-joly')
 install(g,'pack-bp2700')
 const saved=reload(g)
 install(g,'panel-joly')
 g.retrofit.history.at(-1).parts[0].price=1
 assert.equal(restoreRetrofit(g),false)
 const recovered=reload(g)
 assert.equal(restoreRetrofit(recovered),false)
 assert.deepEqual(recovered,reload(g))
 assert.deepEqual(g.retrofit.history,saved.retrofit.history)
 assert.equal(g.retrofit.damagedPanels.layout.length,1)
 assert.equal(retrofitBudget(g),retrofitBudget(saved))
 assert.deepEqual(g.plan,saved.plan)
 assert.deepEqual(config(g),config(saved))
 assert.deepEqual(g.operation,saved.operation)
 assert.deepEqual(retrofitOptions(g),[])
})

const wide=p=>{p.width=9;p.depth=6}
const bulk=(g,n)=>retrofitOptions(g).find(q=>q.kind==='panel'&&q.qty===n)
test('one order for eight modules, eight mounts and shared rolls commits at a single acceptance',()=>{
 let g=project('solix','garden',3,wide)
 install(g,'parallel-solix4')
 install(g,'parallel-solix-3')
 const rows=retrofitOptions(g).filter(q=>q.kind==='panel')
 assert.deepEqual(rows.map(q=>q.qty),[1,2,3,4,5,6,7,8])
 assert.ok(rows.every(q=>q.ok&&q.slots.length===q.qty&&q.connections===q.qty&&q.mounts===q.qty))
 const o=rows.at(-1),start=reload(g),balance=retrofitBudget(g)
 assert.equal(o.kg,450)
 assert.equal(o.addedWp,4000)
 assert.equal(o.totalWp,5500)
 assert.equal(o.parts[1].name,'8 × KSENG 55102 · Set + 32 × Ballastplatte')
 assert.deepEqual(o.parts.map(p=>p.price),[8*9900,8*4990,cablePlan(o.slots.map(s=>s.metres)).cents+16*279])
 assert.equal(o.parts.reduce((sum,p)=>sum+p.kg,0),o.kg)
 assert.ok(o.cents<8*rows[0].cents)
 assert.ok(order(g,o.id))
 assert.equal(retrofitOrder(g,o.id),false)
 const phases=[]
 for(let i=0;i<15&&g.retrofit.order;i++){
  g=reload(g)
  assert.ok(restoreRetrofit(g))
  const {phase,connected}=g.retrofit.order
  phases.push(phase)
  assert.equal(retrofitBudget(g),balance-o.cents)
  assert.deepEqual(g.plan,start.plan)
  assert.deepEqual(g.built,start.built)
  assert.deepEqual(g.cables,start.cables)
  assert.equal(config(g).panels.length,3)
  assert.ok(retrofitStep(g,phase,connected))
  assert.equal(retrofitStep(g,phase,connected),false)
 }
 assert.deepEqual(phases,['unread','delivery','unpack','isolate','place',...Array(8).fill('connect'),'test'])
 assert.deepEqual(g.operation,start.operation)
 assert.deepEqual(g.receipt,start.receipt)
 assert.equal(g.retrofit.history.length,3)
 assert.equal(retrofitBudget(g),balance-o.cents)
 assert.deepEqual(g.plan.layout.slice(0,3),start.plan.layout)
 assert.equal(g.plan.count,11)
 assert.equal(problems(g.plan).bad.size,0)
 assert.equal(config(g).watts,800)
 assert.equal(config(g).panels.length,11)
 const inputs=retrofitInputs(g.cables,3)
 assert.equal(new Set(inputs.map(s=>s.tower+'/'+s.port)).size,11)
 assert.deepEqual(inputs.slice(3),o.slots.map(({tower,port,cable})=>({tower,port,cable})))
 assert.ok(inputs.every(s=>s.port>=1&&s.port<=4))
 assert.ok(restoreRetrofit(reload(g)))
 assert.equal(bulk(g,2).ok,false)
 install(g,'panel-joly')
 assert.equal(g.plan.count,12)
 assert.ok(retrofitOptions(g).filter(q=>q.kind==='panel').every(q=>!q.ok))
})

test('each site supplies all mounting kits and charges only for accepted quantities',()=>{
 for(const [site,sku,cents,kg] of [
  ['garden','55102',4990,120],['flat','55102',4990,120],['balcony','55103',2990,90],
  ['wall','LV-B094',4200,90],['pitch','55100',4990,90],['fence','24 × Halteband',1500,70]
 ]){
  const g=project('hms4',site,1,p=>{p.width=9})
  const o=bulk(g,2)
  assert.ok(o.ok,site+' '+o.reason)
  assert.ok(o.parts[1].name.includes(sku))
  assert.equal(o.parts[1].price,cents*2)
  assert.equal(o.kg,kg)
  const previous=reload(g)
  for(const qty of [0,4,8,9,1.5,-1])assert.equal(retrofitOrder(g,'panel-'+o.model+'-'+qty),false)
  assert.deepEqual(g,previous)
  g.receipt.start=g.receipt.cents+o.cents-1
  g.receipt.left=o.cents-1
  assert.equal(bulk(g,1).ok,true)
  assert.equal(order(g,o.id),false)
  assert.equal(g.plan.count,1)
  g.receipt.start++;g.receipt.left++
  install(g,o.id)
  assert.equal(retrofitBudget(g),0)
  assert.equal(problems(g.plan).bad.size,0)
 }
})

test('an original one-panel receipt reopens and a modified batch cannot install a partial order',()=>{
 const g=project('solix','garden',1,wide)
 assert.ok(order(g,'panel-joly'))
 const legacy=g.retrofit.order
 for(const k of ['qty','slots','mounts','mountName','addedWp','site','freePorts','freeWp','bankGroups','cablesAfter','branchVersion'])delete legacy[k]
 delete g.receipt.branchVersion
 legacy.parts[1].name='KSENG 55102 · Set + Ballastplatte'
 assert.ok(restoreRetrofit(reload(g)))
 while(g.retrofit.order)assert.ok(retrofitStep(g,legacy.phase,legacy.connected))
 assert.ok(restoreRetrofit(reload(g)))
 assert.equal(g.plan.count,2)
 const before=reload(g)
 assert.ok(order(g,'panel-joly-2'))
 for(const change of [o=>o.qty=9,o=>o.slots.pop(),o=>o.slots[1].u+=.1,o=>o.slots[1].port=3,
  o=>o.slots[1].metres=0,o=>o.mounts=1,o=>o.parts[1].price=0,o=>o.cablesAfter=[1]]){
  const bad=reload(g)
  change(bad.retrofit.order)
  assert.equal(restoreRetrofit(bad),false)
  assert.deepEqual(bad.plan,before.plan)
  assert.deepEqual(bad.built,before.built)
  assert.deepEqual(bad.cables,before.cables)
  assert.equal(retrofitBudget(bad),retrofitBudget(before))
 }
})

test('HIT preserves the original socket, rebalances strings, accounts for changed endpoints and respects kW',()=>{
 const g=project('hit10','garden',6,p=>{p.width=12;p.depth=8})
 g.cables=Array(6).fill(3)
 const offer=bulk(g,8)
 assert.ok(offer.ok,offer.reason)
 assert.equal(offer.finalCuts.length,2)
 assert.ok(offer.metres>offer.slots.reduce((s,x)=>s+x.metres,0),'include changed old terminal')
 assert.equal(offer.parts[2].price,cablePlan(offer.cuts).cents+16*279)
 install(g,offer.id)
 assert.deepEqual(g.cables,[...Array(7).fill(3),...Array(7).fill(1)])
 assert.equal(config(g).watts,10000)
 assert.equal(config(g).panels.length,14)
 assert.equal(bulk(g,7).ok,false)
 install(g,'panel-joly-6')
 assert.deepEqual(g.cables,[...Array(10).fill(3),...Array(10).fill(1)])
 assert.equal(panel(g).ok,false)
 assert.ok(restoreRetrofit(reload(g)))
})

test('a panel purchase needs a valid editable plan, then keeps its exact mounting face and lead length',()=>{
 const g=project('solix'),before=reload(g)
 assert.equal(retrofitOrder(g,'panel-joly'),false)
 assert.equal(startPanelPlan(g,'flat',1),null)
 for(const n of [0,9,1.3])assert.equal(startPanelPlan(g,'garden',n),null)
 assert.deepEqual(g,before)
 assert.deepEqual(retrofitSites(g),['garden','pitch','fence','wall'])
 const {slots}=startPanelPlan(g,'garden',1)
 const original=panelQuote(g)
 assert.ok(original.ok)
 assert.ok(movePanel(g,0,0,0))
 assert.match(panelQuote(g).reason,/überlappen/)
 assert.equal(retrofitOrder(g,'panel-joly'),false)
 assert.equal(movePanel(g,0,Infinity,0,0),false)
 assert.ok(movePanel(g,0,3.8,0,0))
 assert.equal(panelQuote(g).ok,false)
 assert.ok(movePanel(g,0,2.1,0,14))
 assert.equal(panelQuote(g).ok,false)
 assert.equal(slots[0].yaw,14)
 startPanelPlan(g,'pitch',1)
 const centered=panelQuote(g)
 assert.equal(centered.mountName,'KSENG 55100')
 assert.equal(centered.freePorts,7)
 assert.equal(centered.freeWp,null)
 assert.ok(movePanel(g,0,1.5,0,90))
 assert.equal(panelQuote(g).ok,false)
 assert.ok(movePanel(g,0,1.5,0,0))
 const actual=panelQuote(g)
 assert.ok(actual.ok,actual.reason)
 assert.notEqual(centered.metres,actual.metres)
 assert.equal(actual.slots[0].u,1.5)
 assert.deepEqual(g.plan,before.plan)
 assert.deepEqual(g.cables,before.cables)
 assert.equal(retrofitBudget(g),before.receipt.left)
 assert.ok(retrofitOrder(g,actual.id))
 assert.equal(g.retrofitPlan,undefined)
 assert.equal(startPanelPlan(g,'fence',1),null)
 for(const edit of [o=>o.site='garden',o=>o.slots[0].site='garden',o=>o.freePorts=4,o=>o.slots[0].u+=.1]){
  const saved=reload(g)
  edit(saved.retrofit.order)
  assert.equal(restoreRetrofit(saved),false)
  assert.deepEqual(saved.plan,before.plan)
 }
 while(g.retrofit.order){
  const saved=reload(g)
  assert.ok(restoreRetrofit(saved))
  const o=saved.retrofit.order
  assert.equal(o.site,'pitch')
  assert.deepEqual(saved.plan,before.plan)
  assert.ok(retrofitStep(g,o.phase,o.connected))
 }
 assert.equal(g.railReady[1],true)
 assert.equal(g.plan.layout[1].u,1.5)
 assert.equal(g.plan.layout[1].site,'pitch')
 assert.equal(config(g).panels[1].tilt,retrofitSurface(g.plan,'pitch').tilt)
 assert.deepEqual(shellMetrics(retrofitSurface(g.plan,'pitch')),shellMetrics(before.plan))
 startPanelPlan(g,'garden',1)
 const garden=install(g,'panel-joly')
 assert.equal(garden.mountName,'KSENG 55102')
 startPanelPlan(g,'fence',1)
 const fence=install(g,'panel-flex')
 assert.equal(fence.parts[1].price,1500)
 assert.match(fence.parts[1].name,/12 × Halteband/)
 assert.equal(config(g).panels[3].tilt,90)
 assert.deepEqual(g.plan.layout[0],before.plan.layout[0])
 assert.deepEqual(g.plan.layout.map(x=>x.site),[undefined,'pitch','garden','fence'])
 assert.deepEqual(g.cables,[1,2,3,4])
 assert.deepEqual(g.operation,before.operation)
 assert.equal(retrofitBudget(g),before.receipt.left-actual.cents-garden.cents-fence.cents)
 startPanelPlan(g,'pitch',1)
 assert.equal(panelQuote(g).freePorts,4)
 assert.equal(panelQuote(g).ok,true)
})

test('a roof plant with three heads can add eight individually placed garden modules without blocking the entrance',()=>{
 const g=project('solix','pitch',3)
 g.loc=2
 install(g,'parallel-solix')
 install(g,'parallel-solix-3')
 const initial=reload(g.plan.layout),draft=startPanelPlan(g,'garden',8)
 const offer=panelQuote(g)
 assert.ok(offer.ok,offer.reason)
 assert.equal(offer.freePorts,9)
 assert.equal(offer.slots.length,8)
 const old=reload(draft.slots[7])
 movePanel(g,7,0,0,0)
 assert.equal(panelQuote(g).ok,false)
 movePanel(g,7,old.u,old.v,old.yaw)
 assert.deepEqual(panelQuote(g),offer)
 const preview=previewRetrofit(g,offer)
 assert.ok(preview&&restoreRetrofit(preview))
 assert.equal(g.plan.count,3)
 install(g,offer.id)
 assert.deepEqual(preview.plan.layout,g.plan.layout)
 assert.deepEqual(preview.cables,g.cables)
 assert.equal(retrofitBudget(preview),retrofitBudget(g))
 assert.deepEqual(g.plan.layout.slice(0,3),initial)
 assert.equal(retrofitSurface(g.plan,'garden').count,8)
 assert.equal(retrofitSurface(g.plan,'pitch').count,3)
 assert.equal(problems(retrofitSurface(g.plan,'garden')).bad.size,0)
 assert.equal(config(g).panels.filter(p=>p.site==='garden').length,8)
 assert.deepEqual(retrofitParallel(g).hosts,[0,1,2,0,1,2,0,1,2,0,1])
})

test('HIT adds two rows on a vacant roof and bills rewired strings from the original yard',()=>{
 const g=project('hit10b','garden',6,p=>{p.width=12;p.depth=8})
 g.loc=2;g.cables=Array(6).fill(3)
 const draft=startPanelPlan(g,'pitch',8)
 assert.equal(new Set(draft.slots.map(s=>s.v)).size,2)
 const q=panelQuote(g)
 assert.ok(q.ok,q.reason)
 assert.deepEqual([q.freePorts,q.freeWp],[3,7000])
 assert.deepEqual(q.cablesAfter,[...Array(7).fill(3),...Array(7).fill(1)])
 assert.equal(q.parts[2].price,cablePlan(q.cuts).cents+16*279)
 install(g,q.id)
 assert.deepEqual(g.cables,q.cablesAfter)
 startPanelPlan(g,'garden',7)
 assert.deepEqual([panelQuote(g).ok,panelQuote(g).freeWp],[false,3000])
})

test('an apartment uses only its own balcony, with 12 straps per flexible panel',()=>{
 const g=project('solix','balcony',1,p=>{
  p.model=p.layout[0].model='flex'
  setHouse(p,'apartment')
 })
 assert.deepEqual(retrofitSites(g),['balcony'])
 assert.equal(startPanelPlan(g,'pitch',1),null)
 startPanelPlan(g,'balcony',2)
 const q=panelQuote(g)
 assert.ok(q.ok,q.reason)
 assert.equal(q.model,'flex')
 assert.match(q.parts[1].name,/24 × Halteband/)
 assert.equal(q.parts[1].price,3000)
 install(g,q.id)
 assert.equal(g.plan.count,3)
 startPanelPlan(g,'balcony',1)
 assert.equal(panelQuote(g).ok,false)
})

test('environment edits after an upgrade preserve every paid invoice and past meter reading, including on reload',()=>{
 let g=project('solix','garden',1)
 startPanelPlan(g,'pitch',1);install(g,'panel-joly')
 liveMeter(config(g),g.operation).advance(750)
 const original=reload(g),balance=retrofitBudget(g)
 assert.ok(beginScenery(g))
 g.phase='scenery'
 assert.ok(g.operation.paused)
 liveMeter(config(g),g.operation).advance(60)
 assert.equal(g.operation.minute,750)
 g.plan.scenery.push({kind:'tree',face:'ground',x:0,y:0,z:0,scale:1,yaw:0,variant:0,height:14})
 assert.equal(finishScenery(g),false)
 const old=reload(g)
 assert.ok(restoreRetrofit(old))
 assert.ok(finishScenery(old,false))
 assert.deepEqual(old.plan,original.plan)
 assert.deepEqual(old.operation,original.operation)
 Object.assign(g.plan.scenery[0],{x:-2,z:7.8,crownOnly:true,scale:4})
 assert.ok(finishScenery(g))
 g.phase='operation'
 assert.deepEqual(g.operation,original.operation)
 assert.deepEqual(g.retrofit.history,original.retrofit.history)
 assert.equal(retrofitBudget(g),balance)
 g=reload(g);assert.ok(restoreRetrofit(g))
 const crown=fromGame(g,config(g),catalog).spatial.objects.find(x=>x.kind==='tree')
 assert.deepEqual([crown.w,crown.d,crown.h],[20,20,14])
 const withTree=liveMeter(config(g),g.operation),noTree=liveMeter(config(original),original.operation)
 withTree.advance(120);noTree.advance(120)
 assert.ok(g.operation.ac<original.operation.ac)
 assert.ok(g.operation.ac>0)
 assert.equal(g.operation.minute,870)
 assert.equal(g.operation.days,original.operation.days)
 install(g,'panel-joly')
 const saved=reload(g)
 assert.ok(beginScenery(g))
 g.phase='scenery'
 g.plan.scenery.length=0
 assert.ok(finishScenery(g))
 g.phase='operation'
 assert.equal(g.retrofit.surveys.length,2)
 assert.deepEqual(g.operation,saved.operation)
 assert.equal(retrofitBudget(g),retrofitBudget(saved))
 assert.ok(restoreRetrofit(reload(g)))
 assert.ok(order(g,'pack-bp2700'))
 assert.equal(beginScenery(g),false)
})

test('a live neighbour can stand on the driveway and cast a saved shadow without changing the prior period',()=>{
 const g=project('solix','garden',1)
 g.plan.flow=true
 liveMeter(config(g),g.operation).advance(750)
 const original=reload(g)
 assert.ok(beginScenery(g))
 g.phase='scenery'
 const house={kind:'house',x:0,y:0,z:-2,variant:0,scale:.5,height:14,yaw:0,face:'ground'}
 g.plan.scenery.push(house)
 assert.equal(finishScenery(g),false)
 house.z=6.9
 g.plan.scenery.push({...house,x:4},{...house,x:100,z:-100})
 assert.ok(finishScenery(g))
 g.phase='operation'
 const saved=reload(g)
 assert.deepEqual(saved.operation,original.operation)
 assert.deepEqual(saved.receipt,original.receipt)
 assert.deepEqual(saved.plan.scenery,g.plan.scenery)
 assert.equal(config(saved).scenery.length,6)
 assert.ok(liveMeter(config(saved),saved.operation).read().sample.ac<liveMeter(config(original),original.operation).read().sample.ac)
})

test('Tigo review charges once and commissioning affects only new energy, with no fictitious sunlight',()=>{
 const g=project('hit10b','garden',6)
 g.cables=Array(6).fill(2)
 g.plan.scenery=[{kind:'tree',face:'ground',x:-2,y:0,z:7.8,scale:1,yaw:0,variant:0,height:8}]
 const meter=liveMeter(config(g),g.operation)
 meter.advance(780)
 const sample=meter.read().sample
 assert.ok(sample.shade.some(s=>s>.3))
 const affected=sample.shade.map((v,i)=>v>.05?i:null).filter(i=>i!=null)
 const helpers={B:(a,t)=>'<button data-do="'+a+'">'+t+'</button>',H:x=>x,ico:k=>k}
 g.operation.view='modules'
 g.operation.paused=true
 const before=reload(g),balance=retrofitBudget(g)
 const preview=previewRetrofit(g,tigoQuote(g,affected[0]))
 assert.ok(preview&&restoreRetrofit(preview))
 assert.equal(preview.built.filter(b=>b.tigo).length,1)
 assert.deepEqual(reload(g),before)
 for(const i of affected)tigoAction(g,'tigo:pick-'+(i+1))
 assert.match(tigoCard(g,sample,helpers),/Tigo TS4-A-O 725 W/)
 tigoAction(g,'tigo:install')
 assert.equal(g.retrofit,undefined)
 tigoAction(g,'tigo:review')
 assert.match(tigoCard(g,sample,helpers),/Nachrüstung prüfen/)
 const review=g.tigoReview
 assert.equal(review.name,'Tigo TS4-A-O 725 W')
 assert.deepEqual(review.indices,affected)
 assert.equal(review.cents,3090*affected.length)
 assert.equal(tigoOrder(g,{...review,cents:0}),false)
 assert.equal(retrofitBudget(g),balance)
 assert.equal(tigoAction(g,'tigo:install'),'installed')
 assert.equal(tigoOrder(g,review),false)
 assert.equal(retrofitBudget(g),balance-review.cents)
 assert.deepEqual(g.operation,before.operation)
 assert.deepEqual(g.receipt,before.receipt)
 assert.deepEqual(g.plan,before.plan)
 const updated=liveMeter(config(g),g.operation).read().sample
 assert.deepEqual(updated.shade,sample.shade)
 assert.ok(updated.ac>sample.ac)
 assert.ok(updated.ac<liveMeter({...config(g),scenery:null},g.operation).read().sample.ac)
 assert.ok(restoreRetrofit(reload(g)))
 const old=reload(g)
 old.retrofit.history[0].name='Tigo TS4-A-O 700 W'
 assert.ok(restoreRetrofit(old))
 assert.equal(retrofitBudget(old),retrofitBudget(g))
 const broken=reload(g)
 broken.retrofit.history[0].cents=0
 assert.equal(restoreRetrofit(broken),false)
 assert.ok(broken.built.every(b=>!b.tigo))
 assert.equal(retrofitBudget(broken),balance)
 const night=project('hit10','garden',6)
 night.cables=Array(6).fill(1)
 const dark=liveMeter(config(night),night.operation).read().sample
 assert.match(tigoCard(night,dark,helpers),/0 W Mehrertrag/)
 assert.equal(tigoQuote(night,0).ok,true)
 const micro=project('hms')
 assert.equal(tigoQuote(micro,0).ok,false)
 assert.match(tigoCard(micro,dark,helpers),/HIT/)
})

test('a mixed HIT string is sold as one complete optimizer group and respects the last cent',()=>{
 const g=project('hit10','garden',6)
 g.loc=2;g.cables=Array(6).fill(1)
 startPanelPlan(g,'pitch',1);install(g,'panel-joly')
 const full=tigoQuote(g,[0,0,6])
 assert.deepEqual(full.indices,[0,1,2,3,4,5,6])
 assert.equal(full.cents,7*3090)
 const low=project('hit10','garden',6)
 low.cables=Array(6).fill(1)
 low.receipt.left=3089;low.receipt.start=low.receipt.cents+3089
 assert.equal(tigoQuote(low,0).ok,false)
 low.receipt.start++;low.receipt.left++
 assert.ok(tigoOrder(low,tigoQuote(low,0)))
 assert.equal(retrofitBudget(low),0)
 assert.ok(tigoOrder(g,full))
 assert.ok(restoreRetrofit(reload(g)))
 startPanelPlan(g,'pitch',1)
 assert.match(panelQuote(g).reason,/Tigo/)
})

test('a legacy two-head receipt keeps its physical sockets and bills its own hub once',()=>{
 for(const [dev,hub,pack] of [['solix4','dock','bp5000'],['eco5','gateway','stream5000']]){
  const g=project(dev,'garden',5,p=>{p.width=12;p.depth=8})
  g.loc=2;g.cables=[8,2,3,5,1]
  const r=g.receipt,tech=r.items.find(x=>x.group===2&&!x.meter)
  // The retired bundle used one dedicated socket per panel.
  delete r.branchVersion;delete r.lengths.mppt
  const oldBranches=r.items.filter(i=>i.branch).reduce((sum,i)=>sum+i.cents,0)
  r.items=r.items.filter(i=>!i.branch)
  r.cents-=oldBranches;r.left+=oldBranches
  r.rig=legacyRig(g.plan,dev)
  assert.deepEqual(retrofitOptions(g),[],'a bundle marker alone cannot replace a paid purchase')
  tech.qty=2;tech.cents*=2
  r.items.push({group:2,label:initialHubs[hub].name,qty:1,cents:initialHubs[hub].cents})
  r.cents+=r.rig.linkCostCents;r.left-=r.rig.linkCostCents
  assert.equal(bankGroups(g),false)
  assert.equal(g.receipt.rig.count,2)
  assert.equal(retrofitCapacity(g),10.048)
  assert.deepEqual(retrofitTowers(g).map(t=>t.dev),[dev,dev])
  assert.deepEqual(retrofitParallel(g).hosts,[1,0,0,1,0])
  assert.equal(retrofitParallel(g).hub,hub)
  const before=reload(g)
  const pack2=install(g,'pack-'+pack+'-2')
  assert.equal(pack2.tower,1)
  const third=install(g,'parallel-'+dev+'-3')
  assert.equal(third.parts.length,1)
  assert.deepEqual(third.hosts,[1,0,0,1,0])
  startPanelPlan(g,'pitch',7)
  const q=panelQuote(g)
  assert.ok(q.ok,q.reason)
  assert.equal(q.freePorts,7)
  assert.deepEqual(q.slots.map(({tower,port})=>[tower,port]),[[0,4],[1,2],[1,3],[2,1],[2,2],[2,3],[2,4]])
  install(g,q.id)
  assert.deepEqual(g.cables.slice(0,5),before.cables)
  assert.equal(retrofitTowers(g).length,3)
  assert.equal(retrofitBudget(g),before.receipt.left-pack2.cents-third.cents-q.cents)
  assert.ok(restoreRetrofit(reload(g)))
 }
})

test('one four-MPPT bank accepts eight extra panels without rebilling or rewiring its first four',()=>{
 for(const dev of ['solix4','eco5']){
  const g=project(dev,'garden',4,p=>{p.width=12;p.depth=8})
  g.loc=2
  const before=reload(g)
  assert.equal(g.receipt.rig,undefined)
  startPanelPlan(g,'pitch',8)
  const q=panelQuote(g)
  assert.ok(q.ok,q.reason)
  assert.equal(q.freePorts,8)
  assert.equal(q.bankGroups,true)
  assert.equal(q.mounts,8)
  assert.deepEqual(q.cablesAfter,[4,3,2,1,1,2,3,4,1,2,3,4])
  assert.ok(q.slots.every(s=>s.tower===0&&s.port===s.cable&&s.metres>0))
  assert.equal(q.metres,Math.round(q.slots.reduce((sum,s)=>sum+s.metres,0)*1000)/1000)
  install(g,q.id)
  assert.equal(retrofitCapacity(g),5.024)
  assert.equal(retrofitTowers(g).length,1)
  assert.equal(retrofitParallel(g),null)
  assert.equal(bankGroups(g),true)
  assert.equal(retrofitBudget(g),before.receipt.left-q.cents)
  assert.deepEqual(g.operation,before.operation)
  assert.deepEqual(g.receipt,before.receipt)
  assert.deepEqual(g.cables,q.cablesAfter)
  assert.equal(config(g).panels.length,12)
  startPanelPlan(g,'garden',1)
  assert.equal(panelQuote(g).freePorts,0)
  assert.equal(panelQuote(g).ok,false)
  assert.equal(retrofitOrder(g,'panel-joly'),false)
  const bad=reload(g)
  bad.retrofit.history[0].cablesAfter[4]=2
  assert.equal(restoreRetrofit(bad),false)
  assert.deepEqual(bad.cables,before.cables)
 }
})

test('real single-bank initial receipts, optional links and further panels keep whole MPPT groups',()=>{
 for(const [dev,hub,pack] of [['solix4','dock','bp5000'],['eco5','gateway','stream5000']]){
  for(let n=5;n<=12;n++){
   const g=project(dev,'garden',n,p=>{p.width=12;p.depth=8})
   g.loc=2;g.cables=stringMap(n,dev).map(s=>[4,2,1,3][s])
   assert.equal(g.receipt.rig,undefined)
   assert.equal(retrofitTowers(g).length,1)
   assert.equal(retrofitCapacity(g),5.024)
   assert.ok(bankGroups(g))
   assert.ok(validBankGroups(g.cables,dev))
   assert.deepEqual(branchStock(g),branchNeeds(dev,g.cables))
   if(n!==5)continue
   const two=install(g,'parallel-'+dev)
   assert.equal(two.hub,hub)
   assert.equal(two.parts.length,2)
   assert.deepEqual(two.hosts,[1,1,1,0,0])
   install(g,'pack-'+pack+'-2')
   startPanelPlan(g,'pitch',7)
   const q=panelQuote(g)
   assert.ok(q.ok,q.reason)
   assert.equal(q.freePorts,7)
   assert.deepEqual(branches(q),[[3,4]])
   assert.deepEqual(q.slots.map(s=>[s.tower,s.port]),[[0,1],[1,1],[0,2],[0,1],[1,1],[0,2],[1,2]])
   install(g,q.id)
   assert.deepEqual(retrofitParallel(g).hosts,g.cables.map(c=>(c-1)%2))
   const third=install(g,'parallel-'+dev+'-3')
   assert.equal(third.parts.length,1)
   assert.deepEqual(third.hosts,g.cables.map(c=>(c-1)%3))
   assert.equal(retrofitTowers(g).length,3)
   assert.equal(retrofitCapacity(g),20.096)
   assert.ok(restoreRetrofit(reload(g)))
  }
 }
 assert.equal(validBankGroups([1,1,1,1,2,3,4],'eco5'),false)
 assert.equal(validBankGroups([1,2,3,4,5],'solix4'),false)
})

test('one Solarbank 3 stops at two modules per MPPT after trading in a single HMS-2000',()=>{
 const g=project('hms2000','garden',4,wide)
 const swap=install(g,'swap-solix')
 assert.equal(swap.credit,12450)
 startPanelPlan(g,'pitch',5)
 assert.equal(panelQuote(g).ok,false)
 assert.match(panelQuote(g).reason,/8 Module/)
 startPanelPlan(g,'pitch',4)
 const o=install(g,'panel-joly-4')
 assert.equal(o.freePorts,4)
 assert.equal(o.bankGroups,true)
 assert.deepEqual(g.cables,[4,3,2,1,1,2,3,4])
 assert.equal(retrofitCapacity(g),2.688)
 assert.ok(validBankGroups(g.cables,'solix'))
 assert.equal(validBankGroups([1,1,1,2,3,4],'solix'),false)
 startPanelPlan(g,'garden',1)
 assert.equal(panelQuote(g).freePorts,0)
 assert.equal(panelQuote(g).ok,false)
})

test('two microinverters retain separate sockets, no meter and no single-unit trade credit',()=>{
 for(const [dev,capacity,cents] of [['hmsmix',6,38800],['hmsduo',8,49800]]){
  const g=project(dev,'garden',4,wide)
  g.cables=[capacity,1,4,2]
  const r=g.receipt,tech=r.items.filter(i=>i.group===2)
  assert.equal(tech.reduce((sum,i)=>sum+i.cents,0),cents)
  assert.equal(tech.some(i=>i.meter),false)
  assert.equal(tech.reduce((sum,i)=>sum+i.qty,0),2)
  const options=retrofitOptions(g)
  assert.ok(options.some(o=>o.kind==='panel'))
  const extra=options.filter(o=>o.kind!=='panel')
  assert.deepEqual(extra.map(o=>o.id),['streamac5000','sf2400ac','sf2400acplus','sbmaxac'])
  assert.ok(extra.every(o=>o.kind==='ac' && o.dev===dev && o.credit===0))
  assert.equal(retrofitOrder(g,'swap-solix'),false)
  startPanelPlan(g,'pitch',capacity-4)
  const q=panelQuote(g)
  assert.ok(q.ok,q.reason)
  assert.equal(q.freePorts,capacity-4)
  assert.equal(q.bankGroups,undefined)
  assert.deepEqual(q.slots.map(s=>s.port),capacity===6?[3,5]:[3,5,6,7])
  install(g,q.id)
  assert.equal(new Set(g.cables).size,capacity)
  assert.equal(retrofitParallel(g),null)
  assert.equal(retrofitCapacity(g),0)
  assert.equal(config(g).watts,800)
  assert.equal(retrofitBudget(g),r.left-q.cents)
  startPanelPlan(g,'garden',1)
  assert.equal(panelQuote(g).ok,false)
 }
})

test('Huawei expansions retain 15 kW AC while the 22.5 kWp PV allowance permits a fourth string',()=>{
 for(const dev of ['huawei15','huawei15b']){
  const g=project(dev,'garden',30,p=>{p.width=15;p.depth=12;delete p.layout;ensure(p)})
  g.loc=2;g.cables=stringMap(30).map(s=>[4,3,1][s])
  const before=reload(g)
  startPanelPlan(g,'pitch',1)
  const q=panelQuote(g)
  assert.ok(q.ok,q.reason)
  assert.equal(q.freeWp,7500)
  assert.equal(q.totalWp,15500)
  assert.equal(q.freePorts,1)
  assert.equal(q.finalCuts.length,4)
  install(g,q.id)
  assert.equal(g.cables.at(-1),2)
  assert.equal(config(g).watts,15000)
  assert.equal(retrofitCapacity(g),dev==='huawei15b'?13.8:0)
  assert.deepEqual(g.receipt,before.receipt)
  assert.deepEqual(g.operation,before.operation)
  assert.equal(tigoQuote(g,0).ok,false)
 }
})

test('MAP0 expansions preserve both MPPT assignments and cap the PV field at the model rating',()=>{
 for(const dev of ['huawei6map0','huawei6map0b3']){
  const g=project(dev,'garden',21,p=>{p.width=15;p.depth=12;delete p.layout;ensure(p)})
  g.loc=2;g.cables=stringMap(21,dev).map(s=>[2,1][s])
  const before=reload(g)
  startPanelPlan(g,'pitch',1)
  const q=panelQuote(g)
  assert.ok(q.ok,q.reason)
  assert.equal(q.freeWp,500)
  assert.equal(q.finalCuts.length,2)
  install(g,q.id)
  assert.deepEqual(g.cables,stringMap(22,dev).map(s=>[2,1][s]))
  assert.equal(config(g).watts,6000)
  assert.equal(retrofitCapacity(g),dev==='huawei6map0b3'?20.7:0)
  assert.deepEqual(g.receipt,before.receipt)
  startPanelPlan(g,'pitch',1)
  assert.equal(panelQuote(g).ok,false)
 }
})

const branches=o=>o.parts.filter(p=>p.branch).map(p=>[p.branch,p.qty])
const roomy=p=>{p.width=15;p.depth=12}
test('only missing Y pairs enter a panel invoice; two-way and three-way pairs remain distinct',()=>{
 for(const dev of ['solix','solix4','eco5']){
  const g=project(dev,'garden',3,roomy)
  g.loc=2
  const four=install(g,'panel-joly')
  assert.deepEqual(branches(four),[])
  assert.deepEqual(branchStock(g),{2:0,3:0})
  const steps=[[2,[[2,2]],2,0],[2,[[2,2]],4,0]]
  if(dev!=='solix')steps.push([1,[[3,1]],4,1],[3,[[3,3]],4,4])
  for(const [qty,extra,two,three] of steps){
   const before=retrofitBudget(g)
   const o=install(g,'panel-joly'+(qty===1?'':'-'+qty))
   assert.equal(o.branchVersion,1)
   assert.deepEqual(branches(o),extra)
   assert.deepEqual(branchStock(g),{2:two,3:three})
   assert.ok(o.parts.filter(p=>p.branch).every(p=>p.price>0&&p.name.includes('Y-Stecker')))
   assert.deepEqual(o.parts.filter(p=>p.branch).map(p=>p.price),extra.map(([size,n])=>(size===2?990:1490)*n))
   assert.equal(o.cents,o.parts.reduce((sum,p)=>sum+p.price,0))
   assert.equal(retrofitBudget(g),before-o.cents)
  }
  assert.deepEqual(branchNeeds(dev,g.cables),dev==='solix'?{2:4,3:0}:{2:0,3:4})
 }
})

test('branch prices and quantities are frozen at payment, including resumed pre-branch orders',()=>{
 const g=project('solix4','garden',4,roomy)
 g.loc=2
 startPanelPlan(g,'garden',6)
 const q=panelQuote(g)
 assert.deepEqual(branches(q),[[2,2],[3,2]])
 const low=reload(g)
 low.receipt.left=q.cents-1;low.receipt.start=low.receipt.cents+low.receipt.left
 assert.equal(panelQuote(low).ok,false)
 assert.equal(retrofitOrder(low,q.id),false)
 assert.ok(retrofitOrder(g,q.id))
 assert.deepEqual(branchStock(g),{2:0,3:0})
 const saved=reload(g)
 assert.ok(restoreRetrofit(saved))
 for(const change of [p=>p.branch=2,p=>p.qty++,p=>p.price--]){
  const bad=reload(saved)
  change(bad.retrofit.order.parts.at(-1))
  assert.equal(restoreRetrofit(bad),false)
  assert.equal(retrofitBudget(bad),bad.receipt.left)
 }
 const legacy=reload(saved),old=legacy.retrofit.order
 delete legacy.receipt.branchVersion
 delete old.branchVersion
 const charge=old.parts.splice(3).reduce((sum,p)=>sum+p.price,0)
 assert.equal(charge,4960)
 old.cents-=charge;old.price-=charge;old.left+=charge
 assert.ok(restoreRetrofit(legacy))
 while(legacy.retrofit.order)assert.ok(retrofitStep(legacy,old.phase,old.connected))
 assert.ok(restoreRetrofit(reload(legacy)))
 assert.equal(retrofitBudget(legacy),old.left)
 assert.deepEqual(branchStock(legacy),{2:2,3:2})
 const plus=install(legacy,'panel-joly-2')
 assert.deepEqual(branches(plus),[[3,2]])
 assert.deepEqual(branchStock(legacy),{2:2,3:4})
 assert.equal(retrofitBudget(legacy),old.left-plus.cents)
})

test('MAX retains physical tracker numbers and the paid head when adding batteries and rebalancing strings',()=>{
 const g=project('sbmax','garden',8,p=>{p.width=15;p.depth=12;delete p.layout;ensure(p)})
 g.loc=2
 assert.ok(g.receipt?.checked)
 const original=reload(g.receipt)
 const add=(n)=>{
  g.retrofitCart={id:'pack-bp7000',quantity:n}
  const choice=retrofitOptions(g).find(q=>q.id==='pack-bp7000')
  assert.ok(choice?.ok,choice?.reason)
  assert.equal(choice.cents,n*126634+choice.wiringCents)
  assert.equal(choice.cents,choice.parts.reduce((sum,p)=>sum+p.price,0))
  install(g,choice.id)
  const {rig,size}=installedDevice(g)
  const {pv,ac}=maxTerminals(g.dev,retrofitTowers(g)[0].packs)
  assert.deepEqual(rig.localPorts,g.cables)
  assert.equal(rig.ports.length,3)
  for(const [i,p] of [...rig.ports,rig.ac].entries()){
   const [x,y,z]=[...pv,ac][i]
   assert.ok(p.clone().set(x,y-size[1]/2,z).distanceTo(p)<1e-6)
  }
 }
 add(1)
 assert.equal(retrofitCapacity(g),14)
 startPanelPlan(g,'garden',1)
 const third=panelQuote(g)
 assert.ok(third.ok,third.reason)
 install(g,third.id)
 assert.deepEqual(g.cables,[3,3,3,1,1,1,2,2,2])
 add(4)
 assert.equal(retrofitCapacity(g),42)
 assert.equal(retrofitOptions(g).some(q=>q.kind==='pack'||q.kind==='parallel'),false)
 for(const qty of [8,3]){
  startPanelPlan(g,'garden',qty)
  const offer=panelQuote(g)
  assert.ok(offer.ok,offer.reason)
  install(g,offer.id)
 }
 assert.equal(g.plan.count,20)
 assert.equal(panel(g)?.ok??false,false)
 assert.deepEqual(original,g.receipt)
 assert.ok(restoreRetrofit(reload(g)))
 const bad=reload(g)
 bad.cables[0]=4
 assert.equal(restoreRetrofit(bad),false)
})
