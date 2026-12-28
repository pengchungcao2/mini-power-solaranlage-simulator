import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {defaultPlan,mod} from '../src/rules.js'
import {Box3,Group,Vector3,Matrix4,PerspectiveCamera,Raycaster} from 'three'
// Render the normal mesh transforms without a GPU. Drawing a label does
// not affect the load envelope or the movement of wheels and doors.
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {panel}=await import('../src/equipment.js')
const {makeRetrofitScene}=await import('../src/retrofit-scene.js')
const {acCabinet,acStand,acStation}=await import('../src/retrofit-ac-scene.js')
const {acMaxMount,acStudyBay,floor:bayFloor}=await import('../src/retrofit-ac-layout.js')
const {makeLabHardware}=await import('../src/lab-hardware.js')
const {cordCurve}=await import('../src/retrofit-hardware.js')
const {deliveryLane}=await import('../src/delivery-lane.js')
const {lorry,bed,deck,braking}=await import('../src/delivery-truck.js')
const {laneHeight}=await import('../src/retrofit-shadow.js')
const {moveLoad,makeDelivery}=await import('../src/delivery.js')
const {mat,clean,box,scenery}=await import('../src/art.js')
hooks.deregister()
const near=(a,b)=>assert.ok(Math.abs(a-b)<.00001,a+' / '+b)
const vec=()=>new Vector3()
const x=node=>node.getWorldPosition(vec()).x
const print=()=>mat(0xffffff)
const point=(mesh,i)=>{
 const m=new Matrix4()
 mesh.getMatrixAt(i,m)
 return new Vector3().setFromMatrixPosition(m)
}
test('Roll door retracts under the roof, folded platform clears the shutter, lowered lift clears the road',()=>{
 const stage=new Group(),pose=lorry(stage,print)
 const door=stage.getObjectByName('Rolltor'),lift=stage.getObjectByName('Ladebordwand')
 const slats=door.children.find(m=>m.isInstancedMesh)
 pose(0,0,0,0)
 assert.ok(new Box3().setFromObject(lift).min.x>new Box3().setFromObject(door).max.x)
 const closed=point(slats,0)
 pose(0,1,.5,0)
 near(point(slats,1).y-point(slats,0).y,.171)
 assert.ok(point(slats,slats.count-1).x<-1)
 for(let i=0;i<=10;i++){
  pose(0,1,1,i/10,9+i/5)
  near(lift.position.y,bed-(bed-deck)*i/10)
  assert.ok(new Box3().setFromObject(lift).min.y>=0)
  assert.ok(point(slats,0).y>2.6)
  near(point(slats,0).y,point(slats,slats.count-1).y)
 }
 pose(0,0,0,0)
 assert.deepEqual(point(slats,0),closed)
 clean(stage)
})

test('Panel and accessory pallet pass the rear guides without changing their landing positions',()=>{
 const stage=new Group(),loads=[{length:2.1,width:1.2},{length:2.044,width:1.008}]
 const movers=loads.map((p,i)=>moveLoad(stage,{cargo:new Group(),length:p.length},i))
 for(let t=0;t<=11.7;t+=.1){
  const [a,b]=movers.map(move=>move(t,-7.45,bed))
  assert.ok(a.z-.6>17.5-1.136&&b.z+.504<17.5+1.136)
  assert.ok(a.z+.6<b.z-.504)
  for(const [i,p] of [a,b].entries())if(t<6.4)assert.ok(p.x+loads[i].length/2<-7.5)
 }
 for(const [i,move] of movers.entries()){
  const p=move(26,-7.45,deck)
  near(p.x,i?.614:-.638)
  near(p.z,8.824)
 }
 clean(stage)
})

