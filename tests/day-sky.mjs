import test from 'node:test'
import assert from 'node:assert/strict'
import * as T from 'three'
import {makeDaySky} from '../src/day-sky.js'
import {photoSun} from '../src/photo.js'
import {grade} from '../src/scene-grade.js'

function fixture(){
 const scene=new T.Scene(),sun=new T.DirectionalLight(),hemi=new T.HemisphereLight()
 sun.target.position.set(1,2,-3)
 scene.add(sun,sun.target,hemi)
 scene.fog=new T.FogExp2()
 const probe=scene.environment=new T.Texture()
 const {illuminate,airDensity}=makeDaySky(scene,sun)
 const sky=scene.children.find(o=>o.isMesh)
 const u=sky.material.uniforms
 function frame(minute,kind='normal',weather='normal',view={}){
  const {west,up,south}=photoSun({plan:{city:'munich'},photoMonth:8,photoMinute:minute})
  const direction=Object.freeze(new T.Vector3(west,up,south).normalize())
  const day=illuminate(direction,weather,kind,Object.freeze(view))
  assert.ok(u.sunDir.value.equals(direction))
  if(up>=0)assert.ok(sun.position.clone().sub(sun.target.position).normalize().distanceTo(direction)<1e-12)
  assert.equal(scene.environment,probe)
  return {day,power:sun.intensity,tint:sun.color.clone(),sky:hemi.color.clone(),ground:hemi.groundColor.clone(),
   fill:hemi.intensity,env:scene.environmentIntensity,cloud:u.cloud.value,blue:u.blue.value,rose:u.rose.value,
   haze:airDensity(17),air:scene.fog.color.clone()}
 }
 return {scene,sky,u,frame,airDensity}
}

test('The solar vector drives the sky and shadows through golden hour and dusk',()=>{
 const {frame}=fixture()
 const day=frame(780),gold=frame(1105),dusk=frame(1190),night=frame(1400)
 assert.ok(day.sky.b>day.sky.r&&day.ground.r>day.ground.b)
 assert.ok(day.tint.b>gold.tint.b&&gold.rose>day.rose)
 assert.ok(gold.air.r>gold.air.b&&dusk.air.b>dusk.air.r)
 assert.ok(dusk.blue>gold.blue&&dusk.blue>night.blue)
 assert.ok(day.env>gold.env&&gold.env>dusk.env&&dusk.env>night.env)
 assert.ok(night.tint.b>night.tint.r&&night.power<day.power)
 assert.deepEqual(frame(780),day)
})

test('Overcast, rain and snowfall redistribute light without touching solar input or the HDR probe',()=>{
 const {frame}=fixture()
 const sun=frame(780,'clear'),normal=frame(780),cloud=frame(780,'cloudy')
 const rain=frame(780,'rain'),snow=frame(780,'snow','clear',{fall:1})
 const thaw=frame(780,'snow','clear',{fall:0,cover:.5}),fog=frame(780,'fog','clear',{mist:.8})
 assert.ok(sun.power>normal.power&&normal.power>cloud.power&&cloud.power>rain.power)
 assert.ok(cloud.cloud>sun.cloud&&cloud.fill>sun.fill)
 assert.ok(rain.haze>cloud.haze&&fog.haze>rain.haze)
 assert.ok(rain.env<sun.env&&snow.ground.b>rain.ground.b)
 assert.deepEqual(thaw,sun)
 assert.deepEqual(frame(780),normal)
})

test('Time changes reuse one sky draw and keep a distant portrait subject clear',()=>{
 const {scene,sky,u,frame,airDensity}=fixture()
 const noise=u.noiseMap.value
 const count=scene.children.length
 for(let minute=0;minute<1440;minute+=5)frame(minute)
 assert.equal(scene.children.length,count)
 assert.equal(u.noiseMap.value,noise)
 assert.equal(sky.material.depthWrite,false)
 assert.equal(sky.castShadow,false)
 assert.equal(sky.geometry.index.count,36)
 assert.equal(noise.image.data.byteLength,8192)
 frame(780)
 const haze=(camera,target)=>1-Math.exp(-((grade.fog*airDensity(camera)*target)**2))
 assert.ok(haze(21,21)<.05&&haze(45,45)<.05)
 assert.ok(haze(21,21)<haze(21,47)&&haze(21,47)<haze(21,120))
})
