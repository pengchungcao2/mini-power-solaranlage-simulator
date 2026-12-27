// node UE5/Tests/MeasurePark.mjs <UE log or Park-Timing-* directory> [...]
// Compare the same camera and equipment states. Captures check the route only.
import assert from 'node:assert/strict'
import {existsSync, readFileSync, statSync} from 'node:fs'
import {join} from 'node:path'

function frameStats(rows) {
    const sorted=rows.map(r=>r.wall_ms).sort((a,b)=>a-b)
    assert(sorted.length && sorted.every(t=>Number.isFinite(t) && t>0),'Invalid frame duration')
    const percentile=q=>+sorted[Math.ceil(q*sorted.length)-1].toFixed(2)
    return {frames:sorted.length, fps:+(1000*sorted.length/sorted.reduce((a,b)=>a+b,0)).toFixed(2),
        medianMs:percentile(.5), p95Ms:percentile(.95), p99Ms:percentile(.99), maxMs:percentile(1),
        over70ms:sorted.filter(t=>t>70).length, over100ms:sorted.filter(t=>t>100).length}
}

function readTour(source) {
    const read=path=>readFileSync(path,'utf8').replace(/^\uFEFF/,'')
    const log=statSync(source).isDirectory()?'':read(source)
    const root=log?log.match(/SolarTour start ([^\r\n]+)/)?.[1]:source
    assert(root,'No SolarTour start record in '+source)
    const report=read(join(root,'result.txt'))
    assert(report.startsWith('SolarTour PASS mode=Park '),report)
    const count=k=>Number(report.match(new RegExp(' '+k+'=(\\d+)'))?.[1])
    const csv=name=>{
        const [header,...lines]=read(join(root,name+'.csv')).trimEnd().split(/\r?\n/)
        const names=header.split(',')
        return lines.map(line=>{
            const cells=line.split(',')
            assert.equal(cells.length,names.length,name+' row '+cells[0])
            return Object.fromEntries(names.map((k,i)=>[k,k==='keys'||k==='weather'?cells[i]:Number(cells[i])]))
        })
    }
    const input=csv('input'), park=csv('park'), start=count('opening'), total=count('frames')
    assert.equal(input.length,total)
    assert.equal(park.length,total-start)
    assert(input.every((r,i)=>r.frame===i),'Missing input frames')
    assert.equal(count('modules'),4)
    assert.equal(count('paid'),1)
    assert.equal(count('boxes'),4)
    assert(count('leads')>0)
    const training=input.slice(0,start)
    assert(!training.some(r=>r.keys.split(' ').includes('X')),'Training used crew shortcut')
    for(let i=0;i<4;i++) assert(training.some(r=>r.module===i && r.keys.split(' ').includes('E')),'Missing manual panel '+(i+1))
    const first=park[0], last=park.at(-1), phases=new Set(park.map(r=>r.phase))
    for(const n of [1,3,4,5]) assert(phases.has(n),'Missing park phase '+n)
    assert.deepEqual([first.fields,first.cabinets,first.containers,first.year,first.month],[1,1,0,0,0])
    assert.deepEqual([last.fields,last.cabinets,last.containers,last.capacity,last.month],[13,2,1,2462,12])
    assert.equal(last.year+1,count('years'))
    assert.equal(last.fields*600,count('panels'))
    assert(park.some(r=>r.fields===11 && r.batch===10 && !r.month),'Missing batch purchase')
    assert(park.some(r=>r.containers===1 && r.view===1),'Missing container close-up')
    assert(park.some(r=>r.fields===13 && r.view===2),'Missing expanded array close-up')
    for(const [i,r] of park.entries()){
        const p=park[i-1]??r
        assert(Object.values(r).every(Number.isFinite) && r.frame===start+i,'Invalid park data at '+i)
        assert(Math.abs(first.points+r.revenue-r.spent-r.points)<.01 && r.points>=0,'Points at '+r.frame)
        assert(r.stored>=0 && r.stored<=r.capacity && r.sold<=r.generated+.001,'Energy at '+r.frame)
        assert.equal(r.capacity,215*r.cabinets+2032*r.containers)
        for(const k of ['generated','sold','revenue','spent','fields','cabinets','containers'])
            assert(r[k]>=p[k],k+' decreased at '+r.frame)
        if(r.year!==p.year) {
            assert.deepEqual([p.month,r.month,r.year],[12,0,p.year+1])
            for(const k of ['fields','cabinets','containers','points','generated','sold','stored'])
                assert.equal(r[k],p[k],k+' reset at '+r.frame)
        } else if(r.month!==p.month) {
            assert(r.month>p.month && r.generated>p.generated && r.sold>p.sold && r.revenue>p.revenue,'Settlement at '+r.frame)
        }
    }
    const data={source,adapter:log.match(/LogRHI:\s+Name: ([^\r\n]+)/)?.[1],
        frames:total,training:start,years:count('years'),panels:count('panels'),capacityKWh:last.capacity,
        soldKWh:last.sold,points:last.points,peakSampledParkMiB:Math.max(...park.map(r=>r.rssMiB))}
    if(count('saved')) {
        data.images=count('saved')
        assert(existsSync(join(root,'frame-000000.jpg')),'First capture missing')
        if(data.images===total) assert(existsSync(join(root,'frame-'+String(total-1).padStart(6,'0')+'.jpg')),'Last capture missing')
    } else {
        const rows=csv('timings')
        assert.equal(rows.length,total)
        assert(rows.every((r,i)=>r.frame===i),'Missing frame timings')
        const sample=test=>frameStats(park.filter(test).map(r=>rows[r.frame]))
        data.timing={all:frameStats(rows),training:frameStats(rows.slice(0,start)),park:frameStats(rows.slice(start)),
            firstField:sample(r=>r.fields===1),thirteenFields:sample(r=>r.fields===13 && r.phase===4),
            equipment:sample(r=>r.view===1 && r.phase!==5),array:sample(r=>r.view===2 && r.phase!==5),
            annualResults:sample(r=>r.phase===5)}
    }
    return data
}

assert(process.argv.length>2,'Pass a UE log or the tour output directory')
console.log(JSON.stringify(process.argv.slice(2).map(readTour),null,2))
