import assert from 'node:assert/strict'
import { createRequire } from 'node:module'
import { readFile } from 'node:fs/promises'
import { existsSync } from 'node:fs'
import { simulate } from '../src/energy.js'
const { chromium } = createRequire(import.meta.url)('playwright')
const browser = await chromium.launch({
  headless: true,
  ...(existsSync(chromium.executablePath()) ? {} : { channel: 'chrome' }),
})
const config = {
  city: 'munich', panels: [{ wp: 500 }, { wp: 500 }], demand: 3200,
  kwh: 2.68, model: 'Gerät A <Pro>', rate: 0.271, reserve: 0.1,
}
const html = `<!doctype html><html lang="de"><head><meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    @font-face { font-family: 'Manrope Variable'; font-weight: 200 800; src: url(/manrope.woff2) }
    body { margin: 0; display: grid; place-items: center; min-height: 100dvh; background: #87adb2 }
    #host { width: min(370px, 100vw); }
    @media(max-width:600px){ #host { width: 100vw } }
  </style>
  <link rel="stylesheet" href="/phone.css"></head><body>
  <div id="host"></div>
  <script type="module">
    import { mountPhone } from '/phone.js'
    window.calls = []
    window.mount = config => {
      window.phone?.destroy()
      window.phone = mountPhone(document.querySelector('#host'), config,
        { close: () => calls.push('close'), change: patch => calls.push(patch), fault: id => calls.push(id) })
    }
    mount(${JSON.stringify(config)})
  </script></body></html>`
