import {test} from 'node:test'
import assert from 'node:assert/strict'
import {config,defaultPlan,device,free,reward} from '../src/rules.js'
import {stringMap} from '../src/wiring.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {quote,pay,partsList,restoreOffer,chooseMeter} from '../src/purchase.js'
import {meterFor,installedMeter,meterOptions,meterMatch,meters,meterIdOf,meterFamily} from '../src/smart-meter.js'
import {languages,dictionary} from '../src/languages.js'
import {readings} from '../src/locale-readings.js'
import lexicon from '../src/lexicon.json' with {type:'json'}
import {meterGuide,meterList} from '../web-trial-20261225/meter.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {retrofitOrder,retrofitStep,restoreRetrofit} from '../src/retrofit.js'
import {fromGame} from '../src/lab-project.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}

const anker='Anker SOLIX Smart Meter Gen 2',hit='Hoymiles HIT · Set-Zähler + CT'
const reopen=g=>JSON.parse(JSON.stringify(g))
test('Exact HIT and Shelly models survive every locale, including commissioning and legacy receipts',()=>{
 const label='Shelly Pro EM-50',model='Hoymiles Meter-1T-G3 · RS485'
 for(const dev of ['sxt500','sxt500pro'])assert.equal(meterFor(dev,'em50'),label)
 for(const dev of ['hit10','hit12b','hit15','hit20b'])assert.equal(meterMatch(dev,'hit').note,model)
 const old='Shelly EM-50'
 assert.equal(meterIdOf(old),'em50')
 assert.equal(meterFamily(old),'Shelly')
 const saved={dev:'sxt500',checked:true,receipt:{model:'sxt500',meterId:'em50',items:[{meter:true,label:old}]}}
 assert.equal(installedMeter(saved),old)
 assert.equal(meterIdOf(installedMeter(saved)),meterIdOf(label))
 const guide=meterGuide({smartPage:2,receipt:{model:'hit10',meterId:'hit',items:[{meter:true,label:hit}]}},()=>'')
 const simulation='Die Kopplung wird nur simuliert.'
 assert.ok(guide.includes('>'+model+'</span> <span>'+simulation+'</span>'))
 const captions=lexicon.find(r=>r[0]===simulation),sets=lexicon.find(r=>r[0]==='Set-Zähler + CT')
 const d=dictionary(lexicon)
 for(const [i,[code]] of languages.entries()){
  d.use(code)
  const local=s=>readings(d.translate(s),s,code)
  assert.equal(local(model),model,code)
  assert.equal(local(label),label,code)
  assert.equal(local(hit),'Hoymiles HIT · '+sets[i],code)
  assert.equal(local(simulation),captions[i],code)
 }
})
const lab=g=>fromGame(g,config(g),catalog).meter
function checkout(dev,count){
 const plan={...defaultPlan('garden'),count}
 fitQuantity(plan);ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
 offer.checked=true
 return {phase:'order',planning:true,plan,offer,dev,loc:1,tracks:[],bends:[]}
}
function commission(dev,count){
 const g=checkout(dev,count)
 g.receipt=pay(g)
 assert.ok(g.receipt)
 Object.assign(g,{phase:'check',planning:false,ac:true,checked:false,
  built:g.plan.layout.map(x=>({model:x.model,shade:0})),cables:device(dev).strings?
   stringMap(count,dev).map(i=>i+1):g.plan.layout.map((_,i)=>i+1),
  miss:{safety:0,fix:0,wire:0}})
 assert.equal(installedMeter(g),'')
 assert.equal(lab(g),'')
 g.checked=true
 g.result=reward(free(),g)
 assert.ok(g.result.ok&&g.result.annual>0)
 assert.equal(g.result.power,500*count)
 g.phase='operation'
 g.operation=newOperation({...config(g),weather:'clear'})
 return g
}

test('Single and paired HMS systems pay, pass the system check and generate without a smart meter',()=>{
 for(const [dev,count] of [['hms',2],['hms4',4],['hms2000',4],['hmsmix',6],['hmsduo',8]]){
  const g=reopen(commission(dev,count))
  assert.equal(meterFor(dev),'')
  assert.equal(g.receipt.items.some(x=>x.meter),false)
  assert.doesNotMatch(partsList(g.receipt,2),/Smart Meter/i)
  assert.equal(installedMeter(g),'')
  assert.equal(lab(g),'')
  const run=liveMeter(config(g),g.operation)
  run.advance(720)
  assert.ok(run.read().net.pv>0)
 }
})

