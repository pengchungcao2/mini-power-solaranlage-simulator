import assert from 'node:assert/strict'
import { test } from 'node:test'
import { PRESETS, dayModel, simulate } from '../src/energy.js'
import { GAME_PV_FACTOR } from '../src/yield-factor.js'

const sum = values => values.reduce((a, b) => a + b, 0)
const near = (a, b, eps = 1e-9) => assert.ok(Math.abs(a - b) < eps, `${a} vs ${b}`)
const base = {
  city: 'munich', tilt: 30, azimuth: 0, weather: 'clear', watts: 800,
  panels: Array.from({ length: 4 }, () => ({ wp: 500 })),
}
const run = (options = {}, month = 5) => dayModel({ ...base, ...options }, month)

test('typical-day and phone ledgers keep backup separate from the discharge floor and direct supply', () => {
  const project = { ...base, weather: 'normal', kwh: 5.024, demand: 2800, mode: 'backup', reserve: 0.1 }
  const ledger = changes => {
    const cfg = { ...project, ...changes }, day = dayModel(cfg, 5)
    const year = simulate(cfg).year
    const low = Math.min(...Array.from({ length: 1441 }, (_, m) => day.today(m).soc))
    return { day: day.today(1440), low, year }
  }
  const [low, normal, high] = [0.25, 0.8, 0.9].map(backupReserve => {
    const result = ledger({ backupReserve })
    near(result.low, backupReserve)
    assert.deepEqual(result, ledger({ mode: 'auto', reserve: backupReserve }))
    return result
  })
  assert.ok(low.year.used > normal.year.used && normal.year.used > high.year.used)
  assert.ok(low.day.used > normal.day.used && normal.day.used > high.day.used)
  assert.deepEqual(ledger({}), normal)
  assert.deepEqual(ledger({ reserve: 0.94, backupReserve: 0.25 }), ledger({ reserve: 0.94 }))
  const direct = ledger({ mode: 'direct', backupReserve: 0.25 })
  assert.deepEqual(direct, ledger({ mode: 'direct', backupReserve: 0.9 }))
  near(direct.year.loss, 0)
  near(direct.day.loss, 0)
  near(direct.year.grid, ledger({ kwh: 0 }).year.grid)
  near(direct.day.grid, ledger({ kwh: 0 }).day.grid)
})

test('sun vectors follow local time, wrap at midnight and leave no power below the horizon', () => {
  for (const { id: city, lat } of PRESETS) {
    let winter = 0, summer = 0
    for (let month = 0; month < 12; month++) {
      const { at } = run({ city }, month)
      assert.deepEqual(at(-5.25), at(1434.75))
      assert.deepEqual(at(2880 + 800.25), at(800.25))
      assert.ok(at(540).west < 0 && at(960).west > 0)
      assert.ok(at(750).south > 0 && at(750).ac > 0)
      for (let m = 0; m < 1440; m++) {
        const { west, south, up, panels, ac, limited } = at(m + 0.5)
        near(Math.hypot(west, south, up), 1)
        assert.ok(ac >= 0 && ac <= base.watts && limited >= 0 && panels.every(p => p >= 0))
        near(sum(panels), ac + limited)
        if (up <= 0) assert.equal(sum(panels) + ac + limited, 0)
        else if (month === 5) summer++
        else if (month === 11) winter++
      }
    }
    // At 40° N the solstice day is shorter than it is at the DWD stations.
    const longDay = lat >= 48 ? 15 : 14
    assert.ok(summer > longDay * 60 && winter < (24-longDay) * 60,city)
  }
})

test('per-panel direction, shade and Wp stay in input order on a continuous curve', () => {
  const config = {
    azimuth: -90, tilt: 60, watts: 4000,
    panels: [{ wp: 500 }, { wp: 500, azimuth: 90 }, { wp: 500, shade: 0.25 },
      { wp: 250, azimuth: 270 }, { wp: 500, shade: 1 }],
  }
  const model = run(config)
  const morning = model.at(540), evening = model.at(1020)
  assert.ok(morning.panels[0] > morning.panels[1])
  assert.ok(evening.panels[0] < evening.panels[1])
  for (const { panels } of [morning, evening, model.energy(410.5, 1200.75)]) {
    near(panels[2], panels[0] * 0.75)
    near(panels[3], panels[0] * 0.5)
    assert.equal(panels[4], 0)
  }
  const flat = run({ ...config, tilt: 0 }).at(540)
  near(flat.panels[0], flat.panels[1])
  assert.notEqual(morning.ac, model.at(540.1).ac)
  near(model.at(539.9999).ac, model.at(540.0001).ac, 0.01)
  config.panels[0].wp = 0
  assert.deepEqual(model.at(540), morning)
})

