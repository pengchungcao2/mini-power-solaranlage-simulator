import {test} from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group,Box3,Vector3,PerspectiveCamera} from 'three'
import {defaultPlan,config,mod} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {mounting,clips} from '../src/assembly.js'
import {makeFastener} from '../src/hardware.js'
import {createMount} from '../src/mounts.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation} from '../src/operation.js'
import {enterHome} from '../src/room-plan.js'
import {tigoOrder,tigoQuote} from '../src/retrofit.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {surfaces,shellMetrics} from '../src/surfaces.js'
import {wiring} from '../src/wiring.js'
import {drawCable} from '../src/cable-visual.js'
import {outletWorld} from '../src/ac-outlet.js'
import {fromGame,newRig} from '../src/lab-project.js'
import catalog from '../src/lab-home-catalog.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {panelTerminal,spatialPlan} from '../src/lab-spatial.js'
import {labels} from './geometry/yard30.mjs'
import {solid,contact} from './geometry/mesh-audit.mjs'

const loader=registerHooks({load(url,c,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,c)
}})
const {panel,mountedPanel}=await import('../src/equipment.js')
const {pvFrame}=await import('../src/retrofit-pv-placement.js')
const {buildEstate}=await import('../src/lab-estate.js')
const {optimizerDetail,optimizerCamera,tigoModel}=await import('../src/tigo-model.js')
loader.deregister()

