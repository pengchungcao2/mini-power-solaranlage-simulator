import test from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {bestPorts,cableRoute,wallGap} from '../src/cable.js'
import {SITES,device,defaultPlan} from '../src/rules.js'
import {defaultAnchor,deviceAnchor,machinePose,pointOn,shellMetrics,surfaces,wireFace,indoors} from '../src/surfaces.js'

const V=(...a)=>new Vector3(...a),near=(a,b,e=1e-6)=>assert.ok(Math.abs(a-b)<e,a+' != '+b)
const moduleFace={pitch:'roof',flat:'roof',wall:'wall',fence:'fence',balcony:'rail',park:'ground',garden:'ground'}
function check(args){
 const route=cableRoute(args),{meters,pts}=route,label=[args.plan.id,args.from,args.to].join(' / ')
 assert.ok(route.available&&Number.isFinite(meters)&&meters>0,label)
 assert.deepEqual(pts[0],args.start)
 assert.deepEqual(pts.at(-1),args.end)
 const sum=pts.slice(1).reduce((total,p,i)=>total+p.distanceTo(pts[i]),0)
 near(meters,sum)
 return route
}
function sample(pts,probe){
 const p=V()
 for(let i=1;i<pts.length;i++){
  const n=Math.ceil(pts[i-1].distanceTo(pts[i])/.022)
  for(let j=0;j<=n;j++)probe(p.lerpVectors(pts[i-1],pts[i],j/n))
 }
}
function exterior({plan,wx},pts){
 if(plan.id==='park')return
 const {bw,extent,peak,al,run}=wx
 sample(pts,p=>{
  if(p.z>=0||p.z<=-extent||Math.abs(p.x)>=bw/2)return
  const roof=plan.id==='flat'?5.87:peak-Math.abs(p.z-.5+run)*Math.tan(al)
  assert.ok(p.y>=roof-.001,plan.id+' inside main building '+p.toArray())
 })
}

test('Both DC and AC stay outside the house except for the service passage of an indoor device',()=>{
 for(const {id} of SITES){
  const plan=defaultPlan(id),wx=shellMetrics(plan),faces=surfaces(plan,wx),from=moduleFace[id]
  const start=pointOn(faces[from],-.53,0,.13),to=id==='park'?'ground':'wall'
  const end=V(1.11,1.09,id==='park'?4.34:.32)
  for(const f of Object.values(faces)){
   for(const name of ['solix','hms4']){
    const d=device(name)
    const poses=[defaultAnchor(plan,f,d)]
    if(['roof','rearRoof','balcony','yardLeft','yardRight','yardBack'].includes(f.id))
     for(const u of [-100,100])for(const v of [-100,100])poses.push(deviceAnchor(plan,f,d,u,v))
    for(const a of poses){
     const pose=machinePose(f,a,d),face=wireFace(f.id)
     const dc={plan,wx,from,start,to:face,end:pose.port(1),endDir:pose.facing}
     const ac={plan,wx,from:face,start:pose.ac,startDir:pose.facing,to,end,index:4}
     for(const args of [dc,ac]){
      const {pts}=check(args)
      if(indoors(f.id)){
       const path=args===dc?pts:pts.slice().reverse()
       const gate=path.findIndex((q,i)=>i>0&&path[i+1]&&Math.abs(q.y-f.origin.y-.034)<1e-6&&
        Math.abs(path[i+1].x)<=f.width/2+.001&&Math.abs(path[i+1].z+wx.extent/2)<=f.height/2+.001)
       assert.ok(gate>0&&gate<path.length-1)
       exterior(args,path.slice(0,gate+1))
       const outside=path[gate],inside=path[gate+1]
       near(outside.y,inside.y)
       if(Math.abs(outside.x)>wx.bw/2){
        near(Math.abs(outside.x),wx.bw/2+wallGap)
        near(inside.z,outside.z)
        near(inside.x,Math.sign(outside.x)*f.width/2)
       }else{
        near(Math.abs(outside.z+wx.extent/2),wx.extent/2+wallGap)
        near(inside.x,outside.x)
        near(inside.z+wx.extent/2,Math.sign(outside.z+wx.extent/2)*f.height/2)
       }
      }else exterior(args,pts)
      const direction=args===dc?pts.at(-2).clone().sub(pts.at(-1)):pts[1].clone().sub(pts[0])
      near(direction.normalize().dot(pose.facing),1)
     }
    }
   }
  }
 }
})

