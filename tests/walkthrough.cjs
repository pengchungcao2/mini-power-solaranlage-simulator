const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('url'),path=require('path')
;(async()=>{
let b=await chromium.launch({channel:'chrome',headless:true,args:['--mute-audio','--enable-unsafe-swiftshader','--disable-dev-shm-usage']})
const p=await b.newPage({viewport:{width:1440,height:900}})
let errors=[]
p.setDefaultTimeout(23000)
p.on('pageerror',e=>{errors.push(e.message);console.log('error',e.message,e.stack?.slice(0,250))})
p.on('console',e=>{if(e.type()==='error')console.log(e.text().slice(0,170))})
const sel=a=>'button[data-do="'+a+'"]'

const fs=require('node:fs/promises')
const crypto=require('node:crypto')
const filename='Solarwerk-Europa.html'
const hash=crypto.createHash('sha256').update(await fs.readFile(filename)).digest('hex')
const wait=ms=>p.waitForTimeout(ms)
const phase=a=>p.waitForSelector('body[data-phase="'+a+'"]',{state:'attached'})
const click=async(a,linger=790)=>{
 const el=p.locator(sel(a)).first()
 await el.hover();await wait(190)
 await el.click({delay:94})
 await wait(linger)
}
const state=()=>p.evaluate(()=>JSON.parse(localStorage['mp.solarwerk.europa.v1']).ongoing.free)
const choose=(k,v)=>p.selectOption('[data-ui="'+k+'"]',String(v))
const field=async(k,n)=>{
 const el=p.locator('[data-world="'+k+'"]')
 await el.fill(String(n))
 await el.press('Tab')
}
const session=await p.context().newCDPSession(p),frames=[],book=[]
function mark(action){book.push({action,i:frames.length})}
async function dragTo(x,y,face){
 await click('scanFace',1080)
 const pin=await p.locator('.dragZone').evaluate(e=>[parseFloat(e.style.left),parseFloat(e.style.top)])
 await p.mouse.move(...pin)
 await wait(260);await p.mouse.down()
 mark('drag '+face)
 await p.mouse.move(x,y,{steps:11})
 await wait(880)
 console.log('holding',await p.locator('.dragZone').innerText())
 await p.mouse.up()
 await wait(990)
 const rec=await state()
 console.log('device',JSON.stringify(rec.custom))
 assert.equal(rec.custom.face,face)
 assert(!await p.isDisabled(sel('useXY')))
}
try{
 await p.goto(pathToFileURL(path.resolve(filename)).href)
 await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)
 await p.locator(sel('free')).click()
 await p.selectOption('[data-param=model]','aiko')
 await p.locator(sel('launch')).click()
 await phase('layout')
 await wait(820)
 assert.deepEqual((await state()).plan.scenery,[])
 // Only the local, headless game tab is captured. This cursor is visible
 // in the walkthrough to make the movements intelligible without voice.
 await p.evaluate(()=>{
  const dot=document.createElement('span')
  dot.style.cssText='pointer-events:none;position:fixed;z-index:1900;left:-42px;top:-42px;width:18px;height:18px;border:2px solid white;box-shadow:0 0 0 2px #12262a8c,0 1px 5px #0e22324d;border-radius:100%;transform:translate(-50%,-50%);background:rgba(255,195,66,.4);'
  document.body.appendChild(dot)
  addEventListener('pointermove',e=>{dot.style.left=e.clientX+'px';dot.style.top=e.clientY+'px'},true)
  addEventListener('pointerdown',()=>dot.style.background='#ffbb33',true)
  addEventListener('pointerup',()=>dot.style.background='rgba(255,195,66,.4)',true)
 })
 session.on('Page.screencastFrame',e=>{
  void session.send('Page.screencastFrameAck',{sessionId:e.sessionId}).catch(()=>{})
  frames.push({data:e.data,t:e.metadata.timestamp*1000})
 })
 await session.send('Page.startScreencast',{format:'jpeg',quality:94,maxWidth:1440,maxHeight:900,everyNthFrame:1})
 mark('empty');await wait(1150);await click('scenery',1040)
 for(const name of ['tree','pine','house','chimney','skylight']){
  mark(name)
  await click('addProp:'+name)
 }
 mark('street')
 await click('photo',1490)
 await p.locator('#photoMinute').fill('1030')
 await wait(1390)
 await click('shot:plot',1350)
 await click('leavePhoto',560)
 await click('finishPlot');await phase('layout')
 mark('choose')
 await click('trial',1190);await click('dev:hms4');await click('custom',410)
 await choose('face','wall');await field('u',170);await field('v',47)
 await wait(950)
 await dragTo(1214,347,'roof')
 await dragTo(1000,810,'ground')
 mark('rank')
 await click('scanFace')
 await click('compareFaces',520)
 await p.locator(sel('rankFace:roof')).hover();await wait(1310)
 await click('rankFace:roof',1470)
 const comparison=await p.innerText('#predictedLength')
 console.log('preview',comparison)
 assert(comparison.includes('→'))
 mark('cable')
 await click('useXY',2170);await phase('wire')
 const placed=await p.innerText('.taskmeta b')
 assert.equal(comparison.split('→').at(-1).trim(),placed)
 await click('spot:AC')
 await click('spot:✓',2060);await phase('summary')
 mark('photo')
 await click('photo',780);await click('shot:array',1680)
 await session.send('Page.stopScreencast')
 assert.deepEqual(errors,[])
 assert(frames.length>22)
 console.log('frames',frames.length,'time',Math.round((frames.at(-1).t-frames[0].t)/1000))
 await p.close()
 const playback=await b.newPage()
 // Encode native frames at their capture times. Shorten only long waits.
 const at=[0]
 for(let j=1;j<frames.length;j++)at[j]=at[j-1]+Math.min(1650,Math.max(1,frames[j].t-frames[j-1].t))
 const encoded=[]
 await playback.exposeFunction('keepBytes',s=>encoded.push(Buffer.from(s,'base64')))
 await playback.exposeFunction('nextFrame',i=>frames[i].data)
 const outcome=await playback.evaluate(async timeline=>{
  const c=document.createElement('canvas');c.width=1440;c.height=900
  const g=c.getContext('2d',{alpha:false})
  const stream=c.captureStream(0)
  const track=stream.getVideoTracks()[0]
  const recorder=new MediaRecorder(stream,{mimeType:'video/mp4;codecs=avc1.420028',videoBitsPerSecond:6800000})
  const chunks=[]
  recorder.ondataavailable=e=>e.data?.size&&chunks.push(e.data)
  const stop=new Promise((res,rej)=>{recorder.onstop=res;recorder.onerror=rej})
  const pause=n=>new Promise(r=>setTimeout(r,n))
  const get=async i=>{
   const data=await window.nextFrame(i)
   const image=new Image()
   image.src='data:image/jpeg;base64,'+data
   await image.decode()
   if(image.naturalWidth!==1440||image.naturalHeight!==900)throw Error('wrong resolution')
   return image
  }
  let pending=get(0)
  const present=img=>{g.drawImage(img,0,0);track.requestFrame()}
  recorder.start()
  const t0=performance.now()
  let previous
  for(let i=0;i<timeline.length;i++){
   const img=await pending
   if(i+1<timeline.length)pending=get(i+1)
   const due=t0+timeline[i]
   while(previous&&due-performance.now()>260){await pause(225);present(previous)}
   if(performance.now()<due)await pause(due-performance.now())
   present(img);previous=img
  }
  for(let i=0;i<5;i++){await pause(160);present(previous)}
  await pause(120);recorder.stop();await stop;track.stop()
  const blob=new Blob(chunks,{type:'video/mp4'})
  const buff=new Uint8Array(await blob.arrayBuffer())
  for(let i=0;i<buff.length;i+=393216){
   const parts=[]
   for(let j=i;j<Math.min(i+393216,buff.length);j+=8192)parts.push(String.fromCharCode(...buff.subarray(j,j+8192)))
   await window.keepBytes(btoa(parts.join('')))
  }
  return {bytes:blob.size,seconds:(performance.now()-t0)/1000}
 },at)
 const file='research/atelier/Solarwerk-Europa.mp4'
 const bytes=Buffer.concat(encoded)
 assert.equal(bytes.length,outcome.bytes);assert.equal(bytes.toString('utf8',4,8),'ftyp')
 await fs.writeFile(file,bytes)
 console.log('encoded',outcome)
 await fs.writeFile('research/atelier/recording.json',JSON.stringify({hash,comparison,placed,frames:frames.length,...outcome,chapters:book.map(r=>[r.action,at[r.i]/1000])},null,2))
 console.log('REPLAY OK')
}catch(e){console.error(e.stack);process.exitCode=1}finally{await b.close()}
})()
