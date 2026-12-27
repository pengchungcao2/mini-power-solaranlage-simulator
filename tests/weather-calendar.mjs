import test from 'node:test'
import assert from 'node:assert/strict'
import {CITIES,PRESETS,dayModel,daysInMonth,laboratoryIrradiation,solarVector} from '../src/energy.js'
import {weatherDay,weatherRecord,historicalProfile} from '../src/weather-history.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import sites from '../src/weather-sites.json' with {type:'json'}
import climate from '../src/weather-climate.json' with {type:'json'}
import normals from '../src/weather-normal.json' with {type:'json'}
import {visualWeather} from '../src/weather-view.js'
import {GAME_PV_FACTOR} from '../src/yield-factor.js'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {pay,quote} from '../src/purchase.js'
import {newOperation,liveMeter} from '../src/operation.js'
import {planEconomics,operationEconomics,comparisonEconomics} from '../src/economics.js'
import {previewRetrofit,retrofitOptions} from '../src/retrofit.js'
import {quoteTest} from '../src/lab-upgrade-quote.js'
import {defaultLab} from '../src/lab-project.js'
import {generate} from '../src/lab-energy.js'
import catalog from '../src/lab-home-catalog.js'

const near=(x,y)=>assert.ok(Number.isFinite(x)&&Math.abs(x-y)<1e-7,x+' ≠ '+y)
const setup={city:'munich',panels:Array.from({length:4},(_,i)=>({wp:500,azimuth:i<2?-35:35,shade:i*.03})),
 tilt:30,watts:800,kwh:2.688,demand:2400,weather:'normal',dcInputW:2200,dcChargeW:2000}
const sum=a=>a.reduce((x,y)=>x+y,0)

test('Dated automatic weather repeats by month and day while previews and explicit weather stay fixed',()=>{
 assert.equal(GAME_PV_FACTOR,.945)
 const june=d=>dayModel(setup,5,d).energy(0,1440).ac
 assert.notEqual(june(1),june(2))
 assert.notEqual(june(25),june())
 near(june(1),june(1))
 assert.deepEqual(dayModel(setup,1,29).energy(0,1440),dayModel(setup,1,28).energy(0,1440))
 assert.equal(weatherDay(2,1),59)
 for(const weather of ['clear','rain','snow','cloudy']){
  const c={...setup,weather}
  for(const d of [1,3,4,25])assert.deepEqual(dayModel(c,0,d).energy(0,1440),dayModel(c,0).energy(0,1440))
 }
})

test('All 27 × 365 daily rows retain irradiation, air temperature and precipitation in site order',()=>{
 assert.equal(PRESETS.length,27)
 assert.equal(normals.length,CITIES.length)
 assert.deepEqual(CITIES.map(c=>c.id),sites.map(c=>c.id))
 for(const [i,{id:city}] of PRESETS.entries()){
  assert.equal(normals[i].length,365)
  let index=0
  for(let m=0;m<12;m++){
   const k=daysInMonth(m),mean=sum(normals[i].slice(index,index+k).map(r=>r[0]))/k
   for(let d=1;d<=k;d++){
    const [ghi,dhi,temp,precip]=normals[i][index++]
    const row=weatherRecord(city,m,d)
    assert.deepEqual([row.ghi,row.dhi,row.temperature,row.precipitation],[ghi,dhi,temp/10,precip/10])
    assert.ok(ghi>=dhi&&dhi>=0&&temp>-500&&temp<500&&precip>=0)
    const expected=precip>=30?(temp<=0?'snow':'rain'):ghi<.7*mean?'cloudy':ghi>1.3*mean?'clear':'normal'
    assert.equal(visualWeather({city,month:m,date:d,weather:'normal'}).kind,expected)
    if(climate[city]){
     const profile=historicalProfile(row,climate[city],m)
     const [g,h]=profile.profiles[0]
     near(sum(g),ghi)
     near(sum(h),dhi)
     assert.ok(g.every((v,k)=>v>=h[k]&&h[k]>=0))
     near((profile.air[10]+profile.air[11])/2,temp/10+(climate[city].maximum[m]-climate[city].mean[m])*Math.cos(Math.PI/24))
    }
   }
   const day=dayModel({...setup,city},m,15),ac=day.energy(0,1440).ac
   const ordinal=(Date.UTC(2025,m,15)-Date.UTC(2025,0,1))/86400000+1
   const utcOffset=sites[i].utc+(sites[i].dst&&m>=3&&m<=9?1:0)
   const expected=solarVector(city,m,732,{doy:ordinal,utcOffset,normal:true})
   near(day.at(732).up,expected.up)
   near(day.at(732).west,expected.west)
   assert.ok(ac>=0&&Number.isFinite(ac))
  }
 }
})