function labels(t){
 const gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 const previous=globalThis.document
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(previous)globalThis.document=previous;else delete globalThis.document})
}
test('Jack clears the runners, lifts at the underside and rolls down the tail lift with its load',t=>{
 labels(t)
 for(const retrofit of [false,true]){
  const stage=new Group(),order={phase:'delivery',from:'hms',kind:'swap',dev:'eco5',kg:51}
  const g={dev:'hms',plan:defaultPlan('garden'),retrofit:{order,history:[]}}
  const scene=retrofit?makeRetrofitScene(stage,g):makeDelivery(stage,g)
  function pose(time){
   if(retrofit){order.progress=.799*time;scene.update(g)}
   else scene.pose(time/26)
   stage.updateMatrixWorld(true)
  }
  pose(retrofit?.5:11.72)
  const lift=stage.getObjectByName('Ladebordwand')
  const loads=retrofit?[stage.getObjectByName('Sendung').parent]:
   ['Modulpalette','Zubehör'].map(name=>stage.getObjectByName(name).children.find(n=>n.userData.width))
  for(const load of loads){
   const rig=load.parent,head=new Box3().setFromObject(rig.getObjectByName('Hydraulikblock'))
   const forks=new Box3().setFromObject(rig.getObjectByName('Gabelzinken'))
   const centre=load.getWorldPosition(vec())
   assert.ok(head.max.x<centre.x-(retrofit?.6:load.userData.length/2))
   assert.ok(forks.max.z-centre.z<(retrofit?.3295:load.userData.width/2-.152))
   const ray=new Raycaster(new Vector3(centre.x,0,centre.z+.232),new Vector3(0,1,0))
   near(ray.intersectObject(load)[0].point.y,forks.max.y)
  }
  const pitched=new Set(),down=new Raycaster(vec(),new Vector3(0,-1,0))
  for(let i=0;i<=80;i++){
   pose(retrofit?.565+.16*i/80:11.72+5*i/80)
   for(const load of loads){
    if(load.parent.rotation.z<-.01)pitched.add(load)
    const half=retrofit?.6:load.userData.length/2,side=retrofit?.39:load.userData.width/2-.078
    for(const z of [-side,side])for(const x of [-half,0,half]){
     const point=load.localToWorld(new Vector3(x,0,z))
     down.ray.origin.set(point.x,1,point.z)
     const y=down.intersectObject(lift)[0]?.point.y??0
     assert.ok(point.y>y,'wood penetrates the lift at '+i)
    }
   }
  }
  assert.equal(pitched.size,loads.length)
  pose(retrofit?.5:11.72)
  for(const load of loads)near(load.parent.rotation.z,0)
  scene.dispose()
 }
})
test('A17E2 never inherits a wall-mounted PV pose in the lab. Keep surveyed floor positions and avoid cables',()=>{
 const high={x:2,y:4,z:.06,w:.33,h:.18,d:.04,face:'wall'}
 const floor={x:-3.23,y:bayFloor,z:3.54,w:.72,h:.356,d:.335,face:'ground',yaw:0,tilt:0}
 const plan={site:'pitch',device:high,panels:[],house:{width:10,depth:8,deckY:3.2,deckWidth:4.6,deckDepth:1.86},
  wires:[{points:[{x:2,y:.5,z:0},{x:2,y:.5,z:3}]}]}
 const before=structuredClone(plan)
 for(const n of [0,1,3,4,5]){
  for(const face of ['wall','left','rail','roof','ground']){
   const fake={...high,face}
   const simulated=acStudyBay({...plan,battery:fake},n,true)
   assert.equal(simulated.face,'ground')
   near(simulated.y,bayFloor)
   near(simulated.h,.356+n*.275)
   assert.ok(Math.abs(simulated.x-2)>.60||simulated.z>3.36)
  }
  const saved=acStudyBay({...plan,battery:floor},n,true)
  near(saved.x,floor.x);near(saved.y,floor.y);near(saved.z,floor.z)
  const deck=acStudyBay({...plan,site:'balcony'},n,false)
  assert.equal(deck.face,'balcony')
  near(deck.y,plan.house.deckY+bayFloor)
 }
 assert.deepEqual(plan,before)
})

test('A17E2 anti-tip pairs fasten the correct decks to the plinth in the game and after a lab pack edit',t=>{
 labels(t)
 const id='sbmaxac',w=.72,d=.335
 for(const count of [-1,.5,6])assert.equal(acMaxMount(count).supported,false)
 for(let n=0;n<=5;n++){
  const tiers=n===0?[]:n<=3?[n]:[n,3]
  const mount=acMaxMount(n)
  assert.ok(mount.supported)
  assert.deepEqual(mount.anchors,tiers.map(k=>k*.275))
  const hardware=makeLabHardware({b:{id},integrated:true,units:{sbmaxac:1,bp7000:n}})
  for(const unit of [acCabinet(id,n),hardware.battery]){
   const stand=new Group()
   const {lead}=acStand(stand,unit,{w,d})
   const support=stand.getObjectByName('Solarbank Max · Kippsicherung')
   assert.equal(!!support,n>0)
   if(!support)continue
   stand.updateMatrixWorld(true)
   const bounds=new Box3().setFromObject(support)
   near(bounds.min.y,bayFloor)
   assert.ok(bounds.max.y>bayFloor+n*.275)
   assert.ok(bounds.min.z>=-(d+.20)/2)
   assert.ok(cordCurve(lead).getSpacedPoints(90).every(p=>bounds.distanceToPoint(p)>.025))
   // Probe the upper mounting screw, not the continuous post behind it.
   for(let k=1;k<=n;k++)for(const side of [-1,1]){
    const ray=new Raycaster(new Vector3(side*.238,bayFloor+k*.275+.054,-.165),new Vector3(0,0,-1),0,.021)
    assert.equal(ray.intersectObject(support).length>0,tiers.includes(k))
   }
   support.traverse(o=>{
    if(!o.isMesh)return
    const box=new Box3().setFromObject(o)
    // Inside the BP7000 silhouette only the narrow battery deck gap is free.
    if(box.max.z>-.1225&&box.max.y<bayFloor+n*.275+.005)
     assert.ok(tiers.some(k=>box.min.y>=bayFloor+k*.275-.00041&&box.max.y<bayFloor+k*.275+.005))
    if(box.max.y>bayFloor+n*.275+.005)assert.ok(box.max.z<-.1625)
   })
  }
  // The merged (draw-call batched) station must include the same posts.
  const station=acStation(new Group(),acCabinet(id,n),{x:2,y:bayFloor,z:1.71,w,h:n*.275+.356,d})
  station.show()
  const bay=new Box3().setFromObject(station.work.children[0])
  if(n)assert.ok(bay.max.y>=bayFloor+n*.275)
  station.dispose()
  hardware.dispose()
 }
})

