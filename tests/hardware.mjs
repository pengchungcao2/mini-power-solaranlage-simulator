import assert from 'node:assert/strict'
import { test } from 'node:test'
import { Box3, Group, Matrix4, Quaternion, Raycaster, Vector3 } from 'three'
import { driverContact } from '../src/installation-visual.js'
import { MOUNTS, createMount } from '../src/mounts.js'
import { hookBase } from '../src/roof-hooks.js'
import {
  PITCH_GAP, hardware, makeFastener, mountingHoles, wallLayout, wallAnchors, wallBraces, fasteningMotion
} from '../src/hardware.js'

const panels = [
  ['ulica', 1.762, .547],
  ['joly', 1.960, .545],
  ['aiko', 1.762, .5475],
]
const t = .03, short = 1.134, eps = .000001
const near = (a, b) => assert.ok(Math.abs(a - b) < eps, a + ' differs from ' + b)
const position = p => new Vector3(p.x, p.y, p.z)
const toWorld = g => new Matrix4().makeRotationX((g.userData.angle - 90) * Math.PI / 180)
  .setPosition(0, g.userData.centerY, 0)
const count = g => g.children.reduce((sum, m) => sum + m.geometry.attributes.position.count, 0)
function vertices(g, transform, visit) {
  const v = new Vector3()
  g.updateMatrixWorld(true)
  g.traverse(m => {
    if (!m.isMesh) return
    const matrix = transform.clone().multiply(m.matrixWorld)
    const array = m.geometry.attributes.position
    for (let i = 0; i < array.count; i++) visit(v.fromBufferAttribute(array, i).applyMatrix4(matrix))
  })
}

function checkHead(p) {
  const group = makeFastener(p)
  const head = group.getObjectByName('head')
  assert.ok(head.isMesh)
  assert.ok([-1, 1].includes(p.axis))
  near(group.position.distanceTo(position(p)), 0)
  near(makeFastener(p, { atOrigin: true }).position.length(), 0)
  near(head.getWorldDirection(new Vector3()).distanceTo(new Vector3(...p.direction)), 0)
  head.geometry.computeBoundingBox()
  near(head.geometry.boundingBox.max.z, 0)
  group.updateMatrixWorld(true)
  const body = group.getObjectByName('body')
  const bodyMatrix = body?.matrixWorld.clone()
  head.rotateZ(.75)
  group.updateMatrixWorld(true)
  if (body) assert.ok(bodyMatrix.equals(body.matrixWorld))
  return group
}

test('Only wall slots receive the boring bit. Screw and socket move and turn together through early release.', () => {
  const stage = new Group(), frame = new Group(), tool = new Group()
  frame.rotation.set(.49, -.66, .037)
  frame.position.set(.9, 1.7, .61)
  const spindle = new Group(), hex = new Group(), drill = new Group()
  spindle.name = 'bit'; hex.name = 'driverTip'; drill.name = 'masonry'
  spindle.add(hex, drill); tool.add(spindle); stage.add(frame, tool)
  tool.userData.bitLength = .207
  tool.scale.setScalar(.84)
  for (const point of [
    ...wallAnchors(1.96, short, 70), ...wallBraces(1.96, short, 60),
    ...hardware('pitch', short, 1.96, 25, t, { right: true }),
    ...hardware('balcony', 1.96, short, 90), ...hardware('flat', 1.96, short, 20)
  ]) {
    const bolt = makeFastener(point), head = bolt.getObjectByName('head')
    frame.add(bolt)
    const target = bolt.getWorldPosition(new Vector3())
    const axis = head.getWorldDirection(new Vector3())
    tool.quaternion.setFromUnitVectors(new Vector3(0, 0, 1), axis)
    tool.rotateZ(-.32)
    const move = driverContact(stage, tool, bolt, point.kind, target, axis)
    for (let i = 0; i <= 70; ++i) {
      const progress = i / 100, pose = fasteningMotion(point.kind, progress)
      move(progress)
      assert.equal(drill.visible, point.kind === 'anchor' && progress < .26)
      assert.equal(hex.visible, !drill.visible)
      assert.equal(bolt.visible, !drill.visible)
      const tip = tool.localToWorld(new Vector3(0, 0, -.207))
      near(tip.distanceTo(target.clone().addScaledVector(axis, pose.tip)), 0)
      if (drill.visible) {
        assert.ok(pose.tip >= -.044 - eps)
        continue
      }
      const location = head.getWorldPosition(new Vector3())
      near(location.distanceTo(target.clone().addScaledVector(axis, pose.head)), 0)
      near(spindle.getWorldQuaternion(new Quaternion()).angleTo(head.getWorldQuaternion(new Quaternion())), 0)
      if (progress === .48) near(tip.distanceTo(location), .0021)
      if (progress >= .52) near(location.distanceTo(target), 0)
    }
    move(0)
    assert.equal(bolt.visible, point.kind !== 'anchor')
    frame.remove(bolt)
  }
})

