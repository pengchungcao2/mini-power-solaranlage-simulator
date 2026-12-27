// Optional wall-clock regression on the same portable file as the full walkthrough.
// Uses only ordinary controls and the read-only saved checkpoint. No fake clock.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path')
module.exports=async({p,state,click,phase,restore,shot,errors,external,warnings})=>{
 const minutes=Number(process.env.SOLAR_RATE||600)
 const target=365*Number(process.env.SOLAR_YEAR)
 const dir=process.env.SOLAR_EVIDENCE||'evidence/'
 const out=path.join(dir,'year.jsonl')
 const tick=()=>Date.now()/1000
 const monitor=a=>click('monitor:'+a),room=a=>click('room:'+a),op=async()=>(await state()).operation
 const checkEnergy=s=>{
   const residual=s.ac+s.grid+start-s.stored-s.feed-s.loss-s.load+s.shortfall
   assert.ok(Math.abs(residual)<.00001,'Balance '+residual)
   assert.ok(Math.abs(s.used+s.grid+s.shortfall-s.load)<.00001)
   assert.ok(s.home.every(f=>Number.isFinite(f.energy)&&f.energy>=0))
   return residual
 }
 const record=r=>{fs.appendFileSync(out,JSON.stringify({time:new Date().toISOString(),...r})+'\n');console.log('year',r.days,r.test,r.delta)}
 await monitor('start');await phase('operation')
 await monitor('play')
 let first=await op()
 assert.ok(first.paused)
 const start=first.stored+first.feed+first.loss+first.load-first.shortfall-first.ac-first.grid
 await monitor('list');await room('focus-tv');await room('clock')
 await p.fill('[data-home="from"]','22:00');await p.fill('[data-home="to"]','07:00')
 await p.selectOption('[data-run="speed"]',String(minutes))
 const base=await op()
 assert.ok(base.home.some(v=>v.id==='tv'&&v.from===1320&&v.to===420&&v.program))
 const when=t=>t.days*1440+t.minute
 const count=t=>Math.floor(t/1440)*540+Math.min(t%1440,420)+Math.max(0,t%1440-1320)
 const tv=s=>s.home.find(a=>a.id==='tv').energy
 const begin=tick(),events=new Map(),reports=[]
 let last=tick(),prev=base,days=0,step=0
 const eventsSeen=s=>{
  for(const entry of s.events)events.set(entry.day+'-'+entry.key,entry)
 }
 // A simulated grid outage can supply only a fraction of the TV load.
 // At all other times its actual meter must match its overnight programme.
 const verifyTV=s=>{
  const scheduled=(count(when(s))-count(when(base)))*80/60000
  const gap=scheduled-(tv(s)-tv(base))
  let disrupted=0
  for(const e of events.values())if(e.key==='outage'){
   const evening=(e.day-1)*1440+22*60
   disrupted+=Math.max(0,Math.min(120,when(s)-evening))*80/60000
  }
  assert.ok(gap>=-1e-6&&gap<=Math.min(disrupted,s.shortfall)+1e-6,'TV overnight '+gap)
 }
 record({test:'start',target,days:base.days,start,minutes})
 await monitor('play')
 while(days<target){
  await p.waitForTimeout(Math.min(3000,Math.max(500,12000000/minutes)))
  assert.deepEqual(errors,[]);assert.deepEqual(external,[]);assert.deepEqual(warnings,[])
  const next=await op(),t=tick()
  assert.ok(next.days>=days&&next.used>=prev.used&&next.grid>=prev.grid&&next.ac>=prev.ac&&next.speed===minutes)
  const residual=checkEnergy(next)
  eventsSeen(next)
  verifyTV(next)
  if(when(next)>when(prev))last=t
  assert.ok(t-last<35,'Clock stopped for over 35 seconds')
  days=next.days
  if(next.fault&&next.fault!=='outage'){
    // Remote faults no longer pause generation. Let grid service return by itself.
    assert.equal(next.paused,false)
    const issue=next.fault
    await monitor('play')
    const before=await op()
    assert.ok(before.paused&&before.fault===issue)
    await monitor('phone')
    assert.equal(await p.locator('[data-do="service:'+issue+'"]').count(),0)
    await monitor('event-check')
    assert.ok((await op()).eventChecked)
    await click('service:'+issue)
    const after=await op()
    assert.ok(!after.fault&&after.paused&&after.resolved===before.resolved+1&&when(after)===when(before))
    if(after.eventOpen)await monitor('closePhone')
    await monitor('play')
    reports.push(issue);record({days,test:'service',issue})
  }else if(days>=step*31){
    const heap=await p.evaluate(()=>performance.memory?.usedJSHeapSize)
    record({test:'sample',days,minutes,elapsed:t-begin,ac:next.ac,used:next.used,grid:next.grid,nightTV:tv(next)-tv(base),delta:residual,heap,view:next.view})
    if(step%6===5&&days<target-5){
     await monitor('play')
     const checkpoint=await op()
     assert.ok(checkpoint.paused)
     await restore();await phase('operation')
     assert.deepEqual(await op(),checkpoint)
     record({days,test:'restore'})
     await monitor('play')
    }
    await monitor(['list','inside','outside'][step%3])
    if(step%6===0)await shot('day'+days)
    ++step
  }
  prev=next
  assert.ok(t-begin<target*1440/minutes*2+125)
 }
 await monitor('play')
 await monitor('outside')
 const end=await op()
 const delta=checkEnergy(end)
 assert.equal(end.paused,true)
 eventsSeen(end)
 verifyTV(end)
 const seen=Array.from(events.values()).filter(e=>e.day<=target)
 const byKind=kind=>seen.filter(e=>e.key===kind).length
 for(const kind of ['wifi','outage','app','api','snow','hail','shade','fog']){
  assert.equal(byKind(kind),target/365,kind)
  if(['wifi','app','api'].includes(kind))assert.equal(reports.filter(k=>k===kind).length,byKind(kind))
 }
 assert.equal(end.resolved,reports.length+byKind('outage'))
 await shot('last')
 await monitor('phone');await shot('events')
 await monitor('closePhone')
 record({test:'PASS',days:end.days,elapsed:tick()-begin,delta,reports,events:end.events,ac:end.ac,used:end.used,grid:end.grid,tv:tv(end)-tv(base)})
 await monitor('exit');await phase('summary')
}
