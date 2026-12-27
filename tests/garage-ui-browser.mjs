// Isolated control test. Same roof and inverter, two AC limits, no game build.
import assert from 'node:assert/strict'
import {existsSync} from 'node:fs'
import {createRequire} from 'node:module'
import {fileURLToPath} from 'node:url'
import {build} from 'esbuild'
const {chromium}=createRequire(import.meta.url)('playwright')
const cwd=fileURLToPath(new URL('../',import.meta.url))
const source=`
 import './src/style.css'
 import './src/lab.css'
 import './src/lab-garage.css'
 import {changeGarage,garageView} from './src/lab-garage.js'
 import catalog from './src/lab-catalog.json'
 import {defaultLab,newRig,normalize} from './src/lab-project.js'
 import {compare} from './src/lab-energy.js'
 const p=normalize({...defaultLab(catalog),site:'pitch',panels:Array(16).fill({wp:500,shade:0,angle:0}),
  strings:2,voltage:304,limit:8000,rigs:[{...newRig('sun8m1'),study:{limit:800}},newRig('sun8m1')]},catalog)
 const s={p,day:164,result:{runs:[]}}
 const area=document.querySelector('article')
 function render(){
  const open=Array.from(area.querySelectorAll('details[open]'),x=>x.dataset.group)
  area.innerHTML=garageView(s)
  for(const el of area.querySelectorAll('details'))el.open=open.includes(el.dataset.group)
 }
 area.addEventListener('change',({target:el})=>{
  const [kind,key]=el.dataset.k.split('.')
  if(kind==='ev'){
   const value=el.type==='time'?el.valueAsNumber/60000:el.type==='number'?el.valueAsNumber:el.value
   s.p.ev=changeGarage(s.p,key,value)
   s.result=compare(s.p,catalog)
  }else if(kind==='day')s.day=+el.value
  else if(kind==='month')s.day=s.result.runs[0].days.findIndex(d=>d.m===+el.value)
  render()
 })
 render()
`
const compiled=await build({stdin:{contents:source,resolveDir:cwd},bundle:true,outfile:'garage.js',write:false,loader:{'.woff2':'dataurl'}})
const chrome='C:/Program Files/Google/Chrome/Application/chrome.exe'
const browser=await chromium.launch({executablePath:existsSync(chrome)?chrome:undefined,headless:true})
try{
 const page=await browser.newPage({locale:'de-DE'})
 const errors=[]
 page.on('pageerror',err=>errors.push(err.message))
 await page.setContent('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><dialog open id="solar-lab"><main><div class="l-layout"><article></article></div></main></dialog>')
 for(const f of compiled.outputFiles){
  if(f.path.endsWith('.css'))await page.addStyleTag({content:f.text})
  if(f.path.endsWith('.js'))await page.addScriptTag({content:f.text})
 }
 await page.evaluate(()=>document.fonts.ready)
 const ctl=key=>page.locator('[data-k="'+key+'"]')
 const toggle=group=>page.locator('[data-group="'+group+'"]>summary').click()
 const card=page.locator('.ev-garage')
 const inspect=async width=>{
  await page.setViewportSize({width,height:844})
  const issues=await card.evaluate(g=>{
   const errors=[],{left,right}=g.getBoundingClientRect()
   for(const node of g.querySelectorAll('input,select,button,label>span,.ev-values div,summary,summary>span')){
    const box=node.getBoundingClientRect()
    if(!box.width||box.width===1)continue
    if(box.left<left||box.right>right||node.scrollWidth>node.clientWidth+1)errors.push([node.dataset.k||node.innerText,box.width,node.scrollWidth])
   }
   return errors
  })
  assert.deepEqual(issues,[],'Layout '+width+'px '+JSON.stringify(issues))
 }
 await toggle('garage')
 await ctl('ev.enabled').selectOption('true')
 assert.equal(await card.locator('.ev-values:visible').count(),2)
 if(process.argv.includes('--screenshots')){
  for(const [name,width] of [['desktop',1440],['mobile',390]]){
   await page.setViewportSize({width,height:1600})
   await card.screenshot({path:fileURLToPath(new URL('garage-ui-'+name+'.png',import.meta.url))})
  }
 }
 await ctl('ev.mode').selectOption('cheap')
 await ctl('ev.phases').selectOption('3')
 assert.equal(await ctl('ev.limit').inputValue(),'11000')
 await ctl('ev.cheapRate').fill('0.199')
 await ctl('ev.cheapRate').blur()
 assert.match(await card.innerText(),/0,1990 €\/kWh/)
 await ctl('month').selectOption('0')
 await ctl('day').selectOption('1')
 assert.equal(await ctl('day').inputValue(),'1')
 await toggle('garageCar')
 await toggle('garageYear')
 for(const width of [1440,1024,944,768,600,520,430,390,360,320])await inspect(width)
 await ctl('ev.km').fill('950')
 await ctl('ev.km').blur()
 assert.match(await card.innerText(),/km fehlen/)
 await ctl('ev.enabled').selectOption('false')
 assert.equal(await ctl('ev.km').count(),0)
 await ctl('ev.enabled').selectOption('true')
 assert.equal(await ctl('ev.km').inputValue(),'950')
 assert.deepEqual(errors,[])
 console.log('Garage controls passed at 10 viewport widths from 320 to 1440 px.')
}finally{await browser.close()}
