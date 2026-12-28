import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,device} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {quote,pay,euros} from '../src/purchase.js'
import {studio} from '../src/studio.js'
import {retrofitBudget,retrofitStep,retrofitOptions,panelQuote,persistSwap,previewRetrofit,restoreRetrofit} from '../src/retrofit.js'
import {installedMeter,meters} from '../src/smart-meter.js'
import {retrofitView,retrofitAction,paintRetrofit,finishSwapEdit,currentUpgradeQuote} from '../src/retrofit-ui.js'
import {tigoCard,tigoAction} from '../src/tigo-ui.js'
import {surfaces,defaultAnchor} from '../src/surfaces.js'

function fixture(dev='hms',cables=[2,1]){
 const plan={...defaultPlan('garden'),count:cables.length,budget:15000}
 fitQuantity(plan)
 ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:cables.map(()=>3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables,operation:{stored:0}}
 retrofitAction(g,'retrofit:open')
 return g
}
const press=(g,key)=>{
 const command='retrofit:'+key,html=retrofitView(g)
 assert.ok(html.includes('data-do="'+command+'"'),command+' missing in '+g.retrofitScreen)
 assert.doesNotMatch(html,/NaN|undefined/)
 assert.equal(retrofitAction(g,command),true)
}

test('A Power Dock cannot retain EcoTracker IR. Selecting a supported replacement keeps the old paid meter until commissioning',()=>{
 const g=fixture('solix4')
 g.receipt.meterId='ir'
 g.receipt.items.find(x=>x.meter).label=meters.ir
 const invoice=structuredClone(g.receipt),budget=retrofitBudget(g)
 press(g,'offer:parallel-solix4')
 assert.match(retrofitView(g),/EcoTracker IR ist mit dem Power Dock nicht kompatibel/)
 assert.doesNotMatch(retrofitView(g),/retrofit:buy:|retrofit:meter:ir/)
 retrofitAction(g,'retrofit:buy:parallel-solix4')
 assert.equal(g.retrofit?.order,undefined)
 press(g,'meter:pro')
 const q=currentUpgradeQuote(g)
 assert.equal(q.meterId,'pro')
 assert.equal(installedMeter(previewRetrofit(g,q)),meters.pro)
 press(g,'buy:parallel-solix4')
 assert.equal(retrofitBudget(g),budget-q.cents)
 assert.equal(installedMeter(g),meters.ir)
 while(g.retrofit.order){
  const {phase,connected}=g.retrofit.order
  assert.ok(retrofitStep(g,phase,connected))
 }
 assert.equal(installedMeter(g),meters.pro)
 assert.deepEqual(g.receipt,invoice)
 const saved=structuredClone(g)
 assert.ok(restoreRetrofit(saved))
 assert.equal(installedMeter(saved),meters.pro)
})

test('AC retrofit and storage exchange preserve the reviewed meter without adding to the original receipt',()=>{
 for(const [id,key] of [['sf2400ac','p1'],['sf2400acplus','pro63'],['streamac5000','wizard'],['sbmaxac','shelly'],['swap-solix','ir']]){
  const g=fixture(),invoice=structuredClone(g.receipt)
  press(g,'offer:'+id)
  const cost=g.retrofitChoice.cents
  press(g,'meter:'+key)
  const q=currentUpgradeQuote(g)
  assert.equal(q.cents,cost)
  const preview=previewRetrofit(g,q)
  assert.equal(installedMeter(preview),meters[key])
  assert.equal(installedMeter(g),'')
  press(g,'buy:'+id)
  assert.equal(g.retrofit.order.meterId,key)
  assert.equal(installedMeter(g),'')
  while(g.retrofit.order){
   const {phase,connected}=g.retrofit.order
   assert.ok(retrofitStep(g,phase,connected))
  }
  assert.equal(installedMeter(g),meters[key])
  assert.deepEqual(g.receipt,invoice)
  assert.ok(restoreRetrofit(structuredClone(g)))
 }
})

