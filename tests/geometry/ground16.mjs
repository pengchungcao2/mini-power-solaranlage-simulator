// node tests/geometry/ground16.mjs [report-name]
// Four near the facade, four oblique approaches, four off-centre
// paired arrays and four more stacks. All use paid, installed meshes.
import assert from 'node:assert/strict'
import {mkdirSync,writeFileSync} from 'node:fs'
import {audit,labels} from './yard30.mjs'
import {acCheck} from './wall52.mjs'
import {solid,contact} from './mesh-audit.mjs'
import {floorY} from '../../src/surfaces.js'
const {panel}=await import('../../src/equipment.js')

// Device, X, Z, yaw, array shift, modules, expansion packs.
export const cases=[
 ['sxt500',3.3,1.48,15, .41, 4,0],
 ['solix4',-3.1,1.44,330,-.28, 4,0],
 ['zen',-2.7,1.42,225, .55, 4,2],
 ['sf2400pro',3.1,1.55,120,-.56, 4,4],
 ['solix',-3.55,3.54,60, .46, 4,0],
 ['solix4',3.85,5.08,210,-.32, 6,0],
 ['sxt500',3.75,3.3,135,-.30,6,0],
 ['sxt500pro',-3.93,5.55,345,.26,6,0],
 ['solix',3.84,6.86,165,.23,8,0],
 ['solix4',-3.71,2.38,330,-.22,8,0],
 ['sxt500pro',3.71,2.30,210,-.18,8,0],
 ['sxt500',-3.88,6.72,15,.19,8,0],
 ['sf2400pro',-3.04,3.80,285,.58,4,3],
 ['zen',3.63,5.14,75,-.53,4,5],
 ['sxt500',3.76,6.95,195,-.32,6,2],
 ['sxt500pro',-3.8,6.8,30,.19,8,4]
].map(([dev,x,z,yaw,offset,count,packs])=>({dev,count,cols:count/2,offset,packs,automatic:count>4,custom:{face:'ground',x,z,yaw}}))

export function check(i,row){
 let scene,original,survey
 const r=audit(i,row,s=>{
  scene=s
  original={knots:s.ac.span.knots.map(p=>p.clone()),ties:s.ac.span.ties.length}
  survey=JSON.stringify(s.ac.path)
 })
 const {links,ac,g,stage,appliance}=scene
 const ys=stage.children.filter(s=>s.userData.branch).map(y=>solid(y))
 const wires=links.map(l=>solid(l.cable)),net=solid(ac.cable),rack=solid(appliance)
 r.grid=acCheck(scene,row)
 const {knots,ties}=ac.span
 if(JSON.stringify(ac.path)!==survey)r.issues.push('AC survey changed')
 for(const j of [0,1,-2,-1])if(knots.at(j).distanceTo(original.knots.at(j))>1e-8)r.issues.push('AC connector moved')
 if(ties.length!==original.ties)r.issues.push('AC clip count')
 for(const t of ties)if(!knots.some((p,j)=>j&&
  Math.abs(knots[j-1].distanceTo(t.p)+t.p.distanceTo(p)-knots[j-1].distanceTo(p))<1e-7))r.issues.push('floating AC clip')
 if(r.grid.hits.length)r.issues.push('AC contact '+JSON.stringify(r.grid.hits))
 if(!(r.grid.marginMm>=0))r.issues.push('AC overlength')
 if(r.post.outside.length)r.issues.push('DC outside yard '+r.post.outside.join(','))
 const stands=scene.frames.map(f=>solid(f.b))
 const panels=scene.frames.map(f=>{
  const mesh=panel(stage,f.a)
  mesh.position.copy(f.center)
  mesh.quaternion.copy(f.Q)
  return solid(mesh)
 })
 r.panelHits=[]
 for(const [j,stand] of stands.entries()){
  if(contact(rack,stand))r.issues.push('rack/frame '+j)
  for(let k=0;k<j;k++)if(contact(stands[k],stand))r.issues.push('frame/frame '+k+'/'+j)
  const sheet=panels[j]
  if(contact(sheet,rack)||contact(sheet,net)||ys.some(y=>contact(y,sheet)))r.issues.push('panel/hardware '+j)
  for(let k=0;k<j;k++)if(contact(panels[k],sheet))r.issues.push('panel/panel '+k+'/'+j)
  for(const [k,l] of links.entries())contact(wires[k],sheet,p=>{
   // The two ferrules on this module mate at the surveyed outlet.
   if(l.id===j&&!l.path.outlet&&p.distanceTo(l.span.knots[0])<.015)return false
   r.panelHits.push({panel:j+1,lead:k+1,mm:p.toArray().map(x=>Math.round(x*1000))})
   return true
  })
 }
 if(r.panelHits.length)r.issues.push('panel/DC '+r.panelHits.length)
 for(const [j,y] of ys.entries()){
  if(contact(net,y))r.issues.push('AC/Y '+j)
  if(contact(rack,y))r.issues.push('rack/Y '+j)
  for(let k=0;k<j;k++)if(contact(ys[k],y))r.issues.push('Y/Y '+k+'/'+j)
 }
 // Compare every rendered vertex with the local installation surface,
 // including jackets, attached clips, junctions and grid connector.
 let lowest=Infinity
 for(const mesh of [...wires,net,...ys])for(const {at,start,end} of mesh.blocks)for(let k=start;k<end;k++){
  const p=at(k)
  lowest=Math.min(lowest,p.y-floorY(g.plan,p.x,p.z))
 }
 r.minGroundMm=1000*lowest
 if(!(lowest>=0))r.issues.push('floor '+r.minGroundMm+' mm')
 return r
}
if(import.meta.main){
 const name=process.argv[2]??'ground16'
 assert.ok(process.argv.length<=3&&/^[a-z0-9_-]+$/i.test(name))
 const results=[],clean=labels()
 try{
  for(const [i,row] of cases.entries()){
   try{
    const r=check(i,row)
    results.push(r)
    console.log(i,row.dev,r.minAll,r.minGroundMm.toFixed(2),...r.issues)
   }catch(e){results.push({i,row,issues:[e.stack]});console.error(i,e.message)}
  }
 }finally{clean()}
 const full=results.filter(r=>r.grid),failed=results.filter(r=>r.issues.length).map(r=>r.i)
 const sum=fn=>full.reduce((n,r)=>n+fn(r),0)
 const totals={cases:full.length,lines:sum(r=>r.measurements.length),ys:sum(r=>r.ys),same:sum(r=>+r.same),
  dc:sum(r=>r.post.hits.length),rack:sum(r=>r.post.rack.length),supports:sum(r=>r.post.mounts.length),
  yContact:sum(r=>r.post.yLeads.length+r.post.plugs.length),dcAc:sum(r=>r.post.acHits.length),
  acContact:sum(r=>r.grid.hits.length),minDcMm:Math.min(...full.flatMap(r=>r.measurements.map(m=>m.marginMm))),
  minAcMm:Math.min(...full.map(r=>r.grid.marginMm)),minGroundMm:Math.min(...full.map(r=>r.minGroundMm)),failed}
 const ok=totals.cases===16&&totals.lines===120&&totals.ys===28&&totals.same===16&&!failed.length
 const out=new URL('../../tmp/r34field/',import.meta.url)
 mkdirSync(out,{recursive:true})
 writeFileSync(new URL(name+'.json',out),JSON.stringify({ok,totals,results},null,1))
 console.log(JSON.stringify({ok,totals}))
 if(!ok)process.exitCode=1
}
