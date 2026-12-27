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
const input=process.argv[2]
assert(input&&process.argv.length===3,'Supply the external folder containing the two tested release files')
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
const stem='Mini-Power-'+v
const head=git('rev-parse','HEAD')
assert.equal(git('branch','--show-current'),'main')
assert.equal(git('status','--porcelain'),'','Review and commit only the intended changes before publishing')
assert.equal(git('remote','get-url','--push','origin'),'https://github.com/'+repo+'.git')
const info=api('')
assert(info.full_name===repo && info.private && info.permissions.push)
const notes=read('CHANGELOG.md').split(/^## /m)[1].trim()
assert(notes.startsWith(v+' · ')&&!notes.includes('TODO')&&notes.includes('\n'),'Write release notes first')
console.log(run('pwsh','-NoProfile','-File','tools/check-backup.ps1','-Directory',folder))
const tag='refs/tags/'+v
const remote=ref=>git('ls-remote','--refs','origin',ref).split(/\s/)[0]
const tagAt=remote(tag)
if(tagAt)assert.equal(tagAt,head,'A different commit already owns this tag')
const paths=['-Windows-Web.zip','-Web.html'].map(s=>join(folder,stem+s))
const digest=new Map()
for(const path of paths)digest.set(basename(path),await hash(path))
const checks=join(folder,'SHA256SUMS.txt')
const contents=Array.from(digest,([name,h])=>h+'  '+name+'\n').join('')
if(existsSync(checks))assert.equal(read(checks),contents,'Existing backup differs')
else writeFileSync(checks,contents,{flag:'wx'})
paths.push(checks)
digest.set(basename(checks),await hash(checks))
if(git('tag','--list',v))assert.equal(git('rev-parse',tag),head,'Local tag mismatch')
else git('tag',v,head)
const bundle=join(folder,stem+'.bundle')
if(!existsSync(bundle))git('bundle','create',bundle,'refs/heads/main',tag)
git('bundle','verify',bundle)
assert(git('bundle','list-heads',bundle).includes(head+' '+tag),'Wrong recovery bundle')
if(remote('refs/heads/main')!==head||!tagAt){
 assert.equal(git('rev-parse','HEAD'),head)
 git('push','--atomic','origin','refs/heads/main',tag)
}
assert.equal(remote('refs/heads/main'),head)
assert.equal(remote(tag),head)
const find=()=>api('/releases?per_page=100').find(r=>r.tag_name===v)
// Newly created releases and uploaded assets may lag behind a successful write.
// Poll only the read endpoint. Never repeat a write because of a stale response.
async function observe(fetch,ready){
 let result=fetch()
 for(let n=1;n<=5&&!ready(result);n++){await delay(600*n);result=fetch()}
 return result
}
let release=find()
if(!release){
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
assert(api('').private && remote(tag)===head && remote('refs/heads/main')===head)
if(release.draft)gh('release','edit',v,'--repo',repo,'--draft=false')
const published=await observe(get,r=>!r.draft)
verify(published)
assert(!published.draft && published.tag_name===v)
console.log(published.html_url,head)
