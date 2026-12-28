import test from 'node:test'
import assert from 'node:assert/strict'
import {Box3,BoxGeometry,Group,Mesh,Raycaster,Triangle,Vector3} from 'three'
import {inspectionMeter,serviceMeter} from '../src/meter-model.js'
import {meters,meterFamily,meterOptions} from '../src/smart-meter.js'
import {meterGuide} from '../web-trial-20261225/meter.js'
import {meterIcon} from '../web-trial-20261225/meter-icons.js'

function order(key){
 const model=['solix','zen','sf2400pro','hiX','eco5','sxt500','hit10','sun5map0','hyper2000']
  .find(id=>meterOptions(id).includes(key))
 assert.ok(model,'No matching system for '+key)
 return {model,meterId:key,items:[{meter:true,label:meters[key]}]}
}

test('All four handover steps show the ordered meter, including shared Shelly cases and legacy orders',()=>{
 const pro=['pro','pro400','pro63','efpro']
 for(const smartPage of [0,1,2,3]){
  const designs=new Map()
  const guide=receipt=>meterGuide({smartPage,receipt},()=>'')
  for(const [key,label] of Object.entries(meters)){
   const markup=guide(order(key)),family=meterFamily(label)
   assert.ok(markup.includes('data-meter="'+family+'" data-model="'+key+'"'),label)
   assert.ok(markup.includes('<b>'+label+'</b>'),label)
   assert.doesNotMatch(markup,/NaN|undefined/)
   if(key==='gen2'||key==='dtsu')continue // Dedicated AE1X0 and DTSU666-H illustrations
   const icon=meterIcon(key,smartPage>0)
   assert.ok(icon&&markup.includes(icon),label)
   if(designs.has(icon))assert.ok(pro.includes(key)&&pro.includes(designs.get(icon)),label+' duplicates '+designs.get(icon))
   designs.set(icon,key)
   if(!['yds','dtsu71','dhsu'].includes(key))assert.doesNotMatch(markup,/kWh/)
  }
  for(const kind of ['LAN','Funk']){
   const label='Smart Meter · '+kind+' · Spielmodell'
   assert.ok(guide({model:'solix',items:[{meter:true,label}]}).includes('data-meter="'+kind+'" data-model="legacy"'))
  }
 }
})

test('The service plate reuses each surveyed body, keeps the AC lead clear and follows completed upgrades',()=>{
 const panel=new Group(),dinRail=new Group(),refresh=serviceMeter(panel,dinRail)
 panel.position.set(0,.111,-.002)
 for(const [key,label] of Object.entries(meters)){
  const receipt=order(key)
  const g={phase:'delivery',dev:receipt.model,receipt,checked:false,smartPage:0}
  refresh(g)
  assert.ok(!panel.visible&&!panel.children.length)
  g.phase='check';g.smartPage=4
  refresh(g)
  const item=panel.children[0],stock=inspectionMeter(label)
  assert.ok(panel.visible)
  assert.equal(panel.children.length,meterFamily(label)==='P1'?2:1)
  const inlet=panel.children[1]
  assert.equal(item.name,label)
  assert.equal(dinRail.visible,!['tracker','ir','ep1','d0','p1','efp1','wizard','tibber','satellite'].includes(key))
  assert.equal(item.rotation.y,['ir','tracker'].includes(key)?Math.PI:0)
  assert.equal(stock.rotation.y,0)
  assert.deepEqual(stock.position.toArray(),[0,0,0])
  // The D0 has a captive lead that bends when its head is seated.
  // Compare that cached pose separately; all other parts are rigid.
  const reference=key==='d0'?installedReader(receipt):stock
  assert.equal(item.children.length,stock.children.length)
  for(const [i,child] of item.children.entries())assert.equal(child.geometry,reference.children[i].geometry)
  panel.updateMatrixWorld(true)
  const r=new Box3().setFromObject(item,true)
  assert.ok(r.min.y>.05&&r.max.y<.17&&r.min.x>-.09&&r.max.x<.09,key)
  assert.ok(Math.abs(r.min.z+.002)<.00001&&r.max.z<.07,key)
  g.phase='operation';g.checked=true
  refresh(g)
  assert.equal(panel.children[0],item)
  assert.equal(panel.children[1],inlet)
 }
 const history=[{phase:'place',meterId:'gen2',acStorage:'sbmaxac'}]
 const g={checked:true,phase:'operation',dev:'hms4',retrofit:{history}}
 refresh(g)
 assert.ok(!panel.visible&&!panel.children.length)
 history[0].phase='done'
 refresh(g)
 assert.equal(panel.children[0].name,meters.gen2)
 refresh(null)
 assert.ok(!panel.visible&&!panel.children.length)
})

