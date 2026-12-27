import test from 'node:test'
import assert from 'node:assert/strict'
import {Euler,Vector3} from 'three'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import pvlib from '../research/labor27/pvlib-annual.json' with {type:'json'}
import {CITIES,solarVector} from '../src/energy.js'
import {observationYear} from '../src/lab-weather.js'
import {defaultLab,normalize} from '../src/lab-project.js'
import {spatialPlan} from '../src/lab-spatial.js'
import {playback} from '../src/lab-playback.js'
import {daylight} from '../src/lab-daylight.js'
import {compare,generate} from '../src/lab-energy.js'

const near=(x,y,tol=1e-8)=>assert.ok(Math.abs(x-y)<=tol,`${x} vs ${y}`)
const rad=x=>x*Math.PI/180
const base=defaultLab(catalog)
const standard={...base,city:'munich',site:'garden',weather:'dwd2022',rigs:base.rigs.slice(0,1)}
const june21=171
const onePanel=(angle=0)=>({wp:500,model:'joly',angle,shade:0})

test('Station 05404 UTC midpoints agree with DWD ZENIT across winter and summer',()=>{
 // MESS_DATUM is the interval end in UTC. ZENIT is the midpoint.
 // stundenwerte_ST_05404_row.zip, file produkt_st_stunde_19610101_20261130_05404.txt
 const data=observationYear(standard)
 for(const [month,date,endHour,endMinute,zenith,offset] of [
   [2,11,11,27,62.71,1],[6,21,11,15,25.66,2],[11,3,10,56,63.87,1],[12,21,11,11,72.15,1]
 ]){
  const day=(Date.UTC(2022,month-1,date)-Date.UTC(2022,0,1))/86400000
  assert.equal(data[day].utcOffset,offset)
  const minute=60*(endHour+offset)+endMinute-30
  const v=solarVector('munich',month-1,minute,data[day])
  near(Math.acos(v.up)*180/Math.PI,zenith,.8)
  assert.ok(v.west<0 && v.south>0)
 }
 // Summer time at solar noon, including the first day after the change.
 for(const [year,march,october] of [[2019,31,27],[2022,27,30],[2024,31,27]]){
  const days=observationYear({...standard,weather:'dwd'+year})
  const mar=31+28+march-1,oct=273+october-1
  assert.deepEqual([mar-1,mar,oct-1,oct].map(i=>days[i].utcOffset),[1,2,2,1])
 }
})

test('Directional light follows DWD direct horizontal energy, independently of module and property',()=>{
 // True solar 11:30 at station 05404, local CET/CEST minutes, GHI and
 // diffuse hourly energy in J/cm². The archived time is rounded to a minute.
 const data=observationYear(standard)
 for(const [d,mid,ghi,dhi] of [[41,717,157,39],[171,765,262,178],[306,686,86,85],[354,701,49,48]]){
  const y=solarVector('munich',0,mid,data[d]).up
  const {beam}=daylight(standard,d,mid-2.5,{y})
  near(beam,(ghi-dhi)/(.36*850*y),.01)
 }
 const at=(p,hour)=>{
  const {sun,minute}=playback(p,0,{}).at(june21,hour*12)
  const {beam,sky}=sun
  assert.deepEqual({beam,sky},daylight(p,june21,minute,sun))
  return {beam,sky}
 }
 const bright=at(standard,17),dim=at({...standard,weather:'dwd2024'},17)
 assert.ok(bright.beam>.8 && dim.beam<.02 && bright.sky>dim.sky && dim.sky>=.88)
 assert.deepEqual(at({...standard,shadow:100,azimuth:90,tilt:90},17),bright)
 assert.deepEqual(at({...standard,weather:'normal'},17),{beam:1,sky:1})
 assert.deepEqual(at(standard,0),{beam:0,sky:1})
})

test('Scene incidence equals compass incidence for tilted panels on a rotated property',()=>{
 // The rendered glass is local +Z, angle applied around Y after tilt.
 const p={...standard,azimuth:-30,spread:37,tilt:55,
  panels:[onePanel(-23),onePanel(18)],rigs:[standard.rigs[0],
   {...standard.rigs[0],study:{azimuth:90,tilt:90,panels:[{index:1,angle:53}]}}]}
 const observations=observationYear(p)
 for(const [i,run] of compare(p,catalog).runs.entries()){
  const clock=playback(p,i,run),layout=spatialPlan(clock.p)
  const desired=i?[30,180]:[-90,25]
  for(const [day,m] of [[0,0],[june21,5],[270,8],[364,11]]){
   for(const step of [0,96,144,204,287]){
    const {sun,trace,perPanel}=clock.at(day,step)
    const ray=new Vector3(sun.x,sun.y,sun.z)
    near(ray.length(),1)
    near(perPanel[0]+perPanel[1],trace.available)
    if(step===0 || step===287)near(trace.available,0)
    const v=solarVector(p.city,m,step*5+2.5,observations[day])
    for(const [j,item] of layout.panels.entries()){
     const normal=new Vector3(0,0,1).applyEuler(new Euler(rad(item.tilt-90),rad(item.yaw),0,'YXZ'))
     const t=rad(i?90:55),a=rad(desired[j])
     const expected=v.up*Math.cos(t)+(v.south*Math.cos(a)+v.west*Math.sin(a))*Math.sin(t)
     near(normal.dot(ray),expected)
    }
   }
  }
 }
})

