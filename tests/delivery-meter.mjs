import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,MeshStandardMaterial,PerspectiveCamera,Raycaster,Vector3} from 'three'
import {defaultPlan} from '../src/rules.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {quote} from '../src/purchase.js'
import {meterGuide} from '../web-trial-20261225/meter.js'
import {inspectionMeter} from '../src/meter-model.js'
import {meters} from '../src/smart-meter.js'

const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {freight}=await import('../src/delivery-cargo.js')
const {inspectionFrame}=await import('../src/delivery.js')
hooks.deregister()

// Probe the merged, visible geometry in millimetres. Printed legends
// and the order's logical connection count do not establish plug details.
function surfaces(id){
 const model=inspectionMeter(meters[id])
 model.updateMatrixWorld(true)
 const hit=(origin,direction)=>new Raycaster(origin,direction).intersectObject(model)
  .find(p=>!p.object.material.userData.printedCase)?.point
 return {
  width:model.userData.size.x*1000,height:model.userData.size.y*1000,
  front:(x,y)=>hit(new Vector3(x/1000,y/1000,1),new Vector3(0,0,-1))?.z*1000,
  base:(x,z)=>hit(new Vector3(x/1000,-1,z/1000),new Vector3(0,1,0))?.y*1000
 }
}

test('Receipt, meter body, inspection lens and commissioning use the same device',t=>{
 const gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 const previous=globalThis.document
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(previous)globalThis.document=previous;else delete globalThis.document})
 for(const [dev,count,meterLan,family,legacy,meterId] of [['solix',5,false,'AE1X0'],['solix4',12,false,'AE1X0'],
   ['solix4',5,false,'AE1X0',2],['solix4',12,false,'AE1X0',3],
   ['solix4',9,true,'LAN'],['huawei15b',13,true,'DTSU666-H'],['huawei15',13,false,'DTSU666-H'],
   ['solix',2,false,'IR',0,'ir'],['solix4',4,false,'Shelly',0,'pro'],
   ['zen',2,false,'P1',0,'p1'],['hiAC',2,false,'CT'],['hms4',4,false,null]]){
  const plan={...defaultPlan('garden'),count,meterLan,meterId,width:12.4,depth:8.4}
  fitQuantity(plan);ensure(plan)
  const receipt=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
  // Replay an already paid, old-style LAN receipt. New orders only use physical models.
  if(family==='LAN'){
   delete receipt.meterId
   receipt.meterLan=true
   receipt.items.find(item=>item.meter).label='Smart Meter · LAN · Spielmodell'
  }
  if(legacy){
   receipt.rig={hub:'dock',count:legacy}
   receipt.items=receipt.items.filter(x=>!x.branch)
   receipt.items.push({hub:'dock',label:'Power Dock',group:2,qty:1})
  }
  const delivery=freight({dev,receipt,plan},()=>new MeshStandardMaterial())
  const {cargo,cartons}=delivery.loads[1]
  cargo.rotation.y=Math.PI/2
  delivery.measure()
  const plugs=delivery.parts.filter(p=>p.kind==='plug')
  assert.equal(plugs.length,1)
  const plug=plugs[0],stock=receipt.items[plug.index]
  assert.equal(stock.sku,'31002')
  assert.equal(plug.node.userData.pairs,stock.qty)
  assert.deepEqual(delivery.bounds(4,4,plug.index),plug.bounds)
  for(const p of delivery.parts)if(p.id===4&&p!==plug){
   assert.ok(!plug.bounds.intersectsBox(p.bounds),dev+' MC4 overlaps '+p.kind)
  }
  const pieces=delivery.parts.filter(p=>p.kind==='meter')
  assert.equal(pieces.length,Number(!!family),dev)
  if(!family)continue
  const {node,index,bounds}=pieces[0]
  assert.equal(node.userData.ct??0,family==='AE1X0'?3:0)
  assert.equal(node.userData.antenna??0,family==='AE1X0'?1:0)
  if(family==='AE1X0'){
   const extras=node.children.find(x=>x.userData.ct)
   assert.equal(extras.children.length,1)
   assert.ok(Math.abs(extras.userData.size.x-.184)<.00001)
  }
  assert.equal(node.userData.id,family)
  assert.equal(node.name,receipt.items[index].label)
  const size=node.userData.size
  const dimensions={AE1X0:[19,105,66.7],'DTSU666-H':[72,100,65.5]}[family]
  if(dimensions)for(const [i,d] of ['x','y','z'].entries())assert.ok(Math.abs(size[d]*1000-dimensions[i])<.01)
  assert.ok(node.children.length<=4)
  for(let smartPage=0;smartPage<4;smartPage++){
   const markup=meterGuide({receipt,smartPage},()=>'')
   assert.ok(markup.includes('data-meter="'+family+'"'))
  }
  for(const time of [0,2.4,2.8,3,4]){
   delivery.inspect(time);cargo.updateWorldMatrix(true,true)
   const meterBox=new Box3().setFromObject(node)
   const {frame,l,h,w}=cartons[1]
   const tray=new Box3(new Vector3(-l/2,.041,-w/2),new Vector3(l/2,h,w/2)).applyMatrix4(frame.matrixWorld)
   assert.ok(tray.containsBox(meterBox),dev+' meter outside tray')
   for(const p of delivery.parts)if(p.id===3&&p.kind!=='meter'){
    assert.ok(!meterBox.intersectsBox(new Box3().setFromObject(p.node)),dev+' meter overlaps '+p.kind)
   }
  }
  for(const [aspect,fov] of [[1220/770,41],[390/844,55]]){
   const area=delivery.bounds(4,3,index)
   assert.deepEqual(area,bounds)
   const view=aspect<1?[.06,.1,.94,.52]:[.34,.1,.98,.98]
   const {eye,target,shiftX,shiftY}=inspectionFrame(area,3,aspect,fov,view)
   const hit=new Raycaster(eye,target.clone().sub(eye).normalize()).intersectObject(cargo)[0]
   assert.equal((hit?.object.parent===node||hit?.object.parent?.parent===node),true,dev+' detail hidden')
   if(family==='AE1X0'){
    const camera=new PerspectiveCamera(fov,aspect,.038,240)
    camera.position.copy(eye);camera.lookAt(target);camera.updateMatrixWorld()
    // Sight lines to the antenna, three split cores and the meter fascia.
    for(const xyz of [[-77.5,23,-19.9],...[35,0,-35].map(y=>[28.45,y,-13.3]),[0,0,32.7]]){
     const point=node.localToWorld(new Vector3(...xyz).multiplyScalar(.001))
     const ray=new Raycaster(eye,point.clone().sub(eye).normalize()).intersectObject(cargo)[0]
     assert.ok(ray&&ray.point.distanceTo(point)<.002,dev+' occluded '+xyz)
     const p=point.project(camera),u=.5+p.x/2+shiftX,v=.5-p.y/2-shiftY
     assert.ok(u>view[0]&&u<view[2]&&v>view[1]&&v<view[3])
    }
   }
  }
  for(const p of delivery.parts.filter(p=>p.kind==='branch')){
   const row=receipt.items[p.index],pairs=p.node.children.filter(x=>x.userData.branch)
   assert.equal(pairs.length,row.qty)
   for(const pair of pairs){
    assert.equal(pair.userData.branch,row.branch)
    pair.geometry.computeBoundingBox()
    const outline=pair.geometry.boundingBox.getSize(new Vector3())
    assert.ok(outline.x<.105&&outline.y<.013&&outline.z<.098)
    assert.ok(pair.position.y+pair.geometry.boundingBox.min.y>=.008)
    for(const other of pairs)if(other!==pair)assert.ok(!new Box3().setFromObject(pair).intersectsBox(new Box3().setFromObject(other)))
   }
  }
 }
})