test('Every installed P1 reader meets the panel socket at all six contacts',()=>{
 const panel=new Group(),rail=new Group(),show=serviceMeter(panel,rail)
 for(const key of ['wizard','efp1','p1','ep1']){
  const receipt=order(key)
  show({phase:'operation',dev:receipt.model,receipt,checked:true})
  panel.updateMatrixWorld(true)
  const [reader,inlet]=panel.children
  assert.equal(inlet.userData.id,'p1-socket')
  assert.equal(rail.visible,false)
  const bounds=new Box3().setFromObject(inlet,true)
  assert.ok(Math.abs(bounds.min.z)<1e-7&&bounds.max.y<.057,key)
  const seat=reader.localToWorld(new Vector3(...reader.userData.seat))
  const patch=key==='ep1'
  for(let i=0;i<6;i++){
   const x=seat.x+(i-2.5)*(patch?.00124:.00125)
   // Probe the actual gold face and the opposing conductor or patch
   // plug from opposite directions, independent of material grouping.
   const dir=patch?new Vector3(0,1,0):new Vector3(0,0,1)
   const point=new Vector3(x,seat.y-(patch?0:.0035),seat.z+(patch?.0022:.00379))
   const face=new Raycaster(point.clone().addScaledVector(dir,.0001),dir.clone().negate()).intersectObject(reader)[0]
   const mate=new Raycaster(point.clone().addScaledVector(dir,-.0001),dir).intersectObject(inlet)[0]
   assert.ok(face&&mate&&face.point.distanceTo(mate.point)<1e-7,key+' contact '+i)
   const gap=point.clone().addScaledVector(dir,-.0001)
   gap.x+=.00055
   const between=new Raycaster(gap,dir).intersectObject(inlet)[0]
   assert.ok(between&&between.distance>.00022,key+' contacts bridged at '+i)
   const stop=new Raycaster(new Vector3(x,seat.y-.0005,point.z),new Vector3(0,1,0)).intersectObject(inlet)[0]
   assert.ok(stop&&stop.distance<.00051,key+' open above contact '+i)
  }
  if(patch){
   // A narrow patch lead must bridge the two plug boots.
   const wire=new Raycaster(new Vector3(seat.x,seat.y+.008,.08),new Vector3(0,0,-1)).intersectObject(inlet)[0]
   assert.ok(wire&&Math.abs(wire.point.z-seat.z-.00152)<.00001)
  }
 }
 show(null)
 assert.equal(panel.children.length,0)
})

test('The 34.6 × 5.8 mm rail fits every DIN case, including the offset HIT slot',()=>{
 const panel=new Group(),rail=new Mesh(new BoxGeometry(.116,.0346,.0058))
 rail.position.z=.0029
 panel.add(rail)
 const show=serviceMeter(panel,rail)
 let count=0
 for(const key of Object.keys(meters)){
  const receipt=order(key)
  show({phase:'operation',dev:receipt.model,receipt,checked:true})
  if(!rail.visible)continue
  count++
  panel.updateMatrixWorld(true)
  const body=panel.children[1],box=new Box3().setFromObject(rail,true).expandByScalar(-1e-7)
  assert.ok(Math.abs(rail.position.y-(key==='hit'?-.0091:0))<.0001,key)
  const triangle=new Triangle()
  body.traverse(m=>{
   if(!m.isMesh||m.material.userData.printedCase)return
   const {attributes:{position},index}=m.geometry
   const vertex=(v,i)=>v.fromBufferAttribute(position,index?index.getX(i):i).applyMatrix4(m.matrixWorld)
   for(let j=0;j<(index||position).count;j+=3){
    vertex(triangle.a,j)
    vertex(triangle.b,j+1)
    vertex(triangle.c,j+2)
    if(box.intersectsTriangle(triangle))assert.fail(key+' intersects DIN rail at triangle '+j/3)
   }
  })
 }
 assert.equal(count,17)
})

function installedReader(receipt){
 const panel=new Group()
 serviceMeter(panel,new Group())({phase:'operation',dev:receipt.model,receipt,checked:true})
 panel.updateMatrixWorld(true)
 return panel.children[0]
}

