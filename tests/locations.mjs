import test from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {SITES,DEVICES,defaultPlan,device,ready} from '../src/rules.js'
import {footprint,ensure,problems} from '../src/layout.js'
import {newObject,firstConflict,refreshObjects,placementIssue,findPlacement} from '../src/parcel.js'
import {isWall,pointOn,defaultAnchor,fixedAnchor,deviceAnchor,surfaces,shellMetrics,wallObstacles} from '../src/surfaces.js'
import {placementStudy,runStudy} from '../src/location.js'
import {moduleFace} from '../src/wiring.js'

const V=(...a)=>new Vector3(...a)
const plan=id=>{let p=defaultPlan(id);ensure(p);p.scenery=[];return p}
const finish=it=>{while(true){const s=it.next();if(s.done)return s.value}}
test('the rear patio door, rear windows, casements, shutters and side windows are solid exclusion zones',()=>{
 let checked=0
 for(const {id} of SITES.filter(s=>s.id!=='park')){
  for(const [w,h] of [[7.8,3.8],[15,11]]){
   const p={...plan(id),width:w,depth:h}
   const faces=surfaces(p)
   for(const [side,arr] of Object.entries(wallObstacles(p))){
    const f=faces[side]
    assert.ok(isWall(f))
    for(const window of arr){
     if(window.y>f.height)continue
     const u=(window.x-(f.right.z?f.origin.z:0))*(f.right.z||f.right.x)
     const c=deviceAnchor(p,f,device('hms4'),u,window.y-f.origin.y)
     assert.match(placementIssue(p,c,device('hms4'),footprint,faces),/Fenster|tür/i)
     checked++
    }
   }
  }
 }
 assert.ok(checked>=180)
})
test('after resizing, retain existing objects and block only until every conflict is gone',()=>{
 const p=plan('pitch')
 for(const kind of ['pine','house','chimney'])p.scenery.push(newObject(p,kind,footprint))
 assert.equal(firstConflict(p,footprint),null)
 const orig=structuredClone(p.scenery)
 p.width=15;refreshObjects(p)
 assert.equal(p.scenery.length,3);assert.equal(p.scenery[0].x,orig[0].x)
 assert.equal(firstConflict(p,footprint).i,0)
 assert.equal(ready(p),false);assert.match(problems(p).msg,/Umgebung/)
 p.scenery.splice(0,1)
 assert.equal(firstConflict(p,footprint).i,0);assert.equal(ready(p),false)
 p.scenery.splice(0,1)
 assert.equal(firstConflict(p,footprint),null);assert.equal(ready(p),true)
})
test('quick locations use the same positions and obstruction checks as custom equipment',()=>{
 const p=plan('pitch'),f=surfaces(p),d=device('solix')
 p.scenery=[{...newObject(p,'tree',footprint),x:4.12,z:3.76}]
 assert.match(placementIssue(p,fixedAnchor(p,f,2,d),d,footprint,f),/Laubbaum/)
 for(const {id} of SITES){
  const q=plan(id),faces=surfaces(q)
  for(const unit of DEVICES)for(let i=0;i<2;i++){
   const where=fixedAnchor(q,faces,i,unit)
   if(id==='park')assert.equal(where.face,'ground')
   assert.equal(placementIssue(q,where,unit,footprint,faces),'',id+' '+unit.id+' '+i)
  }
 }
})
test('rough-to-fine location search keeps the chosen face, honours obstructions and reproduces its totals at actual sockets',t=>{
 const stats=[]
 for(const {id} of SITES){
  const p=plan(id),f=surfaces(p)
  for(const kind of ['tree','house',...(id==='park'?[]:['skylight','chimney'])])p.scenery.push(newObject(p,kind,footprint))
  const a=f[moduleFace(p)],d=device(id==='balcony'||id==='wall'?'solix':'hms4')
  const sources=p.layout.map(m=>pointOn(a,m.u,m.v,.162))
  const st=placementStudy(p,f,d,shellMetrics(p),sources,V(1.11,1.09,id==='park'?4.33:.25))
  const list=id==='balcony'?Object.values(f):[f.ground,f.roof,f.back].filter(Boolean)
  for(const side of list){
   const start=findPlacement(p,side,d,defaultAnchor(p,side,d),footprint,f)
   if(placementIssue(p,start,d,footprint,f))continue
   const snapshot=structuredClone(start)
   const result=finish(st.explore(start))
   assert.ok(result?.best,id+'/'+side.id)
   const winner=result.best
   assert.equal(winner.anchor.face,side.id)
   assert.equal(placementIssue(p,winner.anchor,d,footprint,f),'')
   assert.ok(winner.total<=result.first.total+.00001)
   const again=st.model(winner.anchor).optimize()
   assert.deepEqual(again.plan.cables,winner.ports)
   assert.ok(Math.abs(again.after.total-winner.total)<1e-6)
   assert.deepEqual(start,snapshot)
   stats.push([id,side.id,result.saved,result.tried])
  }
 }
 assert.ok(stats.length>=26)
 t.diagnostic('zones='+stats.length+' improved='+stats.filter(q=>q[2]>.015).length+' candidates='+stats.reduce((v,s)=>v+s[3],0))
})
test('changing the target cancels a stale search without a callback',async()=>{
 let called=false
 const stop=runStudy({* explore(){yield 1;return 5}},{},()=>{called=true})
 stop()
 await new Promise(resolve=>setTimeout(resolve,30))
 assert.equal(called,false)
})