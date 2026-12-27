// Offline art check against the trial file. Add --plan to use Canvas 2D
// or --mobile for a narrow viewport. All actions use the game's buttons.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const path=require('node:path'),fs=require('node:fs'),{pathToFileURL}=require('node:url')
const mobile=process.argv.includes('--mobile'),plan=process.argv.includes('--plan')
const file=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Labor-Live-Test.html'))
const prefix=path.join(path.resolve(process.env.SOLAR_EVIDENCE||path.join(__dirname,'../web-trial-20261225/evidence/house-exterior')),
 (mobile?'phone':'desktop')+'-'+(plan?'2d':'gl')+'-')
fs.mkdirSync(path.dirname(prefix),{recursive:true})
async function run(){
 const browser=await chromium.launch({channel:'chrome',headless:true,args:plan?['--disable-webgl']:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
 const p=await browser.newPage({viewport:mobile?{width:390,height:844}:{width:1400,height:890},isMobile:mobile,hasTouch:mobile})
 const net=[],errors=[],shots=[]
 p.setDefaultTimeout(45000)
 p.on('dialog',dlg=>dlg.accept())
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
 p.on('console',m=>{if(m.type()==='error'){errors.push(m.text());console.error(m.text().slice(-600))}})
 p.on('request',req=>{if(/^https?:/.test(req.url()))net.push(req.url())})
 const click=a=>p.locator('[data-do="'+a+'"]').first().click()
 const hd=a=>p.locator('[data-hd="'+a+'"]').first().click()
 const shot=async label=>{
  // The trial draws software frames at up to 25 Hz. Wait for the settled
  // preview before capturing, including on narrow, high-refresh displays.
  await p.waitForTimeout(300)
  await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
  await p.screenshot({path:prefix+label+'.jpg',quality:94})
  const preview=p.locator('.hd-preview')
  if(await preview.count()){
   const area=await preview.boundingBox()
   assert.ok(area?.width>80&&area?.height>80,'Visible preview for '+label)
   const clip={x:Math.ceil(area.x),y:Math.ceil(area.y),width:Math.floor(area.width)-1,height:Math.floor(area.height)-1}
   const bytes=await p.screenshot({clip})
   const previous=shots.at(-1)
   if(previous)assert.equal(bytes.equals(previous.bytes),false,'No visible change between '+previous.label+' and '+label)
   shots.push({label,bytes,area})
  }
  assert.deepEqual(errors,[])
  console.log(label)
 }
 const set=async (key,name)=>{
  const id='finish:'+key+':'+name
  await hd(id)
  assert.equal(await p.getAttribute('[data-hd="'+id+'"]','aria-pressed'),'true')
 }
 try{
  await p.context().setOffline(true)
  await p.goto(pathToFileURL(file).href)
  await click('free')
  await p.locator('#loading').waitFor({state:'hidden'})
  const renderer=await p.getAttribute('body','data-renderer')
  assert.equal(renderer,plan?'canvas2d':'webgl2-lite')
  await click('house:family')
  await click('houseStudio')
  await hd('tab:outside')
  await shot('family')
  await set('facade','klinker');await shot('brick')
  await set('roof','terracotta');await shot('clay')
  await set('frame','anthracite');await shot('dark-trim')
  await set('facade','holz');await shot('timber')
  await set('exterior','ivory');await shot('ivory')
  await set('roof','slate');await set('frame','oak');await shot('slate')
  await hd('apply')
  assert.equal(await p.inputValue('[data-param=facade]'),'holz')
  await shot('saved')
  await click('houseStudio');await hd('tab:outside')
  for(const key of ['facade:holz','exterior:ivory','roof:slate','frame:oak'])
   assert.equal(await p.getAttribute('[data-hd="finish:'+key+'"]','aria-pressed'),'true')
  await set('facade','putz')
  await hd('cancel')
  assert.equal(await p.inputValue('[data-param=facade]'),'holz')
  for(const type of ['duplex','bungalow','apartment']){
   await click('house:'+type)
   await click('houseStudio')
   await hd('tab:outside')
   if(type==='bungalow')await set('facade','holz')
   if(type==='apartment')await set('exterior','sand')
   await set('roof','brown');await set('frame','white')
   await shot(type)
   await hd('cancel')
  }
  assert.deepEqual(net,[])
  assert.deepEqual(errors,[])
  fs.writeFileSync(prefix+'result.json',JSON.stringify({renderer,errors,net,shots:shots.map(({label,area})=>({label,area}))},null,2))
 }catch(e){console.error((await p.locator('body').innerText()).slice(-400));await p.screenshot({path:prefix+'error.jpg'});throw e}
 finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
