import {test} from 'node:test'
import assert from 'node:assert/strict'
import {config,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay,branchStock} from '../src/purchase.js'
import {newOperation} from '../src/operation.js'
import {materialList} from '../src/material-list.js'
import {retrofitBudget,retrofitOrder,retrofitStep,previewRetrofit,restoreRetrofit} from '../src/retrofit.js'
import {retrofitAction,retrofitView,currentUpgradeQuote} from '../src/retrofit-ui.js'
import {quoteTest} from '../src/lab-upgrade-quote.js'
import {upgradeOverview} from '../src/lab-upgrade.js'
import {investmentCents} from '../src/economics.js'

function project(dev){
 const plan={...defaultPlan('garden'),count:4,width:15,depth:12,budget:30000}
 ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,dc:[3,3,3,3]})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:2,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[4,3,2,1]}
 g.operation=newOperation({...config(g),weather:'clear'})
 return g
}
function review(g,n){
 for(const action of ['open','qty:'+n,'plan','estimate'])retrofitAction(g,'retrofit:'+action)
 const q=currentUpgradeQuote(g)
 assert.ok(q?.ok,'no reviewed quote for '+g.dev+' '+g.plan.count+' + '+n)
 return q
}
const pairs=q=>q.parts.filter(p=>p.branch).map(p=>[p.branch,p.qty,p.price])
function finish(g,q){
 const start=retrofitBudget(g)
 retrofitAction(g,'retrofit:buy:'+q.id)
 const o=g.retrofit?.order
 assert.equal(o?.cents,q.cents)
 assert.deepEqual(pairs(o),pairs(q))
 assert.equal(retrofitBudget(g),start-q.cents)
 assert.equal(retrofitOrder(g,q.id,q),false)
 assert.ok(restoreRetrofit(structuredClone(g)))
 for(let i=0;i<16&&g.retrofit.order;i++)assert.ok(retrofitStep(g,o.phase,o.connected))
 assert.equal(o.phase,'done')
 assert.equal(retrofitBudget(g),start-q.cents)
 assert.ok(restoreRetrofit(structuredClone(g)))
}
const money=c=>(c/100).toLocaleString('de-DE',{minimumFractionDigits:2})+' €'
function documentText(g,q){
 const pdf=Buffer.from(materialList(g,q)).toString('ascii')
 return Buffer.from(pdf.match(/^%MPQUOTE1:([a-zA-Z0-9+/=]+)$/m)[1],'base64').toString('utf8').split('Bisherige Käufe')[0]
}
test('Four to eight to twelve panels use distinct pairs in the review, PDF, annual test and debit',()=>{
 const g=project('solix4')
 for(const [ways,unit] of [[2,990],[3,1490]]){
  const q=review(g,4),snapshot=structuredClone(g)
  assert.deepEqual(pairs(q),[[ways,4,unit*4]])
  assert.equal(q.cents,q.parts.reduce((n,r)=>n+r.price,0))
  const html=retrofitView(g).replaceAll('\u00a0',' ')
  const list=documentText(g,q)
  const {live}=quoteTest(g,q,true)
  assert.equal(live.returnYear.cost,q.cents/100)
  assert.equal(live.lanes[1].investment,(investmentCents(g)+q.cents)/100)
  assert.ok(html.includes('data-rt-total="'+q.cents+'"'))
  for(const copy of [html,list,upgradeOverview(live)].map(s=>s.replace(/<[^>]*>/g,''))){
   assert.ok(copy.includes('4 × Y-Stecker '+ways+'→1'))
   assert.ok(copy.includes('(+ und −)'))
   assert.ok(copy.includes(money(unit)))
   assert.ok(copy.includes(money(unit*4)))
   assert.ok(copy.includes(money(q.cents)))
  }
  assert.deepEqual(g,snapshot)
  finish(g,q)
  assert.deepEqual(branchStock(g),{2:4,3:ways===3?4:0})
 }
})
test('An eight to ten upgrade replaces only two of the four pairs and shows the other two at zero cost',()=>{
 const g=project('eco5')
 finish(g,review(g,4))
 const q=review(g,2)
 assert.deepEqual(pairs(q),[[3,2,2980]])
 const html=retrofitView(g).replaceAll('\u00a0',' ')
 assert.match(html,/data-rt-reused="2".*2 × <span>Y-Stecker<\/span> 2→1.*0,00 €/s)
 assert.doesNotMatch(documentText(g,q),/Y-Stecker 2→1/)
 finish(g,q)
 const last=review(g,2)
 assert.deepEqual(pairs(last),[[3,2,2980]])
 finish(g,last)
 assert.deepEqual(branchStock(g),{2:4,3:4})
})
test('Stale Y details are rejected even with an unchanged total',()=>{
 const g=project('solix4'),q=review(g,6),start=retrofitBudget(g)
 assert.deepEqual(pairs(q),[[2,2,1980],[3,2,2980]])
 for(const edit of [x=>x.parts.pop(),x=>x.parts.at(-1).branch=2,x=>x.parts.at(-1).qty++,
  x=>x.parts.at(-1).price++,x=>x.cablesAfter.reverse()]){
  const stale=structuredClone(q)
  edit(stale)
  assert.equal(previewRetrofit(g,stale),null)
  assert.equal(retrofitOrder(g,stale.id,stale),false)
  assert.equal(retrofitBudget(g),start)
 }
})
test('Four to twelve directly buys only the final four three-way pairs',()=>{
 const g=project('eco5'),q=review(g,8)
 assert.deepEqual(pairs(q),[[3,4,5960]])
 finish(g,q)
 assert.deepEqual(branchStock(g),{2:0,3:4})
})