test('All rigid modules and inclinations keep every fastener outside the glass', () => {
  for (const [model, long, y] of panels) {
    assert.deepEqual(mountingHoles(long, short, model), { x: .700, y })
    for (const [site, config] of Object.entries(MOUNTS)) {
      if (site === 'fence') continue
      const [w, h] = config.portrait ? [short, long] : [long, short]
      for (const angle of config.angles) {
        const options = { model, right: true }
        const g = createMount(site, w, h, angle, t, options)
        const pts = hardware(site, w, h, angle, t, options)
        assert.equal(pts.length, 4)
        assert.equal(new Set(pts.map(p => p.id)).size, 4)
        assert.ok(g.getObjectByName('Fasteners'))
        assert.ok(g.children.length <= 6)
        for (const p of pts) {
          const fastener = checkHead(p)
          assert.equal(p.side, Math.sign(p.x))
          assert.equal(p.row, Math.sign(p.y))
          if (p.kind === 'bolt') {
            near(Math.abs(p.x), .700)
            near(Math.abs(p.y), y)
            near(new Box3().setFromObject(fastener).max.z, -t / 2)
            assert.equal(p.axis, -1)
          } else {
            assert.equal(p.axis, 1)
            assert.ok(Math.abs(p.x) > w / 2)
          }
        }
        vertices(g, toWorld(g).invert(), v => {
          if (!Number.isFinite(v.x + v.y + v.z)) assert.fail('Non-finite coordinates')
          if (Math.abs(v.x) < w / 2 - .0105 && Math.abs(v.y) < h / 2 - .0105 && v.z > -t / 2 + eps)
            assert.fail([site, model, angle, 'glass', ...v.toArray()].join(' '))
        })
      }
    }
  }
})

test('A connected R059 row has two end pairs and exactly one mid pair per 22 mm seam', () => {
  near(PITCH_GAP, .022)
  for (let n = 1; n <= 6; n++) {
    const all = []
    for (let i = 0; i < n; i++) {
      const options = { left: i > 0, right: i + 1 < n }
      const points = hardware('pitch', short, 1.960, 30, t, options)
      all.push(...points.map(p => ({ ...p, x: p.x + i * (short + PITCH_GAP) })))
      const both = hardware('pitch', short, 1.960, 30, t, { ...options, includeShared: true })
      assert.equal(both.length, 4)
      if (i > 0) for (const p of both.filter(p => p.side === -1)) {
        assert.equal(p.kind, 'mid')
        const other = all.filter(q => q.kind === 'mid' && q.side === 1 && q.row === p.row
          && Math.abs(q.x - (p.x + i * (short + PITCH_GAP))) < eps)
        assert.equal(other.length, 1)
        near(other[0].y, p.y)
        near(other[0].z, p.z)
      }
    }
    assert.equal(all.filter(p => p.kind === 'end').length, 4)
    assert.equal(all.filter(p => p.kind === 'mid').length, 2 * (n - 1))
  }
})

