import assert from 'node:assert/strict'
import { test } from 'node:test'
import { PRESETS, dayModel, simulate } from '../src/energy.js'
import { assessment, config, defaultPlan, mod, SITES } from '../src/rules.js'
import { ensure, footprint } from '../src/layout.js'
import { objectAnchor, objectIssue, sceneryFaces, dimensions, verticalScale, props, firstConflict } from '../src/parcel.js'
import { createMount } from '../src/mounts.js'
import { mounting } from '../src/assembly.js'
import { panelSurface, occluders } from '../src/shadows.js'

const sum = a => a.reduce((x, y) => x + y, 0)
const near = (x, y, eps = 1e-8) => assert.ok(Math.abs(x - y) < eps, x + ' vs ' + y)
function game(id = 'garden') {
  const plan = defaultPlan(id), built = ensure(plan).map(({ model }) => ({ model, shade: 0 }))
  return { plan, built, dev: 'solix', miss: { safety: 0, wire: 0, fix: 0 } }
}
function add(g, kind, x, z, scale = 1, yaw = 0, variant = 0) {
  const p = g.plan, roof = kind === 'chimney' || kind === 'skylight'
  const f = sceneryFaces(p)[roof ? 'roof' : 'ground']
  const obj = objectAnchor(p, f, { kind, scale, yaw, variant }, x, (z - f.origin.z) / f.up.z)
  assert.equal(objectIssue(p, obj, footprint), '')
  ;(p.scenery ??= []).push(obj)
  return obj
}

test('front glass follows the rendered mount height, depth and yaw on all seven sites', () => {
  for (const { id } of SITES) {
    const p = game(id).plan, slot = p.layout[0], a = mod(slot.model)
    if (['flat', 'garden', 'park'].includes(id)) slot.yaw = 75
    if (!['balcony', 'fence'].includes(id)) slot.v = .3
    const data = createMount(...mounting(p, 0).args).userData
    const panel = panelSurface(p, slot, a)
    const angle = p.tilt * Math.PI / 180, yaw = slot.yaw * Math.PI / 180
    const { v } = slot, half = a.th / 2
    const y = { garden: .044, park: .044, flat: 5.87, fence: v, balcony: 3 + v,
      pitch: 5.56 + (p.depth / 2 + .24 + v) * Math.sin(angle), wall: 2.54 + p.depth / 2 + v - data.centerY }
    const z = { garden: 1.75 + p.depth / 2 - v, park: 2 - v, flat: -.44 - p.depth / 2 - v,
      fence: 12.081, balcony: 1.86 - data.railZ, wall: .027 - data.wallZ,
      pitch: .5 - (p.depth / 2 + .24 + v) * Math.cos(angle) }
    near(panel.x, (id==='fence'?5.15:0)+slot.u + half * Math.sin(angle) * Math.sin(yaw))
    near(panel.y, y[id] + data.centerY + half * Math.cos(angle))
    near(panel.z, z[id] + half * Math.sin(angle) * Math.cos(yaw))
  }
})

test('old saves, empty lots and career give the original inputs and results', () => {
  const g = game(), original = config(g), baseline = assessment(g)
  assert.equal('scenery' in original, false)
  g.plan.scenery = []
  assert.deepEqual(config(g), original)
  assert.deepEqual(assessment(g), baseline)
  add(g, 'tree', -2, 7.8)
  const withTree = assessment(g)
  assert.ok(withTree.shadeLoss > 0 && withTree.annual < baseline.annual)
  assert.ok(withTree.score < baseline.score && withTree.score >= baseline.score - 4)
  g.plan.career = true
  assert.deepEqual(config(g), original)
  g.plan.career = false
  g.plan.scenery.pop()
  assert.deepEqual(assessment(g), baseline)
})

test('tree shade moves between individual modules with the clock, orientation and object edits', () => {
  const g = game()
  // Keep the original 12 cm physical baseline independent of planner defaults.
  const w = mod(g.plan.layout[0].model).l
  g.plan.layout.forEach((m, j) => { m.u = (j - .5) * (w + .12) })
  const bare = dayModel(config(g))
  const tree = add(g, 'tree', -2, 7.8)
  const south = dayModel(config(g)), noon = south.at(780)
  assert.ok(noon.shade[0] > .6 && noon.shade[1] < .2)
  assert.ok(noon.panels[0] < noon.panels[1] && noon.panels[1] < bare.at(780).panels[1])
  assert.deepEqual(south.at(0).shade, [0, 0])
  assert.deepEqual(south.at(0).panels, [0, 0])
  tree.scale = .35
  assert.deepEqual(dayModel(config(g)).at(780).panels, bare.at(780).panels)
  tree.scale = 1
  for (const [heading, before, after] of [[-90, 540, 1020], [90, 1020, 540]]) {
    g.plan.azimuth = heading
    const day = dayModel(config(g))
    assert.ok(day.at(before).shade[0] > .5)
    assert.equal(day.at(after).shade[0], 0)
  }
  g.plan.azimuth = 0
  tree.x = 2
  assert.ok(dayModel(config(g)).at(780).shade[1] > .6)
  assert.deepEqual(south.at(780), noon)
})

