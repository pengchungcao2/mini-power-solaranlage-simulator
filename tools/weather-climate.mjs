// Aggregate the same site/day records used in the dated simulation into
// quartile profiles for typical-day previews. Legacy DWD benchmarks stay intact.
import { readFileSync, writeFileSync } from 'node:fs'
import assert from 'node:assert/strict'
const path = name => new URL('../src/weather-'+name+'.json',import.meta.url)
const read = name => JSON.parse(readFileSync(path(name)))
const sites=read('sites'), days=read('normal')
assert.equal(sites.length, days.length)
const mean = a=>a.reduce((s,n)=>s+n,0)/a.length
const tenth = n => Math.round(n*10)/10
const climate={}
for(let k=3;k<days.length;k++){
  const site=sites[k], lat=site.lat*Math.PI/180
  const result=climate[site.id]={mean:[],maximum:[],months:[]}
  let from=0
  for(const n of [31,28,31,30,31,30,31,31,30,31,30,31]){
    const month=days[k].slice(from,from+n).sort((a,b)=>a[0]-b[0])
    const g=2*Math.PI*(from+14)/365, {cos,sin}=Math
    const dec=.006918-.399912*cos(g)+.070257*sin(g)-.006758*cos(2*g)+.000907*sin(2*g)-.002697*cos(3*g)+.00148*sin(3*g)
    const heights=Array.from({length:18},(_,i)=>Math.max(0,sin(lat)*sin(dec)+cos(lat)*cos(dec)*cos((i-8.5)*Math.PI/12)))
    // No false measured peaks. Distribute daily diffuse and beam energy
    // separately by solar elevation with extra attenuation near the horizon.
    // At polar latitudes a dark mid-month may still have lit days at
    // either end. Give residual horizontal energy a finite noon profile.
    if (!heights.some(h=>h>0)) heights[8]=heights[9]=1
    const diffuse=heights.map(h=>h**.9), beam=heights.map(h=>h**1.4)
    const dist=(w,q)=>w.map(x=>q*x/(mean(w)*w.length))
    const classBins=group=>{
      const sky=dist(diffuse,mean(group.map(r=>r[1])))
      const direct=dist(beam,mean(group.map(r=>r[0]-r[1])))
      return [sky.map((v,i)=>tenth(v+direct[i])),sky.map(tenth)]
    }
    const last=Math.floor(n/4), temp=tenth(mean(month.map(r=>r[2]))/10)
    result.mean.push(temp)
    // Daily data only. Approximate the intraday temperature amplitude.
    result.maximum.push(tenth(temp+Math.min(6,2+mean(month.map(r=>r[0]))/1400)))
    result.months.push({days:n,profiles:[month.slice(0,last),month.slice(last,n-last),month.slice(-last)].map(classBins)})
    from+=n
  }
  assert.equal(days[k].length,from)
}
if(process.argv.includes('--check')) assert.deepEqual(read('climate'),climate)
else writeFileSync(path('climate'), JSON.stringify(climate)+'\n')
