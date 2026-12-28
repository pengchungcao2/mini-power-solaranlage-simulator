import { GAME_PV_FACTOR } from './yield-factor.js'
import {solarbankMax} from './solarbank-max-spec.js'
import {overcast,lightSnowLoss} from './weather-scenarios.js'
import {weatherRecord,weatherDay,historicalProfile} from './weather-history.js'
import sites from './weather-sites.json' with {type:'json'}
import climates from './weather-climate.json' with {type:'json'}
import { glass, panelOcclusion } from './panel-shade.js'

// DWD Climate Data Center, 2005–2024. Station data, filtering and sources in research/energy.md.
const stations = [
  { id: 'munich', name: 'München', station: 'Weihenstephan-Dürnast', dwd: '05404', lat: 48.4024, lon: 11.6946 },
  { id: 'berlin', name: 'Berlin', station: 'Potsdam', dwd: '03987', lat: 52.3812, lon: 13.0622 },
  { id: 'hamburg', name: 'Hamburg', station: 'Hamburg-Fuhlsbüttel', dwd: '01975', lat: 53.6332, lon: 9.9881 },
]
// Preserve the original benchmark geometry at the three DWD stations.
export const CITIES=sites.map(site=>({...site,...stations.find(s=>s.id===site.id)}))
export const WEATHER_SITES=sites
export const PRESETS=CITIES.slice(0,27)
const cityMap=new Map(CITIES.map(c=>[c.id,c]))
const locations=new Map(sites.map(c=>[c.id,c]))

// A fixed non-leap year, representative 15th of each month, common domestic load profile.
const DAYS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
const MID_MONTH = [15, 46, 74, 105, 135, 166, 196, 227, 258, 288, 319, 349]
const LOAD = [45, 37, 32, 30, 32, 44, 75, 110, 97, 81, 79, 87, 118, 100, 83, 87, 98, 125, 162, 175, 151, 129, 95, 63]
const LOAD_YEAR = 365 * LOAD.reduce((a, b) => a + b)
const RAD = Math.PI / 180
const ETA = 0.95 // AC-coupled battery, per direction
export const batteryEfficiency=ETA
export const storageEfficiency=c=>c.batteryEta>0&&c.batteryEta<=1&&Number.isFinite(c.batteryEta)?c.batteryEta:ETA
export const baseLoad=(minute,annual)=>LOAD[Math.floor(minute/60)]*annual*1000/LOAD_YEAR
export const daysInMonth=month=>DAYS[month]
const clamp = (x, lo, hi) => Math.min(hi, Math.max(lo, x))
// Same grid-connected target as liveMeter. Older saves have only the
// discharge floor, so their additional backup target remains 80 percent.
export const backupFraction = value => Number.isFinite(value) ? clamp(value, 0.1, 0.9) : 0.8
const fraction = x => clamp(Number(x) || 0, 0, 1)
const positive = x => Number.isFinite(Number(x)) ? Math.max(0, Number(x)) : 0
const divide = (x, y) => y > 0 ? x / y : 0

// NOAA solar declination and equation of time at midday.
// The DWD hour is already in true solar time. The offset is only for the player clock.
function solarMonth(site, month, observation) {
  const g = 2 * Math.PI * ((observation?.doy ?? MID_MONTH[month]) - 1) / 365
  const { cos, sin } = Math
  const decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g)
    - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
    - 0.002697 * cos(3 * g) + 0.00148 * sin(3 * g)
  const equation = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g)
    - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g))
  const utcOffset = observation?.utcOffset ?? (site.utc + ((site.dst??site.utc<3) && month >= 3 && month <= 9 ? 1 : 0))
  const clockOffset = utcOffset - site.lon / 15 - equation / 60
  const lat = site.lat * RAD
  return { decl, lat, clockOffset }
}

// Hay–Davies transposition with a ground reflectance of 20%.
// At very low sun, treat residual radiation as diffuse to avoid dividing by almost zero.
function onPlane(ghi, dhi, up, incidence, cosTilt, albedo = .2) {
  if (up < 0.06) dhi = ghi
  const beam = Math.max(0, ghi - dhi)
  const anisotropy = fraction(beam / (1361 * Math.max(0.06, up)))
  const rb = clamp(incidence / Math.max(0.06, up), 0, 8)
  const sky = (1 + cosTilt) / 2
  return (beam + dhi * anisotropy) * rb + dhi * (1 - anisotropy) * sky
    + albedo * ghi * (1 - sky)
}

// Huld relative power with JRC c-Si 2025 coefficients, Faiman free-standing modules.
// Fixed optical factor 97%, assumed 1.5 m/s wind, then 14% system losses once.
function power(poa, ambient, effectiveWp, physics) {
  if (poa <= 0 || !effectiveWp) return 0
  const g = poa * 0.97
  const wind = physics?.wind ?? 1.5
  const t = ambient + (physics?.offset ?? 0) + g / (physics?.flush ? 20 + 3.2 * wind : 26.9 + 6.2 * wind) - 25
  const l = Math.log(g / 1000)
  const relative = 1 - 0.006756 * l - 0.016444 * l * l
    - t * (0.003015 + 0.000045 * l + 0.000043 * l * l)
  return effectiveWp * g / 1000 * Math.max(0, relative) * (physics ? 1 - physics.otherLoss / 100 : .86)
}

export function solarVector(city, month, minute, observation) {
  const site = (observation?.normal?locations:cityMap).get(city) ?? CITIES[0]
  const solar = solarMonth(site, month, observation)
  return sunPosition(solar, minute / 60 - solar.clockOffset)
}

function sunPosition({ lat, decl }, solarTime) {
  const { cos, sin } = Math
  const ha = (solarTime - 12) * 15 * RAD
  const up = sin(lat) * sin(decl) + cos(lat) * cos(decl) * cos(ha)
  const south = sin(lat) * cos(decl) * cos(ha) - cos(lat) * sin(decl)
  const west = cos(decl) * sin(ha)
  return { west, south, up }
}

// Cast parallel rays from the mounted glass. The input is plain geometry
// so the phone, saved solar farm and 3D view need no shared rendering state.
function panelShadow(surface, scenery, tilt, modules) {
  if (!surface || !scenery?.length) return modules
  const { x, y, z, w, h, yaw } = surface
  const ca = Math.cos(yaw * RAD), sa = Math.sin(yaw * RAD)
  const ct = Math.cos(tilt), st = Math.sin(tilt)
  const points = []
  const nx = w > h ? 7 : 5, ny = w > h ? 5 : 7
  for (let i = 0; i < nx; i++) for (let j = 0; j < ny; j++) {
    const u = w * ((i + .5) / nx - .5), v = h * ((j + .5) / ny - .5)
    points.push([u * ca - v * ct * sa, v * st, -u * sa - v * ct * ca])
  }
  const light = new Float64Array(points.length)
  const shapes = scenery.map(s => {
    const dx = s.x - x, dy = s.y - y, dz = s.z - z
    // Discard the whole object unless its expanded sphere meets the centre ray.
    const r = s.radius + Math.hypot(w, h) / 2
    const limit = dx * dx + dy * dy + dz * dz - r * r
    const gaps = points.map(([u, v, t]) => s.planes.map(([a, b, c, d]) =>
      d + a * (dx - u) + b * (dy - v) + c * (dz - t)))
    return { dx, dy, dz, limit, gaps, rates: new Float64Array(s.planes.length), shape: s }
  })
  return (eastWest, up, front) => {
    if (up < .06 || up * ct + st * (eastWest * sa + front * ca) <= 0) return 0
    light.fill(1)
    for (const { dx, dy, dz, limit, gaps, rates, shape } of shapes) {
      const projection = Math.max(0, dx * eastWest + dy * up + dz * front)
      if (projection * projection < limit) continue
      for (let k = 0; k < rates.length; k++) {
        const n = shape.planes[k]
        rates[k] = n[0] * eastWest + n[1] * up + n[2] * front
      }
      // Intersect a positive ray with all half-spaces of the solid. An
      // opaque area is counted just once, including overlapping objects.
      ray: for (let j = 0; j < points.length; j++) {
        if (!light[j]) continue
        let enter = 0, leave = Infinity
        const gap = gaps[j]
        for (let k = 0; k < rates.length; k++) {
          const d = rates[k]
          if (d < -1e-10) enter = Math.max(enter, gap[k] / d)
          else if (d > 1e-10) leave = Math.min(leave, gap[k] / d)
          else if (gap[k] < 0) continue ray
          if (enter > leave) continue ray
        }
        light[j] *= 1 - shape.opacity
      }
    }
    let sum = 0
    for (let i = 0; i < light.length; i++) sum += light[i]
    const shade = 1 - sum / light.length
    if (!modules || !sum) return shade
    return Math.min(1, shade + modules(eastWest, up, front, shade ? light : null, nx, ny))
  }
}

