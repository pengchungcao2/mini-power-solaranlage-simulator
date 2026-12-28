// node --test tests/inverter-models.mjs
// Test the production meshes and cable geometry without a renderer.
import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Group,Raycaster,Vector3,Triangle,Box3} from 'three'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import advanced from '../src/lab-advanced.json' with {type:'json'}
import {workshop} from '../src/lab-hardware-geometry.js'
import {inverterModel} from '../src/lab-hardware-models.js'
import {device} from '../src/rules.js'
import {map0Devices} from '../src/huawei-map0.js'
import {housing} from '../src/surfaces.js'

const items=[...catalog.inverters,...advanced.inverters]
const v=(...p)=>new Vector3(...p)
function model(id,check,omitLeads=false){
 const product=items.find(p=>p.id===id)??{id,brand:'Hoymiles'}
 const s=workshop(id),pins=[],draw=s.pin
 s.pin=(...args)=>{pins.push(args);return draw(...args)}
 try{
  inverterModel(s,{...product,omitLeads})
  const root=s.finish({id},true)
  root.updateMatrixWorld(true)
  const {size,ports}=root.userData
  const hits=(x,y)=>new Raycaster(v(x,y,.4),v(0,0,-1)).intersectObject(root).length
  check({pins,ports,size,hits,root})
 }finally{s.dispose()}
}

test('Microinverter hanging slots go through the plate',()=>{
 for(const [id,y,x,edge] of [
  ['hf800wb',.156,0,.051],['hms3501t',.218,0,.015],['hms8002t',.198,0,.054],
  ['hms8002wb',.198,0,.054],['hms16004wb',.235,0,.056],
  ['stream800',.197,0,.057],['ez1m',.189,0,.061],['mi80',.189,0,.061],
  ['evt800b',.179,.041,.067],['evt1000b',.179,.041,.067]
 ])model(id,({hits})=>{
  assert.equal(hits(x,y),0,id+' slot blocked')
  assert.ok(hits(edge,y)>0,id+' missing hanger')
 },true)
})

test('HF, 2WB and 4WB upper edges include the individual hanger rise',()=>{
 for(const [id,height] of [['hf800wb',182.5],['hms8002wb',225],['hms20004wb',260.98]])
  model(id,({size})=>assert.ok(Math.abs(size.y*1000-height)<.05,id),true)
})

for(const id of ['hit10','hit5lg3s','hit20lg3s'])test(id+' gland plate and cooling',()=>{
 model(id,({pins,size,ports})=>{
  assert.deepEqual([size.x,size.y,size.z].map(n=>Math.round(n*1000)),[539,696,232])
  assert.equal(pins.filter(p=>p[6]==='y'&&p[3]===.0033).length,24)
  assert.equal(pins.filter(p=>p[6]==='y'&&p[3]===.031).length,3)
  assert.equal(pins.filter(p=>p[6]==='y'&&p[4]===.012&&p[8]===8).length,10)
  assert.ok(ports.pv[0]<0&&ports.ac[0]>0)
 })
})

for(const [id,n,side] of [
 ['gw15ketag20',4,1],['gw20ketag20',4,1],['hh3p5k',2,-1],['hh3p12k',3,-1],['hh3p25k',4,-1]
])test(id+' side service area, input count and clear contacts',()=>{
 model(id,({root,pins,ports,size})=>{
  const collars=pins.filter(p=>p[6]==='x'&&p[3]===.011&&p[8]===6)
  assert.equal(collars.length,n*2)
  assert.equal(pins.filter(p=>p[6]==='x'&&p[8]===28).length,side===1?1:2)
  for(const [j,[,y,z,r]] of collars.entries())for(const [,u,t,b] of collars.slice(j+1))
   assert.ok(Math.hypot(y-u,z-t)>r+b,id+' touching collars')
  for(const key of ['ac',...Array.from({length:n},(_,j)=>'pv'+j)]){
   const tip=v(...ports[key])
   assert.ok(side*tip.x>size.x*.4&&tip.y>0)
   const hit=new Raycaster(tip.clone().add(v(side*.1,0,0)),v(-side,0,0)).intersectObject(root)[0]
   assert.ok(hit?.point.distanceTo(tip)<.0001,key+' occluded')
  }
 })
})

