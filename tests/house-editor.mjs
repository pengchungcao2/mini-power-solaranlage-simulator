import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config,ready} from '../src/rules.js'
import {regular,problems,footprint} from '../src/layout.js'
import {HOUSE_TYPES,setHouse,houseRoof,houseSizeRange} from '../src/house-types.js'
import {shellMetrics} from '../src/surfaces.js'
import {houseEditor,shapeNotice,copyShape,resetShape,updateShape,changeShape,canUndoShape,undoShape} from '../src/house-editor.js'
import {editHouse,houseDesignIssue,resetHouseDesign} from '../src/house-design.js'
import {roomOf} from '../src/room-plan.js'
import {sceneryFaces,objectAnchor,objectIssue,refreshObjects,zoneSize,newObject,exclusionArea,dimensions,blockingProp,fixtureProfile} from '../src/parcel.js'
import {occluders} from '../src/shadows.js'
import {makeAtelierUI} from '../src/atelier-ui.js'
import {studio} from '../src/studio.js'
import {MOUNTS} from '../src/mounts.js'

const start=(id,type='family')=>setHouse(defaultPlan(id),type)
test('A two-storey home rejects a trapped bed and undoes valid dimensions and orientation without rounding drift',()=>{
 const p={...start('pitch'),houseWidth:14.40,houseDepth:10,azimuth:0}
 const d=resetHouseDesign(p,'empty')
 function add(level,op){
  const result=editHouse(d,level,op)
  assert.ok(result.ok,result.reason)
  return result.id
 }
 const wall=add(0,{kind:'wall',x1:-460,z1:-480,x2:-460,z2:480})
 add(0,{kind:'door',wall,offset:670,width:100})
 add(0,{kind:'item',type:'bed',x:-580,z:0})
 add(1,{kind:'wall',x1:-700,z1:0,x2:700,z2:0})
 add(1,{kind:'item',type:'washer',x:0,z:100,program:true,from:440,to:550,watts:735})
 const room=roomOf(d.home[0],d).id,roof=sceneryFaces(p).roof
 p.scenery=['chimney','skylight','zone'].map((kind,i)=>objectAnchor(p,roof,{kind,scale:1,...[{w:.57,d:1.78},{w:2.17,d:.69},{w:1.68,d:.94}][i]},[-5.45,5.2,0][i],i===2?2:.5))
 p.layout=regular(p)
 const original=structuredClone(p)
 assert.match(changeShape(p,'houseWidth',9.90),/Grundriss/)
 assert.match(changeShape(p,'reset'),/Grundriss/)
 assert.deepEqual(p,original)
 assert.ok(!canUndoShape(p))
 for(const [key,value] of [['houseWidth',13.5],['houseDepth',9.4],['tilt',40]]){
  assert.equal(changeShape(p,key,value),'')
  assert.equal(houseDesignIssue(p),'')
  assert.equal(roomOf(p.houseDesign.home[0],p.houseDesign).id,room)
  assert.ok(p.houseDesign.home.some(a=>a.level===1&&a.watts===735&&a.from===440&&a.to===550))
  assert.deepEqual(p.scenery.map(o=>[o.w,o.d]),[[.57,1.78],[2.17,.69],[1.68,.94]])
 }
 for(const angle of [5,35,59,90])assert.equal(changeShape(p,'azimuth',angle,false,1),'')
 assert.ok(undoShape(p));assert.equal(p.azimuth,0)
 assert.equal(canUndoShape(structuredClone(p)),false)
 for(let i=0;i<3;i++)assert.ok(undoShape(p))
 assert.deepEqual(p,original)
 assert.ok(!canUndoShape(p))
})
test('A shorter roof retains the chosen slope. A large exclusion is never silently cropped or restored over newer edits',()=>{
 const p={...start('pitch'),houseDepth:14},f=sceneryFaces(p).roof
 const mark=objectAnchor(p,f,{kind:'zone',w:1.04,d:1},0,f.height/2-1.6)
 p.scenery=[mark]
 assert.equal(changeShape(p,'houseDepth',8),'')
 assert.equal(p.scenery[0].face,'roof')
 assert.ok(exclusionArea(p,p.scenery[0]))
 assert.equal(objectIssue(p,p.scenery[0]),'')
 assert.ok(undoShape(p));assert.deepEqual(p.scenery,[mark])
 p.scenery=[objectAnchor(p,f,{kind:'zone',w:1.04,d:7},0,0)]
 const large=structuredClone(p)
 assert.match(changeShape(p,'houseDepth',8),/Sperrfläche/)
 assert.deepEqual(p,large)
 assert.equal(changeShape(p,'azimuth',88),'')
 p.scenery[0].w=1.44
 assert.equal(undoShape(p),false)
 assert.equal(p.scenery[0].w,1.44)
})
test('house settings and roof exclusions precede module selection and do not claim empty module positions',()=>{
 const plan={...start('pitch'),flow:1,scenery:[]},g={phase:'plan',plan}
 plan.layout=regular(plan)
 const original=structuredClone(plan.layout)
 const B=(id,label)=>'<button data-do="'+id+'">'+label+'</button>',blank=()=>''
 const shared={B,go:B,ico:blank,badge:blank,H:x=>x,list:blank,actionRow:a=>a.join(''),mount:p=>MOUNTS[p.id],select:blank,input:blank,toolbar:blank,ongoing:blank}
 const wizard=studio(shared)
 const before=wizard.plan(g)
 assert.match(before,/class="houseEditor" open/)
 assert.match(before,/data-do="houseEdit"/)
 assert.match(before,/data-do="specs"/)
 const A={grounds:sceneryFaces(plan),allowsObject:()=>true,plotIssue:()=>'',
  get activeFace(){return this.grounds[plan.scenery[g.objectIndex]?.face]},
  shiftObject(u,v){plan.scenery[g.objectIndex]=objectAnchor(plan,this.activeFace,plan.scenery[g.objectIndex],u,v)}}
 const editor=makeAtelierUI({...shared,w:{atelier:A,follow:blank},current:()=>g,phase:ph=>{g.phase=ph},
  closeMenu:blank,checkpoint:blank,tell:assert.fail})
 editor.controls('houseEdit')
 assert.equal(g.phase,'scenery')
 for(const kind of ['chimney','skylight','zone']){
  assert.match(editor.plotCard(g),new RegExp('addProp:'+kind))
  editor.controls('addProp',kind)
  assert.equal(plan.scenery.at(-1).kind,kind)
  if(kind==='zone')break
  for(const [fixture,n] of [['w',.51],['d',1.73]]){
   assert.match(editor.plotCard(g),new RegExp('data-fixture="'+fixture+'"'))
   assert.doesNotMatch(editor.plotCard(g),/data-ui="scale"/)
   const before=dimensions(plan.scenery[0])
   editor.change({dataset:{fixture},value:n+'',valueAsNumber:n,checkValidity:()=>true})
   const {w,h,t}=dimensions(plan.scenery[0])
   assert.deepEqual([w,h,t],fixture==='w'?[n,before.h,before.t]:[before.w,n,before.t])
  }
  assert.ok(occluders(plan).length)
  editor.controls('deleteProp')
  assert.equal(plan.scenery.length,0)
 }
 assert.match(editor.plotCard(g),/data-zone="w"/)
 for(const [zone,n] of [['w',1.25],['d',1.31]])editor.change({dataset:{zone},value:n+'',valueAsNumber:n,checkValidity:()=>true})
 assert.deepEqual([plan.scenery[0].w,plan.scenery[0].d],[1.25,1.31])
 assert.match(problems(plan).msg,/Sperrfläche/)
 assert.equal(occluders(plan).length,0)
 editor.controls('finishPlot')
 assert.equal(g.phase,'plan');assert.equal(g.specs,true)
 assert.match(wizard.plan(g),/data-do="launch"/)
 assert.notDeepEqual(plan.layout,original)
 assert.equal(ready(plan),true)
 const game={plan,built:plan.layout.map(({model})=>({model,shade:0})),dev:'hms4',cables:[1,2,3,4]}
 assert.deepEqual(config(game),config({...game,plan:{...plan,scenery:[]}}))
})
test('roof fixtures keep old scale-only measurements, independent axes and roof-plane clearances',()=>{
 for(const kind of ['skylight','chimney']){
  const p={...start('pitch'),tilt:40},roof=sceneryFaces(p).roof
  const old=objectAnchor(p,roof,{kind,scale:1.25,variant:0},0,0)
  const {w,h,t}=dimensions(old)
  assert.deepEqual([w,h,t],kind==='skylight'?[1.5,2,.275]:[1.25,1.5,2.25])
  assert.deepEqual(fixtureProfile(old,.72),{x:1,z:1,shaft:1,flue:1})
  const wide={...old,w:2.6},long={...old,d:2.6}
  assert.equal(dimensions(wide).h,h)
  assert.equal(dimensions(long).w,w)
  const footprint={u:.1,h:.1}
  for(const [a,b] of [[wide,long],[long,wide]]){
   const slot=exclusionArea(p,a)
   slot[a.w?'u':'v']+=1.23
   assert.equal(blockingProp(p,slot,footprint,[a]),a)
   assert.equal(blockingProp(p,slot,footprint,[b]),undefined)
  }
  const custom={...wide,d:.53}
  p.scenery=[custom]
  assert.equal(objectIssue(p,custom),'')
  assert.deepEqual(dimensions(JSON.parse(JSON.stringify(custom))),{w:2.6,h:.53,t,u:2.6,v:.53})
  assert.equal(objectIssue(p,{...custom,d:.29},null,0).length>0,true)
  assert.match(objectIssue(p,{...custom,w:5.01},null,0),/Maße/)
  const rear=newObject(p,kind,null,custom,'rearRoof',0)
  assert.deepEqual([rear.face,rear.w,rear.d,dimensions(rear).t],['rearRoof',2.6,.53,t])
  const turn=dimensions({...custom,yaw:90})
  assert.ok(Math.abs(turn.u-.53)<1e-8&&Math.abs(turn.v-2.6)<1e-8)
 }
})
test('custom exclusion dimensions survive roof changes and also protect the front wall and garden',()=>{
 for(const [site,face] of [['pitch','roof'],['flat','roof'],['wall','wall'],['garden','ground']]){
  const p={...start(site),count:1,width:7.8}
  const initial=regular(p)
  p.layout=initial
  const f=sceneryFaces(p)[face]
  const v=face==='wall'?shellMetrics(p).wallY+p.depth/2-f.origin.y:face==='ground'?f.origin.z-(1.75+p.depth*.5):0
  p.scenery=[objectAnchor(p,f,{kind:'zone',w:1.75,d:1.46,variant:0},0,v)]
  assert.match(objectIssue(p,p.scenery[0],footprint),/Modul/,site)
  assert.equal(ready(p),false)
  p.layout=regular(p)
  assert.equal(ready(p),true,site)
  const saved=JSON.parse(JSON.stringify(p))
  assert.equal(ready(saved),true)
  updateShape(saved,'houseWidth',14.25)
  refreshObjects(saved)
  assert.deepEqual([saved.scenery[0].w,saved.scenery[0].d],[1.75,1.46])
  assert.equal(occluders(saved).length,0)
  if(face==='roof'){
   const huge=zoneSize(f)
   p.scenery=[objectAnchor(p,f,{kind:'zone',...huge},0,0)]
   p.layout=regular(p)
   assert.equal(ready(p),false)
  }
 }
})
test('a reservation stays on the fence or balcony support and cannot shade the panel',()=>{
 for(const [id,face,type] of [['balcony','rail','apartment'],['fence','fence','family']]){
  const p={...start(id,type),count:1,scenery:[]}
  p.layout=regular(p)
  const mark=newObject(p,'zone',null)
  assert.equal(mark.face,face)
  assert.ok(Math.abs(exclusionArea(p,mark).u)<.001)
  p.scenery.push(mark)
  assert.equal(ready(p),false)
  // A 10 cm strip leaves 1.97 m per side on a 4.04 m railing.
  mark.w=.10
  p.layout=regular(p)
  assert.equal(ready(p),true)
  assert.equal(occluders(p).length,0)
 }
})
test('A measured shape changes the building and diagram, independently of the edited PV field',()=>{
 const p=start('pitch')
 p.layout=regular(p);p.layout[0].u+=.05
 const before=structuredClone(p)
 updateShape(p,'houseWidth',11.52);updateShape(p,'houseDepth',9.38);updateShape(p,'houseHeight',6.25)
 updateShape(p,'tilt',35)
 const {bw,extent,dh,al}=shellMetrics(p)
 assert.deepEqual([bw,extent,dh],[11.52,9.38,6.25])
 assert.ok(Math.abs(al*180/Math.PI-35)<1e-8)
 for(const key of ['layout','width','depth','count','rate','model'])assert.deepEqual(p[key],before[key])
 const ui=houseEditor(p,true)
 assert.match(ui,/11,52 × 9,38 m/);assert.match(ui,/108,06 m²/)
 const garden=start('garden');copyShape(garden,p)
 assert.equal(houseRoof(garden).pitch,35)
 updateShape(garden,'houseRoof','flat')
 assert.equal(shellMetrics(garden).flat,true)
 updateShape(garden,'houseRoof','pitch');updateShape(garden,'housePitch',37)
 assert.equal(houseRoof(garden).pitch,37)
 assert.equal(garden.tilt,defaultPlan('garden').tilt)
 assert.deepEqual([garden.houseWidth,garden.houseDepth,garden.houseHeight],[11.52,9.38,6.25])
 const roof=start('pitch');copyShape(roof,garden)
 assert.equal(roof.tilt,35);assert.match(shapeNotice(roof),/37° → 35°/)
 assert.equal(roof.housePitch,37)
})
test('Larger work areas are indicated and narrowing them restores the measured dimensions',()=>{
 const p=start('wall')
 updateShape(p,'houseWidth',9.33);updateShape(p,'houseHeight',6.1)
 const actual=structuredClone(p)
 p.width=12;p.depth=5
 assert.match(shapeNotice(p),/Breite 9,33 → 13,00 m/)
 assert.match(shapeNotice(p),/Traufhöhe 6,10 → 7,92 m/)
 assert.deepEqual([shellMetrics(p).bw,shellMetrics(p).dh],[13,7.92])
 p.width=actual.width;p.depth=actual.depth
 assert.equal(shapeNotice(p),'')
 assert.deepEqual(p,actual)
})
test('All four homes retain site-specific roof rules and reset without changing the frontage finish',()=>{
 for(const h of HOUSE_TYPES){
  const p=start(h.site,h.id),base=shellMetrics(p)
  const ranges=houseSizeRange(p)
  updateShape(p,'houseWidth',ranges.width.max)
  updateShape(p,'houseDepth',ranges.depth.max)
  p.facade='holz'
  assert.equal(shellMetrics(p).bw,ranges.width.max)
  assert.equal(shellMetrics(p).extent,ranges.depth.max)
  assert.doesNotMatch(houseEditor(p,false),/NaN|undefined/)
  if(h.id==='apartment'||h.id==='bungalow'){
   updateShape(p,'houseRoof','pitch')
   assert.equal(houseRoof(p).roof,'flat')
   assert.doesNotMatch(houseEditor(p,true),/data-param="houseRoof"/)
  }
  resetShape(p);assert.deepEqual(shellMetrics(p),base);assert.equal(p.facade,'holz')
 }
})
