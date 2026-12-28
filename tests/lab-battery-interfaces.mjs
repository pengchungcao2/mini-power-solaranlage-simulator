// node --test tests/lab-battery-interfaces.mjs
// Measure the assembled lab geometry and inspect connector and display calls.
// No WebGL, canvas or remote files needed.
import assert from 'node:assert/strict'
import {test} from 'node:test'
import {readFileSync} from 'node:fs'
import {workshop} from '../src/lab-hardware-geometry.js'
import {batteryModel,batteryCase,batteryWidth,expansionModel} from '../src/lab-hardware-models.js'

const {batteries,systems}=JSON.parse(readFileSync(new URL('../src/lab-catalog.json',import.meta.url)))
function draw(key,packs=[],standalone=false){
 const spec=batteries.find(p=>p.id===key)||systems.find(p=>p.id===key)
 assert.ok(spec,key)
 const s=workshop(key),calls={pin:[],box:[],lead:[],display:[],plate:[]}
 for(const [role,list] of Object.entries(calls)){
  const draw=s[role]
  s[role]=(...args)=>{list.push(args);return draw(...args)}
 }
 try{
  if(standalone)expansionModel(s,key,...batteryCase(key))
  else batteryModel(s,{key,spec,packs})
  const obj=s.finish({id:key}),{size,ports}=obj.userData
  const mm=[size.x,size.y,size.z].map(x=>x*1000)
  for(const mesh of obj.children){
   const buffer=mesh.geometry.attributes.position
   for(const v of buffer.array)assert.ok(Number.isFinite(v),key)
  }
  for(const [x,y,z] of Object.values(ports))assert.ok(
   Math.abs(x)<=size.x/2+.001&&y>=0&&y<=size.y+.001&&Math.abs(z)<=size.z/2+.001,key+' terminal outside case')
  assert.ok(!ports.ac&&!ports.pv,key+' has a fictitious inverter terminal')
  return {...calls,ports,mm}
 }finally{s.dispose()}
}
function dims(actual,expected){
 expected.forEach((v,i)=>assert.ok(Math.abs(v-actual[i])<=.51,actual+' vs '+expected))
}
function polar({ports}){
 assert.ok(ports.dc&&ports['bat+']&&ports['bat-'])
 assert.notDeepEqual(ports['bat+'],ports['bat-'])
}

for(const id of ['fla48206wg1eu','fla48230eu','fla48280eu','fla48280tg2eu','fla48460tg2eu']){
 test(id+' terminal face and display clearance',()=>{
  const item=draw(id)
  polar(item)
  const {display,mm,ports}=item
  assert.equal(display.length,1)
  assert.ok(ports.com)
  if(id.includes('tg2'))assert.ok(ports.dc[2]<-.49*mm[2]/1000)
  else assert.ok(ports.dc[1]>.99*mm[1]/1000)
  if(id==='fla48280eu')assert.equal(display[0][5],-Math.PI/2)
  else{
   // A previous shell reached past the face and covered the lens.
   const lens=item.pin.find(p=>p[6]==='z'&&p[7]==='glass'&&p[3]>.06)
   assert.ok(lens)
   for(const [x,y,z,w,h,d] of item.box)if(Math.abs(x)<w/2&&Math.abs(y-lens[1])<h/2)
    assert.ok(z+d/2<lens[2]+lens[4]/2,id+' buried lens')
  }
 })
}

for(const id of ['flb48100wg1h','flb48230wg1h','flb48314tg1h','flb48314tg1']){
 test(id+' sloping power and communications bay',()=>{
  const item=draw(id)
  polar(item)
  const {ports}=item
  const sockets=['bat+','bat-','com0','com1'].map(name=>ports[name])
  for(const [i,[x,y,z]] of sockets.entries()){
   assert.ok(Math.abs(x+y-sockets[0][0]-sockets[0][1])<1e-6)
   for(const [a,b,c] of sockets.slice(0,i))assert.ok(Math.hypot(x-a,y-b,z-c)>.028)
  }
 })
}
test('LUX-E-48100LG04 projecting handles, left terminal bay and four data sockets',()=>{
 const id='luxe48100lg04',item=draw(id)
 dims(item.mm,[474,665,175])
 assert.equal(batteryCase(id)[0],.44)
 assert.equal(batteryWidth(id),.474)
 polar(item)
 assert.ok(item.ports.dc[0]<-.22)
 assert.equal(item.pin.filter(p=>p[0]<-.22&&p[3]===.013&&p[6]==='x').length,4)
})

