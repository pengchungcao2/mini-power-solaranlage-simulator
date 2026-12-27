import test from 'node:test'
import assert from 'node:assert/strict'
import {Group,Vector3} from 'three'
import {drawCable} from '../src/cable-visual.js'
import {cableRoute} from '../src/cable.js'
import {defaultPlan} from '../src/rules.js'
import {shellMetrics} from '../src/surfaces.js'

const V=(...xyz)=>new Vector3(...xyz)
const plan=defaultPlan('balcony'),wx=shellMetrics(plan)
const route=cableRoute({plan,wx,from:'rail',to:'balcony',start:V(.8,3.8,2.14),end:V(.85,3.12,1.63),endDir:V(0,0,1)})
test('A handover uses a shared guide with continuous bends, no change to the measured run',()=>{
 const group=new Group(),before=JSON.stringify(route)
 drawCable(group,route,0,{plan,wx,style:'focus'})
 const [body,border,dash,solid]=group.children
 assert.equal(body.material.isMeshStandardMaterial,true)
 assert.equal(border.geometry,dash.geometry)
 assert.equal(solid.geometry,dash.geometry)
 assert.ok(border.material.linewidth>solid.material.linewidth&&solid.material.linewidth>=2)
 assert.ok(solid.material.depthTest&&!dash.material.depthTest&&dash.material.dashed)
 const {instanceDistanceEnd:d}=dash.geometry.attributes
 for(let i=0;i<d.count;i++)assert.ok(Number.isInteger(d.getX(i)))
 assert.ok(group.children.every(o=>o.geometry.userData.transient))
 assert.equal(JSON.stringify(route),before)
})

test('Hiding the balcony modules trims their tails only in the close-up, not in the saved route',()=>{
 const group=new Group(),before=JSON.stringify(route)
 for(const cut of [true,false]){
  drawCable(group,route,0,{plan,wx,cut})
  const obj=group.children.at(-1)
  obj.geometry.computeBoundingBox()
  assert.equal(obj.geometry.boundingBox.max.y<3.2,cut)
 }
 assert.equal(group.children.length,2)
 assert.equal(JSON.stringify(route),before)
})

test('Tight U-turns keep finite normals and an unavailable path creates no mesh',()=>{
 const group=new Group()
 drawCable(group,{available:false},'ac',{plan,wx})
 assert.equal(group.children.length,0)
 const pts=[V(),V(1,0,0),V(0,0,0),V(0,.0001,0),V(0,0,1)]
 for(const id of ['ac',1]){
  drawCable(group,{available:true,pts},id,{plan,wx})
  const {geometry}=group.children.at(-1)
  for(const a of Object.values(geometry.attributes))assert.ok(a.array.every(Number.isFinite))
 }
})