test('Reader heads are round and each integral RJ12 plug exposes six separate contacts',()=>{
 for(const id of ['efp1','wizard','p1']){
  const {front,width,height}=surfaces(id)
  if(id!=='p1'){
   assert.ok(Number.isFinite(front(0,4)),id)
   assert.ok(Number.isNaN(front(18,4)),id+' lower corner should clear the round case')
  }
  const x=id==='p1'?width/2-5.05:0,end=id==='p1'?height-98.47+69:height
  for(let i=0;i<6;i++){
   const at=x+(i-2.5)*1.25
   const ridge=front(at,end-3.5)
   for(const offset of [-.625,.625])assert.ok(ridge>front(at+offset,end-3.5)+.1,id+' contact '+i)
  }
 }
})

test('Zendure has two banks of three CT inputs and the Pro meters have an eight-contact jack',()=>{
 const ct=surfaces('ct')
 for(const [z,pitch] of [[-8,6.8],[5,8]]){
  for(const x of [-pitch,0,pitch])assert.ok(ct.base(x,z)<ct.base(pitch/2,z)-.06,'CT at '+x+', '+z)
 }
 for(const id of ['pro','pro400','pro63','efpro','em50']){
  const {base}=surfaces(id)
  for(let i=0;i<8;i++){
   const x=(i-3.5)*1.12
   for(const offset of [-.56,.56])assert.ok(base(x,-10)+.04<base(x+offset,-10),id+' contact '+i)
  }
 }
})
