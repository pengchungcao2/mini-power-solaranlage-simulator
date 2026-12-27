// Developer-only export. The Unreal project itself needs neither JavaScript nor network access.
import { readFileSync, writeFileSync } from 'node:fs'
import { strict as assert } from 'node:assert'
import { CITIES, simulate } from '../../src/energy.js'
import { GAME_PV_FACTOR } from '../../src/yield-factor.js'

const target = new URL('../Source/Solarwerk/SolarAtlas.h', import.meta.url)
const climateTarget = new URL('../Source/Solarwerk/SolarClimate.h', import.meta.url)
// Preserve the measured profiles as plain data. The C++ clock and comparisons
// run their own calculation, checked against simulate() below.
const input = readFileSync(new URL('../../src/energy.js', import.meta.url), 'utf8')
const raw = input.match(/const CLIMATE\s*=\s*(\{[\s\S]*?\n\})/)[1]
const climate = JSON.parse(raw.replace('...climates,','').replace(/(\w+)\s*:/g, '"$1":').replace(/,\s*(?=[}\]])/g, ''))
const file = name=>JSON.parse(readFileSync(new URL('../../src/weather-'+name+'.json',import.meta.url)))
const locations=file('sites')
Object.assign(climate,file('climate'))
const cityArray=(type,name,values)=>'inline constexpr '+type+' '+name+'[]={'+values.map(v=>JSON.stringify(v)).join(',')+'};'
const dataArray = name => JSON.parse(input.match(new RegExp('const ' + name + '\\s*=\\s*(\\[[^\\]]+\\])'))[1])
const climateFile = [
  '#pragma once', '', '// Exported by Tests/SyncEnergy.mjs from DWD CDC 2005–2024 and NASA POWER 2021–2025.',
  '// GHI and DHI in W/m², air temperature in °C; three day types, 18 solar-hour bins.',
  'namespace solar::weather', '{',
  'struct Month { double mean, maximum; int days; double sun[3][2][18]; };',
  'struct Station { double latitude, longitude; Month months[12]; };',
  ...['DAYS','MID_MONTH','LOAD'].map(k => 'inline constexpr int ' + k.toLowerCase() + '[]={' + dataArray(k) + '};'),
  'inline constexpr int cityCount='+locations.length+';',
  cityArray('const char*','ids',locations.map(c=>c.id)),
  cityArray('const char*','names',locations.map(c=>c.name)),
  cityArray('double','latitudes',locations.map(c=>c.lat)),
  cityArray('double','longitudes',locations.map(c=>c.lon)),
  cityArray('int','utc',locations.map(c=>c.utc)),
  cityArray('bool','summer',locations.map(c=>c.dst??c.utc<3)),
  'inline constexpr double outer[9][4]='+JSON.stringify(locations.filter(c=>c.bounds).map(c=>c.bounds)).replaceAll('[','{').replaceAll(']','}')+';',
  cityArray('int','european',locations.map((c,i)=>[c.rank,i]).filter(([r])=>r>0).sort((a,b)=>a[0]-b[0]).map(([,i])=>i)),
  '#if defined(UE_BUILD_DEVELOPMENT) && !defined(SOLAR_CLIMATE_DATA)',
  'extern const Station sites[cityCount];','#else',
  '#ifdef SOLAR_CLIMATE_DATA','extern const','#else','inline constexpr','#endif',
  'Station sites[cityCount]={',
  ...CITIES.map(({id,lat,lon,dwd})=>{
    const c=climate[id]
    assert.equal(c.months.length,12)
    return '    {' + lat + ',' + lon + ',{ // ' + (dwd?'DWD '+dwd:'NASA POWER '+id) + '\n' +
      c.months.map(({days,profiles},i)=>{
        assert(profiles.length===3 && profiles.every(pair=>pair.length===2 && pair.every(s=>s.length===18)))
        return '        {'+[c.mean[i],c.maximum[i],days]+','+JSON.stringify(profiles).replaceAll('[','{').replaceAll(']','}')+'},'
      }).join('\n') + '\n    }},'
  }), '};', '#endif', '}', ''
].join('\n')
if(process.argv.includes('--check')) assert.equal(readFileSync(climateTarget,'utf8').replaceAll('\r\n','\n'),climateFile)
else writeFileSync(climateTarget,climateFile)
if(process.argv.includes('--climate'))process.exit(0)
// The archived three-station forecast remains an independent DWD regression fixture.
const archiveCities = CITIES.slice(0,3)
const annualDemand = 3200
const rate = .3797
const plans = [[90, 250, 0]]
for (const tilt of [20, 25, 30, 35, 40, 45, 60, 65, 70, 75, 90])
  for (const wp of [450, 480, 500, 900, 960, 1000, 1350, 1440, 1500, 1800, 1920, 2000])
    for (let az=0; az < (tilt===20 ? 360 : 1); az+=15) plans.push([tilt, wp, az])
