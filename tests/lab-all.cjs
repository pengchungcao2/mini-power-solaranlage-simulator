// End-to-end controls exercise the bundled file, including devices not offered separately.
const {chromium}=require('playwright')
const fs=require('node:fs'),path=require('node:path'),url=require('node:url'),assert=require('node:assert/strict')
const file=path.resolve(process.argv[2]||'web-trial-20261225/Labor.html')
const kits=require('../src/lab-sets.json')
const out=path.resolve(process.argv[3]||'research/labor27/ui-trial/devices')
fs.mkdirSync(out,{recursive:true})
const counts={inverters:0,batteries:0,kits:0,specific:0},fail=[],outside=[]
;(async()=>{
 const {default:cat}=await import('../src/lab-home-catalog.js')
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl']})
 const ctx=await b.newContext({locale:'de-DE',viewport:{width:1296,height:810},offline:true})
 const p=await ctx.newPage(),shot=k=>p.screenshot({path:path.join(out,k+'.jpg'),quality:90})
 p.on('pageerror',e=>fail.push(String(e.message).slice(0,200)))
 p.on('request',req=>{if(/^https?:/.test(req.url()))outside.push(req.url())})
 p.setDefaultTimeout(5800)
 const lab=p.locator('#solar-lab'),field=k=>lab.locator('[data-k="'+k+'"]')
 const act=(key,area=lab)=>area.locator('button[data-act="'+key+'"]').first().click()
 const t=async i=>i<5?act('tab:'+i,lab.locator('nav')):field('sectionTab').selectOption(String(i))
 const sel=async(k,v)=>{
  await field(k).selectOption(String(v))
  assert.equal(await field(k).inputValue(),String(v))
 }
 const read=()=>p.evaluate(()=>JSON.parse(localStorage.getItem('mp.solarwerk.test.1.auto')))
 const verify=async ()=>{
  assert.deepEqual(fail,[]);assert.deepEqual(outside,[])
  const screen=await lab.locator('article').innerText()
  assert.doesNotMatch(screen,/undefined|NaN|Infinity|\[object Object\]/)
 }
 try{
  await p.goto(url.pathToFileURL(file).href)
  await p.locator('.landing [data-do=labor]').click()
  await lab.waitFor()
  await t(1)
  for(const a of cat.inverters){
   await sel('rig.inv',a.id)
   await verify()
   const r=(await read()).rigs[0]
   assert.equal(r.inv,a.id)
   assert.equal(await lab.locator('article .l-warn').count(),a.kind==='battery'?1:0,a.id)
   counts.inverters++
  }
  console.log(counts)
  await sel('rig.inv','hms8002wb')
  for(const b of cat.batteries){
   await sel('rig.bat',b.id)
   const host=cat.systems.find(x=>x.componentId===b.id)||cat.batteries.find(x=>x.id===b.hosts?.[0])||b
   const inverter=field('rig.inv')
   if(await inverter.count()){
    const pair=host.kind==='rack'||host.virtual?(host.bus==='lv'?'hit10lg3s':'sun10map0'):'hms8002wb'
    await sel('rig.inv',pair)
   }
   await verify()
   const r=(await read()).rigs[0];assert.equal(r.bat,b.id)
   const msg=await lab.locator('article .l-warn').allInnerTexts()
   assert.deepEqual(msg,[],b.id+' '+msg.join(','))
   counts.batteries++
   for(const set of kits[b.id]||[]){
    if(kits[b.id].length>1){
     await sel('rig.kit',set.variant)
     assert.equal((await read()).rigs[0].kit,set.variant)
     assert.equal(await lab.locator('article .l-warn').count(),0,b.id)
     await verify();counts.specific++
    }
    counts.kits++
   }
   if(counts.batteries%20===0)console.log(counts)
  }
  assert.equal(counts.inverters,135);assert.equal(counts.batteries,104);assert.equal(counts.kits,187)
  await sel('rig.bat','sb3pro')
  await lab.locator('#l-find').fill('HMS 800-2WB')
  await act('findinv:hms8002wb')
  assert.equal(await field('rig.bat').inputValue(),'')
  await sel('rig.inv','sf2400acinv')
  await act('pairAC')
  assert.equal(await field('rig.bat').inputValue(),'sf2400ac')
  assert.equal(await field('rig.inv').inputValue(),'hms8002wb')
  await t(9)
  const search=lab.locator('#l-catalog')
  for(const sku of ['10650','15206','15500-A480','14007']){
   await search.fill(sku)
   const row=lab.locator('.l-stock').filter({hasText:'Art. '+sku}).first()
   await row.locator('[data-act^="pick:"]').click()
  }
  assert.equal((await read()).picks.length,4)
  await act('evaluatePicks')
  await verify()
  await shot('sets')
  const rows=lab.locator('.l-shop-score tr').filter({hasText:'Vorteil / Jahr'}).locator('td')
  assert.equal(await rows.count(),4)
  const expected=(await rows.allInnerTexts())[1]
  assert.match(expected,/€/);await p.setViewportSize({width:390,height:844});await shot('phone')
  await lab.locator('.l-shop-score button[data-act^=adopt]').nth(1).click()
  await verify()
  await shot('group')
  const record=await read()
  assert.equal(record.rigs[0].group,record.picks[1])
  await lab.locator('.l-jump').selectOption('0')
  assert.equal(await lab.locator('.l-config strong').first().innerText(),expected)
  await act('source:0')
  await verify()
  assert.match(await lab.locator('article').innerText(),/AC Pro/i)
  await p.reload()
  await p.locator('.landing [data-do=labor]').click()
  assert.equal(await lab.locator('.l-config strong').first().innerText(),expected)
  await act('edit:0');await act('single');await verify()
  assert.equal(await field('rig.bat').inputValue(),'streamultra')
  assert.equal((await read()).rigs[0].group,undefined)
  fs.writeFileSync(path.join(out,'status.json'),JSON.stringify({counts,fail,outside,expected,file},null,2))
  console.log('PASS',counts,fail,outside,expected)
 }catch(e){await shot('failed').catch(()=>{});console.error(counts,fail);throw e}
 finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
