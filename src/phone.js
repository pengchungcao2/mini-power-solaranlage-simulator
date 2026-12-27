import {eventControl} from './event-target.js'
import {weatherSite,siteCoordinates,weatherSource} from './weather-site-ui.js'
import { simulate, backupFraction } from './energy.js'

const MONTHS = ['Januar', 'Februar', 'März', 'April', 'Mai', 'Juni', 'Juli', 'August', 'September', 'Oktober', 'November', 'Dezember']
const WEATHER = { normal: ['weather', 'Auto'], clear: ['sun', 'Sonnig'], cloudy: ['cloud', 'Bewölkt'], rain: ['rain', 'Regen'], snow: ['snow', 'Schnee'] }
const PAGES = { home: ['home', 'Anlage'], report: ['chart', 'Bilanz'], battery: ['battery', 'Speicher'], alerts: ['bell', 'Meldungen'] }
const MODES = {
  auto: ['sun', 'Eigenverbrauch', 'Überschüsse speichern und später nutzen.'],
  backup: ['shield', 'Notstromreserve', 'Energie für einen Netzausfall zurückhalten.'],
  direct: ['bolt', 'Direktbetrieb', 'Strom direkt nutzen. Der Speicher pausiert.'],
}
const DEVICES = [
  ['monitor', 'PC', 150],
  ['fan', 'Lüfter', 40],
  ['tv', 'TV', 80],
]
const FAULTS = {
  shadow: ['cloud', 'Verschattung', 'Ein Schatten mindert den Ertrag. Vergleiche die Leistung mit dem unverschatteten Modell.'],
  offline: ['offline', 'Verbindung verloren', 'Die App erhält keine Daten. Der Wechselrichter kann weiterhin Strom liefern.'],
  heat: ['heat', 'Übertemperatur', 'Das Modell drosselt die Leistung. Auch bei voller Sonne kann der Ertrag sinken.'],
  trip: ['bolt', 'Schutzabschaltung', 'Die Anlage liefert keinen Strom. Der Haushalt bezieht seine Energie aus dem Netz.'],
}
const METRICS = {
  pv: ['Erzeugung', 'kWh', m => m.pv],
  pr: ['Performance Ratio', '%', m => 100 * m.pr],
  supply: ['Autarkie', '%', m => 100 * m.supply],
  co2: ['CO₂-Vergleich', 'kg', m => m.used * 0.344],
  value: ['Stromwert', '€', (m, rate) => m.used * rate],
  self: ['Eigenverbrauch', '%', m => 100 * m.self],
  used: ['Selbst genutzt', 'kWh', m => m.used],
  demand: ['Verbrauch', 'kWh', m => m.demand],
  grid: ['Netzbezug', 'kWh', m => m.grid],
  feed: ['Einspeisung', 'kWh', m => m.feed],
  loss: ['Speicherverluste', 'kWh', m => m.loss],
  clipped: ['Abregelung', 'kWh', m => m.clipped],
  specific: ['Spezifischer Ertrag', 'kWh/kWp', m => m.specific],
}
const paths = {
  rain: 'M6 15a4 4 0 1 1 1-8 5 5 0 0 1 10 1h1a3.5 3.5 0 0 1 0 7M8 14l-2 5m7-5-3 8m8-8-2 5',
  snow: 'M12 2v20M3.3 7l17.4 10M3.3 17 20.7 7M9 4l3 3 3-3M9 20l3-3 3 3M5 6l1 3-3 1m16 8-1-3 3-1M5 18l1-3-3-1m16-8-1 3 3 1',
  close: 'M6 6l12 12M6 18 18 6',
  left: 'M15 5l-7 7 7 7',
  right: 'M9 5l7 7-7 7',
  down: 'M5 9l7 7 7-7',
  home: 'M3 11 12 3l9 8v9a1 1 0 0 1-1 1h-5v-8H9v8H4a1 1 0 0 1-1-1Z',
  chart: 'M3 20h18M5 16v-4m7 4V4m7 12V8',
  battery: 'M4 5h14q2 0 2 2v10q0 2-2 2H4q-2 0-2-2V7q0-2 2-2M22 10v4M7 9v6m4-6v6',
  bell: 'M6 10a6 6 0 0 1 12 0c0 3 1 5 2 6q1 2-1 2H5q-2 0-1-2c1-1 2-3 2-6M10 21h4M12 2v2',
  sun: 'M16.5 12a4.5 4.5 0 1 1-9 0 4.5 4.5 0 0 1 9 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5',
  cloud: 'M6 19a4.5 4.5 0 0 1-1-8.9A7 7 0 0 1 18.5 11 4 4 0 0 1 18 19Z',
  weather: 'M10 5V2m-5 5L3 5m12 2 2-2M2 12h2m3 2a4 4 0 1 1 6-5M9 21a3.5 3.5 0 1 1 1-7 5.2 5.2 0 0 1 10 1.5A3 3 0 0 1 19 21Z',
  shield: 'M12 2q4 3 8 3v6q0 7-8 11-8-4-8-11V5q4 0 8-3M8 11l3 3 5-5',
  bolt: 'M14 2 4 14h7l-1 8 10-12h-7Z',
  monitor: 'M3 4h18v13H3zM12 17v4m-5 0h10',
  tv: 'M4 5h16q2 0 2 2v9q0 2-2 2H4q-2 0-2-2V7q0-2 2-2M8 18l-2 3m10-3 2 3',
  fan: 'M14 12a2 2 0 1 1-4 0 2 2 0 1 1 4 0M11 10C4 3 16-2 17 6q0 3-4 4m1 1c10-3 8 10 2 8q-3-1-3-5m-2 0c-2 10-13 3-7-2q3-2 6 1',
  offline: 'M3 3l18 18M3 9Q5 7 7 7m4-1q6 0 10 3M6 13q3-3 6-2m4 0 2 2M9 17q3-3 6 0m-3 3h.1',
  heat: 'M9 14V5a3 3 0 0 1 6 0v9a5 5 0 1 1-6 0M12 9v9m6-12h3m-3 4h2',
  grid: 'M6 21 11 3h2l5 18M4 8h16M2 13h20M4 8l7-5m2 0 7 5M8 14l9 7M7 21l9-7',
  check: 'M4 12l5 5L20 6',
  pin: 'M5 10a7 7 0 1 1 14 0q0 5-7 12-7-7-7-12M14 10a2 2 0 1 1-4 0 2 2 0 1 1 4 0',
  clock: 'M21 12a9 9 0 1 1-18 0 9 9 0 0 1 18 0M12 7v5l3 2',
}
const icon = (id, size = 21) => `<svg width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${paths[id]}"/></svg>`
const escape = text => String(text).replace(/[&<>"']/g, c => ({'&':'&amp;', '<':'&lt;', '>':'&gt;', '"':'&quot;', "'":'&#39;'})[c])
const formats = [0, 1, 2].map(n => new Intl.NumberFormat('de-DE', { maximumFractionDigits: n, minimumFractionDigits: n }))
const num = (x, decimals = 0) => formats[decimals].format(x)
const time = h => String(h).padStart(2, '0') + ':00'
const logo = `<svg width="30" height="30" viewBox="0 0 32 32" fill="none" aria-hidden="true">
  <circle cx="19" cy="10" r="7" fill="#ffb629"/><path d="M2 21 13 9l5.5 6L23 10l7 8v9H2Z" fill="#007c74"/>
  <path d="m3 23 10-10 5 5 5-5 6 6" stroke="white" stroke-width="2.2" stroke-linejoin="round"/>
  <path d="M3 26h26" stroke="#014a52" stroke-width="2"/></svg>`
const arrow = (action, label, direction) => `<button type="button" class="sp-arrow" data-do="${action}" aria-label="${label}">${icon(direction, 17)}</button>`
const options = (items, selected) => Object.entries(items).map(([v, label]) => `<option value="${v}"${String(selected) === v ? ' selected' : ''}>${label}</option>`).join('')
let instance = 0

// The paths run from the four labelled corners into the house. Reversing the
// moving dashes shows the direction of exchange with storage or the grid.
function landscape(id, h, weather, connected) {
  const night = connected && h.irradiation < 1
  const windows = night ? '#ffd06a' : '#397289'
  const wire = (path, x, y, current, color) => {
    const active = connected && Math.abs(current) >= 0.5
    return `<path d="${path}" stroke="#c6d9db" stroke-width="2.7"/>
      ${active ? `<path d="${path}" class="sp-current ${current < 0 ? 'sp-reverse' : ''}" stroke="${color}" stroke-width="2.7" stroke-dasharray="4 7"/>` : ''}
      <circle cx="${x}" cy="${y}" r="4" stroke="white" stroke-width="1.6" fill="${active ? color : '#accaCD'}"/>`
  }
  return `<svg class="sp-land" viewBox="0 0 320 218" aria-hidden="true">
    <defs>
      <radialGradient id="${id}-sky" cx="50%" cy="49%" r="52%"><stop stop-color="${night ? '#aabdda' : '#bdebf4'}"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient>
      <linearGradient id="${id}-pv" x1="0" x2="1" y1="0" y2="1"><stop stop-color="#2a6385"/><stop offset=".5" stop-color="#124574"/><stop offset="1" stop-color="#092b50"/></linearGradient>
      <linearGradient id="${id}-wall" x1="0" x2="1"><stop stop-color="#f8f6ed"/><stop offset="1" stop-color="#dfebef"/></linearGradient>
    </defs>
    <ellipse cx="160" cy="106" rx="157" ry="101" fill="url(#${id}-sky)"/>
    ${night ? '<path d="M157 22a16 16 0 1 0 18 19 17 17 0 0 1-18-19" fill="#346798"/><path d="M190 31v8m-4-4h8m-66 7v6m-3-3h6" stroke="#7195b5" stroke-width="2"/>' : `
      <circle cx="158" cy="40" r="25" fill="#ffd069" opacity=".21"/><circle cx="158" cy="40" r="18" fill="#ffbf3e"/>
      ${weather === 'clear' ? '' : '<path d="M167 57q-6-10 5-11c1-10 16-13 19-1 6-2 12 3 12 7h3a3 3 0 0 1 0 6Z" fill="#fff"/>'}
      ${!['cloudy','rain','snow'].includes(weather) ? '' : '<path d="M115 46q-1-8 9-9 5-16 21-7 11 0 14 8 13 0 13 9Z" fill="#b9cddd"/>'}`}
    <path d="M13 122q32-20 42-16l19-12 30 9 15-12 49 15 38-15 26 6 22-11 38 29q11 6 14 10Z" fill="#d2e8eb"/>
    <path d="M18 127q35-16 76-5l44 7 59-4q45-20 95-1l-61 8-63 23-62-4Z" fill="#b4d9d3"/>
    <path d="M72 141l112-25 67 22-103 40Z" fill="#e1efed"/>
    <path d="M81 144l99-25 62 22-89 29Z" fill="#bedbd4"/>
    <g fill="#4a9b83"><path d="M87 129l10-25 9 25h-4l5 8H83l6-8Z"/><path d="M226 130l10-29 10 29h-4l6 8h-25l5-8Z"/></g>
    <g fill="#70b6a0"><path d="M65 131l9-21 8 21Z"/><path d="M243 128l9-24 10 24Z"/></g>
    <g fill="none" stroke-linecap="round">
      ${wire('M40 56v15q0 7 7 7h25q7 0 12 5l25 21', 40, 56, h.pv, '#e78c05')}
      ${wire('M280 56v15q0 7-7 7h-29q-7 0-12 5l-20 20', 280, 56, h.grid - h.feed, '#146dac')}
      ${wire('M40 160v-8q0-7 7-7h34l40-13', 40, 160, -h.load, '#126e8c')}
      ${wire('M280 160v-8q0-7-7-7h-25l-41-10', 280, 160, h.battery, '#008b6d')}
    </g>
    <g stroke-linejoin="round">
      <path d="M99 142l63-14 68 13-84 23Z" fill="#82aaa7"/>
      <path d="M101 101l24-39 30 48v49l-54-16Z" fill="url(#${id}-wall)"/>
      <path d="M155 108l65-15v48l-65 18Z" fill="#c6ddd9"/>
      <path d="M91 102l34-47 34 52 68-14-36-46-66 8" fill="#364b53" stroke="#283e49" stroke-width="2"/>
      <path d="M91 102l34-47 34 52-5 2-29-45-27 40Z" fill="#4d646b"/>
      <path d="M98 103l27-39 30 46" fill="none" stroke="#fff" stroke-width="3"/>
      <path d="M125 55l66-8 36 46-68 14Z" fill="#658797"/>
      <path d="M132 59l57-8 31 39-60 12Z" fill="url(#${id}-pv)" stroke="#d7f0fb" stroke-width="1.3"/>
      <g fill="none" stroke="#bbdfea" stroke-width="1.1">
        <path d="M146 57l29 42m-14-44 29 41m-15-43 30 40M146 80l59-10"/>
        <path d="M139 70l58-9m-44 30 59-11M139 58l28 42m-13-44 28 41m-14-43 30 40m-16-42 30 39" stroke-width=".5" opacity=".52"/>
      </g>
      <path d="M157 109l70-15v4l-70 16Z" fill="#3c545d"/>
      <path d="M157 114l22-5v42l-22 6Z" fill="#bf885c"/>
      <path d="M161 115v39m5-41v40m5-42v41m5-42v40" stroke="#935c39" stroke-width=".85"/>
      <g fill="${windows}" stroke="#244451" stroke-width="2">
        <path d="M109 109l14 3v26l-14-4ZM120 85l11 2v12l-11-2ZM132 117l14 4v32l-14-4ZM184 115l29-7v31l-29 8Z"/>
      </g>
      <path d="M110 112l12 3v10Zm75 5 26-7v5l-26 19Z" fill="#eefaff" opacity=".28"/>
      <path d="M198 112v31m-13-14 28-8m-96-11v27" stroke="#213e4e" stroke-width="1.8"/>
      <path d="M155 157l67-18 8 4-68 19Zm-10-4-15-4-8 3 17 5Z" fill="#f3f5ed"/>
      <path d="M153 160l9 3 68-19v3l-68 20-9-3Z" fill="#9dbab9"/>
      <path d="M86 134q7-13 13-2 8-10 15 3 12-1 13 12l-9 4-32-10Z" fill="#348c70"/>
      <path d="M209 144q3-10 10-7 5-15 11-2 9-3 10 6l-24 8Z" fill="#77b85f"/>
      <path d="M88 138l31 10v4l-31-10Zm128 9 24-7v4l-24 7Z" fill="#227456"/>
    </g>
  </svg>`
}

function flow(id, h, weather, hasStorage, connected = true, paused = false) {
  const value = watts => connected ? num(Math.abs(watts)) + ' W' : '– –'
  const out = connected && h.feed >= 0.5
  const battery = !hasStorage ? 'Kein Speicher' : !connected ? 'Speicher' : paused ? 'Akku pausiert'
    : `${h.battery < -0.5 ? 'Laden' : h.battery > 0.5 ? 'Entladen' : 'Akku'} · ${num(h.soc * 100)} %`
  const label = (name, title, symbol, power) => `<div class="sp-node sp-${name}"><span>${icon(symbol, 15)}${title}</span><b>${power}</b></div>`
  return `<div class="sp-flow">
    ${landscape(id, h, weather, connected)}
    ${label('solar', 'Solar', 'sun', value(h.pv))}
    ${label('net', !connected ? 'Netz' : out ? 'Einspeisung' : 'Netzbezug', 'grid', value(out ? h.feed : h.grid))}
    ${label('house', 'Haus', 'home', value(h.load))}
    ${label('store', battery, 'battery', hasStorage ? value(h.battery) : '–')}
  </div>`
}

function hourlyPlot(id, hours, hour) {
  const peak = Math.max(100, ...hours.map(h => Math.max(h.pv, h.load))) * 1.1
  const x = i => 7 + (306 * i / 23)
  const y = w => 81 - 75 * w / peak
  const line = key => hours.map((h, i) => `${i ? 'L' : 'M'}${x(i).toFixed(2)} ${y(h[key]).toFixed(2)}`).join('')
  return `<svg viewBox="0 0 320 107" aria-hidden="true">
    <defs><linearGradient id="${id}-area" x2="0" y2="1"><stop stop-color="#f8b334" stop-opacity=".43"/><stop offset="1" stop-color="#f8b334" stop-opacity=".05"/></linearGradient></defs>
    <path d="M7 6H313M7 31H313M7 56H313M7 81H313" stroke="#dee9eb" fill="none" stroke-dasharray="3 4"/>
    <path d="${line('pv')}V81H7Z" fill="url(#${id}-area)"/>
    <path d="${line('pv')}" class="sp-pvline" stroke-width="2.7" fill="none" stroke-linejoin="round"/>
    <path d="${line('load')}" class="sp-loadline" stroke-width="2" fill="none" stroke-linejoin="round" stroke-dasharray="4 3"/>
    <path d="M${x(hour)} 3V85" stroke="#34566b" stroke-width="1.25"/>
    <circle cx="${x(hour)}" cy="${y(hours[hour].load)}" r="4" fill="#146081" stroke="white" stroke-width="1.7"/>
    <circle cx="${x(hour)}" cy="${y(hours[hour].pv)}" r="5.6" fill="#e59209" stroke="white" stroke-width="2"/>
    ${[0,6,12,18,23].map(h => `<text x="${x(h)}" y="101" text-anchor="middle">${String(h).padStart(2, '0')}</text>`).join('')}
  </svg>`
}

function monthlyPlot(rows, key, selected, rate) {
  const [, unit, read] = METRICS[key]
  const fn = row => read(row, rate)
  const peak = unit === '%' ? 100 : Math.max(0.01, ...rows.map(fn))
  return `<svg viewBox="0 0 324 144" aria-hidden="true">
    <path d="M0 10H324M0 45H324M0 80H324M0 115H324" stroke="#d4e5e9" stroke-dasharray="3 5" fill="none"/>
    ${rows.map((row, i) => {
      const height = Math.max(1.5, 105 * fn(row) / peak)
      const active = selected === i
      return `<rect x="${i * 27 + 5.5}" y="${115 - height}" width="16" height="${height}" rx="${Math.min(4, height / 2)}" fill="${active ? '#006d65' : '#9ad9cf'}"/>
       <text x="${i * 27 + 13.5}" y="134" text-anchor="middle" class="${active ? 'sp-enabled' : ''}">${MONTHS[i][0]}</text>`
    }).join('')}
  </svg>`
}

function batteryArt(soc, active) {
  return `<svg width="108" height="105" viewBox="0 0 108 105" aria-hidden="true">
    <ellipse cx="57" cy="93" rx="46" ry="8" fill="#c6e2dc"/>
    <path fill="#40968a" d="M30 23l44-8 17 7-44 10Z"/>
    <path fill="#a2c6c4" d="M22 18l26 11 45-7v62l-45 11L22 84Z"/>
    <path fill="#3f7e82" d="M22 18l26 11v66L22 84Z"/>
    <path fill="#d2e7e8" d="M22 18l45-8 26 12-45 8Z"/>
    <path fill="#faffff" d="M48 30l45-8v62L48 95Z"/>
    <path fill="#8badb2" d="M34 17l34-5 11 5-33 5Z"/>
    <path fill="#204853" d="M55 38l32-6v10l-32 6Z"/>
    <circle fill="${active ? '#39e0b0' : '#fabb4b'}" cx="60" cy="42" r="2"/>
    <path fill="none" stroke="#205e63" stroke-width="1.5" d="M27 33l16 7m-16-3 16 7m-16-3 16 7m-16-3 16 7"/>
    ${Array.from({ length: 5 }, (_, i) => `<path fill="${soc * 5 >= i + 0.5 ? '#008575' : '#d8e6e5'}" d="M57 ${79 - i * 6}l28-6v3l-28 6Z"/>`).join('')}
  </svg>`
}

/** Mount an offline, original in-game monitor. The host owns the game and navigation. */
export function mountPhone(host, config, callbacks = {}) {
  const id = 'swphone' + (++instance)
  const cfg = { city: 'munich', mode: 'auto', demand: 3200, reserve: 0.1, weather: 'normal', fault: 'none', ...config }
  const site = weatherSite(cfg.city)
  const hasStorage = Number(cfg.kwh) > 0
  const rate = config.rate ?? 0.3797
  const metricText = (key, row) => {
    const [, unit, read] = METRICS[key]
    return `${num(read(row, rate), key === 'value' ? 2 : 1)} ${unit}`
  }
  const wasFocused = document.activeElement
  const root = document.createElement('div')
  root.className = 'swphone'
  root.lang = 'de'
  root.tabIndex = -1
  root.setAttribute('role', 'dialog')
  root.setAttribute('aria-label', 'Mini Power · Solar-App · Simulation')
  const abort = new AbortController()
  const listen = (event, fn) => root.addEventListener(event, fn, { signal: abort.signal })
  let month = 5
  let hour = 13
  let metric = 'pv'
  let drill = FAULTS[cfg.fault] ? cfg.fault : null
  let page = drill ? 'alerts' : 'home'
  let busy = false
  let result
  const devices = new Set()
  const connected = () => cfg.fault !== 'offline'
  const extra = () => DEVICES.reduce((sum, [device, , w]) => sum + (devices.has(device) ? w : 0), 0)
  const calculate = fault => simulate({ ...cfg, fault, demand: Number(cfg.demand) + extra() * 8.76 })
  const recalculate = () => { result = calculate(cfg.fault) }
  const current = () => result.months[month]
  const sample = () => current().hours[hour]
  const get = selector => root.querySelector(selector)
  const replace = (selector, html) => { const el = get(selector); if (el) el.innerHTML = html }
  const text = (selector, value) => { const el = get(selector); if (el) el.textContent = value }

  root.innerHTML = `<div class="sp-screen">
    <div class="sp-system" aria-hidden="true">
      <b class="sp-system-time"></b><span></span>
      <svg viewBox="0 0 64 15" width="64" height="15" fill="currentColor">
        <path d="M1 9h3v4H1zm4-2h3v6H5zm4-2h3v8H9zm4-3h3v11h-3Z"/>
        <path d="M21 5q8-7 16 0M24 8q5-4 10 0M27 11q2-2 4 0" fill="none" stroke="currentColor" stroke-width="2"/>
        <rect x="41" y="2.5" width="20" height="10" rx="3" fill="none" stroke="currentColor"/>
        <rect x="43" y="4.5" width="13" height="6" rx="1"/><path d="M62 6h2v3h-2Z"/>
      </svg>
    </div>
    <div class="sp-header">
      ${logo}<div class="sp-wordmark"><strong>Solar-App</strong><span>Mini Power</span></div>
      <span class="sp-sim">Simulation</span>
      <button type="button" class="sp-close" data-do="close" aria-label="App schließen">${icon('close')}</button>
    </div>
    <div class="sp-view" tabindex="-1"></div>
    <nav class="sp-nav" aria-label="Solar-App">
      ${Object.entries(PAGES).map(([key, [symbol, label]]) => `<button type="button" data-do="page" data-value="${key}">${icon(symbol, 22)}${label}</button>`).join('')}
    </nav>
  </div>`
  host.replaceChildren(root)
  const screen = get('.sp-view')
  const picker = () => `<div class="sp-pick">
    ${arrow('prevMonth', 'Vorheriger Monat', 'left')}
    <label class="sp-select sp-month">${MONTHS[month]}${icon('down', 13)}
      <select aria-label="Monat" data-input="month">${options(MONTHS, month)}</select>
    </label>
    ${arrow('nextMonth', 'Nächster Monat', 'right')}
    <label class="sp-select sp-weather">${icon(WEATHER[cfg.weather][0], 18)} ${WEATHER[cfg.weather][1]} ${icon('down', 13)}
      <select aria-label="Wetter" data-input="weather">${options(Object.fromEntries(Object.entries(WEATHER).map(([key, pair]) => [key, pair[1]])), cfg.weather)}</select>
    </label>
  </div>`
  const clock = () => `<div class="sp-clock">${arrow('prevHour', 'Vorherige Stunde', 'left')}
    <b data-hour>${time(hour)}</b>${arrow('nextHour', 'Nächste Stunde', 'right')}</div>`
  const offline = () => `<button type="button" class="sp-offline" data-do="page" data-value="alerts">${icon('offline')} Keine aktuellen Daten ${icon('right', 16)}</button>`
  const home = () => `${picker()}
    <div class="sp-map">${flow(id, sample(), cfg.weather, hasStorage, connected(), cfg.mode === 'direct')}</div>
    ${connected() ? `<section class="sp-day">
      <div class="sp-row"><h2>Typischer Tag</h2>${clock()}</div>
      <div class="sp-chart">
        <div class="sp-dayplot">${hourlyPlot(id, current().hours, hour)}</div>
        <input type="range" min="0" max="23" value="${hour}" data-input="hour" aria-label="Uhrzeit" aria-valuetext="${time(hour)} Uhr">
      </div>
      <div class="sp-key"><span>Solar</span><span>Haus</span><span>${icon('pin', 14)}${site.name}</span></div>
    </section>
    <section class="sp-devices">
      <div class="sp-row"><h2>Geräte testen</h2><b>Ø +${num(extra())} W</b></div>
      <div class="sp-device-list">${DEVICES.map(([key, name, watts]) => `<button type="button" data-do="device" data-value="${key}" aria-pressed="${devices.has(key)}">
        ${icon(key, 17)}<span>${name}</span><small>${watts} W</small></button>`).join('')}</div>
      <p class="sp-note">Ø-Last im Tagesprofil · nur in dieser App-Sitzung.</p>
    </section>` : offline()}`
  const report = () => `${picker()}${!connected() ? offline() : `
    <div class="sp-stat">
      <label class="sp-select">${METRICS[metric][0]}${icon('down', 15)}
        <select aria-label="Kennzahl" data-input="metric">${options(Object.fromEntries(Object.entries(METRICS).map(([k, v]) => [k, v[0]])), metric)}</select>
      </label>
      <div class="sp-row"><strong data-primary>${metricText(metric, current())}</strong><span>Jahr<br><b>${metricText(metric, result.year)}</b></span></div>
      <div class="sp-chart sp-month-chart">
        <div class="sp-monthplot">${monthlyPlot(result.months, metric, month, rate)}</div>
        <input type="range" min="0" max="11" value="${month}" data-input="monthGraph" aria-label="Monat im Diagramm" aria-valuetext="${MONTHS[month]}">
      </div>
    </div>
    <div class="sp-table">
      <div class="sp-record"><span>Kennzahl</span><span data-month>${MONTHS[month]}</span><span>Jahr</span></div>
      ${Object.entries(METRICS).map(([key, [name]]) => `<button type="button" class="sp-record" data-do="metric" data-value="${key}" aria-pressed="${key === metric}">
        <span>${name}</span><b data-stat="${key}">${metricText(key, current())}</b><span>${metricText(key, result.year)}</span></button>`).join('')}
    </div>
    <p class="sp-note">PR vergleicht den Ertrag mit der Einstrahlung auf die Modulfläche. Autarkie zeigt, wie viel deines Strombedarfs die Anlage deckt.</p>
    <p class="sp-note">Spielschätzung je selbst genutzter kWh mit ${num(rate * 100, 2)} ct (${config.rate == null ? 'Destatis, 1. Halbjahr 2026' : 'gewählter Tarif'}) und 344 g CO₂ (UBA, 2025). Keine garantierte Ersparnis oder gemessene CO₂-Minderung.</p>
    <p class="sp-note">${site.name} · ${weatherSource(cfg,false)} · ${siteCoordinates(site)}</p>`}`
  const storageValue = () => cfg.mode === 'direct' ?
    `${batteryArt(0, false)}<div><strong>Pausiert</strong><p>${num(cfg.kwh, 2)} kWh installiert</p></div>` :
    `${batteryArt(sample().soc, true)}
    <div><p>Ladezustand</p><strong>${num(100 * sample().soc)} %</strong>
    <p>${num(sample().soc * cfg.kwh, 2)} von ${num(cfg.kwh, 2)} kWh</p></div>`
  const reserveField = () => cfg.mode === 'backup' ? 'backupReserve' : 'reserve'
  const reserveNote = () => cfg.mode === 'backup'
    ? `Bei Netzbetrieb bleiben ${num(100 * Math.max(cfg.reserve, backupFraction(cfg.backupReserve)))} %, bei Ausfall ${num(cfg.reserve * 100)} % reserviert.`
    : 'Die Mindestreserve begrenzt die Entladung auch bei einem Netzausfall.'
  const storage = () => {
    if (!connected()) return offline()
    if (!hasStorage) return `<section class="sp-empty">${icon('battery', 52)}
      <h2>Kein Speicher installiert</h2>
      <p>Deine Anlage versorgt das Haus direkt. Überschüssige Energie fließt ins Netz.</p>
      <button type="button" class="sp-main" data-do="page" data-value="report">Zur Energiebilanz ${icon('right', 18)}</button></section>`
    const backup = cfg.mode === 'backup'
    const label = backup ? 'Notstromreserve' : 'Mindestreserve'
    const reserve = Math.round(100 * (backup ? backupFraction(cfg.backupReserve) : cfg.reserve))
    return `${picker()}
      <div class="sp-storage">${storageValue()}</div>
      <div class="sp-row sp-store-time"><h2>Typischer Tag</h2>${clock()}</div>
      <h2>Betriebsart</h2>
      <div class="sp-list">
        ${Object.entries(MODES).map(([key, [symbol, title, detail]]) => `
          <button type="button" class="sp-entry" data-do="mode" data-value="${key}" aria-pressed="${cfg.mode === key}">
            ${icon(symbol)}<span><b>${title}</b><small>${detail}</small></span>${cfg.mode === key ? icon('check', 17) : '<i></i>'}
          </button>`).join('')}
      </div>
      ${cfg.mode === 'direct' ? '' : `
        <label class="sp-reserve">
          <span class="sp-row"><b>${label}</b><strong data-reserve>${reserve} %</strong></span>
          <input type="range" min="${backup ? 10 : 0}" max="${backup ? 90 : 100}" step="1" value="${reserve}" data-input="reserve" aria-label="${label}" aria-valuetext="${reserve} Prozent">
        </label>
        <p class="sp-note" data-reserve-note>${reserveNote()}</p>`}`
  }

  const alerts = () => {
    const model = escape(cfg.model || 'PV-Anlage')
    if (!drill) return `
      <section class="sp-ready">
        <span>${icon('check', 26)}</span><div><h2>System verbunden</h2><p>${model} · ${site.name}</p></div>
      </section>
      <h2>Störung üben</h2>
      <p class="sp-note">Wähle ein Szenario. Die App zeigt dir die Folgen, bevor du zur Anlage im Spiel wechselst.</p>
      <div class="sp-list">
        ${Object.entries(FAULTS).map(([key, [symbol, title]]) => `<button type="button" class="sp-entry" data-do="drill" data-value="${key}">
          ${icon(symbol)}<b>${title}</b>${icon('right', 17)}</button>`).join('')}
      </div>
      <p class="sp-note">Alle Übungen laufen nur im Spiel. Keine echten Geräte verbunden.</p>`

    const baseline = calculate('none').months[month].hours
    let at = hour
    if (baseline[at].pv < 1) at = baseline.reduce((best, row, i) => row.pv > baseline[best].pv ? i : best, 0)
    const preview = calculate(drill).months[month].hours[at]
    const [symbol, title, detail] = FAULTS[drill]
    const online = drill !== 'offline'
    return `
      <section class="sp-alert" role="status">${icon(symbol, 24)}
        <div><p>Übung · ${MONTHS[month]} · ${time(at)} Uhr</p><h2>${title}</h2></div>
      </section>
      ${flow(id, preview, cfg.weather, hasStorage, online, cfg.mode === 'direct')}
      <div class="sp-compare">${online ? `Solarleistung · ${num(baseline[at].pv)} W → ${num(preview.pv)} W` : 'Keine aktuellen Daten'}</div>
      <p class="sp-detail">${detail}</p>
      <button type="button" data-do="start" class="sp-main">Zur Anlage ${icon('right', 18)}</button>
      ${cfg.fault === drill ? '' : '<button type="button" data-do="cancel" class="sp-secondary">Übung beenden</button>'}`
  }

  const views = { home, report, battery: storage, alerts }
  const updateClock = () => {
    text('.sp-system-time', time(hour))
    text('[data-hour]', time(hour))
    const range = get('[data-input="hour"]')
    if (range) {
      range.value = hour
      range.setAttribute('aria-valuetext', time(hour) + ' Uhr')
    }
    if (page === 'home') {
      replace('.sp-map', flow(id, sample(), cfg.weather, hasStorage, connected(), cfg.mode === 'direct'))
      replace('.sp-dayplot', hourlyPlot(id, current().hours, hour))
    }
    if (page === 'battery' && hasStorage) replace('.sp-storage', storageValue())
  }
  const updateMonthGraph = target => {
    month = Number(target.value)
    target.setAttribute('aria-valuetext', MONTHS[month])
    text('[data-month]', MONTHS[month])
    text('[data-primary]', metricText(metric, current()))
    replace('.sp-monthplot', monthlyPlot(result.months, metric, month, rate))
    const picker = get('[data-input="month"]')
    picker.value = month
    picker.parentElement.firstChild.nodeValue = MONTHS[month]
    for (const key of Object.keys(METRICS)) text(`[data-stat="${key}"]`, metricText(key, current()))
  }
  const render = (goTop = false) => {
    const focused = document.activeElement
    const active = screen.contains(focused) ? focused.dataset : null
    const scroll = goTop ? 0 : screen.scrollTop
    text('.sp-system-time', time(hour))
    for (const b of root.querySelectorAll('.sp-nav button')) {
      if (b.dataset.value === page) b.setAttribute('aria-current', 'page')
      else b.removeAttribute('aria-current')
    }
    screen.innerHTML = views[page]()
    screen.scrollTop = scroll
    if (!active) return
    const equivalent = Array.from(screen.querySelectorAll('button,select,input')).find(el =>
      el.dataset.do === active.do && el.dataset.input === active.input && el.dataset.value === active.value)
    ;(equivalent ?? screen).focus({ preventScroll: true })
  }
  const patch = changes => {
    Object.assign(cfg, changes)
    recalculate()
    render()
    callbacks.change?.(changes)
  }

  listen('click', event => {
    event.stopPropagation()
    const b = eventControl(event,'button[data-do]')
    if (!b || busy) return
    const { do: action, value } = b.dataset
    switch (action) {
      case 'close': return callbacks.close?.()
      case 'page':
        if (page !== value) drill = FAULTS[cfg.fault] ? cfg.fault : null
        page = value
        return render(true)
      case 'prevMonth':
      case 'nextMonth':
        month = (month + (action === 'nextMonth' ? 1 : 11)) % 12
        return render()
      case 'prevHour':
      case 'nextHour':
        hour = (hour + (action === 'nextHour' ? 1 : 23)) % 24
        return updateClock()
      case 'device':
        if (devices.has(value)) devices.delete(value)
        else devices.add(value)
        recalculate()
        return render()
      case 'metric':
        metric = value
        render(true)
        get('[data-input="metric"]').focus({ preventScroll: true })
        return
      case 'mode': return patch({ mode: value })
      case 'drill': drill = value; return render(true)
      case 'cancel': drill = null; return render(true)
      case 'start':
        if (!drill || !callbacks.fault) return
        busy = true
        try { callbacks.fault(drill) } finally { busy = false }
        return
    }
  })
  listen('input', ({ target }) => {
    const field = target.dataset.input
    if (field === 'hour') { hour = Number(target.value); updateClock() }
    if (field === 'monthGraph') updateMonthGraph(target)
    if (field === 'reserve') {
      cfg[reserveField()] = Number(target.value) / 100
      target.setAttribute('aria-valuetext', target.value + ' Prozent')
      text('[data-reserve]', target.value + ' %')
      text('[data-reserve-note]', reserveNote())
      recalculate()
      replace('.sp-storage', storageValue())
    }
  })
  listen('change', ({ target }) => {
    const { value, dataset } = target
    switch (dataset.input) {
      case 'month': month = Number(value); return render()
      case 'weather': return patch({ weather: value })
      case 'metric': metric = value; return render()
      case 'reserve': return callbacks.change?.({ [reserveField()]: cfg[reserveField()] })
    }
  })
  listen('keydown', event => {
    event.stopPropagation()
    if (event.key === 'Escape') {
      event.preventDefault()
      if (page === 'alerts' && drill && cfg.fault !== drill) { drill = null; render(true) }
      else callbacks.close?.()
    }
    if (event.key === 'Tab') {
      const fields = root.querySelectorAll('button, input, select')
      const first = fields[0]
      const last = fields[fields.length - 1]
      if ((!event.shiftKey && event.target === last) || (event.shiftKey && [first, root].includes(event.target))) {
        event.preventDefault()
        ;(event.shiftKey ? last : first).focus()
      }
    }
  })
  for (const type of ['keyup', 'pointerdown', 'pointerup', 'pointermove', 'wheel', 'mousedown', 'mouseup', 'touchstart', 'touchmove', 'touchend']) {
    listen(type, event => event.stopPropagation())
  }
  recalculate()
  render(true)
  root.focus({ preventScroll: true })
  return {
    destroy() {
      if (abort.signal.aborted) return
      abort.abort()
      const restore = root.contains(document.activeElement)
      root.remove()
      if (restore && wasFocused?.isConnected) wasFocused.focus?.({ preventScroll: true })
    },
  }
}
