import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,MeshStandardMaterial,Raycaster,Vector3} from 'three'
import {map0Devices} from '../src/huawei-map0.js'
import {makeLabHardware} from '../src/lab-hardware.js'
import {batteryCase,batteryModel,batteryWidth} from '../src/lab-hardware-models.js'
import {workshop} from '../src/lab-hardware-geometry.js'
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
 ['sb2pro',.249,4,'ac'],['sb2plus',.249,2,'ac'],['sb2ac',.249,2,'ac'],['sb1',.240,2,'dc'],
 ['sbmax',.356,3,'ac'],['sbmaxac',.356,0,'ac'],['hyper2000',.078,4,'ac'],
 ['venusa',.168,4,'ac'],['venusc',.550,0,'ac'],['venusd',.145,4,'ac'],
 ['venuse2',.690,0,'ac'],['venuse3',.624,0,'ac'],['jupiterc',.417,4,'ac'],
 ['jupitere',.538,4,'ac'],['jupitercplus',.230,4,'ac'],['b2500d',.350,2,'dc'],
 ['aio2400',.657,2,'dc'],['sf800',.3155,2,'ac'],['sf800pro',.358,4,'ac'],['sf800plus',.242,2,'ac'],
 ['streamultra',.458,4,'ac'],['streamultrax',.460,4,'ac'],['streamacpro',.458,0,'ac'],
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
for(const [head,pack,w,h,d,pitch] of [
 ['sb2plus','bp1600',.460,.2175,.233,.180],
 ['sf800pro2','ab2000l',.392,.214,.266,.201],
 ['venusa','venusaext',.400,.108,.285,.093],
 ['venusd','venusdext',.480,.202,.320,.187],
 ['jupitercplus','jupitercplusext',.480,.165,.320,.150]
])test(pack+' free plug and seated plug in a stack',()=>{
 const create=(id,units)=>makeLabHardware({b:{id},units})
 const solo=create(pack,{[pack]:1}),one=create(head,{[head]:1}),stack=create(head,{[head]:1,[pack]:3})
 try{
  assert.equal(batteryWidth(pack),w)
  const {size,ports}=solo.battery.userData
  near(size.y,h,.001)
  near(size.x,w,.005)
  near(size.z,d,.003)
  assert.deepEqual(Object.keys(ports),[])
  near(stack.battery.userData.size.y-one.battery.userData.size.y,3*pitch)
  for(const [role,p] of Object.entries(one.battery.userData.ports))
   near(stack.battery.userData.ports[role][1]-p[1],3*pitch)
 }finally{solo.dispose();one.dispose();stack.dispose()}
})
for(const [id,head,height,width,pitch=height] of [
 ['bp2700','sb3pro',.2175,.460],['bp5000','sb4pro',.3325,.460,.310],['bp7000','sbmax',.275,.670],
 ['ab1000','pvhub1200',.1865,.350],['ab2000','hyper2000',.298,.350],['ab2000s','hyper2000',.298,.350],
 ['ab2000x','sf800pro',.292,.388],['ab3000x','sf2400ac',.194,.4775],['ab3000l','sf2400pro',.283,.394]
])test(id+' detached module has only its top contact, no PV, grid or LED',()=>{
 const create=(key,units)=>makeLabHardware({b:{id:key},units})
 const single=create(id,{[id]:1}),one=create(head,{[head]:1,[id]:1}),two=create(head,{[head]:1,[id]:2})
 try{
  const {battery}=single,{ports,size}=battery.userData
  assert.deepEqual(Object.keys(ports),[])
  assert.equal(battery.children.some(n=>n.name.endsWith(' / led')),false)
  near(size.y,height,.0001)
  near(batteryWidth(id),width)
  if(/^ab\d+[xl]$/.test(id))near(size.x,width)
  // The left and right sides of the lid must sit below the plug crown.
  const surface=x=>new Raycaster(new Vector3(x,height+.01,0),new Vector3(0,-1,0)).intersectObject(battery,true)[0].point.y
  for(const x of [-.04,.04])assert.ok(height-surface(x)>.001)
  near(two.battery.userData.size.y-one.battery.userData.size.y,pitch)
  assert.deepEqual(Object.keys(two.battery.userData.ports),Object.keys(one.battery.userData.ports))
 }finally{single.dispose();one.dispose();two.dispose()}
})
test('VENUS D: right-side PV, left-side AC and five front status zones',()=>{
 const s=workshop('venusd'),plates=[],draw=s.plate
 s.plate=(...args)=>{if(args.at(-1)==='led')plates.push(args);draw(...args)}
 try{
  batteryModel(s,{key:'venusd',packs:[],spec:{}})
  const unit=s.finish({id:'venusd'}),{ports}=unit.userData
  assert.equal(plates.length,5)
  assert.ok(ports.ac[0]<0)
  for(let i=0;i<4;i++)for(const sign of [-1,1]){
   const tip=new Vector3(...ports['pv'+i])
   tip.z+=sign*.013
   assert.ok(tip.x>0)
   const ray=new Raycaster(tip.clone().add(new Vector3(.02,0,0)),new Vector3(-1,0,0))
   near(ray.intersectObject(unit,true)[0].point.distanceTo(tip),0,.0001)
  }
 }finally{s.dispose()}
})
test('Solarbank 2 AC, Max AC and SolarFlow 1600 AC+ keep their physical variants',()=>{
 const solar=makeLabHardware({b:{id:'sb2ac'}}),flow=makeLabHardware({b:{id:'sf1600acplus'}})
 const s=workshop('sbmaxac'),labels=[]
 s.label=text=>labels.push(text.replaceAll(' ',''))
 try{
  for(const i of [0,1])near(solar.battery.userData.ports['pv'+i][1],.249-.072*(1+i))
  batteryModel(s,{key:'sbmaxac',packs:[],spec:{}})
  assert.ok(labels.includes('ANKER')&&labels.includes('SOLIX'))
  const b=flow.battery,{ports,size}=b.userData
  near(size.x,.3925)
  assert.ok(ports.ac[0]<0&&!ports.pv)
  const depth=(side,z)=>side*new Raycaster(new Vector3(.23*side,ports.ac[1],z),new Vector3(-side,0,0)).intersectObject(b,true)[0].point.x
  assert.ok(depth(-1,.043)>.188) // covered off-grid socket beside AC
  assert.ok(depth(1,.025)>.188 && depth(1,-.017)>.187) // RS485 assembly
 }finally{s.dispose();solar.dispose();flow.dispose()}
})
test('Battery cases in W/H/D order and physical port orientation',()=>{
 for(const [ids,size] of [
  [['sb2pro','sb2ac','sb2plus'],[.46,.249,.254]],
  [['venusa'],[.40,.168,.285]],[['venuse3'],[.48,.624,.153]],
  [['b2500d'],[.175,.350,.309]],[['hyper2000','hallhyper2000'],[.35,.078,.202]]
 ])for(const id of ids)assert.deepEqual(batteryCase(id),size)
 for(const id of ['sb2plus','sbmax','venusd','sf800plus','sf800pro','sf3000mixacplus','sf4000mixpro','aio2400','b2500d','venusa']){
  const scene=makeLabHardware({b:{id},units:{[id]:1}})
  try{
   const {ports}=scene.battery.userData
   if(id==='aio2400'||id==='b2500d'){
    assert.ok(ports.dc0&&ports.dc1&&!ports.ac)
    assert.equal(ports.pv[1]>ports.dc[1],id==='aio2400')
   }else if(id==='venusa'){
    assert.ok(ports.ac[2]<0&&ports.ac[0]>ports.pv0[0]&&ports.pv0[0]>ports.pv3[0])
   }else{
    const side=id==='sf800pro'||id==='venusd'?-1:1
    assert.ok(ports.ac[0]*side>0)
    if(id==='sf3000mixacplus')assert.ok(!ports.pv)
    else assert.ok(ports.pv[0]*side<0)
   }
  }finally{scene.dispose()}
 }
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
