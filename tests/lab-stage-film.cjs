// Capture the offline Windows handoff without changing the app or its time.
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const file=path.resolve(process.argv[2]),folder=path.resolve(process.argv[3])
fs.mkdirSync(folder)
const now=()=>performance.now()
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 const ctx=await b.newContext({locale:'de-DE',offline:true,viewport:{width:1440,height:810}})
 const p=await ctx.newPage(),error=[],external=[]
 p.setDefaultTimeout(7500)
 p.on('pageerror',err=>error.push(err.message))
 p.on('request',req=>{if(/^https?:/.test(req.url()))external.push(req.url())})
 const lab=p.locator('#solar-lab'),wait=t=>p.waitForTimeout(t)
 const act=async k=>lab.locator('button[data-act="'+k+'"]').first().click()
 const field=k=>lab.locator('[data-k="'+k+'"]')
 const select=(k,v)=>field(k).selectOption(v)
 const tab=i=>i<5?act('tab:'+i):select('sectionTab',String(i))
 const stamp=[],marks={}
 let stop=false,task
 const mark=name=>{marks[name]=[now()-stamp[0],stamp.length];console.log(name,marks[name])}
 try{
  await p.goto(pathToFileURL(file).href,{waitUntil:'commit'})
  await p.locator('#solar-lab[open] h2').first().waitFor()
  await lab.locator('.l-answer').first().waitFor()
  task=(async()=>{
   while(!stop){
    const t=now()
    const frame=await p.screenshot({type:'jpeg',quality:94})
    fs.writeFileSync(path.join(folder,'f'+stamp.length+'.jpg'),frame)
    stamp.push(now())
    if(now()-t<65)await wait(65-now()+t)
   }
  })()
  const q=x=>lab.locator(x).first()
  const touch=async (x,ms=550)=>{const a=q(x);await a.hover();await wait(ms);await a.click()}
  const status=async()=>lab.locator('.v-cell').evaluateAll(cards=>cards.map(o=>[o.querySelector('.b-change').innerText,o.querySelector('strong')?.innerText,o.querySelector('[data-val=pv]')?.innerText]))
  const cam=async v=>{mark(v);await touch('[data-cam="'+v+'"]',390);await wait(1280)}
  const ready=async()=>{await p.waitForFunction(()=>document.querySelector('.v-cell [data-val="load"]')?.textContent.endsWith(' W'));await wait(500)}
  const play=async (rate,length)=>{
    await q('#v-rate').selectOption(String(rate))
    await touch('#v-play',330);await wait(length);await touch('#v-play',130)
  }
  const orbit=async(dx,dy)=>{
    const rect=await q('[data-slot="1"] .v-field').boundingBox()
    const x=rect.x+rect.width/2,y=rect.y+rect.height/2
    await p.mouse.move(x,y);await p.mouse.down()
    for(let i=1;i<=26;i++){await p.mouse.move(x+dx*i/26,y+dy*i/26);await wait(47)}
    await p.mouse.up()
  }
  await wait(2780)
  if(process.argv.includes('observations')){
   mark('Standort');await tab(2);await wait(850)
   await select('city','munich');await select('weather','dwd2024');await wait(1780)
   await tab(0);await wait(850)
  }
  mark('3D');await touch('[data-act="spatial"]')
  await ready();await wait(2000)
  const proof=[await status()]
  if(process.argv.includes('observations')){
   await cam('house')
   await orbit(106,28)
   const watch=async (label,note)=>{
    mark(label)
    const line=await q('#v-note').innerText()
    if(note)assert.match(line,note)
    const reading=await status()
    const where=[await q('#v-date').innerText(),await q('#v-time').innerText()]
    console.log(...where,line,reading[0][2])
    proof.push([[label,...where,line],...reading])
    await p.screenshot({path:path.join(folder,label+'.jpg'),quality:96})
    await wait(1250)
    return parseInt(reading[0][2].replace(/\./g,''))
   }
   for(const kind of ['liquid','solid']){
    await q('#v-weather-fx').selectOption('jump-'+kind)
    await wait(1860)
    await watch(kind,kind==='liquid'?/DWD · Regen/:/DWD · fest/)
    await play(600,6800);await play(3600,3400)
   }
   await cam('panels')
   const noon=async d=>{
    if(!await q('#v-day').isVisible())await touch('#v-date',158)
    await q('#v-day').fill(String(d));await q('#v-clock').fill('144')
    if(await q('#v-day').isVisible())await touch('#v-date',158)
    await wait(950)
    assert.equal(await q('#v-date').innerText(),(d+1)+'. Jan')
    assert.equal(await q('#v-time').innerText(),'12:00')
   }
   await noon(11);const dry=await watch('vorher',/DWD/)
   assert.ok(dry>0)
   mark('Schneedecke');await tab(4);await wait(1150)
   await field('incident').scrollIntoViewIfNeeded()
   await select('incident','snow')
   await field('incident').scrollIntoViewIfNeeded();await wait(2200)
   await tab(0);await wait(1140)
   if(!await q('#v-date').isVisible())await act('spatial')
   await ready();await cam('panels');await noon(11)
   const covered=await watch('bedeckt',/Schneefall/)
   assert.ok(Math.abs(covered-.55*dry)<2,'demonstration at unchanged noon')
   await play(10800,6800)
   for(const day of [12,13,14]){
    await noon(day);await watch('Tag-'+(day+1),day<14?/Schneefall/:/DWD/)
   }
   await cam('house');await play(3600,6300);await wait(1340)
  }else{
  const weather=async v=>{
    mark('Wetter-'+v)
    const snapshot=()=>lab.locator('.v-cell [data-val]').allTextContents()
    const readings=await snapshot()
    await q('#v-weather-fx').hover();await wait(300)
    await q('#v-weather-fx').selectOption(v);await wait(2550)
    assert.deepEqual(await snapshot(),readings,'view must not change the energy ledger')
    await p.screenshot({path:path.join(folder,v+'.jpg'),quality:96})
  }
  await cam('house');await orbit(107,33);await wait(1190)
  await weather('clear');await weather('rain')
  await orbit(-50,-18);await wait(1000)
  await weather('snow');await cam('panels');await wait(1800);await weather('auto')
  await cam('installation');await wait(1320)
  await touch('[data-act="triplicate"]',540);await ready()
  const copies=await status()
  assert.deepEqual(copies[1],copies[0]);assert.deepEqual(copies[2],copies[0]);proof.push(copies)
  await cam('battery')
  for(const [i,id] of [[1,'sb4pro'],[2,'sf2400acplus']]){
    mark('Akku '+i)
    await touch('.v-select [data-change="'+i+'"]');await wait(730)
    await q('#b-find').pressSequentially(id==='sb4pro'?'E5000 Pro':'2400 AC+',{delay:151});await wait(790)
    await touch('[data-pick="'+id+'"]',390);await ready();await wait(2320)
  }
  proof.push(await status())
  await orbit(-50,16);await wait(970)
  await cam('panels')
  await touch('#v-next',320);await wait(1350)
  mark('Ausrichtung')
  await touch('.v-name [data-act="study:1"]',600)
  await wait(950)
  await q('[name="azimuth"]').fill('66');await wait(1040)
  await q('[name="shade"]').fill('65');await wait(1040)
  await touch('.v-study button[type="submit"]',540);await ready();await wait(2850)
  proof.push(await status())
  await touch('#v-back',320);await wait(1380)
  await cam('home')
  await orbit(44,23);await wait(890)
  if(await q('#v-floor').isVisible()){await touch('#v-floor',300);await wait(1500);await touch('#v-floor',350);await wait(860)}
  await cam('installation')
  await play(3600,10000)
  await wait(1200)
  await cam('house')
  await play(10800,4500)
  await wait(560)
  await cam('panels')
  await play(36000,6850)
  await wait(1630)
  await touch('.v-account summary',450);await q('.v-account').scrollIntoViewIfNeeded()
  await wait(2520)
  await act('save');await wait(1380)
  await p.locator('#solar-lab main').evaluate(el=>el.scrollTo({top:0,behavior:'smooth'}))
  await wait(1620);await cam('battery');await wait(1870)
  proof.push(await status())
  }
  fs.writeFileSync(path.join(folder,'years.txt'),proof.map(items=>items.map(q=>q.join(' ')).join(' | ')).join('\n'))
  assert.deepEqual(error,[]);assert.deepEqual(external,[])
  mark('end')
 }finally{
  stop=true
  if(task)await task
  const lines=stamp.map((t,i)=>"file 'f"+i+".jpg'\nduration "+(((stamp[i+1]||t+67)-t)/1000).toFixed(5))
  fs.writeFileSync(path.join(folder,'take.txt'),lines.join('\n')+'\n')
  fs.writeFileSync(path.join(folder,'frames.json'),JSON.stringify({stamp,marks}))
  await b.close()
 }
})().catch(err=>{console.error(err);process.exitCode=1})