const resource = {
  '/event-target.js': ['text/javascript', '../src/event-target.js'],
  '/phone.js': ['text/javascript', '../src/phone.js'],
  '/phone.css': ['text/css', '../src/phone.css'],
  '/solarbank-max-spec.js': ['text/javascript', '../src/solarbank-max-spec.js'],
  '/energy.js': ['text/javascript', '../src/energy.js'],
  '/weather-site-ui.js': ['text/javascript', '../src/weather-site-ui.js'],
  '/weather-history.js': ['text/javascript', '../src/weather-history.js'],
  '/weather-sites.json': ['application/json', '../src/weather-sites.json'],
  '/weather-normal.json': ['application/json', '../src/weather-normal.json'],
  '/weather-climate.json': ['application/json', '../src/weather-climate.json'],
  '/weather-scenarios.js': ['text/javascript', '../src/weather-scenarios.js'],
  '/panel-shade.js': ['text/javascript', '../src/panel-shade.js'],
  '/yield-factor.js': ['text/javascript', '../src/yield-factor.js'],
  '/manrope.woff2': ['font/woff2', '../node_modules/@fontsource-variable/manrope/files/manrope-latin-wght-normal.woff2'],
}
const errors = []
const page = await browser.newPage({ locale: 'de-DE', reducedMotion: 'reduce', hasTouch: true })
page.setDefaultTimeout(4500)
page.on('pageerror', err => errors.push(err.message))
await page.route('**/*', async route => {
  const path = new URL(route.request().url()).pathname
  if (path === '/') return route.fulfill({ contentType: 'text/html', body: html })
  if (!resource[path]) return route.abort()
  const [contentType, file] = resource[path]
  return route.fulfill({ contentType, body: await readFile(new URL(file, import.meta.url)) })
})
const el = query => page.locator(query)
const action = (name, value) => el(`[data-do="${name}"]${value ? '[data-value="' + value + '"]' : ''}`)
const nav = name => el(`.sp-nav [data-value="${name}"]`).click()
const input = key => el(`[data-input="${key}"]`)
const latest = () => page.evaluate(() => calls.at(-1))
const shot = async name => {
  if (process.env.PHONE_SHOTS) await el('.swphone').screenshot({ path: `research/phone-${name}.png` })
}
const drag = async (target, to) => {
  await target.scrollIntoViewIfNeeded()
  const { x, y, width, height } = await target.boundingBox()
  await page.mouse.move(x + width * 0.5, y + height * 0.5)
  await page.mouse.down()
  await page.mouse.move(x + width * to, y + height * 0.5, { steps: 6 })
  await page.mouse.up()
}
try {
  await page.goto('http://solarwerk.test/')
  await el('.swphone').waitFor()
  await page.evaluate(() => document.fonts.ready)
  await shot('home')
  await drag(input('hour'), 0.85)
  assert.ok(Number(await input('hour').inputValue()) >= 19)
  await input('hour').fill('13')
  await nav('report')
  await shot('report')
  await drag(input('monthGraph'), 0.15)
  assert.ok(Number(await input('month').inputValue()) <= 2)
  await input('month').selectOption('5')
  await nav('battery')
  await shot('storage')
  await nav('alerts')
  await shot('alerts')
  await action('drill', 'offline').click()
  await shot('offline')
  await action('cancel').click()
  for (const [width, height] of [[1440,900],[1024,640],[375,667],[390,844],[320,568],[812,375]]) {
    await page.setViewportSize({ width, height })
    for (const name of ['home','report','battery','alerts']) {
      await nav(name)
      const sizes = await page.evaluate(() => {
        const root = document.querySelector('.swphone')
        const view = document.querySelector('.sp-view')
        const nav = document.querySelector('.sp-nav')
        const rect = root.getBoundingClientRect()
        const bad = [...root.querySelectorAll('button,select,input')].filter(e => {
          const r = e.getBoundingClientRect()
          return r.width < 43.9 || r.height < 43.9 || r.left < rect.left - 1 || r.right > rect.right + 1
        })
        return {
          width: rect.width, height: rect.height, scrollX: view.scrollWidth - view.clientWidth,
          overlaps: view.getBoundingClientRect().bottom - nav.getBoundingClientRect().top > 0.5,
          bad: bad.map(e => e.outerHTML.slice(0, 100)),
        }
      })
      assert.ok(Math.abs(sizes.width - (width <= 600 ? width : 370)) < 1)
      assert.ok(Math.abs(sizes.height - (width <= 600 ? height : Math.min(height * 0.94,760))) < 1)
      assert.equal(sizes.scrollX, 0)
      assert.equal(sizes.overlaps, false)
      assert.deepEqual(sizes.bad, [], `${width} × ${height} / ${name} ${sizes.bad}`)
      if (width === 320) await shot('small-' + name)
      if (width === 1440 && name === 'home') await shot('desktop')
    }
    await nav('home')
    await input('month').selectOption('8')
    await input('weather').selectOption('clear')
    assert.deepEqual(await latest(), { weather: 'clear' })
    await input('hour').fill('13')
    const before = await el('.sp-house b').innerText()
    await action('device', 'monitor').tap()
    assert.notEqual(await el('.sp-house b').innerText(), before)
    await action('device', 'monitor').tap()
    assert.equal(await el('.sp-house b').innerText(), before)
    await action('nextHour').tap()
    assert.equal(await input('hour').inputValue(), '14')
    await action('prevHour').click()
    await input('hour').fill('0')
    assert.equal(await el('.sp-solar b').innerText(), '0 W')
    await input('hour').press('ArrowRight')
    assert.equal(await el('[data-hour]').innerText(), '01:00')
    if (width === 390) await shot('night')
    await nav('report')
    await input('monthGraph').fill('11')
    assert.equal(await input('month').inputValue(), '11')
    await input('metric').selectOption('value')
    const row = simulate({ ...config, weather: 'clear' }).months[11]
    assert.equal((await el('[data-primary]').innerText()).replace(/\s/g,''), (row.used * config.rate).toFixed(2).replace('.', ',') + '€')
    await action('metric', 'co2').click()
    assert.equal(await input('metric').inputValue(), 'co2')
    await action('nextMonth').click()
    assert.equal(await input('month').inputValue(), '0')
    await nav('battery')
    await action('mode', 'backup').click()
    assert.deepEqual(await latest(), { mode: 'backup' })
    assert.equal(await input('reserve').getAttribute('min'), '10')
    assert.equal(await input('reserve').getAttribute('max'), '90')
    for (const n of [25,80,90]) {
      await input('reserve').fill(String(n))
      assert.deepEqual(await latest(), { backupReserve: n / 100 })
      assert.match(await el('[data-reserve-note]').innerText(), new RegExp(n+' %, bei Ausfall 10 %'))
    }
    await action('mode', 'direct').click()
    assert.equal(await input('reserve').count(), 0)
    assert.match(await el('.sp-storage').innerText(), /Pausiert/)
    await action('mode', 'auto').click()
    assert.equal(await input('reserve').inputValue(), '10')
    await input('reserve').fill('20')
    assert.deepEqual(await latest(), { reserve: 0.2 })
    await action('mode', 'backup').click()
    assert.equal(await input('reserve').inputValue(), '90')
    await action('mode', 'auto').click()
    await input('reserve').fill('10')
    await nav('alerts')
    assert.match(await el('.sp-ready p').innerText(), /<Pro>/)
    for (const fault of ['shadow','offline','heat','trip']) {
      const previous = await latest()
      await action('drill', fault).click()
      assert.deepEqual(await latest(), previous)
      if (fault === 'offline') assert.match(await el('.sp-solar b').innerText(), /–/)
      if (fault === 'trip') assert.equal(await el('.sp-solar b').innerText(), '0 W')
      await action('start').click()
      assert.equal(await latest(), fault)
      await action('cancel').click()
    }
    console.log(`Pass ${width} × ${height}`)
  }
  await page.evaluate(cfg => mount({ ...cfg, kwh: 0 }), config)
  await nav('battery')
  assert.match(await el('.sp-empty').innerText(), /Kein Speicher/)
  assert.equal(await input('reserve').count(), 0)
  await page.evaluate(cfg => mount({ ...cfg, rate: 0 }), config)
  await nav('report')
  await input('metric').selectOption('value')
  assert.equal((await el('[data-primary]').innerText()).replace(/\s/g,''), '0,00€')
  await action('close').click()
  assert.equal(await latest(), 'close')
  await page.evaluate(cfg => mount({ ...cfg, fault: 'offline' }), config)
  await nav('home')
  assert.equal(await el('.sp-offline').count(), 1)
  await page.keyboard.press('Escape')
  assert.equal(await latest(), 'close')
  await page.evaluate(() => { phone.destroy(); phone.destroy() })
  assert.equal(await el('.swphone').count(), 0)
  assert.deepEqual(errors, [])
  console.log('Pass no-storage, disconnected, close, teardown')
} finally {
  await browser.close()
}
