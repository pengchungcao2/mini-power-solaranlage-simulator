// File-only regression check for title controls, 3D/2D startup, routing and context recovery.
const {chromium}=require('playwright')
const {writeFileSync,mkdirSync}=require('node:fs')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
process.chdir(__dirname)
const file=pathToFileURL(path.resolve(process.env.METER_CANDIDATE?'candidate.html':'Mini-Power-Solaranlage-Simulator-2027-Web.html')).href
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
 const errors=[],network=[],output=[]
 mkdirSync('evidence',{recursive:true})
 try{
  for(const plan of [true,false]){
   const p=await b.newPage({viewport:{width:1366,height:768}})
   p.setDefaultTimeout(14000)
   await p.context().setOffline(true)
   p.on('request',req=>{if(/^https?:/.test(req.url()))network.push(req.url())})
   p.on('pageerror',err=>errors.push(err.message))
   p.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,200))})
   const wait=s=>p.waitForSelector(s)
   const click=k=>p.locator('[data-do="'+k+'"]').first().click()
   const shot=async n=>{await p.waitForTimeout(300);await p.screenshot({path:'evidence/'+n+'.jpg',quality:90})}
   const phase=key=>p.waitForFunction(k=>document.body.dataset.phase===k,key)
   const key=k=>p.keyboard.press(k)
   await p.goto(file);await wait('.landing')
   const startup=await p.evaluate(()=>Math.round(performance.now()))
   assert.equal(await p.locator('.landing button').count(),5)
   assert.equal(await p.locator('.landing [data-do="saves"]').count(),1)
   assert.equal(await p.getAttribute('body','data-renderer'),null)
   if(plan){
    await key('2');assert.equal(p.url(),file+'#plan')
    await key('ArrowDown');await key('ArrowDown');await key('Enter')
    await wait('.jobs');await key('Enter');await wait('.studio');await key('Enter');await wait('[data-do=launch]');await key('Enter')
   }else{
    await key('2');assert.equal(p.url(),file+'#plan')
    await key('3');assert.equal(await p.evaluate(()=>location.hash),'')
    await key('Enter');await wait('.studio')
    await shot('roof-free')
    await click('specs');await click('launch')
   }
   await phase('layout');const renderer=await p.getAttribute('body','data-renderer')
   assert.equal(renderer,plan?'canvas2d':'webgl2-lite')
   if(!plan)await shot('roof-layout')
   await click('confirmPlan');await click(plan?'dev:hms':'dev:solix4')
   await click('spot:1');await click('autoPlan');await phase('wirePlan')
   await shot(plan?'2d-route':'roof-route')
   if(plan){
    const gold=await p.evaluate(()=>{
     const canvas=document.querySelector('#world'),ctx=canvas.getContext('2d')
     const pix=ctx.getImageData(0,0,canvas.width,canvas.height).data
     let n=0
     for(let i=0;i<pix.length;i+=4)if(pix[i]>230&&pix[i+1]>152&&pix[i+1]<210&&pix[i+2]<95)n++
     return n
    })
    assert.ok(gold>1200,'The recommended DC line must be visible, '+gold)
   }
   await click('applyPlan');await click('spot:AC');await phase('order')
   await p.check('[data-order="accept"]');await click('pay');await phase('dispatch')
   const state=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.webtrial.20261225.v1']))
   const saved=(await state()).ongoing[plan?'career':'free']
   assert.ok(saved.receipt.cents>0)
   if(!plan){
    await p.evaluate(()=>document.querySelector('#world').getContext('webgl2').getExtension('WEBGL_lose_context').loseContext())
    await wait('#tryPlan');await p.locator('#tryPlan').click();await p.waitForURL(file+'#plan')
    await wait('.landing');await click('free');await click('resume:free');await phase('dispatch')
    assert.equal(await p.getAttribute('body','data-renderer'),'canvas2d')
    assert.deepEqual((await state()).ongoing.free.receipt,saved.receipt)
   }
   output.push({renderer,startup,site:saved.plan.id,panels:saved.plan.count,paidCents:saved.receipt.cents,contextRecovery:!plan?'passed':'n/a'})
   await p.close()
  }
  assert.deepEqual(errors,[]);assert.deepEqual(network,[])
  const data={output,errors,network}
  writeFileSync('evidence/smoke.json',JSON.stringify(data,null,2))
  console.log(data)
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})

