import assert from 'node:assert/strict'
import { test } from 'node:test'
import { CITIES, PRESETS, simulate } from '../src/energy.js'
import { GAME_PV_FACTOR } from '../src/yield-factor.js'

const base = {
  city: 'munich', tilt: 30, azimuth: 0,
  panels: [{ wp: 500, shade: 0 }, { wp: 500, shade: 0 }],
  watts: 800, kwh: 2.68, mode: 'auto', demand: 3200,
  reserve: 0.1, weather: 'normal', fault: 'none',
}
const run = options => simulate({ ...base, ...options })
const near = (x, y, tolerance = 1e-8) =>
  assert.ok(Math.abs(x - y) < tolerance, `${x} differs from ${y}`)
const sum = (rows, key) => rows.reduce((acc, item) => acc + item[key], 0)

test('DWD station reference values and 1 kWp south-facing benchmark', () => {
  // GHI sums from full, ungrouped DWD station hourly means. Profiles in the
  // model are split into three bins, each rounded separately to 0.1 W/m².
  const reference = {
    munich: [1209.45, 1116.67],
    berlin: [1105.09, 1032.49],
    hamburg: [1034.28, 965.33],
  }
  assert.deepEqual(CITIES.filter(c=>c.dwd).map(c => c.id).sort(), Object.keys(reference).sort())
  for (const [city, [ghi, energy]] of Object.entries(reference)) {
    const horizontal = run({ city, tilt: 0 })
    near(horizontal.year.irradiation, ghi, 0.05)
    near(horizontal.year.pv, run({ city, tilt: 0, azimuth: -145 }).year.pv)
    const result = run({ city })
    near(result.year.pv, energy * GAME_PV_FACTOR, 0.02)
    assert.ok(result.months[5].pv > 3 * result.months[11].pv)
    near(result.year.specific, result.year.pv)
    near(result.year.pr, result.year.specific / result.year.irradiation)
  }
})

test('annual PV is 94.5% of the clipped reference, then storage and consumption are rebalanced', () => {
  const { year } = run({ panels: Array(4).fill({wp:500}), weather:'clear' })
  assert.equal(GAME_PV_FACTOR, 0.945)
  near(year.pv, 2611.9578889750023 * 0.945)
  near(year.irradiation, 2262.218690702904)
  near(year.pv, year.used + year.feed + year.loss)
  near(year.grid + year.used, base.demand)
})

test('orientation changes generation and its time of day', () => {
  const east = run({ azimuth: -90 })
  const west = run({ azimuth: 90 })
  const south = run()
  const north = run({ azimuth: 180 })
  assert.ok(south.year.pv > east.year.pv && east.year.pv > north.year.pv)
  assert.ok(south.year.pv > west.year.pv && west.year.pv > north.year.pv)
  for (const [i, m] of east.months.entries()) {
    assert.ok(m.hours[9].pv > west.months[i].hours[9].pv)
    // At 16:00 in late autumn the low-sun guard can leave only diffuse light.
    assert.ok(m.hours[15].pv < west.months[i].hours[15].pv)
  }
  near(run({ azimuth: 270 }).year.pv, east.year.pv)
  assert.ok(run({ weather: 'clear' }).year.pv > south.year.pv)
  assert.ok(run({ weather: 'cloudy' }).year.pv < south.year.pv)
})

test('panel-specific losses, AC limits and monitoring outages', () => {
  const free = run({ watts: 2000 })
  const shaded = run({ watts: 2000, panels: [{ wp: 500 }, { wp: 480, shade: 0.15 }] })
  near(shaded.year.pv, free.year.pv * 0.908)
  near(shaded.year.specific, shaded.year.pv / 0.98)
  near(run({ watts: 2000, fault: 'shadow' }).year.pv, free.year.pv * 0.55)
  near(run({ watts: 2000, fault: 'heat' }).year.pv, free.year.pv * 0.7)
  assert.deepEqual(run({ fault: 'offline' }), run())
  const trip = run({ fault: 'trip' })
  near(trip.year.pv, 0)
  near(trip.year.grid, base.demand)
  const small = run({ watts: 250 })
  assert.ok(small.year.clipped > 0)
  near(small.year.pv + small.year.clipped, free.year.pv)
  near(run({ watts: 0 }).year.pv, 0)
})