test('absolute height changes the crown and roof separately from their footprint', () => {
  for (const [kind,base] of [['tree',8],['pine',9],['house',7.858]]) {
    const g=game('park')
    const c=add(g,kind,0,11.8)
    const original=dimensions(c)
    near(original.t,base)
    near(verticalScale(c),1)
    c.height=3
    const low=dayModel(config(g),5).at(780)
    c.height=26
    const high=dayModel(config(g),5).at(780)
    near(verticalScale(c),26/base)
    assert.deepEqual(dimensions(c),{...original,t:26})
    assert.ok(sum(high.panels)<sum(low.panels),kind)
    c.scale=.75
    near(dimensions(c).t,26)
    near(dimensions(c).w,original.w*.75)
    const cfg=config(g)
    assert.deepEqual(dayModel(JSON.parse(JSON.stringify(cfg)),5).at(780),dayModel(cfg,5).at(780))
  }
})

test('broad crowns can overhang the fence, panels, plot edge and one another while the trunks remain clear',()=>{
 const g=game('fence'),p=g.plan,f=sceneryFaces(p).ground
 const tree=add(g,'tree',5.15,11.1,4,45)
 const pine=add(g,'pine',6.15,11.1,4)
 tree.height=10;pine.height=9
 assert.deepEqual(props.tree.range,[.5,4])
 assert.deepEqual(props.pine.range,[.5,4])
 near(dimensions(tree).w,20);near(dimensions(pine).w,15.2)
 assert.equal(firstConflict(p,footprint),null)
 const edge=objectAnchor(p,f,tree,f.width/2-1,0)
 near(edge.x,f.width/2-1,.001)
 assert.match(objectIssue(p,{...tree,z:12},footprint,0),/Zaun/)
 assert.match(objectIssue(p,{...pine,x:5.35},footprint,1),/Objekt/)
 const wide=config(g).scenery
 tree.scale=pine.scale=.5
 const narrow=config(g).scenery
 for(const i of [0,2]){
  assert.deepEqual(wide[i],narrow[i])
  assert.ok(wide[i+1].radius>narrow[i+1].radius)
 }
})

test('a 250 percent neighbouring house can be moved to the outer lot without covering the main home',()=>{
 const g=game('garden'),p=g.plan,f=sceneryFaces(p).neighbourhood
 const house=add(g,'house',f.width/2-10.05,f.origin.z,2.5)
 house.height=8
 assert.deepEqual(props.house.range,[.5,2.5])
 near(dimensions(house).w,20);near(dimensions(house).h,20)
 assert.equal(firstConflict(p,footprint),null)
 assert.match(objectIssue(p,{...house,x:10},footprint,0),/Haupthaus/)
})

test('changing one panel slope re-samples its glass without rotating the other panel or reusing its shade', () => {
  const g = game()
  add(g, 'tree', -2, 7.8)
  // With the regular 2 cm gap the vertical left pane really does shade
  // a narrow strip at 13:00. Separate the panes for this scenery-only check.
  const tight = config(g)
  const rightShade = tilt => dayModel({...tight,panels:[{...tight.panels[0],tilt},tight.panels[1]]}).at(780).shade[1]
  assert.ok(rightShade(90)>rightShade(0))
  g.plan.layout[0].u-=.2
  const c = config(g), [left, right] = c.panels
  const sample = tilt => dayModel({ ...c, panels: [{ ...left, tilt }, right] }).at(780)
  const flat = sample(0), vertical = sample(90)
  assert.notEqual(flat.shade[0], vertical.shade[0])
  assert.equal(flat.shade[1], vertical.shade[1])
  assert.equal(flat.panels[1], vertical.panels[1])
  for (const [result, tilt] of [[flat, 0], [vertical, 90]]) {
    const solo = dayModel({ ...c, tilt, panels: [left] }).at(780)
    near(result.shade[0], solo.shade[0])
    near(result.panels[0], solo.panels[0])
  }
})

test('seasonal gable shadow retains diffuse power and does not double-count opaque overlap', () => {
  const g = game('park'), bare = config(g)
  const house = add(g, 'house', 0, 11.8)
  const cfg = config(g), winter = dayModel(cfg, 11).at(740)
  assert.equal(winter.shade[1], 1)
  assert.ok(winter.panels[1] > 0 && winter.panels[1] < dayModel(bare, 11).at(740).panels[1])
  assert.deepEqual(dayModel(cfg, 5).at(780).panels, dayModel(bare, 5).at(780).panels)
  const doubled = { ...cfg, scenery: cfg.scenery.concat(cfg.scenery) }
  assert.deepEqual(dayModel(doubled, 11).at(740), winter)
  house.yaw = 90
  assert.notEqual(simulate(config(g)).year.pv, simulate(cfg).year.pv)
  house.variant = 1
  const saved = JSON.parse(JSON.stringify(config(g)))
  assert.deepEqual(simulate(config(g)), simulate(saved))
})

