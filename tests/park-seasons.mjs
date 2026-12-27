import {free,buy,parkPlan,reward,restorePark,config} from '../src/rules.js'
import {playable} from '../src/game-saves.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs'
import {chromium} from 'playwright'
import path from 'node:path'
import {farmCapacity} from '../src/solar-park.js'
import assert from 'node:assert/strict'
const profile=free()
profile.wallet=250
assert.ok(buy(profile,'solarpark'))
const plan=parkPlan(profile)
ensure(plan)
const dev='hms4',offer=quote(plan,dev,{complete:true,net:6,dc:[2,3,4,5]})
offer.checked=true
const receipt=pay({phase:'order',planning:true,plan,offer,dev})
assert.ok(receipt?.cents)
const g={plan,dev,receipt,phase:'check',assemblyVersion:3,loc:0,ac:true,checked:true,tracks:[],bends:[],railReady:[],
 miss:{safety:0,fix:0,wire:0},built:plan.layout.map(({model})=>({model,shade:0})),cables:[1,2,3,4]}
g.result=reward(profile,g)
assert.equal(g.result.score,100)
g.phase='park'
profile.park.config=config(g)
assert.ok(restorePark(profile,g))
assert.ok(playable(g,'park'))
const data={ongoing:{park:g},profile,lastMode:'park',muted:true}

const raw=process.env.SOLAR_RELEASE_FILE?readFileSync(process.env.SOLAR_RELEASE_FILE,'utf8')
 :(await import('../web-trial-20261225/build.mjs?memory')).default
const cpu=process.argv.includes('--cpu')
const dir=path.resolve(process.env.SOLAR_QA_DIR||'tmp/park-seasons',cpu?'cpu':'gpu')
mkdirSync(dir,{recursive:true})
const key='mp.solarwerk.webtrial.20261225.v1'
const browser=await chromium.launch({channel:'chrome',headless:true,
 args:cpu?['--disable-webgl']:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
try{
 for(const [w,h] of [[1366,768],[390,844],[320,640],[844,390]]){
  if(process.argv.slice(2).some(x=>Number(x))&&!process.argv.includes(String(w)))continue
  const touch=w<1000
  const ctx=await browser.newContext({viewport:{width:w,height:h},isMobile:touch,hasTouch:touch,reducedMotion:'reduce'})
  const p=await ctx.newPage(),errors=[],log=[]
  p.setDefaultTimeout(75000)
  const shot=async label=>{await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
    await p.screenshot({path:path.join(dir,w+'-'+label+'.jpg'),quality:86})}
  const hit=async k=>{
   const el=p.locator('[data-do="'+k+'"]:visible:enabled').first()
   await el.scrollIntoViewIfNeeded()
   if(touch)await el.tap()
   else await el.click()
  }
  const read=async()=>p.evaluate(key=>JSON.parse(localStorage.getItem(key)).ongoing.park.farm,key)
  const step=async k=>{
   await hit('park-'+k)
   const f=await read()
   assert.ok(f.generated>=f.sold-1e-6&&f.stored<=farmCapacity(f)+1e-6)
   assert.ok(Math.abs(f.budget+f.spent-f.revenue-1800000)<1e-5)
   log.push({action:k,...f})
   return f
  }
  p.on('pageerror',e=>errors.push(e.message))
  await p.route('**/*',r=>r.request().resourceType()==='document'?r.fulfill({contentType:'text/html; charset=utf-8',body:raw}):r.fulfill({status:204}))
  await p.addInitScript(({key,data})=>{if(localStorage.getItem(key)===null)localStorage.setItem(key,JSON.stringify(data))},{key,data})
  const resume=async()=>{
   await hit('shop')
   await hit('solarpark')
   await p.locator('#parkDesk').waitFor({state:'visible'})
  }
  try{
   await p.goto('https://park.local/',{waitUntil:'domcontentloaded'})
   await resume()
   await shot('start')
   assert.equal((await read()).groups,1)
   await step(2)
   await step(4)
   const large=await step(5)
   assert.equal(large.spent,550000)
   assert.equal(farmCapacity(large),2462)
   assert.equal(large.generated,0)
   await step('view')
   assert.equal((await step(1)).month,1)
   await shot('site')
   assert.equal((await step(3)).health,1)
   await step('batch')
   assert.ok(await p.locator('[data-do="park-2"]').isDisabled())
   let current=await read()
   for(let year=0;year<15 && current.budget<1500000;year++)current=await step(6)
   assert.ok(current.budget>=1500000)
   assert.equal((await step(2)).groups,12)
   await step('batch')
   await step('batch')
   await step('batch')
   current=await step(6)
   const next=await step(2)
   assert.equal(next.groups,13)
   assert.equal(next.sold,current.sold)
   assert.ok(next.revenue>0)
   const last=await step(6)
   await step('tab')
   await shot('balance')
   await step('view')
   await step('fold')
   await shot('overview')
   await step('fold')
   await step('tab')
   const layout=await p.evaluate(()=>({
    viewport:document.documentElement.clientWidth,scroll:document.body.scrollWidth,
    cropped:[...document.querySelectorAll('#parkDesk button')].filter(el=>el.clientWidth&&el.scrollWidth>el.clientWidth+3).map(e=>e.getAttribute('data-do'))
   }))
   assert.ok(layout.scroll<=w+1)
   assert.deepEqual(layout.cropped,[])
   await p.reload({waitUntil:'domcontentloaded'})
   await resume()
   assert.deepEqual(await read(),last)
   assert.deepEqual(errors,[])
   writeFileSync(path.join(dir,w+'-ledger.json'),JSON.stringify(log,null,2))
   console.log('park PASS',w,h,last.years+' years',last.groups*600+' panels',farmCapacity(last)+' kWh',last.revenue.toFixed(2)+' points, restored')
  }catch(e){
   await shot('error').catch(()=>{})
   console.error(w,log.length,errors,(await p.locator('body').innerText()).slice(0,500))
   throw e
  }finally{await ctx.close()}
 }
}finally{await browser.close()}
