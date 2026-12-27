import test from 'node:test'
import assert from 'node:assert/strict'
import {liveMeter,newOperation,resetOperation} from '../src/operation.js'
import {eventAction,eventControls,startEvent} from '../src/run-events.js'

const cfg={city:'munich',tilt:30,azimuth:0,weather:'clear',watts:800,
 panels:[{wp:500},{wp:500}],mode:'auto',kwh:2.688,reserve:.1,demand:2400}
const ui=(s,value)=>eventAction(s,'monitor',value)
const buttons=(action,title)=>'<button data-do="'+action+'">'+title+'</button>'
const html=s=>eventControls(s,buttons)
const copy=s=>JSON.parse(JSON.stringify(s))

test('App, Wi-Fi and API symptoms persist without changing the local power balance',()=>{
 const ref={...newOperation(cfg),minute:500},s=copy(ref)
 const m=liveMeter(cfg,s),clean=liveMeter(cfg,ref)
 assert.equal(s.autoEvents,true)
 assert.match(html(s),/Auto an/)
 assert.ok(ui(s,'phone'))
 for(const key of ['app','wifi','api']){
  assert.ok(ui(s,'event-'+key))
  assert.ok(!eventAction(s,'service',key))
  assert.ok(ui(s,'event-check'))
  assert.match(html(s),new RegExp('service:'+key))
  m.advance(90);clean.advance(90)
  assert.deepEqual(m.read().net,clean.read().net)
  assert.ok(m.read().net.pv>0)
 }
 assert.match(html(s),/429/)
 assert.deepEqual(s.issues,['app','wifi','api'])
 assert.deepEqual([s.eventOpen,s.phone,s.paused],[true,false,false])
 assert.ok(ui(s,'closePhone'))
 m.advance(24*60);clean.advance(24*60)
 for(const field of ['ac','used','stored','grid','feed','loss','load','shortfall','charged','discharged','minute','days'])assert.equal(s[field],ref[field],field)
 assert.equal(s.issues.length,3)
 const resumed=copy(s)
 liveMeter(cfg,resumed)
 assert.ok(ui(resumed,'phone'))
 assert.equal(eventAction(resumed,'service','wifi'),false)
 assert.ok(eventAction(resumed,'service','api'))
 assert.deepEqual(resumed.issues,['app','wifi'])
 assert.ok(resumed.eventOpen)
 assert.ok(ui(resumed,'restore-events'))
 assert.deepEqual([resumed.fault,resumed.resolved,resumed.issues],[null,3,[]])
 assert.ok(!ui(resumed,'event-unknown'))
})

test('Automatic outage lasts six hours without displacing other issues or changing a pause',()=>{
 const s={...newOperation(cfg),days:89,minute:1079}
 const m=liveMeter(cfg,s)
 startEvent(s,'wifi')
 m.advance(1)
 assert.equal(s.fault,'outage')
 const grid=s.grid
 m.advance(359)
 assert.equal(s.grid,grid)
 const resumed=copy(s),m2=liveMeter(cfg,resumed)
 m2.advance(1)
 assert.equal(resumed.fault,'wifi')
 assert.equal(resumed.resolved,1)
 assert.equal(resumed.outageEnd,undefined)
 ui(resumed,'phone')
 ui(resumed,'event-outage')
 m2.advance(721)
 assert.equal(resumed.fault,'outage')
 resumed.paused=true
 ui(resumed,'event-check')
 assert.ok(eventAction(resumed,'service','outage'))
 assert.ok(resumed.paused)
 assert.equal(resumed.fault,'wifi')
})

test('Automatic mode can be disabled independently, persists on reload and survives a meter reset',()=>{
 const s={...newOperation(cfg),days:42,minute:719}
 ui(s,'phone')
 ui(s,'auto-events')
 const saved=copy(s)
 const m=liveMeter(cfg,saved)
 m.advance(1)
 assert.ok(!saved.autoEvents)
 assert.equal(saved.events.length,0)
 assert.ok(ui(saved,'event-api'))
 ui(saved,'auto-events')
 assert.equal(saved.fault,'api')
 saved.days=118;saved.minute=599
 m.advance(1)
 assert.deepEqual(saved.issues,['api','app'])
 ui(saved,'auto-events')
 assert.ok(resetOperation({operation:saved},2027,1,1,0))
 assert.equal(saved.autoEvents,false)
 assert.deepEqual([saved.issues,saved.events,saved.fault,saved.eventOpen],[[],[],null,false])
})

test('Legacy service screens migrate to the inline panel without keeping the clock locked',()=>{
 const s={...newOperation(cfg),fault:'wifi',paused:true,phone:true}
 for(const key of ['issues','autoEvents','eventFocus','eventOpen','eventChecked'])delete s[key]
 liveMeter(cfg,s).advance(13)
 assert.deepEqual([s.minute,s.eventOpen,s.phone,s.autoEvents,s.fault],[13,true,false,true,'wifi'])
 assert.match(html(s),/WLAN unterbrochen/)
 assert.doesNotMatch(html(s),/class="dispatch/)
})

test('Last remote reading is an actual sample and stays fixed while local production changes',()=>{
 const s={...newOperation(cfg),days:42,minute:719}
 const m=liveMeter(cfg,s),prior=s.ac
 m.advance(1)
 ui(s,'phone')
 const atNoon=Math.round((s.ac-prior)*60000)
 const stamp='Tag 43 · 11:59 · '+atNoon+' W'
 assert.ok(html(s).includes(stamp))
 m.advance(660)
 assert.notEqual(Math.round(m.read().net.pv),atNoon)
 assert.ok(html(copy(s)).includes(stamp))
 ui(s,'event-check')
 eventAction(s,'service','wifi')
 assert.ok(!html(s).includes(stamp))
})