test('Dated game cash flow, original purchase, upgrade and comparison align across 29 February',()=>{
 const plan={...defaultPlan('garden'),count:4,width:9,depth:6,rate:.38,demand:2400,budget:50000}
 ensure(plan)
 const g={plan,dev:'solix',phase:'operation',ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[4,3,2,1]}
 const offer=quote(plan,g.dev,{complete:true,net:6,dc:Array(4).fill(3)})
 offer.checked=true
 g.receipt=pay({...g,phase:'order',planning:true,offer})
 assert.ok(g.receipt)
 g.operation={...newOperation(config(g),'civil'),autoEvents:false}
 const original=structuredClone(g)
 const q=retrofitOptions(g).find(o=>o.id==='pack-bp2700')
 const proposal=previewRetrofit(g,q)
 const planValue=planEconomics(g,g.receipt),operating=operationEconomics(g)
 const upgrade=comparisonEconomics(g,q),live=quoteTest(g,q,true).live
 assert.equal(planValue.days,366)
 near(planValue.annual,operating.annual)
 near(operating.annual,upgrade.before)
 assert.deepEqual(g,original)
 for(const [i,view] of [g,proposal].entries()){
  const cfg=config(view),s=view.operation,meter=liveMeter(cfg,s)
  meter.advance(2*1440+728)
  near(meter.read().sample.ac,dayModel(cfg,5,3).at(728).ac)
  const copy=structuredClone(s)
  meter.advance(1440)
  liveMeter(cfg,copy).advance(1440)
  near(s.stored,copy.stored)
  near(s.ac,copy.ac)
  near(meter.read().sample.ac,dayModel(cfg,5,4).at(728).ac)
  meter.advance(363*1440-728)
  const lane=live.lanes[i]
  assert.equal(lane.frame.weather,visualWeather(s,'auto',cfg.city).kind)
  near(s.used*plan.rate,i?upgrade.after:upgrade.before)
  near(s.used*plan.rate,lane.euros)
  near(s.ac,lane.kWh)
  near(s.stored,lane.stored)
  near(s.grid,lane.frame.grid)
  near(s.grid+s.used,s.load)
  near(s.ac+s.initialStored,s.used+s.feed+s.stored+s.loss)
 }
 near(upgrade.annual,live.lanes[1].euros-live.lanes[0].euros)
})

test('The independent five-minute solver follows the same historical daily profiles',()=>{
 const p={...defaultLab(catalog),metres:0,city:'london'}
 const annual=generate(p),source=laboratoryIrradiation({...p,physics:{
  albedo:p.albedo/100,offset:p.offset,wind:p.wind,otherLoss:p.otherLoss,flush:p.flush}})
 for(let m=0;m<12;m++){
  const month=annual.series.filter(row=>row.m===m)
  assert.equal(month.length,daysInMonth(m))
  assert.equal(source[m].length,daysInMonth(m))
  for(const row of month){
   near(sum(row.byPanel[0]),sum(source[m][row.date-1].byPanel[0]))
   assert.equal(row.weather,weatherRecord(p.city,m,row.date).kind)
  }
 }
})

test('Changing the city replays all lanes at the existing time and preserves load edits and the source project',()=>{
 const p={...defaultLab(catalog),city:'munich'}
 const original=structuredClone(p),live=createLiveCompare(p,catalog)
 assert.ok(live.setWeather('dwd2022'))
 assert.ok(live.setLoad(live.loadPlan[0].id,{enabled:true,start:235,duration:44}))
 live.finish()
 const saved=structuredClone(live.loadPlan),elapsed=live.elapsed,prior=live.lanes[0].kWh
 assert.equal(live.setCity('unknown'),false)
 assert.ok(live.setCity('rome'))
 assert.equal(live.city,'rome')
 assert.equal(live.weather,'normal')
 assert.equal(live.setWeather('dwd2022'),false)
 assert.equal(live.elapsed,elapsed)
 assert.deepEqual(live.loadPlan,saved)
 for(const lane of live.lanes){
  assert.equal(lane.p.city,'rome')
  assert.notEqual(lane.kWh,prior)
  assert.equal(lane.frame.weather,weatherRecord('rome',live.month-1,live.date).kind)
 }
 assert.deepEqual(p,original)
})

