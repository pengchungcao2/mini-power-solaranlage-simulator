// node --test tests/hardware-terminals.mjs
// Inspect the actual drawing calls as well as the assembled Three.js mesh.
// Neither the electrical simulation nor a browser is needed for these checks.
import {readFileSync} from 'node:fs'
import assert from 'node:assert/strict'
import {test} from 'node:test'
import {workshop} from '../src/lab-hardware-geometry.js'
import {inverterModel,batteryCase,batteryModel} from '../src/lab-hardware-models.js'

const catalog=JSON.parse(readFileSync(new URL('../src/lab-catalog.json',import.meta.url)))
function inspect(id,battery=false){
 const product=(battery?catalog.batteries:catalog.inverters).find(item=>item.id===id)
 assert.ok(product,id)
 const s=workshop(id),pin=[],jack=[],box=[]
 for(const [key,calls] of Object.entries({pin,jack,box})){
  const draw=s[key]
  s[key]=(...args)=>{calls.push(args);return draw(...args)}
 }
 try{
  if(battery)batteryModel(s,{key:id,packs:[],spec:product})
  else inverterModel(s,product)
  const {size,ports}=s.finish({id}).userData
  const mm=[size.x,size.y,size.z].map(x=>Math.round(x*1000))
  assert.ok(mm.every(x=>Number.isFinite(x)&&x>0),id)
  return {pin,jack,box,mm,ports}
 }finally{s.dispose()}
}
function clear(id,collars){
 for(const [i,[side,x,y,r]] of collars.entries()){
  for(const [other,u,v,t] of collars.slice(i+1)){
   if(side===other)assert.ok(Math.hypot(u-x,v-y)>=r+t,id+' has overlapping connector collars')
  }
 }
}

// Huawei input counts, including the 7 × 3 MG0 and 4/5/5/4/5/5 H1.
// https://solar.huawei.com/dam/asset/view/d139d301153e4d72a3b775ce835e4c48.pdf
// https://solar.huawei.com/admin/asset/v1/pro/view/2240264b9371408fb43b5a70eb0672de.pdf
for(const [pairs,models] of [
 [4,'sun12mb0 sun15mb0 sun17mb0 sun20mb0 sun25mb0 sun17m5'],
 [8,'sun30mc0 sun40mc0 sun50mc0 sun36m3'],
 [20,'sun100m2 sun115m2spd2 sun115m2spd12'],
 [21,'sun2000x150mg0'],[12,'sun5000x150mg0'],[28,'sun330h1']
])for(const id of models.split(' '))test(id+' underside PV pairs and AC clearance',()=>{
 const {pin,ports}=inspect(id)
 const vertical=pin.filter(p=>p[1]<0&&p[6]==='y')
 const sleeves=vertical.filter(p=>p[3]===.009)
 const tips=vertical.filter(p=>p[3]===.007)
 assert.equal(sleeves.length,2*pairs)
 assert.deepEqual(tips.map(([x,,z])=>[x,z]),sleeves.map(([x,,z])=>[x,z]))
 const ac=vertical.filter(p=>p[3]===.021)
 assert.equal(ac.length,1)
 clear(id,[...sleeves,...ac].map(([x,,z,r])=>[0,x,z,r]))
 assert.ok(ports.pv&&ports.ac)
})

// Hoymiles HM/HMT four- and six-input variants, first-generation SolarFlow
// 800 Pro (4 × 660 W) and its two-input sibling.
for(const [id,pairs] of [
 ['hm1500',4],['hmt16004t',4],['hmt18004t',4],['hmt20004t',4],['hmt22506t',6],
 ['sf800pro',4],['sf800plus',2]
])test(id+' PV lead pairs and collar separation',()=>{
 const {jack,ports}=inspect(id,id.startsWith('sf'))
 assert.equal(jack.filter(j=>j[5]==='pv').length,2*pairs)
 // The widest ring in workshop.jack() is 1.35 times the nominal radius.
 clear(id,jack.map(([,y,z,side,r])=>[side,y,z,1.35*r]))
 assert.ok(ports.pv&&ports.ac)
})