test('Zendure D0 seats both windows flush while leaving the case and unpacked probe facing out',()=>{
 const receipt=order('d0'),stock=inspectionMeter(meters.d0),mounted=installedReader(receipt)
 const shell=body=>body.children.find(m=>m.name.endsWith(' / reader-shell')).geometry
 assert.deepEqual(shell(mounted).attributes.position.array,shell(stock).attributes.position.array)
 assert.deepEqual(mounted.userData.size,stock.userData.size)
 for(const body of [stock,mounted]){
  body.updateMatrixWorld(true)
  const eyeX=body.userData.size.x/2-.0132,eyeY=body.position.y+body.userData.size.y-.09847+.065
  const hit=(x,y,side)=>new Raycaster(new Vector3(x,y,side),new Vector3(0,0,-side))
   .intersectObject(body).find(p=>!p.object.material.userData.printedCase)
  const side=body===mounted?-1:1
  for(const offset of [-.00365,.00365]){
   const eye=hit(eyeX+offset,eyeY,side)
   assert.match(eye.object.name,/ \/ glass$/)
   assert.doesNotMatch(hit(eyeX+offset,eyeY,-side).object.name,/ \/ glass$/)
   if(body===mounted)assert.ok(Math.abs(eye.point.z)<1e-7)
   else assert.ok(eye.point.z>.0055)
  }
  // The indicator on the main body stays on the viewing side.
  assert.match(hit(eyeX-.033,eyeY-.037,1).object.name,/ \/ glass$/)
 }
})

// Physical reliefs on the merged Three buffers, in mm. Ignore printed labels.
function surface(id){
 const body=inspectionMeter(meters[id])
 body.updateMatrixWorld(true)
 const depth=(a,b,c,x,y,z)=>new Raycaster(new Vector3(a,b,c).multiplyScalar(.001),new Vector3(x,y,z))
  .intersectObject(body).find(p=>!p.object.material.userData.printedCase)?.point
 return {
  front:(x,y)=>depth(x,y,1000,0,0,-1)?.z*1000,
  rear:(x,y)=>-depth(x,y,-1000,0,0,1)?.z*1000,
  top:(x,z)=>depth(x,1000,z,0,-1,0)?.y*1000,
  base:(x,z)=>-depth(x,-1000,z,0,1,0)?.y*1000
 }
}

test('Infrared windows lie inside the magnet, and only the original Tracker has a single rounded shoulder',()=>{
 const ir=surface('ir'),first=surface('tracker'),pulse=surface('tibber')
 for(const sign of [-1,1]){
  const glass=ir.front(sign*3.17,17.5)
  assert.ok(ir.front(sign*11,17.5)>glass+.3 && glass>ir.front(0,17.5)+.1)
  assert.ok(first.front(-1.28+sign*3.51,36.4)>first.front(-1.28,36.4)+.2)
  assert.ok(pulse.rear(sign*3.96,82)>pulse.rear(0,82)+.1)
 }
 assert.ok(Number.isNaN(first.front(-15,52))&&Number.isFinite(first.front(15,52)))
})

test('EcoTracker P1 has a raised faceted spine and six separate contacts in its end socket',()=>{
 const {front,top}=surface('ep1')
 for(let j=0;j<4;j++){
  const y=7.48+12*j
  for(const x of [-17,0,17])assert.ok(front(x,y)>front(x,y+5)+.88)
  assert.ok(front(0,y)>front(-17,y)+2)
 }
 for(let i=0;i<6;i++)for(const offset of [-.62,.62]){
  const x=(i-2.5)*1.24
  assert.ok(top(x,3.6)>top(x+offset,3.6)+.04)
 }
})

test('Reader USB-C tongues and the break in the HomeWizard ring remain exposed',()=>{
 for(const id of ['ir','tracker','ep1','efp1','wizard']){
  const {base}=surface(id),z=id==='wizard'||id==='efp1'?0:-1
  assert.ok(base(0,z)>base(0,z+1)+.03,id)
 }
 const {front}=surface('wizard')
 assert.ok(front(0,35)>front(0,11.3)+.1)
})

test('End contacts remain distinct on the HIT meter, original Shelly, Anker and EcoFlow',()=>{
 const hit=surface('hit'),shelly=surface('shelly')
 for(let i=0;i<8;i++){
  const x=-1.1+(i-3.5)*1.1
  assert.ok(hit.top(x,3.8)>hit.top(x+.55,3.8)+.04)
 }
 for(const z of [-8.33,4.09])for(let i=0;i<6;i++){
  const x=(i-2.5)*1.1
  assert.ok(hit.base(x,z)>hit.base(x+.55,z)+.04)
 }
 for(let i=0;i<4;i++)for(const x of [-2.35,2.35]){
  const z=16.45-i*9.36
  assert.ok(shelly.base(x,z)>shelly.base(x,z-1)+.04)
 }
 for(const [key,pitch,y] of [['anker',7.1,6.8],['ef',7.58,6]]){
  const {front}=surface(key)
  for(let i=0;i<4;i++)assert.ok(front((i-1.5)*pitch,y)>front((i-1)*pitch,y)+.4,key)
 }
})
