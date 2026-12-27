const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const url=pathToFileURL(path.resolve(process.argv[2])).href,folder=path.resolve(process.argv[3])
fs.mkdirSync(folder,{recursive:true})
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 try{
  for(const width of [1440,320]){
   const page=await b.newPage({locale:'de-DE',offline:true,viewport:{width,height:width<760?744:810}})
   await page.addInitScript(()=>{const A=window.Audio;window.Audio=class extends A{constructor(...a){super(...a);window.mus=this}}})
   page.setDefaultTimeout(15000)
   const errors=[]
   page.on('pageerror',err=>errors.push(err.message))
   await page.goto(url)
   const open=()=>page.locator('[data-radio="open"]').first().click()
   await open()
   const songs=page.locator('.mp-tuner select[data-song]:visible')
   assert.equal(await songs.locator('option').count(),10)
   const seen=new Set()
   const playing=i=>page.waitForFunction(i=>window.mus?.dataset.track===String(i)&&!window.mus.paused&&window.mus.currentTime>.14&&window.mus.duration>95&&window.mus.loop,i)
   for(let i=0;i<=9;++i){
    if(i===0)await page.locator('[data-radio="play"]:visible').click()
    else await songs.selectOption(String(i))
    await playing(i)
    seen.add(await page.evaluate(()=>window.mus.src.slice(0,8000)))
   }
   await page.screenshot({path:path.join(folder,width+'-radio.jpg'),quality:92})
   assert.equal(seen.size,10)
   await page.keyboard.press('F5');await playing(0)
   await page.keyboard.press('F3');await playing(9)
   await page.keyboard.press('F6')
   assert.ok(await page.evaluate(()=>window.mus.paused))
   await page.reload();await open()
   assert.equal(await songs.inputValue(),'9')
   assert.ok(await page.evaluate(()=>!window.mus||window.mus.paused))
   console.log(width,'All ten playable, next/previous wrapped and last selection restored without autoplay')
   assert.deepEqual(errors,[])
   await page.close()
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
