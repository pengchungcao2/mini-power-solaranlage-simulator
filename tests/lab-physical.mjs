// Run with node --test tests/lab-physical.mjs. No renderer or network required.
import { test } from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with { type: 'json' }
import evidence from '../src/lab-evidence.json' with { type: 'json' }
import { newRig, normalize, version, dailyWh, fromGame } from '../src/lab-project.js'
import { lookup, pointsFor, resolveRig } from '../src/lab-efficiency.js'
import { checkRoundTrip,fieldRows } from '../src/lab-field.js'
import { generate, demandCurve, trial, compare } from '../src/lab-energy.js'

const near = (x, y, tol = 1e-8) =>
  assert.ok(Number.isFinite(x) && Math.abs(x - y) <= tol, x + ' differs from ' + y)
const total = (list, fn = x => x) => list.reduce((v, x) => v + fn(x), 0)
const kWh = watts => total(watts) / 12 / 1000
// Acceptance value independent of the production constant.
const yieldFactor = .945
const rig = (bat = '', route = 'auto', extra = {}) => ({
  ...newRig('hms8002wb', bat), route, ...extra
})
const project = (inputs = {}) => normalize({
  version, city: 'munich', panels: [{wp: 500}, {wp: 500}], home: [], rigs: [rig()],
  demand: 2400, rate: .35, tariff: .08, reserve: 0, limit: 800, ...inputs
}, catalog)

// Synthetic days isolate metering boundaries from the solar model. All powers
// are mean watts at the panel, cable and household. Month is zero-based.
function day(pv, load, m = 0, date = 1, cable = () => 0) {
  const curve = f => Float64Array.from({ length: 288 }, (_, t) => f(t))
  return { m, date, gross: curve(pv), load: curve(load), wire: curve(cable) }
}
function run(p, r, ...series) {
  const resolved = resolveRig(p,r,catalog)
  // Synthetic power traces specify their own inverter efficiency, even when
  // the real device receives a new measurement in a future source update.
  resolved.direct = lookup('bench-no-device', 'inv', p.etaInv)
  return trial(p, resolved, {series})
}
const custom = (route, extra) => rig('custom', route, {
  capacity: 2, charge: 2000, discharge: 1000, manual: 81, ...extra
})

// Independent meter identities. Avoid using the implementation's residual().
function ledger(e, p) {
  for (const [k,v] of Object.entries(e)) {
    assert.ok(Number.isFinite(v), k)
    if (k !== 'euros' && k !== 'change') assert.ok(v >= -1e-9, k)
  }
  near(e.charge - e.out, e.change + e.loss)
  near(e.solar + e.grid,
    e.load - e.short + e.idle + e.feed + e.wire + e.clipped + e.converter + e.derate + e.loss + e.change)
  const netBill = e.grid * p.rate - e.feed * p.tariff
  near(e.euros, (e.load - e.short) * p.rate - netBill)
}

test('JRC c-Si 2025 on a horizontal June day, both thermal mountings and wind', () => {
  // Weihenstephan-Dürnast DWD 05404, June clear class, true solar hours 03–21.
  // On the horizontal plane GHI equals POA. Integrate the *hourly* reference
  // directly instead of using the implementation's cubic and 5-minute bins.
  const ghi = [0,34.7,156,316.8,481,635.8,765.4,858.3,900.7,900.8,842.7,748.6,623.8,467.7,297.7,138.6,28.8,0]
  function reference(flush, wind, offset) {
    const u = flush ? 20 + 3.2 * wind : 26.9 + 6.2 * wind
    return total(ghi.map((irr, i) => {
      if (!irr) return 0
      const g = irr * .97 / 1000
      const tAir = 17.2 + 5.8 * Math.cos((i + 3.5 - 14) * Math.PI / 12) + offset
      const delta = tAir + g * 1000 / u - 25
      const log = Math.log(g)
      const coefficients = [-.006756, -.016444, -.003015, -.000045, -.000043, 0]
      const terms = [log, log ** 2, delta, delta * log, delta * log ** 2, delta ** 2]
      return g * (1 + total(terms.map((v, j) => v * coefficients[j])))
    }))
  }
  for (const [flush, wind, offset] of [[false, 0, 0], [false, 1.5, 0], [true, 1.5, 0], [true, 12, 20], [false, 0, -25]]) {
    const p = project({tilt: 0, weather: 'clear', otherLoss: 0, wind, flush, offset})
    const june = generate(p).series.find(d => d.m === 5)
    near(kWh(june.gross), reference(flush, wind, offset))
  }
})

