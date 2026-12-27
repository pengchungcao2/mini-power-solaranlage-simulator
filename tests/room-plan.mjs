import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {setHouse} from '../src/house-types.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {liveMeter,newOperation,toggleAppliance} from '../src/operation.js'
import {addItem,removeItem,relocate,fits,enterHome,furniture,watts,levelCount,isOn,maxDevices,applianceGroups,maxWatts,
 placementIssue,placementTarget,rotatedPlacement,makeItem,width,depth,rooms,roomOf,dividers,maxItems} from '../src/room-plan.js'
const p=setHouse({...defaultPlan('pitch'),flow:1,count:4,model:'joly'},'family')
fitQuantity(p);ensure(p)
const cfg=config({plan:p,dev:'solix4',built:p.layout})
const home=()=>{const s=newOperation(cfg);enterHome(s,p);return s}
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8, x+' vs '+y)

test('Furnished rooms have separate partitions, floor plans and selectable destinations on both storeys',()=>{
 assert.ok(width*depth>2*680*510)
 for(const [houseType,count] of [['family',2],['duplex',2],['apartment',1],['bungalow',1]]){
  const project={houseType},s={active:[]}
  enterHome(s,project)
  assert.equal(new Set(s.home.map(a=>a.id)).size,s.home.length)
  assert.equal(new Set(s.home.map(a=>a.level)).size,count)
  for(let level=0;level<count;level++){
   s.level=level
   assert.equal(dividers(s.home,level).length,4)
   assert.equal(rooms[level].reduce((area,{bounds:[,,w,d]})=>area+w*d,0),width*depth)
   for(const [type,zone] of [['table','dining'],['sofa','living'],['bed','bedroom'],['wardrobe','bedroom']]){
    const item=s.home.find(a=>a.level===level&&a.type===type)
    assert.equal(roomOf(item).id,zone)
    assert.equal(watts(item),0)
   }
   for(const zone of rooms[level]){
    const lamp=addItem(s,'lamp',zone.id)
    assert.ok(lamp)
    assert.equal(roomOf(lamp).id,zone.id)
   }
  }
  assert.ok(s.home.every(item=>fits(s.home,item)))
  assert.ok(maxItems-s.home.filter(item=>!watts(item)).length>=maxDevices)
  const copy=structuredClone(s)
  enterHome(copy,project)
  assert.deepEqual(copy,s)
 }
})

test('A legacy custom layout keeps furniture and power settings while wall segments leave only occupied spans clear',()=>{
 const item={...makeItem('washer',95,140),program:true,watts:711,energy:3.2}
 const s={level:0,focus:item.id,home:[item],active:[item.id]},before=structuredClone(s)
 enterHome(s,p)
 assert.deepEqual(s,before)
 assert.ok(fits(s.home,item))
 assert.equal(placementIssue(s.home,makeItem('lamp',95,-120)),'Trennwand im Weg')
 assert.ok(relocate(s,item,{x:-480,z:300}))
 assert.equal(placementIssue(s.home,makeItem('lamp',95,140)),'Trennwand im Weg')
 assert.equal(watts(item),711)
})

