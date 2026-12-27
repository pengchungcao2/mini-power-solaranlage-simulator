import test from 'node:test'
import assert from 'node:assert/strict'
import {PerspectiveCamera,Vector3,MeshStandardMaterial} from 'three'
import {defaultPlan} from '../src/rules.js'
import {HOUSE_TYPES,setHouse} from '../src/house-types.js'
import {ensure} from '../src/layout.js'
import {shellMetrics,openings,deckDepth} from '../src/surfaces.js'
import {normalizeSpatial,spatialFromGame} from '../src/lab-spatial.js'
import {exteriorFinish,paintedRoof,paintedWall} from '../src/house-exterior.js'
import {houseView} from '../src/house-camera.js'

const custom={exterior:'sand',roof:'slate',frame:'oak'}
function siteFor(h){
 const p=setHouse(defaultPlan(h.site),h.id)
 p.flow=1;p.scenery=[];ensure(p)
 return p
}
test('only known finish swatches pass to the comparison. Default designs remain unchanged',()=>{
 assert.equal(exteriorFinish({wall:'ivory',floor:'oak',exterior:'default',roof:'default',frame:'default'}),null)
 assert.equal(exteriorFinish({exterior:'__proto__',frame:'constructor',roof:['slate']}),null)
 for(const h of HOUSE_TYPES){
  const p=siteFor(h),g={plan:p,dev:'hiAC',loc:0,ac:true,
   cables:p.layout.map((a,i)=>i+1),built:p.layout.map(m=>({model:m.model}))}
  const before=spatialFromGame(g),shell=shellMetrics(p),schedule=openings(p)
  assert.ok(before&&!before.house.finish)
  p.houseDesign={finish:{...custom,wall:'sage',arbitrary:'discard'}}
  const after=spatialFromGame(g)
  assert.deepEqual(after.house.finish,custom)
  assert.deepEqual(normalizeSpatial(JSON.parse(JSON.stringify(after))),after)
  delete after.house.finish
  assert.deepEqual(after,before)
  assert.deepEqual(shellMetrics(p),shell)
  assert.deepEqual(openings(p),schedule)
 }
})

test('changing pigments retains the existing projection and never repaints the shared base',()=>{
 const base=new MeshStandardMaterial({color:0x9a4935,roughness:.72})
 base.onBeforeCompile=shader=>{shader.vertexShader='metric UVs'}
 assert.equal(paintedRoof(base,null),base)
 const roof=paintedRoof(base,custom),wall=paintedWall(base,'putz',custom)
 assert.equal(roof,paintedRoof(base,custom))
 assert.notEqual(wall,roof)
 assert.equal(base.color.getHex(),0x9a4935)
 const shader={uniforms:{},fragmentShader:'#include <color_fragment>'}
 roof.onBeforeCompile(shader)
 assert.equal(shader.vertexShader,'metric UVs')
 assert.equal(shader.uniforms.finishTone.value.getHex(),0x434d5b)
 assert.match(shader.fragmentShader,/#include <color_fragment>/)
})

test('both exterior and cutaway remain in the editor viewport on mobile and desktop',()=>{
 for(const h of HOUSE_TYPES)for(const [width,height,viewport] of [
  [390,844,[.03,.08,.97,.45]],[1440,900,[.38,.13,.98,.92]],[820,390,[.5,.1,.97,.97]]
 ]){
  const p=siteFor(h),wx=shellMetrics(p)
  const [x0,y0,x1,y1]=viewport
  const camera=new PerspectiveCamera(width<690?55:41,width/height,.038,240)
  const center=new Vector3(0,.72,-wx.extent/2)
  const cut={center,eye:center.clone().add(new Vector3(.1,1,.62)),span:wx.bw,run:wx.extent}
  for(const interior of [null,cut]){
   const shot=houseView(wx,interior,viewport,camera,p.id==='balcony'?deckDepth(p):0)
   camera.position.copy(shot.eye);camera.lookAt(shot.center)
   camera.setViewOffset(width,height,-width*shot.x,height*shot.y,width,height)
   camera.updateMatrixWorld()
   for(const s of [-1,1])for(const z of [0,-wx.extent/2,-wx.extent]){
    const top=interior?wx.floorRise:wx.flat||z===-wx.extent/2?wx.peak:wx.dh
    for(const y of [0,top]){
     const point=new Vector3(s*wx.bw/2,y,z).project(camera)
     const u=(point.x+1)/2,v=(1-point.y)/2
     assert.ok(u>=x0&&u<=x1&&v>=y0&&v<=y1,h.id+' '+[u,v]+' outside '+viewport)
    }
   }
  }
 }
})
