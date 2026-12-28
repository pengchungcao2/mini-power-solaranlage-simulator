import assert from 'node:assert/strict'
import { test } from 'node:test'
import { SITES, defaultPlan, capacity, ready, mod, config, assessment } from '../src/rules.js'
import { MOUNTS } from '../src/mounts.js'
import { PITCH_GAP } from '../src/hardware.js'
import {
  plane, footprint, regular, ensure, bounds, problems, position, addPanel,
  pinned, rotatable, fitModel, rails, totals,
} from '../src/layout.js'
import { mounting, clips, batch, tally } from '../src/assembly.js'
import { simulate } from '../src/energy.js'

const near = (a, b, eps = 1e-8) => assert.ok(Math.abs(a - b) <= eps, a + ' differs from ' + b)
const plan = (id, opts = {}) => ({ ...defaultPlan(id), ...opts })
const angles = {
  fence: [90], balcony: [60, 65, 70, 75, 90], wall: [60, 65, 70, 75],
  garden: [20], flat: [20], pitch: [20, 25, 30, 35, 40, 45], park: [20],
}
const holeY = { ulica: .547, aiko: .5475, joly: .545 }

test('Seven sites use the selected module and angle throughout planning and assembly', () => {
  assert.deepEqual(SITES.map(s => s.id).sort(), Object.keys(angles).sort())
  for (const [id, tilts] of Object.entries(angles)) {
    const site = id === 'park' ? 'garden' : id
    assert.deepEqual(MOUNTS[site].angles, tilts)
    assert.ok(ready(defaultPlan(id, true)))
    for (const tilt of tilts) for (const model of id === 'fence' ? ['flex'] : Object.keys(holeY)) {
      const p = plan(id, { tilt, model })
      assert.ok(ready(p), [id, tilt, model].join(' '))
      assert.ok(capacity(p) >= p.count)
      const material = tally(p)
      for (let i = 0; i < p.count; i++) {
        const m = mounting(p, i)
        const a = mod(model)
        assert.deepEqual(m.args.slice(0, 5), [site, id === 'pitch' ? a.h : a.l,
          id === 'pitch' ? a.l : a.h, tilt, a.th])
        assert.equal(m.options.model, model)
        const g = { plan: p, pick: i, pickModel: model, built: Array(p.count).fill(null), phase: 'fix' }
        const points = batch(g)
        if (id === 'balcony') {
          assert.equal(points.length, 2)
          assert.ok(points.every(q=>q.hook))
          const lower = batch(g, 'balconyBase')
          assert.equal(lower.length, 2)
          assert.ok(lower.every(q=>tilt===90 ? q.kind==='end' : q.rail))
          points.push(...clips(p,i).filter(q=>!q.hook))
        }
        if (id === 'fence') {
          assert.equal(material.strap, 12 * p.count)
          assert.ok(points.length === 12 && points.every(q => q.kind === 'strap'))
          continue
        }
        if (id === 'wall') {
          assert.equal(batch(g, 'wallAnchor').filter(q => q.kind === 'anchor').length, 4)
          assert.equal(batch(g, 'brace').filter(q => q.kind === 'brace').length, 2)
        }
        if (id !== 'pitch') assert.equal(points.length, 4)
        for (const q of points) {
          if (id === 'pitch' || (id === 'balcony' && tilt === 90 && q.row < 0)) {
            assert.equal(q.kind, 'end')
            assert.ok(Math.abs(q.x) > m.w / 2)
          } else {
            assert.equal(q.kind, 'bolt')
            near(Math.abs(q.x), .7)
            near(Math.abs(q.y), holeY[model])
            near(q.z + q.head + q.gauge, -m.t / 2)
          }
        }
      }
    }
  }
})

test('Dragging to any corner keeps the entire rotated panel inside the site', () => {
  for (const [id, tilts] of Object.entries(angles)) for (const tilt of tilts) {
    for (const model of id === 'fence' ? ['flex'] : Object.keys(holeY)) {
      const p = plan(id, { tilt, model, count: 1 })
      const a = ensure(p)[0]
      for (let yaw = 0; yaw < (rotatable(p) ? 360 : 1); yaw += 15) {
        a.yaw = yaw
        const d = footprint(p, a)
        for (const u of [-100, 100]) for (const v of [-100, 100]) {
          assert.equal(position(p, 0, u, v, false).bad.size, 0, [id, model, tilt, yaw].join(' '))
          near(Math.abs(a.u) + d.u / 2, p.width / 2, .001)
          if (pinned(p)) near(a.v, 0)
          else near(Math.abs(a.v) + d.h / 2, p.depth / 2, .001)
        }
      }
    }
  }
})