test('Wp and ageing scale energy once, with separate optical and user losses', () => {
  const p = project({panels: [{wp: 500}, {wp: 375, shade: .2}], otherLoss: 0})
  const baseline = generate(p)
  near(baseline.field[1] / baseline.field[0], .6)
  const shifted = generate({...p, year: 3, lossYear: 2, otherLoss: 10, shadow: 25, shadowFrom: 0, shadowTo: 0})
  near(total(shifted.field), total(baseline.field) * .98 ** 2 * .9 * .75)
  near(total(shifted.series, d => kWh(d.gross)), total(shifted.field))
  assert.equal(shifted.series.length, 365)
  assert.equal(new Set(shifted.series.map(d => d.m + '/' + d.date)).size, 365)
})

test('two-wire I²R loss uses one-way length, parallel strings and DC operating voltage', () => {
  for (const [section, ohmKm, strings, voltage] of [[4, 5.09, 2, 38], [6, 3.39, 1, 76]]) {
    const p = project({section, strings, voltage, metres: 10})
    const weather = generate(p)
    const resistance = ohmKm * 20 / 1000
    let peak = 0, loss = 0
    for (const d of weather.series) {
      peak = Math.max(peak, ...d.gross)
      loss += total(d.gross, w => (w / voltage) ** 2 * resistance / strings) / 12000
    }
    near(weather.largestDrop, peak * resistance / (voltage ** 2 * strings))
    near(total(weather.series, d => kWh(d.wire)), loss)
  }
})

test('short, overnight and shifted household schedules conserve Wh and exclude off devices', () => {
  const load = {type: 'tv', on: true, w: 1200, from: 1438, to: 2}
  const p = project({demand: 0, home: [load]})
  const bins = demandCurve(p)
  near(bins[287], 480)
  near(bins[0], 480)
  near(kWh(bins), .08)
  near(dailyWh(p.home[0]), 80)
  for (const shift of [-720, -1, 0, 179, 720]) {
    const q = project({shift, night: 150, loadScale: 50, home: [
      load, {...load, on: false}, {...load, w: 60, manual: true}, {...load, w: 30, from: 2}
    ]})
    near(kWh(demandCurve(q)) * 365, 2400 + 365 * (.15 * 9 + (.08 + .09 * 24) / 2))
  }
})

test('field reruns keep PV, AC, storage routes and expansion packs apart',()=>{
 const make=(bat,route,extra)=>project({rigs:[rig(bat,route,extra)]})
 const obs=p=>fieldRows(resolveRig(p,p.rigs[0],catalog))
 for(const [id,path,min,ext] of [
  ['sb3pro','dc',71.6],['sb4pro','dc',77],['stream5000','dc',68.4],
  ['sb3pro','ac',80.23],['sb4pro','ac',73.5],['stream5000','ac',65.1],
  ['bp2700','ac',83.3,{host:'sb3pro'}],['bp5000','ac',81.5,{host:'sb4pro'}]
 ]){
  const p=make(id,path,ext), before=JSON.stringify(p)
  const row=obs(p).find(x=>x.value===min)
  assert.ok(row,id+path)
  const val=checkRoundTrip(p,0,min,row)
  assert.ok(val.year.grid>0 && val.year.loss>0)
  assert.equal(val.rigInput.manual,min)
  assert.equal(JSON.stringify(p),before)
 }
 const p=make('sb4pro','dc')
 assert.equal(checkRoundTrip(p,0,73.5),null)
 const wrong=obs(make('sb4pro','ac')).find(x=>x.value===73.5)
 assert.equal(checkRoundTrip(p,0,73.5,wrong),null)
 assert.equal(obs(make('sb4pro','ac',{capacity:8})).length,0)
 assert.equal(obs(make('bp2700','ac',{host:'sb4pro'})).length,0)
})

