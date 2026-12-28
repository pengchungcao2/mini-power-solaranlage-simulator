import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'

// Drive the actual web tick with deterministic browser timestamps.
const script=readFileSync(new URL('../web-trial-20261225/start.js',import.meta.url),'utf8')
function clock(economy){
 const frames=[],steps=[],noop=()=>{}
 const state={window:{},document:{},ui:{addEventListener:noop},screen:'play',
  storage:true,priorBonus:false,menuPage:'',busy:false,g:{phase:'delivery'},
  home:noop,labHandoff:noop,connectDisplay:noop,$:()=>({}),requestAnimationFrame:noop,
  settingsOpen:noop,labIsOpen:noop,retrofitting:noop,progress:noop,tickArrayCut:noop,
  w:{renderer:{economy},draw:dt=>frames.push(dt)},shipTick:(dt,due)=>steps.push({dt,due})}
 runInNewContext(script,state)
 return {state,frames,steps}
}
test('screen refresh rate changes neither the draw target nor delivery time',()=>{
 for(const hz of [60,75,90,120,144,165,240])for(const economy of [false,true]){
  const {state,frames,steps}=clock(economy)
  for(let n=0;n<=hz*10;n++)state.tick(Math.round(n*10000/hz)/10)
  assert.equal(steps.length,hz*10+1)
  assert.equal(frames.length,(economy?25:60)*10+1,hz+' Hz, economy='+economy)
  assert.equal(steps.filter(s=>s.due).length,frames.length)
  assert.ok(Math.abs(steps.reduce((t,s)=>t+s.dt,0)-10)<1e-8)
  assert.ok(Math.abs(frames.reduce((t,dt)=>t+dt,0)-10)<1e-8)
 }
})
test('a late callback skips missed deadlines and keeps actual elapsed time',()=>{
 const {state,frames,steps}=clock(false)
 for(const t of [0,13,27,40,240,244,249,257])state.tick(t)
 assert.deepEqual(frames,[0,.027,.013,.2,.017])
 assert.equal(steps[4].dt,.2)
 state.tick(900)
 assert.equal(frames.at(-1),.32)
 assert.equal(steps.at(-1).dt,.25)
})
