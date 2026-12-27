// Run the project's full pointer walkthrough against only this offline file.
const fs=require('node:fs')
process.chdir(__dirname)
const html=process.env.SOLAR_RELEASE_FILE|| (process.env.SOLAR_OVERVIEW?'overview.html':process.env.SOLAR_SPIELHAUS?'Spielhaus.html':process.env.METER_CANDIDATE?'candidate.html':'Mini-Power-Solaranlage-Simulator-2027-Web.html')
const renderer=process.argv.includes('plan')?'2d':'3d'
if(process.argv[2]==='live'){
 require('../tests/lab-live.cjs')(html).catch(err=>{console.error(err);process.exitCode=1})
 return
}
let test=fs.readFileSync('../tests/project-flow.cjs','utf8').replace(/\r\n/g,'\n')
function patch(a,b){
 const previous=test
 test=test.replace(a,()=>b)
 if(previous===test)throw Error('Test changed near '+a)
}
patch('research/neustart/web/',process.env.SOLAR_EVIDENCE||'evidence/')
patch("process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html'",JSON.stringify(html))
patch("let errors=[],log=[]", "const external=[],warnings=[];p.on('request',req=>{if(/^https?:/.test(req.url()))external.push(req.url())});p.on('console',e=>{if(e.type()==='error')warnings.push(e.text().slice(0,250))});let errors=[],log=[]")
patch("await p.goto(pathToFileURL(path.resolve(fmt)).href)", "await p.context().setOffline(true);await p.goto(pathToFileURL(path.resolve(fmt)).href)")
if(renderer==='2d')patch("'--enable-unsafe-swiftshader'","'--disable-webgl'")
else if(process.env.SOLAR_GPU==='1')patch("'--enable-unsafe-swiftshader'","'--enable-gpu','--use-angle=d3d11'")
else patch("'--enable-unsafe-swiftshader'","'--use-angle=swiftshader','--enable-unsafe-swiftshader'")
patch(/mp\.solarwerk\.europa\.v1/,"mp.solarwerk.webtrial.20261225.v1")
patch("await shot('menu');await click(mode)",String.raw`const startup=await p.evaluate(()=>Math.round(performance.now()))
 assert.equal(await p.locator('.landing button').count(),5)
 assert.equal(await p.locator('.landing [data-do="saves"]').count(),1)
 assert.equal(await p.getAttribute('body','data-renderer'),null)
 await shot('menu');await click('shop');await p.locator('#overlay .goods').waitFor()
 await click('close')
 if(mode==='career'&&!narrow){await p.keyboard.press('ArrowDown');await p.keyboard.press('ArrowDown');await p.keyboard.press('Enter')}
 else await click(mode)
 await p.waitForSelector('body[data-renderer]',{state:'attached'})
 await p.waitForSelector('#loading',{state:'hidden'})
 const renderer=await p.getAttribute('body','data-renderer')
 const firstView=await p.evaluate(()=>[document.getElementById('world').width,document.getElementById('world').height])
 console.log({renderer,startup,firstView})
 assert.equal(renderer,process.argv.includes('plan')?'canvas2d':process.env.SOLAR_GPU==='1'?'webgl2':'webgl2-lite')
 if(process.env.SOLAR_GPU==='1'){
  const gpu=await p.evaluate(()=>{
   const gl=document.getElementById('world').getContext('webgl2'),ext=gl.getExtension('WEBGL_debug_renderer_info')
   return ext?gl.getParameter(ext.UNMASKED_RENDERER_WEBGL):'Unknown'
  })
  console.log('GPU',gpu)
  assert.doesNotMatch(gpu,/swiftshader|llvmpipe|basic render|software/i)
 }
 if(mode==='career'){
  assert.equal(await p.locator('.jobs button').count(),6)
  assert.equal(await p.locator('.jobs button:enabled').count(),1)
  await shot('jobs')
 }`)
patch("const model=large?'hit20'", "const model=narrow?'solix4':large?'hit20'")
patch("let a=await state()",String.raw`const swap=async()=>narrow?click('meter:switch'):p.keyboard.press('z')
 assert.equal(await p.locator('.meterChoice').count(),0)
 let a=await state()`)
