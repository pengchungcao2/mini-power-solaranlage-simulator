// Run against the exact standalone release. Use only a temporary profile.
const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
const url=pathToFileURL(path.resolve(process.env.SOLAR_RELEASE_FILE||'web-trial-20261225/Labor.html')).href
const dimensions=[[320,568],[360,740],[390,844],[412,915],[768,1024],[568,320],[667,375],[844,390],[1024,768],[1280,720],[1366,768],[1920,1080],[2560,1080]]
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,chromiumSandbox:true,args:['--disable-webgl','--mute-audio']})
 try{
  const p=await b.newPage({offline:true})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('request',req=>{if(/^https?:/.test(req.url()))errors.push(req.url())})
  const control=name=>p.locator('[data-do="'+name+'"]:visible').first()
  await p.goto(url+'#plan')
  await control('free').waitFor()
  await p.evaluate(()=>document.fonts.ready)
  const check=async stage=>{
   for(const [width,height]of dimensions){
    await p.setViewportSize({width,height})
    const issues=await p.evaluate(async()=>{
     await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))
     const elements=[...document.querySelectorAll('.trial .brand, .trial h1,.gameMenu button, .mp-onair, #quickSlot, #ui header .back, #ui header .toolbar button, #ui .dock, #overlay .sheet')].filter(el=>el.offsetWidth)
     const issues=[]
     for(let [i,e]of elements.entries()){
      const a=e.getBoundingClientRect(),key=e.dataset.do||e.id||e.className
      if(a.left<-.5||a.right>innerWidth+.5||a.bottom>innerHeight+.5||a.top<-.5||e.scrollWidth-e.clientWidth>3)issues.push([key,'bounds',a.toJSON(),e.scrollWidth])
      for(const partner of elements.slice(i+1)){
       if(e.closest('#ui')!==partner.closest('#ui'))continue
       const b=partner.getBoundingClientRect()
       if(Math.min(a.bottom,b.bottom)-Math.max(a.top,b.top)>.5&&Math.min(a.right,b.right)-Math.max(a.left,b.left)>.5)issues.push([key,partner.dataset.do||partner.className])
      }
     }
     return issues
    })
    if(issues.length)errors.push([stage,width,issues])
   }
   await p.setViewportSize({width:390,height:844})
  }
  await check('home')
  await p.keyboard.press('ArrowDown')
  assert.equal(await p.evaluate(()=>document.activeElement?.dataset.do),'free')
  await p.keyboard.press('ArrowDown')
  await p.keyboard.press('Enter')
  await control('job:fence').waitFor()
  await check('career')
  await control('home').click()
  await control('saves').click()
  assert.equal(await p.locator('.saveRow').count(),10)
  await check('saves')
  await p.keyboard.press('Escape')
  await control('free').click()
  await control('house:duplex').click()
  await check('plan')
  await control('quickStart').click()
  await control('pause').click()
  await p.locator('#overlay .pause').waitFor()
  await p.locator('#overlay [data-do="home"]').click()
  await p.locator('#quickSlot').waitFor()
  await check('resume')
  await p.locator('#quickSlot').selectOption({value:'free:0'})
  await control('pause').waitFor()
  assert.deepEqual(errors,[])
  console.log('PASS',dimensions.length,'viewports × 5 menus, keyboard, 10 slots, pause, autosave, quick load, no requests')
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
