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
 const s=workshop(id),pin=[],jack=[]
 for(const [key,calls] of Object.entries({pin,jack})){
  const draw=s[key]
  s[key]=(...args)=>{calls.push(args);return draw(...args)}
 }
 try{
  if(battery)batteryModel(s,{key:id,packs:[],spec:product})
  else inverterModel(s,product)
  const {size,ports}=s.finish({id}).userData
  const mm=[size.x,size.y,size.z].map(x=>Math.round(x*1000))
  assert.ok(mm.every(x=>Number.isFinite(x)&&x>0),id)
  return {pin,jack,mm,ports}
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
