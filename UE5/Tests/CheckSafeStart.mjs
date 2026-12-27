// From a VS x64 developer prompt: node UE5/Tests/CheckSafeStart.mjs
// All launches and synthetic saves are confined to a fresh temp directory.
// The fake executable only prints its arguments and returns a chosen status.
import {strict as assert} from 'node:assert'
import {spawnSync,execFileSync} from 'node:child_process'
import {join} from 'node:path'
import {mkdtempSync,mkdirSync,readFileSync,writeFileSync,unlinkSync,rmdirSync,readdirSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {registerHooks} from 'node:module'

const read=name=>readFileSync(new URL(name,import.meta.url),'utf8')
const script=read('../../setup/Start-Sparsam.cmd')
assert.equal(script,read('../Start-Sparsam.cmd'))
const files=['Solarwerk.exe','Solarwerk/Binaries/Win64/Solarwerk.exe','Solarwerk/Binaries/Win64/tbbmalloc.dll',
 'Solarwerk/Content/Paks/global.ucas','Solarwerk/Content/Paks/global.utoc','Solarwerk/Content/Paks/Solarwerk-Windows.utoc',
 'Solarwerk/Content/Paks/Solarwerk-Windows.ucas','Solarwerk/Content/Paks/Solarwerk-Windows.pak']
const web='Mini-Power-Solaranlage-Simulator-2027-Web.html'
const root=mkdtempSync(join(tmpdir(),'solar-eco-'))
const dir=join(root,'Ä 光伏 & Test (!)')
const target=name=>join(dir,name)
const put=(name,data='test')=>writeFileSync(target(name),data)
let checks=0
const sentinels=['Solarwerk/Saved/SaveGames/one.sav','Solarwerk/Saved/SaveGames/slot.swa',
 'Solarwerk/Saved/Config/SolarwerkPreferences.ini','Solarwerk/Saved/Berichte/old.pdf']
const nativeArgs='-SolarEco -norhithread -windowed '
function run(args,code,expect,{answer='',fail='',native='',browser=false}={}){
 const r=spawnSync(process.env.ComSpec,['/d','/v:on','/c','Start-Sparsam.cmd',...args.split(' ').filter(Boolean)],{
  cwd:dir,env:{...process.env,SOLAR_FAKE_EXIT:fail},windowsHide:true,encoding:'utf8',timeout:4500,input:answer})
 const output=r.stdout+'\n'+r.stderr
 assert.ifError(r.error)
 assert.equal(r.status,code,args+' '+output)
 assert.match(output,expect,args+' '+output)
 assert.equal(output.includes('native:'),!!native,args+' '+output)
 if(native)assert.equal(output.match(/native:(.+)/)[1].trim(),native,args+' '+output)
 assert.equal(output.includes('web:'),browser,args+' '+output)
 for(const name of sentinels)assert.equal(readFileSync(target(name),'utf8'),'original:'+name)
 assert.deepEqual(readdirSync(target('Solarwerk/Saved/SaveGames')).sort(),['one.sav','slot.swa'])
 checks++
}
try {
 for(const path of ['Solarwerk/Binaries/Win64','Solarwerk/Content/Paks','Solarwerk/Saved/SaveGames','Solarwerk/Saved/Berichte','Solarwerk/Saved/Config'])
  mkdirSync(target(path),{recursive:true})
 for(const name of sentinels)put(name,'original:'+name)
 writeFileSync(join(root,'mock.cpp'),'#include <cstdio>\n#include <cstdlib>\nint main(int argc,char** argv){std::printf("native:"); for(int i=1;i<argc;++i)std::printf(" %s",argv[i]); std::puts(""); const auto e=std::getenv("SOLAR_FAKE_EXIT"); return e?std::atoi(e):0;}\n')
 execFileSync('cl',['/nologo','/MT','/D_CRT_SECURE_NO_WARNINGS','mock.cpp','/Fe:mock.exe'],{cwd:root,windowsHide:true,stdio:'inherit'})
 const fake=readFileSync(join(root,'mock.exe'))
 // Only the final HTML shell dispatch is replaced. Never launch a browser.
 const safe=script.replace('start "" ".\\%web%"','echo web:%web%')
 assert.notEqual(safe,script)
 assert.doesNotMatch(safe,/^\s*start\s+/im)
 put('Start-Sparsam.cmd',safe)
 put(web)
 files.forEach(f=>put(f,f===files[0]?fake:'fixture'))
 run('--check',0,/vorhanden/)
 run('--check --web',0,/Webversion vorhanden/)
 run('--web --check',0,/Webversion vorhanden/)
 run('--help',0,/Grafikkarte/)
 run('--gpu1 --gpu0',1,/Option/)
 run('--bad',1,/Option/)
 for(const f of files){
  unlinkSync(target(f))
  run('--check',1,/Datei fehlt/)
  put(f,'')
  run('--check',1,/Datei fehlt/)
  unlinkSync(target(f))
  mkdirSync(target(f))
  run('--check',1,/Datei fehlt/)
  rmdirSync(target(f))
  put(f,f===files[0]?fake:'fixture')
 }
 for(const dll of ['MSVCP140.dll','VCRUNTIME140.dll','VCRUNTIME140_1.dll']){
  const name='Solarwerk/Binaries/Win64/'+dll
  put(name,'')
  run('--check',1,new RegExp(dll))
  unlinkSync(target(name))
 }
 const normal=nativeArgs+'-ResX=1280 -ResY=720'
 const small=nativeArgs+'-ResX=960 -ResY=540 -WinX=16 -WinY=16'
 run('',0,/native:/,{native:normal})
 run('--small',0,/native:/,{native:small})
 run('--gpu0 --small',0,/native:/,{native:small+' -graphicsadapter=0'})
 run('--gpu1',0,/native:/,{native:normal+' -graphicsadapter=1'})
 run('--small --gpu1 --check',0,/graphicsadapter=1/)
 run('--web',0,/web:/,{browser:true})
 run('',1,/Fehler 37/,{native:normal,fail:'37',answer:'N'})
 run('',1,/Fehler -1/,{native:normal,fail:'-1',answer:'N'})
 run('',0,/Fehler 37/,{native:normal,fail:'37',answer:'J',browser:true})
 unlinkSync(target(files[1]))
 run('',1,/Datei fehlt/,{answer:'N'})
 run('',0,/Datei fehlt/,{answer:'J',browser:true})
 run('--web',0,/web:/,{browser:true})
 put(web,'')
 run('--web --check',1,/Webversion fehlt/)
 unlinkSync(target(web))
 run('--web --check',1,/Webversion fehlt/)
 console.log('PASS',checks,'isolated launcher scenarios, four unchanged save/settings/report fixtures each.')
} finally {
 // Only remove files produced by this test, leaving any unexpected output for review.
 for(const path of [...files,...sentinels,web,'Start-Sparsam.cmd',...['MSVCP140.dll','VCRUNTIME140.dll','VCRUNTIME140_1.dll'].map(n=>'Solarwerk/Binaries/Win64/'+n)]){
  try{unlinkSync(target(path))}catch(e){if(e.code!=='ENOENT'&&e.code!=='EPERM')throw e}
 }
 for(const f of files){try{rmdirSync(target(f))}catch(e){if(e.code!=='ENOENT')throw e}}
 for(const path of ['Solarwerk/Binaries/Win64','Solarwerk/Binaries','Solarwerk/Content/Paks','Solarwerk/Content','Solarwerk/Saved/SaveGames',
                    'Solarwerk/Saved/Berichte','Solarwerk/Saved/Config','Solarwerk/Saved','Solarwerk',''])rmdirSync(target(path))
 for(const name of ['mock.obj','mock.exe','mock.cpp']){try{unlinkSync(join(root,name))}catch(e){if(e.code!=='ENOENT')throw e}}
 rmdirSync(root)
}

// Use real display policy and renderer switching, replacing only the paint
// implementation. No DOM, game application or browser is started.
const hook=registerHooks({resolve(spec,context,next){
 if(spec==='./plan.js'&&context.parentURL?.endsWith('/web-trial-20261225/renderer.js'))
  return {shortCircuit:true,url:'data:text/javascript,export function drawPlan(){}'}
 return next(spec,context)
}})
const {trialRenderer}=await import('../../web-trial-20261225/renderer.js')
hook.deregister()
const {setDisplayOption}=await import('../../src/display-settings.js')
globalThis.document={body:{dataset:{}}}
const gl={
 isContextLost:()=>false,MAX_VIEWPORT_DIMS:1,getParameter:n=>n===1?[2048,2048]:2048,
 getExtension:()=>({UNMASKED_RENDERER_WEBGL:7})
}
class Canvas {
 dataset={}
 getContext(mode){
  if(mode==='2d')return {}
  if(state==='throw')throw Error('WebGL denied')
  if(state==='lost')return {isContextLost:()=>true}
  if(state==='none')return null
  return gl
 }
 cloneNode(){return new Canvas()}
 replaceWith(c){this.next=c}
}
class WebGLRenderer {
 shadowMap={}
 constructor({canvas}){if(state==='bad')throw Error('GPU unavailable');this.domElement=canvas}
 getContext(){return gl}
 dispose(){}
 forceContextLoss(){}
}
let state='none'
for(state of ['none','throw','lost','bad']){
 const c=new Canvas(),r=trialRenderer(c,{WebGLRenderer})
 assert.equal(r.diagram,true)
 assert.equal(r.domElement,c.next)
 assert.equal(r.use3D(),null)
 assert.equal(r.domElement,c.next)
 assert.equal(document.body.dataset.renderer,'canvas2d')
 r.dispose()
}
state='good'
setDisplayOption('quality','eco')
const renderer=trialRenderer(new Canvas(),{WebGLRenderer})
assert.equal(renderer.pixelBudget,220000)
assert.equal(renderer.shadowMap.enabled,false)
assert.equal(document.body.dataset.renderer,'webgl2-lite')
assert.ok(renderer.usePlan())
assert.equal(document.body.dataset.renderer,'canvas2d')
assert.ok(renderer.use3D())
assert.equal(document.body.dataset.renderer,'webgl2-lite')
renderer.dispose()
console.log('PASS: 4 WebGL failure paths, low-power budget, 3D -> 2D -> 3D with simulated driver.')
