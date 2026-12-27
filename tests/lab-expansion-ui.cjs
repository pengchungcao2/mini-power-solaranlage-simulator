// Isolated offline smoke. Build the actual lab in memory, or pass an existing offline package.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const {resolve}=require('node:path')
const {mkdirSync}=require('node:fs')
const {build}=require('esbuild')

async function open(page){
 if(process.argv[2]){
  await page.context().setOffline(true)
  await page.goto(pathToFileURL(resolve(process.argv[2])).href)
  await page.locator('.landing [data-do=labor]').click()
  return
 }
 const {outputFiles}=await build({
  stdin:{contents:"import './src/style.css';import {openLab} from './src/lab-ui.js';openLab()",resolveDir:resolve(__dirname,'..')},
  write:false,bundle:true,minify:true,outfile:'lab.js',
  loader:{'.woff2':'dataurl','.svg':'dataurl','.jpg':'empty','.hdr':'empty','.wav':'empty','.mp3':'empty'}
 })
 const html='<meta name="viewport" content="width=device-width, initial-scale=1"><meta charset="utf-8">'+
  '<link rel="stylesheet" href="/lab.css"><body data-renderer="canvas2d"><script src="/lab.js"></script>'
 await page.route('**/*',route=>{
  const {pathname}=new URL(route.request().url())
  if(pathname==='/')return route.fulfill({contentType:'text/html',body:html})
  const file=outputFiles.find(x=>x.path.endsWith(pathname.slice(1)))
  if(!file)return route.abort()
  return route.fulfill({contentType:pathname.endsWith('css')?'text/css':'text/javascript',body:Buffer.from(file.contents)})
 })
 await page.goto('https://lab.invalid/')
}

async function towerTest(page){
 // Only in the new, isolated in-memory test origin. No real saved game is read.
 const {defaultLab,newRig}=await import('../src/lab-project.js')
 const {default:catalog}=await import('../src/lab-home-catalog.js')
 const project={...defaultLab(catalog),rigs:[{...newRig('hms8002wb','sb4pro'),group:'54516395999579'}]}
 await page.evaluate(p=>localStorage.setItem('mp.solarwerk.test.1.auto',JSON.stringify(p)),project)
 await page.reload()
 const lab=page.locator('#solar-lab'),areas=lab.locator('.lv-towers')
 await lab.locator('[data-live=reset]').click()
 const b=areas.nth(1),c=areas.nth(2)
 const totals=()=>lab.locator('.lv-towers summary b').allTextContents()
 assert.deepEqual(await totals(),Array(3).fill('11,648 kWh'))
 await b.locator('summary').tap()
 await b.locator('[data-tower="1"]').tap()
 await b.locator('[data-pack-model=bp2700]').selectOption('tower:1:bp2700:2')
 await b.locator('[data-pack-model=bp5000]').selectOption('tower:1:bp5000:3')
 assert.ok(await b.locator('[data-pack-model=bp1600]').isDisabled())
 await c.locator('summary').tap()
 await c.locator('[data-tower="2"]').tap()
 await c.locator('[data-pack-model=bp1600]').selectOption('tower:2:bp1600:2')
 await lab.locator('[data-live-jump=month]').tap()
 assert.deepEqual(await totals(),['11,648 kWh','32,096 kWh','14,848 kWh'])
 for(const [width,height] of [[1366,768],[960,540],[390,680],[375,667],[320,640]]){
  await page.setViewportSize({width,height})
  const status=await lab.evaluate(root=>{
   const main=root.querySelector('main')
   main.scrollTop=0
   const all=q=>[...root.querySelectorAll(q)]
   const inside=n=>{
    const r=n.getBoundingClientRect()
    return r.left>=0&&r.right<=innerWidth+.5&&r.top>=0&&r.bottom<=innerHeight+.5
   }
   return {money:all('[data-val=euros]').every(inside),panels:all('.lv-towers summary').every(inside),
    overflow:main.scrollWidth>main.clientWidth+1||all('.lv-towers').some(n=>n.scrollWidth>n.clientWidth+1)}
  })
  console.log('Towers',width,status)
  assert.deepEqual(status,{money:true,panels:true,overflow:false})
  if(process.env.SOLAR_EVIDENCE){
   mkdirSync(process.env.SOLAR_EVIDENCE,{recursive:true})
   await page.screenshot({path:resolve(process.env.SOLAR_EVIDENCE,'towers-'+width+'.jpg'),quality:83})
  }
  if(width<=390){
   await b.locator('summary').tap()
   await b.locator('summary').tap()
   await page.waitForFunction(()=>{
    const root=document.querySelector('[data-slot="1"]')
    return root.querySelector('.lv-towers').getBoundingClientRect().bottom<=innerHeight+1&&
     root.querySelector('[data-val=euros]').getBoundingClientRect().top>=0
   })
   if(process.env.SOLAR_EVIDENCE)
    await page.screenshot({path:resolve(process.env.SOLAR_EVIDENCE,'towers-editor-'+width+'.jpg'),quality:83})
  }
 }
 await page.setViewportSize({width:1366,height:768})
 await lab.locator('[data-act=advanced]').click()
 await lab.locator('[data-act="edit:1"]').first().click()
 await lab.locator('[data-group=tower-packs] summary').click()
 await lab.locator('[data-k="rig.pack.1.bp5000"]').selectOption('tower:1:bp5000:2')
 await lab.locator('[data-act=liveTest]').click()
 assert.deepEqual(await totals(),['11,648 kWh','27,072 kWh','14,848 kWh'])
 await b.locator('summary').click()
 await b.locator('[data-tower-reset]').click()
 assert.deepEqual(await totals(),['11,648 kWh','11,648 kWh','14,848 kWh'])
 await lab.locator('[data-slot="1"] [data-live-rig=bat]').selectOption('hb4020x')
 assert.equal(await b.isVisible(),false)
 await lab.locator('[data-slot="1"] [data-live-rig=pack]').selectOption('hb4020s:3')
 assert.match(await lab.locator('[data-slot="1"] [data-val=stored]').textContent(),/16,08 kWh/)
}

