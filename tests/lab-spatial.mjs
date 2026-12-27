import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {defaultPlan,config,mod} from '../src/rules.js'
import {setHouse,houseAt} from '../src/house-types.js'
import {shellMetrics} from '../src/surfaces.js'
import {defaultLab,fromGame,normalize,version} from '../src/lab-project.js'
import {normalizeSpatial,spatialFromGame,spatialPlan,energyPanels} from '../src/lab-spatial.js'
import {projectFor} from '../src/lab-variation.js'
import {Vector3,Euler} from 'three'

const restore=p=>normalize(JSON.parse(JSON.stringify(p)),catalog)
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-6,x+' vs '+y)
const rad=a=>a*Math.PI/180
function game(id,dev='hiAC'){
 const plan=setHouse(defaultPlan(id),houseAt(id))
 plan.flow=true
 return {plan,dev,loc:0,ac:true,cables:Array.from({length:plan.count},(_,i)=>i+1),
  built:Array.from({length:plan.count},()=>({model:plan.model}))}
}
function transfer(g){return fromGame(g,config(g),catalog)}
test('Each installed Web site retains authentic panel centres, mounting frame and cable terminals without requiring shadows',()=>{
 for(const site of ['balcony','pitch','flat','wall','garden','fence']){
  const g=game(site),p=transfer(g),s=spatialPlan(p),wx=shellMetrics(g.plan)
  // No tree or building is required for one panel to shade another. The
  // saved glass coordinates must survive transfer even on an empty lot.
  assert.deepEqual(p.panels.map(b=>b.surface),config(g).panels.map(b=>b.surface))
  assert.equal(p.scenery?.length||0,0)
  assert.equal(s.approximate,false)
  assert.deepEqual(s,p.spatial)
  assert.deepEqual(restore(p),p)
  assert.equal(s.site,site)
  assert.equal(s.house.type,g.plan.houseType)
  assert.equal(s.house.floors,wx.floors)
  assert.equal(s.house.height,wx.dh)
  assert.equal(s.panels.length,g.built.length)
  assert.equal(s.wires.length,s.panels.length+1)
  assert.deepEqual(s.wires.at(-1).points.at(-1),s.outlet)
  for(const [i,b] of s.panels.entries()){
   assert.equal(b.wp,p.panels[i].wp)
   if(site==='pitch')near(b.y,wx.dh+(.5-b.z)*Math.tan(wx.al)+.148/Math.cos(wx.al))
   if(site==='flat')near(b.y,wx.flatY+.05+(b.h*Math.sin(rad(b.tilt))+.03*Math.cos(rad(b.tilt)))/2)
   if(site==='balcony')assert.ok(b.z>s.house.deckDepth&&b.y>s.house.deckY)
   if(site==='wall')assert.ok(b.z>0&&b.y<s.house.height)
   if(site==='fence')assert.ok(b.z>12&&s.fences.some(f=>f.z===12))
  }
 }
})
test('One hand-placed retrofit keeps mixed panel sizes, azimuth, DC and AC bends, separate battery and five explicit objects',()=>{
 const g=game('garden')
 Object.assign(g.plan,{tilt:32,azimuth:-50,houseHeight:6.37,facade:'holz',street:false,
  layout:[{model:'joly',u:-1.25,v:.1,yaw:25},{model:'aiko',u:1.28,v:-.4,yaw:-90}],
  scenery:['tree','pine','house','chimney','skylight'].map((kind,i)=>({kind,variant:i,x:i-3,y:i>2?6.5:0,z:i>2?-4:7,
   face:i>2?'roof':'ground',scale:1,yaw:0,private:'skip-me'}))})
 Object.assign(g,{loc:3,custom:{face:'ground',x:3,y:0,z:1.1,yaw:40},built:[{model:'joly'},{model:'aiko'}],
  cables:[2,1],bends:[[{face:'ground',x:-2.3,y:0,z:1.25}]],acBends:[{face:'wall',x:1.4,y:.85,z:0}],
  account:'skip-me',camera:{url:'skip-me'}})
 Object.assign(g.plan.scenery[3],{w:.47,d:1.93})
 Object.assign(g.plan.scenery[4],{w:2.15,d:.69})
 const original=structuredClone(g),p=transfer(g),s=spatialPlan(p)
 assert.equal(JSON.stringify(s).includes('skip-me'),false)
 assert.deepEqual(g,original)
 assert.equal(s.house.height,6.37);assert.equal(s.house.facade,'holz')
 assert.equal(s.azimuth,-50)
 assert.deepEqual(s.panels.map(m=>[m.x,m.z,m.w,m.yaw]),[[-1.25,3.55,1.96,25],[1.28,4.05,1.762,-90]])
 assert.deepEqual(s.objects.map(o=>o.kind),['tree','fir','house','chimney','skylight'])
 assert.deepEqual(s.objects.slice(-2).map(o=>[o.w,o.d,o.h]),[[.47,1.93,1.8],[2.15,.69,.22]])
 assert.equal(s.fences.length,0)
 assert.equal(s.battery.x,3);assert.equal(s.battery.z,1.1);assert.equal(s.device.yaw,40)
 assert.ok(s.device.y>s.battery.y+s.battery.h)
 assert.ok(s.wires[0].points.some(pt=>pt.x===-2.3&&pt.z===1.25))
 assert.ok(s.wires.at(-1).points.some(pt=>pt.x===1.4&&pt.y===.85))
 assert.deepEqual(restore(p),p)
 const a=spatialPlan(p),b=spatialPlan(p),c=spatialPlan(p)
 a.device.x=0;a.panels[0].yaw=0;a.wires[0].points[0].z=0;a.objects.pop()
 assert.deepEqual(b,c);assert.deepEqual(c,p.spatial)
})
test('Forty modules preserve four strings including 36 inter-panel runs and four inverter terminals',()=>{
 const g=game('pitch','hit20b')
 Object.assign(g.plan,{width:14,depth:12,count:40})
 setHouse(g.plan,'duplex')
 Object.assign(g,{loc:3,custom:{face:'wall',x:3,y:1.55,z:0},built:Array.from({length:40},()=>({model:'joly'})),
  cables:Array.from({length:40},(_,i)=>1+Math.floor(i/10))})
 const p=transfer(g),s=spatialPlan(p)
 assert.equal(s.panels.length,40)
 assert.equal(s.wires.length,41)
 const dc=s.wires.filter(w=>w.kind==='dc')
 assert.deepEqual(dc.filter(w=>w.toPanel===undefined).map(w=>w.index),[9,19,29,39])
 for(const w of dc.filter(w=>w.toPanel!==undefined))assert.deepEqual(w.points.at(-1),dc[w.toPanel].points[0])
 assert.deepEqual(restore(p).spatial,s)
 const subset=spatialPlan({...p,panels:p.panels.slice(0,7)})
 assert.equal(subset.panels.length,7)
 assert.deepEqual(subset.house,s.house)
 assert.ok(subset.wires.every(w=>w.index<7&&(w.toPanel===undefined||w.toPanel<7)))
 assert.equal(p.spatial.panels.length,40)
})
test('Indoor Web storage retains the installed floor. An unconfirmed AC preview stays marked as estimated',()=>{
 const g=game('balcony','solix')
 Object.assign(g,{loc:3,custom:{face:'floor2',x:3,y:6.02,z:-1},ac:false,readyAC:true})
 const draft=spatialPlan(transfer(g))
 assert.equal(draft.approximate,true)
 assert.equal(draft.wires.at(-1).estimated,true)
 assert.equal(draft.battery.face,'floor2')
 assert.equal(draft.battery.z,-1)
 g.ac=true
 const completed=spatialPlan(transfer(g))
 assert.equal(completed.approximate,false)
 assert.equal(completed.wires.at(-1).estimated,false)
 assert.deepEqual(completed.device,draft.device)
})
test('a new apartment keeps a 4.20 × 1.80 m deck, three vertical tied panels and an indoor 2. OG battery',()=>{
 const g=game('balcony','solix'),p=g.plan
 setHouse(Object.assign(p,{width:6,count:3,model:'flex',tilt:90}),'apartment')
 const {deckY}=shellMetrics(p)
 Object.assign(g,{loc:3,custom:{face:'floor2',x:3,y:deckY,z:-1},cables:[1,2,3],
  built:Array.from({length:3},()=>({model:'flex'}))})
 const q=restore(transfer(g)),s=spatialPlan(q)
 assert.equal(s.house.deckWidth,4.2)
 assert.equal(s.house.deckDepth,1.8)
 assert.equal(s.battery.face,'floor2')
 near(s.battery.y,s.house.deckY+.039) // The same low plinth as the Web battery.
 assert.equal(s.panels.length,3)
 for(const [i,b] of s.panels.entries()){
  near(b.y,deckY+p.layout[i].v+.63)
  near(b.z,1.8+.027+mod('flex').th/2)
  assert.ok(Math.abs(b.x)+b.w/2<2.1)
  assert.equal(b.tilt,90)
 }
 const legacy=game('balcony','solix')
 delete legacy.plan.unitBalcony
 legacy.plan.width=6
 const older=restore(transfer(legacy)).spatial.house
 near(older.deckWidth,6.18)
 near(older.deckDepth,1.86)
})
test('Earlier solar-lab/1 native geometry keeps actual positions in the front-wall coordinate system',()=>{
 const raw={version,site:'pitch',origin:'UE5',dev:'solix',tilt:30,azimuth:5,panels:[.578,-.578].map(x=>
  ({wp:480,model:'aiko',angle:0,surface:{x,y:8.008305471097628,z:-2.94,w:1.134,h:1.762,yaw:0}})),
  objects:[{x:3,y:0,z:1.8,w:3,d:3,h:5,tree:true}]}
 const p=normalize(raw,catalog),s=spatialPlan(p)
 assert.equal(s.approximate,true)
 assert.equal(s.house.height,6.14)
 assert.equal(s.house.floors,2)
 assert.equal(s.house.depth,12.5)
 assert.deepEqual(s.panels.map(m=>[m.x,m.z]),[[.578,-2.79],[-.578,-2.79]])
 assert.equal(s.objects[0].kind,'tree')
 near(s.objects[0].y,0);near(s.objects[0].h,5)
 near(s.objects[0].z,1.95)
 assert.deepEqual(p.panels[0].surface,raw.panels[0].surface)
 assert.deepEqual(spatialPlan(restore(p)),s)
 const changed=projectFor(p,{study:{tilt:70,panels:[{index:1,angle:50}]}})
 const copy=spatialPlan(changed)
 assert.deepEqual(copy.house,s.house)
 verifyClearance(copy)
 for(const [i,a] of energyPanels(changed).entries()){
  near(a.surface.x,copy.panels[i].x);near(a.surface.y,copy.panels[i].y)
  near(a.surface.z+.15,copy.panels[i].z);near(a.surface.yaw,copy.panels[i].yaw)
 }
 const more=spatialPlan({...p,panels:[...p.panels,{wp:500,angle:15}]})
 assert.deepEqual(more.panels.slice(0,2),s.panels)
 assert.deepEqual(more.objects,s.objects)
 assert.deepEqual(more.house,s.house)
 verifyClearance(more)
 assert.deepEqual(spatialPlan(p),s)
})
test('A native handoff decodes millimetre triples without altering energy coordinates and preserves original route order',()=>{
 const base=defaultLab(catalog),s=spatialPlan(base)
 s.approximate=false
 const points=[[940,6973,2440],[65,6112,1468],[-1040,6973,2440]]
 s.wires=[{kind:'dc',index:0,toPanel:1,mm:points},{kind:'ac',estimated:true,mm:[[110,400,320],[4600,800,0]]}]
 const p=normalize({...base,origin:'UE5',spatial:s},catalog)
 assert.equal(p.spatial.wires[0].toPanel,1)
 assert.deepEqual(p.spatial.wires[0].points.at(-1),{x:-1.04,y:6.973,z:2.44})
 assert.deepEqual(p.spatial.wires[1],{kind:'ac',index:-1,estimated:true,points:[{x:.11,y:.4,z:.32},{x:4.6,y:.8,z:0}]})
 assert.deepEqual(p.panels,base.panels)
 assert.deepEqual(restore(p),p)
})
test('Spatial imports are bounded, detached and allowlisted, even when a file contains extra asset or account fields',()=>{
 const p=defaultLab(catalog),s=spatialPlan(p)
 assert.equal(s.approximate,true)
 assert.equal(s.house.deckY,6.02);near(s.panels[0].x,-.99);near(s.panels[0].y,6.996373)
 s.device.face='skip-me';s.device.name='skip-me'
 s.house.type='skip-me';s.house.facade='skip-me';s.house.floors=500
 s.account={settings:'skip-me'}
 s.panels[0].model='skip-me';s.panels[0].wp='constructor'
 s.panels[1].image='skip-me'
 s.objects=[{kind:'skip-me',x:1,y:0,z:1},...Array(100).fill({kind:'house',x:2,y:0,z:2,w:1e6,url:'skip-me'})]
 s.wires=[{kind:'dc',index:99,points:[s.device,s.outlet]},{kind:'ac',points:Array(193).fill(s.outlet)},
  {kind:'ac',mm:[[10,20,30],[10,'skip-me',30]]},{kind:'dc',index:0,toPanel:0,points:[s.device,s.outlet]}]
 const q=normalizeSpatial(s)
 assert.equal(JSON.stringify(q).includes('skip-me'),false)
 assert.equal(q.wires.length,1);assert.equal(q.wires[0].toPanel,undefined)
 assert.equal(q.house.floors,12);assert.ok(q.objects.length<=40&&q.objects.every(o=>o.w<=60))
 assert.deepEqual(normalizeSpatial(q),q)
 s.panels[0].z=Infinity
 assert.equal(normalizeSpatial(s),null)
 const invalid=normalize({...p,spatial:s},catalog)
 assert.equal(invalid.spatial,undefined)
 assert.equal(spatialPlan(invalid).approximate,true)
 assert.equal(spatialFromGame({plan:{id:'flat'},dev:'hiAC',built:[]}),null)
 const outOfBounds=normalize({origin:'UE5',site:'garden',version,
  panels:[{wp:500,surface:{x:1,y:50,z:149,w:1,h:1,yaw:0}}]},catalog)
 assert.ok(Math.abs(spatialPlan(outOfBounds).panels[0].z)<150)
})

