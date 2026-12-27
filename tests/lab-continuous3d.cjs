// Endurance test with the actual renderer, public controls and unmodified timers.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const file=path.resolve(process.argv[2]),folder=path.resolve(process.argv[3]),rate=+process.argv[4]||10800
const opts=process.argv.slice(5),smoke=opts.includes('smoke'),garage=opts.includes('garage')
const paired=opts.includes('paired')
const examples=paired?['Anker-Dock','EcoFlow-Gateway'].map(name=>{
 const doc=fs.readFileSync(path.join(path.dirname(file),'Beispiele',name+'.html'),'utf8')
 return JSON.parse(Buffer.from(doc.match(/#labor=([\w+/=-]+)/)[1],'base64').toString('utf8'))
}):[]
const json=opts.find(x=>x.endsWith('.json'))
const original=json?JSON.parse(fs.readFileSync(json,'utf8')):null
fs.mkdirSync(folder,{recursive:true})
const record=v=>{fs.appendFileSync(path.join(folder,'run.jsonl'),JSON.stringify({time:new Date().toISOString(),...v})+'\n');if(v.done||v.result||v.error||v.start)console.log(JSON.stringify(v).slice(0,218))}
const years=[2019,2022,2024],cities=['munich','berlin','hamburg']
const schemes=[
 ['balcony',2,2,38,800,'hms8002wb',['sb3pro','sb4pro','sf2400acplus']],
 ['flat',4,4,38,1600,'hms16004wb',['streamac5000','hb4020ac','sf2400ac']],
 ['pitch',40,4,380,20000,'hit20lg3s',['lb6dg3','lb15dg3','lb16dg3']]
]
const number=t=>Number(t.replaceAll('.','').replace(',','.').replace(/[^0-9.\-]/g,''))
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 const q=await b.newContext({locale:'de-DE',viewport:{width:1366,height:768},offline:true})
 const p=await q.newPage(),error=[],external=[]
 p.setDefaultTimeout(18000)
 p.on('pageerror',err=>error.push(err.message))
 p.on('request',req=>{if(/^https?:/.test(req.url()))external.push(req.url())})
 const lab=p.locator('#solar-lab'),wait=ms=>p.waitForTimeout(ms)
 const click=k=>lab.locator(k).first().click(),act=k=>click('[data-act="'+k+'"]')
 const ready=async()=>p.waitForFunction(()=>document.querySelectorAll('.v-cell [data-val="load"]').length===3&&document.querySelector('.v-cell [data-val="load"]')?.textContent.endsWith(' W'))
 const capture=async name=>p.screenshot({path:path.join(folder,name+'.jpg'),quality:90})
 const draft=async()=>p.evaluate(()=>JSON.parse(localStorage.getItem('mp.solarwerk.test.1.auto')))
 const state=()=>p.evaluate(()=>({
  active:document.querySelector('#v-play')?.textContent,
  day:+document.querySelector('#v-day')?.value,step:+document.querySelector('#v-clock')?.value,
  mem:performance.memory?.usedJSHeapSize,dom:document.querySelectorAll('*').length,
  canvases:document.querySelectorAll('.v-image').length,
  cars:[...document.querySelectorAll('[data-val="garage"]')].map(el=>el.textContent),
  cells:[...document.querySelectorAll('.v-cell')].map(a=>[...a.querySelectorAll('[data-val]:not([data-val="garage"])')].map(b=>b.textContent)),
  annual:[...document.querySelectorAll('[data-ytd]')].map(a=>a.textContent)
 }))
 try{
  let completed=0
  const startAt=Number(opts.find(x=>x.startsWith('from='))?.slice(5)||0)
  assert.ok(Number.isInteger(startAt)&&startAt>=0&&startAt<(paired?18:9))
  const stopAt=Number(opts.find(x=>x.startsWith('until='))?.slice(6)||(paired?18:9))
  assert.ok(Number.isInteger(stopAt)&&stopAt>startAt&&stopAt<=(paired?18:9))
  for(let turn=startAt;turn<stopAt;turn++){
   const run=paired?Math.floor(turn/2):turn,j=run%3,k=Math.floor(run/3)
   const pair=paired?structuredClone(examples[turn%2]):null
   if(smoke&&(paired?turn>=startAt+2:k))break
   const [site,count,strings,voltage,limit,inv,devices]=schemes[paired?0:j]
   const weather='dwd'+years[k],city=cities[(j+k)%3],profile='ops'+(2016+(k+j*2)%3)
   const start=paired?pair:j===0&&original?.panels?.length===2?structuredClone(original):{version:'solar-lab/1',name:site+' · '+count,site,panels:Array.from({length:count},()=>({wp:500})),tilt:site==='flat'?17:32,home:original?.home||[]}
   Object.assign(start,{city,weather,profile,addHome:false,incident:['snow','heat','shade','outage','none','wifi'][turn%6],standby:4,tariff:.065,limit,strings,voltage,
    cursor:{day:0,step:0,tempo:rate,live:true},rigs:devices.map((bat,i)=>({inv,bat,...(count<40?{route:'ac'}:{}),...(i===1?{study:{reserve:20,panels:[{index:0,shade:.24}]}}:i===2?{study:{azimuth:37}}:{})}))})
   if(paired){
    delete start.rigs
    start.incident=['snow','heat','shade','outage','none','wifi'][run%6]
    start.strings=examples[turn%2].strings
    start.voltage=examples[turn%2].voltage
   }
   if(garage)start.ev={...(paired?pair:original)?.ev,enabled:true,mode:['reserve','solar','fixed','cheap'][run%4],phases:j===2?3:1,limit:j===2?11000:3680,km:30+10*j,cheapRate:.212}
   else delete start.ev
   const data=Buffer.from(JSON.stringify(start)).toString('base64')
   await p.goto('about:blank')
   await p.goto(pathToFileURL(file).href+'#labor='+data)
   await ready()
   const config=await draft()
   assert.equal(config.panels.length,count)
   if(paired){
    assert.equal(config.rigs[0].installed,true)
    assert.equal(config.rigs[0].capacity,turn%2?15.072:10.4)
    assert.ok(config.rigs.slice(1).every(r=>!r.installed))
    assert.equal(config.spatial.rig.hub,turn%2?'gateway':'dock')
    assert.deepEqual(config.spatial.rig.hosts,[0,1])
    await act('linkTest')
    const report=lab.locator('.l-link-report')
    await report.waitFor()
    const info=await report.innerText()
    assert.match(info,/Kapazität/)
    if(info.includes('Ein Kostenvergleich wäre nicht aussagekräftig.')){
     // Solar-only charging can leave different journeys unserved. Do not rank
     // unequal service by cost, even if both cars end the year at zero.
     assert.doesNotMatch(info,/Amortisation|Rechnerischer Ausgleich|weniger Stromkosten|mehr Stromkosten/)
     assert.match(info,/Fahrstrecke oder Ladestand/)
     assert.match(info,/Rest im Auto/)
    }else assert.match(info,/Zweites Gerät mit/)
    assert.doesNotMatch(info,/NaN|undefined|Infinity|-0,00 kWh/)
    assert.match(info,/Standby gesamt/)
    record({turn,hub:config.spatial.rig.hub,capacity:config.rigs[0].capacity,city,weather,profile,charge:config.ev.mode,report:info})
    await act('linkTest')
    await ready()
   }else assert.deepEqual(config.rigs.map(r=>r.bat),devices)
   const job=p.waitForEvent('download')
   await act('csv')
   const csv=fs.readFileSync(await (await job).path(),'utf8')
   const annual=csv.split(/\r?\n/).filter(s=>s.startsWith('"Jahr";')).map(s=>s.split(';').map(a=>Number(a.replace(',','.'))))
   assert.equal(annual.length,3)
   assert.ok(annual.every(r=>Math.abs(r[5]-(garage?r[23]:0)-({ops2016:2713.371,ops2017:2798.230,ops2018:2153.384})[profile])<1e-4))
   if(garage)for(const r of annual){
    assert.equal(r.length,34)
    assert.ok(Math.abs(r[24]+r[25]-r[23])<.00002)
    assert.ok(Math.abs(r[29]+r[23]-r[26]-r[27]-r[30])<.00004)
    assert.ok(Math.abs((r[7]-r[25])*config.rate+r[31]-r[12]*config.tariff-r[22])<.00003)
    assert.ok(r[32]>0)
    if(start.ev.mode==='solar')assert.equal(r[25],0)
   }
   const first=await state()
   assert.equal(first.step+first.day,0)
   assert.ok(first.annual.every(x=>Number.isFinite(number(x))))
   const expected=365*86400/rate
   await click('#v-play')
   const t0=Date.now()
   record({start:true,turn,site:start.site,city,weather,profile,count,expected,rate,euros:annual.map(a=>a[20])})
   let last=-1,iteration=0,peak=0,seen=-1,divergence=0
   while(true){
    await wait(smoke?1511:4600)
    const s=await state(),t=(Date.now()-t0)/1000,now=s.day*288+s.step
    assert.deepEqual(error,[])
    assert.deepEqual(external,[])
    assert.ok(now>last,'Clock did not advance at '+s.day+' '+s.step)
    assert.equal(s.canvases,1)
    assert.ok(s.dom<2400)
    assert.equal(s.cells.length,3)
    if(garage)assert.ok(s.cars.length===3&&s.cars.every(a=>a.includes('%')&&!/NaN|undefined|Infinity/.test(a)),JSON.stringify(s.cars))
    assert.equal(s.annual.length,18)
    assert.ok(s.cells.every(arr=>arr.length===9&&arr.every(v=>v&&!/NaN|undefined|Infinity/.test(v))))
    if(garage){
     // The wallbox reacts to each setup's surplus. Remove its displayed AC draw
     // before comparing the same household. Both figures round to whole watts.
     const home=s.cells.map((v,i)=>number(v[1])-number(s.cars[i].split(' · ')[2]))
     assert.ok(Math.max(...home)-Math.min(...home)<=1,JSON.stringify({turn,home,loads:s.cells.map(v=>v[1]),ev:s.cars}))
     if(!s.cells.every(v=>v[1]===s.cells[0][1])&&!divergence++)record({turn,day:s.day,step:s.step,home,loads:s.cells.map(v=>v[1]),ev:s.cars})
    }else assert.ok(s.cells.every(v=>v[1]===s.cells[0][1]))
    assert.ok(t<expected*1.12)
    peak=Math.max(peak,s.mem||0)
    let view=Math.floor(s.day/73)
    if(smoke)view=1
    if(view!==seen&&(smoke||s.step>=130&&s.step<=165)){
     const id=garage&&view===1?'garage':['installation','panels','battery','home','house'][view]
     await click('[data-cam="'+id+'"]')
     await wait(311)
     await capture('case-'+turn+'-'+id)
     seen=view
    }
    if(!smoke&&s.active!=='Ⅱ'){
     assert.equal(now,105119)
     assert.ok(t>=expected*.992)
     for(const [i,row] of annual.entries()){
      const values=[row[6]-row[16],row[8]+row[10],row[5],row[7],row[12],garage?row[22]:row[7]*config.rate-row[12]*config.tariff]
      values.forEach((v,key)=>assert.ok(Math.abs(v-number(s.annual[key*3+i]))<.00502,key+' '+s.annual[key*3+i]+' '+v))
      assert.ok(Math.abs(row[20]-number(s.cells[i][6]))<.00502)
     }
     const saved=await draft()
     assert.equal(saved.cursor.day,364);assert.equal(saved.cursor.step,287)
     record({turn,city,weather,t,peak,done:true,iteration,divergence,annual:s.annual,euros:s.cells.map(a=>a[6])})
     await act('exit');await p.goto('about:blank');await p.goto(pathToFileURL(file).href+'#labor')
     await ready()
     if(paired){
      const imported=await draft()
      assert.equal(imported.rigs[0].installed,true)
      assert.deepEqual(imported.spatial.rig,config.spatial.rig)
     }
     assert.deepEqual((await state()).annual,s.annual)
     completed++;break
    }
    if(smoke){
     await click('#v-play')
     record({done:true,city,weather,count,smoke:true,now});completed++;break
    }
    if(iteration%40===0)record({turn,city,weather,day:s.day,step:s.step,t,peak,mem:s.mem,dom:s.dom})
    iteration++;last=now
   }
  }
  record({result:'PASS',completed,rate,smoke})
 }finally{await b.close()}
})().catch(err=>{record({error:err.message});console.error(err);process.exit(1)})