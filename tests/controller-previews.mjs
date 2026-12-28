import test from 'node:test'
import assert from 'node:assert/strict'
import {products,caseFor,equipmentFor,adopt,evaluateProducts} from '../src/lab-products.js'
import {defaultLab} from '../src/lab-project.js'
import catalog from '../src/lab-home-catalog.js'
import {controllerModel} from '../src/lab-controllers.js'
import {controllerMM,controllerFor} from '../src/controller-spec.js'
import {shopSelection,shopResults,batchView} from '../src/lab-view.js'

// Housing dimensions first. Rack pulls and the HiBox door locks and
// mounting bracket project beyond the nominal dimensions.
const cases=[
 ['53800229568859','19009','bosgpdu2',[440,150,570],[440,150,593]],
 ['54212918444379','11113','hibox63t',[535,490,153],[556,550,170]],
 ['49528121557339','13020','smartguardt0',[490,600,170]],
 ['48689769546075','13019','smartguards0',[355,485,150]]
]
test('all fourteen controller variants resolve to their own catalogue selection',()=>{
 const entries=[...products().values()]
 const controls=entries.filter(item=>item.controller)
 assert.equal(controls.length,14)
 assert.deepEqual(entries.filter(controllerFor),controls)
 for(const item of controls){
  const {model,dispose}=controllerModel(item)
  try{
   assert.equal(model.userData.variant,item.id)
   assert.equal(model.userData.role,'controller')
   assert.ok(model.children.length>0)
   for(const mesh of model.children)for(const attr of ['position','normal'])
    assert.ok(mesh.geometry.attributes[attr].array.every(Number.isFinite))
   assert.equal(controllerModel({...item,id:'1'+item.id}),null)
  }finally{dispose()}
  assert.equal(model.children.length,0)
 }
})
for(const [variant,sku,id,housing,bounds=housing] of cases){
 test(id+' standalone preview keeps the shop variant and adds no simulation or cable target',()=>{
  const item=products().get(variant),p=defaultLab(catalog)
  p.picks=[variant]
  const before=JSON.stringify({p,item})
  assert.equal(item.sku,sku)
  assert.equal(item.controller.sku,sku)
  assert.equal(controllerFor(item),id)
  assert.deepEqual(controllerMM[id],housing)
  const {model,dispose}=controllerModel(item)
  try{
   const {size,ports}=model.userData
   assert.deepEqual([size.x,size.y,size.z].map(n=>Math.round(n*1000)),bounds)
   assert.deepEqual(ports,{})
  }finally{dispose()}
  const state={p,shop:{find:variant,page:0,choice:new Map()}}
  const token='data-act="controller:'+variant+'"'
  assert.ok(shopResults(state).includes(token))
  assert.ok(shopSelection(state).includes(token))
  state.scored=evaluateProducts(p)
  assert.ok(shopSelection(state).includes(token))
  state.batch={order:'info',rows:[{item,state:'info',why:'Datenvergleich'}],page:0}
  assert.ok(batchView(state).includes(token))
  assert.equal(state.scored[0].run,undefined)
  assert.equal(caseFor(item,p),null)
  assert.equal(equipmentFor(item,p),null)
  assert.equal(adopt(item,p),undefined)
  assert.equal(JSON.stringify({p,item}),before)
 })
}