// Check the renderer's actual YXZ rotation, independently of the placement math.
const local=(v,x,y,z)=>new Vector3(x,y,z).applyEuler(new Euler(rad(v.tilt-90),rad(v.yaw),0,'YXZ')).add(v)
function verifyClearance(s){
 const {house:h,site}=s
 const footprints=[]
 const note=site+' '+s.panels.length+' × '+s.panels[0].tilt+'°'
 for(const v of s.panels){
  const corners=[-1,1].flatMap(a=>[-1,1].map(b=>local(v,a*v.w/2,b*v.h/2,0)))
  const values=axis=>corners.map(a=>a[axis])
  const min=k=>Math.min(...values(k)),max=k=>Math.max(...values(k))
  const floor=site==='flat'||site==='garden'||site==='pitch'
  if(site==='pitch'){
   const slope=rad(h.pitch)
   const gap=corners.map(c=>(c.y-h.peak+Math.abs(c.z+h.depth/2)*Math.tan(slope))*Math.cos(slope))
   assert.ok(Math.min(...gap)>.145&&Math.min(...gap)<.151,note+' tile gap '+Math.min(...gap))
   assert.ok(min('z')>=-h.depth/2&&max('z')<=(h.roofDepth-h.depth)/2,note+' gable')
  }
  if(site==='flat'||site==='garden'){
   const base=site==='flat'?h.flatY:0
   assert.ok(min('y')>=base+.049&&min('y')<base+.24,note+' ballast')
   if(site==='flat')assert.ok(min('z')>=-h.depth&&max('z')<=0,note+' flat roof')
   else assert.ok(min('z')>1&&s.fences.every(f=>f.yaw===90||max('z')<f.z),note+' garden boundary')
  }
  if(site==='balcony'){
   assert.ok(min('z')>h.deckDepth&&min('y')>h.deckY,note+' balcony')
   assert.ok(max('x')<=h.deckWidth/2&&min('x')>=-h.deckWidth/2,note+' deck span')
  }
  if(site==='wall')assert.ok(min('z')>.04&&max('y')<h.height&&min('y')>0,note+' wall')
  if(site==='fence')assert.ok(s.fences.some(f=>!f.yaw&&min('z')>f.z&&min('x')>=f.x-f.w/2&&max('x')<=f.x+f.w/2),note+' fence')
  if(!['garden','fence'].includes(site))assert.ok(min('x')>=-h.width/2&&max('x')<=h.width/2,note+' width')
  const axis=floor?'z':'y'
  const box={left:min('x'),right:max('x'),low:min(axis),high:max(axis)}
  for(const old of footprints)assert.ok(box.right<old.left||box.left>old.right||box.low>old.high||box.high<old.low,note+' overlap')
  footprints.push(box)
 }
}
const sites=['balcony','pitch','flat','wall','garden','fence']
test('2–48 mixed modules remain on their supports at both tilt limits and with opposite headings',()=>{
 for(const site of sites)for(let n=2;n<=48;n++)for(const [tilt,spread] of [[0,0],[32,47],[56,90],[90,30]]){
  const panels=Array.from({length:n},(_,i)=>({wp:[250,480,500,450][i%4],angle:i%3?0:15}))
  const s=spatialPlan({site,panels,tilt,spread,azimuth:-33})
  assert.equal(s.panels.length,n)
  for(const [i,a] of s.panels.entries())near(a.yaw,panels[i].angle+(i%2?spread:-spread))
  verifyClearance(s)
 }
})
test('Changing B adjusts the supports, glass and DC sockets together. A, C and recorded bends stay fixed',()=>{
 for(const site of sites){
  const g=game(site)
  g.plan.scenery=[{kind:'tree',face:'ground',x:10,y:0,z:16,scale:.7,yaw:0}]
  const p=transfer(g),a=spatialPlan(p),source=structuredClone(p)
  assert.deepEqual(energyPanels(p).map(v=>v.surface),p.panels.map(v=>v.surface))
  for(const tilt of [0,30,85,90]){
   const q=projectFor(p,{study:{tilt,azimuth:35,panels:[{index:0,angle:47}]}})
   const b=spatialPlan(q)
   verifyClearance(b)
   assert.equal(b.approximate,true);assert.equal(b.azimuth,35)
   assert.deepEqual(b.objects,a.objects)
   assert.deepEqual(b.wires.at(-1),a.wires.at(-1))
   const generation=energyPanels(q)
   for(const [i,v] of b.panels.entries()){
    const dc=b.wires.find(w=>w.index===i),original=a.wires.find(w=>w.index===i)
    const socket=local(v,.05,-.2,-.032)
    const face=local(v,0,0,v.model==='flex'?.00125:.015)
    for(const k of ['x','y','z']){
     near(dc.points[0][k],socket[k])
     near(generation[i].surface[k],face[k])
    }
    assert.deepEqual(dc.points.slice(1),original.points.slice(1))
    near(generation[i].surface.yaw,v.yaw);near(generation[i].azimuth,v.yaw+35)
   }
  }
  assert.deepEqual(p,source)
  assert.deepEqual(spatialPlan(projectFor(p,p.rigs[2])),a)
 }
})
test('A changed string module moves both ends of a shared DC connection and only its own socket',()=>{
 const g=game('pitch','hit20b')
 Object.assign(g.plan,{width:14,depth:12,count:40})
 Object.assign(g,{built:Array.from({length:40},()=>({model:'joly'})),cables:Array.from({length:40},(_,i)=>1+Math.floor(i/10))})
 const p=transfer(g),a=spatialPlan(p)
 const b=spatialPlan(projectFor(p,{study:{panels:[{index:1,angle:30}]}}))
 verifyClearance(b)
 assert.deepEqual(b.wires[0].points.at(-1),b.wires[1].points[0])
 assert.notDeepEqual(b.wires[0].points.at(-1),a.wires[1].points[0])
 assert.deepEqual(b.wires.slice(2),a.wires.slice(2))
 assert.deepEqual(b.panels.slice(2),a.panels.slice(2))
 assert.deepEqual(b.panels[0],a.panels[0])
})
test('Native millimetre leads retain their own rear-centre connection on a changed module',()=>{
 const native={site:'fence',azimuth:0,panels:[-.61,.61].map(x=>
  ({x,y:.92,z:8.063,w:1.159,h:1.009,tilt:90,yaw:0,wp:250,model:'flex'})),
  house:{type:'family',height:5.68,width:9.7,depth:7.5,peak:8.558,pitch:35},
  device:{x:4.6,y:.3705,z:8.63,w:.261,h:.142,d:.0351,face:'ground'},outlet:{x:4.6,y:.8,z:0},
  wires:[{kind:'dc',index:0,toPanel:1,mm:[[-610,920,8053],[0,805,8040],[610,920,8053]]},
   {kind:'dc',index:1,mm:[[610,920,8053],[610,30,8200],[4645,685,8630]]}],
  objects:[],fences:[{x:0,y:0,z:8,w:13.36,h:1.71,d:.06}]}
 const p=normalize({version,site:'fence',origin:'UE5',tilt:90,dev:'hms',spatial:native,
  panels:native.panels.map(m=>({model:'flex',angle:0,wp:250,surface:{x:m.x,y:.92,z:-3.387,w:m.w,h:m.h,yaw:0}}))},catalog)
 const original=spatialPlan(p),changed=spatialPlan(projectFor(p,{study:{panels:[{index:1,angle:58}]}}))
 assert.deepEqual(original,p.spatial)
 const socket=local(changed.panels[1],0,0,-.01)
 for(const k of ['x','y','z'])near(changed.wires[1].points[0][k],socket[k])
 assert.deepEqual(changed.wires[0].points.at(-1),changed.wires[1].points[0])
 assert.deepEqual(changed.wires[0].points.slice(0,2),original.wires[0].points.slice(0,2))
 assert.deepEqual(changed.wires[1].points.slice(1),original.wires[1].points.slice(1))
 assert.deepEqual(spatialPlan(restore(p)),original)
 verifyClearance(changed)
})
test('Extending an installation keeps its existing assets, cable paths and panel centres',()=>{
 for(const site of sites){
  const g=game(site)
  g.plan.scenery=[{kind:'tree',face:'ground',x:3.3,y:0,z:7.5,scale:.55,yaw:0}]
  const p=transfer(g),original=spatialPlan(p)
  for(const count of [p.panels.length+1,12,48]){
   const grown=spatialPlan({...p,panels:p.panels.concat(Array.from({length:count-p.panels.length},()=>({wp:500,angle:0})))})
   assert.equal(grown.panels.length,count)
   assert.equal(grown.approximate,true)
   assert.deepEqual(grown.panels.slice(0,p.panels.length),original.panels)
   for(const k of ['device','battery','outlet','objects','wires'])assert.deepEqual(grown[k],original[k])
   if(site==='fence')for(const f of grown.fences.filter(f=>!f.yaw))assert.ok(Math.abs(f.x)-f.w/2>1.8)
   if(site==='garden')for(const m of grown.panels.slice(p.panels.length)){
    const tree=grown.objects[0]
    assert.ok(Math.abs(m.x-tree.x)>(m.w+tree.w)/2||Math.abs(m.z-tree.z)>(m.h*Math.cos(rad(m.tilt))+tree.d)/2)
   }
   verifyClearance(grown)
  }
  assert.deepEqual(spatialPlan(p),original)
 }
})