// Two entries let the actual plant and the same-place A/B pair coexist.
// Neither weather, storage settings nor clock scrubbing retrace the geometry.
const shadeCache = new Map()
function shadowField(site, azimuth, faces, panels, scenery, occludingPanels, slope) {
  if (!panels.some(p => p.surface)) return null
  const surfaces = panels.map(p => p.surface)
  // An A/B comparison places both alternatives at the same slot. Only the
  // other installed panes cast onto them, never one alternative onto another.
  const extra = occludingPanels?.map(p => [p.surface, Number.isFinite(p.tilt) ? clamp(p.tilt,0,90)*RAD : slope])
  const key = JSON.stringify([site.id, site.lat, site.lon, azimuth, faces.map(f => f.tilt), surfaces, scenery, extra])
  if (shadeCache.has(key)) return shadeCache.get(key)
  const targets = surfaces.map((s, i) => glass(s, faces[i].tilt))
  const panes = extra ? extra.map(([s,t]) => glass(s,t)) : targets
  const blockers = targets.map(t => panelOcclusion(t, panes))
  const sample = surfaces.map((s, i) => panelShadow(s, scenery, faces[i].tilt, blockers[i]))
  const ca = Math.cos(azimuth), sa = Math.sin(azimuth), cache = []
  function field(month, solar, sunrise, step, steps) {
    if (cache[month]) return cache[month]
    // Sample all blockers at the same instants, with or without scenery.
    // The usual minute grid takes one projection per four samples; a
    // measured weather year already uses a coarser five-minute grid.
    // At sin(elevation) < .06 the transposition model treats all light
    // as diffuse. Never interpolate a shadow across this discontinuity.
    const {lat, decl} = solar
    const half = Math.acos(clamp((.06 - Math.sin(lat) * Math.sin(decl)) /
      (Math.cos(lat) * Math.cos(decl)), -1, 1)) * 12 / Math.PI
    const first = Math.max(1, Math.ceil((12 - half - sunrise) * 60 / step))
    const last = steps - first
    const stride = step < 1.5 ? 4 : 1
    const shade = sample.map(() => new Float64Array(steps + 1))
    let previous = first
    for (let i = first; i <= last;) {
      const { west, south, up } = sunPosition(solar, sunrise + i * step / 60)
      // Identical to the scene light's rotation around Y by -plan.azimuth.
      const x = west * ca - south * sa, z = south * ca + west * sa
      for (let j = 0; j < sample.length; j++) {
        if (!sample[j]) continue
        const row = shade[j]
        row[i] = sample[j](x, up, z)
        if (i - previous <= 1) continue
        const delta = (row[i] - row[previous]) / (i - previous)
        for (let t = previous + 1; t < i; t++) row[t] = row[previous] + (t - previous) * delta
      }
      if (i === last) break
      previous = i
      // Resolve the fast-moving shadows at low angles, retaining the
      // original four-minute grid elsewhere and the measured five-minute grid.
      i = Math.min(last, i + (up < .14 ? 1 : stride - i % stride))
    }
    return cache[month] = { shade, first }
  }
  // Only for the partial minute on either side of the direct-light window.
  field.edge = ({ west, south, up }) => {
    const x = west * ca - south * sa, z = south * ca + west * sa
    return sample.map(cast => cast ? cast(x, up, z) : 0)
  }
  if (shadeCache.size >= 2) shadeCache.delete(shadeCache.keys().next().value)
  const result = sample.some(Boolean) ? field : null
  shadeCache.set(key, result)
  return result
}

// Both the hourly report and the moving clock use the same station, solar
// geometry and per-panel system losses. Keep the classes separate until clipping.
function solarSamples(site, month, settings, solar, visit, observation) {
  const { faces, weather, fault } = settings
  const { cos, sin } = Math
  const climate = CLIMATE[site.id]
  if(!observation&&settings.record)observation=historicalProfile(settings.record,climate,month,t=>sunPosition(solar,t).up)
  const { days } = climate.months[month]
  const profiles = observation?.profiles ?? climate.months[month].profiles
  const q = Math.floor(days / 4) / days
  // An undated preview retains the three original, separately clipped classes.
  const shares = observation ? [1] : weather === 'clear' ? [0, 0, 1] : overcast(weather) ? [1, 0, 0]
    : [q, 1 - 2 * q, q]
  // Rain shares the overcast profile. Only the explicit light cover on
  // modules in the snow scenario changes DC power before inverter clipping.
  const cover = !observation && weather === 'snow' ? 1 - lightSnowLoss : 1
  const polarNight = Math.tan(solar.lat)*Math.tan(solar.decl)<=-1
  const derate = polarNight ? 0 : cover * (fault === 'heat' ? 0.7 : fault === 'shadow' ? 0.55 : fault === 'trip' ? 0 : 1)

  for (let i = 0; i < 18; i++) {
    const solarTime = i + 3.5
    const { west, south, up } = sunPosition(solar, solarTime)
    const incidences = faces.map(f => up * cos(f.tilt)
      + sin(f.tilt) * (south * cos(f.azimuth) + west * sin(f.azimuth)))
    const mean = climate.mean[month]
    const ambient = observation?.air[i] ?? (mean + (climate.maximum[month] - mean) * cos((solarTime - 14) * 15 * RAD))
    for (let c = 0; c < shares.length; c++) {
      if (!shares[c]) continue
      const [ghi, dhi] = profiles[c]
      let poa = 0
      const direct = settings.shadows ? [] : null
      // Remove only the beam from GHI. Keep all diffuse irradiance (even
      // circumsolar) and reflected ground light in the shaded part as well.
      const powers = faces.map((face, j) => {
        const slope = cos(face.tilt)
        const sun = onPlane(ghi[i], dhi[i], up, incidences[j], slope, settings.physics?.albedo)
        poa += sun * face.fraction
        const total = power(sun, ambient, face.effectiveWp, settings.physics) * derate
        if (direct) {
          const beam = up < .06 ? 0 : Math.max(0, ghi[i] - dhi[i]) * clamp(incidences[j] / up, 0, 8)
          const diffuse = sun - beam
          direct.push(Math.max(0, total - power(diffuse, ambient, face.effectiveWp, settings.physics) * derate))
        }
        return total
      })
      visit(i, c, shares[c], powers, poa, direct)
    }
  }
}

function production(site, month, settings) {
  const solar = solarMonth(site, month)
  const hours = Array.from({ length: 24 }, () => ({ pv: 0, irradiation: 0, clipped: 0 }))
  function record(i, c, share, powers, poa) {
    const clockStart = i + 3 + solar.clockOffset
    const first = Math.floor(clockStart)
    const overlap = clockStart - first
    const available = powers.reduce((sum, p) => sum + p, 0)
    const pv = Math.min(available, settings.watts)
    for (let j = 0; j < 2; j++) {
      const hour = hours[(first+j+24)%24]
      const weight = share * (j ? overlap : 1 - overlap)
      // Calibrate only after the actual inverter limit. Keep the equivalent
      // curtailed yield in the same units as the panel and AC totals.
      hour.pv += weight * pv * GAME_PV_FACTOR
      hour.irradiation += weight * poa
      hour.clipped += weight * (available - pv) * GAME_PV_FACTOR
      if (settings.dcChargeW && available > pv) {
        const extra = Math.min(available, settings.dcInputW) - pv
        hour.dcSurplus = (hour.dcSurplus || 0) + weight * extra * GAME_PV_FACTOR
      }
    }
  }
  if (settings.shadows || settings.trackers) {
    const { groups } = dayProfiles(settings, month, solar)
    for (let i = 0; i < groups[0].poa.length; i++) {
      for (const { share, hourly, poa } of groups) record(i, null, share, hourly.map(row => row[i]), poa[i])
    }
  } else solarSamples(site, month, settings, solar, record)
  return hours
}

// One-hour report or one-minute clock steps. Power in W, storage above the reserve in Wh.
// Each request is fixed before clamping to the storage bounds. The composed day
// maps x to clamp(x + totalRequest, lowEnd, highEnd). One warm-up from the
// appropriate endpoint yields a periodic state without free energy at midnight.
function dispatch({ ac, dc }, { demand, kwh, reserve, backupReserve, mode, watts, fault, batteryLimitW, batteryChargeLimitW, dcChargeW, batteryEta }, record) {
  const samplesPerHour = ac.length / 24
  const capacity = kwh * 1000
  const minimum = mode === 'backup' ? Math.max(reserve, backupReserve) : reserve
  const usable = mode === 'direct' || fault === 'trip' ? 0 : capacity * (1 - minimum)
  const limit = Math.min(watts, batteryLimitW || capacity / 2)
  const requests = new Float64Array(ac.length)
  let total = 0
  for (let i = 0; i < ac.length; i++) {
    const balance = ac[i] - LOAD[Math.floor(i / samplesPerHour)] * demand * 1000 / LOAD_YEAR
    // A DC store can charge above the grid limit while AC serves the load.
    const extra = dcChargeW && dc ? dc[i] : 0
    const request = extra || balance >= 0 ? Math.min(Math.max(0, balance) + extra, dcChargeW || batteryChargeLimitW || limit) * batteryEta
      : -Math.min(-balance, limit, Math.max(0, watts - ac[i])) / batteryEta
    requests[i] = request / samplesPerHour
    total += requests[i]
  }
  let stored = total > 0 ? usable : 0
  for (let i = 0; i < requests.length; i++) stored = clamp(stored + requests[i], 0, usable)
  for (let i = 0; i < ac.length; i++) {
    const previous = stored
    stored = clamp(stored + requests[i], 0, usable)
    const delta = (stored - previous) * samplesPerHour
    const battery = delta < 0 ? -delta * batteryEta : delta > 0 ? -delta / batteryEta : 0
    const soc = capacity ? fraction(minimum + stored / capacity) : 0
    // Only the DC energy that fit in the store can count towards production.
    const captured = dcChargeW && dc ? Math.min(dc[i], Math.max(0, -battery)) : 0
    const load = LOAD[Math.floor(i / samplesPerHour)] * demand * 1000 / LOAD_YEAR
    const balance = ac[i] + captured + battery - load
    record(i, load, battery, soc, Math.max(0, -balance), Math.max(0, balance), Math.max(0, -battery - delta), captured)
  }
}

function stationHours(settings, month) {
  const hours = production(settings.site, month, settings)
  const profile = { ac: hours.map(h => h.pv), dc: hours.map(h => h.dcSurplus || 0) }
  dispatch(profile, settings, (i, load, battery, soc, grid, feed, loss, captured) => {
    const h = hours[i]
    Object.assign(h, { load, battery, soc, grid, feed, loss })
    if (h.dcSurplus) {
      h.captured = captured
      h.pv += captured
      h.clipped = Math.max(0, h.clipped - captured)
    }
  })
  return hours
}

function summarize(rows, kwp, days) {
  const multiplier = days ? days / 1000 : 1
  const sum = key => rows.reduce((a, h) => a + h[key], 0) * multiplier
  const pv = sum('pv')
  const grid = sum('grid')
  const feed = sum('feed')
  const demand = sum(days ? 'load' : 'demand')
  const used = Math.max(0, demand - grid)
  const specific = divide(pv, kwp)
  const irradiation = sum('irradiation')
  return {
    pv, used, grid, feed, demand, specific,
    self: fraction(divide(used, pv)),
    supply: fraction(divide(used, demand)),
    pr: fraction(divide(specific, irradiation)),
    loss: sum('loss'), clipped: sum('clipped'), irradiation,
  }
}

