import assert from 'node:assert/strict'
import {SITES,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {Group,Vector3} from 'three'
import {mounting} from '../src/assembly.js'
import {createMount} from '../src/mounts.js'
import {hookMotion,hookSeconds,hookIntro} from '../src/roof-hooks.js'
import {canFinishArray,finishArray,arrayShortcut,arrayPreview,arraySeconds,animateArray} from '../src/array-completion.js'

const states=['slot','model','rack','install','lift','align','fix','wallAnchor','brace','balconyBase']
let checked=0
for(const {id} of SITES)for(const phase of states){
 const plan={...defaultPlan(id),count:2}
 ensure(plan)
 const g={phase,plan,built:[null,null],prep:{step:2,focus:true},pick:0,pickModel:plan.layout[0].model,
  fixed:[0],bolt:1,fitting:'end',tool:'Dachhaken',dx:.12,dy:-.06,hookStage:true,cables:[null,null]}
 assert.equal(canFinishArray(g),false)
 assert.equal(arrayShortcut(g),'')
 assert.equal(finishArray(g),false)
 const done=g.built[1]={model:plan.layout[1].model,shade:.18}
 const original=structuredClone(plan)
 assert.match(arrayShortcut(g),/data-do="finishArray" aria-keyshortcuts="X"/)
 assert.equal(finishArray(g),true)
 assert.equal(g.built[1],done)
 assert.deepEqual(g.built[0],{model:plan.layout[0].model,shade:0})
 assert.deepEqual(g.plan,original)
 assert.deepEqual(g.cables,[null,null])
 assert.equal(g.pick,null)
 assert.equal(g.prep,null)
 assert.equal(g.bolt,null)
 assert.equal(g.hookStage,undefined)
 if(id==='pitch')assert.deepEqual(g.railReady,[true,true])
 assert.equal(finishArray(g),false)
 checked++
}
for(const phase of ['safety','access','climb','device','unitFix','cableBench','wire','check','operation']){
 assert.equal(canFinishArray({phase,plan:{count:2},built:[{model:'joly'},null]}),false)
}
console.log(checked+' site and phase combinations passed, first mount and electrical steps protected')

// One finished row with a shared rail and a second run with one seated hook.
const plan={...defaultPlan('pitch'),count:8}
ensure(plan)
const g={phase:'install',plan,pick:7,prep:{step:1,focus:true},
 built:plan.layout.map(({model},i)=>i?null:{model,shade:.18}),
 railReady:plan.layout.map((p,i)=>i<6)}
const before=structuredClone(g),shot=arrayPreview(g)
assert.deepEqual(g,before)
assert.equal(shot.pendingPanels[0],null)
assert.equal(shot.pendingPanels[1].frame,false)
assert.deepEqual(shot.pendingPanels[6].fixed,{hooks:1})
assert.deepEqual(shot.pendingHooks,{6:1,7:0})
assert.equal(arraySeconds(shot),hookIntro+1)
const normal=new Vector3(0,.8,.6)
const arrivals=shot.pendingPanels.flatMap((part,i)=>part?[{normal,pending:{
 panel:new Group(),frame:part.frame?new Group():null,
 motion:shot.pendingHooks[i]!=null?hookMotion(new Group(),normal):null}}]:[])
const run=(t,reduced=false)=>animateArray(arrivals,t,shot.pendingHooks,reduced)
const last=arrivals.at(-1).pending
run(hookSeconds*.45)
assert.equal(last.motion.time,.45)
assert.ok(!last.frame.visible&&arrivals.every(f=>!f.pending.panel.visible))
run(hookIntro+.15)
assert.equal(last.motion.time,1)
assert.ok(last.frame.visible&&last.frame.position.length()>0&&!last.panel.visible)
run(hookIntro+.55)
assert.equal(last.frame.position.length(),0)
assert.ok(arrivals[0].pending.panel.visible&&!last.panel.visible)
run(hookIntro+.8)
assert.ok(last.panel.visible&&last.panel.position.length()>0)
for(const reduced of [true,false]){
 run(arraySeconds(shot),reduced)
 assert.ok(arrivals.every(({pending:p})=>p.panel.visible&&p.panel.position.length()===0))
}
assert.deepEqual(g,before)

// If the first rail is already in place, the moving mesh must exclude it.
g.prep.step=5
const partial=arrayPreview(g)
assert.equal(partial.pendingHooks,null)
assert.equal(arraySeconds(partial),1)
const {args}=mounting(plan,6),fixed=partial.pendingPanels[6].fixed
assert.deepEqual(fixed,{hooks:2,rails:1})
function vertices(extra){
 const mesh=createMount(...args.slice(0,-1),{...args.at(-1),...extra})
 return mesh.children.reduce((sum,c)=>sum+c.geometry.attributes.position.count,0)
}
assert.equal(vertices({progress:fixed})+vertices({hookStage:'frame',skipProgress:fixed}),vertices({}))
g.railReady.fill(true)
g.phase='slot'
const shared=arrayPreview(g)
assert.equal(shared.pendingHooks,null)
assert.ok(shared.pendingPanels.slice(1).every(p=>!p.frame))
const one=[arrivals[0]]
animateArray(one,.5,null,false)
assert.ok(one[0].pending.panel.visible&&one[0].pending.panel.position.length()>.2)
animateArray(one,1,null,false)
assert.equal(one[0].pending.panel.position.length(),0)
console.log('Team assembly preserves partial work, seats rails before panels and animates shared rails for one second')
