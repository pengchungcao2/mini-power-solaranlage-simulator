// Run from the project root with node tests/geometry/oblique48.mjs [report-name].
// Every row is a legal manual cabinet placement. Preserve all combinations
// even on failure. Geometry comes from the same paid racks and cables as ground16.
import assert from 'node:assert/strict'
import {mkdirSync,writeFileSync} from 'node:fs'
import {check} from './ground16.mjs'
import {labels} from './yard30.mjs'

// Face, X, Z or height, cabinet yaw, array shift, modules, columns, tilt, model

const poses=[
 ['ground',-3.98,2.13, 30, .32, 8,4,10,'ulica'],
 ['ground', 3.81,2.60,135,-.30, 8,4,30,'aiko'],
 ['ground',-3.96,6.65,300, .30, 8,4,30,'joly'],
 ['ground', 3.95,6.84,225,-.27, 8,4,15,'joly'],
 ['ground',-3.7,4.0,45,.28, 6,3,15,'ulica'],
 ['ground',3.65,3.8,255,-.42, 6,3,25,'aiko'],
 ['ground',-3.65,2.2,75,.25, 4,4,20,'joly'],
 ['ground',3.75,6.81,285,-.39,4,4,30,'ulica'],
 ['wall',-6.02,.41,0,.25,8,4,15,'aiko'],
 ['wall',3.98,.43,0,-.28,8,4,25,'ulica'],
 ['wall',-5.8,.42,0,.24,6,3,30,'joly'],
 ['wall',3.57,.42,0,-.30,6,3,10,'aiko']
]
export const rows=['sxt500','sxt500pro','solix','solix4'].flatMap(dev=>poses.map(([face,x,b,yaw,offset,count,cols,tilt,model])=>({dev,count,cols,tilt,model,offset,packs:0,automatic:count>4,custom:face==='wall'?{face,x,y:b,z:0}:{face,x,z:b,yaw}})))
if(import.meta.main){
 const name=process.argv[2]??'oblique48'
 assert.ok(process.argv.length<=3&&/^[a-z0-9_-]+$/i.test(name))
 const results=[],clean=labels()
 try{
  for(const [i,row] of rows.entries()){
   try{
    const r=check(i,row)
    results.push(r)
    if(r.issues.length)console.log(i,row.dev,r.minAll,...r.issues)
   }catch(e){results.push({i,row,issues:[e.stack]});console.error(i,e.message)}
  }
 }finally{clean()}
 const full=results.filter(r=>r.grid),failed=results.filter(r=>r.issues.length).map(r=>r.i)
 const sum=fn=>full.reduce((n,r)=>n+fn(r),0)
 const totals={cases:full.length,passed:full.filter(r=>!r.issues.length).length,panels:sum(r=>r.row.count),
  lines:sum(r=>r.measurements.length),ys:sum(r=>r.ys),same:sum(r=>+r.same),
  dc:sum(r=>r.post.hits.length),rack:sum(r=>r.post.rack.length),supports:sum(r=>r.post.mounts.length),panelHits:sum(r=>r.panelHits.length),
  yContact:sum(r=>r.post.yLeads.length+r.post.plugs.length),dcAc:sum(r=>r.post.acHits.length),
  acContact:sum(r=>r.grid.hits.length),minDcMm:Math.min(...full.flatMap(r=>r.measurements.map(m=>m.marginMm))),
  minAcMm:Math.min(...full.map(r=>r.grid.marginMm)),minGroundMm:Math.min(...full.map(r=>r.minGroundMm)),failed}
 const ok=totals.cases===48&&totals.panels===320&&totals.lines===448&&totals.ys===128&&totals.same===48&&!failed.length
 const out=new URL('../../tmp/r1000-geometry/',import.meta.url)
 mkdirSync(out,{recursive:true})
 writeFileSync(new URL(name+'.json',out),JSON.stringify({ok,totals,results},null,1))
 console.log(JSON.stringify({ok,totals}))
 if(!ok)process.exitCode=1
}