// Four parallel inputs with up to three branches each. A commissioning
// survey retains the actual input assignment, previews use balanced groups.
export function bankInputs(n, ports, perInput=3) {
  if (!Number.isInteger(n) || n < 5 || n > perInput*4) return null
  const counts = [0,0,0,0]
  if (ports?.length === n && Array.from(ports).every(v =>
    Number.isInteger(v) && v >= 1 && v <= 4 && ++counts[v-1] <= perInput)) return Array.from(ports)
  return Array.from({length:n}, (_, i) => 1 + Math.floor(i * 4 / n))
}
function systemSettings({
  city = 'munich', azimuth = 0, tilt = 30, panels = [], watts = 800,
  kwh = 0, demand = 3200, mode = 'auto', reserve = 0.1, backupReserve,
  weather = 'normal', fault = 'none', scenery, physics, series, seriesPanels, inputLimitW, batteryLimitW, batteryChargeLimitW, batteryEta, occludingPanels, dcInputW, dcChargeW,
} = {}, dated=false) {
  const source=dated&&weather==='normal'?locations:cityMap
  const site = source.get(city) ?? source.get('munich')
  const wp = panels.reduce((sum, p) => sum + positive(p.wp), 0)
  const direction = angle => (Number(angle) % 360 || 0) * RAD
  const slope = clamp(Number(tilt) || 0, 0, 90) * RAD
  const faces = panels.map(panel => {
    const size = positive(panel.wp)
    return {
      azimuth: direction(panel.azimuth ?? azimuth),
      tilt: Number.isFinite(panel.tilt) ? clamp(panel.tilt, 0, 90) * RAD : slope,
      effectiveWp: size * (1 - fraction(panel.shade)),
      fraction: wp > 0 ? size / wp : 1 / panels.length,
    }
  })
  const shadows = shadowField(site, direction(azimuth), faces, panels, scenery, occludingPanels, slope)
  const runs = []
  if (Number.isInteger(series) && series > 0 && series <= 4 && panels.length >= 5) {
    // AE111 uses series current matching and also caps each MPPT.
    // Other string inverters keep their pre-existing conversion model.
    const limit = inputLimitW===solarbankMax.inputWatts ? inputLimitW : undefined
    // Imported surveys never reorder the physical panel array. Use all
    // groups or none so an incomplete mapping cannot count a panel twice.
    const order = limit && Array.isArray(seriesPanels) && seriesPanels.length === series &&
      seriesPanels.every(row => Array.isArray(row) && row.length) && seriesPanels.flat()
    const linked = order && order.length === panels.length && new Set(order).size === panels.length &&
      order.every(i => Number.isInteger(i) && i >= 0 && i < panels.length)
    for (let s = 0; s < series; s++) {
      const start = Math.ceil(s * panels.length / series), end = Math.ceil((s + 1) * panels.length / series)
      const indices = linked ? seriesPanels[s] : Array.from({length:end-start},(_,i)=>start+i)
      const members = indices.map(i=>panels[i]), first=faces[indices[0]]
      const uniform = indices.every(i => faces[i].azimuth === first.azimuth && faces[i].tilt === first.tilt)
      const equal = !shadows && uniform && members.every(p => p.wp === members[0].wp && p.shade === members[0].shade)
      if (equal && !limit) continue
      const allowed = members.length >= 5 && members.length <= 10 && members.every(p => [450, 480, 500].includes(p.wp))
        && (uniform && members.every(p => p.wp === members[0].wp) || members.every(p => p.tigo === true))
      runs.push({ indices, limit, optimized: equal?null:members.map(p => allowed && p.tigo === true) })
    }
  } else if(inputLimitW===750&&panels.length<=4){
    for(let i=0;i<panels.length;i++)runs.push({indices:[i],limit:750})
  } else if(inputLimitW===625 && panels.length>=4 && panels.length<=8){
    // SunEnergyXT comparison assumption, not an electrical rating.
    // Pool four inputs after shading and before the single yield adjustment.
    runs.push({indices:panels.map((_,i)=>i),limit:4*inputLimitW})
  } else if (panels.some(p => p.mppt)||inputLimitW===625) {
    const limit = inputLimitW===625||inputLimitW===900 ? inputLimitW : 1250
    const ports = bankInputs(panels.length, panels.map(p => p.mppt), limit<1250?2:3)
    for (let k = 1; ports && k <= 4; k++) {
      const indices = ports.flatMap((port, i) => port === k ? [i] : [])
      if (indices.length) runs.push({indices,limit})
    }
  }
  return {
    site, wp, faces, physics, azimuth: direction(azimuth), trackers: runs.length ? runs : null,
    watts: positive(watts), kwh: positive(kwh), demand: positive(demand),
    tilt: slope, shadows,
    dcInputW: positive(dcInputW),
    batteryEta: storageEfficiency({batteryEta}),
    batteryChargeLimitW: positive(batteryChargeLimitW),
    dcChargeW: kwh > 0 && dcInputW > watts ? positive(dcChargeW) : 0,
    reserve: fraction(reserve), backupReserve: backupFraction(backupReserve), mode, weather, fault, batteryLimitW: positive(batteryLimitW),
  }
}

/**
 * Estimates one non-leap year from DWD climatology. Angles in degrees with
 * south = 0, east = -90, west = 90. Energy in kWh, hourly AC power in W,
 * battery positive on discharge, ratios in [0, 1]. Offline only affects telemetry.
 */
export function simulate(config) {
  const settings = systemSettings(config)
  const { wp, faces } = settings
  // An empty installation still has an irradiation reference for the report.
  if (!faces.length) faces.push({ azimuth: settings.azimuth, tilt: settings.tilt, fraction: 1, effectiveWp: 0 })
  // The unmarked API retains the original hourly DWD station benchmark.
  const profiles = config?.pvStep === 'minute' && reportProfiles(config, settings)
  const months = DAYS.map((days, index) => {
    const hours = profiles ? reportHours(settings, profiles[index]) : stationHours(settings, index)
    return { ...summarize(hours, wp / 1000, days), days, hours }
  })
  return { months, year: summarize(months, wp / 1000) }
}

// Interpolate the solar-hour centres with a monotone cubic. The two outer
// knots lie on the geometric horizon. Redistribute residual twilight energy
// over the lit period so the pre-limit daily total matches the hourly report.
function daylightCurve(hourly, sunrise, sunset, steps) {
  const x = [0], y = [0]
  for (let i = 0; i < hourly.length; i++) {
    const time = i + 3.5
    if (time > sunrise && time < sunset) {
      x.push((time - sunrise) * steps / (sunset - sunrise))
      y.push(hourly[i])
    }
  }
  // Near the polar night a whole daylight window can lie between the
  // 11:30 and 12:30 sample centres. Retain its Wh at solar noon.
  if(x.length===1&&sunset>sunrise){
    x.push(steps/2)
    y.push(hourly.reduce((a,b)=>a+b,0))
  }
  x.push(steps)
  y.push(0)
  const slope = new Float64Array(x.length)
  for (let i = 1; i < x.length - 1; i++) {
    const left = (y[i] - y[i - 1]) / (x[i] - x[i - 1])
    const right = (y[i + 1] - y[i]) / (x[i + 1] - x[i])
    if (left * right > 0) slope[i] = 2 * left * right / (left + right)
  }
  const curve = new Float64Array(steps + 1)
  let sum = 0
  for (let i = 1, k = 0; i < steps; i++) {
    if (i > x[k + 1]) k++
    const width = x[k + 1] - x[k]
    const t = (i - x[k]) / width
    curve[i] = y[k] + (y[k + 1] - y[k]) * t * t * (3 - 2 * t)
      + width * t * (1 - t) * ((1 - t) * slope[k] - t * slope[k + 1])
    sum += curve[i]
  }
  const targetWh = hourly.reduce((a, b) => a + b, 0)
  const scale = divide(targetWh, sum * (sunset - sunrise) / steps)
  for (let i = 1; i < steps; i++) curve[i] *= scale
  return curve
}

const DAY = 1440
const clockMinute = t => (t % DAY + DAY) % DAY

// Interpolate the removable part of two adjoining solar hours. Accumulating
// the same Wh back into those hours preserves the original DWD time bins
// and gives the report and the animated array identical pre-limit energy.
function applyShade(curve, hourly, direct, shade, sunrise, step, first) {
  const removed = new Float64Array(hourly.length)
  const dt = step / 60
  // The display interpolates power linearly. Keep the two minute segments
  // straddling the cutoff clear so no direct loss leaks into diffuse light.
  const edge = first + (step < 1.5 ? 1 : 0)
  for (let i = edge; i < curve.length - edge; i++) {
    if (!shade[i] || !curve[i]) continue
    const time = sunrise + i * dt - 3.5
    const k = Math.floor(time), u = time - k
    const f = u * u * (3 - 2 * u)
    const left = (direct[k] || 0) * (1 - f), right = (direct[k + 1] || 0) * f
    if (!(left + right)) continue
    const total = (hourly[k] || 0) * (1 - f) + (hourly[k + 1] || 0) * f
    const scale = shade[i] * Math.min(1, curve[i] / total)
    curve[i] = Math.max(0, curve[i] - (left + right) * scale)
    if (left) removed[k] += left * scale * dt
    if (right) removed[k + 1] += right * scale * dt
  }
  for (let i = 0; i < hourly.length; i++) hourly[i] = Math.max(0, hourly[i] - removed[i])
}