test('A17E2 uses its right AC socket at every tier. BP7000-only deliveries do not ship the head again',t=>{
 labels(t)
 const id='sbmaxac',w=.72,d=.335
 for(let n=0;n<=5;n++){
  const unit=acCabinet(id,n),ports=unit.userData.ports
  assert.ok(!Object.keys(ports).some(p=>p.startsWith('pv')))
  near(unit.userData.size.height,.356+n*.275)
  near(ports.ac[0],.356)
  near(ports.ac[1],.298+n*.275)
  const {lead}=acStand(new Group(),unit,{w,d})
  const path=cordCurve(lead)
  assert.ok(path.getLength()<=3)
  assert.ok(path.getSpacedPoints(90).every(p=>p.x>.335))
 }
 for(const added of [0,1,3]){
  const order={phase:'delivery',from:'hms',dev:'hms',kind:'ac',acStorage:id,acPacks:5,
   kg:added?63*added:392,...(added?{pack:'bp7000',quantity:added}:{extraPack:'bp7000',extraPacks:5})}
  const g={plan:{count:2},retrofit:{order,history:[]}}
  const site={acPosition:{x:0,y:.072,z:0,w,h:1.731,d},cutAC(){}}
  const stage=new Group(),scene=makeRetrofitScene(stage,g,site)
  for(const phase of ['delivery','unpack','isolate','place','connect','test']){
   order.phase=phase
   for(const progress of [0,.5,1]){
    order.progress=progress
    const view=scene.update(g)
    assert.ok([...view.eye.toArray(),...view.target.toArray()].every(Number.isFinite))
    if(phase==='unpack'){
     const carton=stage.getObjectByName('Sendung')
     assert.equal(!!carton.getObjectByName('AC-Speicher · '+id),!added)
     if(added)assert.ok(carton.getObjectByName('Expansion · bp7000'))
    }
   }
  }
  const station=stage.getObjectByName('AC · Speicherplatz')
  assert.equal(station.getObjectByName('AC-Speicher · '+id).userData.packs.length,5)
  assert.ok(station.getObjectByName('AC · Speicherleitung').visible)
  scene.dispose()
  assert.equal(stage.children.length,0)
 }
})
test('Parcels clear closed rear doors, pallets use the lift, wheel rotation follows travel in both directions',t=>{
 labels(t)
 for(const [dev,kg,n,hub] of [['solix',33,0],['eco',27,0],['zen',26,0],['solix',87,2],['eco5',51,0],
  ['solix',33,0,'dock'],['eco',27,0,'cable'],['eco5',51,0,'gateway'],['solix4',55,0,'dock']]){
  const order={phase:'delivery',from:'hms',kind:'swap',dev,kg,extraPack:n?'bp2700':null,extraPacks:n}
  if(hub)Object.assign(order,{kind:'parallel',from:dev,hub,parts:[{name:dev,kg},{name:hub,kg:hub==='dock'?14:hub==='cable'?1:9}]})
  const g={dev:'hms',plan:{count:2},retrofit:{order,history:[]}}
  const stage=new Group(),scene=makeRetrofitScene(stage,g)
  const pose=progress=>{order.progress=progress;scene.update(g);stage.updateMatrixWorld(true)}
  pose(0)
  const truck=stage.getObjectByName(kg<40?'Paketdienst':'Kofferwagen')
  assert.ok(truck)
  const wheel=truck.getObjectByName('Rad'),start=x(truck),turn=wheel.rotation.z
  const closed=hub&&kg<40?.07:.16
  for(const time of [0,closed,.25,.5,.75,.93,.999,closed]){
   pose(time)
   near((turn-wheel.rotation.z)*(kg<40?.352:.402),x(truck)-start)
   if(time>.92)assert.ok(x(truck)<(kg<40?-2.479:-7.45))
   if(hub){
    const extra=stage.getObjectByName(hub),load=stage.getObjectByName('Sendung')
    assert.ok(extra)
    if(kg>=40){
     const offset=load.worldToLocal(extra.getWorldPosition(vec()))
     const pad=stage.getObjectByName('Bodenkontakt · Sendung')
     near(pad.getWorldPosition(vec()).y,load.parent.parent.getWorldPosition(vec()).y)
     if(time===.5)assert.ok(load.getWorldPosition(vec()).y>pad.getWorldPosition(vec()).y+.04)
     near(offset.y,.148)
     assert.ok(offset.z-.107>-.6&&offset.z+.107<-.2)
    }else if(time<=.5){
     const offset=truck.worldToLocal(extra.getWorldPosition(vec()))
     near(offset.y,.601)
     assert.ok(offset.z<-.4&&offset.x<-.15)
    }else if(time>=.93){
     near(extra.getWorldPosition(vec()).y,.015)
     near(load.getWorldPosition(vec()).y,.015)
     assert.ok(x(extra)<-1&&x(extra)>-1.17)
     near(x(load),0)
    }
   }
   if(time>closed)continue
   const carton=stage.getObjectByName('Versandkarton'),bounds=new Box3()
   carton.traverseVisible(node=>{
    if(node.isMesh&&node.geometry.type!=='PlaneGeometry')bounds.expandByObject(node,true)
   })
   if(kg<40){
    const door=truck.getObjectByName('Hecktür links')
    assert.ok(bounds.max.x<new Box3().setFromObject(door).min.x,dev)
    near(bounds.min.y,.601)
   }else{
    assert.ok(bounds.max.x<x(truck)-.05)
    near(bounds.min.y,bed)
   }
  }
  if(hub){
   if(kg<40){
    const addon=stage.getObjectByName(hub),main=stage.getObjectByName('Sendung')
    const lid=addon.getObjectByName('Zubehör · Deckel')
    let prev=null
    for(let i=0;i<=200;i++){
     pose(i/200)
     const a=addon.getWorldPosition(vec()),b=main.getWorldPosition(vec())
     if(i<16)near(x(truck)-a.x,.073-lid.position.z)
     else assert.ok(a.distanceTo(prev)<1,'Accessory jumps between frames at '+i)
     prev=a
     if(i>=71){near(b.y,.015);near(b.x,0);near(b.z,8.824)}
     if(i===136){
      assert.ok(a.y>.64&&a.z<17&&a.z>9)
      const hands=[]
      stage.traverseVisible(node=>{if(node.name==='Arbeitshandschuh')hands.push(node.getWorldPosition(vec()))})
      assert.equal(hands.length,2)
      for(const s of [-1,1]){
       const grip=addon.localToWorld(new Vector3(s*((hub==='cable'?.289:.498)/2+.059),.59*lid.position.y,0))
       assert.ok(hands.some(h=>grip.distanceTo(h)<.001))
      }
     }
     if(i>=160){
      near(a.y,.015);assert.ok(a.x<-1&&a.x>-1.17);near(a.z,8.824-.356)
      const pads=[]
      stage.traverseVisible(node=>{
       if(node.name==='Bodenkontakt · Sendung')pads.push(node.getWorldPosition(vec()))
       if(node.name==='Bodenkontakt · Schuh'){
        assert.ok(node.material.depthTest&&!node.material.depthWrite)
        const height=node.getWorldPosition(vec()).y
        assert.ok(height>.0145&&height<.022)
       }
      })
      assert.equal(pads.length,2)
      assert.ok(pads.some(v=>v.distanceTo(a)<1e-6)&&pads.some(v=>v.distanceTo(b)<1e-6))
     }
    }
   }
   order.phase='unpack';pose(.1)
   const extra=stage.getObjectByName(hub)
   near(extra.getWorldPosition(vec()).y,.015)
   assert.ok(x(extra)<-.9)
  }
  scene.dispose()
  assert.equal(stage.children.length,0)
 }
})

