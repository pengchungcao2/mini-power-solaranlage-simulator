import test from 'node:test'
import assert from 'node:assert/strict'
import {Box3,Vector3 as V} from 'three'
import {defaultPlan,device} from '../src/rules.js'
import {setHouse} from '../src/house-types.js'
import {resetHouseDesign,editHouse,houseDesignIssue} from '../src/house-design.js'
import {positionOutlet,outletWorld} from '../src/ac-outlet.js'
import {surfaces,shellMetrics,insideFloors,deviceAnchor,machinePose} from '../src/surfaces.js'
import {findPlacement,placementIssue} from '../src/parcel.js'
import {enterHome,relocate,reserveInstallation,makeItem} from '../src/room-plan.js'
import {wiring} from '../src/wiring.js'

const copy=x=>JSON.parse(JSON.stringify(x))
function rooms(house='duplex'){
 const plan=setHouse({...defaultPlan(house==='apartment'?'balcony':'garden'),count:2,flow:1},house)
 const home=resetHouseDesign(plan,'empty'),wx=shellMetrics(plan)
 return {plan,home,wx,floors:insideFloors(plan,wx)}
}
function set(home,op,level=0){
 const result=editHouse(home,level,op)
 assert.ok(result.ok,result.reason)
 return result.id
}
function supply(plan,anchor){
 const wx=shellMetrics(plan),d=device('solix4'),f=surfaces(plan,wx)[anchor.face]
 const outlet=outletWorld(plan,wx),pose=machinePose(f,anchor,d)
 const route=wiring({plan,dev:d.id,loc:3},wx,[],outlet.point,pose,anchor,d).run('ac')
 assert.ok(route.available)
 assert.deepEqual(route.pts.at(-1),outlet.point)
 const axis=new V(Math.sin(outlet.heading),0,Math.cos(outlet.heading))
 assert.ok(route.pts.at(-2).clone().sub(outlet.point).dot(axis)>.036)
 return {pose,route}
}
function clear(route,box){
 const p=new V()
 for(let i=1;i<route.pts.length;i++){
  const a=route.pts[i-1],b=route.pts[i],n=Math.ceil(a.distanceTo(b)*200)
  for(let j=0;j<=n;j++)assert.ok(!box.containsPoint(p.lerpVectors(a,b,j/n)))
 }
}

test('A moved fridge and a low post change a real AC cable, including in an apartment on floor 2',()=>{
 for(const type of ['duplex','apartment']){
  const {plan,home,floors}=rooms(type),f=floors[0],z=f.origin.z
  const a=deviceAnchor(plan,f,device('solix4'),-2.5,0,45)
  set(home,{kind:'outlet',...positionOutlet(plan,{x:235,z:0,height:20},0,'floor')})
  const direct=supply(plan,a).route
  const id=set(home,{kind:'item',type:'fridge',x:0,z:0})
  const around=supply(plan,a).route
  assert.ok(around.meters>direct.meters+.02)
  clear(around,new Box3(new V(-.47,0,z-.50),new V(.47,12,z+.50)))
  clear(around,new Box3(new V(2.29,0,z-.055),new V(2.41,12,z+.055)))
  assert.deepEqual(supply(copy(plan),copy(a)).route.pts,around.pts)
  set(home,{kind:'remove',id})
  assert.deepEqual(supply(plan,a).route.pts,direct.pts)
 }
})

test('Partition support, outlet orientation and clearance survive transactional edits and reads',()=>{
 const {plan,home,floors}=rooms()
 const wall=set(home,{kind:'wall',x1:0,x2:0,z1:-200,z2:200},1)
 const a=positionOutlet(plan,{x:-20,z:0,height:20},1,'inside')
 set(home,{kind:'outlet',...a},1)
 const saved=copy(plan)
 supply(plan,deviceAnchor(plan,floors[1],device('solix4'),-2,0,0))
 for(const op of [{kind:'remove',id:wall},{kind:'door',wall,offset:200},{kind:'item',type:'lamp',x:-35,z:0}]){
  assert.equal(editHouse(home,1,op).ok,false)
  assert.deepEqual(copy(plan),saved)
 }
 for(const patch of [{turn:0},{z:199},{level:0},{side:'floor',turn:0}]){
  const p=copy(saved)
  Object.assign(p.houseDesign.outlet,patch)
  assert.ok(houseDesignIssue(p))
 }
})

test('Moving furniture after commissioning protects the unit, leads and socket only on their floor',()=>{
 const {plan,home,floors,wx}=rooms()
 set(home,{kind:'outlet',...positionOutlet(plan,{x:240,z:0},0,'floor')})
 const a=deviceAnchor(plan,floors[0],device('solix4'),-2.4,0,0)
 const {pose,route}=supply(plan,a)
 const s={level:0},items=enterHome(s,plan),lamp=makeItem('lamp',0,200,0,'lamp')
 items.push(lamp)
 reserveInstallation(items,floors,pose,[route.pts],wx.floorRise)
 for(const x of [-240,0,240])assert.equal(relocate(s,lamp,{x,z:0}),false)
 assert.equal(relocate(s,lamp,{level:1,x:0,z:0}),true)
 assert.deepEqual([lamp.level,lamp.x,lamp.z],[1,0,0])
 assert.equal(home.home.length,0)
})

test('The indoor fit check includes angled flexible tails and the ceiling above a tower',()=>{
 const {plan,home,floors,wx}=rooms()
 set(home,{kind:'wall',x1:0,x2:0,z1:-200,z2:200})
 const d=device('hms'),f=floors[0],a=deviceAnchor(plan,f,d,-.25,0,45)
 assert.match(placementIssue(plan,a,d),/Trennwand/)
 const nearest=findPlacement(plan,f,d,a)
 assert.equal(placementIssue(plan,nearest,d),'')
 assert.equal(nearest.yaw,45)
 const tower={...device('solix4'),size:[.46,wx.floorRise-.05,.254]}
 assert.match(placementIssue(plan,deviceAnchor(plan,f,tower,2,0,0),tower),/hoch/)
})
