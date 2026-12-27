// Validate a continuous SolarRun=Campaign pass using only the captured inputs and results.
const assert=require('node:assert/strict')
const fs=require('node:fs')
const path=require('node:path')
const folder=path.resolve(process.argv[2]||path.join(__dirname,'..','research','karriere'))
const read=(dir,file)=>fs.readFileSync(path.resolve(dir,file),'utf8').trim()
function rows(fname){
 const [head,...lines]=read(folder,fname).split(/\r?\n/)
 const columns=head.split(',')
 return lines.map(line=>{
  const data=line.split(',')
  assert.equal(data.length,columns.length)
  return Object.fromEntries(columns.map((name,i)=>[name,['weather','keys'].includes(name)?data[i].trim():Number(data[i])]))
 })
}
const stages=rows('levels.csv'),frames=rows('input.csv')
const outcome=read(folder,'result.txt')
const expected=process.argv.includes('--logic')?'Campaign-logic':'Campaign'
// A -SolarTiming run exercises the same inputs and settlements without
// writing an image per frame. Keep the default full recording check strict.
const timing=process.argv.includes('--timing')
if(timing)assert.equal(expected,'Campaign','--timing is a rendered campaign')
assert.match(outcome,new RegExp('PASS mode='+expected+' frames='+frames.length+' saved='+(expected==='Campaign'&&!timing?frames.length:0)+' '))
assert.equal(stages.length,6)
let next=0
for(const [i,s] of stages.entries()){
 const n=i+1
 assert.equal(s.begin,next)
 assert.equal(s.level,n)
 assert.equal(s.unlocked,n)
 assert.ok(s.score>=0 && s.score<=100)
 assert.ok(s.paidCents>0 && s.acKWh>0 && s.localKWh>0)
 const part=frames.slice(s.begin,s.last+1)
 assert.equal(part[0].step,0)
 for(const rec of part){ assert.equal(rec.frame,next++);assert.equal(rec.level,n) }
 let cursor=-1
 function reached(test,label){
  const k=part.findIndex((r,j)=>j>cursor && test(r))
  assert.ok(k>=0,'Level '+n+' failed '+label+' after frame '+(s.begin+cursor))
  cursor=k
 }
 const has=(r,k)=>r.keys.split(' ').includes(k)
 // A recorded legacy build had a single form and a horizontal mode switch.
 // In the three-entry front end, verify each actual page transition. An
 // optional empty-wallet check before the final return is not a level entry.
 const opening=part.slice(0,part.findIndex(r=>r.step!==0)).filter(r=>r.keys.trim())
 const selection=opening.slice(opening.findLastIndex(r=>has(r,'BackSpace'))+1)
 const confirms=selection.filter(r=>has(r,'Enter'))
 if(confirms.length===1){
  if(n===1)reached(r=>r.step===0&&has(r,'Right'),'legacy career selection')
 }else{
  assert.equal(confirms.length,n===1?3:2,'confirm each setup page')
  if(n===1){
   assert.equal(selection[0].keys.trim(),'Down','select challenge')
   assert.equal(selection[1].keys.trim(),'Enter','open challenge')
  }
  reached(r=>r===confirms.at(-2),'location to equipment')
 }
 reached(r=>r.step===0&&has(r,'Enter'),'plan')
 assert.equal(part[cursor],confirms.at(-1),'last selection leads to plan')
 reached(r=>r.stage===0&&has(r,'O'),'route')
 reached(r=>r.stage===1&&has(r,'Enter'),'pay')
 reached(r=>r.stage===2&&r.arrival===1&&has(r,'M'),'dispatch')
 reached(r=>r.stage===2&&r.arrival===2&&has(r,'Enter'),'confirm delivery')
 reached(r=>r.stage===2&&r.arrival===0,'truck')
 for(let j=0;j<4;j++)reached(r=>r.stage===3&&r.box===j&&has(r,'E'),'unpack '+j)
 reached(r=>r.stage===4&&r.box===4,'installation')
 if(n>=5)reached(r=>r.step===3&&has(r,'W'),'climb')
 const finishesArray=(r,k)=>k>=cursor&&has(r,'X')&&r.module>0&&r.module<s.panels&&
  part[k+1]?.module===s.panels&&[15,16].includes(part[k+1].step)
 for(let j=0;j<s.panels;j++){
  // A complete first panel enables X. A bulk completion must actually
  // advance the module counter to the paid quantity on the next tick.
  const next=part.findIndex((r,k)=>k>=cursor&&r.module>=j&&r.step===10)
  const crew=part.findIndex(finishesArray)
  if(j>0&&crew>=0&&(next<0||crew<next)){
   assert.ok(part[crew].module===j||part[crew].module===j-1)
   cursor=crew+1
   break
  }
  if(n>=5)reached(r=>r.step===8&&r.module===j,'lift')
  for(const [id,what] of [[10,'carry'],[11,'align'],[12,'fasten']])
   reached(r=>r.step===id&&r.module===j,what+' panel '+j)
  if(n===3){
   const nextAnchor=part.findIndex((r,k)=>k>=cursor&&r.step===13&&r.module===j)
   if(crew>=cursor&&part[crew].module===j&&(nextAnchor<0||crew<nextAnchor)){cursor=crew+1;break}
   for(const id of [13,14])reached(r=>r.step===id&&r.module===j,'wall mount')
  }
 }
 reached(r=>r.step===16,'unit')
 reached(r=>r.step===17,'wiring')
 reached(r=>r.step===18&&r.links===s.leads,'check')
 reached(r=>r.step===19&&['One','Two','Three'].some(k=>has(r,k)),'diagnostics')
 reached(r=>r.step===21&&has(r,'S'),'settlement')
 reached(r=>r.step===21&&r.power>0,'solar output')
 if('smartPage' in part[0]){
  // Same standalone micro-inverters as SolarLayout::microPV, without storage.
  if([0,1,6,17,18,19].includes(s.unit)){
   assert.ok(part.every(r=>r.smartPage===0&&r.meterLan===0),'no meter setup on a standalone HMS')
   assert.ok(!part.some(r=>[0,1].includes(r.stage)&&has(r,'Z')),'no meter purchase on a standalone HMS')
  }else require('./verify-meter.cjs')(part)
 }
 const last=part.at(-1)
 assert.equal(last.box,s.boxes)
 assert.equal(last.links,s.leads)
 assert.equal(last.module,s.panels)
 assert.equal(last.step,21)
 if(n<6){
  if(confirms.length===1)assert.equal(last.keys,'Enter')
  else {
   reached(r=>has(r,'P')&&r.step===21,'pause before returning to the next job')
   assert.equal(last.keys,'BackSpace')
  }
 }
 else {
  // The clock now continues past a communications failure until the next incident.
  reached(r=>has(r,'PageUp'),'advance to incident')
  const count=part[cursor+1].events
  assert.equal(count,part[cursor+1].days>=90?2:1,'events after time advance')
  reached(r=>r.events===count&&has(r,'M'),'open incident')
  reached(r=>r.events===count&&has(r,'E'),'repair')
  assert.match(outcome,new RegExp('events='+count+' repaired=1 '))
 }
 const shortcuts=part.filter((r,j)=>has(r,'X')&&(!j||!has(part[j-1],'X'))).length
 console.log('PASS',n,s.begin+'..'+s.last,s.score+'/100',s.panels+' panels',s.leads+' leads',shortcuts+' team actions')
}
assert.equal(next,frames.length)
const comparison=process.argv[3]
if(comparison&&!comparison.startsWith('--')){
 for(const file of ['levels.csv','input.csv']){
  const a=read(folder,file), b=read(comparison,file)
  assert.ok(a===b,'different '+file)
 }
 console.log('PASS identical complete packaged run')
}
console.log('PASS',next,'frames / six consecutive settlements')
