import test from 'node:test'
import assert from 'node:assert/strict'
import {glass,panelOcclusion} from '../src/panel-shade.js'
import {config,defaultPlan} from '../src/rules.js'
import {regular} from '../src/layout.js'
import {dayModel,simulate,laboratoryIrradiation} from '../src/energy.js'
import {dayShadows} from '../web-trial-20261225/day-shadows.js'
import {liveMeter,newOperation} from '../src/operation.js'
import {fromGame,normalize} from '../src/lab-project.js'
import {energyPanels,estimatedRows,spatialPlan} from '../src/lab-spatial.js'
import {conditions} from '../src/lab-view.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}

const rad=x=>x*Math.PI/180
const near=(x,y,tol=1e-8)=>assert.ok(Math.abs(x-y)<tol,x+' ≠ '+y)
const pane=(x,y,z,tilt=30,yaw=0,w=1.96,h=1.134)=>glass({x,y,z,w,h,yaw},rad(tilt))
function garden(gap=.1){
 const plan={...defaultPlan('garden'),model:'joly',width:5,depth:8,city:'munich',azimuth:0,tilt:30,count:4}
 plan.layout=regular(plan,2)
 for(let i=0;i<4;i++)plan.layout[i].v+=(i<2?.5:-.5)*(gap-.1)
 return {plan,dev:'solix4',loc:0,cables:[1,2,3,4],built:plan.layout.map(({model})=>({model,shade:0}))}
}

test('finite rows agree with the analytic profile-angle solution, including a sub-cell sliver',()=>{
 const receiver=pane(0,0,0),height=1.134
 for(const altitude of [7,20,45,65]){
  const a=rad(altitude),pitchAtEdge=height*Math.sin(a+rad(30))/Math.sin(a)
  for(const pitch of [1.08,1.58,pitchAtEdge*.9999,pitchAtEdge*1.01]){
   const front=pane(0,0,pitch)
   const shade=panelOcclusion(receiver,[receiver,front])
   near(shade(0,Math.sin(a),Math.cos(a)),Math.max(0,1-pitch/pitchAtEdge))
   assert.equal(panelOcclusion(front,[front,receiver]),null)
  }
 }
 assert.equal(panelOcclusion(receiver,[receiver,pane(2,0,0)]),null)
 assert.equal(panelOcclusion(pane(0,0,0,0),[pane(0,0,1.5,0)]),null)
})

test('intersecting glass shadows, back faces, partial transmission and overlapping obstacles count once',()=>{
 const target=pane(0,0,0,0,0,2,2)
 const left=pane(-.5,1,0,0,0,1,2),middle=pane(0,2,0,0,0,1,2)
 const cast=panelOcclusion(target,[left,middle,left])
 near(cast(0,1,0),.75)
 near(cast(0,1,0,[1,1,1,1],2,2),.75)
 near(cast(0,1,0,[0,0,1,1],2,2),.25)
 near(cast(0,1,0,[.4,.4,1,1],2,2),.45)
 near(cast(0,-1,0),0)
 const crossing=panelOcclusion(target,[pane(0,0,0,60,0,2,2)])
 near(crossing(0,1,0),.25)
 const rotated=panelOcclusion(target,[pane(0,1,0,0,45,2,2)])
 near(rotated(0,1,0),2*(Math.SQRT2-1))
 const blocked=panelOcclusion(pane(0,0,0,80),[pane(0,0,1,80)])
 near(blocked(0,.1,-Math.sqrt(.99)),0)
})

test('parallel fast path and general clipping agree for unequal multi-row arrays',()=>{
 const target=pane(0,0,0)
 const panes=Array.from({length:39},(_,i)=>pane((i%5-2)*1.99,0,1.07*(1+Math.floor(i/5)),30,0,i%3?1.96:1.762))
 const cast=panelOcclusion(target,panes)
 for(let i=-16;i<=16;i++)for(let j=1;j<=9;j++){
  const x=i/5, y=j/10, norm=Math.hypot(x,y,1)
  near(cast(x/norm,y/norm,1/norm),cast(x/norm,y/norm,1/norm,[1],1,1))
 }
})

