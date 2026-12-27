// Compare two local Solarwerk logs from the same package and adapter.
// -RenderOffscreen -windowed -ResX=960 -ResY=540 -SolarRun=Free -SolarTiming -SolarTrio
// Add -SolarLabBaseline on one run to force three original 654 x 360 captures.
// node UE5/Tests/MeasureLab.mjs baseline.log current.log
import {readFileSync} from 'node:fs'
import assert from 'node:assert/strict'

function frameStats(timing,first,end){
    const sample=timing.slice(first,end).sort((a,b)=>a-b)
    assert.equal(sample.length,end-first)
    assert(sample.every(v=>Number.isFinite(v)&&v>0))
    const pct=p=>sample[Math.ceil(sample.length*p)-1]
    return {frames:sample.length,medianMs:pct(.5),p95Ms:pct(.95),p99Ms:pct(.99),
        worstMs:pct(1),over50ms:sample.filter(v=>v>50).length}
}

function measure(file){
    const text=readFileSync(file,'utf8')
    const args=text.match(/LogInit: Command Line: (.*)/)?.[1]||''
    assert(/-SolarTrio\b/i.test(args),'Expected a -SolarTrio log')
    for(const step of ['same','swap','year','cleanup'])
        assert(text.includes('trio-'+step+' OK at frame '),'Missing trio-'+step)
    assert(text.includes('SolarTour PASS mode=Free'),'Missing successful Free tour')
    const baseline=/-SolarLabBaseline\b/i.test(args)
    const events=Array.from(text.matchAll(/SolarLabRender captures=(\d+) sources=(\d\/\d\/\d) device=\d target=(\d+)x(\d+) pixels=(\d+) submitMs=([\d.]+) rssMiB=([\d.]+) baseline=(\d)/g),
        ([,n,owners,w,h,px,ms,rss,base])=>{
            const ids=owners.split('/').map(Number)
            assert.equal(+base,Number(baseline))
            assert(ids.every((v,i)=>v<=i && ids[v]===v))
            assert.equal(new Set(ids).size,+n)
            assert.equal(+px,n*w*h)
            assert(['436x240','582x320','654x360'].includes(w+'x'+h))
            if(baseline)assert.equal(+px,706320)
            return {owners,target:w+'x'+h,pixels:+px,submitMs:+ms,rssMiB:+rss}
        })
    if(events.length&&!baseline){
        assert.equal(events[0].owners,'0/0/0')
        assert(events.some(e=>e.owners==='0/1/0'))
        assert(events.some(e=>e.owners==='0/1/2'))
    }
    if(!events.length)console.warn(file,'No render counters. Only tour checks are confirmed.')
    console.log(file,baseline?'baseline':'standard',args.match(/-ResX=\d+ -ResY=\d+/i)?.[0]||'')
    if(events.length)console.table(events)
    if(!/-SolarTiming\b/i.test(args)||/-SolarProbe\b/i.test(args))return
    const dir=text.match(/SolarTour start ([^\r\n]+)/)?.[1]
    assert(/^[A-Za-z]:[\\/].*[\\/]Tours[\\/]Free-Timing-[\d-]+$/.test(dir),'Expected local timing directory')
    const lines=readFileSync(dir+'/timings.csv','utf8').trim().split(/\r?\n/)
    const series=lines.slice(1,359).map((line,i)=>{
        const [frame,ms]=line.split(',')
        assert.equal(+frame,i)
        return +ms
    })
    // SolarTour.cpp starts the lab at 410-398 and opens stats at 410-52.
    // Measure real frame intervals separately from CPU submission timings.
    console.table({clones:frameStats(series,12,55),equipment:frameStats(series,55,186),
        distinct:frameStats(series,186,358),all:frameStats(series,12,358)})
}

assert(process.argv.length>=3,'node UE5/Tests/MeasureLab.mjs <tour.log> [other.log]')
for(const file of process.argv.slice(2))measure(file)
