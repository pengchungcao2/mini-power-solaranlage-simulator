const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('node:url'),path=require('node:path')
const folder=process.argv[2];require('fs').mkdirSync(folder,{recursive:true})
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-gpu','--use-angle=d3d11','--disable-dev-shm-usage']})
 try{for(const phone of [false,true]){
 const ctx=await b.newContext({viewport:phone?{width:390,height:844}:{width:1440,height:900},isMobile:phone,hasTouch:phone,offline:true})
 const p=await ctx.newPage(),error=[],outside=[]
 p.on('pageerror',e=>error.push(e.message))
 p.on('request',req=>{if(/^https?:/.test(req.url()))outside.push(req.url())})
 p.setDefaultTimeout(7500)
 const sel=k=>p.locator('[data-do="'+k+'"]').first()
 const act=k=>phone?sel(k).tap():sel(k).click()
 const val=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.webtrial.20261225.v1']).ongoing.free)
 const state=async()=>{await p.waitForTimeout(300);return (await val()).plan.layout}
 const shot=async label=>{await p.waitForTimeout(520);await p.screenshot({path:path.join(folder,(phone?'mobile-':'desktop-')+label+'.jpg'),quality:92})}
 const touch=phone?await ctx.newCDPSession(p):null
 async function drag(x,y,dx,dy,shift=false){
  if(shift)await p.keyboard.down('Shift')
  if(phone){
   for(let j=0;j<=7;j++){
    const type=j===0?'touchStart':j===7?'touchEnd':'touchMove'
    const touchPoints=j===7?[]:[{x:Math.round(x+dx*j/6),y:Math.round(y+dy*j/6)}]
    await touch.send('Input.dispatchTouchEvent',{type,touchPoints})
    await p.waitForTimeout(34)
   }
  }else{
   await p.mouse.move(x,y);await p.mouse.down();await p.mouse.move(x+dx,y+dy,{steps:6});await p.mouse.up()
  }
  if(shift)await p.keyboard.up('Shift')
  await p.waitForTimeout(370)
 }
 try{
 await p.goto(pathToFileURL(path.resolve(process.env.SOLAR_HTML||'web-trial-20261225/Labor.html')).href)
 await act('free');await act('house:family')
 if(await p.inputValue('[data-param=id]')!=='pitch')await p.selectOption('[data-param=id]','pitch')
 await act('specs');await p.selectOption('[data-param=count]','2')
 await act('launch');await p.waitForSelector('body[data-phase="layout"]',{state:'attached'})
 await p.waitForTimeout(660);await shot('start')
 const start=await state()
 console.log('before',phone,start)
 const [x,y,dx,dy,err]=phone?[170,280,-42,-23,5]:[905,450,-102,-54,12]
 await drag(x,y,dx,dy)
 const separated=await state()
 console.log('separate',phone,separated)
 assert.ok(separated[0].u<start[0].u-.6&&separated[0].v>.27)
 assert.equal(await sel('confirmPlan').isEnabled(),true)
 await shot('apart')
 await drag(x+dx,y+dy,-dx-err,-dy+2)
 const check=async()=>{
  const result=await state()
  console.log('joined',result)
  assert.ok(Math.abs(result[0].u-start[0].u)<1e-6&&Math.abs(result[0].v)<1e-6)
  assert.deepEqual(result[1],start[1]);assert.equal(await sel('confirmPlan').isEnabled(),true)
  assert.match(await p.locator('#layoutMsg').innerText(),/4 Endklemmen.*2 Mittelklemmen/)
 }
 await check()
 await shot('joined')
 await act('undo')
 const history=await state()
 assert.deepEqual(history,separated)
 await act('join');await check()
 if(!phone){
  await drag(x,y,-err,2,true)
  const free=await state()
  console.log('Shift',free)
  assert.ok(free[0].u<start[0].u-.097&&free[0].u>start[0].u-.16)
  await act('join')
  await check()
 }
 await act('snapmode');assert.equal((await val()).snap,false)
 await drag(x,y,dx,dy)
 await drag(x+dx,y+dy,-dx-err,-dy+2)
 const manual=await state()
 assert.ok(manual[0].u<start[0].u-.097)
 await act('join');await check()
 await act('home');await p.reload();await act('free');await act('resume:free')
 await check()
 await act('confirmPlan')
 assert.equal(await p.getAttribute('body','data-phase'),'device')
 console.log('PASS',phone?'mobile':'desktop')
 assert.deepEqual(error,[]);assert.deepEqual(outside,[])
 }catch(e){await shot('failed');throw e}
 await ctx.close()
 }}finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})
