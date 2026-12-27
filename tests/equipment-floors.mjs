import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,device} from '../src/rules.js'
import {setHouse,HOUSE_TYPES,houseSizeRange} from '../src/house-types.js'
import {resetHouseDesign,editHouse,houseDesignIssue} from '../src/house-design.js'
import {ensure,footprint} from '../src/layout.js'
import {placementIssue,findPlacement} from '../src/parcel.js'
import {interiorPlan,insideFloors,shellMetrics,surfaces,deviceAnchor,normalizeDevice,equipmentFootprint} from '../src/surfaces.js'
import {installedPose,installedDevice} from '../src/retrofit-layout.js'
import {restoreOffer} from '../src/purchase.js'
import {positionOutlet,outletWorld} from '../src/ac-outlet.js'

const d=device('solix4')
function plan(id,site){
 const p=setHouse({...defaultPlan(site),flow:1,count:2},id)
 ensure(p)
 return p
}
const near=(x,y)=>assert.ok(Math.abs(x-y)<.00051,x+' != '+y)

test('Every storey uses the editor footprint and world origin, including the single apartment on floor 2',()=>{
 assert.deepEqual(insideFloors(defaultPlan('park')),[])
 for(const {id,site} of HOUSE_TYPES)for(const edge of [null,'min','max']){
  const p=plan(id,site),bounds=houseSizeRange(p)
  if(edge)Object.assign(p,{houseWidth:bounds.width[edge],houseDepth:bounds.depth[edge]})
  const original=JSON.stringify(p),preview=interiorPlan(p)
  assert.equal(interiorPlan(p),preview)
  assert.equal(JSON.stringify(p),original)
  const wx=shellMetrics(p),all=surfaces(p),floors=insideFloors(p)
  assert.equal(floors.length,preview.levels.length)
  assert.deepEqual(preview,resetHouseDesign(p))
  assert.equal(houseDesignIssue(p),'')
  for(const [level,f] of floors.entries()){
   const storey=id==='apartment'?2:level
   assert.deepEqual([f.id,f.level,f.width,f.height],['floor'+storey,level,preview.width/100,preview.depth/100])
   assert.deepEqual([f.origin.x,f.origin.z],[0,-wx.extent/2])
   near(f.origin.y,.24+storey*wx.floorRise)
   // Probe all four corners, including the rear left, then let the
   // existing placement helper find the nearest free space if occupied.
   for(const a of [-1,1])for(const b of [-1,1]){
    const seed=deviceAnchor(p,f,d,a*50,b*50,90)
    const c=findPlacement(p,f,d,seed,footprint,all)
    assert.equal(placementIssue(p,c,d,footprint,all),'')
    assert.equal(c.level,level)
    assert.equal(c.yaw,90)
    assert.ok(a*c.x>0&&b*(f.origin.z-c.z)>0)
    assert.deepEqual(normalizeDevice(p,all,structuredClone(c),d),c)
   }
  }
 }
})

test('Custom partitions, door clearances and rotated furniture block only their own storey',()=>{
 const p=plan('family','pitch'),design=resetHouseDesign(p,'empty'),all=surfaces(p)
 const wall=editHouse(design,0,{kind:'wall',x1:-200,z1:-200,x2:-200,z2:200})
 assert.ok(wall.ok,wall.reason)
 assert.ok(editHouse(design,0,{kind:'door',wall:wall.id,offset:200,width:90}).ok)
 assert.ok(editHouse(design,0,{kind:'item',type:'sofa',x:200,z:0,turn:1}).ok)
 assert.equal(houseDesignIssue(p),'')
 const loaded=JSON.parse(JSON.stringify(p))
 const issue=(x,z,f=all.floor0,yaw=0)=>placementIssue(loaded,deviceAnchor(loaded,f,d,x,-z,yaw),d,footprint,all)
 assert.match(issue(-2,1.35),/Trennwand/)
 assert.match(issue(-2.51,0),/Türöffnung/)
 assert.match(issue(2,.97),/Sofa/)
 assert.equal(issue(3,0),'')
 assert.equal(issue(-2,1.35,all.floor1),'')
 assert.equal(issue(2,.97,all.floor1),'')
 assert.match(issue(0,20),/Eingang/)
 assert.match(issue(0,-20),/Terrassentür/)
 const c=deviceAnchor(p,all.floor0,d,-2,-1.35,35)
 const alternative=findPlacement(p,all.floor0,d,c,footprint,all)
 assert.equal(placementIssue(p,alternative,d,footprint,all),'')
 assert.equal(alternative.yaw,35)
 assert.ok(Math.hypot(alternative.x-c.x,alternative.z-c.z)<.7)
 assert.match(placementIssue(p,{...alternative,x:-20},d,footprint,all),/Innerhalb/)
})