// Same current candidates and bypass approximation as SolarShadeField.inl.
// Input powers already exclude the energy blocked by the obstruction.
export function seriesRatio(power, optimized) {
  let total = 0, best = 0, assisted = 0
  for (let k = 0; k < power.length; k++) {
    total += power[k]
    let bare = 0, extra = 0
    for (let i = 0; i < power.length; i++) {
      if (power[i] >= power[k]) bare += power[k]
      else if (optimized[i]) extra += power[i]
    }
    best = Math.max(best, bare)
    assisted = Math.max(assisted, bare + extra)
  }
  return total ? 1 - .5 * Math.max(0, total - best - .8 * (assisted - best)) / total : 1
}
function applyTrackers(group, runs, sunrise, step) {
  for (const { indices, optimized, limit } of runs) {
    const power = new Float64Array(indices.length)
    const hourly = indices.map(j => group.hourly[j])
    const curves = indices.map(j => group.curves[j])
    const lost = curves.map(() => new Float64Array(18))
    for (let t = 1; t < curves[0].length - 1; t++) {
      let sum = 0
      for (let j = 0; j < power.length; j++) sum += power[j] = curves[j][t]
      // Parallel branches share an input limit, never a series current.
      let ratio = optimized ? seriesRatio(power, optimized) : 1
      if (limit && sum * ratio > limit) ratio = limit / sum
      if (ratio === 1) continue
      const hour = clamp(Math.floor(sunrise + t * step / 60) - 3, 0, 17)
      for (let j = 0; j < power.length; j++) {
        curves[j][t] *= ratio
        lost[j][hour] += (power[j] - curves[j][t]) * step / 60
      }
    }
    // The daylight interpolation can span an empty adjacent hour. Carry
    // any remainder into a lit bin without going below zero or losing Wh.
    for (let j = 0; j < power.length; j++) {
      let carry = 0
      for (let i = 0; i < 18; i++) {
        const net = hourly[j][i] - lost[j][i] - carry
        hourly[j][i] = Math.max(0, net)
        carry = Math.max(0, -net)
      }
      for (let i = 17; i >= 0 && carry > 0; i--) {
        const used = Math.min(hourly[j][i], carry)
        hourly[j][i] -= used
        carry -= used
      }
    }
  }
}
function lightGrid(solar,observation){
  const halfDay = Math.acos(clamp(-Math.tan(solar.lat) * Math.tan(solar.decl),-1,1)) * 12 / Math.PI
  // Keep the solar curve inside the local clock even during polar day.
  // A polar night gets two zero endpoints and never divides by zero.
  const sunrise = Math.max(12-halfDay,-solar.clockOffset), sunset = Math.min(12+halfDay,24-solar.clockOffset)
  const steps = Math.max(2,observation ? 4 * Math.ceil((sunset - sunrise) * 3) : Math.ceil((sunset - sunrise) * 60))
  const step = (sunset - sunrise) * 60 / steps || 1
  return {sunrise,sunset,step,steps}
}
function dayProfiles(settings, month, solar, observation) {
  const { site, faces, shadows } = settings
  const {sunrise,sunset,step,steps}=lightGrid(solar,observation)
  const dawn = Math.max(0,(sunrise + solar.clockOffset) * 60)
  // Distinguish day-specific shadow grids from the twelve standard monthly grids.
  let shade,first
  if(shadows&&settings.record){
    // Trace obstacles once a month. Map those fractions onto the true
    // daylight span of this date instead of reusing a different array size.
    const ref=solarMonth(site,month),grid=lightGrid(ref)
    const reference=shadows(month,ref,grid.sunrise,grid.step,grid.steps)
    const scale=grid.steps/steps
    first=Math.max(1,Math.ceil(reference.first/scale))
    shade=reference.shade.map(values=>{
      const row=new Float64Array(steps+1)
      for(let i=1;i<steps;i++){
        const x=i*scale,k=Math.min(grid.steps-1,Math.floor(x))
        row[i]=values[k]+(values[k+1]-values[k])*(x-k)
      }
      return row
    })
  }else if(shadows){
    const ref=shadows(observation ? observation.doy+12 : month,solar,sunrise,step,steps)
    shade=ref.shade
    first=ref.first
  }
  const classes = []
  solarSamples(site, month, settings, solar, (i, c, share, powers, poa, direct) => {
    const group = classes[c] ??= { share, hourly: faces.map(() => []), poa: [], direct: faces.map(() => []) }
    group.poa[i] = poa
    powers.forEach((value, j) => {
      group.hourly[j][i] = value
      if (direct) group.direct[j][i] = direct[j]
    })
  }, observation)
  const groups = classes.filter(Boolean)
  for (const group of groups) {
    // Equal modules on a rack have the same curve before spatial shadows.
    // Interpolate it once, but never share a mutable curve between panes.
    const reference = group.hourly[0]
    const curves = group.curves = []
    for (const row of group.hourly) {
      curves.push(curves.length && row.every((w, i) => w === reference[i])
        ? curves[0].slice() : daylightCurve(row, sunrise, sunset, steps))
    }
    if (shade) for (let j = 0; j < curves.length; j++)
      applyShade(curves[j], group.hourly[j], group.direct[j], shade[j], sunrise, step, first)
    if (settings.trackers) applyTrackers(group, settings.trackers, sunrise, step)
  }
  return { groups, shade, first, dawn, step, steps }
}

// The comparison desk applies wire, converter and battery losses separately.
// Integrate each minute into its local five-minute bin without smoothing away
// overproduction or mixing different weather classes before the inverter.
export function laboratoryIrradiation(config) {
  const settings = systemSettings(config,!config.observations)
  const {site} = settings
  let offset=0
  function groupDay(days,month,observation) {
    const {groups,dawn,step,steps} = dayProfiles(settings,month,solarMonth(site,month,observation??settings.record),observation)
    let cumulative=0,allocated=0
    return groups.map(({share,curves}) => {
      const byPanel=curves.map(curve=>{
        const w=new Float64Array(288)
        for(let i=0;i<steps;i++){
          const begin=dawn+i*step, end=begin+step, bin=Math.floor(begin/5)
          const right=Math.max(0,end-5*(bin+1)), sum=(curve[i]+curve[i+1])*.1
          w[bin]+=sum*(step-right)
          if(right>0)w[bin+1]+=sum*right
        }
        return w
      })
      cumulative+=share
      const end=Math.round(days*cumulative),count=end-allocated
      allocated=end
      return {days:count,byPanel}
    })
  }
  return DAYS.map((days,month) => {
    if(config.observations)return Array.from({length:days},()=>groupDay(1,month,config.observations[offset++])[0])
    if(settings.weather!=='normal')return groupDay(days,month)
    return Array.from({length:days},(_,i)=>{
      settings.record=weatherRecord(site.id,month,i+1)
      return groupDay(1,month)[0]
    })
  })
}

/**
 * A weighted preview for month 0..11, or a dated day when a one-based
 * day of month is provided. Inputs are local
 * clock minutes. panels keeps configuration order, before the shared inverter
 * limit. at() returns W and a unit sun vector. Optional shade gives the
 * blocked fraction of direct light per panel. energy() returns kWh.
 */
export function dayModel(config, month = 5, date) {
  month = clamp(Math.trunc(month) || 0, 0, 11)
  const settings=systemSettings(config,weatherDay(month,date,config?.weather)>=0)
  settings.record=weatherRecord(settings.site.id,month,date,settings.weather)
  return dailyArray(settings, month, false)
}

// Keep only the integrated minute inputs for a year, never all panel meshes
// and curves. The same geometry is reused across every day and battery size.
export function powerCalendar(config){
  const settings=systemSettings(config,true),cache=[]
  return (month,date)=>{
    const index=weatherDay(month,date,settings.weather)
    const key=index<0?365+month:index
    if(cache[key])return cache[key]
    settings.record=weatherRecord(settings.site.id,month,date,settings.weather)
    return cache[key]=dailyArray(settings,month,'meter')
  }
}

function dailyArray(settings, month, report) {
  const { site, faces, watts, dcInputW } = settings
  const solar = solarMonth(site, month,settings.record)
  const { groups, shade, first, dawn, step, steps } = dayProfiles(settings, month, solar)

  // A minute grid built once per configuration keeps frame work proportional
  // to the number of panels, independently of the selected time span.
  const empty = () => new Float64Array(steps + 1)
  const panels = report ? null : faces.map(empty), ac = empty(), limited = empty()
  // Only an integrated storage input can recover power above the AC limit.
  // Cap each weather class separately before averaging. Retain the original
  // AC and clipped curves as the reference before storage dispatch.
  const surplus = dcInputW > watts ? empty() : null
  for (const { share, curves } of groups) {
    const available = empty()
    curves.forEach((curve, j) => {
      for (let i = 1; i < steps; i++) {
        if (panels) panels[j][i] += share * curve[i]
        available[i] += curve[i]
      }
    })
    for (let i = 1; i < steps; i++) {
      ac[i] += share * Math.min(watts, available[i])
      limited[i] += share * Math.max(0, available[i] - watts)
      if (surplus) surplus[i] += share * Math.max(0, Math.min(dcInputW, available[i]) - watts)
    }
  }

  const position = time => clamp((time - dawn) / step, 0, steps)
  function at(minutes) {
    const time = clockMinute(minutes)
    const sun = sunPosition(solar, time / 60 - solar.clockOffset)
    if (sun.up <= 0) {
      if (shade) sun.shade = shade.map(() => 0)
      return { ...sun, panels: panels.map(() => 0), ac: 0, limited: 0, dcSurplus: 0 }
    }
    const pos = position(time)
    const i = Math.min(steps - 1, Math.floor(pos)), t = pos - i
    const read = curve => curve[i] * (1 - t) + curve[i + 1] * t
    if (shade) sun.shade = sun.up < .06 ? shade.map(() => 0)
      : i < first || i >= steps - first ? settings.shadows.edge(sun) : shade.map(read)
    const values = panels.map(read)
    const total = values.reduce((a, b) => a + b, 0)
    const output = clamp(total - read(limited), 0, watts)
    // Keep curves in their original units through all clipping. Only the
    // displayed power and integrated production receive the game factor.
    for (let j = 0; j < values.length; j++) values[j] *= GAME_PV_FACTOR
    return { ...sun, panels: values, ac: output * GAME_PV_FACTOR, limited: (total - output) * GAME_PV_FACTOR,
      dcSurplus: surplus ? read(surplus) * GAME_PV_FACTOR : 0 }
  }

  // Exact integral of each displayed piecewise-linear curve, including
  // fractional minutes at both ends of a range. Both horizon samples are 0.
  function integral(curve) {
    const prefix = empty()
    for (let i = 1; i <= steps; i++) {
      prefix[i] = prefix[i - 1] + (curve[i - 1] + curve[i]) / 2
    }
    const through = pos => {
      if (pos >= steps) return prefix[steps]
      const i = Math.floor(pos), t = pos - i
      return prefix[i] + t * (curve[i] + (curve[i + 1] - curve[i]) * t / 2)
    }
    return (start, end, days) =>
      (days * prefix[steps] + through(end) - through(start)) * step / 60000 * GAME_PV_FACTOR
  }
  const acEnergy = integral(ac)
  const dcEnergy = surplus && integral(surplus)
  const minutePower = i => acEnergy(position(i),position(i+1),0)*60000
  const minuteSurplus = i => dcEnergy ? dcEnergy(position(i),position(i+1),0)*60000 : 0
  function profile() {
    const data = { ac: new Float64Array(DAY), dc: surplus ? new Float64Array(DAY) : null }
    for (let i = Math.floor(dawn); i < dawn + steps * step; i++) {
      data.ac[i] = minutePower(i)
      if (data.dc) data.dc[i] = minuteSurplus(i)
    }
    return data
  }
  if (report==='meter') {
    const {ac,dc}=profile()
    return {ac,surplus:dc}
  }
  if (report) {
    const data = profile(), lost = integral(limited)
    // Keep irradiation in its source bins. Only electrical power is clipped
    // and integrated on the clock, with the yield factor already applied.
    data.hours = Array.from({ length: 24 }, (_, h) => {
      const a = position(h * 60), b = position((h + 1) * 60)
      return { irradiation: 0, pv: acEnergy(a, b, 0) * 1000, clipped: lost(a, b, 0) * 1000 }
    })
    for (let i = 0; i < groups[0].poa.length; i++) {
      const start = i + 3 + solar.clockOffset, h = Math.floor(start), fraction = start - h
      for (const { share, poa } of groups) {
        data.hours[(h+24)%24].irradiation += share * (1 - fraction) * poa[i]
        data.hours[(h+25)%24].irradiation += share * fraction * poa[i]
      }
    }
    return data
  }
  const panelEnergy = panels.map(integral)
  function energy(startMinutes, endMinutes) {
    const delta = endMinutes - startMinutes
    const duration = delta > 0 ? delta : DAY + delta % DAY
    const start = clockMinute(startMinutes)
    const end = start + duration
    const a = position(start), b = position(end % DAY), days = Math.floor(end / DAY)
    return { panels: panelEnergy.map(sum => sum(a, b, days)), ac: acEnergy(a, b, days) }
  }
  // The graph and A/B comparison only need at() and energy(). Build the
  // household ledger on demand, once, so jumping in time never double-counts
  // consumption or resets a partly charged battery. Each row is a minute's
  // mean W from the exact integral of the displayed AC curve.
  let ledger
  function makeLedger() {
    const result = [{ used: 0, feed: 0, grid: 0, loss: 0, soc: 0, captured: 0 }]
    dispatch(profile(), settings, (i, load, battery, soc, grid, feed, loss, captured) => {
      const prev = result[i]
      prev.captureW = captured
      result.push({
        used: prev.used + Math.max(0, load - grid) / 60000,
        feed: prev.feed + feed / 60000,
        grid: prev.grid + grid / 60000,
        loss: prev.loss + loss / 60000,
        captured: prev.captured + captured / 60000,
        soc,
      })
    })
    result[0].soc = result[DAY].soc
    result[DAY].captureW = 0
    return result
  }
  // Completed local minutes since 00:00. Unlike energy(0, 0), today(0) is
  // empty. Pass 1440 to inspect the end of the day before the clock wraps.
  function today(minutes) {
    ledger ??= makeLedger()
    const minute = clamp(Math.floor(minutes) || 0, 0, DAY)
    const end = position(minute)
    return {
      panels: panelEnergy.map(sum => sum(0, end, 0)),
      ac: acEnergy(0, end, 0),
      ...ledger[minute],
    }
  }
  return { at, energy, today, minutePower, minuteSurplus }
}

