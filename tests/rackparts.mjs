import assert from 'node:assert/strict'
import { test } from 'node:test'
import { Box3, Matrix4, Raycaster, Triangle, Vector3 } from 'three'
import { MOUNTS, createMount, mountPoints } from '../src/mounts.js'
import { hardware, PITCH_GAP } from '../src/hardware.js'
import { solid, contact } from './geometry/mesh-audit.mjs'

const near = (a, b, tol = 1e-6) => assert.ok(Math.abs(a - b) <= tol, a + ' differs from ' + b)
const point = p => new Vector3(p.x, p.y, p.z)
const total = g => g.children.reduce((sum, m) => sum + m.geometry.attributes.position.count, 0)
const frame = g => new Matrix4().makeRotationX((g.userData.angle - 90) * Math.PI / 180)
  .setPosition(0, g.userData.centerY, 0)
function tiled(index, count) {
  return { left: index > 0, right: index + 1 < count, rowIndex: index, rowCount: count }
}

function distanceToPart(part, p) {
  const tri = new Triangle(), v = new Vector3()
  let distance = Infinity
  for (const mesh of part.children) {
    const positions = mesh.geometry.attributes.position
    for (let i = 0; i < positions.count; i += 3) {
      tri.a.fromBufferAttribute(positions, i)
      tri.b.fromBufferAttribute(positions, i + 1)
      tri.c.fromBufferAttribute(positions, i + 2)
      distance = Math.min(distance, tri.closestPointToPoint(p, v).distanceTo(p))
    }
  }
  return distance
}

test('Each placement adds just the held piece, with the target on its surface and no module hardware', () => {
  for (const [site, config] of [['pitch', {}], ['pitch', tiled(1, 4)], ['flat', {}], ['garden', {}], ['park', {}]]) {
    const args = site === 'pitch' ? [site, 1.134, 1.96, 35, .03] : [site, 1.96, 1.134, 20, .03]
    const mount = extras => createMount(...args, { ...config, ...extras })
    const complete = mount({ fasteners: false })
    const targets = mountPoints(...args, config)
    const progress = {}
    assert.ok(mount().getObjectByName('Fasteners'))
    assert.equal(total(mount({ progress })), 0)
    let expected = 0
    for (const q of targets) {
      const { kind, index } = q
      assert.equal(index, progress[kind] ?? 0)
      const one = mount({ only: { kind, index } })
      assert.ok(total(one) > 0)
      assert.deepEqual(one.userData, complete.userData)
      assert.ok(distanceToPart(one, point(q)) < .0005, q.label)
      if (kind === 'stands' || kind === 'rails') {
        assert.ok(q.seats.length > 0)
        for (const seat of q.seats) {
          const contact = new Vector3(...seat)
          assert.ok(distanceToPart(one, contact) < .0005, q.label)
          if (kind === 'stands') near(contact.y, 0)
          else assert.ok(distanceToPart(mount({ progress: { hooks: 4 } }), contact) < .0005)
        }
      }
      expected += total(one)
      progress[kind] = index + 1
      const now = mount({ progress })
      assert.equal(now.getObjectByName('Fasteners'), undefined)
      assert.equal(total(now), expected)
    }
    assert.equal(expected, total(complete))
    assert.deepEqual(mountPoints(...args, { ...config, progress }), targets)
  }
})

test('Only ground or deck frames take blocks, seated on steel without overlapping the pivot or centre coupling', () => {
  for (const site of ['balcony', 'wall', 'fence']) assert.deepEqual(mountPoints(site, 1.96, 1.134), [])
  for (const model of ['ulica', 'aiko', 'joly']) {
    const args = ['flat', model === 'joly' ? 1.96 : 1.762, 1.134, 20, .03]
    const points = mountPoints(...args, { model })
    assert.deepEqual(points.map(q => q.kind), ['stands', 'stands', 'stones', 'stones', 'stones', 'stones'])
    assert.deepEqual(points.slice(2).map(q => [q.side, q.end]), [[-1, -1], [-1, 1], [1, -1], [1, 1]])
    const base = createMount(...args, { model, progress: { stands: 2 } })
    near(new Box3().setFromObject(base).min.y, 0)
    for (const q of points.slice(2)) {
      const block = createMount(...args, { model, only: q })
      const bounds = new Box3().setFromObject(block)
      for (const dx of [-.032, .032]) for (const dz of [-.134, .134, 0]) {
        const from = point(q).add(new Vector3(dx, 0, dz))
        const [below] = new Raycaster(from, new Vector3(0, -1, 0)).intersectObject(base)
        near(below.point.y, bounds.min.y)
      }
      assert.ok(base.children.every(mesh => {
        const a = mesh.geometry.attributes.position, v = new Vector3()
        for (let i = 0; i < a.count; i++) {
          v.fromBufferAttribute(a, i)
          if (v.y > bounds.min.y + 1e-6 && bounds.containsPoint(v)) return false
        }
        return true
      }))
    }
    // At all four fastening sites the hole is open and the surrounding seat touches the rear frame.
    const surface = frame(base)
    const dir = new Vector3(0, 0, -1).transformDirection(surface)
    for (const q of hardware(...args, { model })) {
      const hits = dx => new Raycaster(new Vector3(q.x + dx, q.y, -.014).applyMatrix4(surface), dir, 0, .007)
        .intersectObject(base)
      assert.equal(hits(0).length, 0)
      near(hits(.011)[0].distance, .001)
    }
  }
})

