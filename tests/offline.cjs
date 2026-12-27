const {spawn}=require('node:child_process'),{once}=require('node:events'),{chromium}=require('playwright')
const assert=require('node:assert/strict')
;(async()=>{
 const child=spawn(process.execPath,['serve.mjs'],{windowsHide:true,env:{...process.env,PORT:'0'}})
 let browser
 try{
  const [msg]=await once(child.stdout,'data')
  const url=msg.toString().match(/http:\/\/127\.0\.0\.1:\d+\//)[0]
  browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader']})
  const page=await browser.newPage({viewport:{width:375,height:720},isMobile:true,hasTouch:true})
  const faults=[]
  page.setDefaultTimeout(16000)
  page.on('pageerror',err=>faults.push(err.message))
  page.on('response',resp=>{if(resp.status()>=400)faults.push(resp.status()+' '+resp.url())})
  await page.goto(url);await page.waitForSelector('.landing')
  await page.evaluate(async()=>{await navigator.serviceWorker.ready})
  await page.waitForFunction(()=>!!navigator.serviceWorker.controller)
  await page.context().setOffline(true)
  await page.reload();await page.waitForSelector('.landing')
  await page.tap('[data-do="demo"]');await page.waitForSelector('#sunclock')
  await page.fill('#sunseek','0');assert.equal(await page.innerText('#sunac'),'0 W')
  await page.tap('[data-do="home"]')
  assert.equal(await page.title(),'Mini Power Solaranlage Simulator 2027')
  await page.tap('[data-do="free"]');await page.tap('[data-do="specs"]');await page.tap('[data-do="launch"]')
  await page.waitForSelector('#coords')
  assert.deepEqual(faults,[])
  console.log('Offline cache, reload, midnight playback, planner: PASS')
 }finally{if(browser)await browser.close();child.kill()}
})().catch(err=>{console.error(err);process.exitCode=1})
