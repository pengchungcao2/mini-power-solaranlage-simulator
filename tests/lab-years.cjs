// Real browser clock. Uses the public controls without injecting dates or accelerating timers.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const target=path.resolve(process.argv[2]),store=target.replace(/\.html$/i,'.jsonl')
const rate=Number(process.argv[3]||36000)
const record=x=>{ console.log(x);fs.appendFileSync(store,JSON.stringify({time:new Date().toISOString(),...x})+'\n') }
;(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl','--disable-dev-shm-usage']})
 try{
  const c=await browser.newContext({locale:'de-DE',offline:true,viewport:{width:1366,height:768}})
  const p=await c.newPage(),error=[],external=[]
  p.setDefaultTimeout(7500)
  p.on('pageerror',err=>error.push(err.message))
  p.on('request',req=>{if(/^https?:/.test(req.url()))external.push(req.url())})
  await p.goto(pathToFileURL(target).href+'#labor')
  const lab=p.locator('#solar-lab')
  const click=k=>lab.locator('[data-act="'+k+'"]').first().click()
  const tab=i=>click('tab:'+i)
  const choose=(k,v)=>lab.locator('[data-k="'+k+'"]').selectOption(String(v))
  const snap=()=>p.evaluate(()=>({
   state:document.querySelector('#solar-lab [data-act="play"]').textContent,
   month:Number(document.querySelector('[data-k="month"]').value),
   day:Number(document.querySelector('[data-k="day"]').value),
   step:Number(document.querySelector('#l-slider').value),
   values:[...document.querySelectorAll('#l-live td')].map(e=>e.textContent),
   mem:performance.memory?.usedJSHeapSize,
   dom:document.getElementsByTagName('*').length
  }))
  const bench=async(city,weather,profile)=>{
   await tab(2);await choose('city',city);await choose('weather',weather)
   await tab(3);await choose('profile',profile)
   await tab(0)
   const download=p.waitForEvent('download');await click('csv')
   const csv=fs.readFileSync(await (await download).path(),'utf8')
   const yearly=csv.split(/\r?\n/).filter(l=>l.startsWith('"Jahr";')).map(l=>l.split(';').map(v=>Number(v.replace(',','.'))))
   assert.equal(yearly.length,4)
   for(const a of yearly)assert.ok(Math.abs(a[5]-({ops2016:2713.371,ops2017:2798.230,ops2018:2153.384})[profile])<1e-4)
   await tab(4);await choose('month',0);await choose('day',0);await choose('tempo',rate)
   await p.locator('#l-slider').press('Home')
   const initial=await snap()
   assert.equal(initial.step+initial.day,0)
   await click('play')
   const t0=Date.now(),expected=365*86400/rate
   record({city,weather,profile,expected,eur:yearly.map(a=>a[20]),load:yearly[0][5],initial})
   let last=-1,iteration=0,peak=0
   while(true){
    await p.waitForTimeout(2770)
    const s=await snap(),t=(Date.now()-t0)/1000,now=s.day*288+s.step
    assert.deepEqual(error,[])
    assert.deepEqual(external,[])
    assert.ok(now>last,'Clock did not advance at '+s.day+' '+s.step)
    assert.equal(s.values.length,32)
    assert.ok(s.values.every(v=>Number.isFinite(Number(v.replaceAll('.','').replace(',','.')))),'display is not numeric')
    assert.ok(s.values.slice(0,4).every(v=>v===s.values[0]))
    assert.ok(t<expected*1.35)
    assert.ok(s.dom<2000)
    peak=Math.max(peak,s.mem||0)
    if(s.state!=='Pause'){
      assert.equal(now,365*288-1)
      assert.ok(t>=expected*.994)
      const cursor=await p.evaluate(()=>JSON.parse(localStorage.getItem('mp.solarwerk.test.1.auto')).cursor)
      assert.equal(cursor.day,364);assert.equal(cursor.step,287)
      record({city,weather,t,peak,done:true,iteration,final:s})
      break
    }
    if(iteration%20===0)record({city,weather,day:s.day,step:s.step,t,peak,mem:s.mem,dom:s.dom})
    iteration++;last=now
   }
  }
  await click('clone:0')
  await choose('rig.bat','sf2400pro')
  for(const [i,city] of ['munich','berlin','hamburg'].entries()){
   for(const [j,year] of [2019,2022,2024].entries())await bench(city,'dwd'+year,'ops'+(2016+(j+i)%3))
  }
  record({success:true,rate,years:9})
 }finally{await browser.close()}
})().catch(err=>{record({error:err.message});console.error(err);process.exit(1)})