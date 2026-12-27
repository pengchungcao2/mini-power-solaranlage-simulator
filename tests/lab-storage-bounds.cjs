// Test the packaged, offline simulator via the customer controls.
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs'), path=require('node:path')
const assert=require('node:assert/strict')
const file=process.env.SOLAR_RELEASE_FILE||path.resolve('web-trial-20261225/Labor.html')
const folder=process.env.SOLAR_EVIDENCE||path.resolve('tmp/storage-proof')
fs.mkdirSync(folder,{recursive:true})
async function verify(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl']})
 try{ for(const mobile of [false,true]){
 const p=await browser.newPage({viewport:mobile?{width:390,height:844}:{width:1440,height:900},isMobile:mobile,hasTouch:mobile})
 const errors=[]
 p.on('pageerror',err=>errors.push(err.message))
 p.on('request',req=>{if(/^https?:/.test(req.url())) errors.push('unexpected request')})
 p.setDefaultTimeout(7500)
 const q=s=>p.locator('#solar-lab '+s)
 const click=s=>q('[data-act="'+s+'"]').first().click()
 const select=(k,v)=>q('[data-k="'+k+'"]').selectOption(v)
 const tab=i=>mobile?select('sectionSmall',String(i)):i>=5?select('sectionTab',String(i)):click('tab:'+i)
 const snap=k=>p.screenshot({path:path.resolve(folder,(mobile?'phone':'desktop')+'-'+k+'.png')})
 try{
 await p.goto(pathToFileURL(file).href)
 await p.locator('.landing [data-do=labor]').click()
 await click('advanced')
 await tab(1)
 await select('rig.bat','sb4pro')
 for(const mode of ['dc','ac']){
  await select('rig.route',mode)
  await tab(5)
  const box=q('details[data-group="field-test"]')
  if(!(await box.evaluate(el=>el.open)))await box.locator('summary').click()
  const t=await box.innerText()
  assert.match(t,mode==='dc'?/77,00/:/73,50/)
  assert.doesNotMatch(t,mode==='ac'?/77,00/:/73,50/)
  const before=await p.evaluate(()=>localStorage.getItem('mp.solarwerk.test.1.auto'))
  await click('checkField:'+(mode==='dc'?0:1))
  const result=q('#l-field-result')
  await result.locator('.l-answer').waitFor()
  console.log(mobile,mode,await result.innerText())
  assert.equal(await p.evaluate(()=>localStorage.getItem('mp.solarwerk.test.1.auto')),before)
  assert.ok(await result.evaluate(el=>el.scrollWidth<=el.clientWidth+1))
  await snap(mode)
  await tab(1)
 }
 assert.deepEqual(errors,[])
 }catch(e){await snap('failure');throw e}
 await p.close()
 }}finally{await browser.close()}
}
verify().catch(e=>{console.error(e);process.exitCode=1})