const V=(...xyz)=>new Vector3(...xyz)
const near=(x,y)=>assert.ok(x.distanceTo(y)<1e-6,x.toArray()+' vs '+y.toArray())
function commissioned(){
 const plan={...defaultPlan('garden'),count:5,width:9,depth:6}
 ensure(plan)
 const dev='hit10',offer=quote(plan,dev,{complete:true,net:6,dc:Array(5).fill(3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 const g={plan,dev,receipt,phase:'operation',ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:plan.layout.map(()=>1)}
 g.operation=newOperation(config(g));enterHome(g.operation,plan)
 g.built[2].shade=.58
 return g
}
function installed(g){
 return g.built.map((o,i)=>{
  const f=pvFrame(g.plan,i,o.model)
  const node=mountedPanel(new Group(),f,false,g.built,i)
  return {f,node}
 })
}

test('A paid 725 W optimizer changes just module 3, survives reload and can be inspected behind the glass',t=>{
 t.after(labels())
 const g=commissioned(),before=installed(g)
 assert.ok(before.every(o=>!o.node.getObjectByName(tigoModel)))
 const q=tigoQuote(g,[2])
 assert.equal(q.cents,3090)
 assert.equal(tigoOrder(g,q),true)
 assert.equal(g.retrofit.history.at(-1).phase,'done')
 assert.equal(mod('joly').tigo,undefined)
 for(const saved of [g,JSON.parse(JSON.stringify(g))]){
  const view=installed(saved)
  for(const [i,{node}] of view.entries()){
   assert.equal(node.getObjectsByProperty('name',tigoModel).length,i===2?1:0)
   if(i!==2)assert.ok(before[i].node.children.every((m,j)=>m.geometry===node.children[j].geometry))
  }
  const frames=view.map(o=>o.f)
  saved.operation.view='outside'
  assert.equal(optimizerDetail(saved,frames),undefined)
  saved.operation.view='modules'
  const detail=optimizerDetail(saved,frames)
  assert.equal(detail.scene.children[0].userData.panelIndex,2)
  near(view[2].node.position,frames[2].center)
  const kit=detail.scene.getObjectByName(tigoModel)
  for(const [w,h,fov,card] of [[1440,900,41,{right:446,width:390}],[390,844,55,{top:224,width:366}]]){
   const [eye,aim,x,y]=optimizerCamera(detail,w,h,fov,card,60)
   const cam=new PerspectiveCamera(fov,w/h,.038,240)
   cam.position.copy(eye);cam.lookAt(aim);cam.setViewOffset(w,h,-x*w,y*h,w,h)
   cam.updateMatrixWorld(true);detail.scene.updateMatrixWorld(true)
   for(const node of [kit.children[0],kit.getObjectByName('MC4 · −'),kit.getObjectByName('MC4 · +')]){
    node.traverse(m=>{
     if(!m.isMesh)return
     const a=m.geometry.attributes.position
     for(let i=0;i<a.count;i++){
      const v=V().fromBufferAttribute(a,i).applyMatrix4(m.matrixWorld).project(cam)
      const px=(1+v.x)*w/2,py=(1-v.y)*h/2
      assert.ok(px>(card.right??0)&&px<w&&py>60&&py<(card.top??h))
     }
    })
   }
  }
 }
 assert.ok(!panel(null,{...mod('joly'),tigo:true},false,false,true).getObjectByName(tigoModel))
})

test('Both installed string jackets begin in their sleeves and clear the optimizer on the middle module',t=>{
 t.after(labels())
 const g=commissioned(),{plan}=g
 assert.ok(tigoOrder(g,tigoQuote(g,[2])))
 const frames=installed(g),sheet=frames[2].node,optimizer=solid(sheet.getObjectByName(tigoModel))
 const d=installedDevice(g),wx=shellMetrics(plan),{pose,anchor}=installedPose(g,surfaces(plan,wx),d)
 const starts=frames.map(({f})=>f.at(.05,-.2,-.032))
 const circuit=wiring(g,wx,starts,outletWorld(plan,wx).point,pose,anchor,d)
 for(const i of [1,2]){
  const route=circuit.run(i),group=new Group()
  near(route.pts.at(i===2?0:-1),starts[2])
  const mesh=drawCable(group,route,i,{plan,wx})
  assert.ok(!contact(solid(group),optimizer))
  if(i===2)for(const sign of [-1,1]){
   const offset=sign>0?mesh.geometry.userData.sections*9:0
   const ring=V()
   for(let j=0;j<9;j++)ring.add(V().fromBufferAttribute(mesh.geometry.attributes.position,offset+j))
   near(sheet.worldToLocal(ring.divideScalar(9)),V(.05+sign*.0075,-.2,-.032))
  }
 }
})

test('Only Windows imports add a return from both sleeves to the saved centre route',()=>{
 const g=commissioned()
 assert.ok(tigoOrder(g,tigoQuote(g,[2])))
 const project=fromGame(g,config(g),catalog)
 const rig=resolveScenario(project,{...newRig('hit10lg3s'),installed:true},catalog)
 const plan=spatialPlan(project),slot=plan.panels[2]
 for(const origin of ['Spiel','UE5']){
  const estate=buildEstate({...project,origin},rig,plan)
  try{
   const kits=estate.panelRoot.getObjectsByProperty('name',tigoModel)
   assert.equal(kits.length,1)
   const sheet=kits[0].parent
   assert.equal(sheet.userData.panelIndex,2)
   const leads=[]
   for(const s of [-1,1]){
    const tail=sheet.getObjectByName('TS4 · UE '+(s>0?'+':'−'))
    if(origin==='Spiel'){assert.ok(!tail);continue}
    const path=tail.geometry.parameters.path
    near(path.getPoint(0),V(.05+s*.0075,-.2,-.032))
    const mid=path.getPoint(1).add(V(-s*.0042,0,0))
    near(sheet.localToWorld(mid),panelTerminal(slot,true,plan.site))
    const cable=solid(tail)
    assert.ok(!contact(cable,solid(kits[0])))
    leads.push(cable)
   }
   if(leads.length)assert.ok(!contact(...leads))
  }finally{estate.dispose()}
 }
})

test('Two module leads reach the matching inputs, two outputs return to the original string sleeves',t=>{
 t.after(labels())
 for(const model of ['joly','ulica','aiko'])for(const portrait of [false,true]){
  const sheet=panel(null,{...mod(model),tigo:true},portrait)
  const kit=sheet.getObjectByName(tigoModel),housing=kit.children[0]
  sheet.updateMatrixWorld(true)
  near(new Box3().setFromObject(housing).getSize(V()),
   portrait?V(.1397,.1384,.0229):V(.1384,.1397,.0229))
  const edge=model==='joly'?.534:.539
  for(const s of [-1,1]){
   const pole=s>0?'+':'−'
   const path=name=>kit.getObjectByName(name+' '+pole).geometry.parameters.path
   const lead=path('PV'),input=path('TS4 IN'),output=path('TS4 OUT')
   const mate=kit.getObjectByName('MC4 · '+pole)
   near(lead.getPoint(0),V(0,s*.432,.001))
   near(lead.getPoint(1),mate.position.clone().add(V(0,-.035,0)))
   near(input.getPoint(1),mate.position.clone().add(V(0,.035,0)))
   near(input.getPoint(0),V(.338-s*.0095,edge-.1157,-.023))
   near(output.getPoint(0),V(.30-s*.0095,edge-.1157,-.023))
   near(kit.localToWorld(output.getPoint(1)),V(.05+s*.0075,-.144,-.015))
  }
  const conductors=kit.children.filter(m=>m.geometry?.type==='TubeGeometry').map(m=>solid(m))
  assert.equal(conductors.length,6)
  for(const [i,a] of conductors.entries())for(const b of conductors.slice(i+1))assert.ok(!contact(a,b))
  kit.visible=false
  const panelBody=solid(sheet)
  kit.visible=true
  let contacts=0
  contact(solid(housing),panelBody,hit=>{
   const {x,y,z}=kit.worldToLocal(hit.clone())
   assert.ok(Math.abs(Math.abs(x-.30)-.039)<.0141&&y>=edge-1e-6&&y<=edge+.024001)
   assert.ok(Math.abs(z+.013)<1e-6||Math.abs(z+.015)<1e-6||Math.abs(y-edge)<1e-6)
   contacts++
  })
  assert.ok(contacts>0)
  const plugs=['+','−'].map(pole=>solid(kit.getObjectByName('MC4 · '+pole)))
  assert.ok(!contact(...plugs))
  for(const plug of plugs){
   assert.ok(!contact(plug,panelBody))
   for(const pole of ['+','−'])assert.ok(!contact(plug,solid(kit.getObjectByName('TS4 OUT '+pole))))
  }
  const fitted=solid(kit)
  for(const id of portrait?['pitch']:['flat','garden','balcony','wall']){
   const p={...defaultPlan(id),count:1,model}
   const mount=createMount(...mounting(p,0).args)
   mount.position.y=-mount.userData.centerY
   const rack=new Group();rack.add(mount);rack.rotation.x=(90-p.tilt)*Math.PI/180
   assert.ok(!contact(fitted,solid(rack)),model+' '+id)
   const screws=new Group()
   for(const q of clips(p,0))screws.add(makeFastener(q))
   if(screws.children.length)assert.ok(!contact(fitted,solid(screws)),model+' '+id+' fasteners')
  }
 }
})
