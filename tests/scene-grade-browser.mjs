// node tests/scene-grade-browser.mjs private.html ordinary.html output-dir
// Single isolated Chrome, one page at a time. Both pages must load from disk.
import {chromium} from 'playwright'
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {createHash} from 'node:crypto'
import {readFileSync,mkdirSync,writeFileSync} from 'node:fs'
import {resolve} from 'node:path'
import {pathToFileURL} from 'node:url'

const [privateFile,ordinaryFile,out]=process.argv.slice(2)
test('Private reset and ordinary ultra rendering', {skip:!privateFile&&'requires both local HTML builds and an output path'}, async()=>{
assert.ok(privateFile&&ordinaryFile&&out,'supply private, ordinary and output paths')
mkdirSync(out,{recursive:true})
const problems=[],report={}
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
const frames=p=>p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(()=>r())))))
async function load(file,quality){
 const p=await browser.newPage({locale:'de-DE',viewport:{width:920,height:620},offline:true})
 p.setDefaultTimeout(75000)
 p.on('pageerror',err=>problems.push(err.message))
 p.on('console',m=>{if(m.type()==='error')problems.push(m.text().slice(0,200))})
 p.on('request',req=>{if(/^https?:/.test(req.url()))problems.push(req.url())})
 if(quality)await p.addInitScript(q=>localStorage.setItem('mp.solarwerk.display.v1',JSON.stringify({quality:q,resolution:'auto'})),quality)
 await p.goto(pathToFileURL(resolve(file)).href,{waitUntil:'domcontentloaded',timeout:85000})
 await p.locator('[data-do=free]').waitFor()
 return p
}
async function style(p){
 await frames(p)
 return p.evaluate(()=>{const c=document.querySelector('#world');return {scene:getComputedStyle(c).filter,ui:getComputedStyle(document.getElementById('ui')).filter,quality:c.dataset.quality,shadow:c.dataset.shadowSize}})
}
try{
 const p=await load(privateFile)
 const dialog=p.locator('#mp-preview')
 await p.keyboard.press('F12')
 await p.locator('#mp-preview-group').selectOption('all')
 const fields=dialog.locator('fieldset input')
 const read=()=>fields.evaluateAll(inputs=>Object.fromEntries(inputs.map(f=>[f.name,f.type==='range'?f.valueAsNumber:f.value])))
 const frame=async name=>{
  const styleNow=await style(p)
  assert.equal(styleNow.ui,'none')
  console.log(name,styleNow)
  const data=await p.screenshot({clip:{x:315,y:90,width:208,height:401}})
  writeFileSync(resolve(out,name+'.png'),data)
  report[name]={style:styleNow,hash:createHash('sha256').update(data).digest('hex')}
 }
 report.defaults=await read()
 console.log('defaults',report.defaults)
 assert.equal(Object.keys(report.defaults).length,30)
 for(const [k,v] of Object.entries({keyLight:.9,fill:1.1,environment:1.1,fog:1.15,fogStart:1.3,occlusion:1.05,hardware:1.1,roughness:0,saturation:106,contrast:100,lens:1,exposure:1.21}))assert.equal(report.defaults[k],v,k)
 await frame('baseline')
 await fields.evaluateAll((inputs,patch)=>{
  for(const f of inputs)if(f.name in patch){f.value=patch[f.name];f.dispatchEvent(new Event('input',{bubbles:true}))}
 },{keyLight:1,fill:1,environment:1,fog:1,fogStart:1,occlusion:1,hardware:1,saturation:100})
 await frame('original')
 await dialog.getByRole('button',{name:'重置',exact:true}).press('Enter')
 await frame('reset')
 assert.deepEqual(await read(),report.defaults)
 assert.equal(report.baseline.style.scene,'saturate(1.06)')
 assert.equal(report.original.style.scene,'none')
 assert.equal(report.baseline.hash,report.reset.hash)
 assert.notEqual(report.baseline.hash,report.original.hash)
 await p.close()
 const html=readFileSync(ordinaryFile,'utf8')
 for(const word of ['VisualDirector','mp-preview-group','mp-europa-1002-web-v1','mp-europa-1003-web-v1'])assert.equal(html.includes(word),false,word)
 const q=await load(ordinaryFile,'ultra')
 await q.locator('[data-do=free]').click()
 await q.locator('[data-param=city]').first().waitFor()
 await q.keyboard.press('F12')
 assert.equal(await q.locator('#mp-preview').count(),0)
 report.ordinary=await style(q)
 console.log('ordinary',report.ordinary)
 await q.screenshot({path:resolve(out,'ordinary-ultra.png')})
 assert.deepEqual(report.ordinary,{scene:'saturate(1.06)',ui:'none',quality:'ultra',shadow:'2048'})
 await q.close()
 assert.deepEqual(problems,[])
}finally{
 await browser.close()
 console.log('problems',problems)
 writeFileSync(resolve(out,'grade.json'),JSON.stringify({...report,problems},null,2))
}
})