test('Van stops, courier grips before lifting, plants both boots before lowering and releases before backing away',t=>{
 labels(t)
 for(const speed of [1.63,1.8,1.875]){
  assert.equal(braking(0,speed),1)
  assert.equal(braking(1.1,speed),0)
  assert.ok(braking(.999,speed)<3e-9)
  let velocity=speed
  for(let i=1;i<=200;i++){
   const next=200*(braking((i-1)/200,speed)-braking(i/200,speed))
   assert.ok(next>=0&&next<=velocity+1e-10)
   velocity=next
  }
 }
 for(const [dev,kg,hub] of [['solix',33],['zen',26],['eco',27],['solix',33,'dock'],['eco',27,'cable']]){
  const order={phase:'delivery',from:'hms',kind:'swap',dev,kg}
  if(hub)Object.assign(order,{kind:'parallel',from:dev,hub,parts:[{name:dev,kg},{name:hub,kg:hub==='dock'?14:1}]})
  const g={dev:'hms',plan:{count:2},retrofit:{order,history:[]}}
  const stage=new Group(),scene=makeRetrofitScene(stage,g)
  const frame=u=>{order.progress=u;scene.update(g);stage.updateMatrixWorld(true)}
  const pose=u=>frame(.799*(hub?.66+.34*(u-.22)/.78:u))
  pose(.22)
  const feet=stage.getObjectsByProperty('name','Arbeitsschuh')
  const hands=stage.getObjectsByProperty('name','Arbeitshandschuh')
  const handles=stage.getObjectsByProperty('name','Tragegriff')
  const accessory=hub&&stage.getObjectByName(hub),lid=hub&&accessory.getObjectByName('Zubehör · Deckel')
  const world=node=>node.getWorldPosition(vec())
  assert.equal(feet.length,2)
  assert.equal(hands.length,2)
  const grounded=()=>{
   const boots=feet.map(world)
   assert.ok(boots[0].distanceTo(boots[1])>.135,'ankles crossed at '+order.progress)
   const level=boots.map(p=>p.y-.095-laneHeight(p.z))
   near(Math.min(...level),0)
   return boots
  }
  let stance,previous
  for(let i=220;i<=1000;i++){
   const u=i/1000;pose(u)
   const boots=grounded()
   // A sample may straddle a change of support. At this resolution one
   // boot must still have travelled less than 4 mm between observations.
   if(previous)assert.ok(Math.min(...boots.map((v,j)=>v.distanceTo(previous[j])))<.004)
   previous=boots
   if(i===881)stance=boots
   if(i>=881&&i<=967)boots.forEach((v,j)=>near(v.distanceTo(stance[j]),0))
   if(i<347||i>967)continue
   const grips=hub?[-1,1].map(s=>accessory.localToWorld(new Vector3(
    s*((hub==='cable'?.289:.498)/2+.059),.59*lid.position.y,0)))
    :handles.map(node=>node.localToWorld(new Vector3(Math.sign(node.parent.position.x)*.067,0,0)))
   const palms=hands.map(world)
   for(const grip of grips)near(Math.min(...palms.map(p=>p.distanceTo(grip))),0)
   for(const glove of hands){
    const loose=glove.children[0].morphTargetInfluences[0]
    if(i===347||i===967)near(loose,1)
    if(i>=358&&i<=957)near(loose,0)
   }
  }
  for(let i=0;i<200;i++){
   frame(.799+.123*i/200);grounded()
   if(hub){frame(.799*(.44+.22*i/200));grounded()}
  }
  const replay=()=>{pose(.647);return [...feet,...hands].map(node=>node.matrixWorld.toArray())}
  const sample=replay()
  pose(1);pose(.22)
  assert.deepEqual(replay(),sample)
  scene.dispose()
 }
})

