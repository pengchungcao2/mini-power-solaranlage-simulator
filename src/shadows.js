// Render-independent geometry, in the same metre frame as world.slot() and
// atelier3d.syncProps(). Keep the phone's energy inputs JSON-serializable.
import { wallLayout } from './hardware.js'
import { panelZone, dimensions, props, verticalScale, fixtureProfile } from './parcel.js'
import { deckDepth, shellMetrics } from './surfaces.js'
import { neighbourMetrics } from './neighbour.js'

const rad = n => n * Math.PI / 180
const { sin, cos, tan, hypot } = Math

// Centre of the front glass, including the standoff above the mounting plane.
// The working face has local right = +X, outward = +Z before module yaw.
export function panelSurface(p, slot, model) {
  const { u, v, yaw = 0 } = slot
  const { l, h: short, th } = model
  const w = p.id === 'pitch' ? short : l, h = p.id === 'pitch' ? l : short
  const t = rad(p.tilt), s = sin(t), c = cos(t), a = rad(yaw)
  let y, z = panelZone(p, slot, { u: 0, h: 0 })?.z
  switch (p.id) {
    case 'pitch':
      y = shellMetrics(p).dh + (.5 - z) * tan(t) + (.133 + th / 2) / c
      break
    case 'balcony':
      if (p.unitBalcony && model.id === 'flex') {
        y = shellMetrics(p).deckY + v + .63
        z = deckDepth(p) + .027 + th / 2
        break
      }
      y = shellMetrics(p).deckY + v + h + .127 - (h / 2 + .075) * s + (.027 + th / 2) * c
      z = deckDepth(p) + (h / 2 + .075) * c + (.027 + th / 2) * s
      break
    case 'wall':
      y = shellMetrics(p).wallY + p.depth / 2 + v
      z = .027 - wallLayout(w, h, p.tilt, th).wallZ
      break
    case 'fence':
      y = .805 + v
      break
    default:
      y = (p.id === 'flat' ? shellMetrics(p).flatY : .044) + .05 + (h * s + th * c) / 2
  }
  return {
    x: (p.id==='fence'?panelZone(p,slot,{u:0,h:0}).x:u) + th / 2 * sin(a) * s, y: y + th / 2 * c, z: z + th / 2 * cos(a) * s,
    w, h, yaw,
  }
}

// Each small convex solid is defined by a bounding sphere and outward planes.
// Plane [a,b,c,d] bounds a point relative to the centre by ax + by + cz <= d.
// This also represents sloping glass and gables without a tall opaque box.
export function occluders(p) {
  const out = []
  for (const item of p.scenery || []) {
    // A planning exclusion is a decal and has no physical obstruction.
    if (item.kind === 'zone' || !Object.hasOwn(props, item.kind)) continue
    const scale = item.scale ?? 1, yaw = rad(item.yaw || 0)
    if (!(scale > 0) || ![item.x, item.y, item.z, scale, yaw].every(Number.isFinite)) continue
    const { w, h, t } = dimensions({ ...item, scale })
    const add = (rise, radius, planes, opacity = 1, slope = 0, offset = 0) => {
      const ca = cos(yaw), sa = sin(yaw), cs = cos(slope), ss = sin(slope)
      const rotate = (x, y, z) => {
        const depth = z * cs + y * ss
        return [x * ca + depth * sa, y * cs - z * ss, depth * ca - x * sa]
      }
      const [x, y, z] = rotate(offset, rise, 0)
      out.push({
        x: item.x + x, y: item.y + y, z: item.z + z, radius, opacity,
        planes: planes.map(([a, b, c, d]) => [...rotate(a, b, c), d]),
      })
    }
    const box = (width, depth, bottom, top, slope = 0, offset = 0) => {
      const a = width / 2, b = (top - bottom) / 2, c = depth / 2
      add(bottom + b, hypot(a, b, c), [
        [1, 0, 0, a], [-1, 0, 0, a], [0, 1, 0, b], [0, -1, 0, b], [0, 0, 1, c], [0, 0, -1, c],
      ], 1, slope, offset)
    }
    if (item.kind === 'house') {
      const { width, depth, h: eave, peak, roofWidth, run, edge, al } = neighbourMetrics(item.variant)
      const vertical = verticalScale(item), slope = tan(al) * vertical / scale
      box(width * scale, depth * scale, 0, eave * vertical)
      const a = roofWidth / 2 * scale, b = (peak - edge) / 2 * vertical
      add(edge * vertical + b, hypot(a, b, run * scale), [
        [1, 0, 0, a], [-1, 0, 0, a], [0, -1, 0, b],
        [0, 1, slope, b], [0, 1, -slope, b],
      ])
    } else if (item.kind === 'chimney') {
      const profile = fixtureProfile(item, shellMetrics(p).al)
      const sx = profile.x * scale, sz = profile.shaft * scale
      box(.7 * sx, .64 * sz, -.35 * scale, 1.33 * scale)
      box(.85 * sx, .79 * sz, 1.33 * scale, 1.42 * scale)
      const twin = Math.abs(Math.trunc(item.variant)) % 3 === 2
      const diameter = (twin ? .248 : .34) * scale * profile.flue
      for (const x of twin ? [-.187, .187] : [0]) box(diameter, diameter, 1.42 * scale, t, 0, x * sx)
    } else if (item.kind === 'skylight') {
      const slope = shellMetrics(p).al * (item.face === 'rearRoof' ? -1 : 1)
      box(w, h, 0, (slope ? .12 : .05) * scale, slope)
      box(.89 * (w / 1.2), 1.29 * (h / 1.6), 0, t, slope)
    } else {
      const pine = item.kind === 'pine', r = w / 2
      const bottom = (pine ? .1 : .29) * t, crown = t - bottom
      const planes = [[0, -1, 0, 0], [0, 1, 0, crown]]
      // Eight directions around a tapered fir or a rounded broadleaf crown.
      for (let i = 0; i < 8; i++) {
        const a = i * Math.PI / 4, u = cos(a), v = sin(a)
        if (pine) planes.push([u, r * .84 / crown, v, r])
        else planes.push([u, 0, v, r], [u, -r / crown, v, .54 * r], [u, 1.4 * r / crown, v, 1.74 * r])
      }
      for (const plane of planes) plane[3] -= plane[1] * crown / 2
      box(.2, .2, 0, bottom)
      add(bottom + crown / 2, hypot(r * 1.09, crown / 2), planes, pine ? .9 : .82)
    }
  }
  return out
}
