import test from 'node:test'
import assert from 'node:assert/strict'
import {dayModel, simulate, batteryEfficiency as eta} from '../src/energy.js'
import {GAME_PV_FACTOR} from '../src/yield-factor.js'
import {config, defaultPlan, ready} from '../src/rules.js'
import {regular, footprint} from '../src/layout.js'
import {objectAnchor, objectIssue, sceneryFaces} from '../src/parcel.js'

const near = (a,b) => assert.ok(Math.abs(a-b) < 1e-8, a+' vs '+b)
const sum = values => values.reduce((a,b) => a+b, 0)
function array(count, tree=false) {
  const plan = {...defaultPlan('garden'), count, model:'joly', width:count>4?13:6.4, depth:4,
    tilt:count===4?30:20, city:'munich', azimuth:0}
  plan.layout = regular(plan,count/2)
  if (tree) {
    const f = sceneryFaces(plan).ground
    const shade = objectAnchor(plan,f,{kind:'tree',scale:.9,yaw:0,variant:0},-1.6,(7.8-f.origin.z)/f.up.z)
    assert.equal(objectIssue(plan,shade,footprint),'')
    plan.scenery = [shade]
  }
  assert.ok(ready(plan))
  const c = config({plan, dev:count===4?'solix4':'eco5',
    built:plan.layout.map(({model})=>({model,shade:0})),
    cables:plan.layout.map((_,i)=>Math.floor(4*i/count)+1)})
  assert.equal(c.pvStep,'minute')
  return c
}

function reconcile(c) {
  const {months,year} = simulate(c)
  let generated = 0, used = 0
  for (const [m,month] of months.entries()) {
    const day = dayModel(c,m), end = day.today(1440)
    const daily = day.energy(0,1440)
    const n = month.days
    generated += (end.ac + end.captured) * n
    used += end.used * n
    near(month.pv, (daily.ac + end.captured) * n)
    near(month.pv + month.clipped, sum(daily.panels) * n)
    for (const key of ['grid','feed','used','loss']) near(month[key],end[key]*n)
    for (const [h,row] of month.hours.entries()) {
      const start = h*60, stop = start+60
      const a = day.today(start), b = day.today(stop)
      const slice = day.energy(start,stop)
      near(row.captured,(b.captured-a.captured)*1000)
      near(row.pv-row.captured,slice.ac*1000)
      near(row.pv+row.clipped,sum(slice.panels)*1000)
      near(row.soc,b.soc)
      near(row.battery,row.discharge-row.charge)
      near((b.soc-a.soc)*c.kwh*1000,row.charge*eta-row.discharge/eta)
      near(row.pv+row.battery+row.grid,row.feed+row.load)
      assert.ok(row.captured>=0 && row.captured<=row.charge+1e-8)
      assert.ok(row.pv-row.captured<=c.watts*GAME_PV_FACTOR+1e-8)
      for (const key of ['grid','feed','loss']) near(row[key],(b[key]-a[key])*1000)
    }
  }
  near(year.pv,generated)
  near(year.used,used)
  return year
}

test('hourly station benchmark stays intact while the game clips on the actual minute curve',()=>{
  // Isolate clipping from DC capture. This deliberately extreme limit on a
  // two-row 6 kWp system previously gave the game a 22.99 kWh/year surplus.
  const c = {...array(12,true), weather:'clear', watts:600, dcInputW:0, dcChargeW:0}
  const station = simulate({...c,pvStep:undefined}).year
  const game = reconcile(c)
  near(game.irradiation,station.irradiation)
  near(game.pv+game.clipped,station.pv+station.clipped)
  assert.ok(station.pv-game.pv>22 && station.pv-game.pv<24)
})

test('four-panel annual self-use includes only the charge accepted during each minute',()=>{
  const c = array(4)
  const base = reconcile({...c,dcInputW:0,dcChargeW:0})
  const full = reconcile(c)
  assert.ok(full.pv>base.pv && full.used>base.used)
  near(full.pv+full.clipped,base.pv+base.clipped)
  const paused = reconcile({...c,mode:'direct'})
  near(paused.pv,base.pv)
  assert.ok(paused.used<base.used)
  reconcile({...c,mode:'backup',backupReserve:.85,demand:5600})
})

test('minute report cache isolates mutable results, weather, site, shadows and capacity changes',()=>{
  const c = array(4,true)
  const first = simulate(c)
  const value = first.months[5].hours[12].pv
  first.months[5].hours[12].pv = -1
  near(simulate(c).months[5].hours[12].pv,value)
  const changed = reconcile({...c,kwh:0,demand:1500})
  assert.ok(changed.used<first.year.used)
  const winter = reconcile({...c,city:'hamburg',weather:'cloudy'})
  assert.ok(winter.pv<first.year.pv)
  const clear = reconcile({...c,scenery:null})
  assert.ok(clear.pv+clear.clipped>first.year.pv+first.year.clipped)
  assert.equal(reconcile({...c,fault:'trip'}).pv,0)
  near(simulate(c).year.pv,first.year.pv)
})