test('storage only uses PV energy and holds the configured reserve', () => {
  const auto = run()
  const backup = run({ mode: 'backup' })
  const direct = run({ mode: 'direct' })
  near(auto.year.pv, direct.year.pv)
  near(direct.year.grid, run({ kwh: 0 }).year.grid)
  near(direct.year.grid, run({ reserve: 1 }).year.grid)
  assert.ok(auto.year.used > backup.year.used && backup.year.used > direct.year.used)
  assert.ok(auto.year.loss > 0)
  for (const month of backup.months) {
    for (const h of month.hours) assert.ok(h.soc >= 0.8)
  }
  const empty = run({ panels: [] })
  near(empty.year.grid, base.demand)
  for (const key of ['pv', 'used', 'specific', 'pr', 'self', 'supply']) near(empty.year[key], 0)
  const noLoad = run({ demand: 0 })
  near(noLoad.year.pv, noLoad.year.feed)
  near(noLoad.year.grid, 0)
  near(noLoad.year.supply, 0)
})

test('power and energy balances for low and high demand, reserve, storage and weather', () => {
  const profiles = [
    { demand: 0, kwh: 0, panels: [] },
    { demand: 0, kwh: 20 },
    { demand: 400, kwh: 5, mode: 'backup', reserve: 0.92 },
    { demand: 4600, kwh: 0, mode: 'direct', azimuth: -90, tilt: 90 },
    { demand: 1400, kwh: 0.12, reserve: 0, azimuth: 90, tilt: 60 },
    { demand: 1200, kwh: 3, panels: Array(4).fill({ wp: 500 }) },
    { demand: 1800, kwh: 12, watts: 250, reserve: 0.2, fault: 'heat' },
    { demand: 2600, kwh: 4, watts: 2000, reserve: 0.2, fault: 'shadow' },
    { demand: 5800, kwh: 8, watts: 600, reserve: 0.4, fault: 'trip' },
  ]
  for (const { id: city } of PRESETS) for (const weather of ['normal', 'clear', 'cloudy']) {
    for (const profile of profiles) {
      const options = { ...base, city, weather, ...profile }
      const { months, year } = simulate(options)
      assert.equal(months.length, 12)
      near(sum(months, 'days'), 365)
      near(year.demand, options.demand)
      for (const key of ['pv', 'used', 'grid', 'feed', 'demand', 'clipped', 'loss', 'irradiation']) {
        near(sum(months, key), year[key])
      }
      for (const row of [year, ...months]) {
        near(row.pv, row.used + row.feed + row.loss)
        near(row.demand, row.used + row.grid)
        for (const key of ['self', 'supply', 'pr']) assert.ok(row[key] >= 0 && row[key] <= 1)
      }
      for (const month of months) {
        const { days, hours } = month
        assert.equal(hours.length, 24)
        for (const key of ['pv', 'grid', 'feed', 'loss']) near(sum(hours, key) * days / 1000, month[key])
        near(sum(hours, 'load') * days / 1000, month.demand)
        for (const [i, h] of hours.entries()) {
          const previous = hours[(i + 23) % 24]
          assert.ok(h.grid >= 0 && h.feed >= 0 && h.grid * h.feed === 0)
          assert.ok(h.pv >= 0 && h.pv + Math.max(0, h.battery) <= options.watts + 1e-8)
          near(h.pv + h.battery + h.grid, h.load + h.feed)
          assert.ok(h.soc >= (options.kwh ? options.reserve : 0) && h.soc <= 1)
          near((h.soc - previous.soc) * options.kwh * 1000, -h.battery - h.loss)
          if (i <= 2 || i === 23) near(h.pv, 0)
        }
      }
    }
  }
})