test('An accessory opens with the main shipment and exposes only the purchased hub or jumper',t=>{
 labels(t)
 const bounds=root=>{
  const b=new Box3()
  root.traverseVisible(node=>{
   if(node.isMesh&&node.geometry.type!=='PlaneGeometry')b.expandByObject(node,true)
  })
  return b
 }
 for(const [dev,kg,hub,n=0] of [['solix',33,'dock'],['solix4',55,'dock'],['eco5',51,'gateway'],
  ['eco',27,'cable'],['solix4',299,'dock',5],['solix',33,null]]){
  const parts=[{name:dev,kg}]
  if(hub)parts.push({name:'Extra',kg:1})
  const order={phase:'unpack',kind:'parallel',from:dev,dev,kg,parts,hub:hub||'dock',
   extraPacks:n,extraPack:n?'bp5000':null}
  const stage=new Group(),g={dev,plan:{count:2},retrofit:{order,history:[]}}
  const scene=makeRetrofitScene(stage,g)
  const pose=(progress,w=1440,h=900)=>{
   order.progress=progress
   const view=scene.update(g,w/h)
   stage.updateMatrixWorld(true)
   return view
  }
  pose(0)
  const add=stage.getObjectByName('Extra'),main=stage.getObjectByName('Versandkarton')
  if(dev==='solix'){
   const lamps=[]
   stage.getObjectByName('Sendung').traverse(p=>{if(p.name.endsWith(' / led'))lamps.push(p.material.color.g)})
   assert.ok(lamps.length&&lamps.every(v=>v<.03),'no light before AC '+lamps)
  }
  if(!hub){
   pose(1)
   assert.equal(stage.getObjectByName('Zubehör · Deckel'),undefined,'third unit reuses the installed Dock')
   scene.dispose()
   continue
  }
  const lid=add.getObjectByName('Zubehör · Deckel'),front=add.getObjectByName('Zubehör · Stirnwand')
  const placed=add.getWorldPosition(vec())
  order.phase='delivery';pose(1)
  if(kg<40)near(placed.distanceTo(add.getWorldPosition(vec())),0)
  else{
   const pallet=stage.getObjectByName('Sendung'),seat=pallet.worldToLocal(add.getWorldPosition(vec()))
   assert.ok(seat.z+lid.position.z>-.6,'accessory overhangs its pallet')
  }
  order.phase='unpack'
  const tray=()=>add.getObjectByName('Zubehör · Einlage')
  assert.ok(!tray())
  for(let i=0;i<=24;i++){
   pose(i/24)
   const a=bounds(add),b=bounds(main)
   near(placed.distanceTo(add.getWorldPosition(vec())),0)
   near(a.min.y,.015)
   assert.ok(a.max.x+.012<b.min.x,dev+' parcel overlap at '+i)
   if(!i){near(lid.rotation.x,0);near(front.rotation.x,0)}
   if(i===12)assert.ok(lid.rotation.x<-1&&front.rotation.x===0)
  }
  assert.ok(lid.rotation.x<-2.5&&front.rotation.x>1.5&&tray().visible)
  const hardware=tray().children.filter(node=>node.userData.id===hub)
  assert.equal(hardware.length,hub==='cable'?2:1)
  if(hub==='cable'){
   const cord=tray().children.find(n=>n.geometry?.type==='TubeGeometry')
   const {path}=cord.geometry.parameters
   assert.ok(Math.abs(path.getLength()-.55)<.002)
   for(const [i,plug] of hardware.entries()){
    const ends=['left','right'].map(key=>vec().fromArray(plug.userData.ports[key]).applyMatrix4(plug.matrix))
    near(path.getPoint(i).distanceTo(ends[0]),0)
    assert.ok(Math.abs(ends[1].z)<Math.abs(ends[0].z),'collars face the centre of the tray')
   }
  }
  const contents=bounds(tray()),origin=add.getWorldPosition(vec())
  assert.ok(contents.max.y<origin.y+lid.position.y-.003)
  assert.ok(contents.min.z>origin.z+lid.position.z+.003&&contents.max.z<origin.z-lid.position.z-.003)
  for(const [w,h] of [[1440,900],[390,844],[320,720]]){
   const {eye,target,shiftX,shiftY}=pose(1,w,h)
   const cam=new PerspectiveCamera(w/h<.625?55:41,w/h,.038,240)
   cam.position.copy(eye);cam.lookAt(target)
   cam.setViewOffset(w,h,-w*shiftX,h*shiftY,w,h);cam.updateMatrixWorld()
   for(const node of [main,add]){
    const b=bounds(node)
    for(const x of [b.min.x,b.max.x])for(const y of [b.min.y,b.max.y])for(const z of [b.min.z,b.max.z]){
     const v=new Vector3(x,y,z).project(cam)
     assert.ok(Math.abs(v.x)<.97&&v.y>-.64&&v.y<.85,dev+' '+w+' camera crop '+v.toArray())
    }
   }
   for(const unit of hardware){
    const a=bounds(unit),point=a.getCenter(vec())
    const hit=new Raycaster(eye,point.sub(eye).normalize()).intersectObject(add)[0]
    assert.ok(hit&&hit.object.parent===unit,dev+' '+w+' hardware hidden by cardboard')
   }
  }
  pose(0)
  assert.ok(!tray().visible)
  near(lid.rotation.x,0);near(front.rotation.x,0)
  scene.dispose()
 }
})

