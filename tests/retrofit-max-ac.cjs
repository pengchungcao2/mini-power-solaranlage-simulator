// Use a paid, running HMS fixture once. All subsequent changes go through
// the isolated offline player's buttons and its normal save/reload path.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {pathToFileURL}=require('node:url')
const {fixture}=require('./retrofit-location-play.cjs')
const key='mp.solarwerk.webtrial.20261225.v1'
const mode=process.argv.includes('--hardware')?'hardware':process.argv.includes('--3d')?'software':'plan'
const width=process.argv.includes('--mobile')?390:1366
const dir=path.resolve(process.env.SOLAR_EVIDENCE||'tmp/orbit41/web_ac',mode+'-'+width)
fs.mkdirSync(dir,{recursive:true})
async function run(){
 const {retrofitBudget}=await import('../src/retrofit.js')
 const {config}=await import('../src/rules.js')
 const {installedMeter}=await import('../src/smart-meter.js')
 const save=await fixture(),initial=save.ongoing.free
 const file=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(dir,'candidate.html'))
 if(!process.env.SOLAR_RELEASE_FILE)fs.writeFileSync(file,(await import('../web-trial-20261225/build.mjs?memory')).default)
 const args=mode==='hardware'?['--use-angle=d3d11','--enable-gpu','--ignore-gpu-blocklist']:
  mode==='software'?['--use-angle=swiftshader','--enable-unsafe-swiftshader']:['--disable-gpu','--disable-webgl']
 const b=await chromium.launch({channel:'chrome',headless:true,args})
 const mobile=width<600,height=mobile?844:768
 const p=await b.newPage({offline:true,isMobile:mobile,hasTouch:mobile,viewport:{width,height},reducedMotion:'reduce'})
 p.setDefaultTimeout(90000)
 const errors=[],external=[],log=[],transactions=[]
 const summary={mode,width,height,file,errors,external,log,transactions}
 p.on('pageerror',err=>errors.push(err.message))
 p.on('console',m=>{if(m.type()==='error'||/Anlagenvergleich|Uncaught|TypeError|ReferenceError/.test(m.text()))errors.push(m.text().slice(0,200))})
 p.on('request',req=>{if(/^https?:/.test(req.url()))external.push(req.url())})
 const screen=async name=>{
  const el=p.locator('[data-retrofit-screen="'+name+'"]')
  await el.waitFor()
  await el.evaluate(e=>Promise.all(e.getAnimations().map(a=>a.finished)))
  const fit=await el.evaluate(e=>{
   const r=e.getBoundingClientRect()
   return [r.left,r.top,innerWidth-r.right,innerHeight-r.bottom,e.clientWidth-e.scrollWidth]
  })
  assert.ok(fit.every(v=>v>=-1),name+' outside screen '+fit)
  return el.innerText()
 }
 const state=()=>p.evaluate(k=>JSON.parse(localStorage[k]).ongoing.free,key)
 const shot=name=>p.screenshot({path:path.join(dir,name+'.jpg'),quality:88})
 const btn=a=>p.locator('[data-do="'+a+'"]').first()
 const tap=async a=>{
  log.push(a)
  if(mobile)await btn(a).tap()
  else await btn(a).click()
  assert.deepEqual(errors,[])
 }
 const rt=a=>tap('retrofit:'+a)
 async function resume(){
  await p.reload()
  await tap('free');await tap('resume:free')
  await p.locator('body[data-phase="operation"]').waitFor({state:'attached'})
  await p.locator('#loading').waitFor({state:'hidden'})
  summary.renderer=await p.getAttribute('body','data-renderer')
  assert.match(summary.renderer,mode==='plan'?/^canvas2d/:/^webgl2/)
  if(mode==='hardware'){
   summary.adapter=await p.locator('#world').evaluate(el=>{
    const gl=el.getContext('webgl2'),info=gl.getExtension('WEBGL_debug_renderer_info')
    return info&&gl.getParameter(info.UNMASKED_RENDERER_WEBGL)
   })
   assert.ok(summary.adapter&&!/software|swiftshader|basic render/i.test(summary.adapter))
  }
  return state()
 }
 const verify=(g,balance,kwh)=>{
  for(const k of ['receipt','dev','built','cables','custom'])assert.deepEqual(g[k],initial[k],k)
  for(const k of ['days','minute','stored','load','grid','used','ac','feed','loss'])assert.equal(g.operation[k],initial.operation[k],k)
  assert.equal(!!g.retrofit?.invalid,false)
  assert.equal(retrofitBudget(g),balance)
  assert.equal(config(g).kwh,kwh)
  assert.equal(installedMeter(g),kwh?'Shelly Pro 3EM':'')
 }
 try{
  await p.goto(pathToFileURL(file).href+(mode==='plan'?'#plan':'#eco'))
  await p.evaluate(([k,g])=>localStorage.setItem(k,JSON.stringify(g)),[key,save])
  let left=initial.receipt.left,kwh=0
  verify(await resume(),left,kwh)
  for(const [id,n,price,capacity] of [['sbmaxac',2,148900+126634*2,21],['pack-bp7000',3,126634*3,42]]){
   const first=id==='sbmaxac'
   await rt('open');await rt('category:storage')
   assert.match(await screen('shop'),/Solarbank Max AC/)
   await rt('offer:'+id)
   if(first){
    await p.locator('[data-rt-meter] summary').click()
    await rt('meter:pro')
   }else assert.equal(await p.locator('[data-rt-meter]').count(),0)
   await rt('packs:bp7000:'+n)
   assert.match(await screen('review'),new RegExp(capacity+' kWh'))
   assert.equal(Number(await p.locator('[data-rt-total]').getAttribute('data-rt-total')),price)
   await p.locator('#message').waitFor({state:'hidden'})
   await shot(id+'-quote')
   const download=p.waitForEvent('download')
   await tap('materials')
   const pdf=path.join(dir,id+'.pdf')
   await (await download).saveAs(pdf)
   const content=fs.readFileSync(pdf).toString('ascii')
   const inquiry=Buffer.from(content.match(/^%MPQUOTE1:([a-zA-Z0-9+/=]+)$/m)[1],'base64').toString('utf8')
   assert.ok(inquiry.includes(n+' × Anker SOLIX BP7000'))
   assert.equal(inquiry.match(/Shelly Pro 3EM/g)?.length,1)
   await rt('compareQuote')
   await p.locator('#solar-lab .lv-upgrade canvas.v-image[data-view]').waitFor()
   const labels=await p.locator('.lv-installed').allTextContents()
   const amounts=await p.locator('.lv-returns strong').allTextContents()
   assert.match(labels.at(-1).replace(/\s+/gu,' '),new RegExp('Solarbank Max AC.*'+capacity+' kWh'))
   assert.equal(Math.round(Number(amounts[0].replaceAll('.','').replace(',','.').replace(/[^\d.]/g,''))*100),price)
   await p.locator('[data-live-view="battery"]').click()
   await p.locator('canvas.v-image[data-view="battery"]').waitFor()
   await shot(id+'-compare')
   await p.locator('#solar-lab [data-act="exit"]').first().click()
   await p.locator('#solar-lab').waitFor({state:'detached'})
   verify(await state(),left,kwh)
   await rt('buy:'+id);await screen('notice')
   left-=price
   const paid=await state()
   verify(paid,left,kwh)
   const order=paid.retrofit.order
   assert.deepEqual([order.id,order.cents,order.credit,order.parts.length,order.meterId],[id,price,0,n+Number(first),first?'pro':undefined])
   const loaded=await resume()
   assert.deepEqual(loaded.retrofit,paid.retrofit)
   await rt('mail');await screen('mail')
   await rt('next:unread:0')
   for(const stage of ['unpack','isolate','place','connect','test']){
    const action='next:'+stage+':'+Number(stage==='test')
    await p.locator('[data-do="retrofit:'+action+'"]:enabled').waitFor()
    await screen('work')
    verify(await state(),left,kwh)
    if(['unpack','test'].includes(stage))await shot(id+'-'+stage)
    await rt(action)
   }
   assert.ok((await screen('done')).includes(capacity+' kWh'))
   kwh=capacity
   await shot(id+'-done');await rt('done')
   const installed=await resume()
   verify(installed,left,kwh)
   assert.equal(installed.plan.acPacks,first?2:5)
   assert.equal(installed.retrofit.order,null)
   assert.equal(installed.retrofit.history.length,first?1:2)
   assert.ok((await p.locator('#runStored').innerText()).includes(kwh+',000 kWh'))
   transactions.push({id,n,price,left,kwh,labels,amounts})
   console.log(id,price,kwh,left)
  }
  await rt('open');await rt('category:storage')
  assert.equal(await p.locator('[data-do^="retrofit:offer:"]').count(),0)
  assert.deepEqual(errors,[])
  assert.deepEqual(external,[])
  summary.passed=true
 }catch(err){
  await shot('failure').catch(()=>{})
  summary.failure=[err.stack,(await p.locator('body').innerText().catch(()=>'')).slice(-1100)]
  console.error(log.slice(-4),errors,summary.failure[1])
  throw err
 }finally{
  fs.writeFileSync(path.join(dir,'journey.json'),JSON.stringify(summary,null,2))
  await b.close()
 }
}
run().catch(e=>{console.error(e);process.exitCode=1})
