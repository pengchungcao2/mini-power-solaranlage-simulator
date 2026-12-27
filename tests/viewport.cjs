const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader']})
 const errors=[]
 const sizes=[[320,568],[568,320],[690,960],[768,1024],[844,390],[360,740],[1024,768]]
 try{
  const p=await b.newPage({viewport:{width:980,height:700}})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,200))})
  const click=a=>p.locator('[data-do="'+a+'"]').first().click()
  await p.goto(pathToFileURL(path.resolve('Solarwerk-Europa.html')).href)
  await p.waitForSelector('.landing');await p.evaluate(()=>document.fonts.ready)
  let checked=0
  for(let j=0;j<7;j++){
   await click('demo');await p.waitForSelector('.sunpanel')
   const title=await p.innerText('.back strong')
   const initial=await p.locator('.sunrows b').allTextContents()
   assert.ok(initial.length&&initial.every(n=>parseInt(n)>0))
   for(let [width,height] of sizes){
    await p.setViewportSize({width,height})
    const state=await p.evaluate(async()=>{
     await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(resolve))))
     const dock=document.querySelector('.sunpanel')
     const r=dock.getBoundingClientRect()
     const pins=[...document.querySelectorAll('.powerPin')].map(e=>e.getBoundingClientRect())
     const clash=(p,q)=>!(p.left>=q.right||p.right<=q.left||p.top>=q.bottom||p.bottom<=q.top)
     const issue=pins.findIndex((a,k)=>!a.width||a.left<0||a.right>innerWidth||a.top<0||a.bottom>innerHeight||clash(a,r)||pins.slice(k+1).some(q=>clash(a,q)))
     return {w:dock.scrollWidth-dock.clientWidth,issue,vals:[...document.querySelectorAll('.powerPin strong')].map(e=>e.textContent),
       coords:[r,...pins].map(x=>[x.left,x.top,x.right,x.bottom].map(Math.round))}
    })
    if(state.w>1||state.issue>=0||state.vals.join()!==initial.join()){
     errors.push({title,width,...state})
     await p.screenshot({path:'research/qa2026/view-'+j+'-'+width+'.jpg'})
    }
    checked++
   }
   await click('home')
   if(j<6)await click('next')
  }
  console.log(checked+' viewports checked, '+errors.length+' failures')
  if(errors.length){console.log(JSON.stringify(errors.slice(0,8)));process.exitCode=1}
 }finally{await b.close()}
})()