test('spot check published readings independently of the changing pool of test sources', () => {
  for (const [id,metric,watts,source,value] of [
    ['sb3pro','dc',null,'EnergieMagazin',83.5],
    ['sb3pro','ac',800,'EnergieMagazin',82.1],
    ['sb3pro','ac',800,'Energienerds',79.7],
    ['sb4pro','capacity',1800,'COMPUTER BILD',4.74],
    ['streamac5000','ac',200,'Tweakers',51.5],
    ['streamac5000','ac',250,'Energienerds',60],
    ['streamac5000','ac',500,'Tweakers',71.3],
    ['streamac5000','ac',800,'Tweakers',77.2],
    ['streamac5000','ac',800,'Energienerds',80],
    ['sb2ac','inv',200,'SMARTzone',85],
    ['hm1500','eu',null,'KTH Stockholm · M. Seisay',93],
    ['hms800w2t','eu',null,'COMPUTER BILD',93.5],
    ['hf800wb','inv',200,'SMARTzone',95]
  ]) {
    const row = evidence.find(x => x.id === id && x.metric === metric && x.watts === watts && x.source === source)
    assert.equal(row?.value, value, [id,metric,watts,source].join(' '))
  }
})

test('means and ranges use one vote per publisher, model, route and discharge power', () => {
  for (const [id,metric] of [
    ['sb3pro','ac'], ['sb3pro','dc'], ['sb4pro','ac'], ['streamac5000','ac'],
    ['sb2ac','inv'], ['hf800wb','inv'], ['stream800','eu']
  ]) {
    const rows = evidence.filter(x => x.id === id && x.metric === metric)
    const watts = [...new Set(rows.map(x => x.watts).filter(w => w > 0))].sort((a,b) => a - b)
    if (!watts.length) watts.push(null)
    const curve = lookup(id,metric,50)
    assert.deepEqual(curve.pts.map(x => x.w), watts)
    let previous
    for (const w of watts) {
      const pool = rows.filter(x => x.watts === w)
      const publishers = [...new Set(pool.map(x => x.source))]
      const values = publishers.map(source => pool.find(x => x.source === source).value / 100)
      const mean = w===null?Math.min(...values):total(values) / values.length
      if(w===null&&values.length>1)assert.equal(curve.pts[0].avg,null)
      near(curve.at(w ?? 800), mean)
      near(lookup(id,metric,50,-1).at(w ?? 800), Math.min(...values))
      near(lookup(id,metric,50,1).at(w ?? 800), Math.max(...values))
      if (previous) near(curve.at((previous.w + w) / 2), (previous.mean + mean) / 2)
      previous = {w,mean}
    }
  }
  assert.ok(pointsFor('sb4pro','capacity').length > 0)
  const user = lookup('sb3pro', 'dc', 50, 0, 72)
  assert.equal(user.measured, false)
  near(user.at(800), .72)
  near(lookup('bench-no-device','inv',88).at(800),.88)
  near(lookup('bench-no-device','eu',88,0,0,94).at(800),.94)
})

test('illegal charge routes and a battery inverter alone cannot produce a ranking', () => {
  const p = project({rigs: [
    rig('hb1920ac', 'dc'), rig('sb1', 'ac'), newRig('sf2400acinv'), rig('custom')
  ]})
  for (const r of p.rigs) {
    const bad = run(p, r)
    assert.ok(bad.error)
    assert.equal(bad.year, undefined)
  }
})

test('1 kWh in, 160 Wh direct: AC and DC charge on the correct side of the inverter', () => {
  // One hour of 1 kW PV then one hour of 800 W demand. The 81% efficiency
  // includes discharge to AC. No additional inverter loss applies to discharge.
  const p = project({etaInv: 80, rate: .4})
  const input = day(t => t < 12 ? 1000 : 0, t => t < 12 ? 160 : t < 24 ? 800 : 0)
  for (const [route, charge, converter] of [['ac', .596, .2], ['dc', .745, .04 / yieldFactor]]) {
    const a = run(p, custom(route), input)
    const e = a.year
    near(e.solar, 1)
    near(e.direct, .16)
    near(e.charge, charge)
    near(e.out, charge * .81)
    near(e.loss, charge * .19)
    near(e.converter, converter)
    near(e.derate, (1 - converter) * (1 - yieldFactor))
    near(e.grid, .8 - charge * .81)
    near(e.euros, (.16 + charge * .81) * .4)
    near(e.change, 0)
    ledger(e,p)
  }
})

test('94.5% PV after clipping, once per AC or DC path, with full battery discharge power', () => {
  const p = project({etaInv: 100, tariff: .08})
  const d = day(t => t < 12 ? 2000 : 0, t => t < 12 ? 0 : t < 24 ? 800 : 0)
  // With a 1 kW charge limit the AC battery sees 94.5% of the clipped
  // 800 W. The direct DC battery can take 1 kW and still export 756 W.
  for (const [route, charge, feed, discharge] of [
    ['ac', .756, 0, .61236], ['dc', 1, .756, .8]
  ]) {
    const a = run(p, custom(route, {charge: 1000}), d)
    const e = a.year, trace = a.curve(0)
    near(trace[0].pvAC, 756)
    near(trace[12].pvAC, 0)
    near(trace[12].out, 800)
    near(e.charge, charge)
    near(e.feed, feed)
    near(e.out, discharge)
    near(e.grid, .8 - discharge)
    near(e.euros, discharge * p.rate + feed * p.tariff)
    ledger(e,p)
  }
})

