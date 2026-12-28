// Build an offline edition without touching the parent project's sources or bundles.
import {build} from 'esbuild'
import {readFileSync as read, writeFileSync as write} from 'node:fs'
import {fileURLToPath} from 'node:url'
import {createRequire} from 'node:module'
import {basename} from 'node:path'
import {RGBELoader} from 'three/addons/loaders/RGBELoader.js'
import {FloatType} from 'three'
import {terrainTintBytes} from '../src/terrain.js'
const sharp=createRequire(import.meta.url)('sharp')
const cwd=process.cwd()
process.chdir(fileURLToPath(new URL('.',import.meta.url)))
const text=f=>read(f,'utf8').replace(/\r\n/g,'\n')
const target=process.argv.includes('--labor')?(process.argv.includes('--live-check')?'Labor-Live-Test.html':'Labor.html'):process.argv.includes('--overview')?'overview.html':process.argv.includes('--spielhaus')?'Spielhaus.html':process.argv.includes('--candidate')?'candidate.html':'Mini-Power-Solaranlage-Simulator-2027-Web.html'

// Keep HDR lighting, but resize the radiance map before embedding, in linear space.
function sky(path){
 const src=read(path)
 const {data,width,height}=new RGBELoader().setDataType(FloatType).parse(src.buffer.slice(src.byteOffset,src.byteOffset+src.length))
 const w=256,h=128,t=width/w,u=height/h
 const out=Buffer.alloc(4*w*h)
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  let a=0,b=0,c=0
  for(let j=0;j<u;j++)for(let i=0;i<t;i++){
   const k=((y*u+j)*width+x*t+i)*4
   a+=data[k];b+=data[k+1];c+=data[k+2]
  }
  const i=4*(y*w+x),exp=Math.ceil(Math.log2(Math.max(a,b,c,1e-12)/(t*u))),scale=255/(t*u*2**exp)
  out[i]=Math.round(a*scale);out[i+1]=Math.round(b*scale);out[i+2]=Math.round(c*scale);out[i+3]=128+exp
 }
 return Buffer.concat([Buffer.from('#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y '+h+' +X '+w+'\n'),out])
}

