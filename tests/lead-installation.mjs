import test from 'node:test'
import assert from 'node:assert/strict'
import {Group,Vector3} from 'three'
import {leadRows,nextLead,routeLead,seatLead,resetIncompatibleInputs,portFromKey,prepareBranch} from '../src/lead-installation.js'
import {drawCable} from '../src/cable-visual.js'
import {device} from '../src/rules.js'
import {housing} from '../src/surfaces.js'
import {portLabel,bothMicros} from '../src/wiring.js'

function installation(dev,cables){
 return {dev,assemblyDevice:true,phase:'wire',bench:{phase:6},readyAC:false,
  plan:{count:cables.length,design:{cables}},cables:cables.map(()=>null)}
}

test('finishing a cable, routing it or pressing another PV number never connects it',()=>{
 let g=installation('hms4',[4,2])
 g.bench.phase=5
 assert.equal(routeLead(g),false)
 g.bench.phase=6
 assert.equal(seatLead(g,4),false)
 assert.equal(routeLead(g),true)
 assert.equal(routeLead(g),false)
 g=JSON.parse(JSON.stringify(g))
 assert.equal(nextLead(g).loose,true)
 assert.equal(seatLead(g,2),false)
 assert.deepEqual(g.cables,[null,null])
 assert.equal(seatLead(g,4),true)
 assert.equal(g.readyAC,false)
 assert.equal(seatLead(g,2),false)
 routeLead(g)
 assert.equal(seatLead(g,2),true)
 assert.equal(g.readyAC,true)
 assert.deepEqual(g.cables,g.plan.design.cables)
 assert.equal(routeLead(g),false)
})

test('each string is seated separately at its assigned terminal',()=>{
 const g=installation('hit20b',[3,1,4,2].flatMap(n=>Array(10).fill(n)))
 for(const [i,port] of [3,1,4,2].entries()){
  assert.equal(nextLead(g).last,i*10+9)
  assert.equal(routeLead(g),true)
  assert.equal(seatLead(g,port),true)
  assert.equal(g.cables.filter(Boolean).length,(i+1)*10)
  assert.equal(g.readyAC,i===3)
 }
})

test('new single storage units use four independent MPPT groups for five to twelve panels',()=>{
 for(const model of ['solix','solix4','eco5'])for(let n=5;n<=(model==='solix'?8:12);n++){
  const ports=[2,4,3,1]
  const order=Array.from({length:n},(_,i)=>ports[Math.floor(i*4/n)])
  const g=installation(model,order)
  g.receipt={model}
  assert.equal(leadRows(g).length,4)
  for(const [i,port] of ports.entries()){
   const {label,first,last}=nextLead(g)
   assert.match(label,/^Modul/)
   assert.equal(portLabel(g,port),'MPPT '+port)
   assert.doesNotMatch(label,/Strang/)
   assert.ok(last-first<(model==='solix'?2:3))
   assert.equal(routeLead(g),true)
   assert.equal(seatLead(g,port),true)
   assert.equal(g.readyAC,i===3)
  }
  assert.deepEqual(g.cables,order)
 }
})

test('paired micros require both devices and each keyboard number addresses its own housing',()=>{
 for(const model of ['hmsmix','hmsduo']){
  const first=model==='hmsmix'?2:4
  const g=installation(model,[first+3,first+1,2,1])
  assert.equal(bothMicros({...g,cables:[1,2]}),false)
  assert.equal(bothMicros({...g,cables:[first+1,first+2]}),false)
  assert.equal(bothMicros({...g,cables:g.plan.design.cables}),true)
  for(const key of [3,1,2,1]){
   assert.equal(routeLead(g),true)
   if(g.loosePort<=first&&first===2)assert.equal(portFromKey(g,3),0)
   assert.equal(seatLead(g,portFromKey(g,key)),true)
  }
  assert.equal(g.readyAC,true)
  assert.deepEqual(g.cables,g.plan.design.cables)
 }
})

