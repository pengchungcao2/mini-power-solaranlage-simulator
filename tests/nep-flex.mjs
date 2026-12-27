import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,Group,Vector3,MeshStandardMaterial} from 'three'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {config,defaultPlan,devicesFor,device,mod,ready,supports} from '../src/rules.js'
import {setHouse} from '../src/house-types.js'
import {ensure} from '../src/layout.js'
import {studio} from '../src/studio.js'
import {meterFor} from '../src/smart-meter.js'
import {deviceCents,quote,pay} from '../src/purchase.js'
import {defaultAnchor,housing,surfaces,shellMetrics} from '../src/surfaces.js'
import {installedPose} from '../src/retrofit-layout.js'
import {panelTerminal,installedPanel} from '../src/lab-spatial.js'
import {fromGame} from '../src/lab-project.js'
import {wiring} from '../src/wiring.js'
import {routeLead,seatLead} from '../src/lead-installation.js'
import {outletWorld} from '../src/ac-outlet.js'
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {equipment,unpackedEquipment}=await import('../src/equipment.js')
const {freight}=await import('../src/delivery-cargo.js')
hooks.deregister()
const id='bdm600x',d=device(id)
const build=site=>{
 const p=setHouse({...defaultPlan(site),flow:1,count:2,model:'flex'},site==='balcony'?'apartment':'family')
 ensure(p)
 return p
}
const ui=studio({H:(a,b)=>a+b,B:(key,text)=>key+text,badge:a=>a})
test('NEP 82001 is available for exactly two flexible panels',()=>{
 const ref=catalog.inverters.find(entry=>entry.id===id)
 assert.deepEqual([d.sku,d.name,d.ports,d.watts,d.acPeakVA,d.pvWatts,deviceCents(id)],
  [ref.sku,ref.name,ref.mppt,ref.acOut,ref.acPeakVA,ref.pvMax,ref.price*100])
 assert.equal(meterFor(id),'')
 assert.deepEqual(d.size,[.227,.132,.05])
 for(const p of [build('balcony'),build('fence')]){
  assert.ok(ready(p)&&supports(p,d))
  assert.equal(devicesFor(p).filter(x=>x.id===id).length,1)
  assert.match(ui.devices({plan:p}),/dev:bdm600x.*600 VA/)
  for(const plan of [{...p,count:1},{...p,count:3},{...p,count:4},{...p,id:'park'},
   {...p,layout:[p.layout[0],{...p.layout[1],model:'joly'}]},defaultPlan('garden')]){
   assert.ok(!supports(plan,d))
   assert.ok(!ui.devices({plan}).includes('dev:bdm600x'))
  }
 }
})
for(const site of ['fence','balcony'])test(site+' · two routed PV inputs, invoice, insertion and lab handoff',()=>{
 const plan=build(site),wx=shellMetrics(plan),faces=surfaces(plan,wx)
 const g={plan,dev:id,loc:3,cables:[1,2],ac:true,planning:true,phase:'order',
  built:plan.layout.map(x=>({model:x.model})),custom:defaultAnchor(plan,site==='balcony'?faces.balcony:faces.ground,d)}
 const {pose,anchor}=installedPose(g,faces,d)
 const points=plan.layout.map(p=>panelTerminal(installedPanel(plan,p,mod(p.model)),false,site))
 const loom=wiring(g,wx,points,outletWorld(plan,wx).point,pose,anchor,d)
 for(let j=0;j<2;j++){
  const path=loom.run(j)
  assert.ok(path.available)
  assert.ok(path.pts.at(-1).distanceTo(pose.port(j))<1e-6)
  assert.ok(Math.abs(path.mc4.up.dot(path.mc4.axis))<1e-6)
 }
 assert.ok(loom.run('ac').available)
 g.offer=quote(plan,id,loom.lengths())
 assert.ok(g.offer)
 assert.deepEqual(g.offer.items.filter(x=>x.group===2).map(x=>[x.sku,x.cents]),[['82001',4900]])
 g.offer.checked=true
 g.receipt=pay(g)
 assert.ok(g.receipt)
 plan.design={cables:g.cables,dev:id}
 Object.assign(g,{cables:[null,null],phase:'wire',assemblyDevice:true,readyAC:false,ac:false})
 for(const port of [1,2]){
  assert.equal(routeLead(g),true)
  assert.equal(seatLead(g,3-port),false)
  assert.equal(seatLead(g,port),true)
 }
 assert.ok(g.readyAC)
 const c=config(g)
 assert.deepEqual([c.watts,c.kwh,c.model,...c.panels.map(x=>x.wp)],[600,0,d.name,250,250])
 const lab=fromGame(g,c,catalog)
 assert.deepEqual([lab.rigs[0].inv,lab.rigs[0].bat,lab.limit],[id,'',600])
})
test('NEP body, cargo and cable endpoints share dimensions and positions',t=>{
 const previous=globalThis.document,gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(previous)globalThis.document=previous;else delete globalThis.document})
 const h=housing(d)
 for(const make of [equipment,unpackedEquipment]){
  const model=make(new Group(),d),body=model.children[0]
  assert.equal(body.userData.id,id)
  assert.ok(Math.abs(new Box3().setFromObject(model).getSize(new Vector3()).x-.227)<1e-6)
  for(const [key,expected] of [['ac',h.ac],['pv0',h.port(0)],['pv1',h.port(1)]]){
   const tip=new Vector3(...body.userData.ports[key]).add(body.position)
   assert.ok(tip.distanceTo(expected)<1e-6)
  }
 }
 const plan=build('fence'),receipt=quote(plan,id,{complete:true,net:3,dc:[3,3]})
 const delivery=freight({dev:id,receipt,plan},()=>new MeshStandardMaterial())
 delivery.measure()
 assert.equal(delivery.parts.filter(x=>x.kind==='meter').length,0)
 const unit=delivery.parts.find(x=>x.kind==='device')
 assert.equal(unit.node.name,d.name)
 const {cargo,cartons}=delivery.loads[1],{frame,l,h:height,w}=cartons[1]
 for(const time of [0,...Array.from({length:31},(_,i)=>2.36+i*.02),3,4]){
  delivery.inspect(time);cargo.updateWorldMatrix(true,true)
  const tray=new Box3(new Vector3(-l/2,.041,-w/2),new Vector3(l/2,height,w/2)).applyMatrix4(frame.matrixWorld)
  const actual=new Box3().setFromObject(unit.node)
  // During inspection the unit is intentionally lifted above the open lid.
  if(time>2.36&&time<2.952)tray.max.y+=.12
  assert.ok(tray.containsBox(actual),'outside tray at '+time)
 }
})
