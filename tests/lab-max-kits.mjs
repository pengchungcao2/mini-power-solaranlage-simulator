import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-home-catalog.js'
import {products,caseFor} from '../src/lab-products.js'
import {newRig,normalize} from '../src/lab-project.js'
import {resolveScenario} from '../src/lab-fleet.js'
import {candidate} from '../src/lab-bench.js'
import {compare} from '../src/lab-energy.js'
import {systems} from '../src/lab-view.js'

const p=normalize({origin:'Spiel',version:'solar-lab/1',dev:'sbmax',strings:3,
 panels:Array.from({length:20},()=>({wp:500})),limit:4600,demand:8500,weather:'normal',
 home:[{type:'washer',w:4600,from:19*60,to:21*60,on:true}]},catalog)
const resolve=(r,plan=p)=>resolveScenario(plan,r,catalog)
const base=id=>newRig('hms8002wb',id)
const ratings=v=>[v.nominal,v.cap,v.chargeLimit,v.dischargeLimit,v.errors]
const expected=(id,n)=>[7*(1+n),7*(1+n),id==='sbmax'?(n===1?7000:10000):3500,id==='sbmax'?4600:3500,[]]
const kits=new Map()
for(const item of products().values())if(item.m.kit)kits.set(item.sku,item)

test('Every verified single MAX shop bundle uses the same limits as its actual BP7000 stack',()=>{
 for(const item of products().values()){
  const {bat,units}=item.m
  if(!['sbmax','sbmaxac'].includes(bat)||units?.[bat]!==1||!units.bp7000)continue
  const {plan,resolved:v}=caseFor(item,p)
  const manual=resolve({...base(bat),pack:'bp7000:'+units.bp7000},plan)
  assert.deepEqual(v.units,manual.units,item.sku)
  assert.deepEqual(ratings(v),ratings(manual),item.sku)
  assert.equal(v.offerVariant,item.id)
  if(bat==='sbmax')assert.ok(!v.notices.some(s=>s.startsWith('Die Setkapazität')||s.startsWith('Erweiterte Kapazität')))
 }
})

test('Catalogue, shop, and individual pack agree after save and reload, including the AC-only A17E2',()=>{
 for(const [id,skus] of [['sbmax',['10261','10262','10263','10264','10265']],['sbmaxac',['10221','10222','10240','10241','10242']]]){
  for(const [j,sku] of skus.entries()){
   const item=kits.get(sku),n=j+1
   const rigs=[candidate(p,0,id,item.id),caseFor(item,p).rig,{...base(id),pack:'bp7000:'+n}]
   const restored=normalize(JSON.parse(JSON.stringify({...p,rigs})),catalog)
   for(const r of restored.rigs){
    const v=resolve(r,restored)
    assert.deepEqual(v.units,{[id]:1,bp7000:n})
    assert.deepEqual(ratings(v),expected(id,n))
    assert.equal(resolve({...r,charge:1250}).chargeLimit,1250)
    assert.equal(resolve({...r,discharge:1120}).dischargeLimit,1120)
    assert.equal(resolve(r,{...p,limit:800}).dischargeLimit,800)
   }
   if(sku==='10262'){
    const html=systems({p:restored,index:0})
    assert.match(html,/Max\. laden \(W\)<\/dt><dd>10\.000<\/dd>/)
    assert.match(html,/Max\. abgeben \(W\)<\/dt><dd>4\.600<\/dd>/)
    assert.match(html,/Grundgerät · ohne weitere Akkus/)
    const [a,b,c]=compare(restored,catalog).runs
    assert.ok(a.year.charge>0&&a.year.out>0)
    assert.deepEqual(a.year,c.year)
    assert.deepEqual(b.year,c.year)
   }
  }
  assert.deepEqual(ratings(resolve({...base('bp7000'),host:id})),expected(id,1))
 }
})

test('A hand-entered capacity or mismatched variant cannot promote the base module',()=>{
 const item=kits.get('10265')
 for(const patch of [{},{capacity:42},{capacity:35,offerVariant:item.id},{kit:item.id,capacity:21},
   {kit:item.id,offerVariant:kits.get('10261').id},{kit:'missing'}]){
  const v=resolve({...base('sbmax'),...patch})
  assert.equal(v.chargeLimit,3500)
  assert.equal(v.dischargeLimit,3500)
  assert.equal(v.units,undefined)
 }
})
