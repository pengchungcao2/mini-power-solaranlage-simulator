import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,MeshStandardMaterial,Vector3} from 'three'
import {map0Devices} from '../src/huawei-map0.js'
import {makeLabHardware} from '../src/lab-hardware.js'
import {defaultPlan} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {quote} from '../src/purchase.js'

const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {equipment}=await import('../src/equipment.js')
const {housing}=await import('../src/surfaces.js')
const {freight}=await import('../src/delivery-cargo.js')
hooks.deregister()

const near=(a,b,tolerance=.00001)=>assert.ok(Math.abs(a-b)<tolerance,a+' / '+b)
for(const [id,y,n,connection,pack] of [
 ['solakonone',.255,4,'ac'],['maxxicharge5v2',.493,3,'ac'],['solmate3',.582,0,'ac'],
 ['sb2pro',.254,4,'ac'],['sb2ac',.254,2,'ac'],['sb1',.240,2,'dc'],
 ['hallhyper2000',.376,4,'ac','ab2000'],['pvhub1200',.4825,2,'dc','ab1000'],
 ['pvhub2000',.594,2,'dc','ab2000'],['msa2',.457,0,'ac']
])test(id+' housing, physical connectors and kit composition',()=>{
 const scene=makeLabHardware({b:{id},units:{[id]:1}})
 const {battery}=scene,{size,ports,units}=battery.userData
 assert.deepEqual(units,{[id]:1,...(pack&&{[pack]:1})})
 // Include the CCU radio aerial and small projecting screw heads.
 near(size.y,y,id==='maxxicharge5v2'?.025:.003)
 assert.ok(ports[connection])
 assert.equal(!!ports[connection==='ac'?'dc':'ac'],false)
 const pairs=Object.keys(ports).filter(k=>/^pv\d+$/.test(k))
 assert.equal(pairs.length,n)
 assert.equal(!!ports.pv,!!n)
 assert.equal(new Set(pairs.map(k=>ports[k].join(','))).size,n)
 const bounds=new Box3().setFromObject(battery).expandByScalar(.001)
 for(const p of Object.values(ports))assert.ok(bounds.containsPoint(new Vector3(...p)))
 for(const mesh of battery.children){
  assert.ok(mesh.geometry.attributes.position.array.every(Number.isFinite))
  assert.ok(mesh.geometry.attributes.normal.array.every(Number.isFinite))
 }
 scene.update({displaySOC:36})
 scene.dispose()
 assert.equal(battery.children.length,0)
})
for(const d of map0Devices)test(d.id+' installed / lab dimensions, terminals and stack',()=>{
 const g=equipment(null,d),shape=housing(d)
 const main=g.children.find(m=>m.userData.model===d.labInverter)
 const {ports,size}=main.userData
 near(size.x,.490);near(size.y,.518);near(size.z,.130,.003)
 for(let j=0;j<=2;j++){
  const p=j===2?shape.ac:shape.port(j),key=j===2?'ac':'pv'+j
  const body=new Vector3(...ports[key]).add(main.position)
  near(p.x,body.x);near(p.y,body.y);near(body.z,.018)
 }
 const bank=g.children.find(m=>m.userData.id===d.labBattery)
 assert.equal(!!bank,!!d.s1Modules)
 const scene=makeLabHardware({i:{id:d.labInverter,brand:'Huawei',kind:'hybrid'},b:d.labBattery?{id:d.labBattery}:null})
 assert.deepEqual(scene.inverter.userData.size,size)
 if(bank){
  near(bank.userData.size.y,.150+d.s1Modules*.360)
  assert.deepEqual(scene.battery.userData.size,bank.userData.size)
  assert.ok(new Box3().setFromObject(main).min.y>new Box3().setFromObject(bank).max.y)
 }
 scene.dispose()
})
test('MAP0 inspection shows the purchased inverter and exactly the selected tower',t=>{
 const gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 const old=globalThis.document
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(old)globalThis.document=old;else delete globalThis.document})
 for(const d of map0Devices.filter(d=>d.watts===5000)){
  const plan={...defaultPlan('garden'),count:12,width:12.4,depth:8.4}
  fitQuantity(plan);ensure(plan)
  const receipt=quote(plan,d.id,{complete:true,net:6,dc:Array(12).fill(3)})
  const delivery=freight({dev:d.id,receipt,plan},()=>new MeshStandardMaterial())
  delivery.measure()
  const kit=delivery.parts.filter(p=>p.id===3)
  const inv=kit.find(p=>p.kind==='device'),store=kit.find(p=>p.kind==='battery')
  assert.equal(inv.node.children[0].userData.id,d.inverterId)
  assert.equal(!!store,!!d.s1Modules)
  if(store){
   assert.equal(store.node.children[0].userData.id,d.labBattery)
   assert.equal(receipt.items[store.index].battery,true)
   assert.equal(inv.bounds.intersectsBox(store.bounds),false)
  }
  const meter=kit.find(p=>p.kind==='meter')
  if(meter)for(const p of [inv,store].filter(Boolean))assert.ok(!meter.bounds.intersectsBox(p.bounds))
 }
})