test('Storage kits including AC-coupled HMS and large HIT systems include one free meter',()=>{
 for(const [dev,count,label] of [['solix',2,anker],['solix4',2,anker],['hiAC',2,'Hoymiles HMeter-CT-T120-RW'],
  ['eco5',2,'EcoFlow Smart Meter'],['hit10',5,hit],['hit10b',5,hit],['huawei15',13,'Huawei DTSU666-H'],['huawei15b',13,'Huawei DTSU666-H']]){
  const g=checkout(dev,count)
  const paid=pay(g)
  assert.equal(meterFor(dev),label)
  const rows=paid.items.filter(x=>x.meter)
  assert.equal(rows.length,1)
  const [{group,qty,cents,price}]=rows
  assert.deepEqual([rows[0].label,group,qty,cents,price],[label,2,1,0,0])
  assert.match(partsList(paid,2),/inklusive/)
  assert.equal(paid.cents,paid.items.filter(x=>!x.meter).reduce((sum,x)=>sum+x.cents,0))
 }
 const active=commission('solix',2)
 assert.equal(installedMeter(active),anker)
 assert.equal(lab(reopen(active)),anker)
 const huawei=reopen(commission('huawei15b',13))
 assert.equal(installedMeter(huawei),'Huawei DTSU666-H')
 assert.equal(lab(huawei),'Huawei DTSU666-H')
})

test('A stale unpaid meter is corrected before payment, paid receipts remain untouched through a storage swap',()=>{
 const pending=checkout('hms',1),old={meter:true,label:'Gen 2',group:2,qty:1,price:0,cents:0}
 pending.offer.items.push(old)
 assert.equal(pay(pending),false)
 restoreOffer(pending)
 assert.equal(pending.offer.items.some(x=>x.meter),false)
 assert.equal(pending.offer.checked,false)
 const g=commission('hms',1)
 const receipt=structuredClone(g.receipt)
 assert.ok(retrofitOrder(g,'swap-solix'))
 for(let i=0;i<15&&g.retrofit.order;i++){
  assert.equal(installedMeter(g),'')
  const {phase,connected}=g.retrofit.order
  assert.ok(retrofitStep(g,phase,connected),phase)
 }
 const saved=reopen(g)
 assert.equal(saved.retrofit.order,null)
 assert.ok(restoreRetrofit(saved))
 assert.equal(installedMeter(saved),anker)
 assert.equal(lab(saved),anker)
 assert.deepEqual(saved.receipt,receipt)
})

test('Every compatible meter carries into exactly one invoice line, commissioning and the lab at unchanged cost',()=>{
 for(const [dev,count] of [['solix',2],['solix4',2],['hiX',2],['hiAC',2],['zen',2],['sf2400pro',2],
  ['eco',2],['eco5',2],['sxt500',4],['sxt500pro',4],['hit10',5],['huawei15',13],['huawei15b',13],['huawei5map0',12]]){
  const g=checkout(dev,count),total=g.offer.cents,left=g.offer.left
  assert.ok(meterOptions(dev).length,dev)
  const list=meterList(dev,g.offer.meterId)
  for(const key of Object.keys(meters)){
   const valid=meterOptions(dev).includes(key)
   assert.equal(list.includes('data-pick-meter="'+key+'"'),valid,dev+' '+key)
   assert.equal(chooseMeter(g,key),valid)
   if(!valid)continue
   assert.equal(pay(g),false)
   assert.equal(g.offer.checked,false)
   g.offer.checked=true
   const receipt=pay(g)
   assert.equal(receipt.meterId,key)
   assert.deepEqual(receipt.items.filter(i=>i.meter).map(i=>i.label),[meters[key]])
   assert.deepEqual([receipt.cents,receipt.left],[total,left])
   const saved=reopen({...g,receipt,checked:true})
   assert.equal(installedMeter(saved),meters[key])
   assert.ok(meterGuide(saved,()=>'').includes(meters[key]))
   assert.equal(chooseMeter(saved,key),false)
  }
 }
})

test('Unknown combinations cannot be bought, including stale, forged and changed selections',()=>{
 assert.equal(meterMatch('solix4','ir','dock').status,'incompatible')
 assert.equal(meterMatch('solix4','dtsu').status,'incompatible')
 assert.equal(meterMatch('solix4','ct').status,'unknown')
 assert.equal(meterMatch('solix','pro63').status,'incompatible')
 assert.equal(meterMatch('sf2400pro','pro63').status,'compatible')
 assert.equal(meterMatch('sbmaxac','ir').status,'unknown')
 assert.match(meterMatch('solix','pro').note,/Shelly Cloud/)
 assert.match(meterMatch('solix','ir').note,/Eigenverbrauch/)
 assert.match(meterMatch('huawei15','dtsu71').note,/SPC200/)
 assert.equal(meterMatch('huawei5map0','dtsu71').status,'compatible')
 const g=checkout('solix4',2)
 g.plan.meterId='ir'
 assert.equal(pay(g),false)
 restoreOffer(g)
 assert.equal(g.offer.meterId,'ir')
 g.offer.checked=true
 g.offer.meterId='dtsu'
 g.offer.items.find(i=>i.meter).label=meters.dtsu
 assert.equal(pay(g),false)
 assert.equal(quote({...g.plan,meterId:'dtsu'},g.dev,g.offer.lengths),null)
 const legacy=checkout('eco5',2)
 legacy.receipt=pay(legacy)
 delete legacy.receipt.meterId
 legacy.receipt.items.find(x=>x.meter).label='Smart Meter · Funk · Spielmodell'
 const old=reopen(legacy.receipt)
 restoreOffer(legacy)
 assert.deepEqual(legacy.receipt,old)
 assert.equal(installedMeter({...legacy,checked:true}),'Smart Meter · Funk · Spielmodell')
})
