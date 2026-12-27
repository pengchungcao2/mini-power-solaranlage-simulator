// node tests/geometry/yard-corner.mjs
// Reproduce the side-yard route, including both hand-placed bends, from
// the game controls. No saved game, screenshot or temporary files needed.
import assert from 'node:assert/strict'
import {mkdirSync,writeFileSync} from 'node:fs'
import {Group} from 'three'
import {labels,inspect,jacketMargin} from './yard30.mjs'
import {acCheck} from './wall52.mjs'
import {drawCable,groundTrace,gardenOverview} from '../../src/cable-visual.js'
import {manualGardenConflict} from '../../src/garden-routing.js'
import {outletWorld} from '../../src/ac-outlet.js'
import {defaultPlan} from '../../src/rules.js'
import {fitQuantity,ensure} from '../../src/layout.js'
import {wiring} from '../../src/wiring.js'
import {installedDevice,installedPose} from '../../src/retrofit-layout.js'
import {surfaces,shellMetrics} from '../../src/surfaces.js'
const {equipmentInstance}=await import('../../src/atelier3d.js')
const {createMount}=await import('../../src/mounts.js')
const {pvFrame}=await import('../../src/retrofit-pv-placement.js')

const point=(x,z)=>({face:'yardLeft',x,y:0,z})
const custom={...point(-7.405,-4.06),yaw:90}
const plan={...defaultPlan('garden'),flow:1,count:2}
fitQuantity(plan)
ensure(plan)
const g={plan,dev:'sf2400pro',loc:3,custom,bends:[[point(-8.535,-3.819)]],acBends:[point(-6.753,-1.989)],cables:[3,4]}
const wx=shellMetrics(plan),d=installedDevice(g),{pose,anchor}=installedPose(g,surfaces(plan,wx),d)
const clean=labels()
try{
 const stage=new Group(),ground=[]
 const frames=plan.layout.map((_,i)=>pvFrame(plan,i,undefined,createMount))
 for(const f of frames){f.b.position.copy(f.place);stage.add(f.b)}
 const points=frames.map(f=>f.at(.05,-.2,-.032))
 const circuit=wiring(g,wx,points,outletWorld(plan,wx).point,pose,anchor,d)
 const overview=gardenOverview(g,pose,true),net={links:[]}
 const appliance=equipmentInstance(stage,pose,d,false)
 for(const i of g.cables.keys())drawCable(stage,circuit.run(i),i,{plan,wx,ground,overview})
 drawCable(stage,circuit.run('ac'),'ac',{plan,wx,overview:net})
 const links=overview.links,ac=net.links[0],all=[...links,ac]
 const scene={g,anchor,d,stage,frames,appliance,links,ac}
 const before=inspect(scene),survey=JSON.stringify([g,circuit.lengths(),all.map(l=>l.path)])
 const original=all.map(l=>({points:l.span.knots.map(p=>p.clone()),ties:l.span.ties.length}))
 assert.deepEqual(all.map(l=>l.path.pins.length),[1,0,1])
 overview.commission(groundTrace(stage,ground),frames,appliance,ac)
 const after=inspect(scene),grid=acCheck(scene,{custom,packs:0})
 const warning=manualGardenConflict(g,links,frames,ac)
 assert.equal(JSON.stringify([g,circuit.lengths(),all.map(l=>l.path)]),survey)
 assert.ok(Math.abs(circuit.lengths().total-38.537922185411475)<.000001)
 for(const [i,l] of all.entries()){
  const {knots,ties}=l.span,{points:old}=original[i]
  const axis=k=>k[1].clone().sub(k[0]).normalize()
  for(const n of [0,-2,-1])assert.ok(knots.at(n).distanceTo(old.at(n))<1e-8,'moved terminal')
  assert.ok(axis(knots).distanceTo(axis(old))<1e-8,'rotated terminal')
  for(const pin of l.path.pins){
   const keep=old.filter(v=>v.distanceTo(pin)<.075)
   assert.ok(keep.length&&keep.every(v=>knots.some(p=>p.distanceTo(v)<1e-8)),'moved manual bend')
  }
  assert.equal(ties.length,original[i].ties)
  for(const t of ties)assert.ok(knots.some((p,j)=>j&&
   Math.abs(knots[j-1].distanceTo(t.p)+t.p.distanceTo(p)-knots[j-1].distanceTo(p))<1e-7),'floating clip')
 }
 const margins=links.map(l=>jacketMargin(l).marginMm)
 const report={bill:circuit.lengths(),before,after,grid,margins,warning:warning??null}
 const out=new URL('../../tmp/r34wall/',import.meta.url)
 mkdirSync(out,{recursive:true})
 writeFileSync(new URL('yard-corner.json',out),JSON.stringify(report,null,1))
 console.log(JSON.stringify(report))
 assert.ok(margins.every(v=>v>.9)&&grid.marginMm>0)
 for(const [part,hits] of Object.entries(after))assert.deepEqual(hits,[],part)
 assert.deepEqual(grid.hits,[])
 assert.equal(warning,undefined)
}finally{clean()}
