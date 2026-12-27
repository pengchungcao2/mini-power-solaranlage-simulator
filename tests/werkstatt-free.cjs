// Input-, event- and state-level checks for the packaged free-mode film.
const assert=require('node:assert/strict')
const fs=require('node:fs')
const path=require('node:path')
const folder=path.resolve(process.argv[2]||path.join(__dirname,'..','research','werkstatt'))
const read=name=>fs.readFileSync(path.join(folder,name),'utf8').trim()
const named=fs.existsSync(path.join(folder,'00-Freies-Spiel.result.txt'))
const result=read(named?'00-Freies-Spiel.result.txt':'result.txt')
const [head,...lines]=read(named?'00-Freies-Spiel.keys.csv':'input.csv').split(/\r?\n/)
const fields=head.split(',')
const frames=lines.map((l,i)=>{
 const values=l.split(',')
 assert.equal(values.length,fields.length)
 assert.equal(Number(values[0]),i)
 return Object.fromEntries(fields.map((f,j)=>[f,['keys','weather'].includes(f)?values[j]:Number(values[j])]))
})
assert.ok(result.includes('PASS mode=Free frames='+frames.length+' saved='+frames.length+' '))
assert.match(result,/score=100 boxes=4 modules=2 leads=3 paid=1 days=156 /)
assert.match(result,/events=3 repaired=2/)
let next=0
function milestone(text,match){
 while(next<frames.length&&!match(frames[next]))next++
 assert.ok(next<frames.length,'missing milestone '+text)
 console.log(next,text)
}
for(const [stage,text] of ['planning','purchase','delivery','unpacking','installing'].entries()){
 milestone(text,r=>r.stage===stage&&r.step!==0)
}
milestone('four groups open',r=>r.box===4)
for(const n of [3,5,6])milestone('ladder / support / fix '+n,r=>r.step===n)
for(const module of [0,1]){
 for(const n of [7,8,9,10,11,12])milestone('panel '+(module+1)+', step '+n,r=>r.module===module&&r.step===n)
}
for(const n of [15,16,17,18,19,21])milestone('storage / wiring / commissioning '+n,r=>r.step===n)
const key=k=>r=>r.keys.split(/[+ |]/).includes(k)
const click=key('LeftMouseButton')
if(frames.some(click)){
 // Replay coordinates are checked by the engine. Relate each check to its
 // previous input and verify the corresponding simulation state in the CSV.
 const checkpoints=[...read('checks.txt').matchAll(/^SolarPointer ([\w-]+) OK at frame (\d+)/gm)]
 const names='wallet title free kit count device wire box score app app-night app-day year sun scrub comparison return life speed interior schedule jump service'.split(' ')
 assert.deepEqual(checkpoints.map(m=>m[1]),names)
 const checks=Object.fromEntries(checkpoints.map(m=>[m[1],Number(m[2])]))
 let previous=-1
 for(const name of names){
  const at=checks[name]
  assert.ok(at>previous&&at<frames.length,'pointer order '+name)
  if(name!=='score')assert.ok(frames.slice(previous+1,at).some(click),'pointer input '+name)
  previous=at
 }
 milestone('advance time',r=>r.frame===checks.life)
 milestone('household',r=>r.frame===checks.interior&&r.usedKWh>0)
 milestone('television input',key('Two'))
 milestone('appliance table',r=>r.frame===checks.schedule)
 milestone('change schedule',r=>click(r)&&r.frame<checks.jump)
 milestone('Wi-Fi service',r=>r.frame===checks.service&&r.events===1)
 milestone('call service',r=>r.events===1&&click(r))
}else{
 milestone('advance time',key('S'))
 milestone('appliance table',key('A'))
 milestone('dishwasher',key('Three'))
 milestone('Wi-Fi',r=>r.events===1&&key('E')(r))
}
milestone('backup',r=>r.events===2&&key('B')(r))
milestone('service',r=>r.events===2&&key('E')(r))
milestone('hail',r=>r.events===3&&r.weather==='hail')
milestone('totals',key('T'))
for(const [idx,r] of frames.entries()){
 if(idx===0)continue
 assert.ok(r.days>=frames[idx-1].days,'monotone days')
 assert.ok(r.usedKWh>=frames[idx-1].usedKWh,'cumulative consumption')
}
require('./verify-meter.cjs')(frames)
assert.equal(frames.at(-1).links,3)
assert.equal(frames.at(-1).days,156)
assert.ok(frames.at(-1).usedKWh>0)
console.log('PASS',frames.length,'frames, two modules, three events')
