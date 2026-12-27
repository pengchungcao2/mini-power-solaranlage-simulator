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
  // Read-only study. Reconfigure all three illustrations via public controls, with no simulator API.
  const numbers=async (k,v)=>{
   const el=lab.locator('[data-k="'+k+'"]')
   const group=el.locator('xpath=ancestor::details[1]')
   if(await group.count()&&!(await group.evaluate(d=>d.open)))await group.locator('summary').first().click()
   await el.fill(String(v));await el.blur()
  }
  const projects=[
   [2,2,38,800,'hms8002wb',['sb3pro','sb4pro','sf2400acplus']],
   [4,4,38,1600,'hms16004wb',['streamac5000','hb4020ac','sf2400ac']],
   [40,4,380,20000,'hit20lg3s',['lb6dg3','lb15dg3','lb16dg3']]
  ]
  const readCards=()=>lab.locator('.b-view').evaluateAll(cols=>cols.map(el=>({
    label:el.querySelector('h3').innerText,id:el.querySelector('.b-hero').dataset.model,
    inv:el.querySelector('.b-inv')?.title||'',sum:el.querySelector('strong')?.innerText||'',
    charge:el.querySelector('.b-soc').textContent,flow:el.dataset.flow,
    route:el.querySelector('.b-stage').dataset.route
   })))
  const buttons=async q=>lab.locator(q).first().click()
  const reload=async()=>{
   const before=await readCards();await p.reload();await p.locator('[data-do=labor]').first().click();await lab.locator('#b-t').waitFor()
   assert.deepEqual(await readCards(),before)
  }
  const saveShot=async name=>p.screenshot({path:target.replace(/\.html$/i,'-'+name+'.jpg'),quality:88})
  for(const [i,[count,strings,voltage,limit,inverter,models]] of projects.entries()){
   if(i){await choose('sectionTab','6');await click('new')}
   await tab(2)
   for(const [k,v] of Object.entries({count,strings,voltage,limit}))await numbers(k,v)
   await tab(0)
   for(const [j,id] of models.entries()){
    await click('edit:'+j)
    await choose('rig.inv',inverter)
    await tab(0)
    await buttons('.b-hero[data-change="'+j+'"]')
    await lab.locator('#b-find').fill(id)
    await buttons('[data-pick="'+id+'"]')
   }
   await buttons('#b-pv')
   const cards=await readCards()
   assert.deepEqual(cards.map(x=>x.id).slice(0,3),models)
   assert.equal(new Set(cards.map(x=>x.inv)).size,1)
   assert.equal(cards[3].route,'pv')
   assert.ok(cards.every(x=>x.sum!==''))
   assert.equal(await lab.locator('.b-vs').count(),4)
   const draft=await p.evaluate(()=>JSON.parse(localStorage.getItem('mp.solarwerk.test.1.auto')))
   assert.equal(draft.panels.length,count);assert.equal(draft.strings,strings)
   assert.equal(draft.voltage,voltage);assert.equal(draft.limit,limit)
   assert.ok(draft.rigs.every(r=>r.inv===inverter))
   await reload()
   record({panels:count,strings,voltage,limit,inverter,models,preview:cards})
   await saveShot('start-'+count)
   if(process.argv[4]==='smoke')continue
   for(const [j,year] of [2019,2022,2024].entries()){
    const city=['munich','berlin','hamburg'][(j+i)%3]
    await bench(city,'dwd'+year,'ops'+(2016+(j+2*i)%3))
    await tab(0)
    assert.equal(await lab.locator('#b-t').innerText(),'23:55')
    await saveShot('finish-'+count+'-'+year)
    await reload()
    assert.equal(await lab.locator('#b-t').innerText(),'23:55')
    const after=await readCards()
    assert.deepEqual(after.map(x=>x.id).slice(0,3),models)
    assert.ok(after.every(x=>x.sum!==''))
   }
  }
  if(process.argv[4]==='smoke'){record({ready:true,projects:projects.length});return}
  record({success:true,rate,years:9})
 }finally{await browser.close()}
})().catch(err=>{record({error:err.message});console.error(err);process.exit(1)})