test('Four R059 panels form two paired sections with one splice and four hooks per rail', () => {
  const centers = []
  for (let i = 0; i < 4; i++) {
    const g = createMount('pitch', short, 1.960, 30, t, {
      left: i > 0, right: i < 3, rowIndex: i, rowCount: 4, fasteners: false,
    })
    const footprint = new Set()
    vertices(g, new Matrix4().makeRotationX(-Math.PI / 6), v => {
      // The flange bears on the batten exposed beneath the lifted tile.
      assert.ok(v.y >= hookBase - eps)
      if (Math.abs(v.y - hookBase) < eps) footprint.add([v.x, v.z].map(q => q.toFixed(5)).join('/'))
    })
    assert.equal(footprint.size, 8)
    centers.push(i * (short + PITCH_GAP)
      + [...footprint].reduce((sum, point) => sum + Number(point.split('/')[0]), 0) / 8)
    const extent = new Box3().setFromObject(g).max.x - short / 2
    near(extent, i === 3 ? .045 : PITCH_GAP / 2 + (i === 1 ? .153 / 2 : 0))
  }
  for (let i = 1; i < centers.length; i++) near(centers[i] - centers[i - 1], 1.400)
})

test('R059 and straight balcony clamps rest on the rails and contact only the 9 mm rim strip', () => {
  for (const site of ['pitch', 'balcony']) {
    const [w, h, angle] = site === 'pitch' ? [short, 1.960, 35] : [1.960, short, 90]
    for (const right of [false, true]) {
      const opts = { fasteners: false, right }
      const mount = createMount(site, w, h, angle, t, opts)
      const transform = toWorld(mount)
      const direction = new Vector3(0, 0, -1).transformDirection(transform)
      for (const p of hardware(site, w, h, angle, t, opts).filter(p => p.kind !== 'bolt')) {
        const m = makeFastener(p)
        const bounds = new Box3().setFromObject(m)
        const mid = p.kind === 'mid'
        near(p.side > 0 ? bounds.min.x : -bounds.max.x, w / 2 - .009)
        if (mid) near(bounds.max.x, w / 2 + .022 + .009)
        const outerX = p.x - p.side * (mid ? .002 : 0)
        const origin = new Vector3(outerX, p.y + .012, .050).applyMatrix4(transform)
        const [hit] = new Raycaster(origin, direction).intersectObject(mount, true)
        assert.ok(hit)
        near(hit.point.applyMatrix4(transform.clone().invert()).z, -t / 2)
        const pads = [Infinity, Infinity]
        vertices(m, new Matrix4(), q => {
          if (q.x * p.side <= w / 2 + eps) pads[0] = Math.min(pads[0], q.z)
          if (q.x * p.side >= w / 2 + PITCH_GAP - eps) pads[1] = Math.min(pads[1], q.z)
        })
        near(pads[0], t / 2 + .003)
        if (mid) near(pads[1], t / 2 + .003)
      }
    }
  }
})

