// Exercise downloaded three-way comparison with the actual visible weather/time controls.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const file=path.resolve(process.argv[2]),folder=path.resolve(process.argv[3])
fs.mkdirSync(folder,{recursive:true})
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 const {wetHour}=await import('../src/lab-precip-record.js')
 try{
 for(const [w,h] of [[1440,900],[390,844]]){
  const c=await b.newContext({locale:'de-DE',viewport:{width:w,height:h},offline:true,hasTouch:w<500,isMobile:w<500})
  const p=await c.newPage(),error=[],external=[]
  p.setDefaultTimeout(15500)
  p.on('pageerror',err=>error.push(err.message))
  p.on('request',req=>{if(/^https?:/.test(req.url()))external.push(req.url())})
  await p.goto(pathToFileURL(file).href+'#labor')
  const q=x=>p.locator('#solar-lab '+x).first(),wait=ms=>p.waitForTimeout(ms)
  const click=key=>q('button[data-act="'+key+'"]').click()
  const select=(key,v)=>q('[data-k="'+key+'"]').selectOption(String(v))
  const tab=i=>w<500?select('sectionSmall',i):click('tab:'+i)
  const shot=async label=>{await wait(660);await p.screenshot({path:path.join(folder,w+'-'+label+'.jpg'),quality:95})}
  const wx=async mode=>{await q('#v-weather-fx').selectOption(mode);await wait(790)}
  const meters=()=>p.locator('#solar-lab .v-cell [data-val]').allTextContents()
  const choose=async kind=>{
   await wx('jump-'+kind)
   assert.equal(await q('#v-weather-fx').inputValue(),'auto')
   const day=+(await q('#v-day').inputValue()),step=+(await q('#v-clock').inputValue())
   assert.equal(step%12,6)
   return {day,step,note:await q('#v-note').innerText(),data:await meters()}
  }
  for(const city of (w<500?['berlin']:['munich','berlin','hamburg'])){
   for(const weather of (w<500?['dwd2024']:['dwd2019','dwd2022','dwd2024'])){
    await tab(2);await select('city',city);await select('weather',weather)
    await tab(0)
    if(!await q('#v-weather-fx').isVisible())await click('spatial')
    await q('[data-cam="house"]').click()
    for(const kind of ['liquid','solid']){
     const f=await choose(kind)
     const obs=wetHour({city,weather},f.day,f.step*5)
     console.log(w,city,weather,kind,f.day,f.step,f.note,f.data[0])
     assert.equal(obs.kind,kind)
     assert.match(f.note,/DWD/)
     assert.equal(f.data.length,27)
     if(weather==='dwd2024')await shot(city+'-'+kind)
     for(const m of kind==='liquid'?['snow','auto']:['rain','clear','auto']){
      await wx(m)
      assert.deepEqual(await meters(),f.data)
     }
    }
   }
  }
  assert.deepEqual(error,[]);assert.deepEqual(external,[])
  console.log('PASS',w)
  await c.close()
 }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