test('MAP0 forecasts retain the same device efficiency as the running meter',()=>{
 const plan={...defaultPlan('garden'),count:12,width:16,depth:10,rate:.38,demand:2400,budget:50000}
 ensure(plan)
 const g={plan,dev:'huawei8map0b',phase:'operation',ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:Array.from({length:12},(_,i)=>i<6?1:2)}
 const offer=quote(plan,g.dev,{complete:true,net:6,dc:Array(12).fill(3)})
 offer.checked=true
 g.receipt=pay({...g,phase:'order',planning:true,offer})
 assert.ok(g.receipt)
 const c=config(g)
 assert.ok(c.physics.otherLoss>0)
 const s=g.operation={...newOperation(c,'civil'),autoEvents:false}
 const projected=planEconomics(g,g.receipt),operating=operationEconomics(g)
 liveMeter(c,s).advance(projected.days*1440)
 near(s.used*plan.rate,projected.annual)
 near(s.used*plan.rate,operating.annual)
})

test('Every point of the 46 × 37 grid and all nine outermost regions have daily weather and local solar clocks',()=>{
 const columns=46,rows=37,start=27,end=start+columns*rows
 const grid=sites.slice(start,end)
 assert.equal(sites.length,1738)
 assert.equal(grid.length,1702)
 assert.equal(sites.slice(end).length,9)
 assert.deepEqual([grid[0].id,grid[0].lat,grid[0].lon],['eu0001',70.5,-10.5])
 assert.deepEqual([grid.at(-1).id,grid.at(-1).lat,grid.at(-1).lon],['eu1702',34.5,34.5])
 assert.equal(new Set(sites.map(row=>row.id)).size,sites.length)
 for(const [index,site] of sites.slice(start).entries()){
  assert.ok(Number.isFinite(site.utc)&&typeof site.dst==='boolean')
  const records=normals[index+start],months=climate[site.id]
  assert.equal(records.length,365)
  assert.equal(months.months.length,12)
  assert.ok(months.mean.every(Number.isFinite)&&months.maximum.every(Number.isFinite))
  for(const sample of months.months){
   assert.ok(sample.days>0&&sample.profiles.length===3)
   assert.ok(sample.profiles.every(pair=>pair.length===2&&pair.every(series=>series.length===18&&series.every(Number.isFinite))))
  }
  let cursor=0
  for(let m=0;m<12;m++)for(let d=1;d<=daysInMonth(m);d++){
   const raw=records[cursor++],actual=weatherRecord(site.id,m,d)
   assert.ok(raw.length===4&&raw.every(Number.isInteger)&&raw[0]>=raw[1]&&raw[1]>=0&&raw[2]>-800&&raw[2]<600&&raw[3]>=0)
   assert.ok(actual.doy===cursor&&actual.ghi===raw[0]&&actual.dhi===raw[1]&&
    actual.temperature===raw[2]/10&&actual.precipitation===raw[3]/10)
  }
  assert.deepEqual(weatherRecord(site.id,1,29),weatherRecord(site.id,1,28))
  const m=index%12,d=1+index%28,ordinal=(Date.UTC(2025,m,d)-Date.UTC(2025,0,1))/86400000+1
  const utcOffset=site.utc+(site.dst&&m>=3&&m<=9?1:0)
  const expected=solarVector(site.id,m,732,{doy:ordinal,utcOffset,normal:true})
  const dated=dayModel({...setup,city:site.id},m,d).at(732)
  near(dated.up,expected.up)
  near(dated.west,expected.west)
  assert.ok(Number.isFinite(dated.ac)&&dated.ac>=0)
 }
 // A handful of dated curves covers the outer corners and polar extremes.
 // Avoid materializing a year of inverter traces for every grid point.
 for(const site of [grid[0],grid[columns-1],grid.at(-columns),grid.at(-1),...sites.slice(end)]){
  const c={...setup,city:site.id}
  for(const month of [0,5,11]){
   const day=dayModel(c,month,21),total=day.energy(0,1440).ac
   near(sum(Array.from({length:1440},(_,i)=>day.minutePower(i)))/60000,total)
   assert.ok(total>=0&&Number.isFinite(total))
   if(site.lat>69&&month===11)near(total,0)
   if(month===5)assert.ok(total>0)
   if(site.lat<0&&month!==0)assert.equal(day.at(720).south<0,month===5)
  }
 }
})

test('A sub-hour day after polar night retains its recorded energy entirely above the horizon',()=>{
 const city='eu0093',date=14
 const c={city,panels:[{wp:500}],tilt:0,watts:800}
 const day=dayModel(c,0,date)
 assert.ok(weatherRecord(city,0,date).ghi>0)
 let lit=0,integral=0
 for(let t=0;t<1440;t++){
  const sample=day.at(t)
  if(sample.up>0)lit++
  else assert.equal(sample.ac,0)
  integral+=day.minutePower(t)/60000
 }
 assert.ok(lit>0&&lit<60)
 assert.ok(integral>0)
 near(day.energy(0,1440).ac,integral)
})