test('A pallet steers past low pine branches, stays in the gateway and restores the blocked road after inspection',t=>{
 labels(t)
 const stage=new Group(),pine=scenery(stage,'pine')
 pine.position.set(-2.2,0,14.1)
 const house=box(stage,-13,2,17.5,4,4,3.98,0xeeddbb)
 const distant=box(stage,14,2,17.5,4,4,3.98,0xeeddbb)
 const order={phase:'delivery',from:'solix',kind:'panel',model:'joly',qty:1,site:'pitch',mountName:'KSENG',
  parts:[{name:'Jolywood'},{name:'KSENG'},{name:'MC4'}]}
 const g={dev:'solix',plan:{count:1,id:'pitch'},retrofit:{order,history:[]}}
 const rig=makeRetrofitScene(stage,g)
 const lane=deliveryLane(order,[pine,house,distant].map(node=>({node,collider:true})),[])
 const pose=(phase,progress)=>{
  Object.assign(order,{phase,progress})
  const delta=lane.apply(phase,rig.root)
  rig.update(g)
  stage.updateMatrixWorld(true)
  return delta
 }
 const dx=pose('delivery',.688)
 const load=stage.getObjectByName('Modulpalette'),cargo=load.children.find(n=>n.userData.width)
 const crown=new Box3()
 pine.traverse(m=>{
  if(m.isMesh&&m.geometry.type!=='PlaneGeometry')crown.expandByObject(m,true)
 })
 assert.ok(dx>0&&pine.visible&&distant.visible)
 assert.equal(house.visible,false)
 assert.equal(lane.concealed.size,1)
 // This pallet corner originally cut a low branch at X = -1.226.
 assert.ok(x(cargo)-cargo.userData.width/2>crown.max.x)
 for(let i=0;i<=100;i++){
  near(pose('delivery',i/100),dx)
  const z=cargo.getWorldPosition(vec()).z
  if(Math.abs(z-12)<1.2)assert.ok(Math.abs(x(cargo))+cargo.userData.width/2<1.8)
 }
 near(pose('collect',1),dx)
 near(pose('unpack',.5),dx)
 assert.equal(house.visible,false)
 near(lane.apply('isolate',rig.root),0)
 assert.ok(pine.visible&&house.visible&&distant.visible)
 assert.equal(lane.concealed.size,0)
 rig.dispose()
 clean(stage)
})

