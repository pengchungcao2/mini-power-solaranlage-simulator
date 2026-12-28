// One pallet holds a batch of modules and their matching mounting kits.
// Only the commissioning step can change the existing installation.
import * as T from 'three'
import {V,group,soft,rod,ball,mat,pack,iron,rubber,amber,alu,clean} from './art.js'
import {mod} from './rules.js'
import {panel} from './equipment.js'
import {panelPallet} from './delivery-cargo.js'
import {moveLoad} from './delivery.js'
import {lorry,bed,deck,braking} from './delivery-truck.js'
import {shoeShadows} from './retrofit-shadow.js'
import {clips,mounting,installationPlan} from './assembly.js'
import {createMount} from './mounts.js'
import {hookMotion,hookIntro,roofHookPoints,hookView,roofDescent} from './roof-hooks.js'
import {fastenerSet} from './hardware.js'
import {landingGuide} from './installation-visual.js'
import {indicatorLights} from './retrofit-hardware.js'
import {pvFrame} from './retrofit-pv-placement.js'
import {shellMetrics,surfaces} from './surfaces.js'
import {installedDevice,installedPose} from './retrofit-layout.js'
import {wiring} from './wiring.js'
import {drawCable} from './cable-visual.js'

const step=T.MathUtils.smoothstep,signs=[-1,1]
const cube=(centre,x,y,z)=>new T.Box3(centre.clone().sub(V(x,y,z)),centre.clone().add(V(x,y,z)))

export function moduleDelivery(parent,o,print,fitRig,site){
 const root=group(parent),truck=lorry(root,print)
 const load=panelPallet(o,o.model==='flex'?'fence':o.site??o.slots?.[0]?.site??site,print),move=moveLoad(root,load,0)
 const {width,height,openSize}=load.cargo.userData
 const footsteps=shoeShadows(root)
 root.name='Nachlieferung · '+mod(o.model).model
 function pose(progress,opening){
  const t=progress*26,x=-7.45+16.1*braking(t/4.08,1.63)
  const lower=step(t,9.52,11.69)
  truck(x,step(t,4.28,6.29),step(t,4.97,6.46),lower,t)
  const at=move(t,x,bed-(bed-deck)*lower)
  footsteps.update()
  load.inspect(opening??0)
  if(t<4.2)return {eye:V(x-11.84,2.52,22.26+t*.422),target:V(x-4.45,1.48,17.5)}
  if(t<11.74)return {eye:V(-.96,2.95-lower*.76,13.43),target:V(-6.34,1.7-lower*.81,17.1)}
  if(opening==null&&t<24)return {eye:at.clone().add(V(3.21,2.39,-4.01)),target:at.clone().add(V(-.44,.68,.432))}
  const u=opening??0,spread=step(u,.285,.59)
  const half=(load.length+(openSize[0]-load.length)*spread)/2+.065
  const w=(width+(openSize[1]-width)*spread)/2+.064
  const h=height+(.27-height)*step(u,.79,.982)+.21*step(u,.323,.59)*(1-step(u,.79,.982))
  return fitRig(cube(at.clone().add(V(0,h/2,0)),w,h/2+.05,half),87,1.57+.85*spread)
 }
 return {root,pose,dispose:footsteps.dispose}
}