// Keep only the two most recent sets of 12 representative days. Power is
// independent of battery capacity, reserve, consumption and billing rates.
// Each dispatch gets fresh rows, including when a user adjusts the load.
const reportCache = new Map()
function reportProfiles(config, settings) {
  const { site, faces, tilt, azimuth, physics, watts, dcInputW, trackers, weather, fault } = settings
  const key = JSON.stringify([site.id, faces, tilt, azimuth, physics, watts, dcInputW, trackers, weather, fault,
    config.panels?.map(p => p.surface), config.scenery, config.occludingPanels])
  if (reportCache.has(key)) return reportCache.get(key)
  const profiles = DAYS.map((_, month) => dailyArray(settings, month, true))
  if (reportCache.size >= 2) reportCache.delete(reportCache.keys().next().value)
  reportCache.set(key, profiles)
  return profiles
}

function reportHours(settings, profile) {
  const hours = profile.hours.map(h => ({ ...h, load: 0, battery: 0, charge: 0, discharge: 0, soc: 0,
    feed: 0, grid: 0, loss: 0, captured: 0, dcSurplus: 0 }))
  dispatch(profile, settings, (i, load, battery, soc, grid, feed, loss, captured) => {
    const h = hours[Math.floor(i / 60)]
    h.load = load
    h.soc = soc
    // Charging, discharging, import and export can all occur at different
    // minutes of one hour. Retain the actual flows, not only the net power.
    h.charge += Math.max(0, -battery) / 60
    h.discharge += Math.max(0, battery) / 60
    h.grid += grid / 60
    h.feed += feed / 60
    h.loss += loss / 60
    h.captured += captured / 60
    if (profile.dc) h.dcSurplus += profile.dc[i] / 60
  })
  for (const h of hours) {
    h.battery = h.discharge - h.charge
    h.pv += h.captured
    h.clipped = Math.max(0, h.clipped - h.captured)
  }
  return hours
}

