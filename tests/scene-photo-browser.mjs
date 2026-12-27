// node tests/scene-photo-browser.mjs ordinary.html output-dir
// Validate the real download and the last WebGL-to-PNG copy, not a mock image.
import {chromium} from 'playwright'
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {mkdirSync,writeFileSync} from 'node:fs'
import {resolve} from 'node:path'
import {pathToFileURL} from 'node:url'
import sharp from 'sharp'

const [file,out]=process.argv.slice(2)
test('Ultra PNG is graded once after the final WebGL pass', {skip:!file&&'requires the ordinary HTML build and an output path'}, async()=>{
assert.ok(file&&out)
mkdirSync(out,{recursive:true})
const problems=[]
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
try{
 const p=await browser.newPage({locale:'de-DE',viewport:{width:920,height:620},offline:true,acceptDownloads:true})
 p.setDefaultTimeout(75000)
 p.on('pageerror',err=>problems.push(err.message))
 p.on('console',m=>{if(m.type()==='error')problems.push(m.text().slice(0,200))})
 await p.addInitScript(()=>localStorage.setItem('mp.solarwerk.display.v1',JSON.stringify({quality:'ultra',resolution:'auto'})))
 await p.goto(pathToFileURL(resolve(file)).href,{waitUntil:'domcontentloaded'})
 for(const action of ['free','quickStart','photo']){
  await p.locator('[data-do='+action+']').first().click()
  console.log(action)
 }
 await p.locator('[data-do=savePhoto]').waitFor()
 const source=await p.evaluate(()=>{
  const world=document.querySelector('#world'),proto=CanvasRenderingContext2D.prototype,draw=proto.drawImage
  window.copies=[]
  proto.drawImage=function(image,...args){
   const result=draw.call(this,image,...args)
   if(image===world){
    const c=document.createElement('canvas')
    c.width=image.width;c.height=image.height
    draw.call(c.getContext('2d'),image,0,0)
    window.copies.push({filter:this.filter,raw:c.toDataURL(),filtered:this.canvas.toDataURL()})
   }
   return result
  }
  return {quality:world.dataset.quality,shadow:world.dataset.shadowSize,width:world.width,height:world.height}
 })
 const [download]=await Promise.all([p.waitForEvent('download'),p.locator('[data-do=savePhoto]').click()])
 const path=resolve(out,'photo.png')
 await download.saveAs(path)
 const copies=await p.evaluate(()=>window.copies)
 assert.equal(copies.length,1)
 const {filter,raw,filtered}=copies[0]
 const decode=s=>sharp(Buffer.from(s.split(',')[1],'base64')).removeAlpha().raw().toBuffer()
 const photo=await sharp(path).removeAlpha().raw().toBuffer()
 const original=await decode(raw),reference=await decode(filtered)
 assert.equal(Buffer.compare(photo,reference),0)
 assert.equal(photo.length,source.width*source.height*3)
 assert.equal(source.quality,'ultra')
 assert.equal(source.shadow,'2048')
 assert.equal(filter,'saturate(1.06)')
 let changed=0
 for(let i=0;i<photo.length;i+=3)if(photo[i]!==original[i]||photo[i+1]!==original[i+1]||photo[i+2]!==original[i+2])changed++
 assert.ok(changed>source.width*source.height*.05)
 assert.deepEqual(problems,[])
 const report={...source,filter,changed,filename:download.suggestedFilename(),copies:copies.length,problems}
 console.log(report)
 writeFileSync(resolve(out,'photo.json'),JSON.stringify(report,null,2))
}finally{await browser.close()}
})