patch("await click('dev:'+model)",String.raw`await click('dev:'+model)
 const metered=!model.startsWith('hms'),fixedMeter=model==='huawei15b',switchable=metered&&!fixedMeter
 assert.equal(await p.locator('.meterChoice').count(),switchable?1:0)
 if(switchable){
  await swap()
  assert.equal((await state()).plan.meterLan,true)
  assert.match(await p.innerText('.meterChoice'),/LAN/)
 }else{
  await p.keyboard.press('z')
  assert.equal(!!(await state()).plan.meterLan,false)
 }`)
patch("await phase('order');await shot('order')",String.raw`await phase('order')
 assert.equal((await state()).offer.meterLan,switchable)
 const quoted=(await state()).offer.cents
 const meterName=['solix','solix4'].includes(model)?'Anker SOLIX Smart Meter Gen 2':'Smart Meter · Funk · Spielmodell'
 const paidMeter=fixedMeter?'Huawei DTSU666-H':metered?(mode==='career'?'Smart Meter · LAN · Spielmodell':meterName):''
 if(fixedMeter){
  await p.keyboard.press('z')
  assert.equal((await state()).offer.meterLan,false)
  assert.equal(await p.locator('.meterChoice').count(),0)
  assert.ok((await p.innerText('.cartRows')).includes(paidMeter))
 }else if(metered){
 assert.match(await p.innerText('.cartRows'),/Smart Meter · LAN · Spielmodell/)
 assert.match(await p.innerText('.cartRows'),/inklusive/)
 await p.locator('[data-order=accept]').check()
 if(narrow)await swap()
 else await click('meter:switch')
 assert.equal((await state()).offer.checked,false)
 assert.equal((await state()).offer.cents,quoted)
 assert.ok((await p.innerText('.cartRows')).includes(meterName))
 if(mode==='career')await swap()
 assert.ok((await p.innerText('.cartRows')).includes(paidMeter))
 }else{
  assert.equal(await p.locator('.meterChoice').count(),0)
  assert.doesNotMatch(await p.innerText('.cartRows'),/Smart Meter/)
  assert.equal((await state()).offer.items.filter(item=>item.meter).length,0)
 }
 await shot('order')`)
patch("assert.equal(receipt.model,model)",String.raw`assert.equal(receipt.meterLan,switchable&&mode==='career')
 assert.equal(receipt.items.filter(x=>x.meter).length,metered?1:0)
 if(metered){
 assert.equal(receipt.items.find(x=>x.meter).group,2)
 assert.equal(receipt.items.find(x=>x.meter).label,paidMeter)
 assert.equal(receipt.items.find(x=>x.meter).cents,0)
 }
 await p.keyboard.press('z')
 assert.equal(!!(await state()).plan.meterLan,receipt.meterLan)
 assert.equal(await p.locator('.meterChoice').count(),0)
 assert.equal(receipt.model,model)`)
patch("assert.equal(made.bench.runs,receipt.cuts.length)",String.raw`assert.equal(made.bench.runs,receipt.cuts.length)
 assert.equal(made.bench.phase,6)
 assert.equal(made.bench.die,6)
 assert.ok(made.bench.metres>=receipt.cuts[0]-1e-8)
 assert.equal(receipt.items.find(x=>x.sku==='31002').qty,receipt.cuts.length*2)
 console.log('single sample accepted',made.bench,'ladder stage',made.ladder||'ground')`)
patch("assert.equal((await state()).opening,j)",String.raw`assert.equal((await state()).opening,j)
  if(j===4){
   assert.ok(await p.locator('[data-do="parcel:0"].sel').count(),'all four trays before installation')
   assert.equal((await state()).openTarget,4)
   const pairs=receipt.items.filter(i=>i.branch)
   if(pairs.length){
    await click('parcel:4')
    for(const pair of pairs){
     assert.ok((await p.innerText('.unload')).includes(pair.label))
     await click('goods:'+receipt.items.indexOf(pair))
     await shot('y-tray-'+pair.branch)
    }
    await click('parcel:0')
   }
  }
  if(j===3){
   if(metered)assert.ok((await p.innerText('.unload')).includes(paidMeter))
   else assert.doesNotMatch(await p.innerText('.unload'),/Smart Meter/)
   await shot('meter-box')
  }`)
