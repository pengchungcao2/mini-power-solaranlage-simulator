import test from 'node:test'
import assert from 'node:assert/strict'
import {newOperation,liveMeter,resetOperation} from '../src/operation.js'
import {visualWeather,weatherPreview} from '../src/weather-view.js'
import {startWeatherTrial,weatherTrial,trialRemaining} from '../src/weather-scenarios.js'
import {dayModel} from '../src/energy.js'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,normalize} from '../src/lab-project.js'
import {createLiveCompare} from '../src/lab-live-compare.js'

const config={city:'munich',tilt:30,azimuth:0,weather:'clear',watts:800,
 panels:[{wp:500},{wp:500}],mode:'auto',kwh:2.688,reserve:.1,demand:2400}
test('Visual overrides leave the actual snow event, power curve and meter intact',()=>{
 const s=newOperation(config)
 Object.assign(s,{month:11,date:23,days:205,minute:179})
 const meter=liveMeter(config,s)
 meter.advance(1)
 assert.equal(s.notice.key,'snow')
 assert.equal(meter.read().factor,.85)
 assert.equal(visualWeather(s).fall,1)
 meter.advance(540)
 const before=structuredClone(s),pv=meter.read().net.pv
 assert.ok(pv>0)
 for(const kind of ['clear','rain','snow']){
  assert.equal(visualWeather(s,kind).kind,kind)
  assert.equal(meter.read().net.pv,pv)
  assert.deepEqual(s,before)
 }
 meter.advance(900)
 const mid=visualWeather(s)
 assert.equal(mid.cover,.5)
 assert.equal(mid.fall,0)
 assert.equal(meter.read().factor,1-.15*mid.cover)
 meter.advance(1440)
 assert.equal(s.notice,null)
 assert.equal(visualWeather(s).cover,0)
 assert.equal(meter.read().factor,1)
})

test('An actual event takes precedence over intermittent visual showers in auto',()=>{
 const s={days:0,minute:10,weather:'cloudy'}
 assert.equal(visualWeather(s).kind,'rain')
 assert.equal(visualWeather({...s,minute:100}).kind,'cloudy')
 for(const key of ['fog','hail']){
  const view=visualWeather({...s,notice:{key,start:0,end:20}})
  assert.equal(view.kind,key)
  assert.equal(view.cover,0)
  if(key==='fog')assert.equal(view.mist,.5)
 }
})

test('Preview is visual only, the opt-in meter trial runs exactly 1,440 minutes then restores the original curve',()=>{
 const s=newOperation(config),g={operation:s},view=weatherPreview(),meter=liveMeter(config,s)
 Object.assign(s,{month:5,date:30,days:29,minute:716})
 const original=structuredClone(s),pv=meter.read().net.pv
 const controls=view.controls(g,'monitor')
 for(const name of ['Auto','Sonnig','Bewölkt','Regen','Schnee'])assert.ok(controls.includes(name))
 for(const kind of ['cloudy','snow','rain']){
  assert.ok(view.change('view-'+kind))
  assert.equal(view.read(s).kind,kind)
  assert.equal(meter.read().net.pv,pv)
  assert.deepEqual(s,original)
 }
 assert.ok(view.change('view-test'))
 assert.equal(trialRemaining(s),1440)
 assert.equal(meter.read().net.pv,dayModel({...config,weather:'cloudy'},5).at(s.minute).ac)
 assert.deepEqual(s,original)
 const measured={...original,weather:'cloudy'}
 const comparison=liveMeter(config,measured)
 meter.advance(1439);comparison.advance(1439)
 assert.equal(trialRemaining(s),1)
 const saved=JSON.parse(JSON.stringify(s))
 assert.equal(weatherTrial(saved),undefined)
 assert.equal(liveMeter(config,saved).read().net.pv,dayModel(config,saved.month).at(saved.minute).ac)
 assert.equal(meter.advance(1),true)
 comparison.advance(1)
 for(const key of ['ac','grid','used','feed','loss','stored'])assert.equal(s[key],measured[key])
 assert.equal(weatherTrial(s),undefined)
 assert.equal(view.read(s).kind,'clear')
 assert.equal(meter.read().net.pv,dayModel(config,s.month).at(s.minute).ac)
})

test('Another weather, stopping or resetting the clock clears the trial without erasing a pending incident',()=>{
 const s=newOperation(config),view=weatherPreview()
 s.minute=725
 s.notice={key:'snow',start:700,end:1100}
 const original=structuredClone(s),meter=liveMeter(config,s)
 view.controls({operation:s},'monitor')
 assert.ok(view.change('view-snow'))
 assert.ok(view.change('view-test'))
 const expected=dayModel({...config,weather:'cloudy'},s.month).at(s.minute).ac*.85
 assert.ok(Math.abs(meter.read().net.pv-expected)<1e-8)
 assert.equal(meter.read().factor,1)
 assert.ok(view.change('view-cloudy'))
 assert.equal(view.read(s).kind,'cloudy')
 assert.equal(weatherTrial(s),undefined)
 assert.ok(meter.read().factor<1)
 assert.ok(view.change('view-test'))
 assert.ok(view.change('view-stop'))
 assert.deepEqual(s,original)
 assert.equal(weatherTrial(s),undefined)
 assert.ok(startWeatherTrial(s,'snow'))
 assert.ok(resetOperation({operation:s},2027,1,1,0))
 assert.equal(weatherTrial(s),undefined)
})

test('Live weather is shared, independent of stored games, and does not apply light snow twice',()=>{
 const p=defaultLab(catalog),before=structuredClone(p)
 const live=createLiveCompare(p,catalog)
 assert.ok(live.setStart(2028,6,17,720))
 const day={}
 for(const weather of ['clear','cloudy','rain','snow','normal']){
  assert.equal(normalize({...p,weather},catalog).weather,weather)
  assert.ok(live.setWeather(weather))
  assert.equal(live.elapsed,0)
  assert.equal(live.weather,weather)
  const first=live.lanes[0]
  for(const x of live.lanes){
   assert.equal(x.p.weather,weather)
   assert.equal(x.watts,first.watts)
   assert.equal(x.kWh,0)
  }
  live.finish()
  day[weather]=first.kWh
 }
 assert.equal(day.rain,day.cloudy)
 assert.ok(day.clear>day.cloudy&&day.cloudy>day.snow&&day.snow>0)
 assert.equal(live.setWeather('invalid'),false)
 assert.deepEqual(p,before)
 const snow=defaultLab(catalog)
 snow.incident='snow'
 const storm=createLiveCompare(snow,catalog)
 storm.setStart(2028,1,13,735)
 storm.setWeather('cloudy')
 const clearRoof=storm.lanes[0].frame.trace.available
 storm.setWeather('snow')
 assert.ok(clearRoof>0)
 assert.ok(Math.abs(storm.lanes[0].frame.trace.available-clearRoof)<1e-6)
})
