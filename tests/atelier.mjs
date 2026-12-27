import test from 'node:test'
import assert from 'node:assert/strict'
import {Vector3,Ray} from 'three'
import {SITES,DEVICES,defaultPlan,device} from '../src/rules.js'
import {footprint,ensure,problems} from '../src/layout.js'
import {props,sceneryFaces,objectAnchor,newObject,refreshObjects,objectIssue,firstConflict,placementIssue,findPlacement} from '../src/parcel.js'
import {machinePose,rayHit,uv,onRoof,housing,pointOn,defaultAnchor,normalizeDevice,deviceAnchor,surfaces,shellMetrics,isWall} from '../src/surfaces.js'
import {wiring,attachInfo,saveWires,setWire} from '../src/wiring.js'

const V=(...a)=>new Vector3(...a),near=(a,b,tol=.001)=>assert.ok(Math.abs(a-b)<tol,a+' != '+b)
const plan=id=>{let p=defaultPlan(id);ensure(p);p.scenery=[];return p}
test('7 free sites have no pre-placed objects and all allowed object types can be added',()=>{
 for(const {id} of SITES){
  const p=plan(id)
  for(const [kind,def] of Object.entries(props)){
   const a=newObject(p,kind,footprint)
   if(id==='park'&&def.roof){assert.equal(a,null);continue}
   assert.equal(a.kind,kind);assert.equal(objectIssue(p,a,footprint),'')
   p.scenery.push(a)
  }
  for(const a of p.scenery)assert.equal(objectIssue(p,a,footprint),'')
  assert.equal(problems(p).bad.size,0)
 }
})
test('roof obstacles track module edits and changes in slope, never float above the pitch',()=>{
 const p=plan('pitch'),f=sceneryFaces(p)
 const a=newObject(p,'skylight',footprint)
 p.scenery.push(a)
 const at=objectAnchor(p,f.roof,a,0,-.12)
 assert.match(objectIssue(p,at,footprint),/Modul/)
 p.scenery=[at]
 assert.ok(problems(p).bad.size)
 p.scenery=[newObject(p,'chimney',footprint,null,'rearRoof')]
 p.tilt=42;p.depth=6;refreshObjects(p)
 const c=p.scenery[0],h=shellMetrics(p)
 near(c.y,h.peak-Math.abs(c.z-h.extent*-.5)*Math.tan(h.al),.002)
 assert.equal(c.face,'rearRoof')
 assert.equal(problems(p).bad.size,0)
})

test('neighbours can touch and overlap, cross roads and fences, and keep their chosen centre on reload',()=>{
 const p=plan('fence'),f=sceneryFaces(p).neighbourhood
 p.flow=true
 const place=(x,z)=>objectAnchor(p,f,{kind:'house',scale:.5,height:14,yaw:0,variant:1},x,-z)
 const tree={...newObject(p,'tree',footprint),x:-6,z:10.9,scale:4,height:12}
 p.scenery=[tree,place(0,5),place(-6,12),place(-10,12),place(-11,12),place(0,15)]
 assert.equal(firstConflict(p,footprint),null)
 for(const sign of [-1,1]){
  const c=place(sign*110,-sign*105)
  assert.equal(c.x,sign*100);assert.equal(c.z,-sign*100)
  p.scenery.push(c)
 }
 const saved=JSON.parse(JSON.stringify(p.scenery))
 refreshObjects(p)
 assert.deepEqual(p.scenery,saved)
 assert.equal(firstConflict(p,footprint),null)
 assert.match(objectIssue(p,place(5.15,12),footprint),/Modul/)
 assert.match(objectIssue(p,place(0,-2),footprint),/Haupthaus/)
 const {bw,extent}=shellMetrics(p)
 const touching=place(bw/2+2,-extent/2)
 assert.equal(objectIssue(p,touching,footprint),'')
 assert.match(objectIssue(p,{...touching,x:touching.x-.01},footprint),/Haupthaus/)
})

