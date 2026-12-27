// node tests/geometry/wall52.mjs [report-name]
// Four storage heads, ten valid manual front-wall placements each. Six
// further double-input layouts per XT. No fixture filtering or moved anchors.
import assert from 'node:assert/strict'
import {mkdirSync,writeFileSync} from 'node:fs'
import {audit,labels} from './yard30.mjs'
import {contact,solid} from './mesh-audit.mjs'
import {placementIssue} from '../../src/parcel.js'
import {footprint} from '../../src/layout.js'
import {surfaces,shellMetrics} from '../../src/surfaces.js'
import {installedPose} from '../../src/retrofit-layout.js'

// Manual X, height, packs and panel array offset. Includes both masonry
// limits under the window sills, the two door jambs, high mounts and stacks.
const direct=[
 [-6.05,.42,0,.35],[4.05,.43,0,-.35],[-1.2,.42,0,-.35],[1.2,.42,0,.35],
 [-1.72,1.15,0,.35],[1.72,1.15,0,-.35],[-1.74,.53,1,-.35],[1.74,.53,1,.35],
 [-1.69,1.02,5,.35],[1.69,1.02,5,-.35]
]
const paired=[
 [-2.8,.43,0,.15],[2.8,.43,0,-.15],[-1.68,.9,3,-.15],[1.68,.9,3,.15],
 [-1.72,1.05,5,.15],[1.72,1.05,5,-.15]
]
export const cases=['sxt500','sxt500pro','sf2400pro','zen'].flatMap(dev=>{
 const rows=(list,count)=>list.map(([x,y,packs,offset])=>({dev,count,cols:count/2,offset,packs,
  automatic:count>4,custom:{face:'wall',x,y,z:0}}))
 return [...rows(direct,4),...(dev.startsWith('sxt')?rows(paired,8):[])]
})
const mm=p=>p.toArray().map(n=>Math.round(n*1000))
export function acCheck(scene,row){
 const {g,d,anchor,ac,appliance,frames}=scene
 const p=g.plan,faces=surfaces(p,shellMetrics(p)),{pose}=installedPose(g,faces,d)
 assert.equal(g.loc,3)
 for(const [key,value] of Object.entries(row.custom))assert.equal(anchor[key],value,'moved anchor '+key)
 assert.equal(placementIssue(p,anchor,d,footprint,faces),'')
 assert.equal(d.rig?.first?.packCount??0,row.packs)
 const net=solid(ac.cable),rack=solid(appliance),start=ac.span.knots[0],end=ac.span.knots.at(-1)
 assert.ok(start.distanceTo(pose.ac)<1e-6&&end.distanceTo(ac.path.pts.at(-1))<1e-6,'AC endpoint')
 const axis=ac.span.knots[1].clone().sub(start).normalize()
 assert.ok(axis.dot(pose.right)*(pose.size.pvRight?-1:1)>.999,'AC tangent')
 const hits=[]
 contact(net,rack,p=>{
  // The model's AC insert stands up to .5 mm proud of its socket.
  // Only contact at that mating plane, inside the 35 mm sleeve, is intended.
  if(p.distanceTo(start)<.018&&Math.abs(p.clone().sub(start).dot(axis))<.0006)return false
  hits.push({part:'appliance',point:mm(p)})
  return true
 })
 for(const [i,f] of frames.entries())contact(net,solid(f.b),p=>{hits.push({part:'frame '+(i+1),point:mm(p)});return true})
 const length=ac.span.knots.reduce((s,q,i,k)=>s+(i?q.distanceTo(k[i-1]):0),0)
 return {hits,marginMm:1000*(ac.path.meters-length)}
}
export function check(i,row){
 let scene
 const r=audit(i,row,s=>{scene=s})
 r.grid=acCheck(scene,row)
 if(r.grid.hits.length)r.issues.push('AC contact '+JSON.stringify(r.grid.hits))
 if(!(r.grid.marginMm>=-.001))r.issues.push('AC overlength '+r.grid.marginMm)
 if(r.post.outside.length)r.issues.push('DC outside yard '+r.post.outside.join(','))
 return r
}
if(import.meta.main){
 const name=process.argv[2]??'latest'
 assert.ok(process.argv.length<=3&&/^[a-z0-9_-]+$/i.test(name),'Use one simple report name.')
 const start=performance.now(),clean=labels(),results=[]
 try{
  for(const [i,row] of cases.entries()){
   try{
    const r=check(i,row)
    results.push(r)
    if(r.issues.length)console.log(i,row.dev,row.custom.x,...r.issues)
   }catch(e){results.push({i,row,issues:[e.stack]});console.log(i,e.message)}
  }
 }finally{clean()}
 const full=results.filter(r=>r.grid),failed=results.filter(r=>r.issues.length).map(r=>r.i)
 const sum=fn=>full.reduce((n,r)=>n+fn(r),0)
 const totals={cases:full.length,lines:sum(r=>r.measurements.length),ys:sum(r=>r.ys),same:sum(r=>+r.same),
  dc:sum(r=>r.post.hits.length),rack:sum(r=>r.post.rack.length),supports:sum(r=>r.post.mounts.length),
  yContact:sum(r=>r.post.yLeads.length+r.post.plugs.length),dcAc:sum(r=>r.post.acHits.length),
  acContact:sum(r=>r.grid.hits.length),minDcMm:Math.min(...full.map(r=>r.minAll)),
  minAcMm:Math.min(...full.map(r=>r.grid.marginMm)),failed,
  score:(52-failed.length)*100/52,ms:Math.round(performance.now()-start)}
 const ok=totals.cases===52&&totals.lines===304&&totals.ys===48&&totals.same===52&&!failed.length
 const out=new URL('../../tmp/r34wall/',import.meta.url)
 mkdirSync(out,{recursive:true})
 writeFileSync(new URL(name+'.json',out),JSON.stringify({ok,totals,results},null,1))
 console.log(JSON.stringify({ok,totals}))
 if(!ok)process.exitCode=1
}
