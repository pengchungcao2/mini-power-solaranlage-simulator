import {readFileSync,writeFileSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

process.chdir(fileURLToPath(new URL('../',import.meta.url)))
const read=file=>readFileSync(file,'utf8')
const current=read('VERSION').trim()
const mode=process.argv[2]||'check'
if(!/^[1-9]\d*\.\d{3}$/.test(current)||!['check','next'].includes(mode))throw Error('Use version.mjs check or next, with a VERSION such as 1.000')
const [major,patch]=current.split('.').map(Number)
const next=mode==='check'?current:(patch===999?(major+1)+'.000':major+'.'+String(patch+1).padStart(3,'0'))
const npm=v=>v.split('.')[0]+'.0.'+Number(v.split('.')[1])
const edits=new Map()
function expect(file,pattern,value){
 const text=read(file)
 if(text.split(pattern).length!==2)throw Error('Check version in '+file)
 edits.set(file,text.replace(pattern,value))
}
expect('VERSION',current,next)
for(const [file,prefix] of [
 ['README.md','**版本 '],['src/game-settings.js','Mini Power · '],
 ['setup/SPIELSTART.txt','Win64   ·   '],
 ['setup/steam/SteamPipe-Preview.ps1','Solarwerk '],
 ['UE5/Config/DefaultGame.ini','ProjectVersion='],
 ['UE5/Source/Solarwerk/SolarSettingsPanel.inl','Simulator 2027   ·   ']
])expect(file,prefix+current,prefix+next)
for(const file of ['package.json','package-lock.json']){
 const p=JSON.parse(read(file))
 if(p.version!==npm(current)||(file==='package-lock.json'&&p.packages[''].version!==npm(current)))throw Error('Package version mismatch in '+file)
 p.version=npm(next)
 if(p.packages)p.packages[''].version=p.version
 edits.set(file,JSON.stringify(p,null,read(file).trim().includes('\n')?2:0)+'\n')
}
if(!read('CHANGELOG.md').split('\n').find(l=>l.startsWith('## '))?.startsWith('## '+current+' · '))throw Error('Check newest CHANGELOG entry')
if(mode==='next'){
 const git=(...args)=>execFileSync('git',args,{encoding:'utf8'}).trim()
 if(!git('tag','--list',current)||git('tag','--list',next))throw Error('Current version is pending, or next version already exists')
 if(git('diff',current,'--','VERSION').length)throw Error('VERSION diverged from its tag')
 const heading='## '+next+' · '+new Intl.DateTimeFormat('sv-SE',{timeZone:'Europe/Berlin'}).format(new Date())
 const notes=read('CHANGELOG.md')
 edits.set('CHANGELOG.md',notes.replace(/^## /m,heading+'\n\n- TODO\n\n## '))
 for(const [file,text] of edits)writeFileSync(file,text)
}
console.log(next)
