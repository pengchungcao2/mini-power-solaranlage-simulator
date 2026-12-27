// node tests/lab-bridge-geo.mjs [Anlage-....json ...]
// With no path, check a numeric fixture only. Do not silently use a historic export.
import {readFileSync} from 'node:fs'
import {basename} from 'node:path'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {normalize} from '../src/lab-project.js'
import {spatialPlan} from '../src/lab-spatial.js'

const rad=n=>n*Math.PI/180
const round=n=>Math.round(n*1e6)/1e6
const xyz=v=>[v.x,v.y,v.z].map(round)
const gap=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y,a.z-b.z)
const length=path=>path.slice(1).reduce((s,v,i)=>s+gap(v,path[i]),0)
const max=values=>Math.max(0,...values)
const mm=n=>round(n*1000)
const same=(x,y,note,precision=1e-5)=>assert.ok(Math.abs(x-y)<precision,note+' ('+x+' vs '+y+')')
// SolarYard.inl, Build::house. The energy export and the visual export use
// independent reference origins. A translated or mirrored copy must fail.
const fronts={pitch:.15,flat:.15,wall:3.436,balcony:4.98,garden:7.49,fence:11.45}
const cabinet={
 hms:[-3,0,36.6],hms4:[-3,0,34.7],hiAC:[-3,0,44.85],solix:[-2.55,0,19.65],
 solix4:[-2.3,0,15.65],hiX:[-2,0,15.65],eco:[-1,0,9.65],zen:[-1,0,19.65]
}
// Coordinates relative to the installed cabinet bottom (SolarDevices.inl).
function relative(d,base,target,slope){
 const dx=(target[0]-base[0])/100,dy=(target[1]-base[1])/100,dz=(target[2]-base[2])/100
 return {x:d.x-dy,y:d.y+dx*Math.sin(slope)+dz*Math.cos(slope),z:d.z-dx*Math.cos(slope)+dz*Math.sin(slope)}
}
function check(raw,source){
 assert.equal(raw.origin,'UE5','Expected an exported UE5 project')
 const p=normalize(raw,catalog),s=spatialPlan(p),n=raw.panels.length
 assert.equal(s.site,raw.site)
 assert.equal(s.panels.length,n)
 assert.ok(Object.hasOwn(fronts,s.site))
 const restored=normalize(JSON.parse(JSON.stringify(p)),catalog)
 assert.deepEqual(spatialPlan(restored),s,'JSON round trip changed the scene')
 const panels=raw.panels.map(r=>({x:r.surface.x,y:r.surface.y,z:r.surface.z+fronts[s.site]}))
 const differences=s.panels.map((m,i)=>{
  const panel=raw.panels[i]
  same(m.w,panel.surface.w,'panel width')
  same(m.h,panel.surface.h,'panel height')
  same(m.tilt,raw.tilt,'panel tilt')
  same(m.yaw,panel.angle,'panel yaw')
  same(m.wp,panel.wp,'panel rating')
  assert.equal(m.model,panel.model)
  return gap(m,panels[i])
 })
 assert.ok(max(differences)<.00001,'Panel centre mismatch in mm: '+mm(max(differences)))
 const report={source,site:s.site,deviceID:raw.dev,panels:n,watts:s.panels.reduce((a,m)=>a+m.wp,0),
  centreSumXYZm:['x','y','z'].map(k=>round(s.panels.reduce((v,m)=>v+m[k],0))),
  panelCentreSumErrorMm:mm(differences.reduce((x,y)=>x+y,0)),panelCentreMaxErrorMm:mm(max(differences)),
  firstXYZm:xyz(s.panels[0]),lastXYZm:xyz(s.panels.at(-1)),wires:s.wires.length,objects:s.objects.length,fences:s.fences.length}
 if(!raw.spatial){
  assert.equal(s.approximate,true)
  return {...report,legacy:true,estimated:'Old file. Building inferred, cabinet and cable locations unavailable. Panel centres checked.'}
 }
 assert.equal(s.approximate,false)
 assert.equal(s.house.type,raw.spatial.house.type)
 for(const key of ['height','width','depth','peak','pitch','floors','deckY','roofWidth','roofDepth'])same(s.house[key],raw.spatial.house[key],key)
 assert.equal(s.objects.length,raw.spatial.objects.length)
 assert.equal(s.fences.length,raw.spatial.fences.length)
 if(s.site==='fence')assert.ok(s.fences.some(f=>Math.abs(f.z-8)<1e-6))
 if(s.site==='pitch')for(const v of panels){
  const pitch=rad(raw.tilt),eaves=v.y+(v.z-.15)*Math.tan(pitch)-.148/Math.cos(pitch)
  same(eaves,s.house.height,'eaves inferred from panel height',.0001)
 }
 const dev=raw.dev,hybrid=/^hit(10|12|15|20)b?$/.test(dev),bank=hybrid&&dev.endsWith('b')
 const bottom=hybrid?[-1,bank?-17.5:0,5.3]:cabinet[dev]
 assert.ok(bottom,'Unknown native device')
 const d=s.device,angle=d.face==='roof'?s.house.pitch:d.face==='rearRoof'?-s.house.pitch:0
 same(d.tilt,-angle,'device inclination')
 assert.equal(d.face,raw.spatial.device.face)
 const at=target=>relative(d,bottom,target,rad(angle))
 const b=dev==='hiAC'?[-2,0,5.15]:bank?[-1,28.2,3]:!hybrid&&dev!=='hms'&&dev!=='hms4'?bottom:null
 assert.equal(!!s.battery,!!b)
 const batteryError=b?gap(s.battery,at(b)):0
 assert.ok(batteryError<.00001,'Wrong battery base')
 const dc=s.wires.filter(w=>w.kind==='dc'),ac=s.wires.filter(w=>w.kind==='ac')
 assert.equal(dc.length,n)
 assert.equal(ac.length,1)
 assert.equal(s.wires.length,raw.spatial.wires.length)
 assert.equal(ac[0].estimated,true,'UE AC is a schematic three-leg handoff')
 assert.equal(dc.filter(w=>w.estimated).length,0)
 const terminal=dc.filter(w=>w.toPanel===undefined)
 const runs=n>4?Math.ceil(n/10):n
 assert.equal(terminal.length,runs)
 assert.equal(new Set(dc.map(w=>w.index)).size,n)
 assert.equal(new Set(dc.filter(w=>w.toPanel!==undefined).map(w=>w.toPanel)).size,n-runs)
 const byIndex=new Map(dc.map(w=>[w.index,w]))
 const starts=panels.map((v,i)=>{
  const r=raw.site==='fence'?.01:.05,t=rad(raw.tilt),a=rad(raw.panels[i].angle)
  return {x:v.x-r*Math.sin(t)*Math.sin(a),y:v.y-r*Math.cos(t),z:v.z-r*Math.sin(t)*Math.cos(a)}
 })
 const channels=n>4?runs:dev==='hms'?2:4
 const sockets=Array.from({length:channels},(_,j)=>at([-3,(j-(channels-1)/2)*9,68]))
 let wireError=0,offsets=[],dcLength=0,dcSegments=0,nonzeroSegments=0
 const used=new Set()
 for(const w of s.wires){
  const saved=raw.spatial.wires.find(x=>x.kind===w.kind&&(w.kind==='ac'||x.index===w.index))
  assert.equal(w.points.length,saved.mm.length,'wire vertex count')
  assert.equal(w.toPanel,saved.toPanel)
  for(const [j,v] of w.points.entries()){
   const [x,y,z]=saved.mm[j]
   wireError=Math.max(wireError,gap(v,{x:x/1000,y:y/1000,z:z/1000}))
   if(j&&gap(w.points[j-1],v)>1e-9)nonzeroSegments++
  }
  if(w.kind==='ac')continue
  dcSegments+=w.points.length-1
  dcLength+=length(w.points)
  offsets.push(gap(starts[w.index],w.points[0]))
  if(w.toPanel!==undefined){
   offsets.push(gap(w.points.at(-1),starts[w.toPanel]))
   let link=w
   const seen=new Set()
   while(link.toPanel!==undefined){
    assert.ok(!seen.has(link.index),'A string contains a loop')
    seen.add(link.index)
    link=byIndex.get(link.toPanel)
   }
  }else{
   const dist=sockets.map(pt=>gap(w.points.at(-1),pt)),best=dist.indexOf(Math.min(...dist))
   assert.ok(!used.has(best),'Two strings terminate at the same socket')
   used.add(best);offsets.push(dist[best])
  }
 }
 const outlet={x:4.6,y:.8+(s.site==='balcony'?s.house.deckY:0),z:0}
 const acSourceError=gap(ac[0].points[0],at([-3,0,48]))
 offsets.push(acSourceError,gap(ac[0].points.at(-1),outlet),gap(s.outlet,outlet))
 // UE uses integer millimetres. Per endpoint the largest rounding distance
 // is half a millimetre on each of the three axes, plus display precision.
 assert.ok(max(offsets)<=.00087,'Wire endpoint mismatch in mm: '+mm(max(offsets)))
 assert.ok(wireError<1e-8,'Converted wire vertices differ from the UE export')
 const expected=raw.strings*raw.metres
 if(expected>0)assert.ok(Math.abs(expected-dcLength)<=.00174*dcSegments+.00001,'Measured cable length mismatch')
 return {...report,house:{type:s.house.type,width:s.house.width,depth:s.house.depth,height:s.house.height,floors:s.house.floors},
  cabinetFace:d.face,deviceXYZm:xyz(d),batteryXYZm:b?xyz(s.battery):null,batteryErrorMm:mm(batteryError),outletXYZm:xyz(s.outlet),
  dcSegments,acLegs:ac[0].points.length-1,nonzeroSegments,strings:terminal.length,panelLinks:n-runs,
  dcLengthM:round(dcLength),receiptDcM:expected>0?round(expected):null,
  wireVertexMaxErrorMm:mm(wireError),endpointMaxErrorMm:mm(max(offsets)),acSourceErrorMm:mm(acSourceError),
  estimated:'AC polyline only. UE exports a virtual mains connection. Wire points rounded to integer millimetres.'}
}
function fixture(){
 const m={x:0,y:.92,z:8.063,w:1.159,h:1.009,tilt:90,yaw:0,wp:250,model:'flex'}
 return {version:'solar-lab/1',origin:'UE5',dev:'hms',site:'fence',tilt:90,azimuth:0,strings:1,metres:0,
  panels:[{model:'flex',angle:0,wp:250,surface:{x:0,y:.92,z:-3.387,w:1.159,h:1.009,yaw:0}}],
  spatial:{site:'fence',panels:[m],house:{type:'family',height:5.68,width:9.7,depth:7.5,peak:8.558,pitch:35,floors:2,deckY:0,roofWidth:10.1,roofDepth:8.22},
   device:{x:4.6,y:.3705,z:8.63,w:.261,h:.142,d:.0351,face:'ground'},outlet:{x:4.6,y:.8,z:0},
   wires:[{kind:'dc',index:0,mm:[[0,920,8053],[0,30,8200],[4645,30,8800],[4645,685,8630]]},
    {kind:'ac',estimated:true,mm:[[4600,485,8630],[4600,485,0],[4600,485,0],[4600,800,0]]}],
   objects:[],fences:[{x:0,y:0,z:8,w:13.36,h:1.71,d:.06}]}}
}
const files=process.argv.slice(2)
if(!files.length)console.log(JSON.stringify(check(fixture(),'synthetic fixture only (no UE build checked)'),null,2))
for(const file of files){
 const raw=JSON.parse(readFileSync(file,'utf8').replace(/^\uFEFF/,''))
 console.log(JSON.stringify(check(raw,basename(file)),null,2))
}
