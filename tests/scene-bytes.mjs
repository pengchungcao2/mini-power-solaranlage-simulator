import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'
import {sceneBytes} from '../src/scene-bytes.js'
import {terrainSize,terrainTintBytes} from '../src/terrain.js'

test('both scene decoders preserve the ground texture and padded delivery data',()=>{
 const text=readFileSync(new URL('../src/scene-bytes.js',import.meta.url),'utf8')
 const fallback=runInNewContext(text.replace('export ','')+';sceneBytes',{atob,Uint8Array:class extends Uint8Array{static fromBase64=undefined}})
 const rgba=terrainTintBytes()
 assert.equal(rgba.length,terrainSize*terrainSize*4)
 for(const bytes of [rgba,rgba.subarray(0,257),rgba.subarray(0,258)]){
  const packed=Buffer.from(bytes).toString('base64')
  assert.deepEqual(sceneBytes(packed),bytes)
  assert.deepEqual(new Uint8Array(fallback(packed)),bytes)
 }
})