test('a neighbouring building protects installed equipment and actual panels but leaves unused ground available',()=>{
 const p=plan('garden'),f=sceneryFaces(p).neighbourhood
 p.width=12;p.depth=10
 const place=(x,z)=>objectAnchor(p,f,{kind:'house',scale:.5,height:8,yaw:0},x,-z)
 assert.equal(objectIssue(p,place(5,6.75),footprint),'')
 assert.match(objectIssue(p,place(0,6.75),footprint),/Modul/)
 const faces=surfaces(p),d=device('solix4')
 const wall=defaultAnchor(p,faces.wall,d)
 p.scenery=[place(wall.x,2)]
 assert.match(placementIssue(p,wall,d,footprint,faces),/Nachbarhaus/)
 const ground=defaultAnchor(p,faces.ground,d)
 p.scenery=[place(ground.x,ground.z)]
 assert.match(placementIssue(p,ground,d,footprint,faces),/Nachbarhaus/)
})
test('ray intersection, local basis, world anchor and sub-centimetre save/load agree for every surface',()=>{
 for(const {id} of SITES){
  const p=plan(id),faces=surfaces(p)
  for(const f of Object.values(faces)){
   const s=pointOn(f,.36,.15)
   const result=rayHit(new Ray(s.clone().addScaledVector(f.normal,3.8),f.normal.clone().negate()),f)
   near(result.u,.36);near(result.v,.15);near(result.t,3.8)
   assert(result.inside)
   near(f.normal.dot(f.up),0)
   near(f.normal.dot(f.right),0)
   for(const d of DEVICES){
    const c=deviceAnchor(p,f,d,.36,.15,30)
    assert.deepEqual(normalizeDevice(p,faces,JSON.parse(JSON.stringify(c)),d),c)
    const m=machinePose(f,c,d)
    near(m.local(V(0,0,1)).sub(m.center).dot(m.facing),1)
    near(m.right.clone().cross(m.up).dot(m.facing),1)
    if(isWall(f))near(m.facing.dot(f.normal),1)
    if(d.kwh)near(m.up.dot(V(0,1,0)),1)
    // SolarFlow 800 Pro 2 has two staggered rows on its right face.
    // Check both rows against the case datum, independently of machinePose.
    for(let i=0;i<d.ports;i++){
     const depth=d.id==='zen'?(i<2?-.059:.065):housing(d).plug
     near(m.port(i).sub(m.center).dot(m.facing),depth)
    }
    if(f.tilt){
     const sh=shellMetrics(p)
     near(c.y,sh.peak-Math.abs(c.z+sh.extent*.5)*Math.tan(sh.al),.002)
    }
   }
  }
 }
})
test('no device defaults inside the building, the modules or the balcony door',()=>{
 for(const {id} of SITES){
  const p=plan(id),faces=surfaces(p)
  for(const f of Object.values(faces)){
   for(const d of DEVICES){
    const c=findPlacement(p,f,d,defaultAnchor(p,f,d),footprint,faces)
    const warning=placementIssue(p,c,d,footprint,faces)
    // An entirely occupied outside rail has no available strip. The inner
    // side is a separate, clear face for both battery and inverter.
    if(warning&&f.id==='rail')continue
    assert.equal(warning,'',id+'/'+f.id+'/'+d.id+' '+warning)
   }
  }
 }
})
test('automatic ports, manual bends, AC and undo use one geometric length',()=>{
 const p=plan('pitch'),d=device('solix'),f=surfaces(p),a=defaultAnchor(p,f.ground,d)
 const g={plan:p,tracks:[4,3,-4,-3],bends:[[{x:4,y:0,z:6,face:'ground'}]],acBends:[{x:3,z:8}],cables:[4,3,2,1]}
 const pose=machinePose(f.ground,a,d),ac=V(1.11,1.09,.23)
 const starts=p.layout.map(m=>pointOn(f.roof,m.u,m.v,.118))
 const k=wiring(g,shellMetrics(p),starts,ac,pose,a,d),prior=saveWires(g)
 const info=k.optimize();assert.ok(info.saved>5)
 assert.equal(info.after.net<info.was.net,true)
 attachInfo(g,info.plan)
 assert.deepEqual(k.lengths(),info.after)
 assert.equal(new Set(g.cables).size,4)
 assert.ok(k.optimize().saved<.001)
 attachInfo(g,prior);assert.deepEqual(k.lengths(),info.was)
 setWire(g,'ac',0,null,[]);near(k.lengths().net,info.after.net)
 assert.equal(k.run(0).pins.length,1)
 attachInfo(g,prior);g.cables=[null,null,null,null]
 const ready=k.optimize()
 assert.equal(ready.saved,null)
 assert.equal(ready.after.count,4)
})