test('The cutaway and the drop test share the partition geometry, including the doorway',()=>{
 const s=home()
 const a=addItem(s,'lamp')
 assert.ok(a)
 assert.ok(!relocate(s,a,{x:95,z:-100}))
 assert.ok(relocate(s,a,{x:95,z:0}))
 assert.ok(!relocate(s,a,{x:240,z:40}))
 assert.ok(relocate(s,a,{level:1}))
 assert.ok(!relocate(s,a,{x:-30,z:165}))
 assert.ok(relocate(s,a,{x:-30,z:0}))
})
test('Each item has an initial free position on both floors. A second item may not overlap it.',()=>{
 for(const level of [0,1])for(const kind of Object.keys(furniture)){
  const s=home();s.level=level
  assert.ok(s.home.every(a=>fits(s.home,a)))
  const next=addItem(s,kind)
  assert.ok(next,kind+' on floor '+level)
  assert.equal(next.level,level)
  assert.ok(fits(s.home,next))
  const old=JSON.stringify(next),b=s.home.find(a=>a.level===level&&a!==next)
  assert.equal(relocate(s,next,{x:b.x,z:b.z}),false)
  assert.equal(relocate(s,next,{x:9999,z:300}),false)
  assert.equal(JSON.stringify(next),old)
  assert.ok(relocate(s,next,{level:1-level}))
  assert.equal(s.focus,next.id)
  assert.ok(fits(s.home,next))
  removeItem(s,next);assert.ok(!s.home.includes(next))
 }
 assert.deepEqual(['family','duplex','bungalow','apartment'].map(h=>levelCount({houseType:h})),[2,2,1,1])
})
test('Switching, schedules, midnight and accumulated energy up to 108000×',()=>{
 const s=home(),dish=addItem(s,'dish')
 toggleAppliance(s,dish.id)
 Object.assign(dish,{from:22*60+15,to:6*60+45,program:true})
 const state1=structuredClone(s),state2=structuredClone(s),state3=structuredClone(s)
 const meter=liveMeter(cfg,s)
 for(let m=0;m<1440;m++){
  assert.equal(isOn(s,dish),m>=22*60+15||m<6*60+45)
  meter.advance(1)
 }
 near(dish.energy,8.5*.630)
 for(const [sample,step] of [[state1,180],[state2,600]]){
  const ff=liveMeter(cfg,sample)
  for(let m=0;m<1440;m+=step)ff.advance(Math.min(step,1440-m))
  for(const name of ['grid','used','ac','feed','loss','stored','shortfall','load'])near(s[name],sample[name])
  near(sample.home.find(a=>a.id===dish.id).energy,dish.energy)
 }
 // 108,000× spans thirty game hours in one second.
 const fast=liveMeter(cfg,state3),reference=structuredClone(s),slow=liveMeter(cfg,reference)
 fast.advance(1800)
 for(let i=0;i<360;i++)slow.advance(1)
 assert.equal(state3.days,1);assert.equal(state3.minute,360)
 for(const name of ['grid','used','ac','feed','loss','stored','shortfall','load'])near(reference[name],state3[name])
 near(reference.home.find(a=>a.id===dish.id).energy,state3.home.find(a=>a.id===dish.id).energy)
 toggleAppliance(s,dish.id);assert.ok(!isOn(s,dish))
 const keep=s.load; removeItem(s,dish);assert.equal(s.load,keep)
})
test('Independent identical appliances, insufficient backup and power-free furnishings',()=>{
 const s=home(),lamp=addItem(s,'lamp'),lamp2=addItem(s,'lamp'),old=liveMeter(cfg,s).read().net.demand
 toggleAppliance(s,lamp.id)
 const other=addItem(s,'book');assert.equal(watts(other),0)
 assert.equal(isOn(s,lamp2),false);assert.equal(isOn(s,lamp),true)
 toggleAppliance(s,other.id);assert.equal(isOn(s,other),false)
 const meter=liveMeter(cfg,s);near(meter.read().net.demand,old+12)
 s.fault='outage';meter.advance(30);near(lamp.energy,0);assert.ok(s.shortfall>0);near(s.grid,0)
 s.fault=null;meter.advance(30);near(lamp.energy,.006);near(lamp2.energy,0)
 while(s.home.filter(watts).length<maxDevices)assert.ok(addItem(s,'fan'))
 assert.equal(addItem(s,'lamp'),null)
 removeItem(s,lamp)
 const again=addItem(s,'lamp');assert.ok(again);assert.equal(isOn(s,again),false)
})
test('Previous six-appliance saves keep their switches and loads after first room visit',()=>{
 const s=newOperation(cfg)
 s.active=['tv','fan','fridge','kettle'];s.minute=75
 const old=liveMeter(cfg,s).read().net.demand
 enterHome(s,p);near(liveMeter(cfg,s).read().net.demand,old)
 assert.equal(s.home.filter(x=>isOn(s,x)).length,4)
 const restored=JSON.parse(JSON.stringify(s))
 enterHome(restored,p)
 assert.deepEqual(restored,s)
})