function adapt(path){
 const name=basename(path)
 let s=text(path)
 const patch=(a,b)=>{
  const was=s
  s=s.replace(a,()=>b)
  if(s===was)throw Error('Source changed in '+name+' near '+String(a).slice(0,100))
 }
 const meterModule="../web-trial-20261225/meter.js"
 if(name==='main.js'){
  s="import {connectDisplay,displayOptions,requestedQuality,setDisplayOption} from './display-settings.js'\n"+s
  s="import {meterChoice,meterGuide,openMeterChoice} from '"+meterModule+"'\nimport '../web-trial-20261225/meter.css'\n"+s
  patch("p.flow=1;p.street=", "p.meterId=other?.meterId;p.flow=1;p.street=")
  patch("go('confirmPlan','Technik und Leitungen'", "meterChoice(g,B)+go('confirmPlan','Technik und Leitungen'")
  patch("case 'device':return studioUI.devices(g)", "case 'device':return meterChoice(g,B)+studioUI.devices(g)")
  patch("case 'place':return H('Gerät platzieren'", "case 'place':return meterChoice(g,B)+H('Gerät platzieren'")
  patch("if(ph==='order')return bar+studioUI.shop(g)","if(ph==='meter')return bar+meterGuide(g,B)\n if(ph==='order')return bar+studioUI.shop(g)")
  patch("if(g.phase==='phone')g.phase='summary'", "if(g.phase==='phone')g.phase='summary'\n  if(g.phase==='order'&&g.offer?.meterLan==null)g.offer=quote(g.plan,g.dev,g.offer.lengths)")
  patch('const meterExercise=false','const meterExercise=true')
  patch("Object.assign(g,{receipt,arrival:0", "Object.assign(g,{receipt,smartPage:0,arrival:0")
  patch("if(w.walkActive){w.keys[key]=true;return}", text('meter-keys.js')+"\n if(w.walkActive){w.keys[key]=true;return}")
  patch("if(hold&&k!=='pause'", text('meter-actions.js')+"\n if(hold&&k!=='pause'")
  patch("mp.solarwerk.europa.v1","mp.solarwerk.webtrial.20261225.v1")
  // The workshop, shop and home menu are independent. Delay all 3D work until a selection.
  const controllers=[]
  for(const key of ['photo','sunView','workshop','monitor']){
   const decl=s.match(new RegExp('^const '+key+'=(.*)$','m'))[0]
   controllers.push(decl.slice(6))
   patch(decl,'')
  }
  patch("const w=makeWorld($('world'))","let w=null,photo,sunView,workshop,monitor,busy=false")
  patch('w.onDot(pickWorldDot)','')
  patch("w.recenter()}","w?.recenter()}")
  patch("w.setPhase(g,'home',true);render()","w?.renderer.discardDelivery();hs.replaceChildren();render()")
  patch(/function landing\(\)\{[\s\S]*?\n\}/,text('landing.js'))
  patch(`'<div class="toolbar">'+`,`'<div class="toolbar">'+B('try3D','3D','','round',false,'3D erneut versuchen')+`)
  patch('function route(a){',`function route(a){
 if(a==='try3D')return chooseGraphics('auto')`)
  patch("workshop.update(g)","workshop?.update(g)")
  patch("if(photo.actions(k,v)||workshop.controls(k,v))return",text('route-guard.js'))
  patch("function clearMovement(){for", "function clearMovement(){if(!w)return;for")
  s=s.replaceAll('w.walkActive','w?.walkActive')
  patch("addEventListener('keyup',e=>{w.keys","addEventListener('keyup',e=>{if(!w)return;w.keys")
  patch(/if\(screen==='home'&&\['ArrowLeft','ArrowRight'\].*$/m,text('keys.js'))
  patch("workshop.change(e.target)","workshop?.change(e.target)")
  patch("workshop.input(e.target)","workshop?.input(e.target)")

  patch("case 'demo':if(screen==='home')previewDay();break","case 'demo':if(screen==='home'||screen==='plan'){preview=Math.max(0,idx(p.id));previewDay()}break")
  patch("back('Karriere')","back('Herausforderung')")
  patch("Karriere: Erreiche","Herausforderung: Erreiche")
  patch("shop:'Werkstatt'","shop:'Münzen einlösen'")
  patch(/const tick=ms=>\{[\s\S]*$/,text('start.js').replace('/*controllers*/',()=>controllers.join('\n')))

 }
 if(name==='studio.js'){
  s="import {meterChoice} from '"+meterModule+"'\n"+s
  patch("H('Material prüfen')+", "H('Material prüfen')+meterChoice(g,B)+")
  patch("actionRow([street(p),B('streetView',g.wide?'Haus zeigen':'Straßenansicht','Map')])","actionRow([street(p),B('streetView',g.wide?'Haus zeigen':'Straßenansicht','Map')])+(work?'':B('demo','Sonnenlauf ansehen','SunMedium','bare'))")
 }
 if(name==='world.js'){
  s="import {resizeDisplay,displayShadow,sampleDisplay} from './display-settings.js'\n"+s
  s="import {trialRenderer,queueTrial,warmTrial} from '../web-trial-20261225/renderer.js'\n"+s
  patch(/const renderer=new T.WebGLRenderer\(.+\)/, "const renderer=trialRenderer(canvas,T,()=>({game,rail,slot,stageCode,stage,atelier,fx,loom,proposal,light:sun.intensity}))\n canvas=renderer.domElement")
  patch("renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFSoftShadowMap","renderer.shadowMap.enabled=!renderer.economy;renderer.shadowMap.type=T.PCFShadowMap")
  patch("import {makeDelivery}","import {makeDelivery,prepareDelivery}")
  patch("const wasDelivering=stageCode==='delivery'","renderer.prepareDelivery(scene,camera,g,prepareDelivery)\n  const wasDelivering=stageCode==='delivery'")
  patch("truck:makeDelivery(stage,g)","truck:renderer.takeDelivery(stage,g,makeDelivery)")
  patch("  frameShadows()","  if(!final&&renderer.adaptive)sampleDisplay(renderer,performance.now())\n  if(!renderer.economy)frameShadows()")
  patch(/renderer.setPixelRatio\(.+?;renderer.setSize\(width,height,false\)/,"resizeDisplay(renderer,width,height);displayShadow(sun,renderer)")
  patch("if(canvas===next){resize();return}","if(canvas===next){houseResolution.reset();resize();return}")
  patch("if(snap||camPos.length()<.1)","if(snap||renderer.economy||matchMedia('(prefers-reduced-motion: reduce)').matches||camPos.length()<.1)")
  patch("if(game&&!fp&&!(fx?.truck", "if(game&&!fp&&document.body.dataset.screen!=='home'&&!(fx?.truck")
  patch("return {ready,shipment", `return {ready,renderer,
   previewSite:()=>queueTrial(renderer,scene,camera),
   previewShipment:next=>renderer.prefetchDelivery(scene,camera,next,prepareDelivery),
   warm:(next,onQueued)=>warmTrial(renderer,scene,camera,next,prepareDelivery,onQueued),shipment`)
  patch("landscape(scene);invalidate()", "displayShadow(sun,renderer);if(!renderer.diagram)landscape(scene);invalidate()")
 }
 if(name==='art.js'){
  patch('sun.shadow.mapSize.set(2048,2048)','sun.shadow.mapSize.set(768,768)')
  patch('new RoundedBoxGeometry(1,1,1,2,.09)','new RoundedBoxGeometry(1,1,1,1,.09)')
  patch('new T.SphereGeometry(.5,14,9)','new T.SphereGeometry(.5,9,6)')
  patch('count=3380','count=460')
  patch('Math.hypot(x,z)>14','true')
  patch('for(let j=-2;j<=2;j++)','for(let j=-1;j<=1;j++)')
  patch('for(let i=0;i<6;i++)tree(t,','for(let i=0;i<2;i++)tree(t,')
  patch('for(let i=0;i<5;i++)tree(grove,','for(let i=0;i<3;i++)tree(grove,')
  patch("i*4-10,5.6+random()","i*6-8,5.6+random()")
  patch("for(let j=0;j<34;j++){","for(let j=0;j<9;j++){")
  patch('a.anisotropy=4','a.anisotropy=2')
 }
 if(name==='botany.js'){
  patch('slices=248','slices=112')
  // The field texture is deterministic. Bake the exact RGBA values once,
  // leaving the hill geometry, lighting and editable ground scale live.
  s="import {sceneBytes} from './scene-bytes.js'\n"+s
  patch('const data=terrainTintBytes()', "const data=sceneBytes('"+Buffer.from(terrainTintBytes()).toString('base64')+"')")
 }
 if(name==='equipment.js'){
  patch('width=back?1024:flex?1280:1920','width=back?384:flex?512:768')
  patch('map.anisotropy=8','map.anisotropy=2')
 }
 return s
}
// Keep the original audio bytes inside the offline HTML but outside the game
// script. Only the chosen track needs to become a JS string for playback.
const tracks=new Map()
const trial={name:'web-trial',setup(b){
 b.onLoad({filter:/\.mp3$/},({path})=>{
  const id='mp-track-'+basename(path,'.mp3').replace(/[^a-z0-9_-]/gi,'_')
  if(tracks.has(id))throw Error('Duplicate audio id: '+id)
  tracks.set(id,path)
  return {loader:'js',contents:'export default ()=>document.getElementById('+JSON.stringify(id)+')?.textContent'}
 })
 b.onLoad({filter:/[\\/]src[\\/](main|world|studio|art|botany|equipment|purchase|delivery-cargo)\.js$/},({path})=>({loader:'js',contents:adapt(path)}))
 b.onLoad({filter:/\.jpg$/},async({path})=>({loader:'dataurl',contents:await sharp(path).resize(384,384,{fit:'inside',withoutEnlargement:true}).jpeg({quality:79}).toBuffer()}))
 b.onLoad({filter:/\.hdr$/},({path})=>({loader:'dataurl',contents:sky(path)}))
}}
const built=await build({absWorkingDir:process.cwd(),entryPoints:['../src/main.js'],bundle:true,format:'iife',platform:'browser',outfile:'Solarwerk.js',write:false,loader:{'.wav':'dataurl','.mp3':'dataurl','.woff2':'dataurl','.svg':'dataurl'},target:'es2021',minify:true,legalComments:'inline',plugins:[trial]})
const js=built.outputFiles.find(x=>x.path.endsWith('.js')).text
const css=built.outputFiles.find(x=>x.path.endsWith('.css')).text
// Only the right-hand scenery from our existing title screen is needed, never its labels.
const cover=await sharp('../research/licht/stills/menu.png').extract({left:960,top:0,width:960,height:1080}).jpeg({quality:86}).toBuffer()
const styles=css+'\n'+text('trial.css').replace('/*cover*/',()=>cover.toString('base64'))
const audio=[...tracks.keys()].sort().map(id=>'<script type="application/octet-stream" id="'+id+'">data:audio/mpeg;base64,'+read(tracks.get(id),'base64')+'</script>').join('')
const html=text('../index.html').replace('/*CSS*/',()=>styles).replace(/<div id="loading">[\s\S]*?<\/script>/,()=>text('boot.html')).replace('/*GAME*/',()=>js.replace(/<\/script/gi,'<\\/script')).replace('</body>',()=>audio+'<template id="licences">'+text('../THIRD-PARTY.txt').replaceAll('&','&amp;').replaceAll('<','&lt;')+'</template></body>')
// The regression suite imports this exact build in memory, so a stale
// developer HTML file cannot mask a problem or overwrite a player's page.
if(!new URL(import.meta.url).searchParams.has('memory')){
 write(target,html)
 console.log(target,Buffer.byteLength(html),'bytes')
}
process.chdir(cwd)
export default html