test('HiOne left service panel and right battery entry',()=>{
 model('hione12tg3',({ports,pins})=>{
  assert.ok(ports.ac[0]<-.30&&ports.pv[0]<-.30&&ports.ac[2]<ports.pv[2])
  assert.equal(pins.filter(p=>p[3]===.025&&p[6]==='x'&&p[0]>0).length,1)
 })
})

test('Cooling assemblies match the individual power variant',()=>{
 for(const [id,n] of [
  ['sun8lc0',0],['sun10lc0',1],['sun15mb0',1],['sh10tv11',0],
  ['x3hyb8g4',0],['x3hyb12g4v43',2],['x3hyb10p',0],['x3hyb15p',1],['x3ult30',3]
 ])model(id,({pins})=>{
  assert.equal(pins.filter(p=>p[6]==='y'&&p[8]===28&&p[1]===-.001).length,n,id)
 })
})

// Commercial Huawei elevations. The projecting AC box is separate on M5.
// Cast rays through physical rail holes and over the adjacent steel.
for(const [models,w,h,d,holes,fan,bolts] of [
 ['sun17m5',546,518,228,370,1,0],
 ['sun30mc0 sun36m3 sun40mc0',640,530,270,619,0,6],
 ['sun50mc0',640,530,270,619,1,6],
 ['sun100m2 sun115m2spd2 sun115m2spd12',1035,700,365,737.5,0,8],
 ['sun2000x150mg0 sun5000x150mg0',1000,710,395,824,0,14],
 ['sun330h1',1048,732,395,737.5,0,14]
])for(const id of models.split(' '))test(id+' housing, rear support and cooling',()=>{
 model(id,({root,pins,size})=>{
  assert.deepEqual([size.x,size.y].map(x=>Math.round(x*1000)),[w,h])
  assert.ok(Math.abs(size.z*1000-d-2.5)<.05) // raised status window
  assert.equal(pins.filter(p=>p[6]==='z'&&p[3]===.011&&p[4]===.005).length,bolts)
  assert.equal(pins.filter(p=>p[6]==='y'&&p[8]===28&&p[1]===-.001).length,fan)
  const halfPitch=holes/2000
  const y=.058+(w===546?.46*.53+.010:w===640?.152:w===1000?.652*.462+.113:(h-58)*.000389+.113)
  const back=x=>new Raycaster(v(x,y,-1),v(0,0,1)).intersectObject(root)[0]?.point.z??Infinity
  for(const k of [-1,1]){
   const metal=back(k*(halfPitch-.011))
   assert.ok(Number.isFinite(metal)&&back(k*halfPitch)>metal+.003,id+' clear fixing hole')
  }
 })
})

