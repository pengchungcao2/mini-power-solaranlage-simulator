/* Offline 3D accessibility / recovery checks.
   node tests/lab-3d-access.cjs [path-to-3D-Test.html-or-build.html] [result-folder] [--four] */
const {chromium}=require('playwright')
const {PNG}=require('pngjs')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),{pathToFileURL}=require('node:url')
const file=path.resolve(process.argv[2]||path.join(os.homedir(),'SolarwerkRuntime/Spielhaus/Windows/3D-Test.html'))
const entry=pathToFileURL(file).href+(/3D-Test\.html$/i.test(file)?'':'#labor3d')
const out=path.resolve(__dirname,'../research/labor27/check-3d-access',process.argv[3]?.match(/^[a-zA-Z0-9_-]+$/)?.[0]||'current')
fs.mkdirSync(out,{recursive:true})
const key='mp.solarwerk.test.1',auto=key+'.auto'
const reports=[],errors=[],network=[]
function record(name,ok,details={}){
 const row={name,ok,details}
 console.log(JSON.stringify(row).slice(0,800))
 reports.push(row)
 fs.writeFileSync(path.join(out,'status.json'),JSON.stringify({file,entry,reports,errors,network},null,2))
}
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-gpu','--use-angle=d3d11','--disable-dev-shm-usage']})
 const ctx=await b.newContext({locale:'de-DE',viewport:{width:390,height:844},isMobile:true,hasTouch:true,offline:true})
 const p=await ctx.newPage(),cdp=await ctx.newCDPSession(p)
 p.setDefaultTimeout(7500)
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
 p.on('request',req=>{if(/^https?:/.test(req.url()))network.push(req.url())})
 const events=[]
 await p.exposeFunction('labAccessObserve',line=>events.push(line))
 await p.addInitScript(()=>{
  for(const name of ['click','pointerup'])document.addEventListener(name,e=>{
   const el=e.target.closest('button,input,summary,.v-field')||e.target
   if(el.closest('#solar-lab'))window.labAccessObserve([e.type,e.isTrusted,el.id||el.className||el.tagName,el.dataset.pick??el.dataset.change??'',Math.round(e.clientX),Math.round(e.clientY)])
  },true)
 })
 const f=s=>p.locator('#solar-lab '+s).first(),tap=s=>f(s).tap(),delay=ms=>p.waitForTimeout(ms)
 const ready=async (n)=>p.waitForFunction(count=>{
  const cells=document.querySelectorAll('#solar-lab .v-cell')
  return cells.length===count&&document.querySelectorAll('.v-image').length===1&&[...cells].every(c=>c.querySelector('[data-val=load]')?.textContent.endsWith(' W')||c.querySelector('.l-warn'))
 },n)
 const shot=async label=>{await p.evaluate(()=>document.fonts.ready);await delay(400);return p.screenshot({path:path.join(out,label+'.jpg'),quality:93})}
 const draft=async()=>p.evaluate(k=>JSON.parse(localStorage[k]),auto)
 const resize=async(width,height)=>{await p.setViewportSize({width,height});await delay(280)}
 const cam=async v=>{await tap('[data-cam="'+v+'"]');await f('[data-cam="'+v+'"][aria-pressed=true]').waitFor();await delay(200)}
 async function open(n,seed){
  if(seed!==undefined)await p.evaluate(([k,v])=>localStorage.setItem(k,v),[auto,typeof seed==='string'?seed:JSON.stringify(seed)])
  await p.goto('about:blank')
  await p.goto(entry)
  await ready(n)
 }
 const pixels=async()=>PNG.sync.read(await f('.v-field').screenshot()).data
 function mae(a,b){
  if(a.length!==b.length)return 255
  let total=0
  for(let i=0;i<a.length;i+=4)for(let k=0;k<3;k++)total+=Math.abs(a[i+k]-b[i+k])
  return +(total*4/(a.length*3)).toFixed(3)
 }
 async function drag(x,y,dx,dy,pinch=false){
  for(let i=0;i<=7;i++){
   const type=!i?'touchStart':i===7?'touchEnd':'touchMove'
   const touchPoints=i===7?[]:[{x:Math.round(x+dx*i/6),y:Math.round(y+dy*i/6),id:0}]
   if(pinch&&touchPoints.length)touchPoints.push({x:Math.round(x-40-dx*i/6),y:Math.round(y-dy*i/6),id:1})
   await cdp.send('Input.dispatchTouchEvent',{type,touchPoints})
   await delay(32)
  }
  await delay(330)
 }
 async function fieldTap(label,slot=0,mode='tap'){
  const before=(await draft()).rigs.map(r=>r.bat)
  events.length=0
  await f('[data-slot="'+slot+'"] .v-field')[mode]()
  await delay(420)
  const isOpen=await f('.b-tray').isVisible()
  const target=isOpen?await f('.b-letters [aria-pressed=true]').getAttribute('data-target'):null
  await shot(label)
  const after=(await draft()).rigs.map(r=>r.bat)
  record(label,isOpen&&target===String(slot)&&before.join()===after.join(),{isOpen,target,before,after,events:events.slice()})
  if(!isOpen)await tap('.b-change[data-change="'+slot+'"]')
 }
 const audit=async label=>{
  const data=await p.evaluate(()=>{
   const root=document.querySelector('#solar-lab')
   const select=cls=>[...root.querySelectorAll(cls)].filter(e=>e.clientWidth>0)
   const bbox=e=>{const r=e.getBoundingClientRect();return [r.x,r.y,r.width,r.height].map(Math.round)}
   return {size:[innerWidth,innerHeight],zoom:visualViewport.scale,clock:bbox(root.querySelector('#v-clock')),fields:select('.v-field').map(bbox),zoomControls:select('[data-zoom]').map(e=>e.dataset.zoom),
   overflow:select('.v-grid,.v-cell,.v-name,.v-field,.v-select,.v-select button,.v-metrics,.v-total,.v-bar,.v-cams,.v-zoom,.v-time,.b-tray,.b-pickbar,.b-letters,.v-study,.v-buttons,#v-calendar,main').filter(e=>e.scrollWidth>e.clientWidth+2).map(e=>[e.id||e.className||e.tagName,e.scrollWidth,e.clientWidth])}
  })
  record(label,!data.overflow.length&&data.zoomControls.length>=2,data)
 }
 async function touchAndStorage(base){
  await audit('initial-390')
  await shot('initial-390')
  for(const i of [2,1,0]){
    await cam('battery')
    await fieldTap('touch-battery-'+i,i)
    await tap('#b-close')
    if((await draft()).rigs[i].bat!==base.rigs[i].bat)await open(3,base)
  }
  await cam('panels')
  const first=await f('.v-field').boundingBox()
  await p.touchscreen.tap(first.x+first.width*.69,first.y+first.height*.5);await delay(400)
  record('panel-tap',(await f('#v-index').textContent()).startsWith('M2'),await f('#v-index').textContent())
  await shot('panels-selected')
  const normal=await pixels()
  await drag(first.x+first.width*.2,first.y+first.height*.5,80,40)
  await shot('panels-rotated')
  const rotated=await pixels()
  await tap('[data-zoom="1"]');await tap('[data-zoom="1"]');await shot('panels-zoom')
  const zoomed=await pixels()
  await cam('panels');await shot('panels-reset')
  const reset=await pixels()
  record('rotate-zoom-reset',mae(normal,rotated)>8&&mae(zoomed,rotated)>8&&mae(normal,reset)<5,
   {rotationDifference:mae(normal,rotated),zoomDifference:mae(rotated,zoomed),resetDifference:mae(normal,reset)})
  await drag(first.x+first.width*.5+20,first.y+first.height*.5,20,0,true)
  await shot('panels-pinch')
  const pinch=await pixels()
  await cam('panels')
  for(let i=0;i<4;i++)await tap('[data-zoom="1"]')
  await shot('panels-plus-four')
  const plus=await pixels(),browserScale=await p.evaluate(()=>visualViewport.scale)
  record('pinch-matches-4x-plus',browserScale===1&&mae(normal,pinch)>8&&mae(plus,pinch)<6,
   {browserScale,normalDifference:mae(normal,pinch),fourPlusDifference:mae(plus,pinch)})
  await cam('battery')
  await resize(1366,768);await fieldTap('mouse-battery-desktop',1,'click');await tap('#b-close')
  await resize(390,844)
  const good={at:1709000000000,plant:{...base,name:'Saved valid A'}},bad={at:1709000020000,plant:{...base,name:'Old unsupported B',rigs:[{inv:'retired',bat:'sb3pro'}]}}
  await p.evaluate(([k,value])=>localStorage.setItem(k,JSON.stringify(value)),[key,[good,bad]])
  await f('.l-jump').selectOption('6')
  await shot('before-save')
  const count=await p.locator('#solar-lab .l-file').count()
  record('valid-copy-visible-with-obsolete-peer',count>=1,{count})
  await tap('header [data-act="save"]');await shot('after-save')
  const kept=await p.evaluate(k=>JSON.parse(localStorage[k]).map(x=>x.plant.name),key)
  record('valid-copy-retained',kept.includes(good.plant.name)&&kept.includes(bad.plant.name),{kept})
  if(await f('[data-act="delete:1709000000000"]').isVisible()){
   await tap('[data-act="delete:1709000000000"]');await tap('[data-act="delete:1709000000000"]')
   const deleted=await p.evaluate(k=>JSON.parse(localStorage[k]).map(x=>x.plant.name),key)
   record('selective-delete-retains-unsupported',deleted.length===2&&!deleted.includes(good.plant.name)&&deleted.includes(bad.plant.name),{deleted})
  }
  await p.evaluate(k=>localStorage.setItem(k,'{broken'),key)
  await tap('header [data-act="save"]')
  const raw=await p.evaluate(k=>localStorage.getItem(k),key)
  record('corrupted-list-protected',raw==='{broken',{raw:raw.slice(0,42),message:await f('output').textContent()})
  await shot('broken-protected')
  await p.evaluate(k=>localStorage.removeItem(k),key)
  await open(3,'{')
  record('corrupt-draft-fallback',!!(await draft()).cursor.live,{message:await f('output').textContent()})
  await shot('corrupt-draft')
  const single={...base,site:'pitch',rigs:base.rigs.slice(0,1),home:base.home.map((a,i)=>({...a,level:i===1?1:0}))}
  await open(1,single);await cam('home');await audit('single-two-floors');await shot('single-home')
  if(await f('#v-floor').isVisible()){
   await tap('#v-floor');await shot('single-upstairs')
   const room=await f('.v-field').boundingBox()
   events.length=0
   await p.touchscreen.tap(room.x+room.width*.35,room.y+room.height*.36);await delay(380)
   const selected=await p.evaluate(()=>document.activeElement.name)
   record('upstairs-tv-selected',selected==='mode1',{selected,events:events.slice()})
   await shot('tv-tapped')
   if(await f('.v-study').isVisible()){
    await f('select[name=mode1]').selectOption('on')
    await f('input[name=power1]').fill('415')
    await tap('.v-study button[type=submit]');await ready(1)
    const saved=(await draft()).rigs[0].study
    record('upstairs-tv-applied',saved?.home?.[0]?.w===415,{saved,load:await f('[data-val=load]').textContent()})
   }
   await tap('#v-floor')
  }
  await resize(320,640);await audit('single-320');await shot('single-320')
  await cam('battery');await fieldTap('picker-320')
  await f('#b-find').fill('hb4020ac');await tap('[data-pick=hb4020ac]');await ready(1);await shot('swapped-320')
  const swapped=(await draft()).rigs[0]
  record('single-swap-study',swapped.bat==='hb4020ac'&&swapped.study?.home?.[0]?.w===415,{swapped})
  await open(1)
  const back=(await draft()).rigs[0]
  record('relaunch-single',JSON.stringify(swapped)===JSON.stringify(back),{back})
 }
 try{
  await open(3)
  const base=await draft()
  record('clean-start',base.rigs.length===3&&base.cursor.live,{batteries:base.rigs.map(r=>r.bat),home:base.home})
  const fourOnly=process.argv.includes('--four')
  if(!fourOnly)await touchAndStorage(base)
  else await resize(320,640)
  const four={...base,rigs:[...base.rigs,{...base.rigs[0],bat:''}]}
  await open(4,four);await audit('four-320');await shot('four-320')
  await cam('battery');await fieldTap('picker-four-320');await audit('picker-four-320-layout')
  await tap('[data-target="3"]');await f('#b-find').fill('hb4020ac');await tap('[data-pick=hb4020ac]');await ready(4)
  await shot('swapped-four-320')
  const changes=(await draft()).rigs.map(r=>r.bat)
  record('swap-fourth-only',changes.join(',')==='sb3pro,sb4pro,sf2400acplus,hb4020ac',{changes})
  const target=await f('[data-slot="3"]').evaluate(e=>{
   const r=e.getBoundingClientRect(),m=e.closest('main').getBoundingClientRect()
   return {top:Math.round(r.top),bottom:Math.round(r.bottom),visibleTop:Math.round(m.top),visibleBottom:Math.round(m.bottom)}
  })
  record('swap-target-in-view',target.top>=target.visibleTop-1&&target.bottom<=target.visibleBottom+1,target)
  if(target.bottom>target.visibleBottom+1){
   await f('[data-slot="3"]').scrollIntoViewIfNeeded()
   await shot('swapped-four-320-scrolled')
  }
  await tap('#b-undo');await ready(4)
  const undo=(await draft()).rigs.map(r=>r.bat)
  record('undo-fourth-only',undo.join(',')==='sb3pro,sb4pro,sf2400acplus,',{undo})
  if(!fourOnly)for(const [w,h] of [[356,640],[390,844],[667,375],[768,1024],[1112,720]]){
   await resize(w,h);await cam('installation');await audit('four-'+w);await shot('four-'+w)
  }
  record('runtime',!errors.length&&!network.length,{errors,network})
  if(reports.some(r=>!r.ok))process.exitCode=1
 }catch(e){await shot('failed').catch(()=>{});record('failed',false,e.stack);process.exitCode=1}
 finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
