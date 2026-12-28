import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group,Box3,Vector3} from 'three'
import {defaultPlan} from '../src/rules.js'
import {setHouse,HOUSE_TYPES} from '../src/house-types.js'
import {ensureHouseDesign} from '../src/house-design.js'
import {openings,shellMetrics} from '../src/surfaces.js'
import {meters,meterOptions} from '../src/smart-meter.js'
import {width,depth} from '../src/room-plan.js'

// Exercise the real cutaway and stand meshes without loading textures.
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {indoorMeterCabinet,acStand}=await import('../src/retrofit-ac-scene.js')
const {roomOrigin}=await import('../src/living.js')
hooks.deregister()

const state=(plan,acStorage='sbmaxac',meterId='gen2')=>({
 plan,phase:'operation',dev:'hms4',checked:true,operation:{level:0},
 retrofit:{history:[{phase:'done',acStorage,meterId}]}
})
test('AC retrofit puts the selected meter in a single indoor cabinet on the occupied floor',()=>{
 for(const home of HOUSE_TYPES)for(const design of [false,true]){
  const plan=setHouse(defaultPlan(home.site),home.id)
  if(design)ensureHouseDesign(plan)
  const wx=shellMetrics(plan),g=state(plan),parent=new Group()
  const origin=roomOrigin(plan,{wx},g.operation)
  const cabinet=indoorMeterCabinet(parent,g,origin,wx)
  assert.ok(cabinet,home.id)
  const meter=cabinet.getObjectByName(meters.gen2)
  assert.ok(meter)
  parent.updateMatrixWorld(true)
  const box=new Box3().setFromObject(meter,true)
  const rear=origin.z-(plan.houseDesign?.depth??depth)/200
  assert.ok(box.min.z>rear&&box.max.z<rear+.12&&box.max.z<0)
  assert.ok(Math.abs(cabinet.position.x)+.17<(plan.houseDesign?.width??width)/200)
  if(design)for(const q of openings(plan,wx).back)
   assert.ok(Math.abs(q.x+cabinet.position.x)>q.w/2+.17||Math.abs(q.y-cabinet.position.y)>q.h/2+.17)
  g.operation.level=1
  assert.equal(indoorMeterCabinet(parent,g,origin,wx),null)
  assert.equal(parent.children.length,1)
 }
})
test('Only commissioned AC orders show a house meter and the outside post carries just the AC lead',()=>{
 const plan=defaultPlan('pitch'),wx=shellMetrics(plan),origin=roomOrigin(plan,{wx},{level:0})
 for(const id of ['sbmaxac','sf2400ac','sf2400acplus','streamac5000']){
  const post=new Group()
  const unit={userData:{id,ports:{ac:[.18,.27,-.1]}}}
  const {lead}=acStand(post,unit,{w:.5,d:.32})
  assert.equal(lead[0].distanceTo(new Vector3(.18,.342,-.1))<1e-8,true)
  for(const key of meterOptions(id)){
   const g=state(plan,id,key),parent=new Group()
   g.retrofit.history[0].phase='place'
   assert.equal(indoorMeterCabinet(parent,g,origin,wx),null)
   g.retrofit.history[0].phase='done'
   const cabinet=indoorMeterCabinet(parent,g,origin,wx)
   assert.ok(cabinet.getObjectByName(meters[key]),id+' '+key)
   assert.equal(post.getObjectByName(meters[key]),undefined)
   assert.equal(parent.children.length,1)
  }
 }
})