test('R059 tracks sit on each hook and only real extension joints receive splice plates', () => {
  for (let n = 1; n <= 4; n++) for (let i = 0; i < n; i++) {
    const args = ['pitch', 1.134, 1.96, 30, .03]
    const options = tiled(i, n), points = mountPoints(...args, options)
    const hooks = points.filter(q => q.kind === 'hooks')
    assert.deepEqual(hooks.map(q => q.row), n === 1 ? [1, 1, -1, -1] : [1, -1])
    assert.equal(points.filter(q => q.kind === 'joints' && !q.splice).length, hooks.length)
    const joints = points.filter(q => q.splice)
    assert.equal(joints.length, n > 2 && i === 1 ? 2 : 0)
    for (const q of joints) near(q.x, (args[1] + PITCH_GAP) / 2)
    const mount = kind => createMount(...args, { ...options, progress: { [kind]: 4 } })
    const bare = mount('hooks'), rails = mount('rails')
    const normal = new Vector3(0, 1, 0).applyAxisAngle(new Vector3(1, 0, 0), Math.PI / 6)
    const offset = new Vector3(0, 0, .014).applyAxisAngle(new Vector3(1, 0, 0), Math.PI / 6)
    for (const q of hooks) {
      const seat = point(q).add(offset)
      const up = new Raycaster(seat.clone().addScaledVector(normal, -.02), normal).intersectObject(rails)
      const down = new Raycaster(seat.clone().addScaledVector(normal, .02), normal.clone().negate()).intersectObject(bare)
      near(up[0].distance, .02)
      near(down[0].distance, .02)
    }
  }
})

test('R059 leads reach the plug pair and cable exit, clearing the clay and the lower rail at every tilt', () => {
  for (const h of [1.762, 1.96]) for (const tilt of MOUNTS.pitch.angles) {
    const leads = createMount('pitch', 1.134, h, tilt, .03, { only: { kind: 'leads', index: 0 } })
    const surface = frame(leads)
    for (const side of [-1, 1]) {
      const plug = new Vector3(.05 + side * .0075, -.2, -.032).applyMatrix4(surface)
      assert.ok(distanceToPart(leads, plug) < .001)
    }
    const exit = new Vector3(.05, -h / 2, -.06).applyMatrix4(surface)
    assert.ok(distanceToPart(leads, exit) < .0001)
    const inv = surface.invert(), v = new Vector3()
    let crosses = false
    for (const mesh of leads.children.filter(m => /_(dark|red)$/.test(m.name))) {
      const a = mesh.geometry.attributes.position
      for (let i = 0; i < a.count; i++) {
        v.fromBufferAttribute(a, i).applyMatrix4(inv)
        assert.ok(v.z > -.084)
        if (Math.abs(v.y + h / 4) <= .020) {
          crosses = true
          assert.ok(v.z < -.055)
        }
      }
    }
    assert.ok(crosses)
  }
})

test('R059 lead pair and clip miss the lower hook return and adapter on long shared rails', () => {
  for (const h of [1.762, 1.96]) for (let n = 2; n <= 13; n++) for (let i = 0; i < n; i++) {
    const args = ['pitch', 1.134, h, 30, .03]
    const opts = tiled(i, n), points = mountPoints(...args, opts)
    const arm = points.find(q => q.kind === 'hooks' && q.row === -1)
    const saddle = points.find(q => q.kind === 'leads')
    assert.ok(Math.abs(arm.x - saddle.x) >= .058)
    if (Math.abs(arm.x - .05) > .12) continue
    const single = only => createMount(...args, { ...opts, only })
    const leads = single(saddle), run = solid(leads), surface = frame(leads)
    const tag = 'panel ' + (i + 1) + '/' + n + ' at h=' + h
    assert.ok(distanceToPart(leads, point(saddle)) < .0005, tag)
    for (const q of points.filter(q => q.row === -1 && (q.kind === 'hooks' || q.kind === 'joints'))) {
      assert.ok(!contact(run, solid(single(q))), tag + ' vs ' + q.label)
    }
    for (const side of [-1, 1]) {
      const plug = new Vector3(.05 + side * .0075, -.2, -.032).applyMatrix4(surface)
      assert.ok(distanceToPart(leads, plug) < .001, tag)
    }
    assert.ok(distanceToPart(leads, new Vector3(.05, -h / 2, -.06).applyMatrix4(surface)) < .0001, tag)
  }
})