test('All scheduled appliances change demand exactly once and use power only when served',()=>{
 const devices=Object.values(applianceGroups).flat()
 assert.equal(devices.length,81)
 assert.deepEqual(devices.slice().sort(),Object.keys(furniture).filter(type=>watts({type})).sort())
 const baseline=home()
 liveMeter(cfg,baseline).advance(1440)
 for(const type of devices){
  const s=home(),a=addItem(s,type)
  a.program=true
  assert.ok(Number.isInteger(a.from)&&Number.isInteger(a.to))
  const meter=liveMeter(cfg,s)
  meter.advance(1440)
  const minutes=(a.to-a.from+1440)%1440||1440
  near(a.energy,watts(a)*minutes/60000)
  near(s.load,baseline.load+a.energy)
  near(s.load,s.used+s.grid+s.shortfall)
 }
})

test('Coarse and fine drops use the same wall, furniture and boundary checks without mutating a preview',()=>{
 const s=home(),item=addItem(s,'lamp'),old=structuredClone(s)
 const point={x:-58.8,z:-8.1}
 assert.deepEqual(placementTarget(item,point),{...item,x:-60,z:-10})
 assert.deepEqual(placementTarget(item,point,true),{...item,x:-59,z:-8})
 for(const [x,z,issue] of [[95,-100,'Trennwand im Weg'],[-214,-185,'Fernseher im Weg'],[width/2,0,'Außerhalb des Raums'],[95,0,''],[340,0,'']]){
  const next=placementTarget(item,{x,z})
  assert.equal(placementIssue(s.home,next),issue)
  assert.equal(fits(s.home,next),!issue)
 }
 assert.deepEqual(s,old)
})
test('Rotate in either direction at an outer wall, without passing through a neighbour',()=>{
 const lamp=makeItem('lamp',280,0),book=makeItem('book',10,-depth/2+31)
 const right=rotatedPlacement(book,1),left=rotatedPlacement(book,-1)
 assert.equal(right.turn,1);assert.equal(left.turn,3)
 assert.equal(right.x,book.x);assert.equal(right.z,-depth/2+56)
 assert.ok(fits([lamp,book],right))
 const occupied=makeItem('green',10,-depth/2+90)
 assert.equal(fits([book,occupied],right),false)
 assert.equal(book.turn,0);assert.equal(book.z,-depth/2+31)
})

test('A full 24-device room preserves low-power settings, grid imports and independent loads across a save',()=>{
 const s=home(),base=liveMeter(cfg,s).read().net.demand
 let last
 while(s.home.filter(watts).length<maxDevices){
  last=addItem(s,'router')
  assert.ok(last)
 }
 assert.equal(maxDevices,24)
 last.watts=1; last.program=true
 const meter=liveMeter(cfg,s)
 near(meter.read().net.demand,base+1)
 meter.advance(30)
 near(last.energy,.0005)
 const restored=JSON.parse(JSON.stringify(s)),copy=enterHome(restored,p).find(a=>a.id===last.id)
 assert.equal(copy.watts,1)
 copy.watts=maxWatts
 const next=liveMeter(cfg,restored)
 near(next.read().net.demand,base+maxWatts)
 next.advance(30)
 near(copy.energy,11.0005)
 near(restored.grid,restored.load)
 for(const n of [0,-5,2.1,NaN,maxWatts+1])assert.equal(watts({...copy,watts:n}),furniture.router[1])
 assert.equal(watts({type:'side',watts:33}),0)
})
