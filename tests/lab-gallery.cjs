const {chromium}=require('playwright')
const f=require('fs'),p=require('path'),url=require('url'),assert=require('node:assert/strict')
const root=p.resolve('research/labor27/views');f.mkdirSync(root,{recursive:true})
const game=process.env.SOLAR_HTML||'web-trial-20261225/Labor.html'
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true})
 try{
  for(const [w,h] of [[1440,810],[390,844],[320,640],[768,1024],[667,375],[1024,680]]){
   const ctx=await b.newContext({viewport:{width:w,height:h},offline:true,hasTouch:w<=768,isMobile:w<=768})
   const page=await ctx.newPage(),error=[],outside=[]
   page.on('pageerror',err=>{console.error(err.message);error.push(err.message)})
   page.on('request',req=>{if(/^https?:/.test(req.url()))outside.push(req.url())})
   await page.goto(url.pathToFileURL(p.resolve(game)).href)
   page.setDefaultTimeout(4500)
   const click=async selector=>page.locator(selector).first().click()
   const shot=async label=>{await page.evaluate(()=>document.fonts.ready);await page.screenshot({path:p.join(root,w+'-'+label+'.jpg'),quality:88})}
   await page.locator('.landing [data-do=labor]').waitFor()
   await shot('menu')
   await click('[data-do=labor]')
   await page.locator('#solar-lab[open] h2').first().waitFor()
   const errors=[]
   for(const i of [0,1,2,3,4,5,6,7,8,9]){
     if(w<=740||i>=5)await page.locator('#solar-lab nav select:visible').selectOption(String(i))
     else await click('nav [data-act="tab:'+i+'"]')
     await page.locator('#solar-lab article').first().waitFor()
     if(i===1||i===5)await click('#solar-lab [data-act="'+(i===1?'edit':'source')+':1"]')
     const overflow=await page.locator('#solar-lab').evaluate(el=>[...el.querySelectorAll('main, .l-layout, .l-line, article, .l-grid, .l-config, header, .l-title, .l-common, .l-field, .l-id, .l-tabs, button')].filter(a=>a.offsetWidth&&a.scrollWidth>a.clientWidth+3).map(a=>a.className+':'+(a.scrollWidth-a.clientWidth)))
     if(overflow.length)errors.push([i,overflow])
     if(w>=1440||w<=390||i===0)await shot(i)
   }
   if(errors.length+error.length+outside.length)process.exitCode=1
   console.log(w,h,JSON.stringify(errors),error,outside)
   await ctx.close()
  }
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exit(1)})