// Run from the game checkout after tests, a reviewed commit and packaging.
// Never rewrites a tag, a published release or a remote branch.
import {execFileSync} from 'node:child_process'
import {createHash} from 'node:crypto'
import {createReadStream,existsSync,readFileSync,writeFileSync,realpathSync,statSync} from 'node:fs'
import {basename,join,resolve} from 'node:path'
import {fileURLToPath} from 'node:url'
import assert from 'node:assert/strict'
import {setTimeout as delay} from 'node:timers/promises'
const repo='pengchungcao2/mini-power-solaranlage-simulator'
const root=fileURLToPath(new URL('../',import.meta.url))
const [input,mode]=process.argv.slice(2)
const verifyOnly=mode==='--verify'
assert(input&&process.argv.length<=4,'Supply the external backup folder and optionally --verify or --public=VERSION')
const folder=realpathSync(resolve(input))
process.chdir(root)
assert(!folder.toLowerCase().startsWith(realpathSync(root).toLowerCase()),'Store backups outside this checkout')
const read=file=>readFileSync(file,'utf8')
const run=(bin,...args)=>execFileSync(bin,args,{encoding:'utf8',stdio:['ignore','pipe','inherit']}).trim()
const git=(...args)=>run('git',...args)
const gh=(...args)=>run('gh',...args)
const api=path=>JSON.parse(gh('api','repos/'+repo+path))
const hash=async path=>{
 const dig=createHash('sha256')
 for await(const part of createReadStream(path))dig.update(part)
 return dig.digest('hex')
}
const v=run(process.execPath,'tools/version.mjs','check')
assert(mode===undefined||verifyOnly||mode==='--public='+v,'Check the release mode and version')
const stem='Mini-Power-'+v
const tag='refs/tags/'+v
const head=git('rev-parse','--verify',verifyOnly?tag:'HEAD')
if(!verifyOnly){
 assert.equal(git('branch','--show-current'),'main')
 assert.equal(git('status','--porcelain'),'','Review and commit only the intended changes before publishing')
}
const url='https://github.com/'+repo+'.git'
assert.equal(git('remote','get-url','--all','origin'),url)
assert.equal(git('remote','get-url','--push','--all','origin'),url)
const info=api('')
function checkTarget(r){
 assert(r.full_name===repo && r.default_branch==='main' && r.id===info.id,'Wrong repository')
 if(verifyOnly)return
 assert(r.permissions?.push && !r.archived,'Repository is not writable')
 const expected=mode===undefined?'private':'public'
 assert(r.visibility===expected && r.private===(expected==='private'),
  'Visibility mismatch. Use --verify for a read-only check. A public release requires --public='+v)
}
checkTarget(info)
const notes=read('CHANGELOG.md').split(/^## /m)[1].trim()
assert(notes.startsWith(v+' · ')&&!notes.includes('TODO')&&notes.includes('\n'),'Write release notes first')
console.log(run('pwsh','-NoProfile','-File','tools/check-backup.ps1','-Directory',folder))
const remote=ref=>git('ls-remote','--refs','origin',ref).split(/\s/)[0]
const tagAt=remote(tag)
if(tagAt)assert.equal(tagAt,head,'A different commit already owns this tag')
const paths=['-Windows-Web.zip','-Web.html'].map(s=>join(folder,stem+s))
const digest=new Map()
for(const path of paths)digest.set(basename(path),await hash(path))
const checks=join(folder,'SHA256SUMS.txt')
const contents=Array.from(digest,([name,h])=>h+'  '+name+'\n').join('')
if(verifyOnly||existsSync(checks))assert.equal(read(checks),contents,'Existing backup differs')
else writeFileSync(checks,contents,{flag:'wx'})
paths.push(checks)
digest.set(basename(checks),await hash(checks))
if(verifyOnly||git('tag','--list',v))assert.equal(git('rev-parse',tag),head,'Local tag mismatch')
else git('tag',v,head)
const bundle=join(folder,stem+'.bundle')
if(!verifyOnly&&!existsSync(bundle))git('bundle','create',bundle,'refs/heads/main',tag)
git('bundle','verify',bundle)
const bundled=git('bundle','list-heads',bundle).split(/\r?\n/)
for(const ref of ['refs/heads/main',tag])assert(bundled.includes(head+' '+ref),'Wrong recovery bundle '+ref)
if(!verifyOnly&&(remote('refs/heads/main')!==head||!tagAt)){
 checkTarget(api(''))
 assert.equal(git('rev-parse','HEAD'),head)
 git('push','--atomic','origin','refs/heads/main',tag)
}
if(!verifyOnly)assert.equal(remote('refs/heads/main'),head)
assert.equal(remote(tag),head)
const find=()=>verifyOnly?api('/releases/tags/'+v):api('/releases?per_page=100').find(r=>r.tag_name===v)
// Newly created releases and uploaded assets may lag behind a successful write.
// Poll only the read endpoint. Never repeat a write because of a stale response.
async function observe(fetch,ready){
 let result=fetch()
 for(let n=1;n<=5&&!ready(result);n++){await delay(600*n);result=fetch()}
 return result
}
let release=find()
if(verifyOnly){
 assert(release?.tag_name===v&&!release.draft,'Expected a published release')
 verify(release)
 console.log('Verified local backup, source bundle, GitHub tag and all 3 assets',release.html_url,head)
 process.exit(0)
}
if(!release){
 checkTarget(api(''))
 gh('release','create',v,'--repo',repo,'--verify-tag','--draft','--title','Mini Power Solaranlage Simulator 2027 · '+v,'--notes',notes)
 release=await observe(find,Boolean)
}
assert(release && release.tag_name===v,'Check release manually before resuming')
const get=()=>api('/releases/'+release.id)
function check(asset,name){
 const path=join(folder,name)
 assert(asset&&asset.state==='uploaded'&&asset.size===statSync(path).size,'Asset missing or incomplete '+name)
 assert.equal(asset.digest,'sha256:'+digest.get(name),'Remote file differs '+name)
}
for(const path of paths){
 const name=basename(path)
 const asset=get().assets.find(a=>a.name===name)
 if(asset)check(asset,name)
 else{
  assert(release.draft,'Will not alter a published release')
  console.log('Uploading',name)
  gh('release','upload',v,path,'--repo',repo)
  check(await observe(()=>get().assets.find(a=>a.name===name),a=>a?.state==='uploaded'&&a.digest),name)
 }
}
function verify(r){
 assert.equal(r.assets.length,paths.length)
 for(const name of digest.keys())check(r.assets.find(a=>a.name===name),name)
}
verify(get())
checkTarget(api(''))
assert(remote(tag)===head && remote('refs/heads/main')===head)
if(release.draft)gh('release','edit',v,'--repo',repo,'--draft=false')
const published=await observe(get,r=>!r.draft)
verify(published)
assert(!published.draft && published.tag_name===v)
console.log(published.html_url,head)