function fixtureHooks(){
 return registerHooks({load(url,ctx,next){
  if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
  return next(url,ctx)
 }})
}
test('Installed MAP0 and MB0 connect both poles of each PV input and the single LUNA tower',async()=>{
 const hooks=fixtureHooks()
 try{
  const {buildInstalled}=await import('../src/retrofit-hardware.js')
  const {installedDevice}=await import('../src/retrofit-layout.js')
  for(const id of ['huawei15','huawei15b',...map0Devices.map(d=>d.id)]){
   const d=installedDevice({dev:id,cables:[]}),datum=housing(d)
   const g=buildInstalled(new Group(),d),inv=g.children[0]
   const battery=g.children.find(o=>o.userData.id?.startsWith('luna'))
   assert.equal(!!battery,!!d.kwh)
   g.updateMatrixWorld(true)
   const socket=key=>v(...inv.userData.ports[key]).add(inv.position)
   const tails=g.children.filter(o=>o.geometry?.type==='TubeGeometry')
   assert.equal(tails.length,(d.ports+Number(!!battery))*2)
   // Read both end rings from the actual mesh, independent of the
   // nominal start/end points in the source CurvePath.
   function seated(key,start,end){
    const mesh=tails.find(m=>m.name==='SUN2000 · '+key)
    assert.ok(mesh,id+' '+key)
    const attr=mesh.geometry.attributes.position,n=mesh.geometry.parameters.radialSegments
    for(const [offset,target] of [[0,start],[attr.count-n-1,end]]){
     const centre=v()
     for(let i=0;i<n;i++)centre.add(v().fromBufferAttribute(attr,offset+i).applyMatrix4(mesh.matrixWorld))
     assert.ok(centre.divideScalar(n).distanceTo(target)<1e-6,id+' '+key)
    }
   }
   for(let j=0;j<d.ports;j++){
    const p=socket('socket0')
    p.x+=j*(d.map0?.031:.0345)
    const tip=datum.port(j)
    seated('PV'+(j+1)+'+',p,tip.clone().add(v(-.005,0,-.024)))
    seated('PV'+(j+1)+'-',p.clone().add(v(0,0,-.038)),tip.clone().add(v(.005,0,-.024)))
    const hit=new Raycaster(tip.clone().add(v(0,0,.03)),v(0,0,-1)).intersectObject(g)[0]
    assert.ok(hit&&hit.point.distanceTo(tip)<1e-6,id+' click target')
   }
   if(battery)for(const pole of ['+','-']){
    const key=(d.map0?'BAT':'BAT1')+pole
    const end=v(...battery.userData.ports['bat'+pole]).add(battery.position)
    assert.ok(end.x<0)
    seated(key,socket(key),end)
   }
  }
 }finally{hooks.deregister()}
})

test('Installed HIT battery leads reach both the inverter glands and the recessed pack',async t=>{
 const hooks=fixtureHooks()
 t.after(()=>hooks.deregister())
 const {equipment}=await import('../src/equipment.js')
 for(const id of ['hit10b','hit12b','hit15b','hit20b']){
  const g=equipment(new Group(),device(id))
  const [inv,pack]=g.children,rail=g.getObjectByName('Installation · PV + AC')
  g.updateMatrixWorld(true)
  const underside=new Box3().setFromObject(inv,true).min.y
  const poles=new Set()
  for(const key of ['bat-','bat+']){
   const start=v(...inv.userData.ports[key]).add(inv.position)
   const end=v(...pack.userData.ports[key]).add(pack.position)
   assert.ok(Math.abs(start.y-underside)<1e-5&&start.y-end.y>.10)
   const points=[start,end],gaps=[Infinity,Infinity],t=new Triangle(),q=v()
   rail.traverse(m=>{
    if(!m.isMesh)return
    const attr=m.geometry.attributes.position
    for(let i=0;i<attr.count;i+=3){
     t.setFromAttributeAndIndices(attr,i,i+1,i+2)
     for(const p of [t.a,t.b,t.c])p.applyMatrix4(m.matrixWorld)
     for(let j=0;j<2;j++)gaps[j]=Math.min(gaps[j],t.closestPointToPoint(points[j],q).distanceTo(points[j]))
    }
   })
   assert.ok(gaps.every(n=>n<1e-6),id+' '+key+' '+gaps)
   // Probe the two passes through the ferrite and the outer return.
   // A pair of disconnected collars alone must not satisfy this test.
   const centre=v(...inv.userData.ports['bat-']).lerp(v(...inv.userData.ports['bat+']),.5).add(inv.position)
   const colour=new Set()
   for(const [x,z] of [[.011,.039],[.056,.051],[.011,.063]]){
    const from=centre.clone().add(v(key==='bat-'?-x:x,-.056,z-.011))
    const hit=new Raycaster(from,v(0,0,1),0,.007).intersectObject(rail)[0]
    assert.ok(hit,id+' '+key+' missing turn')
    colour.add(hit.object.material.color.getHex())
   }
   assert.equal(colour.size,1)
   for(const c of colour)poles.add(c)
  }
  assert.equal(poles.size,2)
 }
})