test('B094 separates the frame, four wall anchors and the two telescopic links', () => {
  for (const angle of MOUNTS.wall.angles) {
    const args = [1.960, short, angle, t]
    const base = createMount('wall', ...args, { fasteners: false, braced: false })
    const fixed = createMount('wall', ...args, { fasteners: false, braced: false, anchored: true })
    const arms = createMount('wall', ...args, { fasteners: false, braced: true, anchored: true, braceHeads: false })
    const complete = createMount('wall', ...args, { fasteners: false })
    const layout = wallLayout(...args)
    const frame = toWorld(base)
    assert.equal(base.getObjectByName('Fasteners'), undefined)
    assert.ok(count(base) < count(fixed) && count(fixed) < count(arms) && count(arms) < count(complete))
    assert.equal(fixed.getObjectByName('Fasteners').geometry.attributes.position.count,
      arms.getObjectByName('Fasteners').geometry.attributes.position.count)
    const anchors = wallAnchors(...args), braces = wallBraces(...args)
    assert.equal(anchors.length, 4)
    assert.equal(braces.length, 2)
    for (const p of [...anchors, ...braces]) {
      checkHead(p)
      const world = position(p).applyMatrix4(frame)
      const dir = new Vector3(...p.direction).transformDirection(frame)
      if (p.kind === 'anchor') {
        near(dir.z, 1)
        near(world.z, base.userData.wallZ + .012)
        near(world.y - layout.bottomY, p.row > 0 ? .785 : .120)
        const toward = dir.clone().negate()
        assert.equal(new Raycaster(world, toward, 0, .013).intersectObject(base).length, 0)
        assert.ok(new Raycaster(world.clone().add(new Vector3(.009, 0, 0)), toward, 0, .013).intersectObject(base).length)
      } else {
        near(dir.x, p.side)
        near(world.z, layout.topZ)
        near(world.y, layout.startY)
      }
    }
  }
})

test('B094 cutaways clear the sight lines to both ends of each U-section', () => {
  for (const angle of MOUNTS.wall.angles) {
    const args = [1.960, short, angle, t]
    for (const anchor of [false, true]) {
      const mount = createMount('wall', ...args, {
        fasteners: false, anchorView: anchor, preassembly: !anchor,
      })
      assert.equal(mount.getObjectByName('Fasteners'), undefined)
      const points = anchor ? wallAnchors(...args) : hardware('wall', ...args)
      const frame = toWorld(mount)
      const view = anchor ? frame : new Matrix4().makeRotationY(Math.PI)
        .multiply(new Matrix4().makeRotationX(.22))
      for (const p of points) {
        const from = position(p).applyMatrix4(frame)
        const sight = new Vector3(p.side * .30, .65, .18)
          .addScaledVector(new Vector3(...p.direction).transformDirection(view), .69)
          .transformDirection(view.clone().invert()).transformDirection(frame)
        assert.equal(new Raycaster(from, sight, .0001, .6).intersectObject(mount, true).length, 0)
      }
    }
  }
})

test('Only R059 shares clamps, all other kits keep their own hardware', () => {
  for (const site of ['wall', 'balcony', 'flat', 'garden', 'park']) {
    const angle = site === 'park' ? 20 : MOUNTS[site].angle
    const args = [site, 1.960, short, angle, t]
    const points = hardware(...args, { left: true, right: true })
    assert.deepEqual(points, hardware(...args))
    assert.ok(points.every(p => p.kind === 'bolt' && p.axis === -1))
  }
  const straight = hardware('balcony', 1.960, short, 90, t)
  assert.equal(straight.filter(p => p.row === 1 && p.hook).length, 2)
  assert.equal(straight.filter(p => p.kind === 'end' && p.row === -1).length, 2)
})

test('RENEPV uses twelve separate bands, preserving the rail positions before fastening', () => {
  const args = ['fence', 1.159, 1.009, 90, .0025]
  const bare = createMount(...args, { fasteners: false })
  const fixed = createMount(...args)
  assert.equal(bare.children.length, 0)
  assert.deepEqual(bare.userData, fixed.userData)
  const pts = hardware(...args)
  assert.equal(new Set(pts.map(p => p.id)).size, 12)
  for (const [edge, n] of Object.entries({ top: 4, bottom: 4, left: 2, right: 2 })) {
    for (let i = 0; i < n; i++) {
      const p = pts.find(p => p.id === 'strap:' + edge + ':' + i)
      assert.equal(p.kind, 'strap')
      assert.equal(p.row, Math.sign(p.y))
      assert.equal(p.side, Math.sign(p.x))
      assert.equal(p.axis, 1)
      checkHead(p)
    }
  }
})
