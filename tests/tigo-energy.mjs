import test from 'node:test'
import assert from 'node:assert/strict'
import {config,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {tigoIndices,tigoReason,tigoLayoutOK} from '../src/tigo.js'
import {seriesRatio,simulate,dayModel} from '../src/energy.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {generate} from '../src/lab-energy.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}
function project(count=6){
 const plan={...defaultPlan('garden'),width:12,depth:8,count}
 const built=ensure(plan).map(({model})=>({model,shade:0}))
 return {dev:'hit10',plan,built,loc:1,cables:built.map(()=>1),ac:true}
}
test('one independent HIT tracker per balanced string, mixed slopes require full deployment',()=>{
 const g=project(15)
 assert.deepEqual(tigoIndices(g,2),[2])
 g.built[2].tigo=true
 assert.deepEqual(tigoIndices(g,2),[])
 g.plan.layout[1].yaw=30
 assert.equal(tigoLayoutOK(g),false)
 const extra=tigoIndices(g,1)
 assert.deepEqual(extra,[0,1,3,4,5,6,7])
 for(const i of extra)g.built[i].tigo=true
 assert.equal(tigoLayoutOK(g),true)
 assert.deepEqual(tigoIndices(g,9),[9])
 g.built[10].model='flex'
 assert.deepEqual(tigoIndices(g,9),[])
 assert.ok(tigoReason(g,9))
 for(const dev of ['hms4','eco5','solix4']){
  g.dev=dev
  assert.deepEqual(tigoIndices(g,0),[])
  assert.ok(!tigoLayoutOK(g))
  assert.ok(!config(g).series)
 }
})
test('native reference example, no gain on uniform illumination or absent light',()=>{
 const p=[500,500,500,500,100]
 const power=on=>seriesRatio(p,p.map((_,j)=>on.includes(j)))*2100
 assert.equal(power([]),2050)
 assert.equal(power([1]),2050)
 assert.equal(power([4]),2090)
 assert.equal(seriesRatio([100,100,100],[true,true,true]),1)
 assert.equal(seriesRatio([0,0,0],[true,true,true]),1)
})
test('tree remains visible to the clock after a retrofit, and only series mismatch is recoverable',()=>{
 const g=project(),p=g.plan
 const clear=config(g),bare=simulate(clear).year.pv
 const left=clear.panels[0],slot=p.layout[0]
 p.scenery=[{kind:'tree',face:'ground',x:slot.u-1,y:0,z:1.75+p.depth*.5-slot.v+3,scale:1,yaw:0,variant:0}]
 const c=config(g),normal=simulate(c).year.pv
 g.built[0].tigo=true
 const o=config(g),improved=simulate(o).year.pv,ceiling=simulate({...o,series:0}).year.pv
 assert.ok(normal<improved && improved<=ceiling && ceiling<bare,[normal,improved,ceiling,bare].join(' '))
 const a=dayModel(c),b=dayModel(o),unlimited=dayModel({...o,series:0})
 let gain=0
 for(let minute=0;minute<1440;minute+=15){
  const before=a.at(minute),after=b.at(minute)
  assert.deepEqual(before.shade,after.shade)
  assert.ok(after.ac+1e-8>=before.ac && after.ac<=unlimited.at(minute).ac+1e-8)
  gain+=after.ac-before.ac
 }
 assert.ok(gain>0)
 const saved=normalize(JSON.parse(JSON.stringify(fromGame(g,o,catalog))),catalog)
 assert.equal(saved.panels[0].tigo,true)
 assert.equal(saved.strings,1)
 const kwh=q=>generate(q).field.reduce((s,n)=>s+n,0)
 assert.ok(kwh(saved)>kwh({...saved,panels:saved.panels.map(x=>({...x,tigo:false}))}))
 assert.equal(left.tigo,undefined)
})