patch("await click('spot:AC')\n await p.evaluate(()=>{",String.raw`await click('spot:AC')
 const meterSteps=[]
 if(metered){
 await phase('meter')
 const meterStep=async n=>{
  assert.equal(await p.getAttribute('.meterGuide','data-meter-step'),String(n))
  assert.equal((await state()).smartPage,n)
  assert.ok((await p.innerText('.meterHead')).includes(paidMeter))
  assert.ok(await p.locator('.meterGuide').evaluate(e=>e.scrollWidth<=e.clientWidth+1&&e.getBoundingClientRect().bottom<=innerHeight+1))
  assert.equal(await p.locator('[data-do="spot:✓"]').count(),0)
  assert.equal(await p.locator('[data-ac-plug]').count(),0)
  assert.equal((await state()).ac,false)
  assert.ok(!(await state()).result)
  meterSteps.push(n)
 }
 const advance=async()=>narrow?click('meter:next'):p.keyboard.press('e')
 await meterStep(0);await shot('meter-start');await advance()
 await meterStep(1);await advance();await meterStep(2)
 if(mode==='career'){await restore();await phase('meter');await meterStep(2)}
 if(narrow)await click('meter:back');else await p.keyboard.press('Backspace')
 await meterStep(1);await advance();await meterStep(2);await shot('meter-pair')
 await advance();await meterStep(3);await shot('meter-quiz')
 if(narrow)await click('meter:2');else await p.keyboard.press('2')
 await meterStep(3);assert.equal((await state()).wrongReading,true)
 await shot('meter-hint')
 if(narrow)await click('meter:1');else await p.keyboard.press('1')
 await phase('check');assert.equal((await state()).smartPage,4);meterSteps.push(4)
 }else{
  await phase('check')
  assert.equal(await p.locator('.meterGuide').count(),0)
  assert.doesNotMatch(await p.innerText('.dock.task'),/Smart Meter/)
 }
 await p.evaluate(()=>{`)
patch("const out={mode,siteId",String.raw`await p.reload();await p.locator('.landing').waitFor()
 const beforeShop=(await val()).profile.wallet
 assert.ok(beforeShop>=38)
 await click('shop');await click('buy:laser')
 const afterShop=(await val()).profile.wallet
 assert.equal(afterShop,beforeShop-38)
 await shot('shop')
 await p.reload();await p.locator('.landing').waitFor()
 assert.equal((await val()).profile.wallet,afterShop)
 assert.deepEqual(external,[]);assert.deepEqual(errors,[]);assert.deepEqual(warnings,[])
 const out={mode,siteId,renderer,firstView,startup,beforeShop,afterShop,external,warnings,paidMeter,meterSteps,box:metered?3:null,wrongAnswerBlocked:metered,paidMeterLocked:metered,included:metered`)