test('T-BAT H 5.8 V2 and HV11550 V2 only the master has a status window',()=>{
 for(const id of ['tbat58v2','hv11550v2']){
  const master=id==='tbat58v2',item=draw(id)
  dims(item.mm,[474,master?708:647,193])
  assert.equal(item.pin.filter(p=>p[7]==='led').length,master?5:0)
  assert.equal(item.pin.filter(p=>p[6]==='x'&&p[3]===.014).length,4)
  assert.equal(item.pin.filter(p=>p[6]==='x'&&p[3]===.018).length,2)
  if(master)polar(item)
  else dims(draw(id,[],true).mm,[474,647,193])
 }
 const packs=Array(3).fill('hv11550v2'),row=draw('tbat58v2',packs)
 dims(row.mm,[2946,708,193])
 assert.ok(Math.abs(batteryWidth('tbat58v2',packs)-2.946)<1e-6)
 assert.equal(row.lead.length,3*3+1)
 assert.equal(row.pin.filter(p=>p[7]==='led').length,5)
})

test('TB-HS51 contact alignment, seated pitch and projecting plug',()=>{
 const pack=draw('tbhs51',[],true)
 dims(pack.mm,[600,241.8,376])
 const contacts=pack.pin.filter(p=>p[6]==='y')
 const footprint=list=>list.map(([x,,z,r])=>[x,z,r])
 const upper=contacts.filter(p=>p[1]>.24),lower=contacts.filter(p=>p[1]<.002)
 assert.equal(upper.filter(p=>p[3]===.006).length,4)
 assert.equal(upper.filter(p=>p[3]===.0025).length,6)
 assert.deepEqual(footprint(upper),footprint(lower))
 const tower=draw('ths102',['tbhs51','tbhs51'])
 assert.ok(Math.abs(tower.mm[1]-621)<1)
 assert.ok(!tower.pin.some(p=>p[6]==='y'&&p[1]>.24))
})

for(const [id,n] of [['apx5p',1],['apx10p',2],['apx15p',3],['apx50pb1',1]]){
 test(id+' APX 5.0P-B1 links and controller count',()=>{
  const pack=id==='apx50pb1',item=draw(id,[],pack)
  dims(item.mm,[690,pack?295:70+295*(n+1),185])
  assert.equal(item.pin.filter(p=>p[6]==='y'&&p[3]===.011).length,n*6)
  assert.equal(item.display.length,pack?0:1)
  if(!pack)polar(item)
 })
}
test('APX 10P with four additional modules retains a single controller',()=>{
 const tower=draw('apx10p',Array(4).fill('apx50pb1'))
 dims(tower.mm,[690,2135,185])
 assert.equal(tower.pin.filter(p=>p[6]==='y'&&p[3]===.011).length,36)
 assert.equal(tower.display.length,1)
})
for(const id of ['hbp50','hbp80'])test(id+' bare Haier module includes a shrouded right-front docking block',()=>{
 const item=draw(id)
 dims(batteryCase(id).map(v=>v*1000),[767,270,260])
 dims(item.mm,[767,292,260]) // includes the estimated 22 mm shroud
 const [x,y,z]=item.ports.dc
 assert.ok(x>0&&z>0&&y>.27)
 assert.ok(item.box.some(p=>Math.abs(p[0]-x)<.001&&p[1]<.005&&Math.abs(p[2]-z)<.001))
 assert.equal(item.display.length,0)
})
