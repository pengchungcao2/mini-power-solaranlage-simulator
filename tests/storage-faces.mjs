// Exercise the actual comparison, shipping and installed meshes in Node.
import {test} from 'node:test'
import {readFileSync} from 'node:fs'
import {registerHooks} from 'node:module'
import assert from 'node:assert/strict'
import {Raycaster,Box3,Color,Vector3} from 'three'
import {workshop} from '../src/lab-hardware-geometry.js'
import {makeLabHardware} from '../src/lab-hardware.js'
import {batteryModel,inverterModel,lunaController,expansionModel,batteryCase} from '../src/lab-hardware-models.js'
import {retrofitPack} from '../src/retrofit-parts.js'
import {ultraTerminals} from '../src/storage-terminals.js'
import {controllerModel} from '../src/lab-controllers.js'
import {controllerMM} from '../src/controller-spec.js'
import {products} from '../src/lab-products.js'

const near=(x,y,t=.00065)=>assert.ok(Math.abs(x-y)<t,x+' vs '+y)
const vec=(...a)=>new Vector3(...a)
const pv=ports=>Object.keys(ports).filter(k=>/^pv\d+$/.test(k))
function inspect(id,packs=[]){
 const s=workshop(id),calls={box:[],pin:[],label:[],lead:[],plate:[],pvJack:[]}
 for(const [name,list] of Object.entries(calls)){
  const draw=s[name]
  s[name]=(...a)=>{list.push(a);return draw(...a)}
 }
 try{
  if(id==='C0'||id==='C1')lunaController(s,id==='C1')
  else if(id.endsWith('inv'))inverterModel(s,{id})
  else batteryModel(s,{key:id,packs,spec:{id}})
  const g=s.finish({id},true)
  const {ports,size}=g.userData
  for(const c of g.children){
   for(const a of ['position','normal'])assert.ok(c.geometry.attributes[a].array.every(Number.isFinite),id)
  }
  const bounds=new Box3().setFromObject(g).expandByScalar(.001)
  for(const [role,p] of Object.entries(ports))assert.ok(bounds.containsPoint(vec(...p)),id+' '+role)
  return {...calls,size,ports}
 }finally{s.dispose()}
}
test('B500, four indicators and a recessed lower coupling beneath the 242 mm case',()=>{
 const a=inspect('sxtb500'),head=inspect('sxt500'),stack=inspect('sxt500',['sxtb500','sxtb500'])
 near(stack.size.y-head.size.y,.484)
 near(stack.ports.ac[1]-head.ports.ac[1],.484)
 assert.deepEqual(Object.keys(a.ports),[])
 for(const [scene,n] of [[a,4],[head,6]])assert.equal(scene.pin.filter(p=>p[3]===.0028).length,n)
 const mounted=retrofitPack('sxt500','sxtb500'),loose=retrofitPack('sxt500','sxtb500',true)
 const top=g=>new Box3().setFromObject(g).max.y
 near(top(mounted),.242)
 const rise=top(loose)-top(mounted)
 assert.ok(rise>.035&&rise<.050)
 const pocket=new Raycaster(vec(-.142,-.010,-.081),vec(0,1,0)).intersectObject(mounted,true)[0]
 assert.ok(pocket&&pocket.point.y>rise)
})
for(const id of ['bp2700','bp5000','ab2000l','ab3000l'])test(id+' contact stays visible only on the free top pack',()=>{
 const seated=retrofitPack('audit',id),free=retrofitPack('audit',id,true)
 const sb=new Box3().setFromObject(seated),fb=new Box3().setFromObject(free)
 assert.equal(seated.userData.size.height,free.userData.size.height)
 near(sb.max.y,seated.userData.size.height)
 assert.ok(fb.max.y>sb.max.y+.010)
 assert.deepEqual(free.userData.ports,{})
})
test('STREAM front key, model trim and long status lens sit beside the panel, with two recessed grips',()=>{
 for(const [key,trim] of [['streamultra',0xc9a66c],['streamultrax',0xc33823],['streamacpro',0x26272a]]){
  const [w,H,d]=batteryCase(key),h=H-.010,s=workshop(key)
  try{
   batteryModel(s,{key,packs:[]})
   const g=s.finish({key},true)
   const hit=(p,v)=>new Raycaster(p,v).intersectObject(g,true)[0]
   for(const side of [-1,1]){
    const depth=y=>w/2-side*hit(vec(side,.010+h*.846+y,d/2-.099),vec(-side,0,0)).point.x
    near(depth(-.055),0)
    assert.ok(depth(0)>.018,key+' finger clearance')
    assert.ok(depth(.022)<.006,key+' grip lip')
   }
   const front=y=>hit(vec(w/2-.019,.010+h*y,1),vec(0,0,-1))
   const accent=front(.764)
   const rgb=new Color().fromBufferAttribute(accent.object.geometry.attributes.color,accent.face.a)
   assert.equal(rgb.getHex(),trim,key)
   assert.ok(front(.832).point.z>accent.point.z,key+' raised button')
   for(const y of [.13,.34,.54])assert.ok(front(y).object.name.endsWith(' / led'),key)
   assert.ok(front(.34).point.z<hit(vec(0,.15,1),vec(0,0,-1)).point.z-.010,key+' separate front case')
   assert.equal(g.children.length,3,key+' batched finishes')
  }finally{s.dispose()}
 }
})
test('STREAM Ultra family rear AC group, PV rails and 5000 extension',()=>{
 const ultra=inspect('streamultra'),wide=inspect('streamultrax'),ac=inspect('streamacpro')
 for(const [key,p] of Object.entries(ultraTerminals(.255,.458,.284))){
  if(key!=='pv')p.forEach((v,i)=>near(ultra.ports[key][i],v))
  else p.forEach((a,j)=>a.forEach((v,i)=>near(ultra.ports['pv'+j][i],v)))
 }
 for(const scene of [ultra,wide,ac]){
  assert.ok(scene.ports.ac[0]<scene.ports.parallel[0])
  near(scene.ports.ac[1],scene.ports.parallel[1])
  assert.equal(scene.pin.filter(a=>a[3]===.026&&a[6]==='z').length,2)
 }
 assert.equal(pv(wide.ports).length,4)
 near(wide.ports.ac[0],0)
 assert.equal(pv(ac.ports).length,0)
 const one=inspect('stream5000'),two=inspect('stream5000',['stream5000ext']),grid=inspect('streamac5000')
 near(two.size.y-one.size.y,.519)
 near(one.size.z,.298)
 assert.equal(pv(one.ports).length,4)
 assert.equal(pv(grid.ports).length,0)
 assert.equal(grid.ports.parallel,undefined)
})
test('SolarFlow 2400 AC controller is 88 mm and the included tower 282 mm',()=>{
 const head=inspect('sf2400acinv'),kit=inspect('sf2400ac',['ab3000x'])
 near(head.size.y,.088)
 near(head.size.x,.448)
 near(kit.size.y,.282,.001)
 assert.ok(kit.ports.ac[0]<0)
 for(const id of ['sf2400acplus','sf2400pro']){
  const a=inspect(id)
  assert.equal(pv(a.ports).length,id==='sf2400pro'?4:0)
  assert.equal(a.box.filter(b=>b[0]>.16&&b[4]===.008&&b[5]===.012).length,1)
 }
})
test('SolarFlow Mix AC+ has no DC inputs, Pro has two pairs and two isolators',()=>{
 const a=inspect('sf3000mixacplus'),b=inspect('sf4000mixacplus'),c=inspect('sf4000mixpro')
 for(const scene of [a,b,c])assert.ok(scene.ports.ac[0]>0)
 assert.deepEqual([a,b,c].map(t=>pv(t.ports).length),[0,0,2])
 assert.deepEqual([a,b,c].map(t=>t.pin.filter(p=>p[0]<-.23&&p[3]===.018&&p[6]==='x').length),[0,1,2])
})
test('HB-4020-S has no screen, independent AC or PV ports',()=>{
 const pack=inspect('hb4020s')
 assert.deepEqual(pack.ports,{})
 near(pack.size.y,.275,.0012)
 const x=inspect('hb4020x'),ac=inspect('hb4020ac')
 assert.equal(pv(x.ports).length,4)
 assert.equal(pv(ac.ports).length,0)
 assert.deepEqual(x.ports.ac,ac.ports.ac)
 assert.ok(x.ports.ac[0]>0&&x.ports.pv[0]<0)
})
test('US C-series front sockets in a single row, SE-G5.1 Pro-B in two banks',()=>{
 for(const id of ['us2000c','us3000c','us5000c','seg51prob']){
  const {pin}=inspect(id)
  const power=pin.filter(p=>p[3]===.009&&p[4]===.009)
  assert.equal(power.length,4)
  const unique=i=>new Set(power.map(p=>p[i])).size
  assert.deepEqual([unique(0),unique(1)],id==='seg51prob'?[2,2]:[4,1])
 }
 const pdu=inspect('bosg25pro',Array(5).fill('bosg51pro'))
 assert.ok(pdu.ports.pv[1]>1.5)
 const pack=inspect('bosg51pro')
 near(pack.size.y,.133)
 assert.equal(pack.pin.filter(p=>p[3]===.009&&p[4]===.009).length,2)
 assert.equal(pack.box.filter(p=>p[3]===.017&&p[4]===.011).length,2)
 const s=workshop('expansion')
 try{
  expansionModel(s,'bosg51pro',...batteryCase('bosg51pro'))
  const {size,ports}=s.finish({id:'bosg51pro'},true).userData
  assert.deepEqual(size,pack.size)
  assert.deepEqual(ports,{})
 }finally{s.dispose()}
})
test('SBR096 enclosure and Growatt bases are counted once',()=>{
 near(inspect('sbr096').size.y,.545)
 near(inspect('axe50l').size.y,.165)
 near(inspect('axe50l',['axe50l','axe50l']).size.y,.445)
 const a=inspect('aura5000')
 assert.equal(a.pin.filter(p=>p[0]>.225&&p[3]===.013).length,4)
 assert.deepEqual(Object.keys(a.ports),['ac'])
})
test('E1600 generation one has two recessed inputs and a separate output on the opposite side',()=>{
 const first=inspect('sb1')
 assert.ok(first.ports.pv0[0]<0&&first.ports.pv1[0]<0&&first.ports.dc[0]>0)
 assert.equal(first.ports.ac,undefined)
 const tips=first.lead.filter(([points])=>points.at(-1)[1]<.147).map(([p])=>p.at(-1))
 assert.equal(tips.filter(([x])=>x<0).length,4)
 assert.equal(tips.filter(([x])=>x>0).length,2)
 for(const [id,badge,n] of [['sb2pro','PRO',4],['sb2ac','AC',2],['sb2plus','PLUS',2]]){
  const second=inspect(id),label=name=>second.label.find(([text])=>text===name)
  assert.ok(label('SOLARBANK 2')[2]>label(badge)[2])
  assert.equal(pv(second.ports).length,n)
 }
 for(const id of ['bp1600','bp2700','bp5000']){
  const loose=inspect(id)
  assert.ok(loose.label.some(([word,,,,,,,rot])=>word==='ANKER'&&rot===-Math.PI/2))
 }
})
test('VENUS D head and loose expansion align along the front edge, with four locating rings',()=>{
 const head=inspect('venusdinv'),pack=inspect('venusdext'),set=inspect('venusd',['venusdext'])
 near(head.size.y,.135,.0008)
 near(pack.size.y,.202)
 near(set.size.y,.145+.187,.002)
 const collars=pack.pin.filter(p=>p[3]===.020&&p[6]==='y')
 assert.equal(collars.length,4)
 assert.equal(head.box.filter(b=>b[1]>.10&&b[2]<-.14&&b[3]===.014).length,2)
 assert.ok(set.ports.ac[0]<0&&set.ports.pv0[0]>0)
 assert.ok(head.box.some(b=>b[0]===.128&&b[1]<0&&b[2]===.0325))
 assert.ok(pack.box.some(b=>b[0]===.128&&b[1]>.18&&b[2]===0))
})
test('VENUS D controller preview reuses the catalogued bare MST-HI-2200 head',()=>{
 const item=products().get('51685926240603')
 const before=JSON.stringify(item)
 const {id,model,dispose}=controllerModel(item)
 try{
  assert.equal(id,item.inv.id)
  assert.equal(item.sku,'14005')
  assert.equal(item.controller.sku,item.sku)
  assert.equal(model.userData.variant,item.id)
  assert.deepEqual(controllerMM[id],[480,135,385])
  near(model.userData.size.y,.135,.0008)
  assert.equal(pv(model.userData.ports).length,4)
  assert.ok(model.userData.ports.ac)
  assert.equal(controllerModel({...item,id:'1'+item.id}),null)
  assert.equal(JSON.stringify(item),before)
 }finally{dispose()}
})
test('VENUS C and E 3.0 have stationary feet, E 2.0 rolls, A has a rear data port',()=>{
 for(const id of ['venusc','venuse2','venuse3']){
  const a=inspect(id)
  assert.equal(a.pin.filter(p=>p[6]==='x'&&p[1]===.014&&p[3]===.014).length,id==='venuse2'?4:0)
  assert.equal(a.plate.filter(p=>p.at(-1)==='led').length,7)
  assert.equal(a.pin.filter(p=>p[0]<-.24&&p[3]===.014).length,id==='venuse3'?3:0)
 }
 const a=inspect('venusa')
 assert.ok(a.box.some(b=>b[0]===.027&&b[2]<-.15&&b[3]===.014))
 assert.equal(a.plate.filter(p=>p.at(-1)==='led').length,7)
})
test('B2500 has opposite power and expansion controls, AIO has two output pairs below PV',()=>{
 const b=inspect('b2500d'),a=inspect('aio2400')
 assert.equal(b.plate.filter(p=>p[0]<-.0875&&p[3]===.035).length,2)
 assert.ok(b.pin.some(p=>p[0]>.0875&&p[6]==='x'))
 for(const k of [0,1]){
  assert.ok(a.ports['pv'+k][1]>a.ports['dc'+k][1])
  assert.ok(b.ports['pv'+k][1]<b.ports['dc'+k][1])
 }
})
test('SolarFlow 800, PVHub and Hyper tails remain distinct on bare and mounted controllers',()=>{
 const loose=inspect('sf800inv'),mounted=inspect('sf800',['ab2000l'])
 assert.equal(loose.lead.length,5)
 assert.equal(mounted.lead.length,6)
 assert.ok(loose.ports.ac[0]>.24)
 for(const id of ['pvhub1200','pvhub2000','pvhub1200ab2000','pvhub2000ab1000','pvhub2000s']){
  const a=inspect(id,['ab2000'])
  assert.equal(a.lead.length,7)
  assert.ok(a.ports.pv0[0]<-.275&&a.ports.pv1[0]<-.275&&a.ports.dc[0]>.275)
 }
 const unit=inspect('hyper2000inv'),stack=inspect('hallhyper2000',['ab2000'])
 for(const a of [unit,stack]){
  assert.equal(a.lead.length,9)
  assert.equal(pv(a.ports).length,4)
  assert.ok(a.ports.pv0[0]>0&&a.ports.ac[0]<0)
 }
 near(unit.size.y,.078,.002)
 near(stack.size.y,.376,.002)
 assert.ok(stack.ports.pv0[1]<stack.ports.pv3[1]&&stack.ports.pv3[1]<.298)
 assert.ok(stack.lead.every(([points])=>points.every(([x,y,z])=>y>=0||z<-.110)))
})
test('Low-voltage LB cases have a separate breaker pocket and two wired communications sockets',()=>{
 for(const [id,H] of [['lb6dg3',.533],['lb15dg3',.900],['lb16dg3',.900]]){
  const {size,ports,box,plate}=inspect(id)
  near(size.y,H)
  assert.deepEqual(Object.keys(ports).sort(),['bat+','bat-','com','dc'])
  assert.ok(ports['bat+'][1]>ports['bat-'][1])
  assert.ok(ports.com[0]>0&&ports.com[1]>ports.dc[1])
  assert.ok(plate.some(p=>p[0]<-.2&&p[3]===.082))
  assert.equal(box.filter(b=>b[0]>.19&&b[4]===.008&&b[5]===.012).length,2)
 }
 const pack=inspect('hione8bg3')
 near(pack.size.y,.36)
 assert.deepEqual(Object.keys(pack.ports),['dc'])
 assert.ok(pack.box.some(b=>b[0]===.163&&b[1]>.34&&b[2]===-.051))
})
test('Huawei power modules, tower pitch and isolated E-series packs',()=>{
 for(const [id,h] of [['C0',.240],['C1',.150]]){
  const {size,pin,ports}=inspect(id)
  near(size.y,h,.001)
  assert.deepEqual(ports,{})
  for(const a of [-1,1])assert.ok(pin.some(p=>a*p[0]>.294&&p[6]==='x'))
 }
 for(const [id,h,anchor] of [['luna7s1',.510,.463],['luna14s1',.870,.823],['luna21s1',1.23,1.183],
  ['luna5s0',.6,.485],['luna10s0',.96,.845],['luna15s0',1.32,1.205]]){
  const {size,ports}=inspect(id)
  near(size.y,h)
  near(ports.pv[1],anchor)
  if(id.endsWith('1')){
   near(ports.pv[0],.298)
   near(ports.pv[2],-.042)
  }
 }
 for(const id of ['luna5e0','luna5e1','luna7e1']){
  const {size,ports}=inspect(id)
  near(size.y,.36,.0011)
  assert.deepEqual(ports,{})
 }
})
test('Industrial cabinet retains a 2.1 m body, one relief cover and ten SOC segments',()=>{
 for(const key of ['luna1071s11','luna1612s11','luna2152s10']){
  const {size,box,ports}=inspect(key)
  near(size.y,2.1)
  assert.equal(box.filter(b=>b[1]===1.963&&b.at(-1)==='led').length,10)
  assert.equal(box.filter(b=>b[1]===2.099).length,1)
  near(ports.ac[1],1.4103)
 }
})
test('Jackery vertical poles reverse between PV1 and PV2 while Orbit and ONE use four rows',()=>{
 const jack=inspect('hp2000ultra')
 assert.deepEqual(jack.pvJack.map(a=>a[3]),[-1,1,1,-1])
 assert.ok(jack.ports.pv0[1]>jack.ports.pv1[1])
 assert.ok(jack.ports.ac[0]>0&&jack.ports.ac[2]<-.09)
 assert.equal(jack.plate.filter(p=>p.at(-1)==='led'&&p[1]>.24).length,1)
 for(const key of ['avocadoorbitm','solakonone','conowcbe2000pro','indevolt3000pro']){
  const {size,ports}=inspect(key)
  assert.equal(pv(ports).length,4)
  assert.ok(ports.ac[0]>0&&ports.pv[0]<0)
  const points=pv(ports).map(id=>ports[id])
  assert.ok(points.every((p,i)=>!i||p[1]<points[i-1][1]))
  if(key==='avocadoorbitm'||key==='solakonone'){
   near(size.y,.255,.003)
   assert.ok(points.every(p=>p[2]<-.10))
  }
 }
})
test('M-5.0 rear polarity and CCU, SolMate 3 and MS-A2 AC only, Lyra dual harness',()=>{
 const maxxi=inspect('maxxicharge5v2')
 assert.equal(maxxi.pvJack.length,6)
 for(const [x,,,polarity] of maxxi.pvJack)assert.ok(x*polarity<0)
 assert.ok(maxxi.ports.ac[1]>.4)
 const lyra=inspect('conowlyra2500pro')
 assert.equal(pv(lyra.ports).length,4)
 assert.equal(lyra.lead.length,8)
 assert.equal(lyra.pin.filter(p=>p[6]==='x'&&p[3]===.016).length,2)
 assert.ok(pv(lyra.ports).every(name=>lyra.ports[name][0]>0&&lyra.ports[name][2]<-.125))
 const ms=inspect('msa2'),eet=inspect('solmate3')
 assert.deepEqual(Object.keys(eet.ports),['ac'])
 assert.deepEqual(Object.keys(ms.ports),['ac'])
 near(ms.ports.ac[0],-.2455)
 near(ms.ports.ac[1],.357)
 near(ms.ports.ac[2],-.021)
 near(eet.ports.ac[0],.126)
 near(eet.ports.ac[1],.111)
 assert.ok(eet.plate.some(p=>p[0]>.2&&p[3]===.012&&p[4]===.005))
})
test('T-HS10.2 retains the DC lead while the staggered TBMS sockets and power button face outward',()=>{
 const {systems}=JSON.parse(readFileSync(new URL('../src/lab-catalog.json',import.meta.url)))
 const b=systems.find(s=>s.id==='ths102')
 const hw=makeLabHardware({b})
 try{
  const tower=hw.battery,{units,size,ports}=tower.userData
  assert.deepEqual(units,{ths102:1,tbhs51:2})
  assert.deepEqual(Object.keys(ports),['dc'])
  near(size.y,.621)
  const dc=vec(...ports.dc)
  near(dc.distanceTo(vec(.117125,.550,-.192)),0,1e-6)
  const check=(point,dir)=>{
   const ray=new Raycaster(point.clone().addScaledVector(dir,-.010),dir,0,.020)
   const face=ray.intersectObject(tower,true)[0]
   assert.ok(face)
   near(face.point.distanceTo(point),0,1e-6)
  }
  // Four power contacts, two communication sockets, heater and ground.
  for(const [x,y,inset=0] of [[.119,.154],[.136,.110],[-.106,.154],[-.130,.110],
   [.043,.150,.0005],[0,.150,.0005],[-.043,.150,.0005],[.139,.063,.0005]]){
   check(dc.clone().add(vec(x-.119,y-.154,inset)),vec(0,0,1))
  }
  check(vec(size.x/2,.507,.068),vec(-1,0,0))
  const {label}=inspect('ths102',['tbhs51','tbhs51'])
  assert.deepEqual(label.slice(0,5).map(a=>a[0]),['status','25%','50%','75%','100%'])
  assert.deepEqual(label.filter(a=>a[3]<0).map(a=>a[0]),['BAT+','BAT-','A','B','BMS','COM B','HEAT','GND'])
 }finally{hw.dispose()}
})
test('Four load-bearing pads meet the top pack on every Solarbank 4 and HiBattery stack',async()=>{
 const hooks=registerHooks({load(url,ctx,next){
  if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
  return next(url,ctx)
 }})
 const {retrofitTower}=await import('../src/retrofit-hardware.js').finally(()=>hooks.deregister())
 for(const [id,pack,pitch] of [['solix4','bp2700',.2175],['solix4','bp5000',.310],
  ['hiX','hb4020s',.275],['hiAC','hb4020s',.275]]){
  const hi=pack==='hb4020s'
  for(let n=0;n<=(hi?3:5);n++){
   const tower=retrofitTower(id,n,pack)
   tower.updateMatrixWorld(true)
   const head=tower.children.at(-1),lower=tower.children.at(-2),y=n*pitch
   near(new Box3().setFromObject(head).min.y,y,.00005)
   for(const side of [-1,1])for(const z of hi?[-.065,.065]:[-.0444,.1164]){
    const x=side*(hi?.1934:.1711),edge=hi?.006:.013
    // Sample the centre and the four corners inside each flat sole.
    for(const [dx,dz] of [[0,0],[-.014,-edge],[.014,-edge],[-.014,edge],[.014,edge]]){
     const probe=(part,h,dir)=>{
      const ray=new Raycaster(vec(x+dx,h-dir*.0005,z+dz),vec(0,dir,0),0,.001)
      const hit=ray.intersectObject(part,true)[0]
      assert.ok(hit,id+' / '+pack+' × '+n+' missing support at '+[x+dx,h,z+dz])
      near(hit.point.y,h,.00005)
     }
     probe(head,y,1)
     if(lower)probe(lower,y,-1)
     if(hi)probe(head,y+.006,1)
    }
   }
  }
 }
})