test('Fence and balcony additions stay on one rail and leave room for their fittings', () => {
  for (const [id, width, clearance] of [['balcony', 4.1, .12], ['fence', 2.4, .04]]) {
    const p = plan(id, { count: 1, width, depth: 3.5, tilt: 90 })
    const first = ensure(p)[0]
    assert.equal(addPanel(p, p.model), false)
    assert.equal(p.count, 1)
    position(p, 0, -10, 3)
    assert.ok(addPanel(p, p.model))
    assert.ok(p.layout.every(a => a.v === 0) && ready(p))
    const edge = first.u + plane(p).w
    assert.equal(position(p, 1, edge + clearance - .005, 0, false).bad.size, 2)
    assert.equal(position(p, 1, edge + clearance + .001, 0, false).bad.size, 0)
    p.layout[1].v = .2
    assert.equal(ready(p), false)
  }
})

test('Rotated multi-row grids, free diagonal placement and genuine overlap', () => {
  for (const id of ['flat', 'garden', 'park']) {
    const p = plan(id, { width: 2.4, depth: 4.2, count: 4 })
    assert.equal(capacity(p), 4)
    assert.ok(ready(p))
    assert.ok(p.layout.every(a => a.yaw === 90))
    assert.equal(new Set(p.layout.map(a => a.v)).size, 2)
    const b = bounds(p)
    assert.ok(b.w <= p.width && b.h <= p.depth)
    assert.equal(addPanel(p, 'ulica'), false)
    const q = plan(id, { count: 2 })
    q.layout = [-1, 1].map(s => ({ model: 'joly', yaw: 45, u: .8 * s, v: .8 * s }))
    // The projected bounding boxes intersect, but the tilted rectangles have a gap.
    assert.ok(footprint(q, q.layout[0]).u > 1.6 && ready(q))
    assert.equal(position(q, 1, .2, 0, false).bad.size, 2)
    assert.equal(ready(q), false)
  }
})

test('Pitch snapping joins compatible frames and splitting restores the exposed ends', () => {
  const p = plan('pitch', { count: 2, model: 'ulica' })
  const [a, b] = ensure(p)
  assert.equal(fitModel({ plan: p }, 1, 'flex'), false)
  assert.equal(fitModel({ plan: p }, 1, 'joly'), false)
  assert.ok(fitModel({ plan: p }, 1, 'aiko'))
  b.model = 'aiko'
  const x = a.u + plane(p).w + PITCH_GAP
  assert.equal(position(p, 1, x + .04, .02, false).bad.size, 2)
  assert.equal(position(p, 1, x + .04, .02, true).bad.size, 0)
  near(b.u, x)
  near(b.v, a.v)
  assert.deepEqual(rails(p, 1), { left: 0, right: null })
  assert.deepEqual(totals(p), { mid: 2, end: 4, groups: 1 })
  assert.equal(position(p, 1, x + .3, 0).bad.size, 0)
  assert.deepEqual(totals(p), { mid: 0, end: 8, groups: 2 })
  assert.ok(fitModel({ plan: p }, 1, 'joly'))
  b.model = 'joly'
  assert.ok(ready(p))
  assert.equal(position(p, 1, x, 0, true).bad.size, 2)
  assert.equal(tally(p).mid, 0)
})

function *orders(indices) {
  if (!indices.length) yield []
  for (const i of indices) for (const rest of orders(indices.filter(j => j !== i))) yield [i, ...rest]
}

test('Every installation order produces precisely the same physical clamps, once per joint', () => {
  for (const tilt of angles.pitch) for (const cols of [4, 3, 2, 1]) {
    const p = plan('pitch', { tilt, depth: 9 })
    p.layout = regular(p, cols)
    // Installation index and spatial order must be independent.
    p.layout = [2, 0, 3, 1].map(i => p.layout[i])
    assert.ok(ready(p))
    const rows = Math.ceil(4 / cols)
    const count = tally(p)
    assert.equal(count.mid, 2 * (4 - rows))
    assert.equal(count.end, 4 * rows)
    const physical = (i, q) => [q.kind, p.layout[i].u + q.x, p.layout[i].v + q.y]
      .map(x => typeof x === 'number' ? x.toFixed(5) : x).join('/')
    const expected = p.layout.flatMap((_, i) => clips(p, i).map(q => physical(i, q))).sort()
    assert.equal(new Set(expected).size, count.mid + count.end)
    for (const order of orders([0, 1, 2, 3])) {
      const built = Array(4).fill(null), installed = []
      for (const i of order) {
        const points = batch({ plan: p, phase: 'fix', pick: i, built })
        for (const q of points) {
          if (q.kind === 'mid') assert.ok(built[rails(p, i)[q.side < 0 ? 'left' : 'right']])
          installed.push(physical(i, q))
        }
        built[i] = { model: p.layout[i].model }
      }
      assert.deepEqual(installed.sort(), expected)
    }
  }
})