test('Straight routes on a roof stay there; the ridge, gutter and parapet have real return paths',()=>{
 for(const [id,tilt] of [['flat',20],['pitch',20],['pitch',45]]){
  const plan={...defaultPlan(id),tilt},wx=shellMetrics(plan),f=surfaces(plan,wx)
  const start=pointOn(f.roof,1.24,0,.115),end=pointOn(f.roof,-2,.23,.12)
  const args={plan,wx,from:'roof',start,to:'roof',end}
  const same=check(args)
  assert.equal(same.groundStart,null)
  assert.ok(same.pts.every(p=>p.y>wx.dh))
  const down=check({...args,to:'wall',end:V(1.24,.6,.22)})
  assert.ok(down.pts.some(p=>p.z>(id==='flat'?.39:.70)))
  for(const p of down.pts)near(p.x,1.24,.0001)
  if(id==='pitch'){
   const across=check({...args,to:'rearRoof',end:pointOn(f.rearRoof,-1.24,0,.115)})
   sample(across.pts,p=>assert.ok(Math.hypot(p.y-wx.peak-.022,p.z+wx.run-.5)>.165))
  }
 }
})

test('A battery rotated towards the house at minimum clearance keeps both connectors outside',()=>{
 const plan=defaultPlan('garden'),wx=shellMetrics(plan),faces=surfaces(plan,wx),d=device('solix')
 for(const name of ['ground','yardLeft','yardRight','yardBack']){
  const f=faces[name],a=deviceAnchor(plan,f,d,name==='ground'?1.3:0,100,180)
  const m=machinePose(f,a,d)
  for(const start of [m.ac,m.port(0)]){
   const args={plan,wx,start,startDir:m.facing,from:'ground',to:'wall',end:V(1.11,1.09,.34)}
   exterior(args,check(args).pts)
  }
 }
})

test('Roof fixtures use slope distance, scale and yaw, and edits invalidate cached routes',()=>{
 for(const [id,face,kind,yaw] of [['flat','roof','skylight',36],['pitch','roof','chimney',0],['pitch','rearRoof','skylight',0]]){
  const plan=defaultPlan(id),wx=shellMetrics(plan),f=surfaces(plan,wx)[face],z=f.origin.z
  const args={plan,wx,from:face,to:face,start:pointOn(f,-3,0,.16),end:pointOn(f,3,0,.16)}
  const direct=check(args)
  plan.scenery=[{kind,x:0,z,face,yaw,scale:1.21}]
  const blocked=check(args)
  assert.ok(blocked.meters>direct.meters+.2)
  const angle=yaw*Math.PI/180,c=Math.cos(angle),s=Math.sin(angle)
  const [w,h]=kind==='skylight'?[1.2,1.6]:[1,1.2]
  sample(blocked.pts,p=>{
   const v=(p.z-z)/(id==='flat'?1:Math.cos(wx.al))
   assert.ok(Math.abs(p.x*c-v*s)>=w*.605||Math.abs(p.x*s+v*c)>=h*.605)
  })
  Object.assign(plan.scenery[0],{w:.63,d:2.87})
  const deep=check(args)
  sample(deep.pts,p=>{
   const v=(p.z-z)/(id==='flat'?1:Math.cos(wx.al))
   assert.ok(Math.abs(p.x*c-v*s)>=.315||Math.abs(p.x*s+v*c)>=1.435)
  })
  Object.assign(plan.scenery[0],{w:2.87,d:.63})
  if(!yaw)assert.ok(deep.meters>check(args).meters+.4)
  delete plan.scenery[0].w
  delete plan.scenery[0].d
  plan.scenery[0].x=4.35
  near(check(args).meters,direct.meters)
 }
})

test('A wall run detours around windows and the entry; balcony cables turn on actual deck edges',()=>{
 const plan=defaultPlan('pitch'),wx=shellMetrics(plan)
 const wall=check({plan,wx,from:'wall',to:'wall',start:V(-4.22,1.42,.24),end:V(4.22,1.42,.24)})
 sample(wall.pts,({x,y,z})=>{
  assert.ok(z>.04)
  assert.ok(Math.abs(x-.996)>.12||Math.abs(y-1.77)>.12)
  assert.ok(Math.abs(x-.831)>.05||Math.abs(y-1.324)>.09)
  assert.ok(Math.abs(x)>.71||y>2.48||z>1.16)
  assert.ok(Math.abs(Math.abs(x)-wx.bw*.307)>.72||Math.abs(y-1.58)>.8)
 })
 assert.ok(wall.pts.filter(p=>p.z<.055).length>=2)
 const args={plan:defaultPlan('balcony'),from:'rail',start:V(-.71,3.8,2.1)}
 const inside=check({...args,to:'railIn',end:V(.23,3.79,1.71)})
 assert.ok(inside.pts.every(p=>p.y>=3.06))
 sample(inside.pts,({z,y})=>assert.ok(Math.abs(z-1.86)>.02||y>4.29||y<3.12))
 const down=check({...args,to:'wall',end:V(1.11,1.09,.34)})
 sample(down.pts,({z,y})=>assert.ok(z>=2.05||y<=2.76||y>=3.01))
})

