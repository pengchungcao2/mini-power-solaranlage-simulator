// Offline checkout-to-service and Solar-App smoke. Run with node tests/player-journey.cjs [1024x640].
// SOLAR_RELEASE_FILE selects a different standalone HTML. Use an isolated browser
// profile, real controls and the game's own save buttons throughout.
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const {chromium}=require('playwright')
const file=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Labor.html'))
const [width,height]=(process.argv[2]||'1024x640').split('x').map(Number)
const audit=process.argv.includes('--audit')
const key='mp.solarwerk.webtrial.20261225.v1'
const money=c=>(c/100).toLocaleString('de-DE',{style:'currency',currency:'EUR'}).replace(/\s/g,'')

async function play(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl','--mute-audio']})
 try{
  const page=await browser.newPage({viewport:{width,height},offline:true,locale:'de-DE'})
  const errors=[],actions=[],overflows=[]
  page.setDefaultTimeout(7500)
  page.on('pageerror',e=>errors.push(e.message))
  page.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,200))})
  page.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
  const state=()=>page.evaluate(k=>JSON.parse(localStorage.getItem(k))?.ongoing?.free,key)
  const phase=()=>page.getAttribute('body','data-phase')
  const at=name=>page.locator('body[data-phase="'+name+'"]').waitFor({state:'attached'})
  const btn=a=>page.locator('button[data-do="'+a+'"]:visible').first()
  // Measure before Playwright scrolls the target to the centre. Do not count
  // clipped decorative edges if the centre is still inside the scroll area.
  const hidden=[]
  async function checkScroll(el,action){
   if(!audit)return
   const row=await el.evaluate(button=>{
    const r=button.getBoundingClientRect(),cy=r.y+r.height/2
    for(let e=button.parentElement;e;e=e.parentElement){
     if(!/scroll|auto/.test(getComputedStyle(e).overflowY)||e.scrollHeight<=e.clientHeight+1)continue
     const rect=e.getBoundingClientRect()
     const cut=Math.round(Math.max(rect.top-cy,cy-rect.bottom))
     if(cut>0)return {container:e.className,cut,visible:e.clientHeight,total:e.scrollHeight,scroll:e.scrollTop}
    }
   })
   if(row){hidden.push({action,...row});console.log('Outside scroll area',action,JSON.stringify(row))}
  }
  async function click(a){
   actions.push(a)
   await checkScroll(btn(a),a)
   await btn(a).click()
  }
  const choose=async(k,v)=>{
   const el=page.locator('[data-param="'+k+'"]')
   await checkScroll(el,k);await el.selectOption(String(v))
  }
  async function inspect(name,selector){
   const el=page.locator(selector+':visible').first()
   await el.waitFor()
   const fit=await el.evaluate(e=>{
    const r=e.getBoundingClientRect()
    return {x:r.x,y:r.y,right:r.right,bottom:r.bottom,extraX:e.scrollWidth-e.clientWidth,
     documentX:document.documentElement.scrollWidth-innerWidth}
   })
   if(fit.x< -1||fit.y< -1||fit.right>width+1||fit.bottom>height+1||fit.extraX>1||fit.documentX>1)overflows.push({name,...fit})
   return (await el.innerText()).replace(/\s/g,'')
  }
  const stage=label=>inspect(label,'[data-retrofit-screen="'+label+'"]')
  async function resume(expected){
   await page.reload()
   await click('free')
   await click('resume:free')
   await at(expected)
   await page.locator('#loading').waitFor({state:'hidden'})
   return state()
  }
  async function hold(){
   const old=await btn('hold').elementHandle()
   await click('hold')
   await page.waitForFunction(b=>!b.isConnected,old)
  }
  async function mount(n){
   await at('slot')
   await click('spot:'+n)
   if(await phase()==='rack')await click('mount:Ballastträger')
   for(let i=0;await phase()==='install';i++){
    assert.ok(i<40)
    if(await btn('assist').count()){
     const title=await page.innerText('.dock h2')
     await click('assist')
     await page.waitForFunction(t=>document.body.dataset.phase!=='install'||document.querySelector('.dock h2').innerText!==t,title)
    }else await hold()
   }
   async function fix(){
    for(let i=0;['wallAnchor','fix','brace'].includes(await phase());i++){
     assert.ok(i<30)
     if(await btn('defer').count()){await click('defer');break}
     if(await btn('assist').count()){await click('assist');continue}
     await page.locator('.many button:enabled').first().click()
     if(await btn('choose:end').count())await click('choose:'+((await page.innerText('.dock')).includes('Zwei Rahmen')?'mid':'end'))
     await hold()
    }
   }
   await fix()
   await at('lift');await hold();await at('align')
   for(let j=0;j<6;j++)await page.keyboard.press('ArrowLeft')
   for(let j=0;j<3;j++)await page.keyboard.press('ArrowUp')
   await click('align');await fix()
  }
  async function connect(replacement=false){
   const plug=page.locator('[data-ac-plug]'),socket=page.locator('[data-ac-socket]')
   await plug.waitFor({timeout:15000})
   await inspect(replacement?'retrofit-plug':'AC','[data-ac]')
   assert.equal(await socket.getAttribute('aria-disabled'),'true')
   const r=await socket.boundingBox()
   await page.mouse.click(r.x+r.width/2,r.y+r.height/2)
   assert.equal(await page.getAttribute('[data-ac]','data-ac-state'),'idle')
   if(replacement)assert.equal((await state()).retrofit.order.phase,'grid')
   else assert.equal((await state()).ac,false)
   await plug.dragTo(socket)
   if(replacement)await stage('done')
   else{
    await page.locator('[data-ac-state="testing"]').waitFor()
    await at('summary')
    await page.locator('[data-celebration]').waitFor({state:'detached'})
   }
  }
  const rt=a=>click('retrofit:'+a)
  const solar=a=>click('monitor:solar-'+a)
  const app=page.locator('#runSolar[open]')
  const slider=app.locator('[data-solar-reserve]')
  async function checkReserve(mode,percent){
   assert.equal(await btn('monitor:solar-mode-'+mode).getAttribute('aria-pressed'),'true')
   assert.equal(await slider.inputValue(),String(percent))
   assert.equal(await app.locator('[data-solar-pct]').innerText(),percent+' %')
  }
  async function setBackup(){
   await solar('app')
   await inspect('Solar-App','#runSolar[open]')
   await solar('device')
   await checkReserve('auto',10)
   await solar('mode-backup')
   await checkReserve('backup',80)
   // Use real slider key events so the browser fires both input and change.
   await slider.press('End')
   await slider.press('ArrowLeft')
   await checkReserve('backup',89)
   await app.locator('[data-solar-annual]').filter({hasText:/\d,\d{2}\s*€/}).waitFor()
   assert.match(await app.locator('[data-solar-comparison]').innerText(),/gegenüber App-Start/)
   await solar('service')
   await app.locator('.oa-exercise summary').click()
   await solar('issue-wifi')
   await solar('overview')
   assert.match(await app.locator('.oa-gap').innerText(),/WLAN unterbrochen/)
   await solar('close')
   const g=await state()
   assert.equal(g.settings.mode,'backup')
   assert.equal(g.settings.backupReserve,.89)
   assert.deepEqual(g.operation.issues,['wifi'])
   const reading=g.operation.lastRemote.wifi
   assert.equal(reading.at,g.operation.days*1440+g.operation.minute)
   assert.ok(Number.isFinite(reading.watts))
   return reading
  }
  async function reconnect(reading){
   await solar('app')
   const offline=await app.locator('.oa-gap').innerText()
   assert.match(offline,/WLAN unterbrochen/)
   assert.ok(offline.includes(reading.watts.toLocaleString('de-DE')+' W Solar'))
   await solar('device')
   await app.locator('.oa-gap').waitFor()
   assert.equal(await slider.count(),0)
   assert.equal(await btn('monitor:solar-mode-auto').count(),0)
   await solar('service')
   await solar('check-wifi')
   await solar('resolve-wifi')
   await solar('device')
   await checkReserve('backup',89)
   await solar('mode-auto')
   await checkReserve('auto',10)
   await solar('overview')
   assert.equal(await app.locator('[data-solar-value="mode"]').innerText(),'Eigenverbrauch')
   await solar('close')
   const g=await state()
   assert.equal(g.settings.mode,'auto')
   assert.equal(g.settings.backupReserve,.89)
   assert.deepEqual(g.operation.issues,[])
   console.log('Solar-App backup 89% + offline reading restored, WLAN repaired, self-consumption 10%')
   return g
  }
  async function swap(receipt){
   await rt('open')
   const shop=await stage('shop')
   assert.ok(shop.includes(money(receipt.left)))
   await rt('offer:swap-solix')
   const review=await stage('review')
   await rt('back');await stage('shop')
   assert.ok(!(await state()).retrofit?.order)
   await rt('offer:swap-solix');await rt('buy:swap-solix')
   await stage('notice')
   const g=await state(),o=g.retrofit.order
   assert.equal(o.credit,Math.floor(receipt.items.find(x=>x.group===2&&!x.meter).cents/2))
   assert.equal(o.cents,o.parts.reduce((n,x)=>n+x.price,0)-o.credit)
   assert.equal(o.left,receipt.left-o.cents)
   assert.ok(review.includes(money(o.cents))&&review.includes(money(o.left)))
   const paid=await resume('operation')
   assert.deepEqual(paid.retrofit,g.retrofit)
   await rt('mail');assert.ok((await stage('mail')).includes(money(o.cents)))
   await rt('next:unread:0')
   for(const step of ['collect','approach','unpack','isolate','disconnect','remove','place']){
    const next='retrofit:next:'+step+':0'
    await btn(next).waitFor({timeout:20000})
    await click(next)
   }
   for(let i=0;i<o.connections;i++)await rt('next:connect:'+i)
   await connect(true)
   const done=await state()
   assert.equal(done.dev,'solix')
   assert.equal(done.retrofit.order,null)
   assert.equal(done.retrofit.history.length,1)
   assert.equal(done.retrofit.history[0].left,o.left)
   for(const k of ['days','minute','grid','used','ac','feed'])assert.equal(done.operation[k],g.operation[k])
   await rt('done')
   console.log('Upgrade cents',o.cents,'credit',o.credit,'balance',o.left)
   return done
  }
  try{
   await page.goto(pathToFileURL(file).href)
   await click('free');await page.locator('#loading').waitFor({state:'hidden'})
   assert.equal(await page.getAttribute('body','data-renderer'),'canvas2d')
   await click('house:duplex')
   await choose('id','garden');await page.fill('[data-param=budget]','9100')
   await click('specs');await choose('count',2);await click('launch')
   await at('layout');await click('confirmPlan');await at('device')
   await click('dev:hms');await click('spot:1');await at('wire')
   await click('autoPlan');await click('applyPlan');await click('spot:AC')
   await at('order')
   const quote=(await state()).offer
   assert.ok(quote.cents>0)
   assert.equal(await btn('pay').isDisabled(),true)
   assert.equal(quote.items.filter(x=>x.meter).length,0)
   const cost=page.locator('[data-economics=plan] [data-eco=cost]')
   assert.equal((await cost.innerText()).replace(/\s/g,''),money(quote.cents))
   await click('backToWires');await click('spot:AC')
   await checkScroll(page.locator('[data-order=accept]'),'accept')
   await page.locator('[data-order=accept]').check();await click('pay')
   await at('dispatch')
   const {receipt}=await state()
   assert.equal(receipt.start,910000);assert.equal(receipt.cents,quote.cents)
   assert.equal(receipt.left,receipt.start-receipt.cents)
   console.log(width,height,'Offline paid cents',receipt.cents,'balance',receipt.left)
   await click('readDispatch');await click('arrived')
   for(let i=1;i<=4;i++){
    await click('unbox')
    await page.locator('[data-do="'+(i===4?'secure':'unbox')+'"]:enabled').first().waitFor()
    if(i===2)assert.equal((await resume('delivery')).opening,2)
    assert.equal((await state()).opening,i)
   }
   assert.deepEqual((await state()).receipt,receipt)
   await click('secure');await click('safe')
   for(let i=1;i<=2;i++)await mount(i)
   await at('unitFix');await click('fitDevice');await at('cableBench')
   await inspect('bench','.cableStation')
   await click('bench:4');assert.ok(await btn('bench:next').isDisabled())
   await click('bench:6');for(let i=0;i<3;i++)await click('bench:next')
   await click('hold');await page.locator('[data-bench-step="4"]').waitFor()
   await click('bench:next');await click('bench:next');await at('wire')
   const ports=(await state()).plan.design.cables
   for(const [i,port] of ports.entries()){
    await click('attachLead')
    if(!i){
     const saved=await resume('wire')
     assert.equal(saved.loosePort,port)
     await page.keyboard.press(String(3-port))
     assert.deepEqual((await state()).cables,saved.cables)
    }
    const target=page.locator('#hotspots .pvSocket[data-spot="'+port+'"]')
    await target.click()
    await target.waitFor({state:'detached'})
   }
   assert.deepEqual((await state()).cables,ports)
   await click('spot:AC');await at('check');await connect()
   assert.ok((await state()).result.ok)
   console.log('PV connections',ports,'AC commissioned')
   await click('day');await at('day')
   for(const minute of ['780','0']){
    await page.locator('#sunseek').fill(minute)
    const powers=await page.locator('.powerPin strong').allTextContents()
    assert.equal(powers.length,2)
    assert.ok(powers.every(w=>minute==='0'?parseInt(w)===0:parseInt(w)>0))
   }
   await click('summary');await click('monitor:start');await at('operation')
   await page.selectOption('[data-run=speed]','1440')
   await page.waitForFunction(()=>!document.querySelector('#runDate')?.innerText.startsWith('Tag 1 '))
   if(!(await state()).operation.paused)await click('monitor:play')
   const base=(await state()).operation
   assert.ok(base.paused&&base.ac>0&&base.days>=1)
   await solar('app');await solar('device')
   await app.locator('[data-solar-value="moduleTotal"]').waitFor()
   assert.equal(await btn('monitor:solar-mode-backup').count(),0)
   assert.equal(await slider.count(),0)
   await solar('close')
   await click('monitor:phone');await click('monitor:event-wifi');await click('monitor:event-api')
   await click('monitor:event-check')
   const events=(await state()).operation
   assert.ok(events.eventOpen&&events.eventChecked)
   assert.deepEqual(events.issues,['wifi','api'])
   const saved=await resume('operation')
   assert.deepEqual(saved.operation.issues,events.issues)
   assert.ok(saved.operation.eventOpen&&saved.operation.eventChecked)
   await click('service:api')
   assert.deepEqual((await state()).operation.issues,['wifi'])
   await click('monitor:restore-events');await click('monitor:closePhone')
   assert.equal((await state()).operation.ac,base.ac)
   console.log('Operation',base.days,'day(s)',base.ac,'kWh + two unresolved events restored')
   const upgraded=await swap(receipt)
   const total=receipt.cents+upgraded.retrofit.history[0].cents
   const investment=()=>page.locator('[data-eco="investment"]').innerText().then(s=>s.replace(/\s/g,''))
   assert.equal(await investment(),money(total))
   const reading=await setBackup()
   await click('pause')
   await page.locator('#overlay [data-do="saves"]').click()
   await click('saveSlot:1')
   await btn('loadSlot:1').waitFor()
   await page.reload()
   await click('saves');await click('loadSlot:1');await click('readSlot:1');await at('operation')
   const restored=await state()
   assert.deepEqual(restored.retrofit.history,upgraded.retrofit.history)
   assert.equal(restored.operation.ac,upgraded.operation.ac)
   assert.equal(restored.dev,'solix')
   assert.equal(await investment(),money(total))
   assert.equal(restored.settings.mode,'backup')
   assert.equal(restored.settings.backupReserve,.89)
   assert.deepEqual(restored.operation.issues,['wifi'])
   assert.deepEqual(restored.operation.lastRemote.wifi,reading)
   const normal=await reconnect(reading)
   for(const k of ['days','minute','stored','grid','used','ac','feed'])assert.equal(normal.operation[k],upgraded.operation[k],k)
   assert.equal(await investment(),money(total))
   assert.equal(page.context().pages().length,1)
   assert.deepEqual(errors,[])
   assert.deepEqual(overflows,[])
   if(audit)console.log('Control centres outside view before interaction',hidden.length,'sum of minimum distances',hidden.reduce((s,x)=>s+x.cut,0))
   console.log('PASS',actions.length,'button clicks, manual slot restored')
  }catch(error){
   console.error('Phase',await phase(),'last actions',actions.slice(-6),'errors',errors,'overflow',overflows)
   console.error((await page.innerText('body')).slice(-700))
   console.error((await page.locator('button[data-do]:visible').evaluateAll(a=>a.map(b=>b.dataset.do))).slice(-35))
   throw error
  }
 }finally{await browser.close()}
}
play().catch(e=>{console.error(e.stack.slice(0,1250));process.exitCode=1})