// Use the very same surface, yaw and mounting data as the saved layout.
// The surveyed coordinates also support opening a saved step on its own.
function preview(g,o,site){
 const slots=o.slots||[o],first=g.plan.count
 const plan=installationPlan(g,o)
 const next={...g,plan,cables:o.cablesAfter||[...g.cables,...slots.map(s=>s.cable??s.port)]}
 const frames=site?.frames?.slice()||g.plan.layout.map((_,i)=>pvFrame(plan,i))
 const edges=new Map()
 function frame(index,model,extra){
  const cached=site?.slot?.(index,model,extra,plan)
  if(cached)return cached
  const f=pvFrame(plan,index,model,createMount,extra)
  f.b.traverse(m=>{if(m.geometry)m.geometry.userData.transient=true})
  return f
 }
 for(const [j,{model}] of slots.entries()){
  const index=first+j
  const pitch=plan.layout[index].site==='pitch'
  const f=frame(index,model,pitch?{hookStage:'frame'}:{})
  if(pitch){
   f.hooks=frame(index,model,{hookStage:'hooks'}).b
   const {left,right}=mounting(f.face||plan,f.local??index).neighbours
   for(const [local,side] of [[left,1],[right,-1]]){
    if(local==null)continue
    const i=f.members?.[local]??local
    if(i>=first||!frames[i].b?.parent)continue
    if(!edges.has(i))edges.set(i,[])
    edges.get(i).push(side)
   }
  }
  frames.push(f)
 }
 // Prepare the existing rail end for a butt joint. Keep exactly one rack
 // in the scene, with its original hooks, and remove only the joining caps
 // and end clamps. The incoming module carries the shared clamps.
 const joins=Array.from(edges,([i,sides])=>{
  const old=frames[i],before=old.b,parent=before.parent
  const joined=frame(i,old.a.id,{}).b
  joined.position.copy(before.position)
  const clamps=old.endClamps?.filter(c=>sides.includes(c.side))??[]
  function set(active){
   const rack=active?joined:before
   if(old.b===rack)return
   old.b.removeFromParent()
   parent.add(rack)
   old.b=rack
   for(const c of clamps)c.mesh.visible=!active
  }
  return {set,dispose(){set(false);clean(joined)}}
 })
 const wx=site?.wx||shellMetrics(plan),d=installedDevice(next)
 const {pose,anchor}=installedPose(next,surfaces(plan,wx),d)
 const starts=frames.map(frame=>frame.at(.05,-.2,-.032))
 const loom=wiring(next,wx,starts,null,pose,anchor,d)
 return {plan,first,frames,wx,loom,joins}
}
function frameBox(frames){
 const area=new T.Box3()
 for(const f of frames)for(const x of signs)for(const y of signs)
  area.expandByPoint(f.at(x*f.w*.5,y*f.h*.5,0))
 return area.expandByScalar(.079)
}
function lifter(parent,f){
 const lift=group(parent,0,0,f.a.th/2)
 const dx=f.w*.274,dy=f.h*.246
 for(const x of [-dx,dx]){
  for(const y of [-dy,dy]){
   rod(lift,V(x,y,.002),V(x,y,.018),.076,rubber)
   rod(lift,V(x,y,.018),V(x,y,.041),.049,amber)
  }
  soft(lift,x,0,.062,.047,dy*2+.064,.044,iron)
 }
 soft(lift,0,0,.108,dx*2+.053,.061,.05,amber)
 soft(lift,0,0,.15,.165,.099,.063,iron)
 for(const s of signs){
  const x=s*dx*.67
  for(const y of [-.043,.043])rod(lift,V(x+y,0,.12),V(x+y,0,.193),.011,alu)
  rod(lift,V(x-.052,0,.193),V(x+.052,0,.193),.016,rubber)
 }
 pack(lift)
 return lift
}
function conductor(parent,route,index,plan,wx,resources){
 const wire=group(parent)
 wire.name='Nachrüstung · PV-Leitung'
 drawCable(wire,route,index,{plan,wx,style:'focus'})
 const dots=wire.children.filter(o=>o.isLine2)
 const colour=new T.MeshBasicMaterial({color:0x5fffe3,toneMapped:false,depthTest:false})
 resources.push(colour)
 const tip=ball(wire,0,0,0,.078,.078,.078,colour)
 tip.renderOrder=17;tip.castShadow=tip.receiveShadow=false
 const physical=wire.children[0],trace=dots[0]?.geometry
 // The rounded jacket has many close points on each bend. Travel by
 // distance along that same curve so the guide stops at the moving tip.
 if(!trace){wire.visible=false;return ()=>{}}
 const {instanceStart:a,instanceEnd:b}=trace.attributes
 const path=[V().fromBufferAttribute(a,0)],lengths=[0]
 for(let i=0;i<a.count;i++){
  const end=V().fromBufferAttribute(b,i)
  lengths.push(lengths[i]+path[i].distanceTo(end));path.push(end)
 }
 let previous=-1
 return (amount,testing,t)=>{
  wire.visible=route.available&&amount>0
  if(!wire.visible)return
  physical.visible=amount===1
  const pulse=testing?step(t,.13,.82):amount
  for(const dot of dots)dot.visible=!testing||pulse<1
  const distance=lengths.at(-1)*pulse
  let j=0
  while(j+2<lengths.length&&distance>lengths[j+1])j++
  tip.visible=!testing||pulse<1
  if(tip.visible){
   tip.position.lerpVectors(path[j],path[j+1],(distance-lengths[j])/Math.max(1e-8,lengths[j+1]-lengths[j]))
   if(previous!==j&&previous!==-1){
    const p=path[previous+1]
    b.setXYZ(previous,p.x,p.y,p.z)
   }
   b.setXYZ(j,tip.position.x,tip.position.y,tip.position.z);b.needsUpdate=true
   trace.instanceCount=j+1;previous=j
  }
 }
}
function assembly(work,{plan,frames,wx,loom},index,known,resources){
 const f=frames[index],route=loom.run(index)
 const rig=group(work),moving=group(rig),fixed=group(rig)
 const face=f.face||plan,local=f.local??index
 const sheet=panel(moving,f.a,face.id==='pitch')
 sheet.name='Zusatzmodul · '+f.a.model
 moving.quaternion.copy(f.Q)
 f.b.name='Montagesatz · '+(index+1)
 rig.add(f.b)
 let motion
 if(f.hooks){
  f.hooks.position.copy(f.place);rig.add(f.hooks)
  motion=hookMotion(f.hooks,f.normal)
 }
 fixed.position.copy(f.center);fixed.quaternion.copy(f.Q)
 const points=clips(face,local,f.members?f.members.map(i=>known[i]):known)
 const suspended=face.id==='balcony'&&f.a.id!=='flex'
 let rails,carry
 if(suspended){
  // The short rails are fixed to the balustrade. Only the preassembled
  // hooks and support arms travel with the module, until it seats.
  const mount=balconyStage=>{
   const {b}=pvFrame(plan,index,f.a.id,createMount,{balconyStage})
   b.traverse(m=>{if(m.geometry)m.geometry.userData.transient=true})
   rig.add(b)
   return b
  }
  rails=mount('rails')
  rails.name=f.b.name
  carry=mount('carry')
  const screws=fastenerSet(points.filter(q=>q.kind!=='end'))
  screws.geometry.userData.transient=true
  carry.add(screws)
  screws.rotation.x=f.rot
  screws.position.y=carry.userData.centerY
 }
 if(points.length){
  const hardware=fastenerSet(points)
  hardware.geometry.userData.transient=true
  fixed.add(hardware)
 }
 known[index]={model:f.a.id}
 const lift=lifter(moving,f)
 const marks=group(rig),guides=[]
 for(const x of signs)for(const y of signs)
  guides.push(landingGuide(marks,f.at(x*f.w*.452,y*f.h*.435,0),f.normal))
 // Lower the module within its surveyed horizontal footprint. A path
 // normal to a steep roof can cut through a vertical chimney below it.
 const lowering=f.hooks?V(0,1,0):f.normal
 const start=suspended?V(0,.58,.65):lowering.clone().multiplyScalar(.735).add(V(0,.28,0))
 const delta=V(),seat=frameBox([f])
 seat.expandByPoint(f.place)
 const area=seat.clone().union(seat.clone().translate(start)).expandByScalar(.128)
 const path=seat.clone()
 for(const p of route.pts)path.expandByPoint(p)
 const show=conductor(work,route,index,plan,wx,resources)
 function pose(support,u,hook){
  motion?.pose(hook)
  rig.visible=support>0||!!motion&&hook>0
  if(!rig.visible)return
  if(motion)f.b.visible=support>0
  if(motion)roofDescent(f.b.position,f.normal,.19*(1-support)).add(f.place)
  else f.b.position.copy(f.place).addScaledVector(lowering,.19*(1-support))
  const settle=step(u,.055,.716)
  moving.visible=u>=0
  if(motion)roofDescent(delta,f.normal,start.y*(1-settle))
  else delta.copy(start).multiplyScalar(1-settle)
  if(suspended){
   f.b.visible=settle===1
   rails.visible=!f.b.visible
   rails.position.copy(f.b.position)
   delta.set(0,start.y*(1-step(u,.52,.716)),start.z*(1-step(u,.055,.52)))
   carry.visible=moving.visible&&!f.b.visible
   carry.position.copy(f.place).add(delta)
  }
  moving.position.copy(f.center).add(delta)
  lift.visible=u<.996
  lift.position.z=f.a.th/2+.74*step(u,.808,1)
  marks.visible=moving.visible&&settle<1
  if(marks.visible)for(const update of guides)update(delta)
  // Fence bands are the mounting kit itself. Position them before closing.
  const band=f.a.id==='flex'
  fixed.visible=band||settle===1
  if(fixed.visible){
   const drop=band?.19*(1-support):.054*(1-step(u,.714,.832))
   fixed.position.copy(f.center).addScaledVector(f.normal,drop)
  }
 }
 return {area,path,show,pose}
}
export const placementDuration=(qty,id)=>3.8+(qty-1)*1.15+(id==='pitch'?hookIntro:0)
export function moduleInstallation(parent,o,g,site,fitRig,resources){
 const work=group(parent),data=preview(g,o,site)
 const {plan,first,frames}=data,qty=plan.count-first
 work.name='Nachrüstung · Modulmontage'
 const id=plan.layout[first].site
 const known=g.built.slice(),survey=frameBox(frames.filter((_,i)=>(plan.layout[i].site??plan.id)===id)),area=new T.Box3()
 const rigs=Array.from({length:qty},(_,j)=>{
  const item=assembly(work,data,first+j,known,resources)
  area.union(item.area)
  return item
 })
 let detail,closeTurn,closeRise,focusHook
 if(id==='pitch'){
  // The installation rig can be created long after the delivery scene.
  site?.roofWork?.rebuild()
  const f=frames[first]
  const anchor=V(...roofHookPoints(f.hooks)[0]).applyQuaternion(f.hooks.quaternion).add(f.place)
  const aim=anchor.addScaledVector(f.normal,.148).add(V(0,.134,0).applyQuaternion(f.Q))
  detail=cube(aim,.33,.33,.32)
  // Fit each candidate to the actual viewport before checking occlusion.
  // Cache it through the tile lift, even when the working box later widens.
  const turn=d=>T.MathUtils.radToDeg(Math.atan2(d.x,d.z))
  const rise=d=>d.y/Math.hypot(d.x,d.z)
  let lastX,lastY
  focusHook=(tx,ty)=>{
   if(closeTurn!=null&&tx===lastX&&ty===lastY)return
   const dir=hookView(f.normal,aim,site?.props,d=>fitRig(detail,turn(d),rise(d)).distance(tx,ty))
   closeTurn=turn(dir);closeRise=rise(dir);lastX=tx;lastY=ty
  }
 }
 // A string-inverter expansion can also change the previous branch ends.
 const restored=site?.oldStrings&&group(work)
 if(restored)for(let i=0;i<first;i++)
  drawCable(restored,data.loom.run(i),i,{plan,wx:data.wx})
 const outlet=site?.outlet||V(1.11,1.09,.25),cut=group(work,...outlet.toArray())
 const lever=group(cut,0,0,.061)
 soft(cut,0,0,.017,.19,.218,.048,iron)
 soft(cut,0,0,.042,.125,.158,.019,rubber)
 soft(lever,0,0,.029,.084,.047,.085,0xd95623)
 const lights=site?.retrofitUnit&&indicatorLights([site.retrofitUnit],resources)
 const status=mat(0x87f2be,{emissive:0x23a86f})
 resources.push(status)
 soft(cut,0,.093,.044,.084,.011,.006,status)
 const rising=['garden','flat','pitch','park'].includes(id)
 const release=id==='pitch'?.82:1.04
 const viewTurn=rising?14:11
 function pose(order,t,tx,ty){
  const off=order.phase==='isolate',place=order.phase==='place',connect=order.phase==='connect'
  const test=order.phase==='test',current=Math.min(order.connected||0,qty-1)
  cut.visible=off||test
  const power=off?1-step(t,.22,.71):test?step(t,.11,.44):0
  lights?.set(power)
  lever.rotation.x=.71-power*1.42
  status.emissiveIntensity=power;status.color.setHex(power>.5?0x87f2be:0x27463b)
  if(restored){
   site.oldStrings.visible=!connect&&!test
   restored.visible=!site.oldStrings.visible
  }
  // All supports seat first. Each module then descends, is clamped, and
  // releases its lifting bar just as the next module approaches.
  const intro=detail?hookIntro/placementDuration(qty,id):0
  const hook=off?0:place&&intro?T.MathUtils.clamp(t/intro,0,1):1
  for(const join of data.joins)join.set(hook>0)
  const u=(t-intro)/(1-intro)
  const duration=.68/(1+.66*(qty-1))
  for(const [j,item] of rigs.entries()){
   const start=.12*j/Math.max(1,qty-1)
   item.pose(off?0:place?step(u,start,start+.115):1,place?(u-.25)/duration-.66*j:1,hook)
   if(test)item.show(1,true,t)
   else if(connect&&j<current)item.show(1,true,1)
   else item.show(connect&&j===current?step(t,.035,.905):0,false,t)
  }
  if(off)return fitRig(cube(outlet,.286,.247,.194),12,.13)
  if(place&&detail&&u<.12){
   focusHook(tx,ty)
   const k=step(t,.91*intro,intro+.12*(1-intro)),box=detail.clone()
   box.min.lerp(area.min,k);box.max.lerp(area.max,k)
   return fitRig(box,T.MathUtils.lerp(closeTurn,qty>1?6:viewTurn+10,k),T.MathUtils.lerp(closeRise,release,k))
  }
  if(place)return fitRig(area,qty>1?6:viewTurn+10,rising?release:.33)
  if(connect)return fitRig(rigs[current].path,viewTurn,rising?.79:.25)
  return fitRig(survey,viewTurn,rising?1.39:.29)
 }
 return {work,pose,panels:data,dispose(){
  for(const join of data.joins)join.dispose()
  lights?.restore()
 }}
}