test('direct efficiency follows actual converted AC watts during DC charging and curtailment', () => {
  const p = project({exportLimit: 0})
  const hour = w => day(t => t < 12 ? 1000 : 0, t => t < 12 ? w : 0)
  // The interpolation itself is tested above. This checks which power the
  // dispatch passes to it. Power sent directly to the battery is not AC.
  const sb = resolveRig(p,rig('sb2ac','dc'),catalog)
  for (const w of [200,300,400,600]) {
    const eta = lookup('sb2ac','inv',p.etaInv).at(w / yieldFactor)
    const a = trial(p,sb,{series:[hour(w)]})
    near(a.year.direct, w / 1000)
    near(a.year.converter, w / 1000 / yieldFactor * (1 / eta - 1))
    near(a.year.charge, yieldFactor - w / 1000 / eta)
    ledger(a.year,p)
  }
  // Separate PV inverter, 100 W load plus 100 W exported, remaining DC curtailed.
  const q = {...p,exportLimit:100}
  const a = trial(q,resolveRig(q,newRig('hf800wb'),catalog),{series:[hour(100)]})
  const efficiency = lookup('hf800wb','inv',q.etaInv).at(200 / yieldFactor)
  near(a.year.feed,.1)
  near(a.year.converter,.2 / yieldFactor * (1 / efficiency - 1))
  near(a.year.clipped,1 - .2 / yieldFactor / efficiency)
  ledger(a.year,q)
})

test('one shared AC limit at simultaneous PV and battery supply, independent DC charging', () => {
  const p = project({etaInv: 95})
  const d = day(t => t < 12 ? 1800 : 350, t => t < 12 ? 0 : 1250)
  for (const r of [rig('hb1920ac'), rig('sb3pro'), custom('dc', {capacity: 3, charge: 0})]) {
    const a = run(p, r, d)
    const c = a.curve(0)
    if (r.bat === 'custom') near(c[0].charge, 1500) // 0.5C fallback at 3 kWh
    if (r.bat === 'sb3pro') near(c[0].charge, 1800 * yieldFactor)
    if (r.bat === 'hb1920ac') near(c[0].charge, 800 * yieldFactor)
    near(c[12].ac, 800)
    near(c[12].grid, 450)
    assert.ok(c[12].out > 0)
    ledger(a.year,p)
  }
})

test('external DC stage constrains both the PV intake and DC output into the separate inverter', () => {
  const p = project({etaInv: 95})
  const d = day(t => t < 12 ? 1800 : 0, t => t < 12 ? 450 : 1000)
  const a = run(p, rig('sb1'), d)
  const c = a.curve(0)
  near(c[0].charge, 800 * yieldFactor - 450 / .95)
  near(c[0].feed, 0)
  near(c[12].ac, 800 * .95)
  near(c[12].grid, 240)
  ledger(a.year,p)
})

test('round-off on the DC bus must not turn a deficit into an active charge', () => {
  const p = project({etaInv: 95, standby: 10})
  // A tiny positive rounding residue must not interrupt battery discharge.
  const a = run(p, custom('dc'), day(t => t < 12 ? 1600 : 12, () => 800))
  const c = a.curve(0)
  assert.ok(c[11].soc > .1)
  near(c[12].charge, 0)
  near(c[12].out, 800 - 12 * .95 * yieldFactor)
  near(c[12].grid, 0)
  ledger(a.year,p)
})

test('curtailment and idle consumption occur on their respective sides of the converter', () => {
  const p = project({exportLimit: 0, etaInv: 80, demand: 0, tariff: .1})
  const d = day(t => t < 12 ? 800 : 0, () => 0)
  const zero = run(p, rig(), d)
  near(zero.year.clipped, .8)
  near(zero.year.converter, 0)
  near(zero.curve(0)[0].ac, 0)
  for (const route of ['ac','dc']) {
    const q = {...p, standby: 15, reserve: 100, exportLimit: 100}
    const a = run(q, custom(route), d)
    const e = a.year
    near(e.charge + e.out, 0)
    near(e.idle, .36)
    near(e.feed, .1)
    near(e.grid, .015 * 23)
    near(a.curve(0)[0].ac, 115)
    near(e.converter, .115 / yieldFactor * (1 / .8 - 1))
    near(e.clipped, .8 - .115 / yieldFactor / .8)
    near(e.euros, .1 * .1 - .015 * 23 * .35)
    ledger(e,q)
  }
})