test('Review is mandatory and old pricing, insufficient budget and repeated payment clicks are rejected',()=>{
 const g=fixture(),id='swap-solix',before=retrofitBudget(g)
 retrofitAction(g,'retrofit:buy:'+id)
 assert.equal(retrofitBudget(g),before)
 press(g,'offer:'+id)
 assert.match(retrofitView(g),/Rücknahme · 50 %/)
 press(g,'back')
 press(g,'offer:'+id)
 g.receipt.start+=100;g.receipt.left+=100
 retrofitAction(g,'retrofit:buy:'+id)
 assert.equal(retrofitBudget(g),before+100)
 press(g,'close')
 retrofitAction(g,'retrofit:open')
 const amount=retrofitOptions(g).find(o=>o.id===id).cents
 press(g,'offer:'+id);press(g,'buy:'+id)
 retrofitAction(g,'retrofit:buy:'+id)
 assert.equal(retrofitBudget(g),before+100-amount)
 const low=fixture()
 low.receipt.start=low.receipt.cents;low.receipt.left=0
 assert.match(retrofitView(low),/disabled/)
 retrofitAction(low,'retrofit:offer:'+id)
 assert.equal(low.retrofitScreen,'shop')
})

test('Review the exact swap site again after edits. Cancelling leaves the last quote and paid equipment intact',()=>{
 const g=fixture(),before=retrofitBudget(g)
 Object.assign(g.operation,{paused:false,days:2,ac:5,used:4})
 press(g,'offer:swap-solix')
 const first=structuredClone(g.retrofitChoice)
 const edit=()=>{
  press(g,'chooseLocation')
  assert.equal(g.phase,'deviceXY')
  assert.equal(g.dev,'solix')
  assert.ok(g.operation.paused)
  g.custom=defaultAnchor(g.plan,surfaces(g.plan).floor0,device(g.dev))
  const saved=persistSwap(g)
  assert.equal(saved.phase,'operation')
  assert.equal(saved.dev,'hms')
  assert.equal(saved.loc,1)
  assert.equal(saved.operation.paused,false)
  assert.equal(saved.swapLocation,undefined)
 }
 edit();finishSwapEdit(g,false)
 assert.deepEqual(g.retrofitChoice,first)
 edit();finishSwapEdit(g,true)
 const moved=structuredClone(g.retrofitChoice)
 assert.match(retrofitView(g),/data-rt-location="floor0" data-relocated="true"/)
 assert.equal(g.dev,'hms')
 assert.equal(retrofitBudget(g),before)
 edit();g.custom.x-=.4;finishSwapEdit(g,false)
 assert.deepEqual(g.retrofitChoice,moved)
 press(g,'keepLocation')
 assert.deepEqual(g.retrofitChoice,first)
 edit();finishSwapEdit(g,true)
 g.retrofitSwap.custom.x-=.1
 retrofitAction(g,'retrofit:buy:swap-solix')
 assert.equal(retrofitBudget(g),before)
 assert.match(retrofitView(g),/Angebot geändert/)
 press(g,'back')
 assert.equal(g.retrofitSwap,undefined)
 assert.deepEqual(g.operation,{stored:0,paused:false,days:2,ac:5,used:4})
})

