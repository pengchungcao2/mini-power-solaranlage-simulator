// Run from the repository root with node tests/catalog-appearance.mjs --report.
// This is an offline geometry and reference audit. It never rates visual similarity.
import {readFileSync,writeFileSync,mkdirSync,existsSync} from 'node:fs'
import {createHash} from 'node:crypto'
import {registerHooks} from 'node:module'
import {Box3, Vector3, Group,MeshStandardMaterial,Raycaster} from 'three'
import {makeLabHardware} from '../src/lab-hardware.js'
import {workshop} from '../src/lab-hardware-geometry.js'
import {batteryCase,expansionModel,inverterModel} from '../src/lab-hardware-models.js'
import {device,DEVICES,PANELS,defaultPlan} from '../src/rules.js'
import {meters,meterFamily,meterOptions} from '../src/smart-meter.js'
import {ensure,fitQuantity} from '../src/layout.js'
import {quote} from '../src/purchase.js'
import {inspectionMeter} from '../src/meter-model.js'
import {map0Devices} from '../src/huawei-map0.js'
import {retrofitHub,retrofitPack} from '../src/retrofit-parts.js'
import {packs} from '../src/retrofit-towers.js'
const read=p=>readFileSync(new URL('../'+p,import.meta.url),'utf8')
const json=p=>JSON.parse(read(p))
const root='UE5/Source/Solarwerk/'
const install=read('src/equipment.js')
const native=read(root+'SolarDevices.inl')+'\n'+read(root+'SolarLabCabinets.inl')
const nativeMeters=read(root+'SolarMeterChoice.h'), nativeModels=read(root+'SolarLabModels.h')
const nativeReports=read(root+'SolarReport.cpp')
const nativeUnits=Array.from(nativeReports.match(/const char\* units\[\]=\{([^}]+)\}/s)[1].matchAll(/"([^"]+)"/g),v=>v[1])
const nativeTrials=new Map(Array.from(nativeModels.matchAll(/\{"([a-z0-9]+)","([^"]+)"/g),m=>[m[1],m[2]]))
const c=json('src/lab-catalog.json'), a=json('src/lab-advanced.json'),photos=json('src/lab-photos.json')
const manifests=['battery-art','inverter-art'].map(n=>'research/labor27/'+n+'/manifest.json')
const [ba,ia]=manifests.map(p=>existsSync(new URL('../'+p,import.meta.url))?json(p):{})
const rows=[],labels=[],errors=[]
const increment=(m,k)=>m.set(k,(m.get(k)||0)+1)
const usedPictures=new Map()
for(const x of Object.values(photos.index))increment(usedPictures,x)
const ready=photos.pool.map(d=>{
 const b=Buffer.from(d.split(',')[1]||'','base64')
 return b.subarray(0,4).toString()==='RIFF'&&b.subarray(8,12).toString()==='WEBP'&&b.readUInt32LE(4)+8===b.length
})
// Canvas is stubbed only for texture calls. Record actual label strings, but
// omit printed textures in the mesh comparison so captions cannot hide a clone.
const grad=()=>({addColorStop(){}})
const ctx=new Proxy({measureText:s=>({width:String(s).length*12}),fillText:s=>labels.push(String(s)),createLinearGradient:grad,createRadialGradient:grad},
 {get:(target,k)=>target[k]??(()=>{})})
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {buildInstalled}=await import('../src/retrofit-hardware.js')
const {installedDevice}=await import('../src/retrofit-layout.js')
const {panel}=await import('../src/equipment.js')
const {freight}=await import('../src/delivery-cargo.js')
const {inspectionFrame}=await import('../src/delivery.js')
hooks.deregister()
const prior=globalThis.document
globalThis.document={createElement:()=>({getContext:()=>ctx})}
function inspect(make){
 let data
 labels.length=0
 try{
  data=make()
  const group=data.group||data
  group.updateMatrixWorld(true)
  const bounds=new Box3().setFromObject(group)
  const mm=bounds.getSize(new Vector3()).toArray().map(x=>Math.round(x*1000))
  if(!mm.every(x=>Number.isFinite(x)&&x>0))throw Error('empty bounds '+mm)
  let triangles=0
  const hash=createHash('sha256')
  group.traverse(mesh=>{
   if(!mesh.isMesh||mesh.material?.userData?.printedCase)return
   const {position,normal}=mesh.geometry.attributes
   if(!position?.count||!position.array.every(Number.isFinite)||!normal?.array.every(Number.isFinite))throw Error('bad vertex data')
   triangles+=(mesh.geometry.index?.count||position.count)/3
   hash.update(JSON.stringify(mesh.matrixWorld.elements))
   hash.update(position.array)
   if(mesh.geometry.index)hash.update(mesh.geometry.index.array)
  })
  if(!Number.isInteger(triangles)||triangles<1)throw Error('no triangles')
  return {check:'ok',mm:mm.join('×'),triangles,geometry:hash.digest('hex').slice(0,24),labels:[...new Set(labels)].join(' / ')}
 }catch(e){return {check:'error',error:e.message}}
 finally {data?.dispose?.()}
}
function photo(id){
 const ix=photos.index[id], ref=ba[id]||ia[id]||{},valid=ix!==undefined&&ready[ix]
 const photo=!valid?'none':photos.components.includes(id)?'component':usedPictures.get(ix)>1?'shared':/series/.test(ref.selection)?'series':'linked'
 return {photo,photoIndex:valid?ix:'',photoSource:ref.source||'',selection:ref.confidence||ref.selection||'',note:ref.reason||ref.note||''}
}
function bench(b,inverter){
 if(b.kind==='expansion'){
  const model=workshop(b.id)
  expansionModel(model,b.id,...batteryCase(b.id))
  return {group:model.finish({id:b.id}),dispose:()=>model.dispose()}
 }
 const hw=makeLabHardware(inverter?{i:b}:{b,has:true})
 return {group:inverter?hw.inverter:hw.battery,dispose:()=>hw.dispose()}
}
function add(r,make){
 if(make)Object.assign(r,inspect(make))
 if(r.check==='error')errors.push([r.id,r.error])
 rows.push(r)
}
for(const [kind,batch] of [['battery',c.batteries],['inverter',c.inverters],['system',c.systems],['battery',a.batteries],['inverter',a.inverters]]){
 for(const b of batch){
  const inv=kind==='inverter',id=b.id
  const nativeTrial=nativeTrials.has(id)
  const drawn=nativeTrial&&native.includes('IsTrial("'+id+'")')
  const industry=['luna1071s11','luna1612s11','luna2152s10'].includes(id)
  const row={scope:'lab',kind,id,brand:b.brand,name:b.name,usage:industry?'industrial':b.kind,manual:b.manual||b.url||'',...photo(id),
   win:nativeTrial?(drawn?'trial-branch':'trial-missing'):'',flag:''}
  add(row,()=>bench(b,inv))
 }
}
for(const b of c.controls)add({scope:'controller',kind:'catalog',id:b.id,brand:b.name.split(' ')[0],name:b.name,manual:b.url,check:'not-tested'})
const mapping=['hms','hms4','solix','zen','solix4','hiX','hiAC','eco','hit10','hit12','hit15','hit20','hit10b','hit12b','hit15b','hit20b','eco5','hms2000','hmsduo','hmsmix','huawei15','huawei15b','sxt500','sf2400pro','sxt500pro','bdm600x']
const refId={hms:'hms8002wb',hms4:'hms16004wb',solix:'sb3pro',zen:'sf800pro2',solix4:'sb4pro',hiX:'hb4020x',hiAC:'hb4020ac',eco:'streamultra',eco5:'stream5000',hms2000:'hms20004wb',huawei15:'sun15mb0',huawei15b:'sun15mb0'}
const products=new Map(rows.filter(r=>r.scope==='lab').map(r=>[r.id,r]))
function link(id){const q=products.get(id);return q?{linked:id,photo:q.photo,photoIndex:q.photoIndex,manual:q.manual}:{}}
const planned=[...new Set([...mapping,...map0Devices.map(d=>d.id),...DEVICES.map(d=>d.id)])]
for(const id of planned){
 const d=device(id)
 if(!d){errors.push([id,'not in game']);continue}
 const idx=d.map0?26+d.s1Modules:mapping.indexOf(id)
 const hit=/^hit\d+b?$/.test(id)
 const ref=d.labInverter||refId[id]||id
 const flag=hit?'G3-not-G3S':d.micros?'composite':(id==='hiX'||id==='hiAC')&&!install.includes("hiX:'hb4020x',hiACbody:'hb4020ac'",install.indexOf('export function equipment('))?'check-installed-body':''
 add({scope:'game',kind:'main',id,brand:d.name.replace(/^2 × /,'').split(' ')[0],name:d.name,...link(ref),flag,
  win:nativeUnits[idx]?'unit-'+idx:'missing',winName:nativeUnits[idx]||''},()=>buildInstalled(new Group(),installedDevice({dev:id,cables:[]})))
}
for(const p of PANELS)add({scope:'panel',kind:'panel',id:p.id,name:p.name+' '+p.model,brand:p.name.split(' ')[0],win:nativeReports.includes(p.model)?'listed':'unmapped'},()=>panel(null,p))
for(const [id,[name]] of Object.entries(packs)){
 const ref=id==='stream5000'?'stream5000ext':id
 add({scope:'upgrade',kind:'pack',id,name,brand:name.split(' ')[0],...link(ref)},()=>retrofitPack('audit',id))
}
for(const id of ['dock','gateway','cable'])add({scope:'upgrade',kind:'hub',id,name:{dock:'Anker SOLIX Power Dock',gateway:'EcoFlow STREAM Gateway',cable:'EcoFlow STREAM Parallelkabel 0,55 m'}[id],brand:id==='dock'?'Anker SOLIX':'EcoFlow'},()=>retrofitHub(id))
for(const id of ['streamac5000','sf2400ac','sf2400acplus','sbmaxac']){
 const b=products.get(id)
 add({scope:'upgrade',kind:'ac',id,name:b.name,brand:b.brand,...link(id),check:'see-lab'})
}
for(const [id,name] of Object.entries(meters)){
 const family=meterFamily(name)
 add({scope:'meter',kind:family,id,name,brand:name.split(' ')[0],win:nativeMeters.includes('"'+name+'"')?'listed':'name-diff'},()=>inspectionMeter(name))
}
// EcoFlow × Shelly is sold as a Pro 3EM. The hardware really is shared.
// Keep the raw cross-brand flag and distinguish documented matches in the report.
const shellySets=new Set(['pro','pro400','pro63','efpro'])
for(const r of rows.filter(x=>x.geometry)){
 const peers=rows.filter(x=>x!==r&&x.scope===r.scope&&x.geometry===r.geometry)
 r.same=peers.map(x=>x.id).join(' ')
 r.cross=peers.some(x=>x.brand!==r.brand)
 if(r.scope==='meter'){
  if(r.cross&&shellySets.has(r.id)&&peers.every(p=>shellySets.has(p.id)))r.linked='Shelly Pro 3EM'
 }
 if(r.scope==='lab'&&r.cross)errors.push([r.id,'cross-brand clone',r.same])
}
// Compare the geometry, not a string search for a brand name in the source.
// Inverter dimensions are W×H×D in mm. Side-entry heads have no bottom
// harness. The T-REX 10KLP3G01 drawing (fig. 2.2-2) gives 513 mm over the
// handles for a 475 mm case. IVGM fig. 2.3-2 gives 872.5 × 299.7 mm with
// the Wi-Fi stick and rear mount. Its handle and switch projections are
// estimated at 9 and 12 mm from the front elevation.
const checks=[]
function verify(row,actual,expected,mark){
 const mm=actual.mm?.split('×').map(Number)
 const measured=mm?.length===3&&mm.every((v,i)=>Math.abs(v-expected[i])<=.55)
 const printed=mark===null?actual.labels==='':actual.labels?.includes(mark)
 const ok=measured&&printed&&(!row.cross||row.linked==='Shelly Pro 3EM')
 checks.push({id:row.id,expected,mm,mark,ok:!!ok})
 if(!ok){
  row.flag=measured?'bad-face':'fallback-size'
  errors.push([row.id,row.flag,actual.mm,expected,actual.labels,actual.error])
 }
}
for(const [id,w,h,d] of [
 ['trex10klp3g01',475,655,266],['ivgm15klp3g1',450,750,268],['ivgm20klp3g1',450,750,268],
 ['gw15ketag20',800,340,270],['gw20ketag20',800,340,270],
 ['hh3p5k',700,300,260],['hh3p25k',700,300,260]
]){
 const r=products.get(id)
 // Fins are part of nominal depth. T-REX adds front controls and a
 // communication module below the face. IVGM carries the solar logo.
 const ivgm=id.startsWith('ivgm')
 const expected=ivgm?[w+21,h+122.5,299.7]:id.startsWith('trex')?[w+38,h+58,d+3.3]:[w,h,d]
 verify(r,r,expected,ivgm?'Felicitysolar':r.brand)
}
for(const [id,w,h,d,brand,model] of [
 // HM-600 p. 7 overall with mounting rail. The case itself is 170 mm high.
 ['hm600',250,222,28,'Hoymiles','HM-600'],['evt1000b',264,194,35.5,'Envertech','EVT1000-B'],
 ['mi80',263,218,36.5,'ANKER SOLIX','MI80']
]){
 const s=workshop(id)
 const body=inspect(()=>{
  inverterModel(s,{...c.inverters.find(i=>i.id===id),omitLeads:true})
  return {group:s.finish({id}),dispose:()=>s.dispose()}
 })
 verify(products.get(id),body,[w,h,d],brand+' / '+model)
}
for(const [id,w,h,d,label] of [
 // Shelly KB product photos and wiring labels. 400 A, 3CT63 and
 // EcoFlow describe bundles that use the same Pro instrument.
 ['shelly',22,73,57,'N / VA / VB / VC / I / O'],['pro',19,94,69,'Shelly / Power / Wi-Fi / LAN / Count'],
 ['pro400',19,94,69,'Shelly / Power / Wi-Fi / LAN / Count'],['pro63',19,94,69,'Shelly / Power / Wi-Fi / LAN / Count'],
 ['ir',35,35,22,'EcoTracker IR'],['ep1',50,53,22,'EcoTracker P1'],
 ['gen2',19,105,66.7,'ANKER'],['dtsu',72,100,65.5,'DTSU666-H'],
 ['anker',35,95,70,'ANKER / S O L I X'],['ct',36.5,91,64,'ZENDURE'],['satellite',140,77,35,'SuperCharged'],
 // H×D×W for EF-EM-P3-120 per the front and end elevations on manual p.3.
 ['hmeter',19,94.5,68.5,'Hoymiles'],['ef',36,90,66,'ECOFLOW / S m a r t   M e t e r'],
 ['efpro',19,94,69,'Shelly / Power / Wi-Fi / LAN / Count'],
 ['tracker',37,55,22,'everHome / EcoTracker'],['dual',20,90,66,'ECOFLOW'],
 ['hit',18,108.2,70,'Hoymiles'],['em50',19,94,69,'Shelly / Power / Wi-Fi / LAN / Out / Count'],
 // HomeWizard HWE-P1 front has only an open light ring. Zendure D0
 // and P1 manuals both show a brand-only face and different tethers.
 ['efp1',43.4,92,20,'ECOFLOW'],['wizard',46,88,15,null],['tibber',36,100,29,'tibber'],
 ['p1',37,98.47,26,'ZENDURE'],['d0',37,98.47,26,'ZENDURE'],
 ['yds',72,101,66,'YDS60-C24'],['dtsu71',72,100,66,'DTSU71'],['dhsu',72,99.3,66,'DHSU1079-CT']
]){
 const r=rows.find(x=>x.scope==='meter'&&x.id===id)
 // Zendure lists the reader case and excludes the captive optical head
 // or RJ12 cable. Measure the actual case mesh and the full folded set.
 if(id==='d0'||id==='p1'){
  const model=inspectionMeter(r.name)
  const shell=model.children.find(m=>m.name.endsWith(' / reader-shell'))
  const mm=shell&&new Box3().setFromObject(shell).getSize(new Vector3()).toArray().map(x=>x*1000)
  verify(r,{...r,mm:mm?.join('×')},[w,h,d],label)
  const [ww,hh,dd]=r.mm.split('×').map(Number)
  if(ww<(id==='d0'?63:50)||ww>72||hh<102||hh>110||dd!==26)
   errors.push([id,'folded lead envelope',r.mm])
 }else verify(r,r,[w,h,d],label)
}
for(const r of rows.filter(x=>x.scope==='meter')){
 const m=inspectionMeter(r.name)
 if(m.name!==r.name||m.userData.id!==r.kind||Object.keys(m.userData.ports).length||m.children.length>4)
  errors.push([r.id,'meter identity, delivery groups or ports changed'])
 if(!checks.some(c=>c.id===r.id))errors.push([r.id,'missing meter reference'])
 if(shellySets.has(r.id)&&r.same.split(' ').length!==shellySets.size-1)
  errors.push([r.id,'co-branded housing missing'])
}
// Exercise the meter tray across seat sizes and both inspection views.
// Satellite Monitor CT is a Hyper 2000 lab accessory, not a game order.
const inspected=new Set(),shipments={tested:0,passed:0}
const orders={solix:4,solix4:4,hiX:4,hiAC:4,eco:4,eco5:4,zen:4,sf2400pro:4,
 sxt500:4,sxt500pro:4,huawei15:13,huawei5map0:12,hit10:14}
for(const [dev,count] of Object.entries(orders))for(const meterId of meterOptions(dev)){
 shipments.tested++
 try{
  const plan={...defaultPlan('garden'),count,meterId,width:12.4,depth:8.4}
  fitQuantity(plan)
  ensure(plan)
  const receipt=quote(plan,dev,{complete:true,net:6,dc:Array(count).fill(3)})
  const delivery=freight({dev,receipt,plan},()=>new MeshStandardMaterial())
  const {cargo,cartons}=delivery.loads[1]
  cargo.rotation.y=Math.PI/2
  delivery.measure()
  const items=delivery.parts.filter(p=>p.kind==='meter')
  if(items.length!==1)throw Error('wrong meter count')
  const {node,index}=items[0]
  if(node.name!==meters[meterId]||receipt.items[index].label!==node.name)throw Error('wrong meter')
  for(const time of [0,2.4,2.8,3,4]){
   delivery.inspect(time)
   cargo.updateWorldMatrix(true,true)
   const bb=new Box3().setFromObject(node)
   const {frame,l,h,w}=cartons[1]
   const tray=new Box3(new Vector3(-l/2,.041,-w/2),new Vector3(l/2,h,w/2)).applyMatrix4(frame.matrixWorld)
   if(!tray.containsBox(bb))throw Error('outside carton')
   for(const p of delivery.parts)if(p.id===3&&p.kind!=='meter'&&bb.intersectsBox(new Box3().setFromObject(p.node)))
    throw Error('intersects '+p.kind)
  }
  for(const [aspect,fov,view] of [[1220/770,41,[.34,.1,.98,.98]],[390/844,55,[.06,.1,.94,.52]]]){
   const {eye,target}=inspectionFrame(delivery.bounds(4,3,index),3,aspect,fov,view)
   const hit=new Raycaster(eye,target.clone().sub(eye).normalize()).intersectObject(cargo)[0]
   if(hit?.object.parent!==node&&hit?.object.parent?.parent!==node)throw Error('occluded meter')
  }
  shipments.passed++
  inspected.add(meterId)
 }catch(e){errors.push([dev,meterId,e.message])}
}
shipments.meters=inspected.size
for(const id of Object.keys(meters))if(id!=='satellite'&&!inspected.has(id))errors.push([id,'no inspection coverage'])
if(prior)globalThis.document=prior
else delete globalThis.document
const summary={shipments,referenceChecks:{total:checks.length,passed:checks.filter(c=>c.ok).length,
 meters:checks.filter(c=>Object.hasOwn(meters,c.id)).length,
 unverifiedMeters:Object.keys(meters).filter(id=>!checks.some(c=>c.id===id)),coBranded:[...shellySets]}}
for(const [scope,set] of Object.entries(Object.groupBy(rows,r=>r.scope))){
 const actual=set.filter(x=>x.check==='ok')
 summary[scope]={rows:set.length,valid:actual.length,shapes:new Set(actual.map(x=>x.geometry)).size,
  crossBrand:actual.filter(x=>x.cross).length,flagged:set.filter(x=>x.flag).length}
}
const lab=rows.filter(r=>r.scope==='lab')
summary.pictures=Object.fromEntries(Object.entries(Object.groupBy(lab,r=>r.photo)).map(([k,v])=>[k,v.length]))
summary.evidence={brands:new Set(lab.map(r=>r.brand)).size,uniquePictureIds:new Set(lab.filter(x=>x.photo!=='none').map(x=>x.photoIndex)).size,
 manualsOrURLs:lab.filter(x=>x.manual).length,windowsTrials:nativeTrials.size,trialBranches:lab.filter(x=>x.win==='trial-branch').length,
 windowsUnits:nativeUnits.length,windowsUnitsMapped:new Set(rows.filter(r=>r.scope==='game'&&r.win?.startsWith('unit-')).map(r=>r.win)).size}
console.log(JSON.stringify({summary,errors}))
if(process.argv.includes('--report')){
 const out=new URL('../tmp/r1001-catalog/',import.meta.url)
 mkdirSync(out,{recursive:true})
 writeFileSync(new URL('catalog.json',out),JSON.stringify({summary,errors,checks,rows},null,2)+'\n')
 const cols=['scope','kind','id','brand','name','usage','check','mm','triangles','same','cross','flag','win','winName','linked','photo','photoIndex','selection','photoSource','manual','note','labels','geometry','error']
 const field=v=>'"'+String(v??'').replaceAll('"','""').replaceAll('\n',' ')+'"'
 writeFileSync(new URL('catalog.csv',out),'\ufeff'+[cols,...rows.map(r=>cols.map(k=>r[k]))].map(row=>row.map(field).join(',')).join('\r\n')+'\r\n')
}
if(errors.length)process.exitCode=1
