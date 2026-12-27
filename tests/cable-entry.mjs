import test from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {cableAnchor,cableRoute,wallGap} from '../src/cable.js'
import {defaultPlan,device,mod} from '../src/rules.js'
import {footprint,problems,regular} from '../src/layout.js'
import {placementIssue} from '../src/parcel.js'
import {setHouse} from '../src/house-types.js'
import {resetHouseDesign} from '../src/house-design.js'
import {shellMetrics,surfaces,pointOn,wallObstacles,deviceAnchor,machinePose,boundary} from '../src/surfaces.js'
import {installedPanel,panelTerminal} from '../src/lab-spatial.js'
import {outletWorld} from '../src/ac-outlet.js'
import {wiring} from '../src/wiring.js'
import {locationOffer,replacements} from '../src/retrofit-location.js'
import {quote,mc4PairCents,cablePlan} from '../src/purchase.js'

const V=(...a)=>new Vector3(...a),near=(a,b)=>assert.ok(Math.abs(a-b)<1e-6,a+' != '+b)
function house(type='family'){
 const plan=setHouse({...defaultPlan('pitch'),flow:1,count:8,width:5.2,depth:4.7},type)
 plan.layout=regular(plan,4)
 const wx=shellMetrics(plan)
 return {plan,wx,f:surfaces(plan,wx)}
}
function sample(pts,probe){
 const pt=V()
 for(let i=1;i<pts.length;i++){
  const n=Math.ceil(pts[i].distanceTo(pts[i-1])/.02)
  for(let j=0;j<=n;j++)probe(pt.lerpVectors(pts[i-1],pts[i],j/n))
 }
}
function entry(route,room,wx){
 assert.ok(route.available)
 const inside=p=>Math.abs(p.x)<=room.width/2+.001&&Math.abs(p.z+wx.extent/2)<=room.height/2+.001&&p.y<room.origin.y+.9
 const k=route.pts.findIndex(inside)
 assert.ok(k>0&&route.pts.slice(k).every(inside))
 const outer=route.pts[k-1],inner=route.pts[k]
 near(outer.y,room.origin.y+.034)
 near(outer.y,inner.y)
 if(Math.abs(outer.x)>wx.bw/2){
  near(inner.z,outer.z)
  near(Math.abs(outer.x),wx.bw/2+wallGap)
  near(Math.abs(inner.x),room.width/2)
  return outer.x<0?'left':'right'
 }
 near(inner.x,outer.x)
 near(Math.abs(outer.z+wx.extent/2),wx.extent/2+wallGap)
 near(Math.abs(inner.z+wx.extent/2),room.height/2)
 return outer.z>0?'wall':'back'
}

test('Four facades on both storeys offer a single normal entry and keep clear of windows',()=>{
 const {plan,wx,f}=house(),openings=wallObstacles(plan,wx)
 for(const [from,x,z,face] of [['roof',0,-2,'wall'],['roof',-2,.7,'left'],['roof',2,.7,'right'],['rearRoof',0,1.5,'back']]){
  for(const to of ['floor0','floor1']){
   const route=cableRoute({plan,wx,from,to,start:pointOn(f[from],x,z,.16),end:pointOn(f[to],x,z*1.6,.25)})
   assert.equal(entry(route,f[to],wx),face)
   sample(route.pts,p=>{
    for(const [id,gap,u] of [['left',p.x+wx.bw/2,p.z],['right',p.x-wx.bw/2,p.z],
     ['back',p.z+wx.extent,p.x],['wall',p.z,p.x]]){
     if(Math.abs(gap)>wallGap+.001)continue
     for(const a of openings[id])assert.ok(Math.abs(u-a.x)>=a.w/2||Math.abs(p.y-a.y)>=a.h/2,id+' '+p.toArray())
    }
   })
  }
 }
})

test('An existing right-hand sleeve keeps its measured run, a new left-side location avoids the detour',()=>{
 const {plan,wx,f}=house()
 const args={plan,wx,from:'roof',to:'floor0',start:pointOn(f.roof,-2.5,-1,.16),end:pointOn(f.floor0,-3.3,-1.7,.25)}
 const old=cableRoute({...args,legacyEntry:true}),current=cableRoute(args)
 near(old.meters,21.31576538282527)
 assert.equal(entry(old,f.floor0,wx),'right')
 assert.ok(old.pts.some(p=>Math.abs(p.x-wx.bw/2-wallGap)<1e-6&&p.z===-.46))
 assert.ok(current.meters<old.meters-8)
 resetHouseDesign(plan,'empty')
 assert.deepEqual(cableRoute({...args,legacyEntry:true}),old)
})