test('Ground paths clear the raised paving, including manually placed bends',()=>{
 for(const site of ['park','garden','pitch']){
  const plan=defaultPlan(site)
  const args={plan,from:'ground',to:'ground',start:V(-1.5,.27,2.1),end:V(1.7,.3,2.2)}
  const run=check({...args,bends:[{face:'ground',x:0,z:3.71}]})
  const base=site==='pitch'?.027:.044
  assert.ok(run.groundStart&&run.pins.length===1)
  assert.ok(run.pins[0].y>=base+.009)
  assert.ok(run.pts.every(p=>p.y>=base+.009))
 }
})

test('Legacy x/z and 3D pins are ordered and optional, with no input or cache mutation',()=>{
 const plan=defaultPlan('pitch'),wx=shellMetrics(plan)
 const args={plan,wx,from:'roof',to:'ground',start:V(-1,7.36,-2.36),end:V(2,.5,2)}
 const direct=check(args)
 const bends=[{face:'roof',x:-2.2,z:-1.6},{face:'wall',x:1.4,y:3.3,z:0},{x:3,z:3.47}]
 const manual={...args,track:-3.86,bends,index:2}
 const initial=JSON.stringify(manual),route=check(manual)
 assert.equal(JSON.stringify(manual),initial)
 assert.ok(route.meters>direct.meters)
 assert.ok(route.pts.some(p=>Math.abs(p.x+3.86-.016)<1e-6))
 assert.ok(route.groundStart)
 let j=-1
 for(const [i,p] of route.pins.entries()){
  near(p.x,bends[i].x)
  const k=route.pts.findIndex(q=>q.equals(p))
  assert.ok(k>j)
  j=k
 }
 route.pts[2].x+=100
 assert.deepEqual(check(args).pts,direct.pts)
 assert.deepEqual(check(manual).pins,route.pins)
})

test('A cable from behind the house uses the nearer clear corner, and detours around added buildings',()=>{
 const plan=defaultPlan('garden'),wx=shellMetrics(plan)
 for(const sign of [-1,1]){
  const args={plan,wx,from:'ground',to:'ground',start:V(sign*3,.18,-wx.extent-1),end:V(sign*3,.18,2.3)}
  const route=check(args)
  exterior(args,route.pts)
  assert.ok(route.pts.every(p=>p.x*sign>0))
  assert.ok(route.pts.some(p=>p.x*sign>wx.bw/2))
 }
 const park=defaultPlan('park')
 park.scenery=[{kind:'house',x:0,z:0,yaw:25,scale:.7,face:'ground'}]
 const detour=check({plan:park,from:'ground',to:'ground',start:V(-6,.12,0),end:V(6,.12,0)})
 assert.ok(detour.meters>13)
})

test('Input allocation is globally minimal, deterministic, and handles unavailable ports',()=>{
 assert.deepEqual(bestPorts([[1,2.25],[1.05,9]]),[1,0])
 assert.deepEqual(bestPorts([[3,2,2,9],[7,1,1,9]]),[1,2])
 assert.deepEqual(bestPorts([[Infinity,2,3],[1,8,7]]),[1,0])
 assert.equal(bestPorts([[1],[2]]),null)
 assert.equal(bestPorts([[Infinity]]),null)
 assert.deepEqual(bestPorts([]),[])
 const bad=cableRoute({plan:defaultPlan('park'),from:'roof',to:'wall',start:V(),end:V()})
 assert.equal(bad.available,false)
 assert.equal(bad.pts.length,0)
})

if(process.env.CABLE_BENCH)test('Route timing, without rendering',t=>{
 const d=device('solix')
 for(const {id} of SITES){
  const plan=defaultPlan(id),wx=shellMetrics(plan),faces=surfaces(plan,wx),from=moduleFace[id]
  const targets=Object.values(faces).filter(f=>!f.id.startsWith('yard'))
  const start=[-1.6,-.6,.6,1.6].map(u=>pointOn(faces[from],u,0,.165))
  function run(j,n=4){
   const f=targets[j%targets.length],a=defaultAnchor(plan,f,d)
   a.x+=j*.001
   const m=machinePose(f,a,d),modules=start.slice(0,n)
   const before=performance.now()
   const costs=modules.map((p,index)=>modules.map((_,k)=>cableRoute({
    plan,wx,from,start:p,to:f.id,end:m.port(k),endDir:m.facing,index
   }).meters))
   assert.ok(bestPorts(costs))
   if(n>1)cableRoute({plan,wx,start:m.ac,startDir:m.facing,from:f.id,index:4,
    end:V(1.11,1.09,id==='park'?4.33:.31),to:id==='park'?'ground':'wall'})
   return performance.now()-before
  }
  const cold=run(0,1)
  for(let j=0;j<4;j++)run(j)
  const runs=Array.from({length:90},(_,j)=>run(j)).sort((a,b)=>a-b)
  const avg=runs.reduce((a,b)=>a+b)/runs.length/17
  t.diagnostic(id+' first '+cold.toFixed(2)+' ms, mean per line '+avg.toFixed(3)+
   ' ms, 17 lines median '+runs[45].toFixed(2)+' ms, p95 '+runs[85].toFixed(2)+' ms')
 }
})
