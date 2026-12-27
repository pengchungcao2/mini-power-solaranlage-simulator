// Render the permanent placement and its portable comparison using their
// actual scene builders. No main HTML, storage, network or server.
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const {build}=require('esbuild'),{chromium}=require('playwright')
const root=path.resolve(__dirname,'..')
const streamOnly=process.argv.includes('--stream5000')
const sample=`
 import * as T from 'three'
 import {defaultPlan} from './src/rules.js'
 import {ensure} from './src/layout.js'
 import {facadeMaterials} from './src/art.js'
 import {surfaces} from './src/surfaces.js'
 import {equipmentInstance} from './src/atelier3d.js'
 import {installedDevice,installedPose} from './src/retrofit-layout.js'
 import {spatialFromGame} from './src/lab-spatial.js'
 import {equipment,conductors} from './src/lab-estate.js'
 facadeMaterials()
 const renderer=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true})
 renderer.setSize(520,312)
 const results=[]
 for(const [dev,pack,count,second,hub] of ${streamOnly} ? [
  ['eco5',null,0],['eco5','stream5000',1],['eco5','stream5000',2],['eco5','stream5000',1,'eco5','gateway']
 ] : [
  ['solix','bp2700',1,'solix4','dock'],['eco5','stream5000',1,'eco5','gateway'],['eco',null,0,'eco','cable'],
  ['hiAC','hb4020s',2],['zen','ab2000l',2],['solix4','bp5000',5,'solix','dock']]){
  const plan={...defaultPlan('pitch'),flow:1}
  ensure(plan)
  const history=Array.from({length:count},()=>({kind:'pack',pack}))
  if(hub)history.push({kind:'parallel',dev:second,hub,hosts:[0,1,0,1]})
  const g={dev,plan,built:plan.layout.map(x=>({model:x.model})),cables:[3,2,4,1],ac:true,loc:2,retrofit:{history}}
  const d=installedDevice(g),{pose}=installedPose(g,surfaces(plan),d),snapshot=spatialFromGame(g)
  const scene=new T.Scene(),eye=new T.OrthographicCamera(-1,1,.6,-.6,.01,18)
  scene.background=new T.Color(0xe4ebe7)
  scene.add(new T.HemisphereLight(0xfffaf3,0xe5eaff,2.1))
  const sun=new T.DirectionalLight(0xfff5dc,2.5)
  sun.position.set(1,2.5,2);scene.add(sun)
  const web=equipmentInstance(scene,pose,d)
  const cab=new T.Group(),loom=new T.Group()
  scene.add(cab,loom)
  const rig=equipment(cab,{installed:!!snapshot.rig,usable:9,b:{id:'stream5000'},has:true,integrated:true},snapshot)
  rig.hardware.update({trace:{stored:4.5,charge:500}})
  conductors(loom,snapshot,rig,false)({view:'battery',trace:{ac:400}})
  const labIds=[rig.battery.userData.id,rig.aux?.userData.id,rig.hub?.userData.id]
  if(!!rig.aux!==!!second||!!rig.hub!==!!snapshot.rig?.box)throw Error('Missing secondary or hub')
  if(dev==='eco5'){
   scene.updateMatrixWorld(true)
   const head=web.getObjectByName('Tower · STREAM 5000')||web.children[0]
   const bounds=new T.Box3().setFromObject(head,true)
   const size=bounds.getSize(new T.Vector3())
   const near=(a,b)=>Math.abs(a-b)<.00001
   if(!near(size.x,.295)||!near(size.y,.489+count*.519)||!near(size.z,.298)||!near(bounds.min.y,snapshot.battery.y))
    throw Error('Web case dimensions or feet changed '+JSON.stringify({size,y:bounds.min.y}))
   const other=new T.Box3().setFromObject(rig.battery,true)
   if(bounds.min.distanceTo(other.min)>.00001||bounds.max.distanceTo(other.max)>.00001)throw Error('Lab geometry differs')
  }
  if((rig.battery.userData.columns[0].packs.length)!==count)throw Error('Bad pack count')
  if(rig.aux?.userData.columns[0].packs.length)throw Error('Packs assigned twice')
  for(const name of ['Web','Labor']){
   web.visible=name==='Web'
   cab.visible=loom.visible=!web.visible
   const span=Math.max(pose.size.width*.67,pose.size.height*1.1,.60)
   eye.zoom=1/span
   eye.position.copy(pose.center).add(new T.Vector3(1.38,1.52,4.6))
   eye.lookAt(pose.center);eye.updateProjectionMatrix()
   renderer.render(scene,eye)
   const card=document.createElement('div')
   const c=document.createElement('canvas');c.width=520;c.height=312
   c.getContext('2d').drawImage(renderer.domElement,0,0)
   card.append(c,name+' · '+d.short+(dev==='eco5'?' · '+Math.round((.489+count*.519)*1000)+' mm'+(hub?' + Gateway':''):hub?' + '+rig.aux.userData.id:''))
   document.body.append(card)
  }
  const alt=equipment(new T.Group(),{b:{id:'sb3pro'},integrated:true,has:true},snapshot)
  if(alt.aux||alt.hub||alt.rig||alt.battery.userData.columns[0].packs.length)throw Error('Stale hardware in comparison')
  alt.hardware.dispose()
  results.push(labIds)
  rig.hardware.dispose()
 }
 window.results=results
`
async function run(){
 const bundle=await build({stdin:{contents:sample,resolveDir:root},bundle:true,format:'iife',platform:'browser',write:false,
  loader:{'.jpg':'empty','.hdr':'empty'},plugins:[{name:'expose-equipment',setup(b){
   b.onLoad({filter:/[\\/]art\.js$/},args=>({contents:fs.readFileSync(args.path,'utf8')+'\nexport {facadeMaterials}'}))
   b.onLoad({filter:/[\\/]lab-estate\.js$/},args=>({contents:fs.readFileSync(args.path,'utf8')+'\nexport {equipment,conductors}'}))
  }}]})
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--use-angle=swiftshader','--enable-unsafe-swiftshader']})
 try{
  const page=await browser.newPage({viewport:{width:1440,height:670},offline:true})
  const errors=[]
  page.on('pageerror',err=>errors.push(err.stack))
  await page.setContent('<!doctype html><meta charset=utf-8><style>body{display:grid;grid-template-columns:repeat(4,1fr);margin:0;padding:12px;gap:8px;font:14px Arial;text-align:center;color:#1f494a}div{padding-bottom:6px}canvas{width:100%;margin-bottom:4px}</style><body></body>')
  await page.addScriptTag({content:bundle.outputFiles[0].text})
  assert.deepEqual(errors,[])
  const results=await page.evaluate(()=>window.results)
  assert.equal(results.length,streamOnly?4:6)
  console.log(results)
  const output=streamOnly?'stream5000.png':'installed.png'
  if(streamOnly)await page.setViewportSize({width:1720,height:606})
  await page.screenshot({path:path.join(root,'research/garage27',output),fullPage:true})
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
