// Standalone visual check. Render each new model with the real room renderer,
// without writing a game bundle or starting a server.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {build}=require('esbuild')
const root=path.resolve(__dirname,'..')
const base=path.join(root,'research/garage27')
async function preview(){
 const code=fs.readFileSync(path.join(root,'src/living.js'),'utf8')+`
 import * as THREE from 'three'
 import {applianceGroups} from './appliance-catalogue.js'
 const renderer=new THREE.WebGLRenderer({antialias:true,preserveDrawingBuffer:true})
 renderer.setSize(300,300)
 const items=[]
 for(const [name,ids] of Object.entries(applianceGroups).slice(6,9)){
  const heading=document.createElement('h2');heading.textContent=name;document.body.append(heading)
  for(const id of ids){
   const card=document.createElement('div')
   const scene=new THREE.Scene()
   scene.background=new THREE.Color(0xe4ebe7)
   scene.add(new THREE.HemisphereLight(0xfffaf3,0xe5eaff,1.8))
   const sun=new THREE.DirectionalLight(0xfff5dc,2.4)
   sun.position.set(1,2.5,2);scene.add(sun)
   const model=new THREE.Group()
   const signals=[]
   newAppliance(model,id,(make,color)=>{const mesh=make();mesh.material=color;signals.push(mesh)})
   scene.add(model)
   const bounds=new THREE.Box3().setFromObject(model,true)
   const target=bounds.getCenter(new THREE.Vector3())
   const span=bounds.getSize(new THREE.Vector3()).length()*.53
   const camera=new THREE.OrthographicCamera(-span,span,span,-span,.01,20)
   camera.position.copy(target).add(new THREE.Vector3(1.7,2.35,4));camera.lookAt(target)
   renderer.render(scene,camera)
   const still=document.createElement('canvas');still.width=still.height=300
   const ctx=still.getContext('2d')
   ctx.drawImage(renderer.domElement,0,0)
   const pixels=ctx.getImageData(0,0,300,300).data
   let visible=0
   for(let j=0;j<pixels.length;j+=4)if(Math.abs(pixels[j]-pixels[0])>6)visible++
   const title=document.createElement('span');title.textContent=furniture[id][0]
   const watts=document.createElement('strong');watts.textContent=furniture[id][1]+' W'
   card.append(still,title,makeIcon(symbols[id]),watts);document.body.append(card)
   items.push({id,visible,lights:signals.length})
  }
 }
 window.preview=items`
 const result=await build({stdin:{contents:code,resolveDir:path.join(root,'src')},bundle:true,format:'iife',
  write:false,platform:'browser',loader:{'.jpg':'empty','.hdr':'empty'},target:'es2021'})
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
 try{
  const page=await browser.newPage({viewport:{width:1548,height:920},offline:true})
  const errors=[]
  page.on('pageerror',err=>errors.push(err.message))
  await page.setContent('<!doctype html><meta charset="utf-8"><style>body{display:grid;grid-template-columns:repeat(9,1fr);margin:0;padding:16px;gap:8px;background:#fcfbf7;color:#152e2c;font:14px Arial}h2{grid-column:span 9;margin:12px 0 2px;font-size:20px}div{background:white;border:1px solid #dfe5df;text-align:center;border-radius:10px;overflow:hidden;padding-bottom:8px}canvas{width:100%;display:block}span{display:block;font-weight:bold;font-size:13px;margin:9px auto 6px}svg{width:16px;height:16px;vertical-align:text-bottom;margin-right:5px}strong,svg{color:#26716e}</style><body></body>')
  await page.addScriptTag({content:result.outputFiles[0].text})
  assert.deepEqual(errors,[])
  const samples=await page.evaluate(()=>window.preview)
  assert.equal(samples.length,27)
  for(const a of samples)assert.ok(a.visible>1000&&a.lights,JSON.stringify(a))
  fs.mkdirSync(base,{recursive:true})
  await page.screenshot({path:path.join(base,'devices.png'),fullPage:true})
  console.log(samples.length+' WebGL appliance models with live indicators rendered')
 }finally{await browser.close()}
}
preview().catch(err=>{console.error(err);process.exitCode=1})
