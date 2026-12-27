// node tests/mppt-plan.cjs [390x844 844x390 ...]
// One ephemeral Chrome profile. The source bundle and isolated storage stay in memory.
const {chromium}=require('playwright')
const {buildSync}=require('esbuild')
const assert=require('node:assert/strict')
const {readFileSync,writeFileSync,mkdirSync}=require('node:fs')
const path=require('node:path')
process.chdir(path.join(__dirname,'..'))
const output='tmp/mppt-touch/'
mkdirSync(output,{recursive:true})
const file=process.env.SOLAR_RELEASE_FILE
const source=!file&&buildSync({entryPoints:['src/main.js'],bundle:true,format:'iife',platform:'browser',write:false,outfile:'volatile.js',loader:{'.jpg':'dataurl','.hdr':'dataurl','.wav':'dataurl','.mp3':'empty','.woff2':'dataurl','.svg':'dataurl'},target:'es2021',minify:true})
const html=file?readFileSync(file,'utf8'):readFileSync('index.html','utf-8')
 .replace('/*CSS*/',()=>source.outputFiles.find(x=>x.path.endsWith('.css')).text)
 .replace('/*GAME*/',()=>source.outputFiles.find(x=>x.path.endsWith('.js')).text.replace(/<\/script/gi,'<\\/script'))
