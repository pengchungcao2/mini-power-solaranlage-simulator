import test from 'node:test'
import assert from 'node:assert/strict'
import { defaultPlan } from '../src/rules.js'
import { ensure } from '../src/layout.js'
import { preparation } from '../src/construction.js'
import { byBack, clips, batch, isFix, restoreBalconyFix } from '../src/assembly.js'

function collect(g){
 const a=preparation(g),out=[]
 for(let i=0;i<a.total;i++){
  const step=preparation(g),{q}=step
  assert.deepEqual(step,preparation(JSON.parse(JSON.stringify(g))))
  for(const piece of q.mate?[q,q.mate]:[q])assert.equal(piece.index,step.done[piece.i][piece.kind]??0)
  out.push(step);g.prep.step++
 }
 return out
}

test('Shared lengths follow physical rows and stay independent of the selected first module',()=>{
 for(const count of [1,2,3,4]){
  const plan={...defaultPlan('pitch'),count}
  ensure(plan)
  const g={plan,pick:count-1,prep:{step:0}}
  const stages=collect(g)
  const countKind=kind=>stages.filter(s=>s.q.kind===kind).length
  assert.equal(countKind('rails'),2*Math.ceil(count/2))
  assert.equal(countKind('hooks'),Math.max(4,count*2))
  assert.equal(countKind('joints'),countKind('hooks')+2*(Math.ceil(count/2)-1))
  assert.equal(countKind('leads'),count)
  assert.equal(stages.at(-1).q.kind,'leads')
  for(const ready of Object.values(stages.at(-1).done))assert.equal(ready.rails,2)
  if(count===4){
   plan.layout[0].u-=.12
   assert.equal(preparation({...g,pick:0,prep:{step:0}}).slots.length,1)
  }
 }
})
test('Ballast is set on each pair of stands before the frame bolts. Railings remain preassembled.',()=>{
 for(const id of ['flat','park','garden']){
  const plan=defaultPlan(id)
  ensure(plan)
  const order=collect({plan,pick:0,prep:{step:0}})
  assert.deepEqual(order.map(s=>s.q.kind),['stands','stands','stones','stones','stones','stones'])
  assert.deepEqual(clips(plan,0).map(q=>q.kind),Array(4).fill('bolt'))
  assert.ok(!byBack(plan))
 }
 for(const id of ['balcony','wall'])assert.ok(byBack(defaultPlan(id)))
})

test('J-hooks go on the rear first, only the rail-side fasteners remain after hanging',()=>{
 for(const tilt of [60,65,70,75,90]){
  const plan={...defaultPlan('balcony'),tilt}
  const g={plan,pick:0,pickModel:plan.model,phase:'fix',built:[null,null],fixed:[0,1],bolt:2}
  const hooks=batch(g),lower=batch(g,'balconyBase')
  assert.ok(isFix('balconyBase'))
  assert.deepEqual(hooks.map(q=>q.side),[-1,1])
  assert.ok(hooks.every(q=>q.hook&&q.y>0&&q.axis===-1))
  assert.deepEqual(lower.map(q=>q.side),[-1,1])
  for(const q of lower){
   assert.ok(!q.hook)
   if(tilt===90)assert.equal(q.kind,'end')
   else{
    assert.ok(q.rail&&q.kind==='bolt')
    assert.deepEqual(q.direction,[q.side,0,0])
    const a=tilt*Math.PI/180
    const cy=1.134+.127-(1.134/2+.075)*Math.sin(a)+.042*Math.cos(a)
    assert.ok(Math.abs(cy+q.y*Math.sin(a)+q.z*Math.cos(a)-(1.261-.919))<1e-8)
   }
  }
  const old={...g,fixed:[0,2],bolt:3}
  restoreBalconyFix(old)
  assert.equal(old.phase,'lift')
  restoreBalconyFix(g)
  assert.deepEqual(g.fixed,[0]);assert.equal(g.bolt,1)
  const copy=JSON.parse(JSON.stringify(g))
  restoreBalconyFix(copy);assert.deepEqual(copy,g)
 }
 const p={...defaultPlan('balcony'),model:'flex',unitBalcony:true,tilt:90}
 const straps=batch({phase:'fix',plan:p,pick:0})
 assert.ok(!byBack(p)&&straps.length===12&&straps.every(q=>q.kind==='strap'))
})