test('a completely covered pane keeps sky and reflected light, including a purely diffuse measured sky',()=>{
 const receiver={wp:500,surface:{x:0,y:.5,z:0,w:1.96,h:1.134,yaw:0}}
 const screen={tilt:0,surface:{x:0,y:2,z:0,w:100,h:100,yaw:0}}
 const base={panels:[receiver],city:'munich',tilt:30,weather:'clear'}
 const masked={...base,occludingPanels:[screen]}
 const a=dayModel(masked,5).at(780),b=dayModel(base,5).at(780)
 near(a.shade[0],1)
 assert.ok(a.panels[0]>0&&a.panels[0]<b.panels[0])
 const cloud=Array(18).fill(180)
 const observations=Array(365).fill({doy:165,profiles:[[cloud,cloud]],air:Array(18).fill(16),utcOffset:2})
 const profile=c=>laboratoryIrradiation({...c,observations})[5][14].byPanel[0]
 const bare=profile(base)
 assert.ok(bare[156]>0)
 assert.deepEqual(profile(masked),bare)
})

test('2×2 south-facing Jolywood array shades only the rear row, shifts sides and clears with spacing',()=>{
 const c=config(garden()),day=dayModel(c,11),summer=dayModel(c,5)
 const morning=day.at(540),noon=day.at(735),afternoon=day.at(900)
 assert.ok(morning.shade[0]<morning.shade[1]&&afternoon.shade[0]>afternoon.shade[1])
 assert.deepEqual(noon.shade.slice(2),[0,0])
 const [back,,front]=c.panels.map(p=>p.surface)
 const incidence=noon.up*Math.cos(rad(30))+noon.south*Math.sin(rad(30))
 // Independent profile-angle and horizontal-overlap solution, allowing
 // less than 0.1 percentage points for interpolation between samples.
 const dx=(front.z-back.z)*Math.sin(rad(30))*noon.west/incidence
 const span=c.panels.slice(2).reduce((s,p)=>s+Math.max(0,1-Math.abs(p.surface.x-back.x-dx)/back.w),0)
 near(noon.shade[0],span*(1-(front.z-back.z)*noon.up/(back.h*incidence)),.001)
 assert.ok(noon.panels[0]>0&&noon.panels[0]<noon.panels[2])
 assert.ok(summer.at(795).shade[0]<noon.shade[0])
 assert.deepEqual(day.at(0).shade,[0,0,0,0])
 const wider=config(garden(.6)),wide=config(garden(4.1))
 assert.equal(dayModel(wider,5).at(795).shade[0],0)
 assert.ok(dayModel(wider,11).at(735).shade[0]<noon.shade[0])
 const report=simulate(c),unblocked=simulate({...c,occludingPanels:[]})
 assert.ok(report.year.pv<simulate(wider).year.pv)
 assert.deepEqual(simulate(wide),unblocked)
 for(const [m,month] of report.months.entries()){
  const kWh=dayModel(c,m).energy(0,1440).panels.reduce((s,n)=>s+n,0)
  near(kWh*month.days,month.pv+month.clipped)
 }
 const turned={...c,azimuth:90,panels:c.panels.map(p=>({...p,azimuth:90}))}
 assert.notDeepEqual(dayModel(turned,11).at(735).shade,noon.shade)
})

test('low sun never interpolates a direct shadow into diffuse-only dawn or dusk',()=>{
 for(const azimuth of [0,45,-45]){
  const g=garden()
  g.plan.azimuth=azimuth
  const c=config(g),day=dayModel(c,11),bare=dayModel({...c,occludingPanels:[]},11)
  const panes=c.panels.map(p=>glass(p.surface,rad(c.tilt)))
  const cast=panes.slice(0,2).map(p=>panelOcclusion(p,panes))
  const cos=Math.cos(rad(azimuth)),sin=Math.sin(rad(azimuth))
  for(const t of [509,510,510.5,511,512,514,943,945,946,946.5,947]){
   const state=day.at(t),uncovered=bare.at(t)
   if(state.up<.06){
    assert.deepEqual(state.shade,[0,0,0,0])
    assert.deepEqual(state.panels,uncovered.panels)
    near(state.ac,uncovered.ac)
   }else{
    const x=state.west*cos-state.south*sin,z=state.south*cos+state.west*sin
    for(const [j,project] of cast.entries())near(state.shade[j],project(x,state.up,z),.002)
   }
  }
  assert.ok(day.at(511).shade[1]>.8||day.at(946).shade[0]>.8)
  assert.ok(day.at(514).panels[1]<bare.at(514).panels[1]||day.at(943).panels[0]<bare.at(943).panels[0])
 }
})

