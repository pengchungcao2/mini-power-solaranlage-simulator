import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,device,DEVICES,PROJECTS,ready} from '../src/rules.js'
import {ensure,footprint} from '../src/layout.js'
import {HOUSE_TYPES,canMount,houseRoof,houseSize,houseSizeRange,setHouse,setHouseSize} from '../src/house-types.js'
import {shellMetrics,surfaces,fixedAnchor,normalizeDevice,wallObstacles} from '../src/surfaces.js'
import {refreshObjects,firstConflict,placementIssue,newObject} from '../src/parcel.js'
import {spatialFromGame} from '../src/lab-spatial.js'

const near=(a,b,tol=1e-6)=>assert.ok(Math.abs(a-b)<tol,a+' vs '+b)
const create=(id,h='family')=>{
 const p=setHouse(defaultPlan(id),h)
 p.flow=1;p.scenery=[];ensure(p)
 return p
}
const game=(p,design={})=>({plan:p,dev:'hiAC',loc:0,ac:true,cables:p.layout.map((a,i)=>i+1),
 built:p.layout.map(m=>({model:m.model})),...design})
const roof=(h,z)=>h.flat?h.flatY:h.peak-Math.abs(z+h.extent/2)*Math.tan(h.al)
function exterior(wx,s){
 for(const w of s.wires){
  for(let i=1;i<w.points.length;i++){
   const a=w.points[i-1],b=w.points[i]
   const n=Math.ceil(Math.hypot(b.x-a.x,b.y-a.y,b.z-a.z)/.04)
   for(let j=0;j<=n;j++){
    const t=n?j/n:0,x=a.x+(b.x-a.x)*t,y=a.y+(b.y-a.y)*t,z=a.z+(b.z-a.z)*t
    if(z<0&&z>-wx.extent&&Math.abs(x)<wx.bw/2)
     assert.ok(y>=roof(wx,z)-.002,s.site+' '+w.kind+' inside the house '+[x,y,z])
   }
  }
 }
}
test('All available house/site pairs share one set of measured walls, roof, equipment locations and cable surfaces',t=>{
 let cases=0,anchors=0,leads=0
 for(const h of HOUSE_TYPES)for(const {id} of PROJECTS)if(canMount(h.id,id)){
  const p=create(id,h.id),original=structuredClone(p.layout)
  for(const edge of ['min','max'])for(const form of houseRoof(p).editable?['flat','pitch']:['pitch']){
   const range=houseSizeRange(p)
   for(const key of ['width','depth'])setHouseSize(p,key,range[key][edge])
   p.houseRoof=form;p.housePitch=edge==='min'?15:45
   const wx=shellMetrics(p),faces=surfaces(p)
   const s=spatialFromGame(game(p))
   assert.deepEqual(p.layout,original)
   assert.deepEqual(houseSize(p),{width:s.house.width,depth:s.house.depth})
   assert.equal(houseRoof(p).roof,s.house.roof)
   near(s.house.pitch,houseRoof(p).pitch)
   near(faces.left.origin.x,-s.house.width/2)
   near(faces.right.origin.x,s.house.width/2)
   near(faces.back.origin.z,-s.house.depth)
   near(faces.wall.origin.z,0)
   for(const a of s.panels){
    if(id==='pitch'){
     near((a.y-roof(wx,a.z))*Math.cos(wx.al),.148,.000002)
     assert.ok(a.z-a.h/2*Math.cos(wx.al)>-wx.extent/2)
    }
    if(id==='flat')assert.ok(a.y>wx.flatY&&a.z-a.h/2>-wx.extent)
    if(id==='wall')assert.ok(a.y+a.h/2<wx.dh)
    if(id==='balcony')assert.ok(a.y>wx.deckY&&a.z>s.house.deckDepth)
   }
   for(const d of DEVICES.concat(device('hit20b')))for(const i of [0,1]){
    const a=fixedAnchor(p,faces,i,d)
    assert.equal(placementIssue(p,a,d,footprint,faces),'',[h.id,id,form,edge,d.id,i].join('/'))
    anchors++
   }
   assert.equal(s.wires.length,s.panels.length+1)
   exterior(wx,s)
   leads+=s.wires.length;cases++
   assert.deepEqual(shellMetrics(JSON.parse(JSON.stringify(p))),wx)
  }
 }
 t.diagnostic(JSON.stringify({cases,anchors,leads}))
})
test('Reattaching the rear roof, back wall and side wall never sends saved wiring or the trial battery to the lawn',()=>{
 const p=create('garden')
 p.houseDepth=13.45;p.houseWidth=14.75;p.housePitch=36
 const wx=shellMetrics(p),faces=surfaces(p)
 p.scenery=[newObject(p,'skylight',footprint,null,'rearRoof')]
 const custom=normalizeDevice(p,faces,{face:'rearRoof',x:2.5,y:roof(wx,-10),z:-10},device('solix'))
 p.design={dev:'solix',loc:3,custom,bends:[[{face:'back',x:-2,y:.42,z:-wx.extent},
  {face:'rearRoof',x:2.6,y:roof(wx,-11),z:-11}]],acBends:[{face:'right',x:wx.bw/2,y:.32,z:-2}]}
 const original=structuredClone(p)
 for(const form of ['flat','pitch']){
  p.houseDepth=15.53;p.houseWidth=12.37;p.houseRoof=form;p.housePitch=25
  refreshObjects(p)
  const now=shellMetrics(p),face=form==='flat'?'roof':'rearRoof'
  assert.equal(firstConflict(p,footprint),null)
  for(const c of [p.scenery[0],p.design.custom,p.design.bends[0][1]]){
   assert.equal(c.face,face)
   near(c.y,roof(now,c.z),.002)
  }
  near(p.design.bends[0][0].z,-15.53);near(p.design.acBends[0].x,12.37/2)
  assert.deepEqual(p.layout,original.layout)
  const s=spatialFromGame(game(p,p.design))
  assert.equal(s.device.face,face);assert.equal(s.battery.face,face)
  assert.equal(s.wires.length,p.count+1)
  exterior(now,s)
 }
})
test('A measured extension cannot silently move an obstructing tree or a manually positioned module',()=>{
 const p=create('pitch')
 p.layout[0].u+=.01
 const original=structuredClone(p.layout)
 p.scenery=[{kind:'tree',face:'ground',x:6.16,y:0,z:-2,variant:1,yaw:0,scale:.7}]
 assert.equal(firstConflict(p,footprint),null)
 setHouseSize(p,'width',15.17);refreshObjects(p)
 assert.equal(p.scenery[0].x,6.16);assert.equal(firstConflict(p,footprint).i,0)
 assert.equal(ready(p),false)
 setHouseSize(p,'width',10.7);refreshObjects(p)
 assert.equal(firstConflict(p,footprint),null)
 assert.deepEqual(p.layout,original)
 p.houseDepth=22
 assert.ok(wallObstacles(p).left.length>=10)
})
test('An older project retains its unrounded roof depth and a new site can recover a smaller measured shell',()=>{
 const p=create('pitch')
 p.depth=11.94;p.tilt=35
 const depth=2*(11.94*Math.cos(35*Math.PI/180)+.35)-1
 near(shellMetrics(p).extent,depth,1e-12)
 p.houseDepth=8.92
 assert.ok(shellMetrics(p).extent>=depth&&shellMetrics(p).extent<depth+.01)
 p.depth=3.8
 near(shellMetrics(p).extent,8.92)
})
