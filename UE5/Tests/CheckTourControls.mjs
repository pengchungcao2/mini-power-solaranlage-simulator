// -SolarRun=Free -SolarUpgradeTest -SolarUpgradeKind=Pack -SolarLabTest -SolarControlsTest -SolarTiming
// node UE5/Tests/CheckTourControls.mjs <UE log> [other logs]
import {readFileSync} from 'node:fs'
import assert from 'node:assert/strict'

// Civil dates only. Local time and daylight saving on the QA host do not
// change the simulated hour. The month/year controls clamp the day once.
function nextDay(iso,button){
    const date=new Date(iso+'T00:00:00Z')
    if(button<=4)date.setUTCDate(date.getUTCDate()+[1,3,5,7][button-1])
    else {
        const day=date.getUTCDate()
        date.setUTCDate(1)
        date.setUTCMonth(date.getUTCMonth()+(button===5?1:12))
        const last=new Date(Date.UTC(date.getUTCFullYear(),date.getUTCMonth()+1,0)).getUTCDate()
        date.setUTCDate(Math.min(day,last))
    }
    return date.toISOString().slice(0,10)
}

for(const file of process.argv.slice(2)){
    const log=readFileSync(file==='-'?0:file,'utf8')
    const matches=re=>Array.from(log.matchAll(re),m=>m.slice(1))
    const steps=label=>matches(new RegExp('SolarPointer '+label+' OK at frame (\\d+)','g')).map(([n])=>+n)
    const [[compared,orders,added,lanes,jumped,buttons,reset,archive]=[]]=matches(
        /SolarControlsTest PASS compared=(\d+)\/(\d+) batteries=(\d+)\/(\d+) jumps=(\d+)\/(\d+) originals=(\d) archive=(\d)/g)
    assert.ok(orders && (+orders>0 || +lanes===3),'Missing SolarControlsTest PASS')
    assert.equal(compared,orders)
    assert.equal(added,lanes)
    assert.equal(jumped,buttons)
    assert.equal(matches(/SolarTour PASS mode=Free/g).length,1,'Expected a single complete Free replay')
    assert.doesNotMatch(log,/SolarPointer \S+ FAIL|SolarControlsTest FAIL|SolarTour FAIL/)

    const purchases=matches(/SolarCompare order=(\d+) dueCents=(\d+) balanceCents=(\d+) unchanged=1/g)
    assert.equal(purchases.length,+orders)
    if(+orders){
        const opened=steps('upgrade-compare-open'),closed=steps('upgrade-compare-return')
        const paid=steps('upgrade-paid-once'),installed=steps('upgrade-return-ledgers')
        for(const row of [opened,closed,paid,installed])assert.equal(row.length,+orders)
        const previews=matches(/SolarPreview order=(\d+) dueCents=(\d+) panels=(\d+)\/(\d+) wh=(\d+)\/(\d+) kWh=([\d.]+)\/([\d.]+) euros=([-\d.]+)\/([-\d.]+)/g)
        const twin=steps('upgrade-compare-3d'),chart=steps('upgrade-compare-chart')
        const month=steps('upgrade-compare-month'),back=steps('upgrade-compare-balance')
        for(const row of [previews,twin,chart,month,back])assert.equal(row.length,+orders)
        previews.forEach(([order,price,a,b,wa,wb,pvA,pvB,savedA,savedB],i)=>{
            assert.deepEqual([order,price],purchases[i].slice(0,2))
            assert.ok(+a>0 && +b>=+a && +wa>=0 && +wb>=0)
            assert.ok([pvA,pvB,savedA,savedB].every(x=>Number.isFinite(+x)))
            assert.ok(opened[i]<twin[i] && twin[i]<chart[i] && chart[i]<month[i] &&
                month[i]<back[i] && back[i]<closed[i])
        })
        let balance=+purchases[0][2],spent=0
        purchases.forEach(([order,price,money],i)=>{
            assert.equal(+order,i+1)
            assert.equal(+money,balance)
            assert.ok(opened[i]<closed[i] && closed[i]<paid[i] && paid[i]<installed[i])
            assert.ok(!i || installed[i-1]<opened[i])
            balance-=+price
            spent+=+price
        })
        assert.ok(log.includes('spentCents='+spent+' balanceCents='+balance+' view=0 phase=0'),'Purchase ledger mismatch')
    }
    if(+lanes){
        assert.deepEqual([+lanes,+buttons,+reset,+archive],[3,6,1,1])
        const packs=matches(/SolarLabPack column=(\d+) tower=(\d+) family=(-?\d+) quantity=(\d+) emptyWh=(\d+) wh=(\d+) independent=1/g)
        assert.deepEqual(packs.map(row=>+row[0]),[1,2,3])
        for(const [,tower,,quantity,empty,wh] of packs)assert.ok(+tower>=1 && +quantity>=1 && +wh>+empty)
        const [[origin,hour,elapsed]=[]]=matches(/SolarLabOrigin date=([\d-]+) hour=([\d.]+) elapsed=([\d.]+)/g)
        assert.equal(+elapsed,24)
        const jumps=matches(/SolarLabJump button=(\d) date=([\d-]+) hour=([\d.]+) elapsed=([\d.]+) pv=([\d./]+) saved=([-\d./]+) synced=1/g)
        assert.equal(jumps.length,6)
        let date=origin,prior=[0,0,0]
        for(const [i,[button,iso,h,dt,pv,saved]] of jumps.entries()){
            assert.equal(+button,i+1)
            date=nextDay(date,+button)
            assert.equal(iso,date)
            assert.equal(+dt,+elapsed+(Date.parse(date)-Date.parse(origin))/3600000)
            assert.ok(Math.abs(+hour- +h)<.000001)
            const energy=pv.split('/').map(Number),money=saved.split('/').map(Number)
            assert.ok(energy.length===3 && money.length===3 && money.every(Number.isFinite))
            assert.ok(energy.every((value,j)=>Number.isFinite(value)&&value>=prior[j]))
            prior=energy
        }
        let frame=-1
        for(const label of ['lab-one-day','lab-identical-day','lab-advanced-open','lab-annual-comparison',
            'lab-advanced-close',
            'lab-originals-restored','back-to-system','archive-written','archive-confirm-read',
            'archive-restored']){
            const before=frame
            ;[frame]=steps(label)
            assert.ok(frame>before,'Missing or out of order: '+label)
        }
        // Both assertions inspect the very same restored snapshot (S+256).
        // Require the two ordered log entries and exactly one shared frame.
        assert.deepEqual(steps('archive-retained-equipment'),[frame])
        assert.deepEqual(steps('archive-restored'),[frame])
        assert.ok(log.indexOf('SolarPointer archive-restored OK at frame '+frame)<
                  log.indexOf('SolarPointer archive-retained-equipment OK at frame '+frame))
        console.table(packs.map(([column,tower,family,quantity,emptyWh,wh])=>({column,tower,family,quantity,emptyWh,wh})))
        console.table(jumps.map(([button,date,hour,elapsed,pv,saved])=>({button,date,hour,elapsed,pv,saved})))
    }
    console.log(file,'PASS',{orders:+orders,added:+added,jumped:+jumped,archive:+archive})
}
assert.ok(process.argv.length>=3,'node UE5/Tests/CheckTourControls.mjs <tour.log> [other.log]')
