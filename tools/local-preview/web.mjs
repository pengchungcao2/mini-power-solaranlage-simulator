// Private developer entry only. Normal build.mjs and src/ remain independent.
import {build} from 'esbuild'
import {readFileSync,writeFileSync,mkdirSync,existsSync,lstatSync} from 'node:fs'
import {isAbsolute,dirname,join,basename,resolve} from 'node:path'
import {homedir} from 'node:os'
import {fileURLToPath} from 'node:url'

const root=fileURLToPath(new URL('../../',import.meta.url))
const output=process.argv[2],marker='<!-- mini-power-private:mp-europa-1004-web-v1 -->'
if(!output||!isAbsolute(output)||!/\.html$/i.test(output))throw Error('请提供独立预览版的绝对 HTML 输出路径')
const previous=existsSync(output)
if(previous){
 const f=lstatSync(output)
 if(!f.isFile()||f.nlink!==1||!readFileSync(output,'utf8').startsWith(marker))throw Error('不能覆盖现有的普通文件，请改用新路径')
}
const director=readFileSync(join(homedir(),'.codex/skills/live-controls/assets/director.js'),'utf8')
if(!director.includes('global.VisualDirector='))throw Error('本地控制面板不兼容')
const bridge='../tools/local-preview/web-render.js'
const hooks={
 'main.js'(replace,prepend){
  prepend("import {mountPanel} from '../tools/local-preview/web-panel.js'")
  replace("const w=makeWorld($('world'))","const w=makeWorld($('world'))\nmountPanel(()=>{clearMovement();stop()})")
 },
 'world.js'(replace,prepend){
  prepend("import {tune,renderPreview} from '"+bridge+"'")
  replace('function invalidate(){renderer.shadowMap.needsUpdate=true;demand=true}',
   "function invalidate(){renderer.shadowMap.needsUpdate=true;demand=true}\n addEventListener('mp-private-redraw',e=>{if(e.detail)clock?.refresh();invalidate()})")
  replace('renderer.render(fx?.optimizer||scene,camera)','renderPreview(renderer,fx?.optimizer||scene,camera)')
  replace('camera.setViewOffset(width,height,vx,vy,width,height)','camera.zoom=tune.lens;camera.setViewOffset(width,height,vx,vy,width,height)')
  replace('const next=clamp(zoom*factor','const next=clamp(zoom*Math.pow(factor,tune.wheel)')
  replace('if(freeOrbit()){\n   tap.x=e.clientX;tap.y=e.clientY','x*=tune.turnX;y*=tune.turnY\n  if(freeOrbit()){\n   tap.x=e.clientX;tap.y=e.clientY')
  replace('const u=delta>=tr?1:1-Math.exp(-delta*10)','const u=delta>=tr?1:1-Math.exp(-delta*10*tune.follow)')
 },
 'sunscene.js'(replace,prepend){
  prepend("import {tune,visualSky} from '"+bridge+"'")
  replace('function set(solar,azimuth,weather,preview){','function drawSky(solar,azimuth,weather,preview){')
  replace('const view=preview||{kind:weather},kind=view.kind','const view=visualSky(preview||{kind:weather}),kind=view.kind')
  replace('if(preview)weatherField.set(view,day)','if(preview||tune.wxMode)weatherField.set(view,day)')
  replace('function reset(){','function restoreSky(){')
  replace('return {set,reset,tick:weatherField.tick,reframe:',[
   'let last=null',
   'const base=original.sun.clone().sub(sun.target.position).normalize()',
   'function paint(){',
   ' if(last)drawSky(...last)',
   " else if(tune.wxMode)drawSky({west:base.x,up:base.y,south:base.z},0,'normal')",
   ' else restoreSky()',
   '}',
   'function refresh(){weatherField.clear();paint()}',
   'function set(...args){last=args;paint()}',
   'function reset(){last=null;paint()}',
   'if(tune.wxMode)paint()',
   'return {set,reset,refresh,tick:dt=>weatherField.tick(dt*tune.fallSpeed),reframe:'
  ].join('\n'))
 },
 'weather-field.js'(replace,prepend){
  prepend("import {tune} from '"+bridge+"'")
  replace('const reduced=!!still?.matches',"const reduced=!!still?.matches||!tune.fallSpeed\n  if(!tune.fallSpeed)u.wxTime.value=0")
 },
 'lab-precipitation.js'(replace,prepend){
  prepend("import {tune} from '"+bridge+"'")
  replace('const w=body.homeRoot.visible?dry:weatherFrame(p,frame,mode)',[
   'const initial=body.homeRoot.visible?dry:weatherFrame(p,frame,mode)',
   'const w=tune.wxMode===3||tune.wxMode===4?{...initial,snow:initial.snow?tune.snow:0,fall:initial.fall*tune.fall}:initial',
   'time*=tune.fallSpeed'
  ].join('\n'))
 },
 'lab-scene.js'(replace,prepend){
  prepend("import {tune,renderPreview,labWeather,revision} from '"+bridge+"'")
  replace('eye.aspect=aspect','eye.zoom=tune.lens;eye.aspect=aspect')
  replace('weather.update(frame,params.weatherFX,t,eye,center,sky,sun)','weather.update(frame,labWeather(params.weatherFX),t,eye,center,sky,sun)')
  replace('gl.render(q.scene,q.eye)','renderPreview(gl,q.scene,q.eye,true)')
  replace('function tick(ms){','let previewVersion=-1\n function tick(ms){if(previewVersion!==revision){previewVersion=revision;dirty=true}')
  replace('function moveCamera(dx,dy){','function moveCamera(dx,dy){dx*=tune.turnX;dy*=tune.turnY')
  replace('a.zoom*Math.pow(.84,dir)','a.zoom*Math.pow(.84,dir*tune.wheel)')
 },
 'lab-live-scene.js'(replace,prepend){
  prepend("import {tune,renderPreview,revision} from '"+bridge+"'")
  replace('gl.render(q.scene,q.eye)','renderPreview(gl,q.scene,q.eye,true)')
  replace('function tick(ms){','let previewVersion=-1\n function tick(ms){if(previewVersion!==revision){previewVersion=revision;dirty=true}')
  replace('function move(dx,dy){','function move(dx,dy){dx*=tune.turnX;dy*=tune.turnY')
  replace('a.zoom*factor','a.zoom*Math.pow(factor,tune.wheel)')
 }
}
const attached=new Set()
const preview={name:'private-director',setup(b){
 b.onLoad({filter:/[/\\]src[/\\][^/\\]+\.js$/},({path})=>{
  if(resolve(dirname(path))!==resolve(root,'src'))return
  const name=basename(path)
  let src=readFileSync(path,'utf8').replace(/\r\n/g,'\n')
  const replace=(from,to)=>{
   if(src.split(from).length!==2)throw Error('预览接口已变更，请检查 '+name+' 中的 '+from)
   src=src.replace(from,()=>to)
  }
  const prepend=code=>{src=code+'\n'+src}
  if(/\blocalStorage\b/.test(src))prepend("import {privateStorage as localStorage} from '../tools/local-preview/web-storage.js'")
  if(Object.hasOwn(hooks,name)){hooks[name](replace,prepend);attached.add(name)}
  return {contents:src,loader:'js'}
 })
}}
const built=await build({absWorkingDir:root,entryPoints:['src/main.js'],bundle:true,format:'iife',platform:'browser',outfile:'Private.js',write:false,
 loader:{'.jpg':'dataurl','.hdr':'dataurl','.wav':'dataurl','.mp3':'dataurl','.woff2':'dataurl','.svg':'dataurl'},
 target:'es2021',minify:true,legalComments:'inline',plugins:[preview]})
if(attached.size!==Object.keys(hooks).length)throw Error('缺少场景接入点')
const js=built.outputFiles.find(f=>f.path.endsWith('.js')).text
const css=built.outputFiles.find(f=>f.path.endsWith('.css')).text
const html=marker+'\n'+readFileSync(join(root,'index.html'),'utf8')
 .replace('<title>','<title>私人调色 · '+readFileSync(join(root,'VERSION'),'utf8').trim()+' · ')
 .replace('/*CSS*/',()=>css)
 .replace('/*GAME*/',()=>(director+'\n;\n'+js).replace(/<\/script/gi,'<\\/script'))
mkdirSync(dirname(output),{recursive:true})
writeFileSync(output,html,{flag:previous?'w':'wx'})
console.log('私人预览已生成',output)
