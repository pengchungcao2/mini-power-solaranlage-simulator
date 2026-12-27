import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {device,mod,defaultPlan,config} from '../src/rules.js'
import {regular,problems} from '../src/layout.js'
import {objectAnchor} from '../src/parcel.js'
import {shellMetrics,surfaces,defaultAnchor} from '../src/surfaces.js'
import {installedPose} from '../src/retrofit-layout.js'
import {installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {stringMap,wiring} from '../src/wiring.js'
import {mkdirSync,writeFileSync} from 'node:fs'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {retrofitOrder,retrofitStep,startPanelPlan,panelQuote} from '../src/retrofit.js'
import {newOperation,liveMeter,resetOperation} from '../src/operation.js'
import {enterHome,addItem,removeItem,maxDevices,watts} from '../src/room-plan.js'
import {gameSlots} from '../src/game-saves.js'
import {downloadReport,operationReport} from '../src/operation-report.js'
import {ensureHouseDesign,editHouse} from '../src/house-design.js'
import {roomOf} from '../src/room-plan.js'
import {operationEconomics,planEconomics} from '../src/economics.js'

const plan={...defaultPlan('garden'),houseType:'duplex',budget:15000}
ensure(plan)
const offer=quote(plan,'hms',{complete:true,net:6,dc:[3,3]})
offer.checked=true
const receipt=pay({phase:'order',planning:true,plan,offer,dev:'hms'})
const g={phase:'operation',plan,receipt,dev:'hms',ac:true,checked:true,tracks:[],bends:[],loc:1,
 built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[2,1]}
g.operation=newOperation(config(g))
const s=g.operation
enterHome(s,plan)
function install(id){
 assert.ok(retrofitOrder(g,id),id+' '+(panelQuote(g)?.reason??''))
 const o=g.retrofit.order
 for(let i=0;i<15&&g.retrofit.order;i++)assert.ok(retrofitStep(g,o.phase,o.connected))
 assert.equal(o.phase,'done')
}
function check(project){
 const before=structuredClone(project)
 const bytes=operationReport(project),doc=new TextDecoder().decode(bytes)
 assert.deepEqual(project,before)
 const xref=Number(doc.match(/startxref\n(\d+)/)[1])
 assert.equal(doc.slice(xref,xref+4),'xref')
 for(const [i,[,offset]] of [...doc.matchAll(/(\d{10}) 00000 n/g)].entries()){
  assert.ok(doc.slice(Number(offset)).startsWith(i+1+' 0 obj'))
 }
 assert.ok(!/NaN|undefined|Infinity/.test(doc))
 assert.ok(doc.includes('Energiebericht')&&doc.includes('Haushaltsger')&&doc.includes('Installierte Anlage'))
 assert.ok(doc.includes('Jahresprognose'))
 const annual=operationEconomics(project).projection
 if(annual){
  assert.equal(annual.months.length,12)
  assert.ok(doc.includes(annual.days+' Tage ab Modellstart'))
  assert.ok(doc.includes('Prognose umfasst '+annual.days+' Tage'))
  const compare=doc.indexOf('Was bringt die Nachr')
  if(compare>=0){
   const number=annual.annual.toLocaleString('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})
   assert.ok(doc.slice(compare,compare+1700).includes(number),'one baseline for annual graph and upgrades')
  }
  for(const key of ['ac','used','load','grid','feed','saved']){
   assert.ok(Math.abs(annual.months.reduce((sum,m)=>sum+m[key],0)-annual[key==='saved'?'annual':key])<1e-7)
  }
 }
 return {bytes,doc}
}
const jolyCase=structuredClone(g)
jolyCase.built[0].model='joly'
assert.ok(check(jolyCase).doc.includes('14,92 A am MPP. HMS-800-2WB: 14 A'))
// A legacy simulation can have no bill and no individual energy records.
const legacy=structuredClone(g)
delete legacy.receipt
for(const prop of ['start','charged','discharged','home','removedDevices'])delete legacy.operation[prop]
const old=check(legacy)
assert.ok(old.doc.includes('Beginn nicht erfasst')&&old.doc.includes('k. A.'))
assert.ok(old.doc.includes('nicht mehr zuordenbare Energie'))
enterHome(legacy.operation,plan)
removeItem(legacy.operation,legacy.operation.home.find(a=>a.type==='tv'))
assert.equal(legacy.operation.removedDevices.complete,false)
assert.ok(check(legacy).doc.includes('nicht mehr zuordenbare Energie'))
install('swap-solix4')
startPanelPlan(g,'pitch',3)
install('panel-joly-3')
install('pack-bp2700')
for(const a of s.home)if(['tv','pc','fridge','kettle','washer'].includes(a.type))a.program=true
const meter=liveMeter(config(g),s)
const past=[addItem(s,'lamp'),addItem(s,'lamp'),addItem(s,'dish')]
for(const a of past)s.active.push(a.id)
meter.advance(60)
const firstHour=s.load
for(const a of past){removeItem(s,a);removeItem(s,a)}
assert.equal(s.load,firstHour)
assert.equal(s.removedDevices.byType.lamp.count,2)
assert.ok(Math.abs(s.removedDevices.byType.lamp.energy-.024)<1e-10)
assert.ok(Math.abs(s.removedDevices.byType.dish.energy-.630)<1e-10)
assert.equal(addItem(s,'lamp').energy,0)
removeItem(s,s.home.find(a=>a.type==='lamp'),{discard:true})
removeItem(s,s.home.find(a=>a.type==='book'))
assert.equal(s.removedDevices.byType.lamp.count,2)
assert.equal(Object.keys(s.removedDevices.byType).length,2)
meter.advance(35*1440+12*60+17)
const {doc,bytes}=check(g)
assert.ok(doc.includes('Was bringt die Nachr')&&doc.includes('Zuzahlung')&&doc.includes('Mehrverbrauch'))
assert.ok(doc.includes('Belegungsplan')&&doc.includes('Montagematerial nach Fl')&&doc.includes('H1Z2Z2-K'))
// Arbitrary origin in the middle of a month. Its two fragments must form
// exactly one monthly entry and preserve the original forecast.
const year=structuredClone(g)
year.operation.calendar='civil'
assert.ok(resetOperation(year,2031,3,13,681))
year.operation.autoEvents=false
year.operation.paused=false
const projection=operationEconomics(year).projection
assert.equal(projection.days,366)
const fixed=structuredClone(year)
delete fixed.operation.calendar
assert.equal(operationEconomics(fixed).projection.days,365)
assert.ok(check(fixed).doc.includes('365 Tage ab Modellstart'))
liveMeter(config(year),year.operation).advance(366*1440)
const leapReport=check(year).doc
assert.ok(leapReport.includes('366 T. 00:00 Std.')&&leapReport.includes('366 Tage ab Modellstart'))
assert.ok(leapReport.includes('kWh je 365 Tage plus Ger'))
for(const key of ['ac','used','load','grid','feed'])assert.ok(Math.abs(year.operation[key]-projection[key])<1e-6,key)
assert.ok(doc.includes('Entfernte Ger')&&doc.includes('0,024')&&doc.includes('0,630')&&doc.includes('0,654'))
const store=new Map(),slots=gameSlots('test',()=>({getItem:k=>store.get(k)??null,setItem:(k,v)=>store.set(k,v)}))
assert.ok(slots.write('free',1,g,null))
const saved=slots.read('free',1).game
assert.deepEqual(saved.operation.removedDevices,s.removedDevices)
assert.deepEqual(check(saved).bytes,bytes)
assert.ok(resetOperation(saved,2030,8,2,17))
assert.deepEqual(saved.operation.removedDevices,{complete:true,byType:{}})
assert.ok(!check(saved).doc.includes('Entfernte Ger'))
assert.ok(doc.includes('Gutschrift')&&doc.includes('BP2700')&&doc.includes('Steildach'))
const bundled=structuredClone(g)
bundled.retrofitCart={id:'pack-bp2700',quantity:3}
assert.ok(retrofitOrder(bundled,'pack-bp2700'))
for(let i=0;i<10&&bundled.retrofit.order;i++){
 const o=bundled.retrofit.order
 assert.ok(retrofitStep(bundled,o.phase,o.connected))
}
assert.ok(!bundled.retrofit.order)
assert.ok(check(bundled).doc.includes('1.824,00'),'the three packed modules share one invoice row')
const de=n=>n.toLocaleString('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})
const paid=receipt.cents+g.retrofit.history.reduce((sum,o)=>sum+o.cents,0)
assert.equal(operationEconomics(g).investment,paid/100)
assert.ok(doc.includes(de(paid/100))&&doc.includes(de(s.used*plan.rate)))
assert.ok(doc.includes(de(s.ac))&&doc.includes(de(s.grid)))
assert.ok(s.home.some(a=>a.energy>0))
assert.ok(doc.includes(s.home.find(a=>a.type==='fridge').energy.toLocaleString('de-DE',{minimumFractionDigits:3,maximumFractionDigits:3})))
// A later purchase must leave the first payback amount distinct from today's total.
const later=structuredClone(g)
later.operation.autoEvents=false
liveMeter(config(later),later.operation,receipt.cents).advance(365*1440)
const firstDay=later.operation.firstPayback.day
assert.ok(firstDay>35&&firstDay<=401)
liveMeter(config(later),later.operation,paid)
const pastReport=check(later)
if(process.argv.includes('--preview-history')){
 mkdirSync('tmp/pdfs',{recursive:true})
 writeFileSync('tmp/pdfs/first-return.pdf',pastReport.bytes)
}
assert.ok(pastReport.doc.includes('Erstmals amortisiert')&&pastReport.doc.includes('Tag '+firstDay)&&pastReport.doc.includes(de(receipt.cents/100)))
assert.equal((pastReport.doc.match(/\/Type \/Page /g)||[]).length,(doc.match(/\/Type \/Page /g)||[]).length)
const full=structuredClone(g)
full.operation.level=1
while(full.operation.home.filter(watts).length<maxDevices)assert.ok(addItem(full.operation,'lamp'))
assert.ok(check(full).doc.includes('Stehleuchte 18'))

// Check the browser download contract without printing or launching a browser.
const anchor={click(){this.clicked=true},remove(){this.removed=true}}
let cleanup
const timeout=globalThis.setTimeout
try{
 globalThis.document={body:{append(el){assert.equal(el,anchor)}},createElement(tag){assert.equal(tag,'a');return anchor}}
 globalThis.setTimeout=fn=>{cleanup=fn}
 downloadReport(g)
 assert.ok(anchor.clicked&&anchor.removed&&anchor.download.endsWith('.pdf'))
 const result=await fetch(anchor.href)
 assert.equal(result.headers.get('content-type'),'application/pdf')
 assert.deepEqual(new Uint8Array(await result.arrayBuffer()),bytes)
}finally{
 globalThis.setTimeout=timeout
 delete globalThis.document
 cleanup?.()
}
// A large pitched roof and an indoor 12-module bank exercise the actual
// routing engine, including a hand-set bend, spare areas and full strings.
function plannedReport(big){
 const n=big?40:12,dev=big?'hit20':'solix4'
 const plan={...defaultPlan(big?'pitch':'flat'),houseType:big?'family':'bungalow',count:n,width:big?15:11,depth:big?11.8:8}
 plan.layout=regular(plan,big?10:4)
 const d=device(dev),wx=shellMetrics(plan),faces=surfaces(plan,wx)
 if(big){
  plan.scenery=['chimney','skylight','zone'].map((kind,i)=>objectAnchor(plan,faces.roof,
    {kind,scale:.82,yaw:0,variant:0,...(kind==='zone'?{w:2.4,d:1.15}:{})},[-4,0,4][i],4.8))
 }else{
  plan.scenery=[objectAnchor(plan,faces.roof,{kind:'zone',w:1.9,d:1.2,variant:0},2,3.8)]
 }
 assert.equal(problems(plan).msg,'')
 const built=plan.layout.map(x=>({model:x.model,shade:0})),cables=stringMap(n,dev).map(i=>i+1)
 const g={plan,built,cables,dev,loc:big?1:3,custom:big?null:defaultAnchor(plan,faces.floor0,d),
  ac:true,checked:true,tracks:[],bends:[]}
 const {pose,anchor}=installedPose(g,faces,d)
 const points=plan.layout.map(slot=>panelTerminal(installedPanel(plan,slot,mod(slot.model)),false,plan.id))
 if(!big)g.bends[0]=[{x:-4,y:wx.flatY,z:-3,face:'roof'}]
 const lengths=wiring(g,wx,points,new Vector3(1.11,1.09,.25),pose,anchor,d).lengths()
 assert.ok(Number.isFinite(lengths.total))
 const offer=quote(plan,dev,lengths)
 assert.ok(offer)
 offer.checked=true
 g.receipt=pay({...g,phase:'order',planning:true,offer})
 assert.ok(g.receipt)
 g.phase='operation'
 g.operation=newOperation(config(g))
 enterHome(g.operation,plan)
 g.operation.active.push('fridge')
 liveMeter(config(g),g.operation).advance(8650)
 const out=check(g)
 assert.ok(out.doc.includes('Sperrfl')&&out.doc.includes('Kabelwege und Eing'))
 assert.ok(out.doc.includes(lengths.pv.toLocaleString('de-DE',{minimumFractionDigits:3,maximumFractionDigits:3})))
 if(big){
  for(const word of ['Kamin','Dachfenster','M40','Strang 4','Schienenprofil','Dachhaken'])assert.ok(out.doc.includes(word),word)
  assert.ok(!out.doc.includes('berstromgefahr'))
 }else{
  for(const word of ['Wegpunkt','Erdgeschoss','berstromgefahr','Nicht nachbauen!','MPPT 4'])assert.ok(out.doc.includes(word),word)
 }
 return out.bytes
}
const large=plannedReport(true),indoor=plannedReport(false)
const designed=structuredClone(g)
designed.plan.houseType='duplex'
const model=ensureHouseDesign(designed.plan)
designed.plan.facade='klinker'
model.finish.wall='sage'
model.finish.floor='walnut'
model.finish.roof='slate'
const unit=model.home.find(a=>a.type==='tv')
const origin=roomOf(unit,model)
assert.ok(editHouse(model,unit.level,{kind:'room',id:origin.id,label:'Lesezimmer'}).ok)
const baseline=planEconomics(designed,offer)
assert.ok(editHouse(model,unit.level,{kind:'item',id:unit.id,program:true,from:610,to:1125,watts:340}).ok)
const filled=planEconomics(designed,offer)
assert.ok(baseline.annual<filled.annual)
designed.operation=newOperation(config(designed))
enterHome(designed.operation,designed.plan)
liveMeter(config(designed),designed.operation).advance(8650)
const printDesign=check(structuredClone(designed))
for(const phrase of ['Grundriss im Erdgeschoss','Grundriss im Obergeschoss','Klinker','Schiefergrau','Nussbaum','Lesezimmer'])assert.ok(printDesign.doc.includes(phrase),phrase)
if(process.argv.includes('--house'))writeFileSync('tmp/pdfs/WebHausatelier.pdf',printDesign.bytes)
if(process.argv.includes('--sample')){
 mkdirSync('output/pdf',{recursive:true})
 writeFileSync('output/pdf/Mini-Power-Energiebericht.pdf',bytes)
 writeFileSync('output/pdf/Mini-Power-Steildach-40.pdf',large)
 writeFileSync('output/pdf/Mini-Power-Flachdach-12.pdf',indoor)
}
console.log('Operation PDF passed · '+bytes.length+' bytes · '+(doc.match(/\/Type \/Page /g)||[]).length+' pages')

