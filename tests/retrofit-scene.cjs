// Stand-alone, offline WebGL rig. No app build or saved game is required.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {chromium}=require('playwright'),{build}=require('esbuild')
const dir=path.resolve(process.env.RETROFIT_QA_DIR||'research/garage27/retrofit-scene')
const contents=`
 import * as T from 'three'
 import {makeRetrofitScene} from './src/retrofit-scene.js'
 import {retrofitShipping,retrofitTowers} from './src/retrofit.js'
 import {defaultPlan,mod} from './src/rules.js'
 import {ensure} from './src/layout.js'
 import {panelOffers,newPanelPlan,movePanel} from './src/retrofit-panel.js'
 import {pvFrame,pvPreview} from './src/retrofit-pv-placement.js'
 import {installedPanel} from './src/lab-spatial.js'
 import {equipmentInstance} from './src/atelier3d.js'
 import {installedDevice,installedPose} from './src/retrofit-layout.js'
 import {surfaces} from './src/surfaces.js'
 import {panel} from './src/equipment.js'
 import {createMount} from './src/mounts.js'
 import {mounting,clips,byBand} from './src/assembly.js'
 import {facadeMaterials} from './src/art.js'
 facadeMaterials()
 const gl=new T.WebGLRenderer({antialias:true}),s=new T.Scene(),eye=new T.PerspectiveCamera(41,1,.038,240)
 gl.shadowMap.enabled=true;gl.shadowMap.type=T.PCFShadowMap;gl.toneMapping=T.ACESFilmicToneMapping;gl.toneMappingExposure=1.09
 s.background=new T.Color(0xc0dfef);s.fog=new T.Fog(0xc0dfef,11,45)
 const stage=new T.Group(),sun=new T.DirectionalLight(0xffefd7,2.1)
 sun.castShadow=true;sun.shadow.mapSize.set(1024,1024)
 Object.assign(sun.shadow.camera,{left:-4.7,right:4.7,bottom:-4.7,top:4.7,near:1,far:65})
 sun.shadow.camera.updateProjectionMatrix();sun.shadow.normalBias=.007
 s.add(stage,sun,sun.target,new T.HemisphereLight(0xe4f0ff,0xaab3ab,2.18))
 const add=(x,y,z,w,h,d,color)=>{
  const m=new T.Mesh(new T.BoxGeometry(w,h,d),new T.MeshStandardMaterial({color}))
  s.add(m);m.position.set(x,y,z);m.receiveShadow=true
 }
 add(0,-.071,0,180,.1,180,0x82a067)
 add(0,-.037,17.5,180,.074,7,0x60696e)
 for(let i=-14;i<=14;i++)add(i*4,.003,19.35,2.1,.005,.14,0xe3e6e8)
 for(let i=-3;i<=3;i++)for(let j=0;j<10;j++)add(i*.81,-.028,13.61-.8*j,.803,.055,.792,0xb6b4a9)
 const presets={
  van:{kind:'swap',from:'hms',dev:'solix',name:'Solarbank 3',kg:33},
  heavy:{kind:'pack',from:'solix4',dev:'solix4',name:'BP5000',pack:'bp5000',kg:46},
  dual:{kind:'parallel',from:'solix',dev:'solix4',name:'Solarbank 4 + Power Dock',hub:'dock',kg:55,parts:[{name:'Solarbank 4',kg:55},{name:'SOLIX Power Dock',kg:14}]},
  stream:{kind:'parallel',from:'eco5',dev:'eco5',name:'STREAM 5000 + Gateway',hub:'gateway',kg:51,
   parts:[{name:'STREAM 5000',kg:51},{name:'STREAM Gateway',kg:9}]},
  replace5000:{kind:'swap',from:'hms4',dev:'eco5',name:'STREAM 5000',kg:51},
  pack5000:{kind:'pack',from:'eco5',dev:'eco5',name:'STREAM Erweiterungsbatterie 5000',pack:'stream5000',kg:44},
  direct:{kind:'parallel',from:'eco',dev:'eco',name:'STREAM Ultra + Parallelkabel',hub:'cable',kg:27},
  edge:{kind:'pack',from:'hiAC',dev:'hiAC',name:'HB-4020-S',pack:'hb4020s',kg:40},
  tower:{kind:'pack',from:'solix4',dev:'solix4',name:'BP5000',pack:'bp5000',kg:46},
 }
 presets.paired5000=presets.pack5000
 presets.last5000=presets.pack5000
 presets.dual5000=presets.stream
 presets.third5000={...presets.stream,tower:2,parts:presets.stream.parts.slice(0,1)}
 presets.thirdPack5000={...presets.pack5000,tower:2}
 presets.middlePack={...presets.heavy,tower:1}
 presets.middlePack12=presets.middlePack
 presets.looseFive={...presets.heavy,quantity:5,kg:230}
 presets.parallelFive={...presets.dual,extraPack:'bp5000',extraPacks:5,kg:299}
 presets.swapFive={...presets.van,dev:'solix4',extraPack:'bp5000',extraPacks:5,kg:285}
 let g,fixture,key,oldStrings,planner
 const existing=new T.Group();s.add(existing)
 window.sample=({id,phase,t,connected=0,narrow=false})=>{
  if(key!==id){
   planner?.dispose();planner=null;fixture?.dispose()
   existing.clear()
   if(stage.children.length)throw Error('Leak on order switch')
   let o=presets[id]
   if(id.startsWith('pv')){
    const rigid=id==='pvToRigid'||id==='pvToStraight'
    const target=rigid?'balcony':{pvToRoof:'pitch',pvToFlat:'flat',pvToGarden:'garden',pvToFence:'fence',pvToBalcony:'balcony',pvToWall:'wall'}[id]
    const site=id==='pvSlope'||id==='pvToGarden'?'pitch':id==='pvFence'?'fence':target==='balcony'?'balcony':'garden'
    const qty=target?id==='pvToWall'||rigid?1:2:id==='pvString'?8:id.startsWith('pvBatch')?Number(id.at(-1)):1
    const n=target?1:id==='pvString'?5:qty>1||id==='pvThree'||id==='pvSlope'?3:1
    const plan={...defaultPlan(site),count:n,flow:1,scenery:[]}
    if(qty>1&&!target)Object.assign(plan,{width:12.4,depth:6.4})
    if(target==='flat')plan.houseType='bungalow'
    if(target==='wall')plan.houseHeight=7.2
    if(target==='balcony')Object.assign(plan,{houseType:'apartment',unitBalcony:true,model:id==='pvToStraight'?'aiko':rigid?'joly':'flex',tilt:id==='pvToRigid'?70:90,width:4.02})
    ensure(plan)
    if(rigid)plan.layout[0].u=-1
    if(site==='fence')plan.layout[0].u=-.6
    const history=n===3&&site==='garden'?[{...presets.dual,hosts:[0,1,0]},{...presets.dual,tower:2,hosts:[0,1,2]}, {...presets.heavy,tower:1}]:[]
    g={plan,built:plan.layout.map(x=>({model:x.model})),dev:'solix',loc:2,cables:[4,1,3].slice(0,n),retrofit:{history}}
    if(id==='pvString')Object.assign(g,{dev:'hit10',cables:Array(n).fill(1)})
    if(target==='balcony'){
     Object.assign(g,{loc:3,custom:{face:'floor2',...surfaces(plan).floor2.origin,yaw:0}})
     if(!rigid&&(!byBand(plan)||clips(plan,0).length!==12))throw Error('Missing balcony straps')
    }
    if(target){
     g.retrofitPlan=newPanelPlan(g,target,qty)
     if(target==='pitch')movePanel(g,1,2.1,0,0)
    }
    ;[o]=panelOffers(g,{left:999999,towers:retrofitTowers(g),wh:2688},qty,g.retrofitPlan)
    if(!o.ok)throw Error(id+' / '+o.reason)
    if(id==='pvGarden'){delete o.qty;delete o.slots;delete o.mountName}
    g.retrofit.order=o
    const d=installedDevice(g),{pose}=installedPose(g,surfaces(plan),d)
    equipmentInstance(existing,pose,d)
    for(const [i,slot] of plan.layout.entries()){
     const m=mod(slot.model),position=installedPanel(plan,slot,m)
     const item=panel(existing,m,site==='pitch'),rack=createMount(...mounting(plan,i).args)
     item.position.copy(position);item.rotation.set((plan.tilt-90)*Math.PI/180,slot.yaw*Math.PI/180,0,'YXZ')
     rack.position.copy(position);rack.position.y-=rack.userData.centerY
     rack.rotation.y=item.rotation.y;existing.add(rack)
    }
   }else{
   const history=id==='tower'?Array(4).fill({kind:'pack',pack:'bp5000'}):[]
   if(id==='last5000'||id==='dual5000')history.push(presets.pack5000)
   if(id==='dual5000')history.push(presets.pack5000)
   if(id==='paired5000'||id==='last5000')history.push({...presets.stream,hosts:[0,1,1,0]})
   if(id==='third5000'||id==='thirdPack5000'){
    history.push(presets.pack5000,{...presets.stream,hosts:[0,1,0,1]},{...presets.pack5000,tower:1},{...presets.pack5000,tower:1})
    if(id==='thirdPack5000')history.push({...presets.third5000,hosts:[0,1,2,0]},{...presets.pack5000,tower:2})
   }
   if(id.startsWith('middlePack'))history.push({kind:'pack',pack:'bp2700'}, {...presets.dual,hosts:[0,1,0,1]},
    {...presets.dual,dev:'solix',tower:2,hosts:[0,1,2,0]}, ...Array(4).fill({...presets.heavy,tower:1}))
   const count=id==='middlePack12'?12:id.includes('5000')||id==='middlePack'?4:2
   const cables=count===2?[1,2]:[2,1,4,3,5,6,7,8,9,10,11,12].slice(0,count)
   g={dev:id.startsWith('middlePack')?'solix':o.from,plan:{count},cables,retrofit:{history,order:{...o,ship:retrofitShipping(o.kg),connections:o.kind==='pack'?1:o.kind==='swap'?count:(o.tower??1)+1}}}
   if(o.kind==='swap'){
    g.plan={...defaultPlan('garden'),flow:1,width:12.4,depth:6.4,count,scenery:[]}
    ensure(g.plan);g.built=g.plan.layout.map(x=>({model:x.model}))
    g.loc=id==='van'?2:3
    if(g.loc===3)g.custom={face:'floor0',...surfaces(g.plan).floor0.origin,yaw:0}
   }
   }
   oldStrings=id==='pvString'?new T.Group():null
   fixture=makeRetrofitScene(stage,g,oldStrings?{oldStrings,slot:()=>null}:null);key=id
  }
  const short=narrow==='short'
  const w=short?749:narrow?390:850,h=short?358:narrow?760:510,aspect=w/h,fov=short?41:narrow?55:41
  Object.assign(g.retrofit.order,{phase,progress:t,connected})
  const viewport=phase==='plan'?(narrow?[.025,.1,.975,.47]:[.025,.11,.56,.88]):
   short?[.025,.208,.975,.647]:narrow?[.025,.11,.975,.74]:[.025,.132,.975,.75]
  eye.aspect=aspect;eye.fov=fov
  let pose
  if(phase==='plan'){
   planner??=pvPreview(stage,g.plan,g.retrofitPlan)
   pose=planner.update(g.retrofitPlan,connected,viewport,eye,h)
  }else{
   planner?.dispose();planner=null
   pose=fixture.update(g,aspect,fov,viewport)
  }
  if(phase==='delivery'){
   const pallet=g.retrofit.order.kg>=40
   if(!!stage.getObjectByName('Kofferwagen')!==pallet||!!stage.getObjectByName('Paketdienst')===pallet)throw Error('Incorrect freight')
  }
  gl.setSize(w,h)
  eye.aspect=aspect;eye.fov=fov;eye.position.copy(pose.eye);eye.lookAt(pose.target)
  eye.setViewOffset(w,h,-w*pose.shiftX,h*pose.shiftY,w,h);eye.updateProjectionMatrix()
  sun.position.copy(pose.target).add(new T.Vector3(-4,8,2))
  sun.target.position.copy(pose.target)
  gl.render(s,eye)
  if(id.endsWith('Five')){
   let n=0
   stage.traverseVisible(o=>{if(o.name==='Expansion · bp5000')n++})
   if(n!==5)throw Error('Incorrect number of packs '+id+' / '+phase+' / '+n)
  }
  if(id==='van'&&phase==='delivery'&&t>=.3&&t<=.763){
   const hands=[],bars=[]
   stage.traverseVisible(o=>{
    if(o.name==='Arbeitshandschuh')hands.push(o.getWorldPosition(new T.Vector3()))
    if(o.name==='Tragegriff')bars.push(o.localToWorld(new T.Vector3(Math.sign(o.parent.position.x)*.067,0,0)))
   })
   if(hands.length!==2||bars.length!==2||!bars.every(p=>hands.some(h=>p.distanceTo(h)<.001)))
    throw Error('Hands lost contact with the box')
  }
  if(g.retrofit.order.kind==='swap'&&phase!=='delivery'){
   const seen=[]
   stage.traverseVisible(n=>seen.push(n.name))
   if(seen.includes('Zusteller')||seen.includes('Lieferfahrzeug'))throw Error('Driver on site')
   if(t===1&&seen.includes('Montagehandschuhe'))throw Error('Hands still on installed unit')
   if(phase==='test'){
    if(seen.includes('Altgerät')||!seen.includes('Neugerät'))throw Error('Wrong active unit')
    if(seen.filter(n=>n.startsWith('Neugerät · ')).length!==g.plan.count+1)throw Error('Incomplete replacement leads')
    const installed=installedPose({...g,dev:g.retrofit.order.dev,retrofit:{history:[g.retrofit.order]}},surfaces(g.plan)).pose
    if(installed.center.distanceTo(pose.target)>.001)throw Error('Wrong service location')
   }
  }
  if(id.startsWith('pv')){
   const o=g.retrofit.order,model=mod(o.model),slots=o.slots||[o],qty=o.qty||1
   if(oldStrings&&oldStrings.visible===['connect','test'].includes(phase))throw Error('Incorrect string replacement')
   if(g.plan.count!==o.nextCount-qty||g.built.length!==g.plan.count||g.cables.length!==g.plan.count||
     !o.cablesAfter&&slots.some(s=>g.cables.includes(s.cable??s.port)))throw Error('Pending preview modified installation')
   const shown=name=>{
    const out=[]
    stage.traverseVisible(node=>{if(node.name.startsWith(name))out.push(node)})
    return out
   }
   function fits(part){
    const bounds=new T.Box3().setFromObject(part,true)
    for(const x of [bounds.min.x,bounds.max.x])for(const y of [bounds.min.y,bounds.max.y])for(const z of [bounds.min.z,bounds.max.z]){
     const ndc=new T.Vector3(x,y,z).project(eye),u=(ndc.x+1)*.5,v=(1-ndc.y)*.5
     if(u<viewport[0]||u>viewport[2]||v<viewport[1]||v>viewport[3])throw Error('Cropped '+part.name+' / '+id+' / '+phase+' '+u+','+v)
    }
   }
   if(phase==='plan'){
    const marks=shown('Vorschau · Modul ')
    if(marks.length!==qty||!marks.every((m,i)=>m.parent.userData.selected===(i===connected)))throw Error('Lost selection')
    for(const [j,item] of marks.entries()){
     const expected=installedPanel(g.plan,slots[j],model)
     if(item.parent.position.distanceTo(expected)>.000002)throw Error('Preview displaced '+id)
     fits(item)
    }
   }else if(['delivery','unpack'].includes(phase)){
    const pallet=stage.getObjectByName('Modulpalette')
    const parts=shown(model.model),kits=shown('Beipack · Montage')
    if(!pallet||parts.length!==qty||kits.length!==qty||stage.getObjectByName('Zubehör'))throw Error('Missing module or mounting kit '+id)
    if(phase==='unpack'&&t>.49){
     const cells=[...parts,...kits],boxes=cells.map(p=>new T.Box3().setFromObject(p,true))
     for(const [j,item] of cells.entries()){
      if(t===1)fits(item)
      const clash=boxes.slice(0,j).findIndex(b=>b.intersectsBox(boxes[j]))
      if(clash>=0)throw Error('Overlap '+id+' / '+t+' '+clash+','+j+' '+JSON.stringify([boxes[clash],boxes[j]]))
     }
    }
   }else{
    const parts=shown('Zusatzmodul · '+model.model),mounts=shown('Montagesatz · '),wire=shown('Nachrüstung · PV-Leitung')
    const complete=phase==='test'||phase==='connect'||phase==='place'&&t>=.93
    if((complete||phase==='place'&&t>=.24)&&mounts.length!==qty)throw Error('Incomplete mounts '+id)
    if(phase==='place'&&t<.25&&parts.length)throw Error('Module arrived before mounts '+id)
    if(!complete&&wire.length)throw Error('Wiring before assembly '+id)
    if(['pvToRigid','pvToStraight'].includes(id)){
     const stages=[]
     stage.traverseVisible(node=>{if(node.userData.balconyStage)stages.push(node.userData.balconyStage)})
     if(phase==='place'&&t===.6&&(!stages.includes('carry')||!stages.includes('rails')))throw Error('Hooks missing from lifted panel')
     if(complete&&stages.some(s=>s!=='installed'))throw Error('Temporary hook assembly still visible')
    }
    if(complete){
     const connectedCount=phase==='test'?qty:phase==='connect'?connected+1:0
     if(parts.length!==qty||wire.length!==connectedCount)throw Error('PV connections '+parts.length+'/'+wire.length+' '+id)
     for(const [j,part] of parts.entries()){
      const expected=installedPanel(g.plan,slots[j],model)
      const completedPlan={...g.plan,count:o.nextCount,layout:[...g.plan.layout,...slots]}
      const installed=pvFrame(completedPlan,g.plan.count+j,null,createMount)
      if(installed.face.id!==(o.site||g.plan.id)||mounts[j].userData.site!==installed.b.userData.site||
        installed.place.distanceTo(mounts[j].position)>.000002||installed.Q.angleTo(part.parent.quaternion)>.000002)throw Error('Wrong support or orientation '+id)
      const delta=part.getWorldPosition(new T.Vector3()).distanceTo(new T.Vector3().copy(expected))
      if(delta>.000002)throw Error('PV seat mismatch '+id+' '+delta)
      if(phase!=='connect')fits(part)
     }
    }
   }
  }
  let visible=0,grid=0,panels=0
  const dimension=[],devices=[],leads=[]
  stage.traverseVisible(o=>{
   if(!o.matrixWorld.elements.every(Number.isFinite))throw Error('Invalid pose '+o.name)
   if(o.isMesh)visible++
   if(o.name==='AC · Verbindung')grid++
   if(o.name==='PV · Modul')panels++
   if(o.geometry?.isBufferGeometry&&o.geometry.type==='TubeGeometry'&&o.parent?.parent?.name?.includes(' · '))leads.push(o)
   if(id.startsWith('middlePack')&&(o.name.startsWith('Tower')||o.name.startsWith('Expansion'))){
    const b=o.userData.size,p=o.getWorldPosition(new T.Vector3())
    devices.push(new T.Box3(p.clone().add(new T.Vector3(-b.width/2,.006,-b.depth/2)),p.clone().add(new T.Vector3(b.width/2,b.height-.006,b.depth/2))).expandByScalar(-.001))
   }
   if(o.userData.id==='eco5'&&o.name.startsWith('Tower')||o.userData.id==='stream5000ext'){
    const b=o.userData.size
    const count=o.userData.packCount||0
    const size=[b.width,b.height,b.depth],body=o.userData.id==='eco5'
    if(size.some((x,i)=>!Number.isFinite(x)||Math.abs(x-(body?[.295,.489+count*.519,.298]:[.295,.519,.267])[i])>.001))throw Error('Wrong device envelope '+size)
    const p=o.getWorldPosition(new T.Vector3())
    const bounds=new T.Box3(p.clone().add(new T.Vector3(-b.width/2,.006,-b.depth/2)),p.clone().add(new T.Vector3(b.width/2,b.height-.006,b.depth/2))).expandByScalar(-.001)
    if(phase!=='delivery'){
     for(const x of [bounds.min.x,bounds.max.x])for(const y of [bounds.min.y,bounds.max.y])for(const z of [bounds.min.z,bounds.max.z]){
      const ndc=new T.Vector3(x,y,z).project(eye),u=(ndc.x+1)*.5,v=(1-ndc.y)*.5
      if(u<viewport[0]||u>viewport[2]||v<viewport[1]||v>viewport[3])throw Error('Equipment cropped '+id+' / '+phase+' '+u+','+v)
     }
    }
    dimension.push({id:o.userData.id,size,pos:p.toArray()})
    if(!['delivery','unpack'].includes(phase))devices.push(bounds)
   }
  })
  if(phase==='test'&&g.dev==='eco5'&&(g.retrofit.history.some(x=>x.kind==='parallel')||g.retrofit.order.kind==='parallel')){
   if(grid!==(id.startsWith('third')?4:3)||panels!==g.plan.count)throw Error('Missing Gateway feeds: '+grid+' AC, '+panels+' PV')
  }
  if(phase==='test'&&(id.startsWith('third')||id.startsWith('middlePack'))){
   const towers=[],packs=[]
   stage.traverseVisible(o=>{
    if(o.name.startsWith('Tower'))towers.push(o)
    if(o.name.startsWith('Expansion'))packs.push(o)
   })
   towers.sort((a,b)=>a.position.x-b.position.x)
   const assignment=towers.map(x=>packs.filter(p=>Math.abs(p.getWorldPosition(new T.Vector3()).x-x.position.x)<.001).length)
   const expected=id.startsWith('middlePack')?'1,5,0':id==='third5000'?'1,2,0':'1,2,2'
   if(grid!==4||panels!==g.plan.count||assignment.join()!==expected)throw Error('Invalid triple bank '+id+' / '+assignment.join())
  }
  if(phase==='test'&&(id==='last5000'||id==='dual5000'||id==='paired5000')){
   const first=dimension.find(x=>x.id==='eco5'&&x.pos[0]<0)
   const battery=dimension.filter(x=>x.id==='stream5000ext').sort((a,b)=>a.pos[1]-b.pos[1])
   const top=first.pos[1]+first.size[1]-battery[0].pos[1]
   if(Math.abs(top-(id==='paired5000'?1.008:1.527))>.001)throw Error('Wrong stack height '+top)
   for(const layer of battery){
    if(Math.abs(first.pos[0]-layer.pos[0])>.001||Math.abs(first.pos[2]+first.size[2]/2-layer.pos[2]-layer.size[2]/2)>.001)throw Error('Stack misaligned')
   }
  }
  for(const device of devices)for(const cable of leads){
   const pos=cable.geometry.attributes.position
   const v=new T.Vector3()
   for(let j=0;j<pos.count;j++)if(device.containsPoint(v.fromBufferAttribute(pos,j).applyMatrix4(cable.matrixWorld)))throw Error('Wire enters enclosure '+id+' / '+phase+' '+cable.parent.parent.name+' '+v.toArray())
  }
  return {visible,calls:gl.info.render.calls,dimension,grid,panels,frame:gl.domElement.toDataURL('image/jpeg',.945)}
 }
`
;(async()=>{
 fs.mkdirSync(dir,{recursive:true})
 const loader={'.jpg':'dataurl','.hdr':'dataurl','.svg':'dataurl','.woff2':'dataurl','.wav':'dataurl','.png':'dataurl'}
 const src=await build({stdin:{contents,resolveDir:process.cwd()},loader,bundle:true,write:false,platform:'browser',format:'iife',target:'es2021',minify:true,plugins:[{name:'fixture',setup(b){
  b.onLoad({filter:/[\\/]art\.js$/},args=>({contents:fs.readFileSync(args.path,'utf8')+'\nexport {facadeMaterials}'}))
 }}]})
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-gpu','--use-angle=d3d11']})
 try{
  const page=await browser.newPage({offline:true})
  const errors=[],results={}
  page.on('pageerror',e=>errors.push(e.message))
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(-600))})
  await page.setContent('<!doctype html><meta charset=utf-8><body></body>')
  await page.addScriptTag({content:src.outputFiles[0].text})
  for(const [id,shots] of Object.entries({
   looseFive:['unpack:0.91','place:0.53','test:1:0:narrow'],
   parallelFive:['delivery:0.71','unpack:1','place:0.62','test:1'],
   swapFive:['unpack:1','place:0.64','place:1:0:narrow','test:1'],
   van:['delivery:0.103','delivery:0.417','delivery:0.77','delivery:1','unpack:0.32','unpack:0.88','isolate:0.68','remove:0.62','place:0.45','connect:0.6:1','test:1'],
   heavy:['delivery:0.12','delivery:0.41','delivery:0.52','delivery:0.78','delivery:0.93','unpack:0.43','unpack:1','place:0.63','connect:0.78','test:1'],
   dual:['unpack:0.49','place:0.51','connect:0.86','connect:0.78:1','test:1','test:1:0:narrow'],
   stream:['unpack:0.39','unpack:0.84','unpack:0.68:0:narrow','test:1','connect:0.36:1'],direct:['test:1'],edge:['delivery:0.52','place:0.6','test:1'],tower:['place:0.46','test:1'],
   replace5000:['unpack:1','remove:0.52','place:0.31','connect:0.7:3','test:1'],
   pack5000:['delivery:0.52','unpack:0.74','place:0.595','test:1'],
   paired5000:['isolate:0.14','place:0.13','place:0.39','place:0.62','place:0.82','test:1','test:1:0:narrow'],
   last5000:['isolate:0.15','place:0.43','place:0.76','place:0.76:0:short','connect:0.85','test:1','test:1:0:narrow'],
   dual5000:['isolate:0.4','place:0.21','place:0.78','connect:0.63:1','test:1','test:1:0:narrow'],
   middlePack:['isolate:0.2','place:0.29','place:0.66','connect:0.62','test:1','test:1:0:narrow'],
   middlePack12:['isolate:0.2','place:0.66','connect:0.62','test:1','test:1:0:narrow'],
   third5000:['isolate:0.2','place:0.41','connect:0.61:2','test:1','test:1:0:narrow'],
   thirdPack5000:['isolate:0.2','place:0.37','place:0.71','connect:0.65','test:1','test:1:0:short'],
   pvGarden:['delivery:0.12','delivery:0.51','delivery:0.73','delivery:1','unpack:0.2','unpack:0.63','unpack:1','isolate:0.9','place:0.2','place:0.65','connect:0.51','test:1','test:1:0:narrow'],
   pvThree:['place:0.33','place:0.82','connect:0.71','test:1','test:1:0:short'],
   pvSlope:['unpack:1','place:0.55','connect:0.92','test:1','test:1:0:narrow'],
   pvFence:['unpack:0.81','unpack:1','place:0.21','connect:0.82','test:1'],
   ...Object.fromEntries(Array.from({length:6},(_,j)=>['pvBatch'+(j+2),['unpack:1','place:0.245','place:0.53','test:1']])),
   pvBatch8:['delivery:0.51','delivery:0.74','delivery:1','unpack:0.5','unpack:0.62','unpack:0.71','unpack:0.83','unpack:1','unpack:1:0:narrow',
    'place:0.12','place:0.245','place:0.53','place:0.93','place:1:0:short',
    ...Array.from({length:8},(_,j)=>'connect:0.68:'+j),'test:0.61','test:1','test:1:0:narrow'],
   pvString:['place:0.245','place:0.8','connect:0.8:5','test:0.53','test:1'],
   ...Object.fromEntries(['Roof','Flat','Garden','Fence','Balcony','Wall','Rigid','Straight'].map(name=>['pvTo'+name,
    ['plan:0','plan:0:'+(['Wall','Rigid','Straight'].includes(name)?0:1)+':narrow','unpack:1','place:0.245','place:0.6','connect:0.76','test:1']]))
  })){
   for(const args of shots){
    const [phase,p,c,narrow]=args.split(':'),k=id+'-'+args.replaceAll(':','-')
    if(process.argv[2]&&!new RegExp(process.argv[2]).test(k))continue
    const {frame,...meta}=await page.evaluate(opts=>window.sample(opts),{id,phase,t:+p,connected:+c||0,narrow})
    assert.ok(meta.visible>0)
    fs.writeFileSync(path.join(dir,k+'.jpg'),Buffer.from(frame.split(',')[1],'base64'))
    results[k]=meta;console.log(k,meta.calls)
   }
  }
  fs.writeFileSync(path.join(dir,'stats.json'),JSON.stringify({results,errors},null,2))
  assert.deepEqual(errors,[])
 }finally{await browser.close()}
})().catch(err=>{console.error(err.message?.slice(0,2000));process.exitCode=1})
