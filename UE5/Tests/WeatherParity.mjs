// Pipe the output of the standalone native WeatherParity.cpp test to this check.
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {dayModel, WEATHER_SITES} from '../../src/energy.js'
const cases=new Set(),dates=new Set()
let peakAC=0,peakDC=0
for(const line of readFileSync(0,'utf8').trim().split(/\r?\n/)){
  const [id,city,n,m,d,nativeAC,nativeDC]=line.split(',')
  assert.equal(WEATHER_SITES[Number(id)].id,city)
  const panels=Array.from({length:Number(n)},(_,j)=>({
    wp:500,shade:0,azimuth:n==='4'?(j%2?35:-35):0
  }))
  const model=dayModel({city,panels,tilt:30,watts:800,kwh:5.024,inputLimitW:n==='8'?625:0,dcInputW:2500,dcChargeW:2500},Number(m),Number(d))
  const ac=model.energy(0,1440).ac
  let dc=0
  for(let minute=0;minute<1440;minute++)dc+=model.minuteSurplus(minute)/60000
  peakAC=Math.max(peakAC,Math.abs(ac-Number(nativeAC)))
  peakDC=Math.max(peakDC,Math.abs(dc-Number(nativeDC)))
  assert.ok(peakAC<1e-8 && peakDC<1e-8,JSON.stringify({line,ac,dc}))
  cases.add(city+'/'+n)
  dates.add([city,n,m,d].join('/'))
}
assert.equal(cases.size,60)
assert.equal(dates.size,60*365)
console.log({annualProfiles:cases.size,days:dates.size,peakAC,peakDC})
