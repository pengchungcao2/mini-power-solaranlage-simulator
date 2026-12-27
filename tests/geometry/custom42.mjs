// Run from the project root: node tests/geometry/custom42.mjs [report-name]
// Independent, opt-in expansion of the installed garden mesh audit. No
// fixture is dropped when a placement, junction, mesh or solver check fails.
import {mkdirSync,writeFileSync} from 'node:fs'
import assert from 'node:assert/strict'
import {audit,labels} from './yard30.mjs'
import {footprint} from '../../src/layout.js'
import {placementIssue} from '../../src/parcel.js'
import {surfaces,shellMetrics} from '../../src/surfaces.js'

// Bench in metres/degrees. Ground [X, Z, yaw, array X shift] and wall
// [X, height, array X shift]. Yaw is applied to the appliance, not panels.
// Both sides of the house, front and rear of the garden and both signs
// of panel offset are represented on the same three four-input devices.
const ground=[
 [3.7,2.1,0,0],[-3.8,2.3,15,.35],[3.85,2.45,30,-.45],
 [-3.65,6.45,45,0],[3.45,6.8,90,-.35],[-3.85,5.75,135,.45],
 [3.9,5.25,180,0],[-3.95,3.8,270,.35],[3.3,6.2,315,-.6],
 [-3.95,2.05,330,0]]
const wall=[[-2.2,.46,.3],[2.5,.42,-.35],[-3.2,.42,.45],[3,.43,0]]
export const customCases=['hms4','solix4','solix'].flatMap(dev=>[
 ...ground.map(([x,z,yaw,offset])=>({dev,count:4,cols:2,offset,custom:{face:'ground',x,z,yaw}})),
 ...wall.map(([x,y,offset])=>({dev,count:4,cols:2,offset,custom:{face:'wall',x,y,z:0}}))
])

function validatePlacement({g,d,anchor},row) {
 const p=g.plan,faces=surfaces(p,shellMetrics(p))
 assert.equal(g.loc,3,'custom mount replaced with a preset')
 for(const [key,value] of Object.entries(row.custom)){
  assert.equal(anchor[key],value,'custom anchor normalized or moved at '+key)
 }
 assert.equal(placementIssue(p,anchor,d,footprint,faces),'','placement rejected')
}

function run() {
 const name=process.argv[2]??'latest'
 assert.ok(process.argv.length<=3&&/^[a-z0-9_-]+$/i.test(name),'Use one simple report name. No case filtering.')
 const out=new URL('../../tmp/R33Geo/',import.meta.url)
 mkdirSync(out,{recursive:true})
 const results=[],restore=labels(),start=performance.now()
 try {
  for(const [i,row] of customCases.entries()){
   try {
    const r=audit(i,row,validatePlacement)
    if(r.post.outside.length)r.issues.push('DC outside yard '+r.post.outside.join(','))
    results.push(r)
    console.log(i,row.dev,row.custom.face,'DC',r.post.hits.length,'mm',r.minAll,...r.issues)
   } catch(e) {
    results.push({i,row,issues:[e.stack]})
    console.error(i,e.message)
   }
  }
 } finally {restore()}
 const complete=results.filter(r=>r.post)
 const sum=fn=>complete.reduce((s,r)=>s+fn(r),0)
 const margins=complete.flatMap(r=>r.measurements.map(m=>({case:r.i,line:m.id,mm:m.marginMm})))
 const counts=field=>Object.fromEntries(['hits','yard','outside','mounts','rack','acHits']
  .map(k=>[k,sum(r=>r[field][k].length)]))
 const totals={
  cases:complete.length,ground:sum(r=>+(r.row.custom.face==='ground')),wall:sum(r=>+(r.row.custom.face==='wall')),
  lines:margins.length,pairs:sum(r=>r.measurements.length*(r.measurements.length-1)/2),
  before:counts('pre'),after:counts('post'),same:sum(r=>+r.same),rerouted:sum(r=>r.changed),
  minimum:margins.sort((a,b)=>a.mm-b.mm)[0],failed:results.filter(r=>r.issues.length).map(r=>r.i),
  elapsedMs:Math.round(performance.now()-start)
 }
 const ok=totals.cases===42&&totals.ground===30&&totals.wall===12&&totals.lines===168&&
  totals.pairs===252&&totals.same===42&&!totals.failed.length
 writeFileSync(new URL(name+'.json',out),JSON.stringify({ok,totals,results},null,1))
 console.log(JSON.stringify({ok,totals}))
 if(!ok)process.exitCode=1
}
if(import.meta.main)run()