test('An east wall shades an east glass face after spread, panel edit or study rotation',()=>{
 // An opaque wall centred 3 m to the east. The direct morning ray cannot
 // reach the module but there is still diffuse and ground-reflected light.
 const wall={x:-3,y:4,z:0,opacity:1,radius:14,planes:[
  [1,0,0,.2],[-1,0,0,.2],[0,1,0,4],[0,-1,0,4],[0,0,1,12],[0,0,-1,12]]}
 const surface={x:0,y:1,z:0,w:1.9,h:1.13,yaw:0}
 const setup=(angle=0,spread=0,yaw=0,options={})=>normalize({...standard,tilt:90,
  panels:[{...onePanel(angle),surface:{...surface,yaw}}],spread,strings:1,scenery:[wall],...options},catalog)
 const clear=generate(setup(-90,0,-90,{scenery:[]}))
 const correct=generate(setup(-90,0,-90))
 const sample=result=>result.series[june21].gross[8*12]
 // The wall blocks the direct beam only. The DWD diffuse horizontal
 // component, including the circumsolar contribution, remains available.
 // On June 21 at 08:00 it and ground reflection leave about 90 of 286 W.
 near(sample(clear),285.60,.1)
 near(sample(correct),89.92,.1)
 assert.ok(correct.field[0]<clear.field[0]*.6)
 for(const q of [setup(0,90),setup(-90)]){
  const snapshot=structuredClone(q),result=generate(q)
  near(sample(result),sample(correct))
  near(result.field[0],correct.field[0])
  assert.deepEqual(q,snapshot)
 }
 const trial=setup(0,0,0,{rigs:[{...standard.rigs[0],study:{panels:[{index:0,angle:-90}]}}]})
 const run=compare(trial,catalog).runs[0]
 // In a saved study the mount can be repositioned. At yaw -90° the
 // glass of the 30 mm panel sits 15 mm to the east of the new centre.
 const panel=spatialPlan(playback(trial,0,run).p).panels[0]
 const remounted=setup(-90,0,-90)
 Object.assign(remounted.panels[0].surface,{x:panel.x-.015,y:panel.y,z:panel.z})
 near(run.field[0],generate(remounted).field[0])
 const frame=playback(trial,0,run).at(june21,96)
 // The glass receives the original irradiance. Replay distributes the
 // adjusted scenario watts over the same physical panel geometry.
 near(frame.trace.w,sample(correct))
 near(frame.perPanel[0],frame.trace.available)
 near(frame.trace.available,frame.trace.w-frame.trace.pvAC*(1/.945-1))
})

test('Horizontal panels ignore heading, east/west panels exchange morning and evening advantage',()=>{
 const group=tilt=>generate({...standard,tilt,panels:[0,-90,90,180].map(onePanel)})
 const flat=group(0)
 for(const kwh of flat.field)near(kwh,flat.field[0])
 const tilted=group(30)
 const [s,e,w,n]=tilted.field
 assert.ok(s>flat.field[0] && s>Math.max(e,w) && n<Math.min(e,w))
 const morning=[0,0],evening=[0,0]
 for(const day of tilted.series)for(let i=0;i<2;i++){
  const watts=day.byPanel[i+1]
  for(let k=0;k<11*12;k++)morning[i]+=watts[k]/12000
  for(let k=16*12;k<288;k++)evening[i]+=watts[k]/12000
 }
 assert.ok(morning[0]>morning[1] && evening[1]>evening[0])
})

test('All 72 unshaded DC totals reproduce the stored station study and stay near pvlib PVWatts',t=>{
 // This is a cross-model regression. The reference uses the same DWD feed
 // as the lab and does not establish accuracy on any particular home.
 assert.equal(pvlib.tests.length,72)
 const cases=new Set(),diffs=[]
 for(const {city,lat,lon,year,tilt,azimuth,kwh,pvlib_pvwatts} of pvlib.tests){
  const site=CITIES.find(s=>s.id===city)
  near(site.lat,lat);near(site.lon,lon)
  cases.add([city,year,tilt,azimuth].join('/'))
  const p={...standard,weather:'dwd'+year,city,tilt,azimuth,strings:1,wind:1.5,
   otherLoss:5,albedo:20,panels:[{...onePanel(),wp:1000}],scenery:[]}
  const value=generate(p).field[0]
  near(value,kwh,1e-5)
  diffs.push(Math.abs(value/pvlib_pvwatts-1)*100)
 }
 assert.equal(cases.size,72)
 diffs.sort((a,b)=>a-b)
 const median=(diffs[35]+diffs[36])/2,maximum=diffs[71]
 t.diagnostic(`pvlib ${pvlib.version} | median absolute difference ${median.toFixed(3)}%, max ${maximum.toFixed(3)}%`)
 assert.ok(median<2.1 && maximum<4.2)
})