test('Category filters retain only the selected extension. A reviewed bundle includes exactly the chosen pack type and quantity',()=>{
 for(const [dev,category,id,model,count] of [['hms','storage','swap-solix','bp2700',2],['solix','storage','pack-bp5000','bp5000',3],
  ['solix','hub','parallel-solix4','bp5000',2],['eco5','hub','parallel-eco5','stream5000',2]]){
  const g=fixture(dev),before=retrofitBudget(g)
  // The wall anchor is high enough for a microinverter but lacks the
  // vertical clearance for a stack. Use a user-chosen floor position.
  if(dev==='hms'){
   g.loc=3
   g.custom=defaultAnchor(g.plan,surfaces(g.plan).floor0,device(g.dev))
  }
  assert.match(retrofitView(g),/retrofit:optimizer/)
  assert.equal(currentUpgradeQuote(g),null)
  press(g,'category:panel')
  assert.doesNotMatch(retrofitView(g),/retrofit:offer:/)
  press(g,'category:'+category)
  assert.doesNotMatch(retrofitView(g),/data-rt-plan/)
  press(g,'offer:'+id)
  const initial=currentUpgradeQuote(g)
  assert.ok(initial)
  press(g,'packs:'+model+':'+count)
  const q=currentUpgradeQuote(g)
  assert.ok(q,dev+' · '+retrofitView(g).replace(/<[^>]+>/g,' ').slice(0,320))
  assert.equal(q.kind==='pack'?q.quantity:q.extraPacks,count)
  assert.equal(q.kind==='pack'?q.pack:q.extraPack,model)
  assert.ok(q.cents>initial.cents)
  assert.match(retrofitView(g),/retrofit:compareQuote/)
  assert.ok(retrofitView(g).includes('data-rt-total="'+q.cents+'"'))
  assert.equal(retrofitBudget(g),before)
  if(q.kind==='swap'){
   press(g,'packs:bp5000:0')
   assert.deepEqual(currentUpgradeQuote(g),q)
   press(g,'chooseLocation')
   assert.equal(currentUpgradeQuote(g),null)
   finishSwapEdit(g,false)
   assert.deepEqual(currentUpgradeQuote(g),q)
   press(g,'packs:bp5000:1')
   assert.equal(currentUpgradeQuote(g).extraPack,'bp5000')
   press(g,'packs:bp5000:0')
   assert.deepEqual(currentUpgradeQuote(g),initial)
   press(g,'packs:'+model+':'+count)
  }
  const cart={...g.retrofitCart}
  delete g.retrofitCart
  assert.equal(currentUpgradeQuote(g),null)
  retrofitAction(g,'retrofit:buy:'+id)
  assert.equal(retrofitBudget(g),before)
  g.retrofitCart=cart
  press(g,'buy:'+id)
  assert.equal(retrofitBudget(g),before-q.cents)
  assert.equal(g.retrofitCart,undefined)
  assert.equal(currentUpgradeQuote(g),null)
  press(g,'mail')
  assert.ok(retrofitView(g).includes(count+' × '))
 }
})

test('A quantity over budget can be reduced again or abandoned without reserving any money',()=>{
 const g=fixture('solix'),id='pack-bp2700'
 const unit=retrofitOptions(g).find(o=>o.id===id).cents
 g.receipt.start=g.receipt.cents+unit
 g.receipt.left=unit
 press(g,'offer:'+id)
 press(g,'packs:bp2700:2')
 assert.equal(currentUpgradeQuote(g),null)
 assert.match(retrofitView(g),/Restbudget reicht nicht/)
 assert.doesNotMatch(retrofitView(g),/retrofit:buy:|retrofit:compareQuote/)
 press(g,'packs:bp2700:1')
 assert.equal(currentUpgradeQuote(g).left,0)
 press(g,'back')
 assert.equal(g.retrofitCart,undefined)
 assert.equal(retrofitBudget(g),unit)
})

test('Comparing optimizers requires an explicit reviewed module selection',()=>{
 const g=fixture('hit10',[1,1,1,1,1,1])
 const helpers={B:(k,t)=>k+' '+t,H:t=>t,ico:k=>k}
 press(g,'close')
 g.operation.view='modules'
 tigoAction(g,'tigo:pick-2')
 tigoAction(g,'tigo:pick-4')
 assert.equal(currentUpgradeQuote(g),null)
 tigoAction(g,'tigo:review')
 const q=currentUpgradeQuote(g)
 assert.equal(q.kind,'tigo')
 assert.deepEqual(q.indices,[1,3])
 assert.match(tigoCard(g,{},helpers),/retrofit:compareQuote/)
 g.tigoReview.cents+=100
 assert.equal(currentUpgradeQuote(g),null)
 assert.doesNotMatch(tigoCard(g,{},helpers),/retrofit:compareQuote/)
})

