// Physical socket assignments before and after the original purchase.
import assert from 'node:assert/strict'
import {Vector3,Group,Box3} from 'three'
import {defaultPlan,mod,legacyRig} from '../src/rules.js'
import {surfaces,shellMetrics} from '../src/surfaces.js'
import {ensure} from '../src/layout.js'
import {installedPose,installedDevice} from '../src/retrofit-layout.js'
import {wiring,portLabel,stringMap,stringRows,bothMicros} from '../src/wiring.js'
import {placementStudy} from '../src/location.js'
import {installedPanel} from '../src/lab-spatial.js'
import {drawCable} from '../src/cable-visual.js'
import {showBranch,branchEnd} from '../src/pv-branches.js'

for(const kind of [2,3]){
 const pair=showBranch(new Group(),kind)
 const size=new Box3().setFromObject(pair).getSize(new Vector3())
 assert.ok(size.x<.066&&size.y<.037&&size.z<.080)
}
const projects=[]
for(const [dev,counts] of Object.entries({huawei5map0:[12,18],huawei6map0b:[21],huawei8map0b2:[24],huawei10map0b3:[30],huawei12map0b3:[36,40]})){
 for(const count of counts)projects.push({dev,count})
}
for(const legacy of [false,true])for(const dev of ['solix4','eco5'])for(const count of [5,8,9,12])projects.push({legacy,dev,count})
for(const [dev,counts] of Object.entries({hms2000:[1,4],hmsduo:[4,5,8],hmsmix:[4,5,6],solix:[4,5,8],solix4:[4],eco5:[4],huawei15:[13,22],huawei15b:[13,22]})){
 for(const count of counts)projects.push({dev,count})
}
for(const {legacy,dev,count} of projects){
 const plan={...defaultPlan('garden'),count,width:12.4,depth:6.4,flow:1,scenery:[]}
 ensure(plan)
 const g={plan,dev,loc:2,cables:Array(count).fill(null),retrofit:{history:[]}}
 if(legacy)g.receipt={model:dev,rig:legacyRig(plan,dev)}
 const wx=shellMetrics(plan),frames=surfaces(plan,wx),d=installedDevice(g)
 const {anchor,pose}=installedPose(g,frames,d),ac=new Vector3(1.11,1.09,.25)
 const points=plan.layout.map(panel=>new Vector3().copy(installedPanel(plan,panel,mod(panel.model))))
 const loom=wiring(g,wx,points,ac,pose,anchor,d),prop=loom.optimize()
 assert.ok(prop)
 const selected=prop.plan.cables
 const plant=new Group(),inlets=[],classes=[]
 for(const [i,id] of selected.entries()){
  const route=loom.run(i,prop.plan)
  const before=route.pts.at(-1).clone()
  const cable=drawCable(plant,route,i,{plan,wx})
  assert.ok(cable&&route.pts.at(-1).equals(before))
  assert.ok(cable.geometry.attributes.position.array.every(Number.isFinite))
  if(route.trunk){
   assert.ok(route.pts.at(-1).equals(route.trunk.pts[0]))
   assert.ok(route.trunk.pts.at(-1).distanceTo(pose.port(id-1))<.00001)
   assert.ok(branchEnd(route.pts,route.branch).line[0].equals(route.pts[0]))
  }
  if(route.branch){
   const loose=new Group(),end=branchEnd(route.pts,route.branch)
   assert.equal(route.branch.kind,selected.filter(j=>j===id).length)
   assert.equal(route.branch.slot,selected.slice(0,i).filter(j=>j===id).length)
   assert.ok(inlets.every(v=>v.distanceTo(end.tip)>.020))
   inlets.push(end.tip)
   const lead=drawCable(loose,route.trunk??route,i,{plan,wx,loose:true,solo:true})
   const pair=loose.children.find(x=>x.userData.branch)
   if(route.trunk){
    assert.equal(pair,undefined)
   }else{
    const start=pair.position.clone()
    lead.setBranchGap(0)
    assert.ok(start.sub(pair.position).distanceTo(end.shift)<1e-6)
   }
   assert.ok(lead.geometry.morphAttributes.position[0].array.every(Number.isFinite))
   if(route.branch.slot===0)classes.push(route.branch.kind)
  }
 }
 assert.deepEqual(plant.children.filter(x=>x.userData.branch).map(x=>x.userData.branch),classes)
 if(legacy||d.strings||!d.kwh||count<=4){
  assert.deepEqual(classes,[])
  assert.equal(prop.after.mppt,undefined)
 }else{
  assert.deepEqual(prop.after.mppt,selected)
  assert.equal(classes.length,Math.min(4,count-4))
  const widths=Array.from({length:4},(_,j)=>selected.filter(id=>id===j+1).length)
  assert.deepEqual([...classes].sort(),widths.filter(n=>n>1).sort())
 }
 const model=placementStudy(plan,frames,d,wx,points,ac).model(anchor)
 assert.deepEqual(model.optimize().plan.cables,selected)
 assert.ok(loom.run('ac',prop.plan).pts[0].distanceTo(pose.ac)<.00001)
 if(d.strings){
  assert.equal(new Set(selected).size,d.map0?2:Math.ceil(count/10))
  assert.equal(selected.length,count)
  for(const [i,id] of selected.entries()){
   const route=loom.run(i,prop.plan)
   const tip=loom.terminal(i)?pose.port(id-1):points[i+1]
   assert.ok(route.pts.at(-1).distanceTo(tip)<.00001)
  }
  console.log(dev,count,'strings',new Set(selected).size)
  continue
 }
 if(d.micros||dev==='hms2000'||count<=4){
  assert.equal(new Set(selected).size,count)
  if(d.micros){
   assert.equal(d.rig.ports.length,d.ports)
   assert.equal(d.rig.hub,null)
   assert.ok(bothMicros({...g,cables:selected}))
   assert.ok(!bothMicros({...g,cables:[1,2]}))
  }
  for(const [i,id] of selected.entries()){
   assert.ok(id>=1&&id<=d.ports)
   if(d.micros){
    const tower=id>d.rig.first.pv.length?1:0,unit=d.rig.towers[tower],local=id-unit.offset
    assert.equal(portLabel(g,id),'Gerät '+(tower+1)+' · PV '+local)
    assert.ok(pose.local(unit.pv[local-1].clone().add(unit.at)).distanceTo(pose.port(id-1))<.00001)
   }
   assert.ok(loom.run(i,prop.plan).pts.at(-1).distanceTo(pose.port(id-1))<.00001)
  }
  console.log(dev,count,'direct',selected.join(','))
  continue
 }
 if(!legacy){
  assert.ok(!d.rig)
  assert.equal(d.ports,4)
  assert.equal(new Set(selected).size,4)
  assert.deepEqual([...selected].sort(),stringMap(count,dev).map(i=>i+1))
  assert.ok(stringRows(plan,dev).every(row=>row.size<=(dev==='solix'?2:3)))
  for(const [i,id] of selected.entries()){
   const route=loom.run(i,prop.plan)
   assert.equal(portLabel(g,id),'MPPT '+id)
   assert.equal(route.string,undefined)
   assert.equal(route.mppt,id)
   assert.ok((route.trunk??route).pts.at(-1).distanceTo(pose.port(id-1))<.00001)
  }
  console.log(dev,count,'MPPT',selected.join(','))
  continue
 }
 assert.equal(new Set(selected).size,count)
 assert.equal(d.rig.ports.length,Math.ceil(count/4)*4)
 assert.equal(d.rig.hub.userData.id,dev==='eco5'?'gateway':'dock')
 for(const [i,id] of selected.entries()){
  const tower=Math.floor((id-1)/4),unit=d.rig.towers[tower],local=(id-1)%4
  assert.equal(unit.pv.length,4)
  assert.equal(portLabel(g,id),'Gerät '+(tower+1)+' · PV '+(local+1))
  assert.ok(pose.local(unit.pv[local].clone().add(unit.at)).distanceTo(pose.port(id-1))<.00001)
  assert.ok(loom.run(i,prop.plan).pts.at(-1).distanceTo(pose.port(id-1))<.00001)
 }
 const final=installedDevice({...g,cables:[...selected].reverse()})
 assert.deepEqual(final.rig.ports,d.rig.ports)
 console.log(dev,count,d.rig.hub.userData.id,selected.join(','))
}