patch("console.error(log.slice(-6)","console.error(errors,external,warnings,log.slice(-6)")
if(process.env.METER_BOX_ONLY){
 patch("if(!large&&(roof||narrow)){","if(false){")
 patch("if(j===2){await restore();await phase('delivery')}","")
 patch("await shot('meter-box')","await shot('meter-box');assert.deepEqual(errors,[]);assert.deepEqual(external,[]);assert.deepEqual(warnings,[]);return")
 patch("await p.waitForTimeout(540);", "if(n!=='meter-box'&&n!=='error')return;await p.waitForTimeout(540);")
}
if(process.env.SOLAR_INSPECT){
 patch("await click('unbox')",String.raw`await click('unbox')
  if(j===4){
   const b=p.locator('[data-do="secure"]')
   await p.waitForFunction(()=>document.querySelector('[data-do="secure"]')?.textContent.includes('prüfen'))
   assert.ok(await b.isDisabled())
   await p.keyboard.press('e')
   assert.equal(await cur(),'delivery')
   if(process.env.SOLAR_INSPECT==='manual'){
     await click('parcel:3')
     await p.waitForTimeout(2100)
     assert.equal(await p.locator('[data-do="parcel:3"].sel').count(),1)
     assert.ok((await p.innerText('.unload')).includes(paidMeter))
     await shot('manual-control')
     await click('parcel:0')
   }
   console.log('final tray guard',process.env.SOLAR_INSPECT)
  }`)
}
if(process.env.SOLAR_DETAIL){
 patch("await shot('prep-'+cnt);used[name]=true","await shot('prep-'+cnt);used[name]=true;await hold();continue")
 patch("const hold=async()=>{const old=",String.raw`const samples=new Set()
 const hold=async()=>{
  const stage=await cur(),type=stage+'-'+await p.locator('.dock h2').first().innerText()
  const capture=!samples.has(type);samples.add(type)
  const old=`)
 patch("await click('hold');await p.waitForFunction",String.raw`await click('hold')
   if(capture){
    const t=await p.evaluate(async()=>{
     const then=performance.now();let now=then,images=0
     do{await new Promise(r=>requestAnimationFrame(r));now=performance.now();images++}while(now-then<362)
     return {images,ms:Math.round(now-then)}
    })
    await p.screenshot({path:base+'action-'+samples.size+'.jpg',quality:92})
    console.log('action',samples.size,type,t)
   }
   await p.waitForFunction`)
 patch("await shot('unpacked');await click", "await shot('unpacked');await p.waitForTimeout(3300);await shot('all-trays');await click")
}
if(process.env.SOLAR_LAB_CHECK){
 patch("await click('summary')\n if(indoor){",String.raw`await click('summary')
 await click('labor')
 await p.locator('#solar-lab[open] .v-image[data-view="installation"]').waitFor()
 const snapshot=await p.evaluate(()=>JSON.parse(localStorage.getItem('mp.solarwerk.test.1.auto')))
 await p.locator('#solar-lab [data-act="advanced"]').click()
 await p.locator('#solar-lab[open] h2').first().waitFor()
 assert.equal(snapshot.origin,'Spiel')
 assert.equal(snapshot.dev,model)
 assert.ok(snapshot.panels.length>0)
 assert.equal(snapshot.panels.length,made.built.length)
 assert.deepEqual(snapshot.panels.map(x=>x.model),made.built.map(x=>x.model))
 assert.equal(snapshot.spent,receipt.cents/100)
 assert.equal(snapshot.meter,paidMeter)
 await shot('labor')
 const tab=async id=>narrow?p.locator('#solar-lab [data-k=sectionSmall]').selectOption(String(id)):p.locator('#solar-lab nav [data-act="tab:'+id+'"]').click()
 await tab(1)
 await p.locator('#solar-lab [data-k="rig.bat"]').selectOption('sb3pro')
 await tab(0)
 await p.locator('#solar-lab [data-act=exit]').click()
 await p.locator('#solar-lab').waitFor({state:'detached'})
 assert.deepEqual((await state()).receipt,receipt)
 assert.deepEqual((await state()).built,made.built)
 const testABC=await p.evaluate(()=>JSON.parse(localStorage.getItem('mp.solarwerk.test.1')))
 assert.deepEqual(snapshot,testABC[0].plant)
 console.log('SAVED / COMPARE / RESTORE',snapshot.dev,snapshot.panels.length,snapshot.meter,snapshot.spent)
 if(indoor){`)
}
if(process.env.SOLAR_WEATHER){
 patch("await p.locator('#sunseek').fill('0');",String.raw`const needTray=!await p.locator(sel('solar:view-rain')).first().isVisible()
 if(needTray)await click('solar:settings')
 for(const w of ['rain','snow','auto']){
   await click('solar:view-'+w)
   assert.deepEqual(real,await p.locator('.powerPin strong').allTextContents())
   if(needTray)await click('solar:settings')
   await p.waitForTimeout(w==='snow'?2950:1180);await shot('sun-'+w)
   if(needTray&&w!=='auto')await click('solar:settings')
 }
 await p.locator('#sunseek').fill('0');`)
 patch("await click('monitor:play');await click('monitor:list');",String.raw`await click('monitor:play')
 await click('monitor:outside')
 const baseline=(await state()).operation
 assert.ok(baseline.paused)
 for(const w of ['clear','rain','snow','auto']){
  await click('monitor:view-'+w)
  await p.waitForTimeout(w==='snow'?2950:1180);await shot('live-'+w)
  assert.deepEqual((await state()).operation,baseline)
 }
 console.log('WEATHER readings identical in auto, clear, rain, snow',baseline.days,baseline.ac)
 await click('monitor:list');`)
}
const scenario=process.argv.find(s=>['solix','solix4','eco5','hmsmix','hmsduo','huawei15','huawei15b'].includes(s))||(process.argv.includes('mppt')?'solix4':'')
if(scenario){
 const count=process.argv.includes('mixed-y')?9:{solix:8,hmsmix:6,hmsduo:8,huawei15:40,huawei15b:40}[scenario]||12
 if(count===40&&!process.argv.includes('large'))process.argv.push('large')
 patch('n=large?40:roof?2:1','n='+count)
 patch(/^ const model=narrow\?[^\n]+/m,' const model='+JSON.stringify(scenario))
 patch("if(large&&j===2){await click('finishArray');break}",String.raw`if(j===2){
  await phase('slot')
  assert.equal((await state()).built.filter(Boolean).length,1)
  await p.keyboard.press('x')
  await phase('unitFix')
  assert.equal((await state()).built.filter(Boolean).length,n)
  assert.equal((await state()).cables.filter(Boolean).length,0)
  break
 }`)
 patch('const ports=[...new Set(made.plan.design.cables)]',String.raw`const ports=[...new Set(made.plan.design.cables)]
 assert.equal(receipt.rig,undefined)
 assert.equal(receipt.items.some(x=>x.hub),false)
 const pair=model.startsWith('hms'),cabinet=model.startsWith('huawei')
 const branches=receipt.items.filter(i=>i.branch)
 if(pair||cabinet)assert.equal(branches.length,0)
 else{
  assert.equal(receipt.branchVersion,1)
  assert.deepEqual(branches.map(i=>[i.branch,i.qty]),n===12?[[3,4]]:n===9?[[2,3],[3,1]]:[[2,4]])
  assert.ok(branches.every(i=>i.group===3))
 }
 assert.equal(receipt.items.filter(x=>x.group===2&&!x.meter).reduce((s,x)=>s+x.qty,0),pair?2:1)
 assert.equal(receipt.cuts.length,cabinet?Math.ceil(n/10):n)
 if(pair){
  const first=model==='hmsmix'?2:4
  assert.equal(ports.length,n)
  assert.ok(ports.some(id=>id<=first)&&ports.some(id=>id>first))
  assert.match(await p.innerText('.dock.task'),/Gerät [12] · PV/)
 }else{
  assert.deepEqual(ports.slice().sort(),[1,2,3,4])
  assert.deepEqual(made.plan.design.cables,Array.from({length:n},(_,i)=>ports[Math.floor(i*4/n)]))
  if(cabinet)assert.match(await p.innerText('.dock.task'),/Strang/)
  else{
   assert.doesNotMatch(await p.innerText('.dock.task'),/Strang|Stränge/)
   assert.match(await p.innerText('.dock.task'),/MPPT/)
  }
 }
 console.log('Device inputs',model,made.plan.design.cables)`)
}
if(process.env.SOLAR_LIVE_CAMERA){
 patch("await click('monitor:play');await click('monitor:list');",String.raw`await click('monitor:play')
 await click('monitor:outside')
 const beforeCamera=(await state()).operation
 assert.ok(beforeCamera.paused)
 for(const lens of ['panels','top','overview']){
   await click('monitor:camera-'+lens)
   assert.equal(await p.getAttribute('.runCamera [data-camera="'+lens+'"]','aria-pressed'),'true')
   await p.waitForTimeout(800)
   await shot('view-'+lens)
 }
 await click('monitor:camera-in')
 await p.mouse.move(812,398)
 await p.mouse.down()
 await p.mouse.move(985,460,{steps:10})
 await p.mouse.up()
 await shot('view-orbit')
 await click('monitor:camera-pan')
 await click('recenter')
 assert.deepEqual((await state()).operation,beforeCamera)
 console.log('Live camera presets, zoom and orbit checked, simulation unchanged')
 await click('monitor:list');`)
}
if(process.env.SOLAR_YEAR){
 patch("await click('summary')\n if(indoor){",String.raw`await click('summary')
 await require('../tests/living-year.cjs')({p,state,click,phase,restore,shot,errors,external,warnings})
 if(indoor&&!process.env.SOLAR_YEAR){`)
}
new Function('require','process',test)(require,process)

