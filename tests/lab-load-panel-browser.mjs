// Real comparison controls and energy solvers, isolated from the user's browser.
// Run from the project root with node tests/lab-load-panel-browser.mjs.
import assert from 'node:assert/strict'
import {existsSync} from 'node:fs'
import {fileURLToPath} from 'node:url'
import {build} from 'esbuild'
import {chromium} from 'playwright'
const src=[
 "import './src/style.css'",
 "import './src/lab.css'",
 "import './src/lab-live.css'",
 "import './src/lab-ac.css'",
 "import './src/lab-load-panel.css'",
 "import './src/weather-site-ui.css'",
 "import {liveView,wireLive,paintLive} from './src/lab-live-ui.js'",
 "import {createLiveCompare} from './src/lab-live-compare.js'",
 "import {defaultLab} from './src/lab-project.js'",
 "import catalog from './src/lab-home-catalog.js'",
 "import {setLanguage,languages} from './src/languages.js'",
 "const p=defaultLab(catalog), liveTest=createLiveCompare(p,catalog)",
 "const root=document.querySelector('#solar-lab'),s={p,liveTest,camera:{view:'installation'},inGame:true}",
 "window.lab={p,liveTest,setLanguage,languages}",
 "root.innerHTML=liveView(s)",
 "wireLive(root,s,{paint:()=>paintLive(root,s)})",
 "root.showModal()"
].join('\n')
const cwd=fileURLToPath(new URL('../',import.meta.url))
const bundle=await build({stdin:{contents:src,resolveDir:cwd},bundle:true,outfile:'lab.js',write:false,loader:{'.woff2':'dataurl'}})
const chrome='C:/Program Files/Google/Chrome/Application/chrome.exe'
const browser=await chromium.launch({executablePath:existsSync(chrome)?chrome:undefined,headless:true})
try{
 const page=await browser.newPage({locale:'de-DE'})
 const errors=[]
 page.setDefaultTimeout(5000)
 page.on('pageerror',err=>errors.push(err.message))
 await page.context().setOffline(true)
 await page.setContent('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><dialog id="solar-lab" class="lab-live"></dialog>')
 for(const f of bundle.outputFiles){
  if(f.path.endsWith('.css'))await page.addStyleTag({content:f.text})
  if(f.path.endsWith('.js'))await page.addScriptTag({content:f.text})
 }
 await page.evaluate(()=>document.fonts.ready)
 const ctl=(key,type)=>page.locator((type?'[data-load-type="'+type+'"] ':'')+'[data-load="'+key+'"]')
 const rows=page.locator('.lv-appliance')
 const dialog=page.locator('.lv-loads')
 const inspect=()=>page.evaluate(()=>({
  plan:lab.liveTest.loadPlan,origin:lab.p,playing:lab.liveTest.playing,elapsed:lab.liveTest.elapsed,
  lanes:lab.liveTest.lanes.map(x=>[x.frame.load,x.frame.grid,x.euros])
 }))
 const open=()=>ctl('open').click()
 const before=await inspect()
 assert(before.playing)
 await open()
 assert(!(await inspect()).playing)
 assert.equal(await rows.count(),82)
 assert.equal(await rows.locator('input[type=checkbox]').count(),82)
 const size=async(width,height)=>page.setViewportSize({width,height})
 const layout=async(width,height)=>{
  await size(width,height)
  const issues=await page.evaluate(()=>{
   const errors=[]
   for(const node of document.querySelectorAll('.lv-loads,.lv-loads input,.lv-loads button,.lv-loads label,.lv-load-list,.lv-filter,.lv-load-open,.lv-timeline')){
    const rect=node.getBoundingClientRect()
    if(!rect.width)continue
    if(rect.left<-.5||rect.right>innerWidth+.5||node.scrollWidth>node.clientWidth+1||
      (node.matches('.lv-load-open,.lv-filter,.lv-load-actions button')&&rect.bottom>innerHeight+.5))
     errors.push([node.dataset.load||node.className||node.tagName,rect.left,rect.right,node.clientWidth,node.scrollWidth])
   }
   return errors.slice(0,5)
  })
  assert.deepEqual(issues,[],'layout '+width+' '+JSON.stringify(issues))
 }
 for(const [w,h] of [[1440,900],[826,540],[720,360],[390,844],[320,568]]){
  await layout(w,h)
  if(process.env.SOLAR_EVIDENCE&&(w===1440||w===390))await page.screenshot({path:process.env.SOLAR_EVIDENCE+'/load-'+w+'.png'})
 }
 await ctl('search').fill('kuhl')
 assert.equal(await page.locator('.lv-appliance:visible').count(),1)
 await ctl('enabled','fridge').uncheck()
 await page.keyboard.press('Escape')
 if(await dialog.isVisible())await page.keyboard.press('Escape') // Chrome may first clear the search field.
 assert.deepEqual(await inspect(),before)
 await page.locator('[data-live=finish]').click()
 const baseline=await inspect()
 assert.equal(baseline.playing,false)
 await open()
 await ctl('enabled','ev').check()
 await ctl('start','ev').fill('23:47')
 await ctl('end','ev').fill('01:05')
 assert.equal(await ctl('duration','ev').inputValue(),'78')
 await ctl('duration','ev').fill('1440')
 assert.equal(await ctl('end','ev').inputValue(),'23:47')
 await ctl('duration','ev').fill('61')
 assert.equal(await ctl('end','ev').inputValue(),'00:48')
 await ctl('enabled','wallbox').check()
 assert(!(await ctl('enabled','ev').isChecked()))
 await ctl('enabled','ev').check()
 assert(!(await ctl('enabled','wallbox').isChecked()))
 await ctl('enabled','dish').uncheck()
 await ctl('enabled','oven').check()
 await ctl('start','oven').fill('10:00')
 await ctl('duration','oven').fill('1441')
 await ctl('search').fill('Kühlschrank')
 await ctl('apply').click()
 assert(await dialog.isVisible())
 assert(await ctl('duration','oven').isVisible())
 await ctl('end','oven').fill('14:00')
 assert.equal(await ctl('duration','oven').inputValue(),'240')
 await ctl('apply').click()
 assert(!(await dialog.isVisible()))
 const result=await inspect()
 const loads=await page.locator('[data-val=load]').allTextContents()
 assert.deepEqual(loads,Array(3).fill(result.lanes[0][0].toFixed(2).replace('.',',')+' kWh'))
 if(process.env.SOLAR_EVIDENCE)for(const [width,height] of [[1440,900],[390,844],[320,568]]){
  await size(width,height)
  await page.screenshot({path:process.env.SOLAR_EVIDENCE+'/load-after-'+width+'.png'})
 }
 assert.equal(result.playing,false)
 assert.equal(result.elapsed,baseline.elapsed)
 assert.deepEqual(result.origin,baseline.origin)
 assert.deepEqual(result.lanes,Array(3).fill(result.lanes[0]))
 assert(result.lanes[0][0]>baseline.lanes[0][0]+5)
 assert(result.plan.find(a=>a.ev).enabled)
 assert(!result.plan.find(a=>a.type==='dish').enabled)
 await open()
 await ctl('active').click()
 assert.equal(await page.locator('.lv-appliance:visible').count(),result.plan.filter(x=>x.enabled).length)
 assert.equal(await ctl('end','ev').inputValue(),'00:48')
 await ctl('cancel').click()
 assert.deepEqual(await inspect(),result)
 await open()
 await ctl('reset').click()
 assert.deepEqual(await inspect(),baseline)
 await page.evaluate(()=>lab.setLanguage('uk',false))
 await open()
 await layout(390,844)
 await ctl('cancel').click()
 for(const width of [320,390,630,826,960,1221]){
  await size(width,844)
  const issues=await page.evaluate(()=>{
   const errors=[]
   for(const [code] of lab.languages){
    lab.setLanguage(code,false)
    for(const element of document.querySelectorAll('.lv-load-open,.lv-load-open span,.lv-timeline,.lv-energy,.lv-tools')){
     if(element.scrollWidth>element.clientWidth+1)errors.push([code,element.className,element.clientWidth,element.scrollWidth])
    }
   }
   return errors
  })
  assert.deepEqual(issues,[],'translated layout '+width+' '+JSON.stringify(issues))
 }
 await page.evaluate(()=>lab.setLanguage('de',false))
 assert.deepEqual(errors,[])
 console.log('Load editor PASS, 82 rows, 5 dialog sizes, 12 languages at 6 widths, three matching lanes, unchanged source, restored balance',
  {kWh:result.lanes.map(x=>x[0]),initial:baseline.lanes[0][0]})
}finally{await browser.close()}