test('energy carries over between months and never starts above reserve for free', () => {
  const p = project({etaInv: 100, reserve: 75})
  const a = run(p, custom('dc'),
    day(t => t >= 276 ? 1000 : 0, t => t < 12 ? 300 : 0, 0, 31),
    day(() => 0, t => t < 12 ? 600 : 0, 1, 1))
  near(a.days[0].start, 0)
  near(a.months[0].grid, .3)
  near(a.months[0].change, .5)
  near(a.days[1].start, .5)
  near(a.months[1].out, .45)
  near(a.months[1].change, -.5)
  near(a.months[1].grid, .15)
  near(a.stored, 0)
  for (const e of [...a.months, a.year]) ledger(e,p)
})

test('Wi-Fi is telemetry only. A 4 h grid cut cannot create savings or export', () => {
  const p = project({etaInv: 100})
  const d = day(() => 800, () => 300, 10, 15)
  const normal = run(p, custom('dc'), d)
  assert.deepEqual(run({...p, incident: 'wifi'}, custom('dc'), d).year, normal.year)
  const outage = run({...p, incident: 'outage'}, custom('dc'), d)
  const c = outage.curve(0)
  near(outage.year.short, 1.2)
  near(outage.year.direct, 6)
  near(outage.year.euros, 6 * p.rate + outage.year.feed * p.tariff)
  for (let t = 216; t < 264; ++t) {
    near(c[t].short, 300)
    near(c[t].ac + c[t].grid + c[t].charge + c[t].out + c[t].feed, 0)
    near(c[t].soc, c[215].soc)
  }
  near(c[264].short, 0)
  ledger(outage.year,p)
})

test('event windows derate PV linearly and cable losses quadratically', () => {
  const p = project({etaInv: 100})
  for (const [incident, m, date, hours, fraction] of [
    ['snow',0,12,24,.55], ['snow',0,14,24,.85], ['snow',0,15,0,1],
    ['heat',6,10,5,.75], ['heat',6,15,0,1], ['shade',8,30,8,.55], ['shade',9,1,0,1]
  ]) {
    const a = run({...p, incident}, rig(), day(() => 400, () => 400, m, date, () => 4))
    const weatherLoss = .4 * hours * (1 - fraction)
    const wire = .004 * (24 - hours + hours * fraction ** 2)
    near(a.year.derate, weatherLoss + (24 * .4 - weatherLoss - wire) * (1 - yieldFactor))
    near(a.year.wire, wire)
    ledger(a.year,p)
  }
})

test('load-dependent efficiency uses requested power until empty within the final bin', () => {
  const p = project({etaInv: 100})
  const stream = lookup('streamac5000','ac',p.etaAC)
  for (const w of [200,250,375,500,800]) {
    const efficiency = stream.at(w)
    const a = run(p, rig('streamac5000'), day(t => t === 0 ? 100 : 0, t => t === 1 ? w : 0))
    near(a.curve(0)[1].out, 100 * yieldFactor * efficiency)
    near(a.year.out / a.year.charge, efficiency)
    near(a.stored, 0)
    ledger(a.year,p)
  }
})

test('malformed imports, numeric boundaries and physically impossible cable drop', () => {
  for (const panels of [[], [null], [{wp: 0}], [{wp: '500'}], [{wp: NaN}], Array(49).fill({wp: 500})])
    assert.throws(() => project({panels}))
  assert.throws(() => project({rigs: [rig('missing-id')]}))
  const p = project({
    objects: [null, {}, false], panels: Array(40).fill({wp: 1500}), strings: 0,
    voltage: 0, metres: 1000, section: 1, rate: -1, reserve: 200, wind: Infinity,
    rigs: [custom('dc', {manual: Number.MIN_VALUE})]
  })
  assert.deepEqual(p.scenery, [])
  assert.deepEqual([p.strings, p.voltage, p.rate, p.reserve], [1,1,0,100])
  const result = compare(p,catalog)
  assert.ok(result.drop > 1)
  const a = result.runs[0]
  assert.ok(a.year.wire <= a.year.solar + 1e-8)
  near(a.year.out, 0)
  near(a.year.euros, 0)
  ledger(a.year,p)
})

