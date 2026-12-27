const {chromium}=require('playwright')
const {build}=require('esbuild')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const dir='research/neustart/web/sonne/'
async function run(){
 fs.mkdirSync(dir,{recursive:true})
 const bundle=await build({stdin:{contents:"import './src/main.js';import {celebrate} from './src/celebrate.js'; window.testCelebrate=celebrate",resolveDir:process.cwd()},bundle:true,format:'iife',platform:'browser',outfile:'Solarwerk.js',write:false,loader:{'.jpg':'dataurl','.hdr':'dataurl','.wav':'dataurl','.woff2':'dataurl','.svg':'dataurl'},target:'es2021',minify:true})
 const source=ext=>bundle.outputFiles.find(x=>x.path.endsWith(ext)).text
 const html=fs.readFileSync('index.html','utf-8').replace('/*CSS*/',()=>source('.css')).replace('/*GAME*/',()=>source('.js').replace(/<\/script/gi,'<\\/script'))
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
 const p=await b.newPage({viewport:{width:1366,height:800}})
 const errors=[]
 p.setDefaultTimeout(20000)
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
 await p.route('**/*',r=>r.request().url()==='https://solar.local/'?r.fulfill({contentType:'text/html',body:html}):r.abort())
 const click=key=>p.locator('[data-do="'+key+'"]').first().click()
 const seek=m=>p.locator('#sunseek').fill(String(m))
 const read=id=>p.locator('#'+id).textContent()
 const shot=async n=>{await p.waitForTimeout(280);await p.screenshot({path:dir+n+'.jpg',quality:90})}
 try{
  await p.goto('https://solar.local/')
  await click('demo')
  await p.waitForSelector('#sunac')
  await p.evaluate(()=>document.fonts.ready)
  await seek(780)
  const midday=await read('penergy1')
  console.log('13:00',midday,await read('sunac'),await read('suntoday'),await read('sunsaved'))
  assert.ok(parseInt(await read('sunac'))>0)
  assert.ok(parseFloat((await read('sunsaved')).replace(',','.'))>0)
  await seek(1080)
  assert.notEqual(await read('penergy1'),midday)
  await seek(0)
  for(const id of ['suntoday','penergy1','sunused'])assert.equal(await read(id),'0,00 kWh')
  assert.equal(await read('sunsaved'),'0,00 €')
  await seek(780)
  assert.equal(await read('penergy1'),midday)
  const issues=[]
  for(const [width,height] of [[1366,800],[390,844],[320,568],[844,390],[768,1024],[1280,720]]){
   await p.setViewportSize({width,height})
   await shot('day-'+width)
   const result=await p.evaluate(()=>{
    const box=e=>e?.getBoundingClientRect()
    const hit=(p,q)=>p.width&&q.width&&p.left<q.right&&p.right>q.left&&p.top<q.bottom&&p.bottom>q.top
    const rects=['.sunbody','.sunplot','header','.lens','.sunsettings'].map(s=>box(document.querySelector(s)))
    const [body,plot,header,lens,settings]=rects
    const pins=Array.from(document.querySelectorAll('.powerPin'),box)
    const wrong=[]
    if(hit(body,header)||hit(body,lens)||hit(settings,lens)||hit(body,plot))wrong.push('overlap')
    const monitor=box(document.querySelector('[data-do="monitor:start"]'))
    if(monitor.bottom>Math.min(body.bottom,innerHeight)+1)wrong.push('continuous mode button clipped')
    for(const s of ['.sunpanel','.sunbody','.sunplot','.sunrows','.suncontrols']){
      const el=document.querySelector(s)
      if(el.scrollWidth>el.clientWidth+1)wrong.push(s+' overflow')
    }
    if(!pins.length||pins.some((pin,i)=>hit(pin,body)||hit(pin,plot)||pins.slice(i+1).some(q=>hit(pin,q))))wrong.push('pins')
    return {wrong,boxes:rects.concat(pins).map(r=>[r.x,r.y,r.width,r.height].map(Math.round))}
   })
   console.log(width,JSON.stringify(result))
   if(result.wrong.length)issues.push([width,...result.wrong])
   if(width===390){
    await click('solar:tab')
    assert.notEqual(await read('duel0'),await read('duel1'))
    await shot('compare-mobile')
    await click('solar:tab')
    await click('solar:settings')
    await p.selectOption('[data-sun=weather]','cloudy')
    await shot('settings-mobile')
    await click('solar:range3')
    await seek(360)
    assert.equal(await read('sunclock'),'00:00')
    assert.equal(await read('penergy1'),'0,00 kWh')
    await shot('night-mobile')
    await click('solar:settings')
    await p.selectOption('[data-sun=weather]','clear')
    await click('solar:range0')
    await seek(780)
   }
  }
  await p.selectOption('[data-sun=rate]','90')
  await click('solar:play')
  await p.waitForFunction(()=>Number(document.getElementById('sunseek').value)>790)
  await click('solar:play')
  await p.evaluate(()=>{window.testCelebrate();window.testCelebrate(document.body,20000)})
  assert.equal(await p.locator('[data-celebration]').count(),1)
  await shot('celebration')
  await p.waitForSelector('[data-celebration]',{state:'detached'})
  await p.emulateMedia({reducedMotion:'reduce'})
  await p.evaluate(()=>{window.testCelebrate(document.body,20000)})
  assert.equal(await p.locator('[data-celebration] i').count(),0)
  assert.match(await p.locator('[data-celebration]').textContent(),/20\.000 Wp\s*★Deine Anlage läuft!/)
  await p.waitForSelector('[data-celebration]',{state:'detached'})
  assert.deepEqual(errors,[])
  assert.deepEqual(issues,[])
  console.log('SUN HUD PASS')
 }catch(e){await shot('failed');throw e}
 finally{await b.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
