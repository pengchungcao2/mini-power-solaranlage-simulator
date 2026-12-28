import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {registerHooks} from 'node:module'
import {defaultPlan} from '../src/rules.js'
import {enterHome} from '../src/room-plan.js'

// Use the original recording and the real gain / mute code, with a silent
// Web Audio clock so a test never touches the host sound device or settings.
const wav=readFileSync(new URL('../public/tools.wav',import.meta.url))
const hooks=registerHooks({load(url,ctx,next){
 if(url.endsWith('.wav'))return {shortCircuit:true,format:'module',source:"export default 'data:audio/wav;base64,"+wav.toString('base64')+"'"}
 if(url.endsWith('.css'))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
let now=0,device,decoded
const starts=[],settings=new Map()
globalThis.performance={now:()=>now}
globalThis.localStorage={getItem:k=>settings.get(k),setItem:(k,v)=>settings.set(k,v)}
globalThis.window=new EventTarget()
window.AudioContext=globalThis.AudioContext=class{
 constructor(){device=this;this.state='running'}
 get currentTime(){return now/1000}
 decodeAudioData(bytes){
  this.bytes=Buffer.from(bytes)
  return new Promise(resolve=>{decoded=()=>resolve(this.bytes)})
 }
 createGain(){
  const points=[]
  const add=(value,t)=>points.push([value,t])
  const node={points,gain:{setValueAtTime:add,linearRampToValueAtTime:add},connect(){},disconnect(){}}
  this.bus??=node
  return node
 }
 createBufferSource(){
  return {playbackRate:{},connect(g){this.volume=g},disconnect(){},
   start(at,offset,len){starts.push(Object.assign(this,{at,offset,len}))},
   stop(){this.stopped=true;this.onended()}
  }
 }
}
const {sound,stopLift,prepareEffects}=await import('../src/sound-effects.js')
const {setAudioOption,bindAudioMute,toggleEffectsMute}=await import('../src/audio-settings.js')
const {editHome}=await import('../src/home-editor.js')
hooks.deregister()
bindAudioMute({muted:false},()=>true)

test('Muted startup never opens audio. Muting cancels pending decode even after unmute',async()=>{
 toggleEffectsMute()
 assert.equal(prepareEffects(),undefined)
 await sound('unlock')
 assert.equal(device,undefined)
 toggleEffectsMute()
 const ready=prepareEffects()
 assert.ok(ready instanceof Promise)
 assert.equal(prepareEffects(),ready)
 assert.equal(starts.length,0)
 const pending=sound('unlock')
 toggleEffectsMute();toggleEffectsMute()
 decoded()
 await pending
 assert.equal(starts.length,0)
 assert.deepEqual(device.bytes,wav)
})

test('16 effects use audible cuts, valid offsets, and short edge fades',async()=>{
 const cuts={step:1,tap:1,stamp:2,brake:2,seat:2,reject:2,unlock:2,credit:3,lock:1,plug:1,mount:1,tool:1,lift:1,unbox:2,crimp:2,relay:2}
 const data=wav.indexOf('data')+8,rate=wav.readUInt32LE(24)
 for(const [name,count] of Object.entries(cuts)){
  now+=2300
  const n=starts.length
  await sound(name)
  assert.equal(starts.length-n,count,name)
  for(const s of starts.slice(n)){
   const points=s.volume.points
   assert.equal(points.length,4)
   assert.equal(points[0][0],0);assert.equal(points.at(-1)[0],0)
   for(let j=1;j<4;j++)assert.ok(points[j][1]>points[j-1][1])
   const end=data+2*Math.floor((s.offset+s.len)*rate)
   assert.ok(s.offset>=0&&end<=wav.length&&s.playbackRate.value>0)
   let peak=0
   for(let i=data+2*Math.floor(s.offset*rate);i<end;i+=2)peak=Math.max(peak,Math.abs(wav.readInt16LE(i)))
   assert.ok(peak>50&&peak*points[1][0]<8192,name)
  }
 }
 stopLift()
})

test('Burst suppression keeps only the last committed result and no stale delayed taps',async()=>{
 now+=500
 const n=starts.length
 await Promise.all([sound('tap'),sound('credit'),sound('tap')])
 assert.equal(starts.length-n,3)
 const coins=starts.slice(n)
 for(let i=0;i<50;i++)await sound('credit')
 assert.equal(starts.length-n,3)
 now+=300;await sound('reject')
 assert.ok(coins.every(s=>s.stopped))
 now+=250;await sound('reject')
 assert.equal(starts.length-n,5)
 now+=20;await sound('reject')
 assert.equal(starts.length-n,7)
})

test('Channel gain, radio isolation, muted lift and delayed cuts, unmute and cancellation',async()=>{
 now+=500
 await sound('lift');await sound('relay')
 const active=starts.slice(-3)
 setAudioOption('master',50);setAudioOption('effects',36);setAudioOption('radio',0)
 assert.equal(device.bus.gain.value,.18)
 assert.ok(active.every(s=>!s.stopped))
 setAudioOption('master',0)
 assert.equal(device.bus.gain.value,0)
 assert.ok(active.every(s=>s.stopped))
 const n=starts.length
 await sound('tap')
 setAudioOption('master',50);toggleEffectsMute();await sound('tap');toggleEffectsMute()
 const lifting=sound('lift')
 stopLift();await lifting
 assert.equal(starts.length,n)
 assert.equal(device.bus.gain.value,.18)
})

test('A room preview is quiet, rejected drops keep the object in place, valid drops confirm',()=>{
 const plan=defaultPlan('pitch'),state={level:0},calls=[]
 enterHome(state,plan)
 const item=state.home.find(a=>a.id===state.focus),{x,z}=item
 const act=(k,v)=>editHome(state,plan,k,v,()=>{},kind=>calls.push(kind))
 act('move')
 assert.deepEqual(calls,[])
 act('drop',{x:9000,z})
 assert.deepEqual([item.x,item.z],[x,z])
 act('drop',{x,z,free:true})
 assert.deepEqual(calls,['reject','seat'])
})