// Monthly mean temperature and mean daily maximum in °C.
// The 3 profiles in each month describe dim / middle / bright days.
// Each pair holds [GHI, DHI] in W/m² from 03–04 to 20–21 true solar time.
const CLIMATE = {
  ...climates,
  munich: {
    mean: [0,1.2,5,9.3,13,17.2,18.8,18.5,14.1,9.4,4.5,1.4],
    maximum: [2.9,5,10,15.1,18.5,23,25,24.7,19.8,14.1,7.8,4.2],
    months: [
      { days: 578, profiles: [
        [[0,0,0,0,1.1,17.4,44.4,64,75.6,72.6,61.2,40.3,17.7,1.4,0,0,0,0],[0,0,0,0,1,17.1,43.7,63.8,75.3,72.2,60.4,39.8,17,1.2,0,0,0,0]],
        [[0,0,0,0,3.6,37.4,91.7,138.4,162,160.4,139.5,91.7,36.8,3.5,0,0,0,0],[0,0,0,0,3.4,34,82.6,125,145.8,143.9,120.4,78.4,33.4,3.3,0,0,0,0]],
        [[0,0,0,0,7.8,71.1,171.7,263.5,315.4,321.8,269.1,173.1,70.4,6.3,0,0,0,0],[0,0,0,0,6.4,46.1,91.3,121.9,131.9,126.8,112.3,83.4,43,5.4,0,0,0,0]],
      ] },
      { days: 498, profiles: [
        [[0,0,0,0.3,14.4,46.6,78.6,107.6,125.4,125.7,107.8,80.4,47.8,14.3,0.4,0,0,0],[0,0,0,0.3,13.8,46,77.9,106.9,124.3,124.4,106,79.4,45.8,13.3,0.3,0,0,0]],
        [[0,0,0,0.8,28.2,98.2,181.3,254.3,292.5,286.2,237.4,175.8,101.7,31.1,0.8,0,0,0],[0,0,0,0.8,24.9,81.2,143.5,189.9,213.9,211.5,178.6,133.1,80,26,0.8,0,0,0]],
        [[0,0,0,3.2,66.3,198.3,331.2,439,491.9,491.6,443.6,336.6,198.7,65.6,2.4,0,0,0],[0,0,0,2.6,37.8,85.4,118.6,139.5,149.8,145.3,136.9,109.6,85.6,37.3,1.9,0,0,0]],
      ] },
      { days: 563, profiles: [
        [[0,0,0.1,13.6,55.3,98.8,148.8,178.5,187.4,180.6,163.5,137.6,94.9,52.7,14.8,0.2,0,0],[0,0,0.1,12.7,52.6,92.8,137.5,170,179.1,172.2,154.5,127.3,89.1,48.5,13.2,0.2,0,0]],
        [[0,0,0.4,25.3,111.3,222.8,328.3,403.4,438.5,444.1,408.2,327.4,219.5,111.2,23.2,0.4,0,0],[0,0,0.3,20.7,77.9,141.6,198.1,238.7,255.9,250.9,224.9,186.4,133.7,76.5,18.8,0.3,0,0]],
        [[0,0,1.5,57.8,203.1,375.2,521.8,628.2,679.7,676.5,621.7,512.9,366.3,198.4,55.3,1.1,0,0],[0,0,1.3,33.5,83.2,116.4,134.8,142.5,143,145.2,145.9,122.9,109.2,81.1,32.6,1,0,0]],
      ] },
      { days: 554, profiles: [
        [[0,0.1,10.7,49.5,99.7,157.8,201.1,233.3,245.2,255.3,228.5,190.9,152.9,109.4,59.4,12,0.1,0],[0,0.1,9.9,45.6,91.3,146,186.6,218,226.1,233.1,208.2,175.1,138.6,94.9,50.5,10.7,0.1,0]],
        [[0,0.1,20.6,105.7,241.5,377.6,486.9,569.6,608.9,597.4,546.4,467.1,353.6,222,106.2,19.4,0.1,0],[0,0.1,16.9,69.2,134.1,189.4,237.8,275.1,292.3,282.5,265.5,230,187.5,130.8,70.8,15.3,0.1,0]],
        [[0,0.5,46.6,186.6,363.4,535.4,676.8,771.9,817.4,814.9,757,648.9,513.7,348.2,170.8,33.8,0.1,0],[0,0.5,27.9,74,109.6,130.9,142.9,150.1,158.8,163,164.4,137.1,125.3,110.4,82.5,22.4,0,0]],
      ] },
      { days: 510, profiles: [
        [[0,4.4,33.5,82.8,135.6,184,227.1,245.1,246.5,243.8,223.7,205.7,172.3,113.8,72,31.9,4.2,0],[0,4,30.3,74.4,122.4,170,207.3,226.7,229.7,225.7,206.3,190.2,152.4,100.6,64.4,29.3,3.7,0]],
        [[0,8.8,68.4,172.9,296.2,424.2,514.5,567.9,598.9,601.8,581.3,512.3,405.2,290.1,168.8,66.1,8,0],[0,7.6,50.4,109.4,176.5,244.9,292,318.1,338.7,333.7,304.4,270.6,225.3,172.1,108.7,48.4,6.7,0]],
        [[0,15.1,114.1,273.7,449.5,610.9,737.6,829.4,883.8,870.3,819.7,718.8,578.6,413.1,247.4,95,11.5,0],[0,11.7,57.1,96.1,124.8,154.2,171,182,186.7,193.8,185,169.4,153.9,139.2,109.8,56.8,9.2,0]],
      ] },
      { days: 418, profiles: [
        [[0,13.4,48,98.5,157.3,207.6,245.6,297.8,343.4,332.5,343.9,289.2,237.8,169.3,115.5,56.7,16,0],[0,11.7,44.2,90,140.9,184.3,221.6,251.4,288.5,284.3,278.6,236.3,186.5,138.2,97.6,47.8,13.3,0]],
        [[0,24.7,107.4,231.9,374.6,500.3,603,669.5,721.5,722.4,661.1,571.3,469,339.7,222,102.4,23,0],[0,19.9,69.4,131.1,187,241.2,283.4,312.1,317.7,311.7,289.3,261,228,191.7,132.8,69.9,18,0]],
        [[0,34.7,156,316.8,481,635.8,765.4,858.3,900.7,900.8,842.7,748.6,623.8,467.7,297.7,138.6,28.8,0],[0,22.8,62.6,92.6,115.8,125.5,135.1,148.2,163.5,171.1,169.9,145.4,139.7,132.3,111.6,69.5,19.7,0]],
      ] },
      { days: 471, profiles: [
        [[0,9.8,52.1,108.8,177.8,247.7,294.3,362.5,360.3,363.6,333,279.6,253.6,192.4,116.9,56.8,10.4,0],[0,8.5,44.3,91.8,143,195.3,244.7,282.8,279.5,276.8,267.7,226.2,194.7,147,93.8,47.7,9,0]],
        [[0,16.5,94.9,217.9,355.2,494.1,599.9,680.6,708.6,706.3,661.5,558,445.7,325.9,205.6,90,15.4,0],[0,13.3,59.1,115,170,215.9,262.1,291.8,303.7,300.9,287.8,245.9,213.2,168.6,117.5,60.6,12.5,0]],
        [[0,24.3,131.6,289.9,457,611.9,744.2,833,876.7,875,823.9,731.8,604.7,445,275.8,113.4,19,0],[0,16.8,57.7,92.3,114.6,133,136.7,146.9,155.8,161.1,163.7,135.9,124.3,115.1,89.4,57.2,14,0]],
      ] },
      { days: 604, profiles: [
        [[0,0.7,19.5,64.2,115.6,172.1,219.5,260.2,276,285.9,279.7,247.1,208.9,150.6,77.7,21.7,0.7,0],[0,0.6,17.5,55.2,101,149.5,192.1,229.6,243.2,248.7,239.1,201.1,167,116.2,63,18.7,0.6,0]],
        [[0,1.5,38.2,139.4,273.6,413.5,532,601.2,633.5,655.4,601.8,515.9,397,264.4,136.8,33.5,0.9,0],[0,1.2,28.7,83.4,140.8,193,228.6,262.8,275.4,275.1,248.2,219,181.6,136.6,83.3,25.9,0.8,0]],
        [[0,3.3,66.4,211.6,383.7,542,678,763.4,806.9,804,754.9,651.2,510.1,363,193.2,55.2,1.9,0],[0,2.9,35.6,73,96.9,113.3,129.3,145.3,158.2,168,163.3,145.6,138.5,118.3,81.3,34.2,1.7,0]],
      ] },
      { days: 533, profiles: [
        [[0,0,1.9,26.1,66.6,114.5,163.1,186.4,192.6,194.5,185.3,159.8,132.9,77.4,27.7,1.6,0,0],[0,0,1.6,22.9,59.5,104.9,150.6,173.4,179,179.5,167.9,141.1,114.6,66.4,24,1.4,0,0]],
        [[0,0,2.8,45.3,148.5,267.8,384.2,462.8,504.1,502,466.7,389.1,277.3,157.5,50.1,2.7,0,0],[0,0,2.4,34.3,92.7,152.5,199.1,228.9,250.1,250.1,236.3,190.4,148.3,91.8,34.7,2.2,0,0]],
        [[0,0,8.6,94.7,243.7,410,553.2,661.1,703.2,694.7,649.1,544.9,403.2,243.3,90.2,5.9,0,0],[0,0,6.5,48.1,87.9,111.2,122.9,131.7,141.9,145.2,146.8,122.3,113.4,89.4,45.8,4.5,0,0]],
      ] },
      { days: 587, profiles: [
        [[0,0,0,2.3,21.6,57.7,91.2,113.6,117.7,117.2,108.3,90.5,59.3,26.7,2.3,0,0,0],[0,0,0,2,20.7,55.3,89.1,111.6,116.3,115.3,105.8,86.4,55.2,24.4,2,0,0,0]],
        [[0,0,0,4.1,43.9,119.3,203.7,276.5,320.2,319.3,295.3,229.4,137.6,52.7,4.5,0,0,0],[0,0,0,3.7,37.3,93.8,147.1,187.7,208.9,205.2,186.1,144.3,93.5,39.4,3.8,0,0,0]],
        [[0,0,0,12.7,101.5,236.5,376.1,480.2,537.3,523,472.8,372.8,243.7,99.7,10.1,0,0,0],[0,0,0,9.8,54.2,93.9,118.6,127.9,131.9,133,129.1,107.8,86.9,47.8,7.2,0,0,0]],
      ] },
      { days: 584, profiles: [
        [[0,0,0,0,3.2,20.9,43.5,59.5,68.1,69.3,59.8,41.6,20,3,0,0,0,0],[0,0,0,0,3,20.1,43.1,59.1,68,69.2,59.6,41.4,19.6,2.9,0,0,0,0]],
        [[0,0,0,0,7.3,46.1,101.9,145.8,166.1,166.6,151.1,107.6,51.2,7.4,0,0,0,0],[0,0,0,0,6.7,40.4,85.2,123.8,143,142.7,124.2,87,42.5,6.4,0,0,0,0]],
        [[0,0,0,0,16.3,97,201.6,290,345.4,353.4,305.6,214.7,102.3,15.2,0,0,0,0],[0,0,0,0,12.5,55.6,93.9,119,126.3,119,111.6,84.5,51.9,11.1,0,0,0,0]],
      ] },
      { days: 605, profiles: [
        [[0,0,0,0,0.3,13.4,34.7,54.2,61.8,61.9,51.1,33.2,13.1,0.2,0,0,0,0],[0,0,0,0,0.2,13,34.4,54,61.6,61.7,50.8,32.7,12.7,0.2,0,0,0,0]],
        [[0,0,0,0,0.8,26,71.2,114.8,138.9,135.8,113.5,73.6,25.1,0.8,0,0,0,0],[0,0,0,0,0.7,23.5,62.8,101.1,120.2,119,99.4,62.9,22.1,0.6,0,0,0,0]],
        [[0,0,0,0,1.5,47.4,139.4,231.2,279.6,280.4,223.5,133.6,42.6,1.2,0,0,0,0],[0,0,0,0,1.4,30.8,70.5,93.1,104.1,100.9,92.1,69.6,28.9,1,0,0,0,0]],
      ] },
    ],
  },
  berlin: {
    mean: [1.1,2.1,5.1,10.2,14.4,18.3,19.8,19.2,15.3,10.3,5.6,2.5],
    maximum: [3.5,5.4,9.8,16.1,20.4,24.3,25.6,25,20.8,14.5,8.3,4.7],
    months: [
      { days: 612, profiles: [
        [[0,0,0,0,0,7.8,22.2,34.8,41.3,40.9,35.4,22.5,7.5,0.1,0,0,0,0],[0,0,0,0,0,7.4,21.9,34.6,41.2,40.8,35,22.1,7.1,0.1,0,0,0,0]],
        [[0,0,0,0,0.7,18.1,54,86.1,100.6,102.7,86,54,19.2,0.7,0,0,0,0],[0,0,0,0,0.7,16.6,49.3,77.6,92.4,91.6,76.1,48.2,17.6,0.7,0,0,0,0]],
        [[0,0,0,0,2.4,42.1,122.2,200.7,240.7,236.1,192.8,120.3,40.9,1.8,0,0,0,0],[0,0,0,0,1.9,28.9,63.1,89.3,101.2,103.6,91.6,65.7,27.7,1.5,0,0,0,0]],
      ] },
      { days: 547, profiles: [
        [[0,0,0,0.1,7.5,28.2,51.1,69.1,76.3,75.6,66.6,49.8,26.7,7.2,0.1,0,0,0],[0,0,0,0.1,6.9,27.6,50.3,68.7,76.1,75.2,65.6,49,26.1,6.6,0.1,0,0,0]],
        [[0,0,0,0.4,18.4,72.1,133.1,181.9,203.9,209.5,181.7,133.4,73.3,18.8,0.4,0,0,0],[0,0,0,0.3,15.9,57.7,100.8,137.5,160.1,162.6,138.5,100.2,56.8,15.7,0.3,0,0,0]],
        [[0,0,0,1.6,45,152,273.2,361.4,403.8,394,340,248.2,143.6,42.4,1,0,0,0],[0,0,0,1.4,28.7,70.2,98.2,121.4,131.8,133.9,128,99.6,67.6,26.7,0.8,0,0,0]],
      ] },
      { days: 612, profiles: [
        [[0,0,0.1,8.8,36.9,68.9,102.3,130.2,136.5,138.5,125.9,115.8,82,42.8,9.6,0.1,0,0],[0,0,0.1,8.1,35.1,67.4,99.6,126.2,133.2,133.7,121.4,104.4,72.6,37.4,8.6,0.1,0,0]],
        [[0,0,0.7,21.8,90.7,178,258.3,323,351.3,342.8,321.2,258.9,179.3,94.1,23.6,0.7,0,0],[0,0,0.6,17.9,65.2,117.6,167.2,208.7,220.9,217.9,198.7,161.7,117,66.3,18.6,0.6,0,0]],
        [[0,0,1.8,50.8,177.5,328.1,464.6,554.3,609.5,597.9,545,446.9,317.8,174.6,49.3,1.6,0,0],[0,0,1.5,30.4,73,107.1,123.7,132.9,137.8,147.9,148,124.1,103.6,71.5,28.8,1.3,0,0]],
      ] },
      { days: 592, profiles: [
        [[0,0.1,10.5,54.8,110.6,172.6,213.7,240.3,242.2,240.8,240.9,220.9,178.9,128.8,65.4,13.8,0.2,0],[0,0.1,9.5,45.8,91.6,142.2,185.4,209.3,209.6,208.8,201.2,177.3,139.5,96.6,50,11.4,0.2,0]],
        [[0,0.8,26.5,111,224.9,352.9,463.5,526.8,545.1,529.8,484,424.6,322.5,213.6,105.4,25.7,0.7,0],[0,0.8,20.7,71.3,128.2,179.2,221.3,250.7,266.6,265.3,249.1,216.2,173.4,122.3,66.7,19.2,0.5,0]],
        [[0,1.8,50.5,178,332.6,493.1,627.9,723,758.1,754.2,701.8,604.1,476,323.5,165,46.7,1.2,0],[0,1.6,31.4,72.9,106,127.9,137.7,143.4,152.3,161.5,164.8,140.3,126.3,103,69.3,27.9,0.9,0]],
      ] },
      { days: 590, profiles: [
        [[0.1,10.2,47.1,100.4,149.9,197.8,254.9,260.3,268.9,288.5,263.2,256,208.5,169.6,112.3,54.3,11.8,0],[0.1,9,38.9,82.8,127.1,169.3,214.6,224.6,229.3,237.1,219.6,208.2,168.4,128.1,81.7,40.8,9.5,0]],
        [[0.3,18.5,90.2,199.5,328.5,457.1,546.7,606.4,619.2,602.1,544.9,477.1,394.2,288.9,182.7,83.1,16.8,0.1],[0.2,14.9,58.4,109.6,164.8,210.6,249.8,283.4,299.3,296.4,280,248.6,208.4,156.7,105.8,54.9,13.3,0.1]],
        [[0.4,26.7,129,276.2,437.2,587,707.4,787.8,825.8,813.9,767.3,679.1,557.4,412.9,260.9,118.8,22.6,0.2],[0.3,18.5,56.7,88.4,108.9,119.3,130.1,148.8,167.9,169.9,171.4,152.4,137.1,114.9,87.2,52.9,15.1,0.1]],
      ] },
      { days: 569, profiles: [
        [[2.3,26.5,70.4,120.5,187.1,249.9,287.4,295.4,323.9,308.1,303,293.3,269.9,218.3,140.3,84.4,29.1,2.2],[1.9,22.7,57.7,99.1,150.9,204.4,235.5,246.6,260.6,251.6,245.9,226.6,196.6,153,100.5,62.2,23.8,1.9]],
        [[3.1,40.7,124.3,245.1,366.3,496.5,586.6,630.8,660.7,634.6,573.7,518.8,436.1,332.2,222.2,119.8,39,2.4],[2.6,30.5,75.8,128.4,178.6,223.6,265.3,297.9,308.8,308.5,285.5,258.6,218.5,169.2,115.4,69.8,27.7,2.2]],
        [[3.7,54.5,172.8,324.4,481.4,620.3,738.2,824.7,848.7,852.1,801.5,716.8,594.4,447.8,301.3,159.5,48.2,2.5],[3.1,32.1,68.7,93.2,108.9,126.2,136.8,146.7,162.3,169.7,159.2,146.5,134.3,116.4,95.6,62.4,27.4,2.1]],
      ] },
      { days: 601, profiles: [
        [[0.7,16.9,55.7,107.5,173.8,230.8,260.5,283.1,295.8,289.4,275.4,280.3,233.4,186.9,127.6,69.1,20.1,0.5],[0.5,14.8,46.8,88.3,139.1,189.9,216.8,239.2,246.6,243.5,225.8,217.1,180.4,140.3,94.9,51.1,16.3,0.4]],
        [[1,27.2,104.4,214.6,336,459,548.3,594.8,608.9,612,576.9,515.8,408.8,314.6,202.1,97.2,25.7,0.6],[0.9,21.4,64.5,113.3,164.9,215.8,250.2,281.3,291.5,295.7,272.6,245.3,200.4,158.4,108.1,59.1,19.5,0.5]],
        [[1.4,39.9,149.6,296.5,448,587.5,701.8,783.1,812.3,808.8,762.9,679.1,563,418.6,277.4,134,33.9,0.9],[1.3,25,60.7,89.5,111,134,144.7,162.1,177.2,174.9,174.4,163.5,146,119.1,93,57.2,21.6,0.7]],
      ] },
      { days: 612, profiles: [
        [[0,2.4,29.2,78.8,142.7,199.5,250,278.6,287.5,298.7,294.3,265.9,208.2,148,82.1,29.4,2.3,0],[0,2.2,25,65.2,112.1,162.1,200.1,231.9,240.1,236.5,230.1,201.8,156.4,111.5,64.6,24.7,1.9,0]],
        [[0,3.8,47.2,147.7,265.6,391.7,490.3,557.7,562,555.8,524.5,450.2,347.7,232.3,131.3,41.5,2.8,0],[0,3.2,33.9,87,136.7,186.4,227,252.7,267.4,266.4,248.6,221.7,175.3,125.9,78.6,29.7,2.3,0]],
        [[0,6.9,71.1,202.8,355.3,497.5,622.6,701.5,740.3,733,692.9,606.6,477.8,330.8,187.8,61.7,4.6,0],[0,5.3,39.4,79.6,112.6,135.4,148,161.4,172.8,178.5,169.4,149.7,132,107.8,74.2,34.6,3.5,0]],
      ] },
      { days: 590, profiles: [
        [[0,0,2,22.3,66.6,110.3,147.5,188.5,202,213.4,185,159.8,127.6,85.4,30.3,2.2,0,0],[0,0,1.8,20.4,57.8,98.1,136.2,166.5,178,182.9,162.3,137.9,103.9,67.2,24.8,1.7,0,0]],
        [[0,0,4.1,52,157.8,273.3,382.9,455.3,486.2,460.9,416.7,346,250,143.3,45.7,3.4,0,0],[0,0,3.3,35.6,85.3,131.1,170.2,197.1,206.7,214.5,197.3,168.4,130.2,81.2,32.8,2.7,0,0]],
        [[0,0,11.5,97.1,237.2,386.8,513.8,600.7,633.6,619,571.4,480.8,357.6,220.2,83.3,8.4,0,0],[0,0,8.9,48.4,84.4,107.6,118.3,131.8,148.7,156.3,153.2,131.5,109.3,78.8,40.7,5.8,0,0]],
      ] },
      { days: 610, profiles: [
        [[0,0,0,1.4,15,43.9,69.4,91,97.1,104.1,96,76.5,50,17.7,1.3,0,0,0],[0,0,0,1.2,14.4,42.8,67.4,88.4,94.8,100.7,91.1,71.5,45.5,16.1,1.2,0,0,0]],
        [[0,0,0,3.5,41.3,117.6,196.6,262.2,291.1,278.4,238.3,181.1,111.6,38.5,2.7,0,0,0],[0,0,0,2.9,32.4,81.1,125.1,155.6,168.8,165.9,153.3,120.3,75.5,29.5,2.2,0,0,0]],
        [[0,0,0,10.4,86.9,209.7,330.8,419.4,462.4,449.9,406,313.9,203.7,82.3,8.4,0,0,0],[0,0,0,8.1,47.9,85.4,108.4,120.2,127.9,126.8,125.7,106,80.6,43.3,5.9,0,0,0]],
      ] },
      { days: 593, profiles: [
        [[0,0,0,0,1,13.7,30.5,42.5,50,47.7,41.3,29.9,12.8,0.7,0,0,0,0],[0,0,0,0,0.9,13.2,30,42.3,49.9,47.5,41,29,12.3,0.6,0,0,0,0]],
        [[0,0,0,0,3.3,31.1,73.2,113.3,138.6,138.4,111.3,75.6,30.8,2.6,0,0,0,0],[0,0,0,0,2.9,27.7,63.3,95.9,114.2,114.8,93.9,62.3,26.1,2.3,0,0,0,0]],
        [[0,0,0,0,8.5,66.9,155.5,231.1,277.8,274.9,227.7,151.5,65.2,7.2,0,0,0,0],[0,0,0,0,7.1,40.7,74.1,101.1,113.5,109.5,97.4,74.4,40.2,5.6,0,0,0,0]],
      ] },
      { days: 612, profiles: [
        [[0,0,0,0,0,5.7,20.4,31.9,37.8,36.4,29.5,19.2,5,0,0,0,0,0],[0,0,0,0,0,5.3,19.8,31.7,37.6,36.3,29.2,18.8,4.7,0,0,0,0,0]],
        [[0,0,0,0,0,10.8,39.2,67.1,81.5,82.2,67.5,41.3,11,0,0,0,0,0],[0,0,0,0,0,10,36.9,63.2,77.3,76.7,62.6,37.2,10,0,0,0,0,0]],
        [[0,0,0,0,0,21.5,85.9,156,190.5,184.5,140.6,75.3,18,0,0,0,0,0],[0,0,0,0,0,16,49.9,76.9,91.4,89.3,75.7,46.8,13.6,0,0,0,0,0]],
      ] },
    ],
  },
  hamburg: {
    mean: [2.4,2.8,5.1,9.1,13.1,16.6,18.5,17.9,14.9,10.8,6.4,3.7],
    maximum: [4.5,5.6,9.1,14.1,18.2,21.8,23.6,22.9,19.6,14.4,8.8,5.7],
    months: [
      { days: 609, profiles: [
        [[0,0,0,0,0,6.2,18.1,29.6,33.6,35.1,30.1,19.7,6.7,0,0,0,0,0],[0,0,0,0,0,6.1,17.7,29.2,33.3,34.7,29.7,19,6.3,0,0,0,0,0]],
        [[0,0,0,0,0.3,14.3,44.3,72.4,88.5,87.1,71.8,45,15,0.4,0,0,0,0],[0,0,0,0,0.3,13.5,41.7,67.9,83.7,81.9,67.1,41.8,14,0.4,0,0,0,0]],
        [[0,0,0,0,1,32,103,168.9,206,202.4,165.4,98.6,31.3,0.9,0,0,0,0],[0,0,0,0,0.9,24,62.2,88.3,105.9,106.5,91.2,62.3,23.3,0.7,0,0,0,0]],
      ] },
      { days: 557, profiles: [
        [[0,0,0,0,5.9,23.6,43.7,57.2,68.1,65.8,56.8,40.5,22.7,5.2,0,0,0,0],[0,0,0,0,5.6,23.1,43.2,56.9,67.9,65.6,56.4,40.2,22.2,4.9,0,0,0,0]],
        [[0,0,0,0.3,14.5,59.4,112.1,155.7,173.6,167.5,145.8,103.9,55.9,13.9,0.3,0,0,0],[0,0,0,0.2,13.3,51.1,93.1,127.4,146.1,143.3,122.7,87,48,12.7,0.2,0,0,0]],
        [[0,0,0,1.1,35.5,130.2,239.8,320.2,364.4,364.8,322.3,236.9,126.7,32.9,0.8,0,0,0],[0,0,0,0.9,23.8,66.8,102.1,123.6,136.3,134.6,123.9,98.1,65.3,22.9,0.6,0,0,0]],
      ] },
      { days: 610, profiles: [
        [[0,0,0.3,8.8,36.1,69.4,98.7,122.4,129.6,125.3,120.6,99.8,74.3,41.2,10.3,0.3,0,0],[0,0,0.1,8.3,34.8,68,95.1,118.6,126.8,122.4,116.3,95.3,68.9,37.8,9.3,0.3,0,0]],
        [[0,0,0.5,18.2,76.9,154.8,236.6,294.1,335.1,330.6,300,244,168.8,86.5,20.2,0.5,0,0],[0,0,0.5,15.7,60.9,116,171.9,206.8,223.4,215.3,192.9,160.1,113.5,62.1,16.6,0.4,0,0]],
        [[0,0,1.8,45.7,166.9,309.4,433,529.2,573.1,561.4,519.7,430.6,301.9,168.4,46,1.5,0,0],[0,0,1.5,29.1,74,106.9,131.5,145.8,152.9,151.4,147.2,124.9,103.4,70.9,28.4,1.3,0,0]],
      ] },
      { days: 558, profiles: [
        [[0,0.5,13,53.1,101,147.7,189.8,200.3,217.9,217,197.5,172.1,143.2,109.8,52.5,14.1,0.7,0],[0,0.4,11.8,45.7,84.7,130.7,165.7,179.6,193,193.1,177.6,154.8,124.3,89.8,46.3,12.7,0.6,0]],
        [[0,1,26.8,111,223.8,331.3,432.7,506.2,531.8,523.9,470,397.1,318.4,204.7,104.2,26,0.9,0],[0,0.9,20.5,68,119.5,167.8,206.8,237.5,258.7,261,248.3,210.8,171.3,120.2,68.1,20.2,0.8,0]],
        [[0,2.4,52,176.9,330.4,484.3,609.4,699.2,743.3,726.5,681,591,470.4,325.4,175.1,46.4,1.8,0],[0,2,30.1,69.5,97.2,117,128.4,139.5,150.6,164.8,154.8,137.1,121.3,96.9,67,27.8,1.4,0]],
      ] },
      { days: 545, profiles: [
        [[0.2,12.1,48.7,98.9,152.8,203.3,234.8,254.4,261.7,254.5,246.3,224.1,183,142.7,99,54.2,12.9,0.3],[0.1,10.9,42.5,83.6,126.8,173.5,208.3,223.9,230.7,223.5,215.1,196.2,158.7,120.5,79.5,42.3,11.2,0.2]],
        [[0.3,20,90,193.4,308.1,415.1,509.7,576.1,588.8,576.6,541.3,471.5,382.6,288.4,185.9,86.2,17.7,0.3],[0.2,15.8,57.1,106.8,155.8,201.7,240.3,276.9,300.2,290.6,276.3,238,195.1,152.1,103.6,56.7,14.9,0.2]],
        [[0.8,30.2,125.8,266.1,422.2,569.9,694.3,781.6,820.3,809.3,761.9,669.6,561.9,410.9,265.2,122.4,23.8,0.6],[0.6,20.5,56.5,86.7,116.8,134.8,144.4,146.9,155.8,173.9,174.4,155.1,143,121.1,90.2,56,17.8,0.4]],
      ] },
      { days: 502, profiles: [
        [[3.2,25.4,67.2,113.6,172.8,212.4,242.2,273.1,276.7,298,294.6,267.7,239.9,190.1,132.4,81.4,29,3.4],[2.8,21.9,57.4,97.9,148.8,180.6,214.7,239.8,243,262.9,252.9,222.5,192.7,148.9,101.3,61.2,24.5,2.9]],
        [[4.7,44.5,124.3,233.6,337.1,441.4,531.7,589,610,608,566.5,502.5,403.4,308.6,210,115.6,38.4,4.1],[4.1,32.7,73.5,123.5,175.1,223.6,265.3,295.5,308,302.4,285.8,260.8,215.4,163.4,114.6,69.6,29.5,3.5]],
        [[6.4,60.7,174.7,319.2,468.3,609.8,724.3,796.6,820.2,830.1,783,703.3,596.4,462,311.8,165.8,50.2,4.8],[5.3,35.6,69.6,100.2,130,134.6,147.6,165,177.9,178.3,185.8,166.8,150.2,127,99.5,67,31.6,4]],
      ] },
      { days: 598, profiles: [
        [[1.3,19,61.3,112.5,160.1,210.6,249.3,298.8,298.7,306.1,274.6,261,218.8,175.8,121.3,66.9,20.5,1.2],[1.1,16.9,51.9,93.3,138.1,184.1,214.5,246.6,250.4,257.1,234,217.4,178.1,140.9,96.7,54.4,18.4,1]],
        [[1.8,29.4,102.2,200.5,308.2,408.3,499.2,555,580.8,576.5,536.5,462.6,385.7,285.8,187,99.7,27.4,1.5],[1.5,23.2,65.6,114.8,169.7,219.9,268.3,298.9,319.1,309.7,285.1,258.5,210.1,159.7,111.1,63.5,22.1,1.2]],
        [[2.3,42.1,140.9,276.7,419.8,560,683.2,764.2,796.3,804,746.6,659.3,553.1,416.5,268.2,134.8,33.1,1.4],[1.9,26.2,61,92.7,121,142.2,157.2,169.1,176.9,185.6,177.8,161.2,143.6,121.6,94.6,59.8,23,1.2]],
      ] },
      { days: 615, profiles: [
        [[0,2.4,25.3,67.6,116.2,166,206.8,221.6,239.6,237.7,247.7,225,189,151.3,96.5,30.2,2.4,0],[0,2.1,22.1,58.9,101.4,147.9,181.8,197.1,208.4,207.5,206.1,181.9,149.7,113.8,70,24.9,2.1,0]],
        [[0,4.6,45.2,129.6,242.8,349.6,431.2,496,511.1,487.9,452.1,388.4,312.8,225.1,127.2,42.1,3.9,0],[0,4.1,34.5,82.6,135.7,189.9,232.4,263.9,278.4,275.8,246.8,221.8,179.9,132,80,31.9,3.4,0]],
        [[0,8.5,72.9,198.7,351.2,487.7,602.1,678.2,713.4,707.8,651.9,573.9,445.2,311.8,183.4,62.3,5.7,0],[0,6.9,40.6,77.7,105.6,130.7,155.1,170.5,181.8,190.7,189.3,174,149.8,116.9,78.6,36.5,4.8,0]],
      ] },
      { days: 595, profiles: [
        [[0,0,1.9,23.4,64.8,112.5,157.2,180.7,189,195.2,191.7,155.8,115.4,75,27.3,2,0,0],[0,0,1.7,21.3,60.3,102.4,139.1,162.2,171.2,174,164.7,134,100.8,62.8,23,1.6,0,0]],
        [[0,0,4.2,46.2,137.4,243.5,340.6,400.9,430.4,411.2,374.2,299.1,217.2,127.9,43.8,3.4,0,0],[0,0,3.5,34.5,84.3,134.6,179.9,211.4,231.9,228,208.6,173.4,129.8,82.7,33.6,3,0,0]],
        [[0,0,11.8,92.1,226.5,368.9,485,567.8,604,598,548.9,452.5,340.1,211.4,82,7.9,0,0],[0,0,8.8,46.2,82.1,107.4,129.5,148.6,155.8,160.4,152.3,136.2,116.4,83.9,43,6.2,0,0]],
      ] },
      { days: 615, profiles: [
        [[0,0,0,0.9,14.7,42.2,67.8,89.4,96.6,95.1,92.6,67.9,44.9,15.8,1.1,0,0,0],[0,0,0,0.8,13.8,39.8,65.1,87.2,95.4,92.5,88.1,65.2,41.5,14.3,0.8,0,0,0]],
        [[0,0,0,2.8,34.4,101.2,176.3,238.4,266.7,267.1,222.9,162,97.4,32.5,2.5,0,0,0],[0,0,0,2.4,28.6,74.1,118.6,154.6,172.2,171.6,147.5,111.1,71.6,26.7,2.1,0,0,0]],
        [[0,0,0,9.3,83.1,198.4,306.5,397.1,439.5,432.6,383,295.9,183.6,74.5,7.2,0,0,0],[0,0,0,7,44.6,80.2,104.5,121.3,130.3,136.1,130,107.5,81,41.1,5.4,0,0,0]],
      ] },
      { days: 599, profiles: [
        [[0,0,0,0,0.6,10.2,27.5,38.1,44,44.4,37.9,26.8,10.8,0.7,0,0,0,0],[0,0,0,0,0.5,9.8,27.2,37.8,43.8,43.9,37.3,25.9,10.2,0.6,0,0,0,0]],
        [[0,0,0,0,2.2,24.9,62.4,95.8,114.5,117.5,98.4,61.4,25,2.2,0,0,0,0],[0,0,0,0,2,22.9,55.3,85.4,100.7,101.6,83.4,54.2,22.7,1.9,0,0,0,0]],
        [[0,0,0,0,5.8,53.6,135.2,205.5,247.4,241.9,197.5,126.9,51.4,4.5,0,0,0,0],[0,0,0,0,5,36.8,73.6,98.7,110.7,112.8,99.6,71.8,34.6,3.7,0,0,0,0]],
      ] },
      { days: 614, profiles: [
        [[0,0,0,0,0,3.5,14.7,24.1,28.9,29.4,24.1,14.7,3.9,0,0,0,0,0],[0,0,0,0,0,3.3,14.2,23.6,28.4,29.1,23.6,14.1,3.7,0,0,0,0,0]],
        [[0,0,0,0,0,7.2,31.8,56.3,68.2,68.8,54,30.2,6.8,0,0,0,0,0],[0,0,0,0,0,6.8,30.2,53.7,65.3,66.2,51.4,28.4,6.3,0,0,0,0,0]],
        [[0,0,0,0,0,14.4,69,126.4,161.1,159.7,124.8,65.6,13.3,0,0,0,0,0],[0,0,0,0,0,11.7,46.2,75.1,88.9,89.3,72.1,44,10.6,0,0,0,0,0]],
      ] },
    ],
  },
}
