import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan} from '../src/rules.js'
import {setHouse} from '../src/house-types.js'
import {editHouse,resetHouseDesign} from '../src/house-design.js'
import {changeDistance,changeLength,measurements,wallDistances} from '../src/house-measures.js'

const empty=()=>resetHouseDesign(setHouse(defaultPlan('pitch'),'family'),'empty')
function commit(d,op){
 const result=editHouse(d,0,op)
 assert.ok(result.ok,result.reason)
 return result.id
}
const gaps=d=>Object.fromEntries(wallDistances(d,d.home[0]).map(q=>[q.key,q.distance]))

test('Dimensions measure furniture edges to the wall faces and preserve the placement grid',()=>{
 const d=empty()
 commit(d,{kind:'wall',x1:0,z1:-365,x2:0,z2:365})
 commit(d,{kind:'item',type:'lamp',x:-100,z:0})
 assert.deepEqual(gaps(d),{left:350,right:70,back:340,front:340})
 commit(d,changeDistance(d,d.home[0],'left',300))
 assert.equal(d.home[0].x,-150)
 commit(d,changeDistance(d,d.home[0],'right',2))
 assert.equal(gaps(d).right,5)
 const original=structuredClone(d)
 assert.equal(editHouse(d,0,changeDistance(d,d.home[0],'right',1200)).ok,false)
 assert.deepEqual(d,original)
})

test('A projecting wall end and a rotated footprint are measured on the correct axes',()=>{
 const d=empty()
 commit(d,{kind:'wall',x1:400,z1:0,x2:0,z2:0})
 const id=commit(d,{kind:'item',type:'bed',x:-200,z:0})
 assert.equal(gaps(d).right,115)
 commit(d,{kind:'item',id,turn:1})
 assert.equal(gaps(d).right,92.5)
 assert.equal(gaps(d).back,280)
 commit(d,{kind:'item',id,z:100})
 assert.equal(gaps(d).right,567.5)
})

test('A reversed wall retains its start and door offset. Live previews do not capture pointer gestures',()=>{
 const d=empty(),getWall=()=>d.levels[0].walls[0]
 const id=commit(d,{kind:'wall',x1:0,z1:365,x2:0,z2:-365})
 commit(d,{kind:'door',wall:id,offset:200,width:100})
 commit(d,changeLength(getWall(),500))
 const wall=getWall(),door=wall.doors[0]
 assert.deepEqual([wall.z1,wall.z2,door.offset],[365,-135,200])
 assert.equal(editHouse(d,0,changeLength(wall,220)).ok,false)
 const sel={kind:'door',object:door,wall}
 assert.match(measurements(d,sel,1),/data-hd-measure="width"/)
 assert.doesNotMatch(measurements(d,sel,1,true),/data-hd-measure/)
 assert.match(measurements(d,{kind:'wall',object:wall},1),/500 cm/)
})
