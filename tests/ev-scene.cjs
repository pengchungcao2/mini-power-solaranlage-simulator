// Offline comparison of the EV states with the stock camera, lighting and weather.
// Run from the project directory with node tests/ev-scene.cjs
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const {chromium}=require('playwright'),{build}=require('esbuild')
const folder=path.resolve('research/labor27/check-3d-access/ev-scene')
const loader={'.jpg':'dataurl','.hdr':'dataurl','.wav':'dataurl','.woff2':'dataurl','.svg':'dataurl'}
const fixture=`
 import {sceneFor,getRenderer,initialCamera} from './src/lab-scene.js'
 import {defaultLab} from './src/lab-project.js'
 import {compare} from './src/lab-energy.js'
 import {spatialPlan} from './src/lab-spatial.js'
 import {garageLayout,mountGarage} from './src/lab-garage-scene.js'
 import catalog from './src/lab-catalog.json'
 import * as T from 'three'
 const gl=getRenderer(),views=[]
 gl.setPixelRatio(1);gl.info.autoReset=false
 document.body.append(gl.domElement)
 function project(site,n){
   const c=site==='pitch'?6:site==='flat'?4:2
   const p={...defaultLab(catalog),site,panels:Array.from({length:c},()=>({wp:500})),tilt:site==='wall'?90:site==='flat'?15:30}
   p.ev={...p.ev,enabled:true,mode:'fixed',capacity:60,initial:50,target:80}
   p.rigs=['sb3pro','sb4pro','sf2400acplus'].slice(0,n).map(bat=>({...p.rigs[0],bat,route:'ac'}))
   return p
 }
 window.layouts=()=>Object.fromEntries(['pitch','flat','wall','balcony','garden','fence'].map(site=>{
   const plan=spatialPlan(project(site,1)),original=JSON.stringify(plan),layout=garageLayout(plan)
   if(!layout||original!==JSON.stringify(plan))throw Error('Layout failure at '+site)
   if(mountGarage(null,plan,{ev:{enabled:false}})!==null)throw Error('Garage should be optional')
   const full={...plan,objects:[{x:0,z:0,w:100,d:100,y:.02}]}
   if(garageLayout(full)!==null)throw Error('Garage overlapped an occupied plot')
   for(const count of [2,6,12,24]){
    const alt=spatialPlan({...project(site,1),panels:Array.from({length:count},()=>({wp:500}))})
    const {bay}=garageLayout(alt)
    if(!bay||!Number.isFinite(bay.x+bay.z))throw Error('Missing layout at '+site+count)
    for(const panel of alt.panels){
     const low=panel.y-.5*panel.h*Math.abs(Math.sin(panel.tilt*Math.PI/180))
     if(low<2&&Math.abs(panel.x-bay.x)<(panel.w+bay.w)*.5&&Math.abs(panel.z-bay.z)<(bay.d+panel.h*Math.abs(Math.cos(panel.tilt*Math.PI/180)))*.5)throw Error('Module intersection')
    }
   }
   return [site,{...layout,width:plan.house.width}]
 }))
 function createView(p,i,run){
   const el=document.createElement('article')
   el.innerHTML='<div class="v-field"><div class="v-pins"></div></div><b data-val="soc"></b><div data-val="garage"></div><b data-val="grid"></b><b data-val="direction"></b>'
   return sceneFor(el,p,i,run)
 }
 window.meter=()=>{
   const p=project('pitch',1)
   // Keep the solar surplus available after charging ends in this fixture.
   p.rigs=[defaultLab(catalog).rigs[0]]
   p.home=[];p.exportLimit=800
   Object.assign(p.ev,{leave:420,back:660,days:7,km:21})
   const run=compare(p,catalog).runs[0]
   const q=createView(p,0,run)
   try{
    for(let day=156;day<215;day++){
     const step=run.curve(day).findIndex(x=>x.feed>.5&&x.grid>.5&&x.evW>.5)
     if(step<0)continue
     const frame=q.update({day,step},{...initialCamera(),view:'garage'},.6)
     const x=frame.trace,hud=q.el.querySelector('[data-val="garage"]').textContent
     const direction=q.el.querySelector('[data-val="direction"]').textContent
     const grid=q.el.querySelector('[data-val="grid"]').textContent
     const fmt=new Intl.NumberFormat('de-DE',{maximumFractionDigits:0})
     if(direction!=='Bezug / Abgabe'||grid!==fmt.format(x.grid)+' / '+fmt.format(x.feed)+' W')throw Error('Missing import/export values')
     return {day,step,direction,grid,hud,importW:x.grid,exportW:x.feed}
    }
    throw Error('No mixed interval in summer charge fixture')
   }finally{q.dispose()}
 }
 let loaded=''
 window.capture=async function(options){
   const {w=1000,h=650,n=1,site='pitch',view='garage',step=142,pitch=0,turn=0,zoom=1,weather='clear',state='charge'}=options
   if(loaded!==site+n){
    for(const q of views)q.dispose()
    views.length=0
    const p=project(site,n),result=compare(p,catalog)
    for(let i=0;i<n;i++)views.push(createView(p,i,result.runs[i]))
    loaded=site+n
    await Promise.race([new Promise(res=>{T.DefaultLoadingManager.onLoad=res}),new Promise(res=>setTimeout(res,340))])
   }
   gl.setSize(w*n,h,false)
   const cam={...initialCamera(),view,turn,pitch,zoom,weatherFX:weather}
   gl.setScissorTest(false);gl.setClearColor(0,0);gl.clear(true,true,true);gl.setScissorTest(true)
   gl.info.reset()
   const states=[]
   for(let i=0;i<n;i++){
    const q=views[i],mode=Array.isArray(state)?state[i]:state
    const frame=q.update({day:mode==='actual'?0:165,step},cam,.45)
    let hud
    if(mode==='actual'){
     hud=q.el.querySelector('[data-val="garage"]').textContent
     if(!hud.startsWith(frame.trace.evAway?'Unterwegs':'Zu Hause')||hud.includes('–')||!hud.endsWith(' W PV'))throw Error('Missing HUD: '+hud)
    }else{
     const f={...frame,trace:{...frame.trace,evAway:mode==='away',evW:mode==='charge'?3680:0},outage:mode==='outage'}
     q.garage.update(f,cam,.45)
    }
    q.orient(cam,w/h,.45,true)
    const root=q.garage.root,car=root.getObjectByName('E-Auto')
    const cord=root.getObjectByName('Ladekabel'),loop=root.getObjectByName('Kabelhalter')
    const port=root.getObjectByName('Ladebuchse'),led=root.getObjectByName('Ladestatus').material.color
    const charging=mode==='charge'||mode==='actual'&&frame.trace.evW>.5
    if((led.g>led.b)!==charging||mode==='outage'&&led.b>.04)throw Error('Unexpected charge indicator')
    if(port.visible!==Boolean(car.visible&&mode!=='outage'))throw Error('Port light mismatch')
    if(car.visible!==(mode==='actual'?!frame.trace.evAway:mode!=='away')||cord.visible!==car.visible||loop.visible===car.visible)throw Error('Inconsistent plug')
    if(view==='garage'&&q.pick(0,0,cam))throw Error('Click-through in garage')
    if(root.visible===['battery','panels','home'].includes(view))throw Error('View mismatch')
    states.push({car:car.visible,plugged:cord.visible,loop:loop.visible,status:'#'+led.getHexString(),hud})
    gl.setViewport(i*w,0,w,h);gl.setScissor(i*w,0,w,h)
    gl.render(q.scene,q.eye)
   }
   gl.setScissorTest(false)
   const {calls,triangles}=gl.info.render
   return {frame:gl.domElement.toDataURL('image/jpeg',.965),stats:{calls,triangles,states}}
 }
`
;(async()=>{
 fs.mkdirSync(folder,{recursive:true})
 const source=await build({stdin:{contents:fixture,resolveDir:process.cwd()},loader,bundle:true,write:false,platform:'browser',format:'iife',target:'es2021',minify:true,plugins:[{name:'fixture',setup(b){
  b.onLoad({filter:/lab-scene\.js$/},args=>{
   return {contents:fs.readFileSync(args.path,'utf8')+'\nexport {sceneFor,getRenderer}'}
  })
 }}]})
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-gpu','--use-angle=d3d11']})
 try{
  const page=await browser.newPage({offline:true,viewport:{width:1366,height:768}})
  const errors=[]
  page.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
  page.on('console',m=>{if(m.type()==='error'){errors.push(m.text());console.error(m.text().slice(-1100))}})
  await page.setContent('<!doctype html><meta charset=utf-8><body></body>')
  await page.addScriptTag({content:source.outputFiles[0].text})
  const layouts=await page.evaluate(()=>window.layouts()),stats={}
  const meter=await page.evaluate(()=>window.meter())
  console.log(meter)
  console.table(Object.fromEntries(Object.entries(layouts).map(([k,{x,z,yaw,side,screen}])=>[k,{x,z,yaw,side,screen}])))
  for(const [id,options] of Object.entries({
   charging:{state:'actual',step:0},gone:{state:'actual',step:90},back:{state:'actual',step:210},
   day:{},home:{view:'house'},away:{state:'away'},night:{step:276},side:{turn:29,pitch:-12,zoom:.78},
   narrow:{w:272,h:370},behind:{turn:145},toward:{turn:-113},blackout:{state:'outage',step:276},
   front:{turn:-32,pitch:-12,zoom:.74},rain:{weather:'rain'},snow:{weather:'snow'},
   pv:{view:'panels'},inside:{view:'home'},equipment:{view:'battery'},
   compare:{n:3,w:408,h:300,state:['charge','idle','away']},
   apartment:{site:'balcony'},shed:{site:'flat'},yard:{site:'garden'},fence:{site:'fence'},wall:{site:'wall'}
  })){
   if(process.argv[2]&&!new RegExp(process.argv[2]).test(id))continue
   const result=await page.evaluate(a=>window.capture(a),options)
   fs.writeFileSync(path.join(folder,id+'.jpg'),Buffer.from(result.frame.split(',')[1],'base64'))
   stats[id]=result.stats
   if(id==='charging'||id==='back')assert.match(stats[id].states[0].hud,/Zu Hause.*3\.680 W/)
   if(id==='gone')assert.match(stats[id].states[0].hud,/Unterwegs.*0 W/)
   fs.writeFileSync(path.join(folder,'stats.json'),JSON.stringify({errors,stats,layouts,meter},null,2))
   console.log(id,result.stats.calls,result.stats.triangles)
  }
  assert.deepEqual(errors,[])
 }finally{await browser.close()}
})().catch(err=>{console.error(err.message?.slice(0,1900));process.exitCode=1})