const policies = [[0, 'direct'], [2.688, 'auto'], [2.688, 'backup'], [1.92, 'auto'], [1.92, 'backup']]
assert.deepEqual(archiveCities.map(c => c.dwd), ['05404', '03987', '01975'])
const stationInfo = archiveCities.map(c => '// ' + c.name + ': ' + c.dwd + ' ' + c.station).join('\n')
const series = (values, places) => '{' + values.map(value => String(Number(value.toFixed(places)))).join(',') + '}'
let load
const profiles = archiveCities.map(({id, name, dwd}, ci) => {
  const rows = plans.map(([tilt, wp, az]) => {
    const group = policies.map(([kwh, mode]) => simulate({
      city: id, azimuth: az, tilt, panels: [{wp, shade: 0}], watts: 800, kwh,
      demand: annualDemand, mode, reserve: .1, weather: 'normal', fault: 'none'
    }))
    const { months, year } = group[0]
    const pv = months.map(m => m.pv)
    const used = group.map(s => s.year.used)
    const june = months[5].hours
    const siteLoad = series(june.map(h => h.load), 1)
    if (!load) load = siteLoad
    assert.equal(load, siteLoad)
    for (const kwh of used) {
      assert(kwh > 0 && kwh <= year.pv + 1e-8 && kwh <= annualDemand)
      assert.equal(Math.floor(kwh * rate), Math.floor(Number(kwh.toFixed(3)) * rate), 'coin rounding crossover')
    }
    assert.equal(pv.length, 12)
    assert.equal(june.length, 24)
    assert(june.every(h => h.pv >= 0 && h.pv <= 800 * GAME_PV_FACTOR + .0001))
    if (tilt === 30 && wp === 1000) {
      const expected = [1116.7, 1032.5, 965.3][ci] * GAME_PV_FACTOR
      assert(Math.abs(year.pv - expected) < .1, 'reference case in research/energy.md')
      console.log(name, dwd, '1000 Wp / 30 deg:', year.pv.toFixed(1), 'kWh PV,', year.used.toFixed(1), 'kWh used,', Math.floor(year.used * rate), 'coins')
    }
    return '        {' + series(pv, 3) + ',' + series(used, 3) + ',' + series(june.map(h => h.pv), 1) + '}, // ' + tilt + ' deg, ' + wp + ' Wp, az ' + az
  })
  return '    { // ' + dwd + '\n' + rows.join('\n') + '\n    },'
})
const cases = plans.map(([tilt, wp, az], i) => '        case ' + (az*1000000 + tilt*10000 + wp) + ': return records[city][' + i + '];').join('\n')
const output = [
  '#pragma once', '',
  '// Generated by UE5/Tests/SyncEnergy.mjs from src/energy.js simulate().',
  '// DWD Climate Data Center, 2005-2024. Source data, coverage and methodology: research/energy.md.',
  stationInfo,
  '// Modelled output, not measured generation. Azimuth south = 0, clear of shade, 800 W AC,',
  '// normal climatology, 3200 kWh annual household demand. Rounding is for storage only.',
  'namespace solar::atlas', '{',
  'struct Forecast', '{',
  '    double pvKWh[12];    // January to December',
  '    double usedKWh[5];   // Annual direct, 2688 Wh auto/reserve, 1920 Wh auto/reserve',
  '    double juneW[24];    // Reference June day, mean AC power per clock hour',
  '};',
  'inline constexpr double annualDemandKWh = ' + annualDemand + '.;',
  'inline constexpr double homeW[24] = ' + load + ';',
  'inline constexpr Forecast records[3][' + plans.length + '] = {', profiles.join('\n'), '};',
  'inline constexpr Forecast empty{};',
  'inline const Forecast& lookup(int city, int tilt, int wp, int az=0)', '{',
  '    if(city<0 || city>2) return empty;',
  '    switch(az*1000000+tilt*10000+wp)', '    {', cases,
  '        default: return empty;', '    }', '}', '}', ''
].join('\n')
if (process.argv.includes('--check')) assert.equal(readFileSync(target, 'utf8').replaceAll('\r\n', '\n'), output)
else writeFileSync(target, output)
console.log('PASS:', plans.length * archiveCities.length, 'monthly PV profiles,', plans.length * archiveCities.length * policies.length, 'annual self-use cases')