test('A panel review covers the selected position and input even when the price stays the same',()=>{
 const g=fixture('solix'),before=retrofitBudget(g)
 assert.doesNotMatch(retrofitView(g),/retrofit:offer:panel-/)
 retrofitAction(g,'retrofit:offer:panel-joly')
 assert.equal(g.retrofitScreen,'shop')
 press(g,'plan')
 const option=panelQuote(g)
 assert.ok(option?.ok)
 for(const field of ['port','u','site']){
  press(g,'estimate')
  assert.match(retrofitView(g),/3 Module · 1\.500 Wp/)
  assert.match(retrofitView(g),/retrofit:compareQuote/)
  assert.deepEqual(currentUpgradeQuote(g),option)
  g.retrofitChoice[field]=null
  assert.equal(currentUpgradeQuote(g),null)
  assert.doesNotMatch(retrofitView(g),/retrofit:buy:/)
  retrofitAction(g,'retrofit:buy:'+option.id)
  assert.equal(retrofitBudget(g),before)
  assert.ok(!g.retrofit?.order)
  press(g,'back')
 }
 press(g,'estimate')
 press(g,'buy:'+option.id)
 assert.equal(retrofitBudget(g),before-option.cents)
})

test('A roof plan is editable until payment and closing it leaves the original garden and budget unchanged',()=>{
 const g=fixture('solix'),before=retrofitBudget(g),layout=structuredClone(g.plan.layout)
 press(g,'plan')
 assert.match(retrofitView(g),/data-rt-map data-site="garden"/)
 assert.doesNotMatch(retrofitView(g),/data-rt-quote|retrofit:buy:/)
 press(g,'site:pitch')
 const old=panelQuote(g)
 assert.ok(old.ok,old.reason)
 assert.match(retrofitView(g),/data-rt-piece="0"/)
 press(g,old.u>0?'move:left':'move:right')
 const q=panelQuote(g)
 assert.ok(q.ok,q.reason)
 assert.equal(Math.round(Math.abs(old.u-q.u)*100),10)
 assert.notEqual(q.metres,old.metres)
 retrofitAction(g,'retrofit:buy:'+q.id)
 assert.ok(!g.retrofit?.order)
 press(g,'estimate')
 const html=retrofitView(g)
 assert.match(html,/1 × KSENG Ziegeldach R059/)
 assert.match(html,/data-free-modules="6"/)
 assert.match(html,/je bis zu 2 Module im Spiel/)
 assert.ok(html.includes('data-metres="'+q.metres+'"'))
 assert.ok(html.includes('data-cents="'+q.cents+'"'))
 press(g,'back')
 assert.equal(g.retrofitPlan.slots[0].u,q.u)
 press(g,'close')
 assert.equal(g.retrofitPlan,undefined)
 assert.deepEqual(g.plan.layout,layout)
 assert.equal(retrofitBudget(g),before)
})

