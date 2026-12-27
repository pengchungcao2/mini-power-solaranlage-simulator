import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,normalize,loadItem,dailyWh} from '../src/lab-project.js'
import {loadFromCsv,template,normalizeMeter,totalWh,reading} from '../src/lab-profiles.js'
import {experiment,examples} from '../src/lab-practice.js'
import {compare,residual} from '../src/lab-energy.js'
const near=(x,v)=>assert.ok(Math.abs(x-v)<1e-7,x+' / '+v)
for(const [profile,kwh] of [['ops2016',2713.371],['ops2017',2798.230],['ops2018',2153.384]]){
 test('Konstanz '+profile+' annual totals, no double count or mixing',()=>{
  const p={...defaultLab(catalog),profile}
  near(totalWh(reading(p)),kwh*1000)
  for(const r of compare(p,catalog).runs){
   near(r.year.load,kwh)
   near(residual(r.year),0)
   assert.equal(r.days.length,365)
   r.days.forEach((v,j)=>near(v.e.load,totalWh(reading(p).slice(j*96,(j+1)*96))*.001))
  }
 })
}
test('CSV template, decimal comma and dot, one off errors',()=>{
 const text=template().replaceAll(';\r\n',';0,125\r\n')
 const values=loadFromCsv(text.replace(';0,125',';0.125'))
 assert.equal(values.length,35040)
 assert.equal(totalWh(values),4380000)
 assert.throws(()=>loadFromCsv(text.replace('00:15','00:30')))
 assert.throws(()=>loadFromCsv(text.replace(';0,125',';-0,125')))
 assert.throws(()=>loadFromCsv(text.replace(';0,125',';NaN')))
 assert.throws(()=>loadFromCsv(text.replace(';0,125',';2;3')))
 assert.throws(()=>loadFromCsv(text.slice(0,-39)))
 assert.throws(()=>normalizeMeter({profile:'import',readings:values.slice(1)}))
 const original=normalizeMeter({profile:'import',readings:values})
 const hidden=normalizeMeter({...original,profile:'ops2018'})
 assert.notEqual(reading(hidden)[0],125)
 const restored=normalizeMeter({...hidden,profile:'import'})
 assert.deepEqual(restored,original)
})
test('CSV hourly leap year, no Feb 29, quarter hour distribution',()=>{
 const txt='Zeit;Verbrauch_kWh\n'+Array.from({length:8784},(_,i)=>
  new Date(Date.UTC(2024,0,1)+i*3600000).toISOString().slice(0,16).replace('T',' ')+';'+(i>=59*24&&i<60*24?'1.45':'0.4')).join('\n')
 const values=loadFromCsv(txt)
 assert.equal(totalWh(values),3504000)
 assert.ok(values.every(x=>x===100))
 const p=normalize({...defaultLab(catalog),profile:'import',readings:values,addHome:true,home:Array(60).fill(loadItem('tv'))},catalog)
 p.rigs.push({...p.rigs[1],bat:'sb4pro',capacity:8})
 const result=compare(p,catalog)
 assert.equal(result.runs.length,4)
 for(const r of result.runs){
   near(r.year.load,3504+60*dailyWh(p.home[0])*.365)
   near(residual(r.year),0)
 }
})
test('8 illustrative scenarios use paired runs and leave an imported meter file intact',()=>{
 const original={...defaultLab(catalog),profile:'import',readings:Array(35040).fill(42),home:[],incident:'outage'}
 const saved=JSON.stringify(original)
 assert.equal(examples.length,8)
 for(let j=0;j<examples.length;j++){
  const {item,first,next,before,after}=experiment(original,catalog,j)
  assert.equal(first.length,3);assert.equal(next.length,3)
  assert.deepEqual({...before,[item.key]:after[item.key]},after)
  for(const run of [...first,...next]){
   assert.ok(Number.isFinite(run[item.metric]))
   near(residual(run),0)
  }
  if(j===1)near(next[0].load,first[0].load)
  if(j===3)assert.ok(next[0].solar<first[0].solar)
  if(j===4)near(next[1].feed,0)
  if(j===5)near(next[1].load-first[1].load,.9*365)
  if(j===7){near(next[1].load,2153.384);assert.ok(next[1].idle>0);near(next[0].idle,0)}
  assert.equal(JSON.stringify(original),saved)
 }
})