test('inverter clips the array once per weather class, after losses and before averaging', () => {
  const noon = options => run(options).at(780)
  const clear = noon(), normal = noon({ weather: 'normal' }), cloudy = noon({ weather: 'cloudy' })
  assert.ok(sum(clear.panels) > sum(normal.panels) && sum(normal.panels) > sum(cloudy.panels))
  const calibratedLimit = base.watts * GAME_PV_FACTOR
  assert.ok(clear.limited > 0 && clear.ac === calibratedLimit)
  assert.ok(normal.ac < calibratedLimit && normal.limited > 0)
  near(clear.panels[0], 384.3446451137867 * GAME_PV_FACTOR)
  const free = noon({ watts: 4000 })
  assert.deepEqual(free.panels, clear.panels)
  assert.equal(free.limited, 0)
  assert.deepEqual(noon({ fault: 'offline' }), clear)
  for (const [fault, scale] of [['heat', 0.7], ['shadow', 0.55], ['trip', 0]]) {
    const sample = noon({ fault })
    near(sum(sample.panels), free.ac * scale)
    near(sample.ac, Math.min(calibratedLimit, free.ac * scale))
  }
  assert.equal(noon({ watts: 0 }).ac, 0)
  assert.deepEqual(dayModel().energy(0, 1440), { panels: [], ac: 0 })
})

test('fractional intervals, wrapped clocks, equal endpoints and multiple days integrate the visible W', () => {
  const { at, energy } = run()
  near(energy(720, 780).ac, 0.8 * GAME_PV_FACTOR)
  assert.deepEqual(energy(1330, 240), { panels: [0, 0, 0, 0], ac: 0 })
  const full = energy(0, 1440)
  near(energy(803.25, 803.25).ac, full.ac)
  near(energy(-60, 2820).ac, 2 * full.ac)
  const start = 1001.25, end = 580.75
  const wrapped = energy(start, end)
  near(wrapped.ac, energy(start, 1440).ac + energy(0, end).ac)
  near(wrapped.ac, energy(start + 2880, end).ac)
  near(wrapped.ac, energy(start, end + 1440).ac)
  near(wrapped.ac + energy(end, start).ac, full.ac)
  let ac = 0, panel = 0
  const step = 0.125
  for (let t = start + step / 2; t < end + 1440; t += step) {
    const sample = at(t)
    ac += sample.ac * step / 60000
    panel += sample.panels[0] * step / 60000
  }
  near(wrapped.ac, ac, 1e-6)
  near(wrapped.panels[0], panel, 1e-6)
})

test('daily energy reconciles to the hourly report across all stations, months and weather classes', () => {
  for (const { id: city } of PRESETS) for (const weather of ['clear', 'cloudy', 'normal']) {
    const config = { ...base, city, weather,
      panels: [{ wp: 500 }, { wp: 500, azimuth: -90 }, { wp: 480, azimuth: 90 }, { wp: 500, shade: 0.15 }] }
    for (const [index, month] of simulate(config).months.entries()) {
      const daily = dayModel(config, index).energy(0, 1440)
      near(sum(daily.panels) * month.days, month.pv + month.clipped)
      if (month.clipped === 0 && Math.abs(sum(daily.panels)-daily.ac)<1e-11) near(daily.ac * month.days, month.pv)
      // A sub-hour peak can clip even when every hourly mean fits.
      else if(month.clipped===0){
        const minute=simulate({...config,pvStep:'minute'}).months[index]
        assert.ok(minute.clipped>0)
        near(daily.ac*month.days,minute.pv)
      }
      // The clock clips minute samples. The annual report clips hourly means.
      else near(daily.ac * month.days, month.pv, 0.02 * month.pv)
    }
  }
})