test('a raised skylight and a vertical chimney on legal roof slots cast distinct shadows', () => {
  const roof = game('flat'), bare = simulate(config(roof)).year
  add(roof, 'skylight', 0, -1.139, 1.4)
  const glass = config(roof), winter = dayModel(glass, 0).at(769)
  assert.ok(winter.shade[1] > 0 && winter.shade[0] === 0 && winter.shade[2] === 0)
  assert.ok(simulate(glass).year.pv < bare.pv)
  roof.plan.scenery = []
  const chimney = add(roof, 'chimney', 0, -1.41)
  const single = simulate(config(roof)).year.pv
  assert.ok(single < simulate(glass).year.pv)
  chimney.variant = 2
  assert.notEqual(simulate(config(roof)).year.pv, single)
  const pitch = game('pitch')
  add(pitch, 'chimney', -3, -1.28)
  const morning = dayModel(config(pitch)).at(493)
  assert.ok(morning.shade[0] > 0 && morning.shade[3] === 0)
})

test('independent roof edits resize the shadow solids and annual generation without raising the object', () => {
  for (const kind of ['skylight','chimney']) {
    const roof = game('flat'), fixture = add(roof, kind, 0, kind==='skylight'?-1.139:-1.41, kind==='skylight'?1.4:1)
    const original = occluders(roof.plan)
    const energy = () => simulate(config(roof)).year.pv
    const reference = energy()
    const size = dimensions(fixture)
    fixture.w = .36
    const narrow = occluders(roof.plan)
    for (const i of [0,1]) {
      near(narrow[i].planes[0][3]/original[i].planes[0][3], .36/size.w)
      near(narrow[i].planes[4][3],original[i].planes[4][3])
      near(narrow[i].y,original[i].y)
    }
    assert.ok(energy()>reference)
    fixture.d = .49
    const short = occluders(roof.plan)
    for (const i of [0,1]) {
      near(short[i].planes[4][3]/narrow[i].planes[4][3], .49/size.h)
      near(short[i].planes[0][3],narrow[i].planes[0][3])
      near(short[i].y,narrow[i].y)
    }
    assert.deepEqual(occluders(JSON.parse(JSON.stringify(roof.plan))), short)
  }
})

test('same-place A/B keeps the physical shadow and scales Wp before clipping', () => {
  const g = game()
  add(g, 'pine', -2, 7.8)
  const cfg = config(g), ref = cfg.panels[0]
  const pair = dayModel({ ...cfg, panels: [ref, { ...ref, wp: 480 }], watts: 10000 })
  const a = pair.at(780)
  assert.ok(a.shade[0] > 0)
  near(a.shade[0], a.shade[1])
  near(a.panels[0], dayModel(cfg).at(780).panels[0])
  near(a.panels[1], a.panels[0] * 480 / ref.wp)
  const e = pair.energy(1070, 840)
  near(e.panels[1], e.panels[0] * 480 / ref.wp)
})

test('hourly phone data, clipping and daily panel totals reconcile for every station, month and sky', () => {
  const g = game('park')
  add(g, 'house', -9, 3.8)
  add(g, 'tree', 2, 7.2)
  g.plan.layout[2].yaw = -90
  g.built[1].shade = .1
  for (const { id: city } of PRESETS) for (const weather of ['clear', 'cloudy', 'normal']) {
    const cfg = { ...config(g), city, weather }
    const result = simulate(cfg), bare = simulate({ ...cfg, scenery: null })
    assert.ok(result.year.pv < bare.year.pv)
    near(result.year.irradiation, bare.year.irradiation)
    for (const [m, month] of result.months.entries()) {
      const day = dayModel(cfg, m)
      const e = day.energy(0, 1440)
      near(sum(e.panels) * month.days, month.pv + month.clipped)
      near(month.pv, month.used + month.loss + month.feed)
      for (const [hour, h] of month.hours.entries()) {
        // The unshaded store may already be full. Compare the incoming
        // sunlight and inverter path independent of each battery's headroom.
        const b = bare.months[m].hours[hour], dc = h.captured ?? 0
        // Separate gross flows: a store can charge and discharge at
        // different minutes in the same reported hour.
        near(h.battery, h.discharge - h.charge)
        assert.ok(dc >= 0 && dc <= h.charge + 1e-8 && dc <= h.dcSurplus + 1e-8)
        assert.ok(h.pv >= dc && h.pv - dc + h.discharge <= cfg.watts + 1e-8)
        assert.ok(h.pv + h.battery <= cfg.watts + 1e-8)
        assert.ok(h.pv - dc <= b.pv - (b.captured ?? 0) + 1e-8)
        assert.ok(h.pv + h.clipped <= b.pv + b.clipped + 1e-8)
        near(h.pv + h.grid + h.battery, h.feed + h.load)
        const a = day.at(hour * 60 + 15)
        assert.ok(a.shade.every(n => n >= 0 && n <= 1))
        near(sum(a.panels), a.ac + a.limited)
      }
    }
  }
})
