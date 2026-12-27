import assert from 'node:assert/strict'
import {SITES,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {canFinishArray,finishArray,arrayShortcut} from '../src/array-completion.js'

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
