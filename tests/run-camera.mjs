import {test} from 'node:test'
import assert from 'node:assert/strict'
import {PerspectiveCamera,Vector3} from 'three'
import {runShot,runControls} from '../src/run-camera.js'

const panel=(x,y,z)=>({
 w:1.96,h:1.13,normal:new Vector3(0,.6,.8),
 at:(u,v,d)=>new Vector3(x+u,y+.8*v+.6*d,z-.6*v+.8*d)
})
test('Camera fits a mixed roof and garden array in the uncovered screen area without moving modules',()=>{
 const frames=[panel(-3,6,-3),panel(3,4,-1),panel(0,.7,6)]
 const house={extent:10,w:11,peak:8}
 const original=JSON.stringify({frames,house})
 for(const [width,height,fov,left,top,right,bottom] of [
  [390,844,55,10,122,380,423],[844,390,41,320,58,834,320],[1440,900,41,482,90,1430,790]
 ]){
  for(const mode of ['top','panels']){
   const [eye,aim,h,v]=runShot(mode,frames,house,{width,height,fov,left,top,right,bottom})
   const camera=new PerspectiveCamera(fov,width/height,.038,240)
   camera.position.copy(eye);camera.lookAt(aim)
   camera.setViewOffset(width,height,-width*h,height*v,width,height)
   camera.updateMatrixWorld()
   for(const f of frames)for(const u of [-.5,.5])for(const x of [-.5,.5]){
    const p=f.at(f.w*u,f.h*x,.035).project(camera)
    const col=(1+p.x)*width/2,row=(1-p.y)*height/2
    assert.ok(col>=left&&col<=right&&row>=top&&row<=bottom&&Math.abs(p.z)<1)
   }
  }
 }
 assert.equal(JSON.stringify({frames,house}),original)
})

test('Camera toolbar exposes all three shots, pan, zoom and keyboard-compatible recenter',()=>{
 const html=runControls({runView:'panels',runPan:true},id=>'<button data-do="'+id+'"></button>')
 for(const key of ['overview','panels','top','pan','in','out'])assert.ok(html.includes('data-do="monitor:camera-'+key+'"'))
 assert.match(html,/data-do="recenter"/)
 assert.match(html,/data-camera="panels" aria-pressed="true"/)
 assert.match(html,/data-camera="pan" aria-pressed="true"/)
})