test('Ground routes bypass the front stairs at both the main door and the second duplex entrance',()=>{
 for(const type of ['family','duplex']){
  const {plan,wx,f}=house(type),door=wallObstacles(plan,wx).wall.find(q=>q.entry)
  const x=door?.x??0,half=door?0.801:1.023,depth=door?0.856:1.135
  for(const dx of [-.81,0,.81]){
   const route=cableRoute({plan,wx,from:'ground',to:'floor0',start:V(x+dx,.06,2.4),end:V(x+dx,.4,-.48)})
   assert.equal(entry(route,f.floor0,wx),'wall')
   sample(route.pts,p=>{
    if(p.z>0&&p.z<depth&&p.y<.25)assert.ok(Math.abs(p.x-x)>half)
   })
  }
 }
})

test('Interior partition edits invalidate the graph, door openings work, sealed rooms cannot use the exterior',()=>{
 const {plan,wx}=house(),home=resetHouseDesign(plan,'empty')
 const args={plan,wx,from:'floor0',to:'floor0',start:V(-2,.5,-2),end:V(2,.5,-2)}
 const direct=cableRoute(args),wall={x1:0,x2:0,z1:-home.depth/2,z2:home.depth/2,doors:[{offset:home.depth/2,width:90}]}
 home.levels[0].walls.push(wall)
 const doorway=cableRoute(args)
 assert.ok(doorway.available&&doorway.meters>direct.meters+.2)
 sample(doorway.pts,p=>{if(Math.abs(p.x)<.05)assert.ok(Math.abs(p.z+wx.extent/2)<.45)})
 const socket=cableRoute({...args,start:V(-.1,.5,-2),startDir:V(1,0,0),end:V(-2,.5,-2)})
 assert.ok(socket.available&&socket.pts.every(p=>p.x<=-.08))
 assert.equal(cableRoute({...args,start:V(-.04,.5,-2),startDir:V(1,0,0)}).available,false)
 wall.doors.length=0
 assert.equal(cableRoute(args).available,false)
 home.levels[0].walls.length=0
 assert.deepEqual(cableRoute(args),direct)
})

test('A cross-storey run changes height along the closest facade rather than passing through a slab',()=>{
 const {plan,wx,f}=house()
 for(const [x,z,id] of [[-4,-2,'left'],[4,-2,'right'],[0,-3.3,'wall'],[0,2,'back']]){
  const start=pointOn(f.floor1,x,z,.25),end=pointOn(f.floor0,x,z,.25)
  const route=cableRoute({plan,wx,start,end,from:'floor1',to:'floor0'})
  assert.ok(route.available)
  const slab=f.floor1.origin.y-.1
  const crossing=route.pts.findIndex(p=>p.y<slab)
  assert.ok(crossing>=3)
  const [a,b]=route.pts.slice(crossing-1,crossing+1)
  const fixed={left:['x',-wx.bw/2-wallGap],right:['x',wx.bw/2+wallGap],wall:['z',wallGap],back:['z',-wx.extent-wallGap]}
  const [axis,value]=fixed[id]
  near(a[axis],value)
  near(b[axis],value)
 }
})

test('A dense floor plan caches only visited corners and keeps the same path on repeat surveys',()=>{
 const {plan}=house('duplex')
 Object.assign(plan,{houseWidth:17,houseDepth:24})
 const home=resetHouseDesign(plan,'empty'),wx=shellMetrics(plan)
 for(let i=0;i<16;i++){
  const doors=Array.from({length:4},(_,j)=>({offset:200+j*300,width:80}))
  home.levels[0].walls.push({x1:-750,x2:750,z1:900-i*110,z2:900-i*110,doors})
 }
 const args={plan,wx,from:'floor0',to:'floor0',start:V(.5,.4,-2),end:V(2,.4,-21)}
 const route=cableRoute(args)
 assert.ok(route.available)
 sample(route.pts,p=>{
  for(const w of home.levels[0].walls){
   if(Math.abs(p.z+wx.extent/2-w.z1/100)>=.05||Math.abs(p.x)>=7.5)continue
   assert.ok(w.doors.some(d=>Math.abs(p.x+7.5-d.offset/100)<d.width/200))
  }
 })
 assert.deepEqual(cableRoute(args),route)
})

test('Roof outlet leaves room for the connector and a rear fence collector stays on the rear plane',()=>{
 const {plan,wx,f}=house(),z=f.roof.origin.z
 plan.scenery=[{kind:'chimney',face:'roof',x:0,z,yaw:0,scale:1}]
 const y=cableAnchor({plan,wx,from:'roof',start:V(0,8,z)})
 assert.ok(Math.abs(y.x)>=.625||Math.abs(y.z-z)/Math.cos(wx.al)>=.725)
 near((y.y-wx.dh-(.5-y.z)*Math.tan(wx.al))*Math.cos(wx.al),.084)
 const fence=defaultPlan('fence'),end=cableAnchor({plan:fence,from:'fence',start:V(0,1,boundary.z)})
 const branch=cableRoute({plan:fence,from:'fence',to:'fence',start:V(end.x+.52,1,boundary.z),end})
 assert.ok(branch.available&&branch.pts.every(p=>p.y===1&&p.z<=boundary.z))
})

