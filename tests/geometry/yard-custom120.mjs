// Run from the project root with node tests/geometry/yard-custom120.mjs.
// Every pose is evaluated. The twelve out-of-bounds or occupied placements
// must still be rejected for the same reasons before counting legal runs.
import assert from 'node:assert/strict'
import {check} from './ground16.mjs'
import {labels,gardenRun} from './yard30.mjs'
import {contact,solid} from './mesh-audit.mjs'
import {surfaces,shellMetrics} from '../../src/surfaces.js'
import {installedPose} from '../../src/retrofit-layout.js'
import {Vector3,Raycaster} from 'three'

const coords=[
 ['ground',0,7.15,180],['ground',2.52,4.7,255],['ground',-2.54,4.7,105],
 ['ground',3.3,1.58,270],['ground',-3.3,1.58,90],
 ['ground',-4.52,4.82,270],['ground',4.52,4.68,90],
 ['ground',0,1.7,0],['ground',-1.6,2.38,315],
 ['ground',1.65,7.43,225],['ground',-1.65,7.43,135],
 ['ground',-5.3,9.12,45],['ground',5.7,9.12,315],
 ['yardLeft',-7.9,-2.61,270],['yardRight',7.9,-2.61,90],['yardBack',0,-11,180],
 ['wall',-1.7,.95,0],['wall',1.7,.95,0],['wall',-6,.42,0],['wall',3.9,.42,0]]
const variants=[
 ['sxt500',4,0,20],['sxt500pro',8,5,10],['solix4',8,0,30],['zen',4,5,30],['sf2400pro',4,2,10],['solix',6,0,25]]
const cases=variants.flatMap(([dev,count,packs,tilt])=>coords.map(([face,x,z,yaw])=>({dev,count,cols:count/2,tilt,packs,automatic:count>4,custom:face==='wall'?{face,x,z:0,y:z}:{face,x,z,yaw}})))

const mm=p=>p.toArray().map(n=>Math.round(n*1e4)/10)
function review({row,i}){
 const scene=gardenRun(row),{g,d,links,ac,stage,appliance}=scene
 scene.solve()
 stage.updateMatrixWorld(true)
 const pose=installedPose(g,surfaces(g.plan,shellMetrics(g.plan)),d).pose
 const plugs=stage.children.filter(s=>s.name.startsWith('MC4'))
 const tees=stage.children.filter(s=>s.userData.branch)
 const connectors=links.filter(l=>l.path.mc4)
 const ends=[...links,ac].map(l=>solid(l.cable))
 const gaps=[],rays=[],intersections=[]
 function read(l,side,k){
  const {geometry:g,matrixWorld:m}=l.cable
  const n=g.userData.sections,size=l===ac?12:9
  const start=(side*n+(k===0?0:n-1))*size
  const v=new Vector3()
  for(let j=0;j<size;j++)v.add(new Vector3().fromBufferAttribute(g.attributes.position,start+j).applyMatrix4(m))
  return v.divideScalar(size)
 }
 function compare(pt,expected,role){gaps.push({role,d:1000*pt.distanceTo(expected)})}
 function seat(p,axis,role){
  const ray=new Raycaster(p.clone().addScaledVector(axis,.025),axis.clone().negate(),0,.04)
  const hit=ray.intersectObject(appliance,true)[0]
  rays.push({role,d:hit?1000*p.distanceTo(hit.point):999})
 }
 if(plugs.length!==4||connectors.length!==4)throw Error('Missing MC4 lead or socket')
 for(const [k,l] of connectors.entries()){
  const m=plugs[k],s=solid(m),p=pose.port(l.path.lane)
  compare(m.getWorldPosition(new Vector3()),p,'MC4 anchor')
  for(const sign of [-1,1]){
   const pin=m.localToWorld(new Vector3(0,l.path.mc4.pitch*sign,0))
   const wire=m.localToWorld(new Vector3(0,l.path.mc4.pitch*sign,-.035))
   compare(read(l,+(sign===1),1),wire,'MC4 cable end')
   seat(pin,l.path.mc4.axis,'MC4')
  }
  for(const [j,z] of ends.entries())if(links[j]!==l)contact(s,z,p=>{intersections.push([k+1,j===links.length?'AC':j+1,mm(p)]);return true})
 }
 for(const [q,y] of tees.entries()){
  const line=links.filter(l=>l.path.branch?.slot===0)[q]
  for(const sign of [-1,1]){
   const trunk=links.find(l=>l.path===line.path.trunk)
   compare(read(trunk,+(sign===1),0),y.localToWorld(new Vector3(0,sign*.012,-.0395)),'Y trunk')
   for(const l of links.filter(l=>l.path.trunk===line.path.trunk)){
    const {slot,kind}=l.path.branch
    const x=(slot-(kind-1)/2)*(kind===3?.024:.033)
    compare(read(l,+(sign===1),1),y.localToWorld(new Vector3(x,sign*.0085,.0395)),'Y branch')
   }
  }
 }
 compare(read(ac,0,0),pose.ac,'AC start')
 compare(read(ac,0,1),ac.path.pts.at(-1),'AC end')
 seat(pose.ac,ac.span.knots[1].clone().sub(pose.ac).normalize(),'AC')
 return {i,row,gaps,rays,intersections}
}
if(import.meta.main){
 const restore=labels(),rejected=[],failed=[]
 let count=0,lines=0,gaps=0,rays=0,minDC=Infinity,minAC=Infinity,minFloor=Infinity,maxGap=0,maxSeat=0
 try{
  for(const [i,row] of cases.entries()){
   try{
    const r=check(i,row)
    const ends=review({row,i})
    count++
    lines+=r.measurements.length
    gaps+=ends.gaps.length
    rays+=ends.rays.length
    minDC=Math.min(minDC,...r.measurements.map(l=>l.marginMm))
    minAC=Math.min(minAC,r.grid.marginMm)
    minFloor=Math.min(minFloor,r.minGroundMm)
    maxGap=Math.max(maxGap,...ends.gaps.map(p=>p.d))
    maxSeat=Math.max(maxSeat,...ends.rays.map(p=>p.d))
    if(!r.same||r.issues.length||ends.intersections.length||[...ends.gaps,...ends.rays].some(p=>!(p.d<=.65))){
     failed.push({i,issues:r.issues,foreignPlug:ends.intersections,seats:[...ends.gaps,...ends.rays].filter(p=>!(p.d<=.65))})
    }
   }catch(e){
    const invalid=[41,42,101,102].includes(i)?e.actual==='Hier liegt ein Modul.':e.message.startsWith('moved anchor x')
    if(e.code==='ERR_ASSERTION'&&invalid){
     rejected.push(i)
    }else failed.push({i,error:e.stack})
   }
  }
 }finally{restore()}
 console.log(JSON.stringify({input:cases.length,rejected,count,lines,gaps,rays,minDC,minAC,minFloor,maxGap,maxSeat,failed}))
 assert.deepEqual(failed,[])
 assert.deepEqual(rejected,[21,22,38,39,41,42,78,79,98,99,101,102])
 assert.deepEqual([cases.length,count,lines,gaps,rays],[120,108,776,2544,972])
}
