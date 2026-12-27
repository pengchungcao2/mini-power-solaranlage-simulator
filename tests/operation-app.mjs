import test from 'node:test'
import assert from 'node:assert/strict'
import {backupTarget,backupEstimate,operatingReserve,liveMeter,newOperation,resetOperation} from '../src/operation.js'
import {batteryEfficiency} from '../src/energy.js'
import {readToday,readPeriod,yieldChange} from '../src/operation-today.js'
import {operationApp,backupText} from '../src/operation-app.js'
import {startEvent,reportIncident} from '../src/run-events.js'
import {config,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {operationEconomics} from '../src/economics.js'
import {operationReport} from '../src/operation-report.js'
import {enterHome} from '../src/room-plan.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-7,x+' ≠ '+y)
function house(model='eco5'){
 const plan={...defaultPlan('garden'),count:2,width:9,depth:6,model:'joly',budget:50000}
 ensure(plan)
 const offer=quote(plan,model,{complete:true,net:6,dc:[3,3]})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev:model})
 const g={phase:'operation',plan,receipt,dev:model,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables:[1,2]}
 const c=config(g),s=g.operation=newOperation(c)
 enterHome(s,plan)
 s.autoEvents=false
 return {g,c,s,meter:liveMeter(c,s)}
}
test('daily readings track actual AC output across equipment changes, outages and reloads',()=>{
 const {c,s,meter}=house()
 meter.advance(777)
 const first=readToday(s)
 near(first.ac,s.ac)
 near(first.hours.reduce((a,b)=>a+b),s.ac)
 startEvent(s,'outage')
 const saved=JSON.parse(JSON.stringify(s))
 const resumed=liveMeter({...c,watts:600},saved)
 resumed.advance(51)
 near(readToday(saved).ac,saved.ac)
 near(readToday(saved).used,saved.used)
 assert.equal(saved.fault,'outage')
 resumed.advance(1440-saved.minute)
 assert.equal(readToday(saved).ac,0)
 assert.equal(readPeriod(saved,7).history.at(-1),null)
 near(readPeriod(saved,7).ac,saved.ac)
})
test('legacy saves report partial days, keep gaps, roll over at 30 days and clear only on restart',()=>{
 const {g,c,s}=house()
 Object.assign(s,{days:55,month:11,date:17,minute:735,ac:233,used:112})
 const meter=liveMeter(c,s)
 assert.equal(readToday(s).measured,false)
 meter.advance(60)
 near(readToday(s).ac,s.ac-233)
 assert.equal(readToday(s).from,735)
 assert.equal(readPeriod(s,30).days,1)
 meter.advance(1440-s.minute+4*1440+45)
 const days=readPeriod(s,7)
 assert.equal(days.days,6)
 assert.ok(days.partial&&days.history[0]===null&&days.history[1].from===735)
 near(days.ac,s.ac-233)
 meter.advance(40*1440)
 assert.equal(s.solarHistory.length,30)
 assert.equal(readPeriod(s,30).days,30)
 assert.ok(!readPeriod(s,30).partial)
 assert.ok(resetOperation(g,2028,6,6,510))
 assert.equal(readPeriod(s,30).days,0)
 assert.equal(s.ac,0)
})
test('opening, switching tabs and closing do not resolve faults or alter a saved game',()=>{
 const {g,c,s,meter}=house()
 meter.advance(790)
 startEvent(s,'wifi',false,meter.read().net.pv)
 startEvent(s,'outage')
 const original=structuredClone(g)
 const app=operationApp(()=>''),act=v=>app.action(v,g,c,meter)
 act('app')
 assert.match(app.card(g,c),/Letzter Abruf/)
 act('device');act('mode-direct')
 assert.doesNotMatch(app.card(g,c),/data-solar-reserve|data-solar-annual|data-solar-value="backup"/)
 act('close')
 assert.deepEqual(g,original)
 act('app');act('service')
 assert.equal(act('resolve-wifi'),undefined)
 act('check-wifi')
 assert.equal(act('resolve-outage'),undefined)
 assert.equal(act('resolve-wifi'),'save')
 assert.deepEqual(s.issues,['outage'])
 act('close')
 assert.equal(s.fault,'outage')
})
test('daily and weekly comparisons never treat missing, partial or current days as complete',()=>{
 const {s,meter}=house()
 s.weather='cloudy'
 meter.advance(1440*7)
 const first=s.ac
 s.weather='clear'
 meter.advance(1440*6)
 assert.equal(yieldChange(s,7),null)
 meter.advance(1440)
 const second=s.ac-first
 meter.advance(840)
 const week=yieldChange(s,7)
 near(week.current,second)
 near(week.previous,first)
 near(week.difference,second-first)
 assert.ok(yieldChange(s,1,7).difference>0)
 assert.equal(yieldChange(s,1,s.days),null)
 s.solarHistory[10].from=25
 assert.equal(yieldChange(s,7),null)
 s.solarHistory[13].day=43
 assert.equal(yieldChange(s),null)
})
test('storage-free system has no battery tile or controls',()=>{
 const {g,c,meter}=house('hms')
 const app=operationApp(()=>''),act=v=>app.action(v,g,c,meter)
 act('app')
 assert.doesNotMatch(app.card(g,c),/data-solar-line="bat"|Ladestand/)
 act('device')
 assert.doesNotMatch(app.card(g,c),/data-solar-reserve|Speicherbetrieb|data-solar-annual|data-solar-value="backup"/)
 assert.equal(act('mode-backup'),undefined)
})
test('outage preview releases the backup target and matches a real cut, including conversion losses',()=>{
 const {c,s}=house()
 Object.assign(c,{mode:'backup',backupReserve:.8})
 Object.assign(s,{stored:c.kwh*.3,weather:'clear',minute:780})
 const m=liveMeter(c,s),{net}=m.read()
 assert.ok(net.pv>0&&net.demand>0)
 const original=structuredClone(s)
 const preview=backupEstimate(c,s.stored,net.demand)
 near(preview.runtime,c.kwh*.2*1000*batteryEfficiency/net.demand)
 near(preview.runtime,backupEstimate({...c,backupReserve:.9},s.stored,net.demand).runtime)
 assert.deepEqual(s,original)
 startEvent(s,'outage')
 near(m.read().runtime,preview.runtime)
 assert.equal(backupText(m.read()),backupText(preview))
 assert.match(backupText(preview),/^\d+ h \d\d min$/)
})
test('outage estimates distinguish idle, paused, power-limited, protected and unknown battery states',()=>{
 const {c}=house()
 const read=(load,stored=c.kwh,changes={})=>backupText(backupEstimate({...c,...changes},stored,load))
 assert.equal(read(0),'Keine Last')
 assert.equal(read(50,c.kwh,{mode:'direct'}),'Speicher pausiert')
 assert.match(read(c.watts+1),/Last zu hoch/)
 assert.match(read(600,c.kwh,{batteryLimitW:599}),/Last zu hoch/)
 assert.match(read(600,c.kwh,{batteryLimitW:600}),/ h /)
 assert.match(read(100,c.kwh*c.reserve),/Schutzgrenze/)
 assert.match(read(100,c.kwh*.3,{reserve:.5}),/Schutzgrenze/)
 assert.equal(read(100,c.kwh*c.reserve+.0001),'< 1 min')
 assert.equal(read(100,NaN),'–')
 assert.equal(backupText({runtime:3+5/60}),'3 h 05 min')
})
test('backup target controls the forecast and PDF, preserving actual energy and emergency discharge floor',()=>{
 const {g,c,s,meter}=house()
 const app=operationApp(()=>''),act=v=>app.action(v,g,{...c,...g.settings},meter)
 act('app');act('device');act('mode-backup')
 assert.match(app.card(g,{...c,...g.settings}),/Geschätzte Jahresersparnis/)
 assert.equal(backupTarget(c),.8)
 const before=operationEconomics(g).projection
 assert.equal(before.reserve,.8)
 assert.equal(act('reserve-91'),undefined)
 assert.equal(act('reserve-9'),undefined)
 assert.equal(act('reserve-37'),'settings')
 const cfg={...c,...g.settings},after=operationEconomics(g).projection
 assert.equal(after.reserve,.37)
 assert.ok(after.annual>before.annual)
 assert.equal(s.stored,c.kwh*c.reserve)
 assert.equal(operatingReserve({...cfg,reserve:.41}),.41)
 const pdf=new TextDecoder().decode(operationReport(g))
 assert.ok(pdf.includes('37,0 % Reserve'))
 const m=liveMeter(cfg,s)
 m.advance(1440*365)
 near(after.annual,s.used*c.rate)
 near(after.ac,s.ac)
 s.stored=c.kwh*.30
 assert.equal(m.read().net.discharge,0)
 startEvent(s,'outage')
 assert.ok(m.read().net.discharge>0)
 reportIncident(s,'outage')
 assert.equal(m.read().net.discharge,0)
})