test('live game, reference pair and three study lanes share the actual layout and cached profile',()=>{
 const g=garden(),c=config(g),day=dayModel(c,11),ref=c.panels[0]
 const pair=dayModel({...c,panels:[ref,{...ref,wp:480}],occludingPanels:c.panels.slice(1)},11)
 for(const t of [540,735,900]){
  const a=day.at(t),b=pair.at(t)
  near(a.shade[0],b.shade[0]);near(a.panels[0],b.panels[0])
  near(b.panels[1],b.panels[0]*480/500)
 }
 const s={...newOperation(c),month:11,autoEvents:false},meter=liveMeter(c,s)
 const measuredDay=dayModel(c,s.month,s.date)
 meter.advance(735)
 near(meter.read().sample.shade[0],measuredDay.at(735).shade[0])
 near(s.ac,measuredDay.energy(0,735).ac)
 meter.advance(705)
 near(s.ac,measuredDay.energy(0,1440).ac)
 const p=fromGame(g,c,catalog),live=createLiveCompare(p,catalog)
 for(const lane of live.lanes){
  assert.equal(lane.error,'')
  assert.deepEqual(energyPanels(lane.p).map(v=>v.surface),c.panels.map(v=>v.surface))
  const field=lane.run.field
  assert.ok(field[0]<field[2]&&field[1]<field[3])
  assert.deepEqual(field,live.lanes[0].run.field)
 }
 const old=structuredClone(p)
 for(const a of old.panels)delete a.surface
 assert.ok(energyPanels(old).every(a=>a.surface))
 assert.ok(dayModel({...c,panels:energyPanels(old)},11).at(735).shade[0]>.58)
})

test('only known rack sites without a survey use and disclose estimated 3D positions',()=>{
 const g=garden(),p=fromGame(g,config(g),catalog)
 assert.equal(estimatedRows(p),false)
 delete p.spatial
 for(const panel of p.panels)delete panel.surface
 const before=structuredClone(p)
 for(const site of ['garden','flat']){
  const project={...p,site},drawn=spatialPlan(project).panels
  const modules=energyPanels(project)
  assert.equal(estimatedRows(project),true)
  assert.match(conditions({p:project}),/Modulpositionen geschätzt/)
  for(const [i,b] of modules.entries()){
   near(b.surface.x,drawn[i].x)
   near(b.surface.z,drawn[i].z+.015*Math.sin(rad(project.tilt)))
  }
  assert.ok(dayModel({...project,panels:modules},11).at(735).shade[0]>.4)
 }
 assert.deepEqual(p,before)
 delete p.site
 const unspecified=normalize(p,catalog)
 assert.equal(estimatedRows(unspecified),false)
 assert.ok(energyPanels(unspecified).every(b=>!b.surface))
 assert.doesNotMatch(conditions({p:unspecified}),/Modulpositionen geschätzt/)
})

test('2D plot masks land on the receiver glass and ground along the moving sun ray',()=>{
 const g=garden(),step=dayModel(config(g),11),pad=.044
 const V=(x,y,z)=>({x,y,z})
 const paths=[]
 const ctx={save(){},restore(){},clip(){},fill(){},beginPath(){paths.length=0},closePath(){},
  moveTo(...p){paths.push([p])},lineTo(...p){paths.at(-1).push(p)}}
 for(const cursor of [540,735,900,0]){
  g.sunview={month:11,from:0,cursor}
  const sun=step.at(cursor),scene=dayShadows(ctx,g,{origin:{y:pad}},V,v=>[v.x,v.y,v.z])
  const target=scene.panes[0]
  scene.ground((x,z)=>V(x,pad,z))
  if(!cursor){assert.equal(paths.length,0);continue}
  for(const [i,poly] of paths.entries())for(const [j,[x,y,z]] of poly.entries()){
   const [u,h,v]=scene.panes[i].corners[j]
   near(y,pad);near(x,u-(h-pad)*sun.west/sun.up);near(z,v-(h-pad)*sun.south/sun.up)
  }
  scene.paint(target)
  let twiceArea=0
  for(const poly of paths)for(const [i,[x,y,z]] of poly.entries()){
   const [u,h,v]=poly[(i+1)%poly.length]
   near((y-target.y)*Math.cos(rad(30))+(z-target.z)*Math.sin(rad(30)),0)
   twiceArea+=x*h-y*u
  }
  near(Math.abs(twiceArea)/(2*target.w*target.h*Math.sin(rad(30))),sun.shade[0],.001)
  paths.length=0
 }
})
