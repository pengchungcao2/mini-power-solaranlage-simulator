import {test} from 'node:test'
import assert from 'node:assert/strict'
import {configureDisplay, resizeDisplay, sampleDisplay, setDisplayOption, requestedQuality} from '../src/display-settings.js'

function prepare(view,resolution,weak=false){
 const gl={MAX_VIEWPORT_DIMS:1,getParameter:k=>k===1?[8192,8192]:8192,
  getExtension:()=>weak?{UNMASKED_RENDERER_WEBGL:2}:null}
 const gp=gl.getParameter
 gl.getParameter=k=>k===2?'SwiftShader':gp(k)
 const r={getContext:()=>gl,shadowMap:{},domElement:{dataset:{}},setDrawingBufferSize(w,h,d){this.ratio=d}}
 setDisplayOption('quality','ultra')
 setDisplayOption('resolution',resolution)
 configureDisplay(r,view)
 resizeDisplay(r,1920,1080)
 let t=1000
 r.frames=(ms,n)=>{for(let i=0;i<n;i++)sampleDisplay(r,t+=ms)}
 return r
}
test('Ultra adapts under load, ignores gaps and recovers without changing the preset',()=>{
 const r=prepare('world','auto',true), start=r.ratio
 assert.ok(start<1)
 r.frames(500,6)
 assert.equal(r.ratio,start)
 r.frames(58,150)
 assert.equal(r.adaptive.fraction,.5)
 r.frames(16,65)
 assert.equal(r.adaptive.fraction,.5)
 r.frames(16,1100)
 assert.equal(r.adaptive.fraction,1)
 assert.equal(r.shadowSize,2048)
 assert.equal(requestedQuality(),'ultra')
})
test('Explicit 4K stays fixed and 15 Hz comparison camera is not treated as lag',()=>{
 const r=prepare('world','2160p')
 r.frames(55,120)
 assert.equal(r.ratio,2)
 const live=prepare('live','auto')
 const start=live.ratio
 live.frames(72,40)
 assert.ok(live.ratio>=start)
 live.frames(110,65)
 assert.equal(live.adaptive.fraction,.5)
})

test('A capped 45 fps session recovers after recurring slow frames',()=>{
 for(const ms of [95,450]){
  const r=prepare('world','auto')
  for(let i=0;i<32;i++){r.frames(ms,4);r.frames(430,1)}
  assert.equal(r.adaptive.fraction,.5)
  r.frames(5000,10)
  assert.equal(r.adaptive.fraction,.5)
  r.frames(1000/45,1150)
  assert.equal(r.adaptive.fraction,1)
 }
})
