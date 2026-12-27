import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {crossesCase} from '../src/waypoint-clearance.js'
import {defaultPlan,device} from '../src/rules.js'
import {machinePose,surfaces} from '../src/surfaces.js'

const side=surfaces(defaultPlan('pitch')).yardRight
const anchor={face:'yardRight',x:7.051,y:0,z:-3.551,yaw:-45}
const m=machinePose(side,anchor,device('sxt500pro'))
const at=(x,y,z)=>m.local(new Vector3(x,y,z))
test('A hand-placed bend cannot enter a rotated storage unit',()=>{
 const waypoint=new Vector3(7.215,.044,-3.489)
 const route=[new Vector3(7.141,.044,-2.777),waypoint]
 const before=route.map(p=>p.clone())
 assert.ok(crossesCase(m,route))
 assert.deepEqual(route,before)
 assert.ok(crossesCase(m,[at(-.52,0,0),at(.52,0,0)]))
 assert.ok(crossesCase(m,[at(0,.5,0),at(0,-.5,0)]))
 assert.ok(crossesCase(m,[at(0,0,.4),at(0,0,-.4)]))
})
test('A service loop and the free space below the cabinet remain usable',()=>{
 assert.equal(crossesCase(m,[at(-.6,0,.23),at(.45,0,.23)]),false)
 const y=-m.size.height/2-.02
 assert.equal(crossesCase(m,[at(-.6,y,0),at(.45,y,0)]),false)
 assert.equal(crossesCase(m,[at(.35,0,0),at(.4,0,0)]),false)
 assert.equal(crossesCase(m,[m.ac,at(.4,0,0)]),false)
})
test('Separate towers retain the open slot between their cases',()=>{
 const towers=[-.32,.32].map(x=>({size:m.size,at:new Vector3(x,-m.size.height/2,0)}))
 const row={...m,rig:{towers}}
 assert.equal(crossesCase(row,[at(0,0,-1),at(0,0,1)]),false)
 assert.ok(crossesCase(row,[at(.32,0,-1),at(.32,0,1)]))
})
