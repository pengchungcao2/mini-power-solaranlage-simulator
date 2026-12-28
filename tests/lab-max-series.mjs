import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {normalize} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {maxSeries,surveyedRuns,spatialPlan} from '../src/lab-spatial.js'
import {generate,trial} from '../src/lab-energy.js'
import {operatingSimulator} from '../src/lab-operation.js'
import {conditions} from '../src/lab-view.js'

// UE5 numbers panels when mounted, then chooses their series wiring
// independently. The same eight locations can therefore have many IDs.
const ids=[0,1,2,3,4,5,6,7],cross=[0,4,1,5,2,6,3,7]
const near=(a,b)=>assert.ok(Math.abs(a-b)<1e-7,a+' vs '+b)
const pos=i=>({x:(i%4)*2,y:2,z:Math.floor(i/4)*4})
function scene(sequence,labels=ids){
 const panels=labels.map(i=>({...pos(i),w:1.13,h:1.96,yaw:i<4?-75:75,tilt:35,wp:500,site:'flat'}))
 const wires=labels.map((i,index)=>{
  const slot=sequence.indexOf(i),end=slot%4===3,next=sequence[slot+1]
  return {kind:'dc',index,metres:slot<4?2:4,...(end?{mppt:slot<4?3:1}:{toPanel:labels.indexOf(next)}),
   mm:[pos(i),pos(end?9:next)].map(t=>[t.x*1000,t.y*1000,t.z*1000])}
 }).reverse()
 return normalize({origin:'UE5',version:'solar-lab/1',site:'flat',weather:'clear',strings:2,dev:'sbmax',
  limit:4600,metres:12,voltage:152,spatial:{site:'flat',house:{},device:pos(9),battery:pos(9),outlet:pos(8),panels,wires},
  panels:panels.map(a=>({wp:a.wp,angle:a.yaw,tilt:a.tilt,site:a.site,surface:{...a}}))},catalog)
}
const rig=p=>resolveScenario(p,p.rigs[0],catalog)
test('Series losses and generation follow UE5 successors through renumbering and save/reopen',()=>{
 const a=scene(cross),b=scene(cross,cross),c=scene(ids)
 assert.deepEqual(normalize(JSON.parse(JSON.stringify(a)),catalog),a)
 assert.deepEqual(maxSeries(spatialPlan(a),8).map(x=>[x.mppt,x.indices,x.metres]),
  [[1,[2,6,3,7],16],[3,[0,4,1,5],8]])
 assert.match(conditions({p:a}),/M1 → M5 → M2 → M6/)
 const [one,two,other]=[a,b,c].map(p=>generate(p))
 const total=sky=>sky.field.reduce((s,x)=>s+x,0)
 assert.ok(total(other)>total(one)+100)
 near(total(one),total(two))
 for(const [i,id] of cross.entries())near(one.field[id],two.field[i])
 const [first,second]=[trial(a,rig(a),one).year,trial(b,rig(b),two).year]
 for(const key of ['solar','wire','grid','charge','out','euros'])near(first[key],second[key])
 const t=117,day=one.series[165]
 const watts=indices=>indices.reduce((s,i)=>s+day.byPanel[i][t],0)
 near(day.wire[t],(8*(watts(cross.slice(0,4))/152)**2+16*(watts(cross.slice(4))/152)**2)*.002*3.39)
 const changed=generate({...a,metres:50})
 near(total(changed),total(one))
 assert.ok(changed.series[165].wire[t]>day.wire[t])
})
test('Two live systems with identical panels but different strings cannot share a stale PV curve',()=>{
 const cache=new Map(),start={start:Date.UTC(2027,5,21),minute:0}
 const run=p=>operatingSimulator(p,rig(p),cache,start,0,true)(0,{profile:171},1439).kWh
 const eastWest=run(scene(ids)),mixed=run(scene(cross))
 assert.equal(cache.size,2)
 assert.ok(eastWest>mixed)
 near(mixed,run(scene(cross,cross)))
})
test('MAX rejects partial chains, duplicate sockets, cycles, joins, and mixed Y wiring',()=>{
 const {spatial}=scene(cross),wires=spatial.wires.sort((a,b)=>a.index-b.index)
 const patch=(i,delta)=>wires.map((w,j)=>j===i?{...w,...delta}:w)
 for(const set of [wires.slice(1),[wires[0],...wires.slice(0,-1)],patch(0,{toPanel:6}),patch(5,{toPanel:0,mppt:undefined}),
   patch(5,{mppt:1}),patch(5,{mppt:4}),patch(5,{mppt:undefined}),patch(5,{junction:true})]){
  assert.equal(maxSeries({...spatial,wires:set},8),null)
 }
 const noLength={...spatial,wires:patch(0,{estimated:true})}
 assert.equal(surveyedRuns(noLength,8),null)
 assert.deepEqual(maxSeries(noLength,8).map(x=>x.indices),[[2,6,3,7],[0,4,1,5]])
})
