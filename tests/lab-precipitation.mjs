import assert from 'node:assert/strict'
import test from 'node:test'
import * as T from 'three'
import {weatherFrame,precipitation} from '../src/lab-precipitation.js'

const frame=(day,minute=720)=>({day,minute,sun:{light:1}})
const event={incident:'snow',wind:1.5,azimuth:0}
const dry={snow:0,wet:0,fall:0}

test('Auto uses the January event, never derives precipitation from cloud or low irradiance',()=>{
 for(const weather of ['dwd2019','dwd2022','dwd2024','cloudy','normal','clear']){
  assert.deepEqual(weatherFrame({weather},frame(11)),dry)
 }
 assert.deepEqual(weatherFrame(event,frame(10,1435)),dry)
 assert.deepEqual(weatherFrame(event,frame(14,0)),dry)
 let cover=1
 for(let d=11;d<14;d++)for(let m=0;m<1440;m+=5){
  const w=weatherFrame(event,frame(d,m))
  assert.ok(w.snow<=cover)
  cover=w.snow
  for(const n of Object.values(w))assert.ok(Number.isFinite(n)&&n>=0&&n<=1)
 }
 assert.equal(cover,0)
 assert.equal(weatherFrame(event,frame(11,0)).fall,1)
 assert.equal(weatherFrame(event,frame(13,0)).fall,0)
 assert.ok(weatherFrame(event,frame(13)).wet>0)
 assert.deepEqual(weatherFrame(event,frame(11),'clear'),dry)
})

test('Rain and snow share one draw, preserve the house shaders and restore dry surfaces',()=>{
 const scene=new T.Scene(),outdoor=new T.Group(),panelRoot=new T.Group()
 const homeRoot=new T.Group(),house=new T.MeshStandardMaterial(),glass=new T.MeshPhongMaterial()
 house.customProgramCacheKey=()=>'house'
 house.onBeforeCompile=shader=>{shader.uniforms.original={value:1}}
 const roof=new T.Mesh(new T.BoxGeometry(),house),module=new T.Mesh(new T.PlaneGeometry(),glass)
 homeRoot.visible=false
 scene.background=new T.Color()
 scene.fog=new T.Fog(0xffffff,33,96)
 scene.add(outdoor);outdoor.add(panelRoot,roof);panelRoot.add(module)
 const fx=precipitation(scene,{panelRoot,homeRoot},event)
 const eye=new T.PerspectiveCamera()
 eye.position.set(1,2,6)
 const show=mode=>fx.update(frame(170),mode,123,eye,new T.Vector3(),{intensity:1},{intensity:1})
 assert.equal(show('auto'),false)
 assert.equal(scene.children.length,1)
 const original=structuredClone(event)
 assert.equal(show('rain'),true)
 const rain=scene.children[1],wet=roof.material
 assert.equal(scene.children.length,2)
 assert.ok(rain.geometry.isInstancedBufferGeometry)
 assert.notEqual(wet,house);assert.notEqual(module.material,glass)
 const shader={uniforms:{},fragmentShader:'#include <emissivemap_fragment>'}
 wet.onBeforeCompile(shader)
 assert.ok(wet.customProgramCacheKey().includes('house'))
 assert.equal(shader.uniforms.original.value,1)
 assert.equal(shader.uniforms.uLabStorm.value.y,1)
 assert.equal(show('snow'),true)
 assert.ok(shader.uniforms.uLabStorm.value.x>0)
 assert.equal(scene.children[1],rain)
 homeRoot.visible=true
 assert.equal(show('snow'),false)
 assert.equal(rain.visible,false)
 assert.equal(roof.material,house)
 assert.equal(module.material,glass)
 homeRoot.visible=false
 for(let i=0;i<20;i++){
  show('rain');show('snow');show('clear')
  assert.equal(roof.material,house);assert.equal(module.material,glass)
  assert.equal(scene.children.length,2)
 }
 show('rain')
 let freed=0
 for(const r of [wet,module.material,rain.geometry,rain.material])r.addEventListener('dispose',()=>freed++)
 fx.dispose()
 assert.equal(freed,4)
 assert.equal(roof.material,house)
 assert.equal(scene.children.length,1)
 assert.deepEqual(event,original)
})
