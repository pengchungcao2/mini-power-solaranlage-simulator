import assert from 'node:assert/strict'
import {test} from 'node:test'
import * as T from 'three'
import {grade,hardwareFinish,originalFinish,gradeLinearFog,gradeCanvas} from '../src/scene-grade.js'
import {workshop} from '../src/lab-hardware-geometry.js'
import {tune,renderPreview} from '../tools/local-preview/web-render.js'

const baseline={...tune}
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-10,x+' vs '+y)
test('The approved finish applies only to actual equipment, exactly once',()=>{
 const s=workshop('test')
 s.box(0,0,0,1,1,1,0xCCDDEE)
 const mat=s.finish({id:'test'}).children[0].material
 assert.equal(originalFinish(mat),.50)
 assert.equal(hardwareFinish(mat).roughness,.55)
 const chrome=new T.MeshStandardMaterial({roughness:.99})
 assert.equal(hardwareFinish(chrome).roughness,1)
 assert.equal(originalFinish(chrome),.99)
 s.dispose()
})
test('Reset never accumulates sun, ambient, AO, roughness or fog changes',()=>{
 const scene=new T.Scene(),camera=new T.PerspectiveCamera()
 const sun=new T.DirectionalLight('white',3*grade.sun)
 const sky=new T.HemisphereLight('white','white',2*grade.sky)
 const finish=hardwareFinish(new T.MeshStandardMaterial({roughness:.4}))
 const grass=new T.MeshStandardMaterial({aoMap:new T.Texture(),aoMapIntensity:.084*grade.ao,roughness:.87})
 scene.environmentIntensity=.7*grade.sky
 scene.fog=new T.FogExp2('white',.014*grade.fog)
 scene.add(sun,sky,new T.Mesh(new T.BoxGeometry(),[finish,grass,finish]))
 const read=()=>[sun.intensity,sky.intensity,scene.environmentIntensity,scene.fog.density,finish.roughness,grass.roughness,grass.aoMapIntensity]
 const initial=read()
 let rendered
 const gl={toneMappingExposure:1.21,render:()=>{rendered=read()}}
 const draw=()=>{renderPreview(gl,scene,camera);assert.deepEqual(read(),initial)}
 try{
  draw()
  assert.deepEqual(rendered,initial)
  Object.assign(tune,{keyLight:1,fill:1,environment:1,fog:1,hardware:1,occlusion:1})
  for(let i=0;i<5;i++)draw()
  const original=[3,2,.7,.014,.4,.87,.084]
  rendered.forEach((v,i)=>near(v,original[i]))
 }finally{Object.assign(tune,baseline)}
 draw()
 assert.deepEqual(rendered,initial)
})
test('Linear lab fog recovers its ungraded range even if drawing aborts',()=>{
 const scene=new T.Scene()
 const fog=scene.fog=new T.Fog('white',33,96)
 gradeLinearFog(fog)
 near(fog.near,42.9);near(fog.far,42.9+63/1.15)
 const gl={toneMappingExposure:1.1,render(){near(fog.near,33);near(fog.far,96);throw Error('abort')}}
 try{
  Object.assign(tune,{fog:1,fogStart:1})
  assert.throws(()=>renderPreview(gl,scene,new T.PerspectiveCamera(),true),/abort/)
  near(fog.near,42.9);near(fog.far,42.9+63/1.15)
 }finally{Object.assign(tune,baseline)}
})
test('2D mode clears the scene-only grade',()=>{
 const canvas={style:{}}
 gradeCanvas(canvas)
 assert.equal(canvas.style.filter,'var(--scene-tone, saturate(106%))')
 gradeCanvas(canvas,false)
 assert.equal(canvas.style.filter,'none')
})
