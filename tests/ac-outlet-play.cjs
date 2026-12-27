const {chromium}=require('playwright')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const path=require('node:path')
const assert=require('node:assert/strict')
// Local offline browser coverage for the planner, independent of the renderer.
// SOLAR_RELEASE_FILE points at any freshly bundled Web test edition.
// Check a planned AC point and a point first chosen at cable review.
const dir=path.resolve(process.env.SOLAR_EVIDENCE||path.join(__dirname,'../tmp/ac-live'))
fs.mkdirSync(dir,{recursive:true})
const source=path.resolve(process.env.SOLAR_RELEASE_FILE||path.join(__dirname,'../web-trial-20261225/Mini-Power-Solaranlage-Simulator-2027-Web.html'))
const webgl=process.argv.includes('--3d')
async function main(){
 const b=await chromium.launch({channel:'chrome',headless:true,args:webgl?['--use-angle=swiftshader','--enable-unsafe-swiftshader']:['--disable-webgl']})
 const widthFilter=Number(process.argv.find(arg=>/^\d+$/.test(arg)))
 const sizes=[[1440,900],[390,844]].filter(([width])=>!widthFilter||width===widthFilter)
 assert.ok(sizes.length)
 try{for(const [width,height] of sizes){
  const mobile=width<820,c=await b.newContext({viewport:{width,height},isMobile:mobile,hasTouch:mobile,offline:true})
  const p=await c.newPage();p.setDefaultTimeout(40000)
  const errors=[]
  p.on('pageerror',err=>errors.push(String(err)+err.stack?.slice(0,200)))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,200))})
  const click=async selector=>mobile?p.locator(selector).tap():p.locator(selector).click()
  const shot=async label=>{await p.waitForTimeout(140);await p.screenshot({path:dir+'/'+width+'-'+label+'.png'})}
  const hd=a=>click('[data-hd="'+a+'"]')
  const field=k=>p.locator('[data-hd-field="'+k+'"]')
  const input=async (k,v)=>{await field(k).fill(v);await field(k).blur()}
  const coord=async (x,z)=>await p.locator('[data-hd-map]').evaluate((el,[x,z])=>{const q=new DOMPoint(x,z).matrixTransform(el.getScreenCTM());return [q.x,q.y]},[x,z])
  const tap=async (x,z)=>{const a=await coord(x,z);if(mobile)await p.touchscreen.tap(...a);else await p.mouse.click(...a)}
  const clean=async()=>{assert.equal(await p.locator('.hd-error').count(),0,await p.locator('.hd-status').innerText());assert.deepEqual(errors,[])}
  try{
   await p.goto(pathToFileURL(source).href)
   assert.equal(await p.locator('[data-do=houseStudio],[data-do=quickStart]').count(),0)
   await click('[data-do=free]')
   await p.locator('[data-do=houseStudio]').waitFor()
   await shot('free')
   const go=key=>click('[data-do="'+key+'"]')
   const state=()=>p.evaluate(()=>Object.keys(localStorage).map(k=>k.startsWith('mp.solarwerk.')&&JSON.parse(localStorage[k]).ongoing?.free).find(Boolean))
   await go('house:'+(mobile?'apartment':'family'))
   if(!mobile){
    await go('houseStudio');await hd('tool:outlet');await tap(-215,130)
    await field('acFloor').selectOption('1');await input('acHeight','112')
    await hd('undo');await hd('redo');await clean()
    assert.equal(await field('acHeight').inputValue(),'112')
    await shot('floor');await hd('apply')
   }
   await go('quickStart')
   const game=await state()
   if(!mobile){
    const original=game.plan.houseDesign.outlet
    assert.equal(original.level,1)
    assert.equal(original.height,112)
   }
   await go('confirmPlan');await go(mobile?'dev:hms':'dev:solix4')
   if(game.plan.id==='pitch'){await go('custom');await go('useXY')}
   else await go('spot:1')
   await go('autoPlan');await go('applyPlan');await shot('wire')
   const before=await state()
   const wireText=()=>p.locator('[data-do=reviewAC]').innerText()
   const old=await wireText()
   await go('planConnection')
   await field('acSide').selectOption('left');await clean();await hd('cancel')
   assert.deepEqual((await state()).plan.houseDesign,before.plan.houseDesign)
   assert.equal(await wireText(),old)
   await go('planConnection')
   await field('acSide').selectOption('back')
   await input('acHeight','145');await clean()
   const quote=await p.locator('.hd-ac-quote b').innerText()
   await shot('edit');await hd('apply')
   const pt=(await state()).plan.houseDesign.outlet
   assert.equal(pt.side,'back');assert.equal(pt.height,145)
   const amount=await wireText()
   assert.notEqual(amount,old)
   await shot('revised')
   await go('spot:AC')
   await shot('order')
   const offer=(await state()).offer
   const ac=offer.items.filter(item=>item.label.startsWith('AC-Leitung'))
   assert.equal(ac.length,1);const metres=offer.lengths.net
   assert.equal(ac[0].qty,Math.max(1,Math.ceil(metres*2)/2))
   assert.equal(ac[0].cents,ac[0].qty*100)
   assert.ok(quote.includes(metres.toFixed(2).replace('.',',')),quote+' = '+metres)
   await p.locator('[data-order=accept]').check();await go('pay')
   await p.locator('body[data-phase="dispatch"]').waitFor({state:'attached'})
   const paid=await state()
   assert.equal(paid.receipt.cents,offer.cents)
   assert.deepEqual(paid.plan.houseDesign.outlet,pt)
   await p.reload();await p.locator('[data-do=free]').waitFor()
   assert.deepEqual((await state()).plan.houseDesign.outlet,pt)
   assert.deepEqual(errors,[])
   console.log(width,game.plan.id,old,amount,quote,JSON.stringify(pt),paid.receipt.cents,'OK')
  }catch(e){await shot('failed');console.error(errors,(await p.locator('body').innerText()).slice(-800));throw e}
  finally{await c.close()}
 }}finally{await b.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1})

