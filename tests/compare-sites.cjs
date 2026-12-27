const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
let roof=process.argv.includes('pitch'),narrow=process.argv.includes('mobile'),p=await b.newPage({viewport:narrow?{width:390,height:844}:{width:1440,height:900},isMobile:narrow,hasTouch:narrow})
let errors=[]
p.setDefaultTimeout(23000)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
p.on('console',e=>{if(e.type()==='error')console.log(e.text().slice(0,170))})
const sel=a=>'button[data-do="'+a+'"]'
const click=async a=>{if(narrow)await p.locator(sel(a)).first().tap();else await p.locator(sel(a)).first().click()}
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const shot=async n=>{await p.waitForTimeout(520);await p.screenshot({path:'research/atelier/'+(narrow?'m-':'pc-')+n+'.jpg',quality:90});console.log(n,await p.locator('body').getAttribute('data-phase'))}
const val=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']))
const state=async()=> (await val()).ongoing.free
const boot=async()=>{await p.goto(pathToFileURL(path.resolve(process.env.SOLAR_TEST_HTML||'Solarwerk-Europa.html')).href);await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)}
const action=async (x,y,xx,yy)=>{
 if(!narrow){await p.mouse.move(x,y);await p.mouse.down();await p.mouse.move(xx,yy,{steps:5});await p.mouse.up()}
 else{
 const s=await p.context().newCDPSession(p)
 for(let [type,x1,y1] of [['touchStart',x,y],['touchMove',xx,yy],['touchEnd']]){
  await s.send('Input.dispatchTouchEvent',{type,touchPoints:type==='touchEnd'?[]:[{x:x1,y:y1}]})
 }
 await s.detach()
 }
 await p.waitForTimeout(125)
}

const choose=async(k,v)=>p.selectOption('[data-ui="'+k+'"]',String(v))
const field=async(k,n)=>{
 const el=p.locator('[data-world="'+k+'"]')
 await el.fill(String(n))
 await el.press('Tab')
}
const begin=async(id='pitch')=>{
 await boot()
 await click('free')
 if(id!=='pitch')await p.selectOption('[data-param=id]',id)
 if(id!=='fence')await p.selectOption('[data-param=model]','aiko')
 await click('launch');await phase('layout')
}
const tapAt=async(x,y)=>{if(narrow)await p.touchscreen.tap(x,y);else await p.mouse.click(x,y)}
const err=async e=>{console.log(e.message,e.stack.slice(0,535));await shot('failed');process.exitCode=1}
const noErrors=()=>assert.deepEqual(errors,[])


const buttons='[data-do^="rankFace:"]'
const list=async()=>{
 await click('scanFace')
 const count=await p.locator('[data-ui="face"] option').count()
 const time=Date.now()
 await click('compareFaces')
 await p.locator(buttons).first().waitFor({state:'visible'})
 const ms=Date.now()-time
 const items=await p.locator(buttons).evaluateAll(els=>els.map(e=>{
   const f=e.dataset.do.slice(9)
   return {id:f,title:e.innerText,off:e.disabled,m:parseFloat(e.querySelector('b').textContent.replace(',','.'))}
 }))
 assert.equal(items.length,count)
 const found=items.filter(k=>!k.off)
 assert(found.length>=8)
 for(let i=1;i<found.length;i++)assert(found[i].m>=found[i-1].m)
 console.log('choices',count,found.length,ms+'ms',found.map(z=>z.id+' '+z.m).join(', '))
 return found
}
const metre=s=>parseFloat(s.replace(',','.'))
try{
 await begin(narrow?'balcony':'pitch')
 await click('scenery')
 for(const kind of ['tree','house','skylight','chimney'])await click('addProp:'+kind)
 await click('finishPlot');await click('trial');await click('dev:solix');await click('custom')
 await choose('face','ground');await field('u',605);await field('v',-454)
 assert(!await p.isDisabled(sel('useXY')))
 const start=(await state()).custom
 await click('scanFace');await click('compareFaces')
 await click('scanFace')
 assert.deepEqual((await state()).custom,start)
 assert.equal(await p.locator(buttons).count(),0)
 const options=await list()
 await shot('rankings')
 if(!narrow){
  const first=p.locator(buttons+':enabled').first()
  await first.hover()
  const pin=p.locator('.surveyHint')
  await pin.waitFor({state:'visible'})
  assert.equal(await pin.innerText(),await first.getAttribute('data-site'))
  assert.match(await pin.innerText(),/^X .+ · Y .+ · Z /)
  await shot('ranking-pointer')
  assert.deepEqual((await state()).custom,start)
  await p.mouse.move(800,490)
  await pin.waitFor({state:'detached'})
 }
 if(narrow){
  const listRect=await p.locator('.rankList').boundingBox(),s=await p.context().newCDPSession(p)
  for(let i=0;i<7;i++){
   await s.send('Input.dispatchTouchEvent',{type:i?'touchMove':'touchStart',touchPoints:[{x:listRect.x+listRect.width*.53,y:listRect.y+listRect.height*(.91-.125*i)}]})
   await p.waitForTimeout(20)
  }
  await s.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]})
  await s.detach();await p.waitForTimeout(450)
  const scroll=await p.locator('.rankList').evaluate(e=>e.scrollTop)
  assert(scroll>60);assert.equal(await p.locator(buttons).count(),options.length)
  assert.deepEqual((await state()).custom,start)
  console.log('native swipe, no selection',scroll)
 }
 const chooseSite=async k=>{
  await click('rankFace:'+k.id)
  await p.waitForFunction(()=>document.querySelector('#predictedLength')?.innerText.includes('→'))
  const line=await p.innerText('#predictedLength')
  assert.equal(metre(line.split('→').at(-1)),k.m)
  assert.equal((await state()).custom.face,k.id)
  console.log('preview',k.id,line)
 }
 await chooseSite(options.at(-1))
 await click('findShort')
 assert.deepEqual((await state()).custom,start)
 const next=await list()
 assert.deepEqual(options,next)
 await chooseSite(next[0]);await shot('closest')
 const chosen=(await state()).custom
 await click('useXY');await phase('wire')
 assert.equal(metre(await p.innerText('.taskmeta b')),next[0].m)
 assert.deepEqual((await state()).custom,chosen)
 assert.equal((await state()).readyAC,true)
 await shot('handover')
 await click('undoPlan')
 assert.deepEqual((await state()).custom,start)
 await click('autoPlan');await click('applyPlan')
 await click('spot:AC');await click('spot:✓');await phase('summary')
 noErrors();console.log('FACE RANKS OK',narrow?'phone':'desktop')
}catch(e){await err(e)}finally{await b.close()}
})()