const dimensions=process.argv.slice(2)
if(!dimensions.length)dimensions.push('390x844','844x390','1366x768')
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader','--mute-audio']})
 try{
  const p=await b.newPage({offline:true,viewport:{width:390,height:844},deviceScaleFactor:1,hasTouch:true,isMobile:true})
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
  p.setDefaultTimeout(25000)
  await p.route('**/*',r=>r.request().url()==='http://test.invalid/'?r.fulfill({contentType:'text/html',body:html}):r.abort())
  const button=k=>p.locator('[data-do="'+k+'"]').first()
  const tap=async k=>{await button(k).tap();console.log(k)}
  const phase=key=>p.locator('body[data-phase="'+key+'"]').waitFor({state:'attached'})
  const storage=file?'mp.solarwerk.webtrial.20261225.v1':'mp.solarwerk.europa.v1'
  const state=()=>p.evaluate(key=>JSON.parse(localStorage[key]).ongoing.free,storage)
  const result=[]
  const capture=async (name,expected)=>{
   await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(r)))))
   const report=await p.evaluate(()=>{
    const rect=el=>{const r=el.getBoundingClientRect();return {x:r.x,y:r.y,w:r.width,h:r.height}}
    const all=[...document.querySelectorAll('#hotspots .endpoint:not([hidden])')].map(e=>({label:e.textContent,...rect(e)}))
    const blocked=[...document.querySelectorAll('#ui .dock,#ui header,#ui .lens button')].map(e=>({label:e.dataset.do||e.tagName,...rect(e)}))
    const overlap=[]
    const overlaps=(a,b)=>a.x+a.w>b.x&&a.x<b.x+b.w&&a.y+a.h>b.y&&a.y<b.y+b.h
    all.forEach((a,i)=>{
     if(a.x<0||a.x+a.w>innerWidth||a.y<0||a.y+a.h>innerHeight)overlap.push(a.label+' outside')
     for(const b of [...all.slice(i+1),...blocked])if(overlaps(a,b))overlap.push(a.label+'/'+b.label)
    })
    return {all,overlap,total:document.querySelector('.bankTotal strong').textContent,rows:[...document.querySelectorAll('[data-mppt]')].map(b=>b.innerText)}
   })
   await p.screenshot({path:output+name+'.jpg',quality:92,timeout:45000})
   console.log(name,report.total,'overlap',report.overlap)
   assert.equal(report.rows.length,4)
   assert.equal(report.all.length,4,'Four junctions or one Y with two modules and one MPPT')
   assert.equal(report.all.filter(a=>/^Y[1-4]$/.test(a.label)).length,expected)
   result.push({name,...report})
  }
  try{
   await p.goto('http://test.invalid/')
   await p.locator('.landing').waitFor()
   await p.evaluate(()=>document.fonts.ready)
   await tap('free');await tap('house:family')
   if(await p.inputValue('[data-param=id]')!=='pitch')await p.selectOption('[data-param=id]','pitch')
   await tap('specs')
   await p.selectOption('[data-param=count]','8')
   await tap('launch');await phase('layout');await tap('confirmPlan');await phase('device')
   await tap('dev:solix4');await tap('inside:floor0');await phase('deviceXY')
   await tap('useXY');await phase('wire');await tap('autoPlan');await phase('wirePlan')
   const game=await state()
   assert.equal(game.custom.face,'floor0');assert.equal(game.plan.count,8);assert.equal(game.dev,'solix4')
   for(const dim of dimensions){
    if(!/^\d{3,4}x\d{3,4}$/.test(dim))throw Error('Use WIDTHxHEIGHT')
    const [width,height]=dim.split('x').map(Number)
    await p.setViewportSize({width,height})
    await tap('recenter')
    await capture('floor0-'+dim,4)
    await tap('focusRun:0')
    await capture('floor0-'+dim+'-detail',1)
    await tap('focusRun:all')
   }
   await tap('applyPlan');await phase('wire')
   const plan=await state()
   assert.deepEqual([...new Set(plan.cables)].sort(),[1,2,3,4])
   for(const key of [1,2,3,4])assert.equal(plan.cables.filter(c=>c===key).length,2)
   if(file){
    await tap('spot:AC')
    await phase('order')
    const {offer}=await state()
    assert.equal(offer.lengths.junctions.length,4)
    assert.equal(offer.items.filter(item=>item.branch===2)[0].qty,4)
    assert.equal(offer.cuts.length,4)
    assert.equal(offer.items.find(item=>item.sku==='31002').qty,8)
    await p.locator('[data-order=accept]').check()
    await tap('pay')
    await phase('dispatch')
    const delivered=(await state()).receipt
    assert.deepEqual(delivered.items,offer.items)
    await tap('readDispatch')
    await tap('arrived')
    for(let i=1;i<=4;i++){
     await tap('unbox')
     await p.waitForFunction(([k,n])=>JSON.parse(localStorage[k]).ongoing.free.opening===n,[storage,i],{timeout:55000})
    }
    await p.locator('[data-do="secure"]:enabled').first().waitFor()
    const detail=async (name,match)=>{
     const index=delivered.items.findIndex(match)
     assert.ok(index>=0,name+' missing from receipt')
     await tap('parcel:'+(delivered.items[index].group+1))
     await tap('goods:'+index)
     await p.waitForTimeout(1000)
     await p.screenshot({path:output+'shipped-'+name+'.jpg',quality:94,timeout:45000})
     if(p.viewportSize().width>=1000){
      const size=p.viewportSize()
      await p.setViewportSize({width:390,height:844})
      await p.waitForTimeout(650)
      await p.screenshot({path:output+'shipped-'+name+'-mobile.jpg',quality:94,timeout:45000})
      await p.setViewportSize(size)
     }
    }
    await detail('meter',x=>x.meter)
    await detail('splitter',x=>x.branch===2)
    await detail('mc4',x=>x.sku==='31002')
    assert.deepEqual((await state()).receipt,delivered)
    // Isolate the final wiring step from the mechanical mounting exercise.
    // Use this checkout's own paid receipt, design and device location.
    await p.evaluate(key=>{
     const data=JSON.parse(localStorage[key]),g=data.ongoing.free
     const {dev,loc,custom}=g.plan.design
     Object.assign(g,{phase:'wire',dev,loc,custom,assemblyDevice:true,assemblyVersion:3,readyAC:false,
      built:g.plan.layout.map(x=>({model:x.model,shade:0})),cables:Array(8).fill(null),bench:null})
     localStorage.setItem(key,JSON.stringify(data))
    },storage)
    await p.reload();await tap('free');await tap('resume:free')
    await phase('wire')
    const inspect=async name=>{
     await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))))
     await p.screenshot({path:output+name+'.jpg',quality:90,timeout:45000})
    }
    for(const port of [...new Set(plan.cables)]){
     await tap('branchLead:2')
     if(port===plan.cables[0])await inspect('mounted-Y')
     await tap('attachLead')
     if(port===plan.cables[0])await inspect('mounted-MPPT')
     await tap('spot:'+port)
     await p.waitForFunction(([k,n])=>JSON.parse(localStorage[k]).ongoing.free.cables.filter(x=>x===n).length===2,[storage,port])
    }
    const installed=await state()
    assert.deepEqual(installed.cables,plan.cables)
    assert.ok(installed.readyAC)
    await inspect('mounted-done')
   }
   assert.deepEqual(errors,[])
   writeFileSync(output+'floor0.json',JSON.stringify({cables:plan.cables,result},null,2))
   assert.deepEqual(result.flatMap(v=>v.overlap),[])
  }catch(e){
   await p.screenshot({path:output+'failure.jpg',quality:86,timeout:45000}).catch(()=>{})
   console.log((await p.locator('#ui').innerText()).slice(0,350))
   throw e
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