test('A batch quote preserves the selected quantity and checks every mount and input before payment',()=>{
 const g=fixture('solix'),before=retrofitBudget(g)
 assert.equal(retrofitView(g).match(/data-rt-qty="/g).length,8)
 press(g,'qty:8')
 retrofitAction(g,'retrofit:offer:panel-joly-8')
 assert.equal(g.retrofitScreen,'shop')
 press(g,'plan')
 assert.equal(retrofitView(g).match(/data-rt-piece="/g).length,8)
 press(g,'estimate')
 assert.match(retrofitView(g),/class="rt-error"/)
 assert.doesNotMatch(retrofitView(g),/retrofit:buy:/)
 press(g,'replan')
 press(g,'back')
 press(g,'qty:2')
 retrofitAction(g,'retrofit:offer:panel-joly')
 assert.equal(g.retrofitScreen,'shop')
 press(g,'plan')
 const first=structuredClone(g.retrofitPlan.slots[0])
 press(g,'panel:1')
 press(g,'turn:15')
 assert.equal(g.retrofitPlan.slots[1].yaw%90,15)
 assert.deepEqual(g.retrofitPlan.slots[0],first)
 press(g,'auto')
 press(g,'estimate')
 assert.match(retrofitView(g),/2 × KSENG Ballastsystem 20°/)
 assert.match(retrofitView(g),/4 Module · 2\.000 Wp/)
 press(g,'back')
 assert.equal(g.retrofitPanelQty,2)
 for(const field of ['mounts','allocation','materials']){
  press(g,'estimate')
  g.retrofitChoice[field]=null
  retrofitAction(g,'retrofit:buy:panel-joly-2')
  assert.equal(retrofitBudget(g),before)
  assert.ok(!g.retrofit?.order)
  press(g,'back')
 }
 press(g,'estimate')
 press(g,'buy:panel-joly-2')
 assert.equal(g.retrofit.order.qty,2)
 assert.equal(g.retrofit.order.mounts,2)
 assert.equal(g.retrofit.order.connections,2)
 assert.equal(g.built.length,2)
})

test('Device selection covers the four-module overlap, two microinverters, single banks and large string systems',()=>{
 const B=(key,label,icon,style,disabled)=>'<button data-do="'+key+'"'+(disabled?' disabled':'')+'>'+label+'</button>'
 const {devices}=studio({B,owned:id=>id!=='eco5',badge:x=>x,H:x=>x})
 for(const count of [1,2,3,4,5,6,7,8,9,10,11,12,13,16,24]){
  const plan={...defaultPlan('garden'),count}
  fitQuantity(plan);ensure(plan)
  const html=devices({plan,planning:true})
  assert.equal(html.includes('data-do="dev:eco5">'),count<=12)
  assert.doesNotMatch(html,/Werkstatt freischalten|Freischaltungen/)
  assert.equal(html.includes('data-do="dev:solix4">'),count<=12)
  assert.equal(html.includes('data-do="dev:solix">'),count<=8)
  assert.equal(html.includes('data-do="dev:hmsduo">'),count>=4&&count<=8)
  assert.equal(html.includes('data-do="dev:hmsmix">'),count>=4&&count<=6)
  assert.equal(html.includes('data-do="dev:hms2000">'),count<=4)
  if(count>=4&&count<=8){
   assert.match(html,/Zwei Mikrowechselrichter · ohne Smart Meter/)
   assert.ok(html.includes(euros(498)))
   if(count<=6)assert.ok(html.includes(euros(388)))
  }
  if(count>=12)assert.match(html,/data-do="dev:huawei/)
  if(count>=9&&count<=12){
   assert.ok(html.indexOf('dev:solix4')<html.indexOf('dev:hit'))
   assert.ok(html.indexOf('dev:eco5')<html.indexOf('dev:hit'))
  }
  assert.doesNotMatch(html,/Power Dock|STREAM Gateway|NaN|undefined/)
  if(count>4)assert.match(html,/data-do="dev:hit/)
  if(count<4||count>12)continue
  for(const id of ['solix4','eco5']){
   assert.ok(html.includes('1 × '+device(id).name))
   assert.ok(html.includes(euros(device(id).euro)))
  }
  if(count>4)assert.match(html,/4 parallele MPPT-Gruppen/)
 }
})

test('A mixed or paired HMS quote uses local inputs and keeps both units meter-free',()=>{
 for(const [id,cables,qty] of [['hmsmix',[1,2,3,4],2],['hmsduo',[1,2,5,6],4]]){
  const g=fixture(id,cables)
  assert.ok(g.receipt.items.every(i=>!i.meter))
  press(g,'qty:'+qty);press(g,'plan');press(g,'site:pitch');press(g,'estimate')
  const html=retrofitView(g)
  assert.match(html,/Gerät 2 · HMS-2000-4WB/)
  if(id==='hmsduo')assert.match(html,/Gerät 1 · HMS-2000-4WB/)
  assert.match(html,/PV-Eingänge 3, 4/)
  assert.doesNotMatch(html,/Smart Meter|PV-Eingänge [5-8]|Strang/)
 }
})

test('Adding panels to one bank shows free module slots and group counts, with separate optional main units',()=>{
 for(const dev of ['solix4','eco5']){
  const g=fixture(dev)
  assert.match(retrofitView(g),/Zweites Hauptgerät · optional/)
  press(g,'qty:3');press(g,'plan');press(g,'site:pitch');press(g,'estimate')
  const review=retrofitView(g)
  assert.match(review,/data-free-modules="10"/)
  assert.match(review,/7 Module/)
  assert.equal(review.match(/MPPT-Gruppe [1-4]/g)?.length,4)
  assert.doesNotMatch(review,/Strang|Freie PV-Eingänge|Power Dock|STREAM Gateway/)
  press(g,'buy:panel-joly-3')
  press(g,'mail')
  press(g,'next:unread:0')
  const o=g.retrofit.order
  for(const phase of ['delivery','unpack','isolate','place']){
   assert.equal(o.phase,phase)
   assert.ok(retrofitStep(g,phase))
  }
  assert.match(retrofitView(g),/MPPT-Gruppe [1-4]/)
  assert.doesNotMatch(retrofitView(g),/Strang|PV-Eingang/)
 }
})

test('Each action waits for its own animation and a second click cannot connect a different input',()=>{
 assert.doesNotMatch(retrofitView(fixture()),/Werkstatt freischalten/)
 for(const [dev,id,hub] of [['hms','swap-eco5'],['solix','pack-bp2700'],['solix4','parallel-solix','dock'],
  ['eco','parallel-eco','cable'],['eco5','parallel-eco5','gateway']]){
  const g=fixture(dev)
  if(hub)assert.ok(retrofitView(g).includes('data-hub="'+hub+'"'))
  press(g,'offer:'+id)
  press(g,'buy:'+id)
  press(g,'mail')
  press(g,'next:unread:0')
  assert.doesNotMatch(retrofitView(g),/data-rt-next/)
  const o=g.retrofit.order
  assert.ok(retrofitStep(g,'delivery'))
  const bar={},button={},heading={},dom={querySelector:s=>s==='[data-rt-progress]'?bar:s==='[data-rt-next]'?button:heading}
  let count=0
  while(g.retrofit.order&&count++<15){
   const key='next:'+o.phase+':'+o.connected
   if(o.kind==='swap'){
    const expected={collect:'Zum Montageort gehen',approach:'Paket auspacken',isolate:'Alte Leitungen lösen',
     disconnect:'Altgerät abnehmen',remove:'Speicher montieren',grid:'Freigabe einholen'}
    if(expected[o.phase])assert.ok(retrofitView(g).includes(expected[o.phase]))
   }
   o.progress=.65;paintRetrofit(g,dom)
   assert.equal(bar.value,.65);assert.ok(button.disabled)
   const auto=o.kind==='swap'&&['grid','test'].includes(o.phase)
   if(auto)assert.equal(retrofitAction(g,'retrofit:'+key),false)
   else press(g,key)
   assert.equal('next:'+o.phase+':'+o.connected,key)
   o.progress=1;paintRetrofit(g,dom)
   assert.ok(!button.disabled)
   if(o.phase==='connect')assert.match(heading.textContent,/verbunden$/)
   if(auto){
    assert.doesNotMatch(retrofitView(g),/data-rt-next/)
    if(o.phase==='grid')assert.match(retrofitView(g),/data-ac-plug/)
    assert.ok(retrofitAction(g,'retrofit:'+key,true))
   }else press(g,key)
   const snapshot=structuredClone(g)
   retrofitAction(g,'retrofit:'+key)
   assert.deepEqual(g,snapshot)
  }
  assert.equal(g.retrofitScreen,'done')
  press(g,'done')
  assert.equal(retrofitView(g),'')
 }
})