test('Ground equipment is avoided first, a blocked unit and its wires return on handover, and swap boxes stop at collect',()=>{
 const stage=new Group(),root=new Group(),plant=new Group(),cables=new Group(),unlit=new Group()
 stage.add(root,plant,cables,unlit)
 unlit.visible=false
 const body=box(plant,-.638,.234,8.824,.538,.416,.28,0x444444)
 // A wire crossing the lane on its own must not move the truck.
 box(plant,0,.03,8.824,8,.01,.01,0x222222)
 const installed=[{node:plant,body,also:[cables,unlit]}]
 const order={kind:'panel',qty:1,model:'joly',cents:17000}
 const before=JSON.stringify(order)
 const lane=deliveryLane(order,[],installed)
 const x0=body.position.clone()
 const dx=lane.apply('delivery',root)
 assert.ok(dx>.6+.538/2&&plant.visible&&cables.visible)
 near(lane.apply('collect',root),dx)
 near(lane.apply('unpack',root),dx)
 near(lane.apply('isolate',root),0)
 assert.deepEqual(body.position,x0)
 assert.equal(JSON.stringify(order),before)
 body.scale.x=7
 const blocked=deliveryLane(order,[],installed)
 blocked.apply('delivery',root)
 assert.ok(!plant.visible&&!cables.visible&&!unlit.visible)
 blocked.apply('isolate',root)
 assert.ok(plant.visible&&cables.visible&&!unlit.visible)
 const house=box(stage,-5,2,17.5,4,4,3.98,0xeeddbb)
 const swap=deliveryLane({kind:'swap',ship:'parcel'},[{node:house,collider:true}],[])
 near(swap.apply('delivery',root),0)
 assert.equal(house.visible,false)
 swap.apply('collect',root)
 assert.equal(house.visible,false)
 swap.apply('unpack',root)
 assert.ok(house.visible&&!swap.concealed.size)
 swap.apply('delivery',root)
 swap.restore()
 assert.ok(house.visible&&!swap.concealed.size)
 clean(stage)
})

test('Opening cartons on the path or a pallet keeps lids, pull straps and wings above their supports',t=>{
 labels(t)
 for(const [dev,kg,n] of [['solix',33,0],['eco',27,0],['eco5',51,0],['solix4',55,0],['solix',87,2]]){
  const order={phase:'unpack',kind:'parallel',dev,from:dev,kg,extraPack:n?'bp2700':null,extraPacks:n}
  const stage=new Group(),g={dev,plan:{count:2},retrofit:{order,history:[]}}
  const scene=makeRetrofitScene(stage,g)
  const pose=progress=>{order.progress=progress;scene.update(g);stage.updateMatrixWorld(true)}
  pose(0)
  const root=stage.getObjectByName('Versandkarton'),lids=[],handles=[]
  root.traverse(node=>{
   if(node.name==='Kartonklappe')lids.push(node)
   if(node.name==='Tragegriff')handles.push(node)
  })
  assert.equal(lids.length,2)
  assert.equal(handles.length,kg<40?2:0)
  const floor=root.getWorldPosition(vec()).y+(kg<40?0:.148)
  for(const progress of [...Array.from({length:51},(_,i)=>i/50),.45,0]){
   pose(progress)
   for(const node of [...lids,...handles]){
    if(!node.parent.visible)continue
    const bounds=new Box3().setFromObject(node,true)
    assert.ok(bounds.min.y>=floor-1e-5,dev+' '+node.name+' penetrates support at '+progress)
    if(progress===0)near(node.rotation.x,0)
    if(progress===1&&node.name==='Kartonklappe'){
     assert.ok(bounds.min.y<floor+.015,'lid did not settle on the floor')
     const a=node.localToWorld(new Vector3(0,0,Math.sign(node.rotation.x)*-.1))
     const b=node.getWorldPosition(vec()),center=root.getWorldPosition(vec())
     assert.ok(Math.abs(a.x-center.x)+Math.abs(a.z-center.z)>
      Math.abs(b.x-center.x)+Math.abs(b.z-center.z),'lid folded back inwards')
    }
   }
   if(progress===0)for(const handle of handles)near(handle.scale.x,1)
  }
  scene.dispose()
 }
})

