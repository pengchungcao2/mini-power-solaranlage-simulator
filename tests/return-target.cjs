// Regression: back action on a text node in the offline lab must still
// close the dialog. Retargeted drag and pointer events must not halt play.
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const {resolve}=require('node:path')
async function run(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-webgl']})
 try{
  const page=await browser.newPage({viewport:{width:1366,height:768},hasTouch:true})
  const errors=[]
  page.setDefaultTimeout(12000)
  page.on('pageerror',err=>{errors.push(err.message);console.error(err.message)})
  await page.context().setOffline(true)
  await page.goto(pathToFileURL(resolve(process.argv[2]||'web-trial-20261225/Labor.html')).href)
  const open=page.locator('.landing [data-do=labor]'),lab=page.locator('#solar-lab')
  for(const mode of ['text','tap','keyboard','svg','click','text']){
   await open.click()
   await lab.waitFor({state:'visible'})
   const back=lab.locator('button[data-act=exit]:visible').first()
   await back.waitFor({state:'visible'})
   if(mode==='text'||mode==='svg')await back.evaluate((b,mode)=>{
    b.appendChild(document.createTextNode(' '))
    const node=mode==='svg'?b.querySelector('path,svg')||b:b.lastChild
    for(const type of ['dragstart','dragover','drop','dragend','click'])
     node.dispatchEvent(new MouseEvent(type,{bubbles:true,composed:true,cancelable:true}))
   },mode)
   else if(mode==='keyboard')await back.press('Enter')
   else if(mode==='tap')await back.tap()
   else await back.click()
   await page.waitForTimeout(100)
   assert.deepEqual(errors,[])
   await lab.waitFor({state:'detached'})
   assert.ok(await open.isVisible())
   console.log(mode,'returned')
  }
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
