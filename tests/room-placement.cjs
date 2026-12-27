// Pass an independently bundled Web trial HTML and an output folder.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const html=pathToFileURL(path.resolve(process.argv[2])).href,dir=path.resolve(process.argv[3])
async function exercise(browser,w,h,diagram){
 const mobile=w<700,label=(diagram?'plan':'webgl')+w
 const ctx=await browser.newContext({viewport:{width:w,height:h},isMobile:mobile,hasTouch:mobile,offline:true})
 const page=await ctx.newPage(),errors=[]
 page.on('pageerror',e=>errors.push(e.message))
 page.setDefaultTimeout(15000)
 const shot=async n=>page.screenshot({path:path.join(dir,label+'-'+n+'.jpg'),quality:90})
 const go=async k=>{const el=page.locator('[data-do="'+k+'"]').first();await (mobile?el.tap():el.click())}
 const room=k=>go('room:'+k),map=page.locator('[data-room-floor]')
 const position=()=>map.locator('circle').evaluate(c=>[+c.getAttribute('cx')-c.ownerSVGElement.viewBox.baseVal.width/2,+c.getAttribute('cy')-c.ownerSVGElement.viewBox.baseVal.height/2])
 const point=(x,z)=>map.evaluate((m,[x,z])=>{
  const q=m.createSVGPoint();q.x=m.viewBox.baseVal.width/2+x;q.y=m.viewBox.baseVal.height/2+z
  const v=q.matrixTransform(m.getScreenCTM())
  return {x:v.x,y:v.y}
 },[x,z])
 const tap=async(x,y)=>mobile?page.touchscreen.tap(x,y):page.mouse.click(x,y)
 try{
  await page.goto(html+(diagram?'#plan':''))
  for(const k of ['free','house:family','demo','monitor:start','monitor:play','monitor:inside'])await go(k)
  await room('add')
  await page.selectOption('[data-home="kind"]','dish')
  await room('okAdd')
  await page.waitForTimeout(360)
  const previous=await position()
  const blocked=await point(-214,-185)
  await tap(blocked.x,blocked.y)
  assert.deepEqual(await position(),previous)
  assert.match(await page.innerText('.roomHint'),/Fernseher im Weg/)
  const conflict=await point(96,-96)
  await tap(conflict.x,conflict.y)
  assert.match(await page.innerText('.roomHint'),/Trennwand/)
  const valid=await point(-58,-3)
  await tap(valid.x,valid.y)
  const placed=await position()
  assert.ok(Math.abs(placed[0]+58)<7 && Math.abs(placed[1]+3)<7 && placed.every(n=>n%5===0))
  await room('snap');await room('right')
  assert.deepEqual(await position(),[placed[0]+1,placed[1]])
  await room('undo');assert.deepEqual(await position(),placed)
  await room('turn');assert.match(await page.innerText('.roomTarget'),/90°/)
  await room('turnBack');assert.match(await page.innerText('.roomTarget'),/· 0°/)
  await room('lift');await room('undo')
  assert.deepEqual(await position(),placed)
  await room('done')
  await room('move')
  const mark=await point(...placed),destination=await point(-164,-12)
  if(mobile){
   const dev=await ctx.newCDPSession(page)
   const touch=(type,p)=>dev.send('Input.dispatchTouchEvent',{type,touchPoints:p?[p]:[]})
   await touch('touchStart',mark)
   await touch('touchMove',destination)
   await shot('drag')
   await touch('touchEnd')
  }else{
   await page.mouse.move(mark.x,mark.y);await page.mouse.down()
   await page.mouse.move(destination.x,destination.y,{steps:5})
   await shot('drag')
   await page.mouse.up()
  }
  assert.ok(Math.abs((await position())[0]+164)<7)
  await page.keyboard.press('Control+z')
  assert.deepEqual(await position(),placed)
  await page.keyboard.press('r')
  assert.match(await page.innerText('.roomTarget'),/90°/)
  await page.keyboard.press('Escape')
  assert.equal(await map.count(),0)
  await room('move')
  assert.match(await page.innerText('.roomTarget'),/· 0°/)
  assert.deepEqual(await position(),placed)
  await page.waitForTimeout(400)
  // The footprint overlay and the plan must both follow a drag on the scene.
  const x=mobile?w*.49:w*.64,y=mobile?h*.35:h*.545
  await page.mouse.move(x,y);await page.mouse.down()
  await page.mouse.move(x-w*.07,y+h*.02,{steps:4})
  assert.ok(await page.locator('#hotspots polygon[stroke-width="2.5"]').count())
  assert.equal(await page.locator('[data-room-ghost]').getAttribute('width'),'76')
  await shot('scene')
  await page.mouse.up()
  assert.equal(await page.locator('#hotspots polygon[stroke-width="2.5"]').count(),0)
  await room('cancel')
  const savedFocus=await page.inputValue('[data-home="focus"]')
  await room('add');await page.selectOption('[data-home="kind"]','lamp');await room('okAdd')
  await room('lift')
  await room('cancel')
  assert.doesNotMatch(await page.innerText('[data-home="focus"]'),/Stehleuchte/)
  assert.equal(await page.inputValue('[data-home="focus"]'),savedFocus)
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth),false)
  assert.deepEqual(errors,[])
  console.log(label,'passed')
 }catch(e){await shot('failed');throw e}
 finally{await ctx.close()}
}
;(async()=>{
 fs.mkdirSync(dir,{recursive:true})
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader']})
 try{
  await exercise(b,320,568,true)
  await exercise(b,1280,720,false)
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