async function run(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl']})
 const errors=[]
 try{
  const page=await browser.newPage({viewport:{width:1366,height:768},hasTouch:true})
  page.setDefaultTimeout(45000)
  page.on('pageerror',err=>{errors.push(err.message);console.error(err.message)})
  const loc=s=>page.locator('#solar-lab '+s)
  const field=(i,k)=>loc('[data-slot="'+i+'"] [data-live-rig="'+k+'"]')
  const choices=()=>loc('[data-live-rig=pack]').evaluateAll(nodes=>nodes.map(el=>el.value))
  await open(page)
  if(process.env.SOLAR_TEST_TOWERS&&!process.argv[2]){
   await towerTest(page)
   assert.deepEqual(errors,[])
   return
  }
  await field(0,'pack').waitFor()
  await loc('[data-live=reset]').click()
  const expected=['bp2700:3','stream5000ext:2','ab3000l:5']
  for(const [i,id] of ['sb3pro','stream5000','sf2400acplus'].entries()){
   await field(i,'bat').selectOption(id)
   await field(i,'pack').selectOption(expected[i])
  }
  assert.deepEqual(await choices(),expected)
  assert.equal(await loc('.lv-error:visible').count(),0)
  const before=await loc('[data-live-date]').innerText()
  await loc('[data-live-jump=month]').tap()
  assert.notEqual(await loc('[data-live-date]').innerText(),before)
  const money=await loc('[data-val=euros]').allTextContents()
  console.log('After one month',money,await loc('[data-val=stored]').allTextContents())
  assert.ok(money.every(x=>x.includes('€')))
  const problems=[]
  for(const [width,height] of [[1440,900],[1366,768],[1280,720],[1221,821],[1024,720],[960,540],[826,540],[768,1024],[390,844],[390,680],[375,667],[360,720],[320,640]]){
   await page.setViewportSize({width,height})
   const state=await page.evaluate(async()=>{
    await document.fonts.ready
    const root=document.querySelector('#solar-lab'),main=root.querySelector('main')
    main.scrollTop=0
    const all=q=>[...root.querySelectorAll(q)]
    const rect=n=>n.getBoundingClientRect()
    const issues=[]
    const controls=all('.lv-tools button,.lv-tools select,.lv-clock,.lv-timeline button,.lv-timeline select,.lv-camera button,.lv-spec select,[data-live=weather]')
     .map(rect).filter(r=>r.width&&r.height)
    if(main.scrollWidth>main.clientWidth+1)issues.push('horizontal overflow')
    if(controls.some((b,i)=>b.left<-.5||b.right>innerWidth+.5||controls.slice(i+1).some(r=>
       r.left<b.right-.5&&r.right>b.left+.5&&r.top<b.bottom-.5&&r.bottom>b.top+.5)))issues.push('control collision')
    const end=q=>Math.ceil(Math.max(...all(q).map(n=>rect(n).bottom)))
    const euros=end('[data-val=euros]'),packs=end('[data-live-rig=pack]'),clock=end('.lv-clock')
    if(euros>innerHeight)issues.push('savings out of view')
    if(packs>innerHeight)issues.push('pack picker out of view')
    if(clock>innerHeight)issues.push('clock out of view')
    for(const n of all('.lv-spec label:last-child .lv-selected')){
     if(n.clientHeight&&(n.scrollHeight>n.clientHeight+1||n.scrollWidth>n.clientWidth+1))issues.push('pack text clipped '+n.textContent)
    }
    return {euros,packs,clock,issues}
   })
   console.log(width+'×'+height,JSON.stringify(state))
   if(state.issues.length)problems.push([width,height,state.issues])
  }
  if(process.env.SOLAR_EVIDENCE&&await loc('[data-live=weather]').count()){
   mkdirSync(process.env.SOLAR_EVIDENCE,{recursive:true})
   for(const [width,height] of [[1366,768],[960,540],[390,680]]){
    await page.setViewportSize({width,height})
    for(const mode of ['rain','snow']){
     await loc('[data-live=weather]').selectOption(mode)
     assert.equal(await loc('[data-live=weather]').inputValue(),mode)
     await loc('[data-live=reset]').click()
     await loc('[data-live-jump="1"]').click()
     assert.deepEqual(await choices(),expected)
     await page.evaluate(()=>new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(done))))
     await page.screenshot({path:resolve(process.env.SOLAR_EVIDENCE,width+'-'+mode+'.jpg'),quality:83})
     console.log(mode,width,await loc('[data-val=kWh]').allTextContents())
    }
   }
  }
  await page.setViewportSize({width:1366,height:768})
  await loc('[data-act=advanced]').click()
  await loc('[data-act="edit:0"]').first().click()
  const detail=loc('[data-k="rig.pack"]')
  assert.equal(await detail.inputValue(),expected[0])
  await detail.selectOption('bp2700:1')
  await loc('[data-act=liveTest]').click()
  assert.deepEqual(await choices(),['bp2700:1',...expected.slice(1)])
  await field(2,'bat').selectOption('')
  assert.ok(await field(2,'pack').isDisabled())
  assert.deepEqual(await choices(),['bp2700:1','stream5000ext:2',''])
  assert.deepEqual(errors,[])
  assert.deepEqual(problems,[])
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