test('The apartment balcony threshold is kept clear and previews are refreshed after a resize',()=>{
 const p=plan('apartment','balcony'),first=interiorPlan(p)
 p.houseDepth=13.35
 assert.notEqual(interiorPlan(p),first)
 const f=surfaces(p).floor2
 assert.equal(f.height,12.95)
 assert.match(placementIssue(p,deviceAnchor(p,f,d,0,-12),d,footprint),/Balkontür/)
})

test('Interior sockets reserve the box, support and plug only on their own plan level',()=>{
 for(const [house,site,level] of [['family','pitch',1],['apartment','balcony',0]]){
  const p=plan(house,site),design=resetHouseDesign(p,'empty'),all=surfaces(p)
  const f=all[house==='family'?'floor1':'floor2']
  assert.ok(editHouse(design,level,{kind:'wall',x1:-200,z1:-200,x2:-200,z2:200}).ok)
  for(const [side,x] of [['inside',-215],['inside',-195],['floor',0]]){
   const next=positionOutlet(p,{x,z:0},level,side)
   assert.ok(editHouse(design,level,{kind:'outlet',...next}).ok)
   const {point,heading,face}=outletWorld(p)
   assert.equal(face,f.id)
   const c=deviceAnchor(p,f,d,point.x+.14*Math.sin(heading),f.origin.z-point.z-.14*Math.cos(heading))
   assert.match(placementIssue(p,c,d,footprint,all),/AC-Anschlusspunkt/)
   const nearby=findPlacement(p,f,d,c,footprint,all)
   assert.equal(placementIssue(p,nearby,d,footprint,all),'')
   if(all.floor0)assert.equal(placementIssue(p,deviceAnchor(p,all.floor0,d,c.x,f.origin.z-c.z),d,footprint,all),'')
  }
 }
})

test('Paid utility-bay anchors and quoted totals survive overlapping new walls and banks with multiple heads',()=>{
 const p=plan('family','pitch'),design=resetHouseDesign(p,'empty')
 const wall=editHouse(design,0,{kind:'wall',x1:200,z1:0,x2:200,z2:260})
 assert.ok(wall.ok,wall.reason)
 const all=surfaces(p),f=all.floor0
 const g={plan:p,phase:'order',dev:d.id,custom:{x:2,y:.24,z:f.origin.z+2,face:f.id,yaw:0},
  receipt:{model:d.id,cents:164399,lengths:{net:14.5,dc:[15,14]}},loc:3,cables:[1,2]}
 const old=JSON.stringify(g),saved=JSON.parse(old)
 restoreOffer(saved)
 const previous=installedPose(saved,all).anchor
 near(previous.x,g.custom.x);near(previous.z,g.custom.z)
 assert.equal(placementIssue(p,previous,d,footprint,all),'')
 const fresh=normalizeDevice(p,all,previous,d)
 assert.match(placementIssue(p,fresh,d,footprint,all),/Trennwand/)
 assert.equal(JSON.stringify(saved),old)
 const bank=structuredClone(g)
 bank.retrofit={v:1,history:[{kind:'parallel',dev:d.id,hub:'dock',hosts:[0,1]}]}
 const width=shellMetrics(p).bw
 bank.custom.x=width/2-.6
 const upgraded=installedDevice(bank),pad=equipmentFootprint(f,upgraded),pose=installedPose(bank,all).anchor
 near(pose.x,width/2-.24-pad.u)
 assert.equal(bank.receipt.cents,g.receipt.cents)
 // A new installation to the left of the old bay must never be dragged
 // back into it, even with a paid receipt and an expansion in its history.
 bank.custom=deviceAnchor(p,f,d,-2.5,0)
 const restored=installedPose(JSON.parse(JSON.stringify(bank)),all).anchor
 assert.deepEqual(restored,bank.custom)
})