test('new grouped inputs require the purchased Y pair, then routing, then seating at the device',()=>{
 for(const [model,loads] of [['solix',[1,1,1,1]],['solix',[2,1,1,1]],['eco5',[3,2,2,2]],['solix4',[3,3,3,3]]]){
  let g=installation(model,loads.flatMap((size,i)=>Array(size).fill(4-i)))
  g.receipt={model,branchVersion:1,items:[2,3].map(branch=>({branch,qty:loads.filter(n=>n===branch).length}))}
  for(const [i,n] of loads.entries()){
   const port=4-i,kind=n===1?0:n
   assert.equal(nextLead(g).branch,kind)
   assert.equal(nextLead(g).prepared,!kind)
   assert.equal(prepareBranch(g,n===3?2:3),false)
   if(kind){
    assert.equal(routeLead(g),false)
    assert.equal(seatLead(g,port),false)
    assert.equal(prepareBranch(g,n),true)
    g=structuredClone(g)
    assert.equal(g.branchPort,port)
    assert.equal(prepareBranch(g,n),false)
    assert.equal(nextLead(g).prepared,true)
    assert.equal(seatLead(g,port),false)
   }
   assert.equal(routeLead(g),true)
   assert.equal(seatLead(g,port),true)
   assert.equal(g.branchPort,null)
   assert.equal(g.readyAC,i===3)
  }
 }
 const missing=installation('solix',[1,1,2,2,3,3,4,4])
 missing.receipt={branchVersion:1,items:[{branch:2,qty:1}]}
 assert.ok(prepareBranch(missing,2)&&routeLead(missing)&&seatLead(missing,1))
 assert.equal(prepareBranch(missing,2),false)
 assert.equal(routeLead(missing),false)
})

test('unpaid plans are routed again when input groups change',()=>{
 const g=installation('eco5',[1,2,3,4,5,6])
 g.phase='order';g.offer={};g.cables=[1,2,3,4,5,6]
 assert.equal(resetIncompatibleInputs(g),true)
 assert.equal(g.phase,'wire')
 assert.equal(g.offer,null)
 assert.equal(g.cables.some(Boolean),false)
 g.cables=[1,1,2,3,3,4]
 assert.equal(resetIncompatibleInputs(g),false)
 const pair=installation('hmsduo',[1,2,3,4])
 pair.cables=[1,2,3,4]
 assert.equal(resetIncompatibleInputs(pair),true)
 assert.deepEqual(pair.cables,[null,null,null,null])
 pair.cables=[1,2,3,5]
 assert.equal(resetIncompatibleInputs(pair),false)
})

test('existing paid parallel systems keep all twelve assigned inputs distinct',()=>{
 for(const model of ['solix4','eco5']){
  const order=[12,5,3,7,10,1,6,9,4,8,2,11],g=installation(model,order)
  g.receipt={model,rig:{count:3,ports:12}}
  for(const port of order){
   assert.equal(routeLead(g),true)
   if(port>4)assert.equal(seatLead(g,(port-1)%4+1),false)
   assert.equal(seatLead(g,port),true)
  }
  assert.equal(g.readyAC,true)
  assert.deepEqual(g.cables,order)
 }
})

test('the loose plug slides along the socket axis, leaving the panel and saved route fixed',()=>{
 for(const id of ['hms','hiAC','solix4','eco','eco5']){
  const size=housing(device(id)),end=size.port(0)
  const axis=size.sidePorts?new Vector3(-1,0,0):new Vector3(0,0,size.rearPorts?-1:1)
  const tip=end.clone().addScaledVector(axis,.057)
  const path={available:true,pts:[tip.clone().add(new Vector3(0,-1,.3)),tip,end]}
  const before=JSON.stringify(path)
  const mesh=drawCable(new Group(),path,0,{plan:{id:'park'},loose:true})
  const shifts=mesh.geometry.morphAttributes.position[0]
  assert.equal(mesh.morphTargetInfluences[0],1)
  assert.equal(new Vector3().fromBufferAttribute(shifts,0).length(),0)
  let travel=0
  for(let i=0;i<shifts.count;i++){
   const offset=new Vector3().fromBufferAttribute(shifts,i)
   travel=Math.max(travel,offset.dot(axis))
   assert.ok(offset.cross(axis).length()<1e-6,id)
  }
  assert.ok(Math.abs(travel-.067)<1e-6,id)
  assert.equal(JSON.stringify(path),before)
  mesh.geometry.dispose()
 }
})