test('a saved game transfers geometry, costs, power and appliance timing without flattening them', () => {
  const game = {
    dev: 'hiAC', plan: {id: 'flat'}, built: [{model:'joly'}, {model:'aiko'}],
    settings: {reserve:.25}, receipt:{cuts:[4,12], cents:150055, items:[{meter:true,label:'Gen 2'}]},
    operation: {weather:'clear', active:[2], home:[
      {id:1,type:'tv',watts:130,program:true,from:1200,to:1320},
      {id:2,type:'fridge',watts:50,program:false,from:600,to:1200}
    ]}
  }
  const p = fromGame(game, {
    model:'Test', city:'berlin', azimuth:10, tilt:35, rate:.32, demand:2200, watts:800,
    panels:[{wp:500,azimuth:-70,shade:.1},{wp:465,azimuth:90,shade:0}]
  }, catalog)
  assert.deepEqual(p.panels.map(x => [x.wp,x.angle,x.shade]), [[500,-80,.1],[465,80,0]])
  assert.deepEqual([p.strings,p.metres,p.voltage,p.reserve,p.spent], [2,8,38,25,1500.55])
  assert.equal(p.meter, 'Gen 2')
  assert.equal(p.rigs[0].bat, 'hb4020ac')
  assert.equal(resolveRig(p,p.rigs[0],catalog).route, 'ac')
  near(kWh(demandCurve(p)), 2200 / 365 + .13 * 2 + .05 * 24)
  assert.deepEqual(normalize(JSON.parse(JSON.stringify(p)),catalog), p)
})

test('three stations: common weather and loads, daily SOC continuity, monthly sums and every AC meter bin', () => {
  const rigs = [rig(), rig('sb3pro'), rig('sb3pro','ac'), rig('sb3pro','ac',{price:799})]
    .map(r => ({...r,inv:'hms16004wb'})) // four identical strings, four PV trackers
  for (const [city,weather,incident,standby] of [
    ['munich','normal','none',0], ['berlin','clear','snow',6], ['hamburg','cloudy','outage',3]
  ]) {
    const p = project({city,weather,incident,standby,rigs,night:50,reserve:10,exportLimit:180,
      panels:Array(4).fill({wp:500}),strings:4})
    const {runs,field} = compare(p,catalog)
    assert.deepEqual(runs[2].year, runs[3].year) // acquisition cost cannot alter energy
    for (const a of runs.slice(0,3)) {
      near(a.year.solar, total(field))
      near(a.year.load, 2400 + 365 * 9 * .05)
      near(a.autonomy, (a.year.direct + a.year.out) / a.year.load)
      near(a.year.change, a.stored)
      ledger(a.year,p)
      for (const key of Object.keys(a.year)) near(total(a.months, m => m[key]), a.year[key])
      for (const [m,e] of a.months.entries()) {
        ledger(e,p)
        const days = a.days.filter(d => d.m === m)
        for (const key of Object.keys(e)) near(total(days, d => d.e[key]), e[key])
      }
      let soc = 0
      for (const [j,d] of a.days.entries()) {
        near(d.start,soc)
        ledger(d.e,p)
        const trace = a.curve(j)
        assert.equal(trace.length,288)
        let net = 0, feed = 0, idle = 0
        for (const c of trace) {
          assert.ok(c.soc >= 0 && c.soc <= a.rig.usable + 1e-8)
          assert.ok(c.grid >= 0 && c.feed >= 0 && c.feed <= p.exportLimit)
          assert.ok(c.ac >= 0 && c.ac <= p.limit + 1e-8)
          assert.ok(c.grid * c.feed < 1e-6 && c.charge * c.out === 0)
          const extra = a.rig.has && !(c.charge || c.out || c.short) ? standby : 0
          const acCharge = a.rig.route === 'ac' ? c.charge : 0
          near(c.ac + c.grid, c.load - c.short + extra + c.feed + acCharge)
          net += c.grid
          feed += c.feed
          idle += extra
        }
        near(net / 12000,d.e.grid)
        near(feed / 12000,d.e.feed)
        near(idle / 12000,d.e.idle)
        soc = trace.at(-1).soc
        near(soc,d.end)
      }
    }
    const prior = runs[1].curve(165)
    p.exportLimit = p.limit = 1
    p.standby = 300
    assert.deepEqual(runs[1].curve(165),prior)
  }
})