// Felicitysolar EU catalogue 2026 pp. 16–19 and Appendix I of each
// model guide. Compare upright external dimensions including wheels/lens.
for(const [id,...mm] of [
 ['fla48206wg1eu',450,787,249],['flb48230wg1h',450,683,258],
 ['flb48100wg1h',450,650,174],['fla48230eu',450,783,274],
 ['fla48280tg2eu',435,880,247],['fla48460tg2eu',570,980,250],
 ['flb48314tg1h',450,895,235],['fla48280eu',480,1100,300],
 ['flb48314tg1',450,895,235]
])test(id+' W/H/D in mm',()=>{
 assert.deepEqual(batteryCase(id).map(v=>Math.round(v*1000)),mm)
 assert.deepEqual(inspect(id,true).mm,mm)
})

// Compare the casting, not the height including its hanger and cables.
for(const [id,width,height] of [
 ['hm600',250,170],['hm1500',280,176],['hms3501t',164,182],
 ['hms8002t',261,180],['hmt16004t',326,222],['hmt22506t',330,250],
 // HF-800-WB §3.2, p. 7: 182.5 mm includes the 45 mm hanger.
 ['mit40008t',395.5,261.5],['hf800wb',213,137.5]
])test(id+' case excluding its mounting ears',()=>{
 const {box}=inspect(id)
 assert.ok(box.some(b=>Math.abs(b[3]*1000-width)<.01&&Math.abs(b[4]*1000-height)<.01),id)
})

for(const [id,count] of [['stream800',2],['mi80',2],['evt2000se',4]])
 test(id+' downward-facing collars and side grid lead',()=>{
  const {pin,jack,ports}=inspect(id)
  const tips=pin.filter(p=>p[1]<0&&p[6]==='y'&&p[3]===.009)
  assert.equal(tips.length,count*2)
  assert.equal(new Set(tips.map(p=>p[0])).size,count*2)
  assert.equal(jack.filter(p=>p[5]==='ac').length,1)
  assert.ok(ports.ac&&ports.pv)
 })

for(const [id,n] of [
 ['verto15',4],['verto30',8],['verto25plus',6],['sun10lp3',4],
 ['sun20lp3',4],['sh10tv11',3],['ivgm15klp3g1',4],['x3ult30afci',6],
 ['mht50k100',8],['x3hyb10g4',3],['gen246plussc',3]
])test(id+' number of physical PV pairs',()=>{
 const points=inspect(id).pin.filter(p=>p[1]<0&&p[6]==='y'&&p[3]===.009)
 assert.equal(points.length,n*2)
 for(let i=0;i<points.length;i++)for(let j=0;j<i;j++)
  assert.ok(Math.hypot(points[i][0]-points[j][0],points[i][2]-points[j][2])>=.018,id)
})

test('SE-F5 Pro-C has twin positive and twin negative posts and three data sockets',()=>{
 const {pin,box}=inspect('sef5proc',true)
 const posts=pin.filter(p=>p[3]===.009&&p[4]===.013&&p[6]==='y')
 assert.equal(posts.length,4)
 for(const side of [-1,1]){
  const pair=posts.filter(p=>Math.sign(p[0]-.116)===side)
  assert.deepEqual(pair.map(p=>p[2]).sort((a,b)=>a-b),[-.014,.014])
  for(const p of pair)assert.equal(p[5]===0xb33e30,side===-1)
 }
 assert.equal(box.filter(b=>b[0]<0&&b[3]===.013&&b[5]===.010).length,3)
})

test('Loose battery layers show the case rather than a duplicated controller',()=>{
 const solax=inspect('tbhs51',true),growatt=inspect('apx50pb1',true)
 assert.ok(Math.abs(solax.mm[1]-242)<=1)
 assert.equal(batteryCase('tbhs51')[1],.168)
 assert.ok(solax.box.some(b=>b[0]<0&&b[1]>.19&&b[2]<0))
 assert.equal(growatt.pin.filter(p=>p[6]==='z'&&p[7]==='glass').length,0)
 assert.equal(growatt.pin.filter(p=>p[6]==='y'&&p[3]===.011).length,6)
 assert.equal(growatt.box.filter(b=>b[3]===.002&&b[4]>.28).length,2)
 const s=workshop('ths102')
 try{
  batteryModel(s,{key:'ths102',packs:['tbhs51','tbhs51'],spec:{}})
  const {size}=s.finish({id:'ths102'}).userData
  assert.ok(Math.abs(size.y-.621)<.001)
 }finally{s.dispose()}
})
