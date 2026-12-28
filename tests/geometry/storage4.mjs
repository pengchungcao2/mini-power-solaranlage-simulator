// Opt-in mesh audit: node tests/geometry/storage4.mjs
// No fixture files or WebGL required. Uses actual game and lab meshes.
import assert from 'node:assert/strict'
import {mkdirSync,writeFileSync} from 'node:fs'
import {Box3,Raycaster,Vector3} from 'three'
import {audit,labels} from './yard30.mjs'
import {makeLabHardware} from '../../src/lab-hardware.js'
import {packSpec} from '../../src/retrofit-parts.js'
import {installedPose} from '../../src/retrofit-layout.js'
import {surfaces,shellMetrics} from '../../src/surfaces.js'
import {sideOffset} from '../../src/storage-terminals.js'
const {retrofitTower}=await import('../../src/retrofit-hardware.js')

// Width × height × depth in metres. AB widths include the side rails.
const rows=[
 ['sxt500','sxt500','sxtb500',[.536,.307,.379],[.536,.242,.314],-1],
 ['sxt500pro','sxt500pro','sxtb500',[.536,.307,.379],[.536,.242,.314],-1],
 ['sf2400pro','sf2400pro','ab3000l',[.326,.294,.251],[.394,.283,.257],1],
 ['zen','sf800pro2','ab2000l',[.3927,.276,.2363],[.392,.201,.266],1]
]
const near=(x,y,note)=>assert.ok(Math.abs(x-y)<1e-6,note+' '+x+' vs '+y)
const vec=(...a)=>new Vector3(...a)
const xyz=p=>[p.width,p.height,p.depth]
const results=[]
let points=0,rays=0,worst=0
function compare(dev,id,pack,body,addon,sign,packs){
 const tower=retrofitTower(dev,packs),shape=tower.userData
 const lab=makeLabHardware({b:{id},integrated:true,units:packs?{[pack]:packs}:{}})
 try{
  assert.equal(packSpec(dev).id,pack)
  assert.deepEqual(xyz(packSpec(dev)),addon)
  const expected=body.map((n,i)=>i===1?n+packs*addon[i]:Math.max(n,packs?addon[i]:0))
  xyz(shape.size).forEach((n,i)=>near(n,expected[i],dev))
  const bounds=new Box3().setFromObject(tower)
  near(bounds.min.y,0,'base')
  assert.ok(bounds.max.y>=expected[1]-.001&&bounds.max.y<expected[1]+.021,'lid / antenna')
  const {ports}=lab.battery.userData,[dy,dz]=sideOffset(dev)
  assert.equal(shape.pv.length,4)
  assert.equal(new Set(shape.pv.map(p=>p.join('/'))).size,4)
  for(const [j,point] of [...shape.pv,shape.ac].entries()){
   const ac=j===4,dir=ac?-sign:sign
   const end=vec(...point)
   assert.equal(Math.sign(end.x),dir)
   near(end.distanceTo(vec(...ports[ac?'ac':'pv'+j])),0,dev+' lab/game socket')
   points++
   // A registered point without a physical mating face is a defect.
   for(const pole of ac?[0]:[-1,1]){
    const tip=end.clone().add(vec(0,dy*pole,dz*pole))
    const ray=new Raycaster(tip.clone().add(vec(dir*.025,0,0)),vec(-dir,0,0),0,.04)
    const hit=ray.intersectObject(tower,true)[0]
    assert.ok(hit,dev+' missing jack '+j)
    const delta=hit.point.distanceTo(tip)
    assert.ok(delta<.00065,dev+' unseated '+j+' '+delta)
    worst=Math.max(worst,delta)
    rays++
   }
  }
 }finally{lab.dispose()}
}
const clean=labels()
try{
 for(const [dev,id,pack,body,addon,sign] of rows){
  for(const packs of [0,1,5]){
   compare(dev,id,pack,body,addon,sign,packs)
   const counts=sign<0?[4,5,6,7,8]:[1,2,3,4]
   for(const loc of [0,1])for(const count of counts){
    const row={dev,count,packs,loc,cols:Math.ceil(count/2),automatic:count>4}
    const r=audit(results.length,row,({links,ac,g,d})=>{
     const {pose}=installedPose(g,surfaces(g.plan,shellMetrics(g.plan)),d)
     const tails=links.filter(l=>!l.path.trunk)
     assert.equal(tails.length,Math.min(count,4))
     for(const {path} of tails){
      near(path.pts.at(-1).distanceTo(pose.port(path.lane)),0,'PV end')
      near(path.mc4.axis.dot(pose.right),sign,'PV axis')
      const gap=path.mc4.up.clone().multiplyScalar(path.mc4.pitch)
      const [dy,dz]=sideOffset(dev)
      near(gap.dot(pose.up),dy,'PV pair height')
      near(gap.dot(pose.facing),dz,'PV pair depth')
     }
     near(ac.path.pts[0].distanceTo(pose.ac),0,'AC end')
     assert.ok(ac.path.pts[1].clone().sub(pose.ac).dot(pose.right)*sign<0,'AC direction')
    })
    results.push(r)
   }
  }
 }
}finally{clean()}
const failures=results.filter(r=>r.issues.length||r.post.hits.length)
const sum=fn=>results.reduce((a,r)=>a+fn(r),0)
const summary={cases:results.length,lines:sum(r=>r.measurements.length),ys:sum(r=>r.ys),
 points,rays,maxJackGapMm:Math.round(worst*1e6)/1000,minLengthMarginMm:Math.min(...results.map(r=>r.minAll)),
 same:sum(r=>+r.same),failed:failures.map(r=>({row:r.row,issues:r.issues,hits:r.post.hits.map(h=>h.pair)}))}
const out=new URL('../../tmp/r33sxt/',import.meta.url)
mkdirSync(out,{recursive:true})
writeFileSync(new URL('storage4.json',out),JSON.stringify({summary,results},null,1))
console.log(JSON.stringify(summary))
assert.equal(summary.cases,108)
assert.equal(failures.length,0)
