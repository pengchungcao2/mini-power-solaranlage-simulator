// node tests/lab-live-draft.cjs
// Isolated browser profile, real lab UI. The host buttons stand in for the
// title screen, an installed garden system, a workshop and a native handoff.
const {chromium}=require('playwright')
const {build}=require('esbuild')
const assert=require('node:assert/strict')
const {resolve}=require('node:path')

async function fixture(page){
 const {outputFiles}=await build({
  stdin:{resolveDir:resolve(__dirname,'..'),contents:`
   import './src/style.css'
   import {openLab} from './src/lab-ui.js'
   import {defaultLab} from './src/lab-project.js'
   import catalog,{syncLabAccess} from './src/lab-home-catalog.js'
   import {defaultPlan,config} from './src/rules.js'
   import {ensure} from './src/layout.js'
   import {newOperation} from './src/operation.js'
   document.querySelector('#free').onclick=()=>openLab()
   document.querySelector('#game').onclick=()=>{
    const plan=defaultPlan('garden')
    ensure(plan)
    const game={plan,dev:'solix4',built:structuredClone(plan.layout)}
    const cfg=config(game)
    game.operation=newOperation(cfg)
    openLab(game,cfg)
   }
   document.querySelector('#workshop').onclick=()=>{
    syncLabAccess({owned:['labCollection']})
    openLab(null,null,null,'',false,false,null,'labCollection')
   }
   document.querySelector('#handoff').onclick=()=>openLab(null,null,{...defaultLab(catalog),origin:'UE5',name:'Imported'})
  `},
  outfile:'lab.js',bundle:true,write:false,minify:true,
  loader:{'.woff2':'dataurl','.svg':'dataurl','.jpg':'empty','.hdr':'empty','.wav':'empty','.mp3':'empty'}
 })
 const html='<meta charset=utf-8><link rel=stylesheet href=/lab.css><body data-renderer=canvas2d>'+
  ['free','game','workshop','handoff'].map(id=>'<button id="'+id+'">'+id+'</button>').join('')+'<script src=/lab.js></script>'
 await page.route('**/*',route=>{
  const {pathname}=new URL(route.request().url())
  if(pathname==='/')return route.fulfill({contentType:'text/html',body:html})
  const file=outputFiles.find(x=>x.path.endsWith(pathname.slice(1)))
  return file?route.fulfill({contentType:pathname.endsWith('css')?'text/css':'text/javascript',body:Buffer.from(file.contents)}):route.abort()
 })
 await page.goto('https://draft.invalid/')
}

async function run(page){
 const errors=[]
 page.on('pageerror',e=>errors.push(e.message))
 page.setDefaultTimeout(20000)
 await fixture(page)
 const lab=page.locator('#solar-lab')
 const act=id=>lab.locator('[data-act="'+id+'"]:visible').first().click()
 const exit=async()=>{await act('exit');await lab.waitFor({state:'detached'})}
 const enter=async(id='free')=>{await page.locator('#'+id).click();await lab.locator('[data-live=reset]').click()}
 const key='mp.solarwerk.test.1'
 const read=suffix=>page.evaluate(k=>JSON.parse(localStorage.getItem(k)),key+suffix)
 const draft=()=>read('.auto')
 const archive=()=>read('')
 const field=(i,k)=>lab.locator('[data-slot="'+i+'"] [data-live-rig="'+k+'"]')
 const choices=()=>lab.locator('[data-live-rig]').evaluateAll(nodes=>nodes.map(el=>el.value))
 const month=async()=>{
  await lab.locator('[data-live-jump=month]').click()
  return lab.locator('[data-val=euros]').allTextContents()
 }
 const rigs=[['sb3pro','bp2700:3'],['stream5000','stream5000ext:2'],['sf2400acplus','ab3000l:5']]
 const expected=rigs.flatMap(r=>['hms8002wb',...r])
 await enter()
 assert.deepEqual(await choices(),Array(3).fill(['hms8002wb','sb3pro','']).flat())
 for(const [i,[model,pack]] of rigs.entries()){
  await field(i,'bat').selectOption(model)
  await field(i,'pack').selectOption(pack)
 }
 const money=await month()
 assert.ok(new Set(money).size>1)
 assert.deepEqual((await draft()).rigs.map(r=>[r.bat,r.pack]),rigs)
 await exit()
 await page.reload()
 await enter()
 assert.deepEqual(await choices(),expected)
 assert.deepEqual(await month(),money)
 await act('advanced')
 await act('edit:1')
 await act('clone:1')
 await act('save')
 const four=(await draft()).rigs
 assert.equal(four.length,4)
 assert.equal(four[3].pack,'stream5000ext:2')
 assert.deepEqual((await archive())[0].plant.rigs,four)
 await act('liveTest')
 await field(2,'pack').selectOption('ab3000l:2')
 // Refresh while still comparing, without a dialog close event.
 await page.reload()
 await enter()
 assert.equal(await field(2,'pack').inputValue(),'ab3000l:2')
 await act('advanced')
 assert.deepEqual((await draft()).rigs[3],four[3])
 const section=()=>lab.locator('select[data-k=sectionTab]:visible').selectOption('6')
 await section()
 await lab.locator('button[data-act^="load:"]').first().click()
 await act('liveTest')
 assert.deepEqual(await choices(),expected)
 await exit()
 const own=await draft()
 assert.deepEqual(own.rigs,four)
 await enter()
 await act('advanced')
 await lab.locator('select[data-k=sectionTab]:visible').selectOption('7')
 await lab.locator('[data-group=questions] > summary').click()
 await lab.locator('[data-group=ask-0] > summary').click()
 await act('try:0')
 await lab.locator('.mp-trial').waitFor()
 await exit()
 assert.deepEqual(await draft(),own)
 for(const id of ['workshop','game']){
  await enter(id)
  const start=await choices()
  if(id==='game')assert.deepEqual(start,Array(3).fill(start.slice(0,3)).flat())
  else assert.notEqual(start[4],start[7])
  await act('advanced')
  await exit()
  assert.deepEqual(await draft(),own)
 }
 await page.locator('#handoff').click()
 await exit()
 assert.equal((await archive())[0].plant.name,'Imported')
 assert.deepEqual(await draft(),own)
 await enter()
 assert.deepEqual(await choices(),expected)
 await act('advanced')
 // An explicit file import in the editor supersedes the older live lanes.
 await section()
 const file=page.waitForEvent('filechooser')
 await act('import')
 const two={...own,name:'Two variants',rigs:four.slice(1,3)}
 await (await file).setFiles({name:'pair.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(two))})
 await lab.locator('.l-config').first().waitFor()
 await exit()
 await enter()
 assert.deepEqual(await choices(),expected.slice(3).concat(expected.slice(3,6)))
 await act('advanced')
 assert.deepEqual((await draft()).rigs,two.rigs)
 await exit()
 assert.deepEqual(errors,[])
 console.log('PASS free live draft, month, fourth variant, direct reload, archive, exercise, workshop, installed system, handoff and two-rig import')
}

;(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl','--mute-audio']})
 try{await run(await browser.newPage({locale:'de-DE',viewport:{width:1366,height:768}}))}finally{await browser.close()}
})().catch(error=>{console.error(error);process.exitCode=1})