test('A commissioned eight-module roof keeps the original routing, a new plant uses four short descents',t=>{
 const {plan,wx,f}=house(),d=device('solix4')
 const a=deviceAnchor(plan,f.floor0,d,-3,-1.3)
 assert.equal(problems(plan).msg,'')
 assert.equal(placementIssue(plan,a,d,footprint,f),'')
 const points=plan.layout.map(s=>panelTerminal(installedPanel(plan,s,mod(s.model)),false,plan.id))
 const g={plan,dev:d.id,custom:a,cables:[1,1,2,2,3,3,4,4],loc:3}
 const run=state=>wiring(state,wx,points,outletWorld(plan,wx).point,machinePose(f.floor0,a,d),a,d).lengths()
 const old=run({...g,receipt:{lengths:{dc:Array(8).fill(25),net:14}}}),modern=run(g)
 assert.ok(!old.junctions&&modern.junctions.length===4)
 assert.ok(modern.pv<old.pv/2&&modern.net<old.net)
 t.diagnostic('DC '+old.pv.toFixed(2)+' → '+modern.pv.toFixed(2)+' m, AC '+old.net.toFixed(2)+' → '+modern.net.toFixed(2)+' m')
})

test('Eight modules share four descents. The survey charges only the short trunk and the missing extra tail',()=>{
 const {plan}=house(),d=device('solix4')
 plan.width=7.6
 const wx=shellMetrics(plan),f=surfaces(plan,wx)
 resetHouseDesign(plan,'empty')
 plan.layout[0].u-=1.1
 assert.equal(problems(plan).msg,'')
 const points=plan.layout.map(s=>panelTerminal(installedPanel(plan,s,mod(s.model)),false,plan.id))
 const target=deviceAnchor(plan,f.floor0,d,-3,0)
 const blank={plan,dev:d.id,custom:target,cables:Array(8).fill(0),loc:3}
 const loom=wiring(blank,wx,points,outletWorld(plan,wx).point,machinePose(f.floor0,target,d),target,d)
 const {after,plan:record}=loom.optimize()
 assert.equal(after.junctions.length,4)
 assert.equal(after.dc.filter(n=>n>1).length,2)
 const shared=new Set()
 for(let i=0;i<8;i++){
  const path=loom.run(i,record)
  shared.add(path.trunk)
  assert.deepEqual(path.pts[0],points[i])
  assert.deepEqual(path.pts.at(-1),path.trunk.pts[0])
  if(!path.branch.slot)entry(path.trunk,f.floor0,wx)
 }
 assert.equal(shared.size,4)
 const paid=structuredClone(after)
 paid.junctions[0].meters=2
 paid.dc[0]=.95
 const receipt=quote(plan,d.id,paid)
 const g={...blank,...record,receipt,custom:deviceAnchor(plan,f.floor1,d,-3,1)}
 const q=locationOffer(g,{kind:'swap',from:d.id,dev:d.id,ok:true,cents:10000,left:999999},{custom:target})
 assert.ok(q.ok,q.reason)
 const lengths=q.lengths
 const sum=lengths.dc.reduce((s,n)=>s+n,0)+lengths.junctions.reduce((s,j)=>s+j.meters,0)
 near(lengths.pv,sum)
 near(lengths.total,lengths.pv+lengths.net)
 assert.deepEqual(q.replacedDC,['mppt1','tail0'])
 const {cuts}=replacements(g,lengths)
 assert.equal(cuts.length,1)
 near(cuts[0],lengths.junctions[0].meters+lengths.dc[0]-1)
 assert.equal(q.wiringCents,cablePlan(cuts).cents+4*mc4PairCents)
 assert.ok(!('cuts' in q))
})

test('New Y branches reuse only the same port, retain paid spare length and never consume a lead twice',()=>{
 const g={receipt:{cuts:[9,17,5,8],lengths:{dc:[9,17,5,8],net:2}},cables:[2,1,3,4],retrofit:{history:[]}}
 const fifth={dc:[9,.71,5,8,.69],net:2,mppt:[2,1,3,4,1],junctions:[{port:1,panels:[1,4],meters:14}]}
 assert.deepEqual(replacements(g,fifth),{cuts:[],replacedDC:[],replacedAC:0,wiringCents:0})
 g.retrofit.history.push({kind:'panel',lengths:fifth})
 g.cables=fifth.mppt
 const sixth={dc:[1,.7,5,8,.68,1.3],net:2,mppt:[2,1,3,4,1,2],junctions:[
  {port:1,panels:[1,4],meters:16},{port:2,panels:[0,5],meters:10}
 ]}
 const next=replacements(g,sixth)
 assert.deepEqual(next.replacedDC,['mppt2','tail5'])
 assert.deepEqual(next.cuts,[10.3])
 g.retrofit.history.push({kind:'panel',lengths:sixth})
 g.cables=sixth.mppt
 assert.deepEqual(replacements(g,sixth).cuts,[])
 assert.deepEqual(replacements(g,{dc:[8,8,5,8,7,5],net:2}).replacedDC,[1,2,5,6])
})