test('Unpacking on the garden path keeps the cardboard and padding clear of the original PV cables',t=>{
 labels(t)
 for(const count of [1,3]){
  const layout=(count===1?[0]:[-1.98,0,1.98]).map(u=>({model:'joly',u,v:0,yaw:0}))
  const plan={...defaultPlan('garden'),houseType:'duplex',flow:1,layout,count,width:count===1?6.4:9,depth:count===1?3.8:6,tilt:20}
  const dev=count===1?'hms':'hms4',cables=[1,3,2].slice(0,count)
  const order={phase:'unpack',kind:'swap',from:dev,dev:'solix',connections:count,kg:33}
  const stage=new Group(),g={dev,plan,loc:0,built:layout,ac:true,cables,retrofit:{order,history:[]}}
  const scene=makeRetrofitScene(stage,g)
  const pose=progress=>{order.progress=progress;scene.update(g);stage.updateMatrixWorld(true)}
  pose(0)
  const carton=stage.getObjectByName('Versandkarton'),origin=carton.getWorldPosition(vec()),boxBounds=new Box3()
  near(origin.y,.044)
  const old=stage.getObjectByName('Altgerät · PV 1')
  assert.ok(old.visible)
  for(let i=0;i<=24;i++){
   pose(i/24)
   assert.ok(origin.distanceTo(carton.getWorldPosition(vec()))<1e-6)
   carton.traverseVisible(node=>{
    if(node.isMesh&&node.geometry.type!=='PlaneGeometry')boxBounds.expandByObject(node,true)
   })
  }
  assert.ok(boxBounds.min.z>1.135,'packaging reached the entry steps')
  const p=vec(),clearance=boxBounds.expandByScalar(.012)
  for(const port of [...cables,'AC']){
   const lead=stage.getObjectByName('Altgerät · '+(port==='AC'?port:'PV '+port))
   const mesh=lead.children[0]
   assert.ok(lead.visible&&mesh.isMesh)
   for(let j=0;j<mesh.geometry.attributes.position.count;j++){
    mesh.getVertexPosition(j,p).applyMatrix4(mesh.matrixWorld)
    assert.ok(!clearance.containsPoint(p),'cable '+port+' crosses open carton')
   }
  }
  scene.dispose()
 }
})

test('Folded factory leads stay inside each shipment frame and deployed tails reach the routing origin',t=>{
 const gradient=()=>({addColorStop(){}})
 const ctx=new Proxy({createLinearGradient:gradient,createRadialGradient:gradient},
  {get:(target,k)=>target[k]??(()=>{})})
 const previous=globalThis.document
 globalThis.document={createElement:()=>({getContext:()=>ctx})}
 t.after(()=>{if(previous)globalThis.document=previous;else delete globalThis.document})
 const flex=mod('flex')
 const flat=new Box3().setFromObject(panel(new Group(),flex,false,false,true),true)
 assert.ok(flat.min.z>=-flex.th/2-.0001&&flat.max.y<=flex.h/2+.0001,'packed tails inside the carton')
 const outward=panel(new Group(),flex)
 outward.updateMatrixWorld(true)
 for(const s of [-1,1]){
  const over=new Raycaster(new Vector3(s*.105,flex.h/2+.024,-1),new Vector3(0,0,1))
  assert.ok(over.intersectObject(outward).length>0,'both extensions turn around the top rim')
  const seat=new Raycaster(new Vector3(.05+s*.0075,-.198,-1),new Vector3(0,0,1))
  assert.ok(seat.intersectObject(outward)[0]?.point.z<-.029,'both tails arrive at the rear loom')
 }
 for(const id of ['joly','ulica','aiko'])for(const portrait of [false,true]){
  const m=mod(id),stage=new Group()
  const folded=panel(stage,m,portrait,false,true)
  const bounds=new Box3().setFromObject(folded,true)
  assert.ok(bounds.min.z>=-m.th/2-.0001,id+' intersects the next laminate')
  const fitted=panel(stage,m,portrait)
  fitted.updateMatrixWorld(true)
  for(const s of [-1,0,1]){
   const at=portrait?[-s*m.h/3,0,-1]:[0,s*m.h/3,-1]
   const hit=new Raycaster(new Vector3(...at),new Vector3(0,0,1)).intersectObject(fitted)[0]
   assert.ok(hit?.point.z<-.005,id+' split box '+s)
  }
  for(const s of [-1,1]){
   const start=new Vector3(.05+s*.0075,-.194,-1)
   const hit=new Raycaster(start,new Vector3(0,0,1)).intersectObject(fitted)[0]
   assert.ok(hit?.point.z<-.029,id+' harness '+s)
  }
 }
})
