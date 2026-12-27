import {build} from 'esbuild'
import {readFileSync as read, writeFileSync as write, mkdirSync} from 'node:fs'
const draft=process.argv.includes('--preview')
const prod=await build({entryPoints:[draft?'src/preview.js':'src/main.js'],bundle:true,format:'iife',platform:'browser',outfile:'Solarwerk.js',write:false,loader:{'.jpg':'dataurl','.hdr':'dataurl','.wav':'dataurl','.mp3':'dataurl','.woff2':'dataurl','.svg':'dataurl'},target:'es2021',minify:true,legalComments:'inline'})
let js=prod.outputFiles.find(x=>x.path.endsWith('.js')).text,css=prod.outputFiles.find(x=>x.path.endsWith('.css'))?.text||''
let h=read('index.html','utf-8').replace('/*CSS*/',()=>css).replace('/*GAME*/',()=>js.replace(/<\/script/gi,'<\\/script'))
let dest=draft?'research/preview.html':'Solarwerk-Europa.html'
write(dest,h);console.log(dest,Math.round(h.length/1024)+' KiB')
if(!draft){mkdirSync('app',{recursive:true});write('app/index.html',h.replace('<!--INSTALL-->','<link rel="manifest" href="./solar.webmanifest"><link rel="icon" href="icon.svg"><script>if("serviceWorker" in navigator)navigator.serviceWorker.register("./sw.js").catch(()=>{})</script>'))}