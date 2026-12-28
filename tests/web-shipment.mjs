import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'

// Use the web routing and renderer with a deterministic frame queue. The
// stand-in builder fails if a handoff attempts to drain work synchronously.
const script=file=>readFileSync(new URL('../web-trial-20261225/'+file,import.meta.url),'utf8')
const renderer=script('renderer.js').replace(/^import .*$/gm,'').replaceAll('export ','')
const start=script('start.js')
const switches=start.slice(start.indexOf('function cancelRead()'),start.indexOf('function notice2D('))
const route='function route(a){const [k,v]=a.split(":");'+script('route-guard.js')+'\nconfirm(k)}'
test('preparing the site yields first and cancels if the canvas changes',async()=>{
 for(const cancel of [false,true]){
  const queue=[],calls=[]
  const state={requestAnimationFrame:f=>queue.push(f),setTimeout:f=>f(),performance}
  runInNewContext(renderer,state)
  const gl={flush:()=>calls.push('flush'),isContextLost:()=>false}
  const r={extensions:{has:()=>true},getContext:()=>gl,compile:()=>calls.push('compile')}
  const ready=state.queueTrial(r,{},{})
  assert.deepEqual(calls,[])
  if(cancel)r.diagram=true
  queue.shift()()
  assert.equal(await ready,!cancel)
  assert.deepEqual(calls,cancel?[]:['compile','flush'])
 }
})
test('opening the effects device overlaps GPU linking and survives a lost context',async()=>{
 for(const mode of ['parallel','serial','plan','lost']){
  const calls=[]
  const state={requestAnimationFrame:f=>f(),setTimeout:f=>f(),performance}
  runInNewContext(renderer,state)
  let lost=false
  const gl={flush:()=>calls.push('flush'),isContextLost:()=>lost}
  const r={diagram:mode==='plan',extensions:{has:()=>mode!=='serial'},getContext:()=>gl,
   compile:()=>calls.push('compile'),prefetchDelivery:()=>calls.push('delivery'),
   info:{programs:[{program:true,isReady:()=>true,getUniforms:()=>calls.push('uniforms')}]}}
  await state.warmTrial(r,{},{},{},{},()=>{calls.push('effects');lost=mode==='lost'})
  assert.deepEqual(calls,mode==='parallel'?['compile','flush','effects','delivery','uniforms']:
   mode==='lost'?['compile','flush','effects']:['effects'])
 }
})
function setup(plan,dispatch){
 const queue=[],calls={build:0,advanced:0,finished:0,disposed:0,confirmed:0}
 const gl={isContextLost:()=>false}
 function canvas(){return {dataset:{},getContext:k=>k==='2d'?{}:gl,cloneNode:canvas,replaceWith(){}}}
 const T={Group:class {children=[]},WebGLRenderer:class {
  constructor({canvas}){this.domElement=canvas;this.extensions={has:()=>false};this.shadowMap={}}
  getContext(){return gl}
  dispose(){}
  forceContextLoss(){}
 }}
 const owner={phase:dispatch?'dispatch':'layout',plan:{count:2},receipt:{id:5}}
 const next=dispatch?owner:{phase:'delivery',plan:{count:12},receipt:{id:6}}
 const build=()=>{
  calls.build++
  let step=0
  return {
   advance(){calls.advanced++;return ++step===5},
   finish(){assert.equal(step,5);calls.finished++},
   dispose(){calls.disposed++}
  }
 }
 const state={requestedQuality:()=>plan?'plan':'high',configureDisplay(){},document:{body:{dataset:{}}},
  g:owner,window:{},labIsOpen:()=>false,settingsOpen:()=>false,screen:'play',menuPage:dispatch?'':'loadSlot',
  saveTab:'free',selectedSlot:1,slotList:[{game:next}],busy:false,launching:false,playable:()=>true,
  photo:null,workshop:null,requestAnimationFrame:f=>queue.push(f),setTimeout:f=>f(),clearTimeout,console}
 runInNewContext(renderer+'\nlet pendingRead=null;\n'+switches+'\n'+route,state)
 const r=state.trialRenderer(canvas(),T)
 const prepare=game=>r.prepareDelivery({}, {},game,build)
 state.w={renderer:r,previewShipment:g=>r.prefetchDelivery({}, {},g,build)}
 state.confirm=command=>{
  assert.equal(command,dispatch?'readDispatch':'readSlot')
  calls.confirmed++
  next.phase='delivery'
  prepare(next)
  r.takeDelivery({add(){}},next,()=>assert.fail('synchronous rebuild'))
 }
 state.saveAction=(k,i)=>{assert.equal(i,1);state.confirm(k)}
 if(dispatch)prepare(owner)
 const advance=async count=>{
  for(let n=0;n<count;n++){
   const before=calls.advanced
   queue.splice(0).forEach(f=>f())
   await new Promise(f=>setImmediate(f))
   assert.ok(calls.advanced-before<=1)
  }
 }
 return {state,r,calls,advance,resize:()=>prepare(owner),click:()=>state.route(dispatch?'readDispatch':'readSlot:1')}
}
for(const plan of [false,true]){
 const mode=plan?'2D':'3D'
 test(mode+' early and repeated receipt clicks share the queued delivery',async()=>{
  for(const steps of [0,2,5]){
   const {click,advance,calls}=setup(plan,true)
   await advance(steps)
   const go=click()
   if(steps<5){
    click()
    assert.equal(calls.confirmed,0)
    await advance(5-steps)
   }
   await go
   assert.deepEqual(calls,{build:1,advanced:5,finished:1,disposed:0,confirmed:1})
  }
 })
 test(mode+' reopening after pause uses the completed dispatch without starting it automatically',async()=>{
  const {click,advance,calls,state}=setup(plan,true)
  const go=click()
  state.menuPage='pause'
  await advance(5);await go
  assert.equal(calls.confirmed,0)
  state.menuPage=''
  await click()
  assert.equal(calls.confirmed,1)
  assert.equal(calls.build,1)
 })
 test(mode+' slot handoff survives a resize and cancels on leaving the confirmation',async()=>{
  for(const action of ['load','resize','cancel']){
   const {state,click,calls,advance,resize}=setup(plan,false)
   const go=click()
   if(action==='resize')resize()
   if(action==='cancel')state.menuPage='saves'
   await advance(10);await go
   assert.equal(calls.advanced,5)
   assert.equal(calls.disposed,action==='load'?0:1)
   assert.equal(calls.confirmed,action==='cancel'?0:1)
   assert.equal(calls.finished,calls.confirmed)
  }
 })
}
test('switching from 2D to 3D cancels the old preview and allows a fresh selection',async()=>{
 const {r,click,advance,calls}=setup(true,false)
 const go=click()
 await advance(1)
 assert.ok(r.use3D())
 await advance(5);await go
 assert.equal(calls.disposed,1)
 assert.equal(calls.confirmed,0)
 const retry=click()
 await advance(5);await retry
 assert.equal(calls.confirmed,1)
 assert.equal(calls.finished,1)
})
test('returning to 3D after opening a box preserves its truck and refits the background',()=>{
 const code=readFileSync(new URL('../src/world.js',import.meta.url),'utf8'),noop=()=>{}
 const {r}=setup(true,false),truck={},game={phase:'delivery',plan:{id:'park',layout:[]},opening:2.5}
 let landscape=false,background=null,refit=0
 const state={game,fx:{truck},canvas:r.domElement,renderer:r,home:false,rail:{wx:{extent:19}},
  releaseOptics:noop,releaseBuffers:noop,resetPointers:noop,window:{removeEventListener:noop},
  houseResolution:{reset:noop},atelier:{useCanvas:noop},gestures:noop,controls:{},invalidate:noop,
  resize:()=>refit++,document:{body:{dataset:{screen:'play'}}},
  scene:{getObjectByName:()=>landscape?{userData:{expand:noop}}:null},
  landscape:()=>landscape=true,setSurroundings:(scene,options)=>background=options,
  setPhase:()=>assert.fail('truck rebuilt during switch')}
 for(const name of ['updateSurroundings','replaceCanvas']){
  const i=code.indexOf('function '+name+'(')
  runInNewContext(code.slice(i,code.indexOf('\n }',i)+3),state)
 }
 state.replaceCanvas(r.use3D())
 assert.equal(state.fx.truck,truck)
 assert.equal(game.opening,2.5)
 assert.equal(refit,1)
 assert.equal(background.park,true)
 assert.equal(background.houseDepth,19)
})