test('Mixed panel headings feed one inverter and preserve hourly energy balances', () => {
  const p = plan('flat', { count: 4, azimuth: 45 })
  p.layout = [
    { model: 'aiko', u: -1.3, v: 1.2, yaw: -135 }, { model: 'ulica', u: 1.3, v: 1.2, yaw: 45 },
    { model: 'joly', u: -1.3, v: -1.2, yaw: -45 }, { model: 'aiko', u: 1.3, v: -1.2, yaw: 135 },
  ]
  assert.ok(ready(p))
  const g = { plan: p, dev: 'solix', built: p.layout.map((a, i) => ({ model: a.model, shade: .05 * i })),
    miss: { safety: 0, fix: 0, wire: 0 } }
  const c = config(g)
  assert.deepEqual(c.panels.map(x => x.azimuth), [-90, 90, 0, 180])
  const { months, year } = simulate(c)
  // Keep the site rotation and the other panes as optical blockers when
  // connecting one module at a time. Only that module supplies power.
  const single = c.panels.map((panel, i) => simulate({
    ...c, panels: [panel], occludingPanels: c.panels.filter((_, j) => j !== i),
  }))
  // With the panes too far apart to interact, the original independent
  // heading calculation must still balance exactly before AC clipping.
  const separated = simulate({ ...c, panels: c.panels.map(({ azimuth, wp, shade }) => ({ azimuth, wp, shade })) })
  const isolated = c.panels.map(({ azimuth, wp, shade }) => simulate({ ...c, azimuth, panels: [{ wp, shade }] }))
  assert.ok(year.clipped > 0 && year.loss > 0)
  assert.ok(single.every(r => r.year.clipped === 0))
  near(year.pv + year.clipped, single.reduce((s, r) => s + r.year.pv, 0))
  near(separated.year.pv + separated.year.clipped, isolated.reduce((s, r) => s + r.year.pv, 0))
  assert.ok(year.pv + year.clipped < separated.year.pv + separated.year.clipped)
  near(year.pv, year.used + year.feed + year.loss)
  near(year.demand, year.used + year.grid)
  for (const [m, month] of months.entries()) for (const [t, h] of month.hours.entries()) {
    near(h.pv + h.clipped, single.reduce((s, r) => s + r.months[m].hours[t].pv, 0))
    const clear = separated.months[m].hours[t]
    near(clear.pv + clear.clipped, isolated.reduce((s, r) => s + r.months[m].hours[t].pv, 0))
    assert.ok(h.pv + h.clipped <= clear.pv + clear.clipped + 1e-8)
    near(h.pv + h.battery + h.grid, h.load + h.feed)
    // Only the part actually accepted by a DC battery bypasses AC.
    const extra = h.captured ?? 0
    near(h.battery, h.discharge - h.charge)
    assert.ok(extra >= 0 && extra <= h.charge + 1e-8)
    assert.ok(extra <= (h.dcSurplus ?? 0) + 1e-8)
    assert.ok(h.pv - extra + h.discharge <= c.watts + 1e-8)
    assert.ok(h.pv + h.battery <= c.watts + 1e-8)
  }
  const result = assessment(g)
  assert.equal(result.power, 1910)
  near(result.annual, year.pv)
  near(result.euro, year.used * p.rate)
  p.layout[3].yaw = -45
  assert.ok(assessment(g).annual > result.annual)
})

test('A centred run of flexible fence modules retains each 40 mm strap gap',()=>{
  for(let count=2;count<=11;count++){
    const p={...defaultPlan('fence'),width:14,model:'flex',count,scenery:[]}
    const layout=regular(p)
    assert.equal(problems(p,layout).msg,'')
    for(let i=1;i<count;i++)near(layout[i].u-layout[i-1].u-mod('flex').l,.04)
    layout[1].u-=.001
    assert.match(problems(p,layout).msg,/Befestigungsbänder/)
  }
})
