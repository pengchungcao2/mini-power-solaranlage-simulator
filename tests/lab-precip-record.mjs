import test from 'node:test'
import assert from 'node:assert/strict'
import {wetHour,wetFrame,conditionText} from '../src/lab-precip-record.js'
import manifest from '../research/labor27/precipitation-manifest.json' with {type:'json'}
import {weatherFrame} from '../src/lab-precipitation.js'
test('The three precipitation records per site match DWD manifest and preserve unknown hours',()=>{
 const frame={day:0,minute:0,sun:{light:1}}
 for(const [city,site] of Object.entries(manifest.sites)){
  for(const [weather,target] of Object.entries(site.hours)){
   const p={city,weather},count={}
   for(let h=0;h<8760;h++){
    frame.day=Math.floor(h/24);frame.minute=h%24*60
    const v=wetHour(p,frame.day,frame.minute),visual=wetFrame(p,frame)
    count[v.kind]=(count[v.kind]??0)+1
    assert.deepEqual(v,wetHour(p,frame.day,frame.minute+55))
    if(v.kind==='missing'||v.kind==='dry')assert.equal(visual,null)
    if(v.kind==='liquid')assert.ok(visual.fall>0 && !visual.snow)
    if(v.kind==='mixed'||v.kind==='unknown')assert.ok(!visual.fall&&!visual.snow)
    if(v.kind==='solid'&&frame.day<90)assert.ok(visual.snow>0)
    if(h%24===12)assert.deepEqual(weatherFrame(p,frame,'rain'),{wet:1,snow:0,fall:1})
   }
   assert.deepEqual(count,target)
  }
 }
 assert.equal(conditionText({city:'munich',weather:'normal'},0,0,'auto'),'')
 assert.equal(wetHour({city:'munich',weather:'dwd2024'},89,120).kind,'missing')
 assert.equal(wetHour({city:'__proto__',weather:'dwd2024'},1,600),null)
 assert.equal(wetHour({city:'munich',weather:'constructor'},3,75),null)
})
