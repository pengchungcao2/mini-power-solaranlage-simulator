import assert from 'node:assert/strict'
import {Group,Vector3} from 'three'
import {defaultPlan,device,mod} from '../src/rules.js'
import {defaultAnchor,housing,shellMetrics,surfaces} from '../src/surfaces.js'
import {installedDevice,installedPose} from '../src/retrofit-layout.js'
import {ensure} from '../src/layout.js'
import {installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {wiring} from '../src/wiring.js'
import {drawCable} from '../src/cable-visual.js'
import {hmsLayout,hmsIds,pitch} from '../src/hms-terminals.js'
import {hmsHarness} from '../src/mc4.js'
import {makeLabHardware} from '../src/lab-hardware.js'

const v=(...p)=>new Vector3(...p)
const same=(a,b)=>assert.ok(a.distanceTo(b)<1e-5,a.toArray()+' != '+b.toArray())
// The free test anchors the case at the foot, the game at its centre.
for(const [id,key] of Object.entries(hmsIds)){
 const d=device(id),{width,height}=housing(d)
 const hw=makeLabHardware({i:{id:key,brand:'Hoymiles',kind:'micro',mppt:d.ports}})
 const {ports}=hw.inverter.userData,layout=hmsLayout(d,width,height)
 const tip=key=>v(...ports[key]).sub(v(0,height/2,0))
 layout.dc.forEach((pair,n)=>same(tip('pv'+n),pair.tip))
 same(tip('ac'),layout.ac.tip)
 hw.dispose()
}
let tested=0
for(const dev of ['hms','hms4','hms2000','hmsmix','hmsduo','hiAC']){
 const count=device(dev).ports
 const plan={...defaultPlan('pitch'),flow:1,width:12,depth:5,scenery:[],count}
 ensure(plan)
 const wx=shellMetrics(plan),faces=surfaces(plan,wx)
 const endpoints=plan.layout.map(panel=>panelTerminal(installedPanel(plan,panel,mod(panel.model)),false,'pitch'))
 for(const surface of ['roof','wall','ground']){
  const g={dev,plan,loc:3,cables:Array.from({length:count},(_,i)=>i+1)}
  const d=installedDevice(g)
  g.custom=defaultAnchor(plan,faces[surface],d)
  const {pose,anchor}=installedPose(g,faces,d)
  assert.equal(anchor.face,surface)
  const loom=wiring(g,wx,endpoints,v(1,1,.25),pose,anchor,d)
  const sockets=[]
  const units=d.rig?.towers??[{d:d.acOnly?device('hms4'):d,at:v(),center:d.acOnly?v(0,d.size[1]*.314,d.size[2]/2-.0203):v()}]
  for(const item of units){
   const {width,height}=housing(item.d)
   const layout=hmsLayout(item.d,width,height),group=new Group()
   hmsHarness(group,layout)
   const body=group.children[0]
   assert.equal(body.userData.pairs,item.d.ports)
   assert.ok(body.geometry.attributes.position.array.every(Number.isFinite))
   assert.equal(layout.ac.sign,1)
   for(const pair of layout.dc){
    const port=sockets.length
    assert.equal(pair.sign,port%2?1:-1)
    const socket=pose.port(port)
    same(socket,pose.local(pair.tip.clone().add(item.at).add(item.center)))
    assert.ok(sockets.every(v=>v.distanceTo(socket)>.037))
    sockets.push(socket)
    const route=loom.run(port)
    assert.ok(route.available)
    same(route.pts.at(-1),socket)
    same(route.mc4.axis,pair.axis.clone().applyQuaternion(pose.q))
    assert.ok(Math.abs(route.mc4.axis.dot(route.mc4.up))<1e-8)
    const loose=new Group(),lead=drawCable(loose,route,port,{plan,wx,loose:true})
    const pairEnd=loose.children.find(x=>x.name.startsWith('MC4'))
    assert.ok(pairEnd)
    const attr=lead.geometry.attributes
    assert.ok(attr.position.array.every(Number.isFinite))
    for(const gap of [1,.5,0]){
     lead.setBranchGap(gap)
     const origin=socket.clone().addScaledVector(route.mc4.axis,.046*gap)
     same(pairEnd.position,origin)
     same(v(0,0,1).applyQuaternion(pairEnd.quaternion),route.mc4.axis.clone().negate())
     for(const sign of [-1,1]){
      const end=v(0,sign*pitch,0).applyQuaternion(pairEnd.quaternion).add(pairEnd.position)
      same(end,origin.clone().addScaledVector(pose.up,sign*pitch))
     }
    }
    tested++
   }
  }
  assert.equal(sockets.length,count)
 }
}
console.log(tested,'HMS MC4 terminal pairs verified on roof, wall and ground')
