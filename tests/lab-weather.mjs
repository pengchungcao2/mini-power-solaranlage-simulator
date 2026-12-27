import test from 'node:test'
import assert from 'node:assert/strict'
import c from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,normalize} from '../src/lab-project.js'
import {generate,residual,compare} from '../src/lab-energy.js'
import {observationYear,observationInfo} from '../src/lab-weather.js'
const near=(x,v,t=1e-7)=>assert.ok(Math.abs(x-v)<=t,x+' vs '+v)
for(const [city,annual] of Object.entries({munich:[1240.896,1339.521,1177.2],berlin:[1146.479,1202.257,1126.706],hamburg:[1038.89,1151.397,1037.236]})){
 test('DWD '+city+' 2019 / 2022 / 2024 in unshuffled order',()=>{
  let summer=[]
  for(const [j,weather] of ['dwd2019','dwd2022','dwd2024'].entries()){
   const p=normalize({...defaultLab(c),city,weather,tilt:0,metres:0,otherLoss:0},c)
   const source=observationYear(p)
   assert.equal(source.length,365)
   assert.ok(observationInfo(p).sun<=44)
   near(observationInfo(p).ghi,annual[j],.00051)
   near(source.flatMap(r=>r.profiles[0][0]).reduce((a,b)=>a+b)/1000,annual[j],.00051)
   const runs=compare(p,c).runs
   for(const r of runs)near(residual(r.year),0)
   assert.equal(runs[0].days.length,365)
   const check=new Set()
   for(const [d,day] of source.entries()){
    const [ghi,dhi]=day.profiles[0]
    const v=runs[0].days[d]
    assert.equal(day.doy,d+1)
    if(d===59)assert.equal(v.date,1)
    if(d===59)assert.equal(v.m,2)
    if(d===182)assert.equal(day.utcOffset,2)
    if(d===0)assert.equal(day.utcOffset,1)
    let kwh=0
    for(let i=0;i<18;i++){
     assert.ok(ghi[i]>=dhi[i]&&dhi[i]>=0)
     if(!ghi[i])continue
     const g=ghi[i]*.97,dt=day.air[i]+g/36.2-25,t=Math.log(g/1000)
     kwh+=g/1000*Math.max(0,1-.006756*t-.016444*t*t-dt*(.003015+.000045*t+.000043*t*t))
    }
    near(v.e.solar,kwh)
    check.add(kwh.toFixed(5))
   }
   assert.ok(check.size>345)
   summer.push(runs[0].year.solar)
  }
  assert.ok(summer[1]>summer[0]&&summer[1]>summer[2])
 })
}
test('Station boundary, obstructions and typical weather carry no stale shade',()=>{
 const p={...defaultLab(c),weather:'dwd2024',panels:[{wp:500,angle:0,shade:0,surface:{x:1,y:1,z:0,w:1.13,h:1.9,yaw:0}}]}
 const v=generate(p)
 const box={x:1,y:1,z:1,opacity:1,radius:20,planes:[[1,0,0,10],[-1,0,0,10],[0,1,0,10],[0,-1,0,10],[0,0,1,10],[0,0,-1,5]]}
 const withBox={...p,scenery:[box]}
 const y=generate(withBox)
 assert.ok(y.field[0]<v.field[0]&&y.field[0]>0)
 const old=generate({...withBox,weather:'normal'})
 assert.ok(Number.isFinite(old.field[0]))
 near(generate(withBox).field[0],y.field[0])
})
