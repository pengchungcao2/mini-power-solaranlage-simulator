// node tests/geometry/roof-balcony72.mjs
// The three installed non-garden layouts from the web placement check.
// Keep the socket assignments and both player bends when turning the unit.
import assert from 'node:assert/strict'
import {Group} from 'three'
import {solid,contact} from './mesh-audit.mjs'
import {labels,jacketMargin} from './yard30.mjs'
import {defaultPlan,device} from '../../src/rules.js'
import {fitQuantity,ensure} from '../../src/layout.js'
import {surfaces,shellMetrics,machinePose} from '../../src/surfaces.js'
import {wiring} from '../../src/wiring.js'
import {outletWorld} from '../../src/ac-outlet.js'
import {drawCable,commissionRuns} from '../../src/cable-visual.js'
const {equipmentInstance}=await import('../../src/atelier3d.js')
const {createMount}=await import('../../src/mounts.js')
const {pvFrame}=await import('../../src/retrofit-pv-placement.js')
const layouts=[
 ['balcony','zen','balcony',3.006,[1.684,.784],[-.568,1.28],[.91,.848],[2,4]],
 ['pitch','sxt500pro','yardRight',0,[7.051,-3.551],[7.346,-2.191],[7.087,-5.304],[1,3,4,2]],
 ['flat','sxt500','roof',5.87,[-4.049,-6.194],[-3.659,-5.408],[1.742,-6.127],[1,2,3,4]]
]
const restore=labels()
let cases=0,lines=0,pairs=0,supports=0,units=0,minMm=Infinity
try{
 for(const [site,dev,face,y,anchor,dc,ac,cables] of layouts){
  const plan={...defaultPlan(site),flow:1,count:cables.length}
  fitQuantity(plan)
  ensure(plan)
  const wx=shellMetrics(plan),d=device(dev),point=([x,z])=>({face,x,y,z})
  const frames=plan.layout.map((_,i)=>pvFrame(plan,i,undefined,createMount))
  const terminals=frames.map(f=>f.at(.05,-.2,-.032))
  for(let yaw=-180;yaw<180;yaw+=15){
   const label=site+' '+yaw
   const custom={...point(anchor),yaw}
   const g={plan,dev,loc:3,custom,bends:[[point(dc)]],acBends:[point(ac)],cables}
   const pose=machinePose(surfaces(plan)[face],custom,d)
   const stage=new Group()
   for(const f of frames){f.b.position.copy(f.place);stage.add(f.b)}
   const appliance=equipmentInstance(stage,pose,d,false)
   const circuit=wiring(g,wx,terminals,outletWorld(plan,wx).point,pose,custom,d)
   const overview={links:[]},links=overview.links
   for(const id of [...cables.keys(),'ac'])drawCable(stage,circuit.run(id),id,{plan,wx,overview})
   assert.equal(links.length,cables.length+1,label)
   assert.ok(circuit.lengths().complete,label)
   const snapshot=()=>JSON.stringify([g,circuit.lengths(),links.map(l=>l.path)])
   const before=snapshot()
   commissionRuns(g,pose,links,frames)
   assert.equal(snapshot(),before,label+' survey or bill changed')
   stage.updateMatrixWorld(true)
   const stands=frames.map(f=>solid(f.b)),box=solid(appliance),wires=links.map(l=>solid(l.cable))
   for(const [i,l] of links.entries()){
    const wire=wires[i],k=l.span.knots,key=label+' line '+l.id
    const mm=l.id==='ac'?1000*(l.path.meters-k.slice(1).reduce((s,v,j)=>s+v.distanceTo(k[j]),0)):jacketMargin(l).marginMm
    assert.ok(mm>=0,key+' over budget')
    minMm=Math.min(minMm,mm)
    for(let j=0;j<i;j++){
     assert.ok(!contact(wire,wires[j]),key+' touches line '+links[j].id)
     pairs++
    }
    for(const stand of stands){
     assert.ok(!contact(wire,stand),key+' touches array')
     supports++
    }
    // The AC sleeve seats on its own socket face. Nothing else on
    // the cabinet is exempt, including its legs and the underside.
    const axis=k[1].clone().sub(k[0]).normalize()
    if(l.id==='ac')assert.ok(k[0].distanceTo(pose.ac)<1e-6,key+' shifted socket')
    const hits=contact(wire,box,p=>{
     if(l.id!=='ac')return true
     const v=p.clone().sub(pose.ac),axial=v.dot(axis)
     return axial<-.00001||axial>.00051||v.addScaledVector(axis,-axial).length()>.017
    })
    assert.ok(!hits,key+' touches appliance')
    units++
    lines++
   }
   cases++
  }
 }
}finally{restore()}
assert.deepEqual([cases,lines,pairs,supports,units],[72,312,552,1104,312])
console.log(JSON.stringify({cases,lines,pairs,supports,units,minMm}))
