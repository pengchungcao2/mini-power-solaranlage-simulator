import {site,mod,device,num} from './rules.js'
import {houseDesignIssue,homeIssue} from './house-design.js'
import {validFarm,farmBatches} from './solar-park.js'
import {deflateSync,inflateSync,strFromU8,strToU8} from 'three/addons/libs/fflate.module.js'

const stages=new Set(('layout scenery photo device deviceXY place route wirePlan wire order dispatch delivery safety access ladder climb slot model rack install lift align anchor wallAnchor brace balconyBase fix unitFix cableBench meter check summary report park phone fault day operation').split(' '))
const validMode=tag=>tag==='free'||tag==='career'||tag==='park'
export const gameMode=g=>g.plan.id==='park'?'park':g.plan.career?'career':'free'
export const slots=Array.from({length:10},(_,i)=>i+1)
export const slotName=value=>typeof value==='string'?Array.from(value.normalize('NFC')
 .replace(/[\u0000-\u001f\u007f-\u009f\u202a-\u202e\u2066-\u2069<>]/g,'').trim()).slice(0,40).join(''):''
const nonnegative=x=>Number.isFinite(x)&&x>=0

// Automatic progress and the profile share a single key. Keep the last
// verified bytes separate from the live game, which changes in place.
export function autoSave(key,initial,storage=()=>localStorage){
 let data=initial,known=null,error=''
 const temporary=new Set()
 try{
  const raw=storage().getItem(key)
  if(raw!==null){
   const saved=JSON.parse(raw),p=saved?.profile
   if(p?.version===1&&Array.isArray(p.owned)&&Array.isArray(p.fixed)&&Array.isArray(p.trophies)&&p.records&&
      saved.ongoing&&typeof saved.ongoing==='object'&&!Array.isArray(saved.ongoing)){
    data=saved;known=raw
   }else error='invalid'
  }
 }catch(e){error=e.name==='SyntaxError'?'invalid':'disabled'}
 function write(mode){
  if(mode)temporary.add(mode)
  try{
   const store=storage(),raw=JSON.stringify(data),current=store.getItem(key)
   // A previous read may have been blocked, or another tab may have saved.
   // Never replace an unseen, damaged or newer record when access returns.
   if(current!==known&&current!==raw&&current!==null){
    if(error!=='invalid')error='changed'
    return false
   }
   if(current!==raw)store.setItem(key,raw)
   if(store.getItem(key)!==raw){error='disabled';return false}
   known=raw;temporary.clear();error=''
   return true
  }catch(e){error=e.name==='QuotaExceededError'?'full':'disabled';return false}
 }
 return {data,write,temporary:mode=>temporary.has(mode),get error(){return error}}
}

// Keep the full installation journal and clock together. The game regenerates
// transient render callbacks when restoring the scene.
export function playable(g,tag){
 const p=g?.plan
 if(!validMode(tag)||!site(p?.id)||g.demo||gameMode(g)!==tag||!stages.has(g.phase))return false
 if(tag==='park'&&(!p.career||!p.flow||!g.assemblyVersion||p.count>4))return false
 if(tag==='park'){
  if(g.rows!=null&&(!Number.isInteger(g.rows)||g.rows<1||g.rows>12))return false
  if(g.farm!=null&&(!g.result?.ok||!validFarm(g.farm)))return false
  if(g.parkBatch!=null&&!farmBatches.includes(g.parkBatch))return false
  if(g.parkView!=null&&![0,1,2].includes(g.parkView))return false
 }
 if(g.phase==='park'&&(tag!=='park'||!g.result?.ok))return false
 if(!Number.isInteger(p.count)||p.count<1||p.count>40)return false
 if(p.houseDesign!=null&&houseDesignIssue(p))return false
 if(!g.assemblyVersion&&!g.result)return true // migrated by startGame
 if(![g.built,g.cables,p.layout].every(a=>Array.isArray(a)&&a.length===p.count))return false
 if(!p.layout.every(a=>mod(a?.model))||!g.built.every(a=>a===null||mod(a?.model)))return false
 if(g.dev!=null&&!device(g.dev))return false
 if(g.phase==='operation'&&!g.operation)return false
 if(g.phase==='summary'&&!g.result)return false
 if(g.result&&(!device(g.dev)||!g.built.every(Boolean)||!Array.isArray(g.result.grades)))return false
 const s=g.operation
 if(s){
  if(!device(g.dev)||!g.built.every(Boolean)||!Array.isArray(s.events)||s.home&&!Array.isArray(s.home))return false
  if(p.houseDesign&&s.home!==undefined&&homeIssue(p.houseDesign,s.home,s.active))return false
  if(![s.ac,s.used,s.grid,s.stored,s.feed,s.load,s.loss].every(nonnegative))return false
  if(![s.days,s.month,s.date,s.minute].every(Number.isInteger)||s.days<0||s.minute<0||s.minute>=1440||
   s.month<0||s.month>11||s.date<1||s.date>31||!nonnegative(s.speed)||s.speed>180000)return false
 }
 return true
}
export function progressLabel(g){
 const s=g.operation
 const park=g.farm??{groups:g.rows||1}
 const state=g.phase==='park'||g.plan.id==='park'&&g.farm?
  num(park.groups)+(park.groups===1?' Feld':' Felder')+(g.farm?' · Jahr '+(park.years+1)+' · Monat '+(park.month+1):''):
  s?'Tag '+(s.days+1)+' · '+num(s.ac,2)+' kWh':g.result?'Bilanz':(g.built?.filter(Boolean).length||0)+' / '+g.plan.count+' Module'
 return site(g.plan.id).name+' · '+state
}

// Separate local keys prevent an ordinary autosave from overwriting manual
// snapshots. Read the selected slot again to detect changes in another tab.
export function gameSlots(prefix,storage=()=>localStorage){
 function key(tag,index){
  if(!validMode(tag)||!slots.includes(index))throw Error('Unbekannter Speicherplatz.')
  return prefix+'.slot.'+tag+'.'+index
 }
 function read(tag,index){
  let raw
  try{
   raw=storage().getItem(key(tag,index))
   if(raw===null)return {raw}
   const entry=JSON.parse(raw)
   if(entry?.version===2){
    if(!Number.isSafeInteger(entry.bytes)||entry.bytes<1||entry.bytes>8*1024*1024)return {raw,invalid:true}
    const bytes=inflateSync(strToU8(atob(entry.packed),true),{out:new Uint8Array(entry.bytes)})
    if(bytes.length!==entry.bytes)return {raw,invalid:true}
    entry.game=JSON.parse(strFromU8(bytes))
   }else if(entry?.version!==1)return {raw,invalid:true}
   if(!Number.isFinite(new Date(entry.saved).getTime())||!playable(entry.game,tag))return {raw,invalid:true}
   return {raw,saved:entry.saved,name:slotName(entry.name),game:entry.game}
  }catch{return {raw,invalid:true}}
 }
 function put(tag,index,raw,expected){
  const store=storage(),id=key(tag,index)
  if(store.getItem(id)!==expected)return false
  store.setItem(id,raw)
  return store.getItem(id)===raw
 }
 function commit(tag,index,entry,expected,json){
  // A longer name alone can exceed the remaining quota. Compact only the
  // selected snapshot, keeping its timestamp and checking again for edits.
  if(!json||json.length<65536){
   try{return put(tag,index,JSON.stringify(entry),expected)}
   catch(e){if(entry.version!==1||e.name!=='QuotaExceededError')throw e}
  }
  const {game,...meta}=entry,bytes=strToU8(json??JSON.stringify(game))
  if(bytes.length>8*1024*1024)return false
  const packed=btoa(strFromU8(deflateSync(bytes,{level:3}),true))
  return put(tag,index,JSON.stringify({...meta,version:2,bytes:bytes.length,packed}),expected)
 }
 function write(tag,index,game,expected,name){
  const current=read(tag,index)
  if(current.invalid||current.raw!==expected||!playable(game,tag))return false
  try{
   const meta={saved:Date.now(),name:slotName(name??current.name)}
   const json=JSON.stringify(game),snapshot=JSON.parse(json)
   if(!playable(snapshot,tag))return false
   return commit(tag,index,{version:1,...meta,game:snapshot},expected,json)
  }catch{return false}
 }
 function rename(tag,index,expected,name){
  const current=read(tag,index)
  if(!current.game||current.raw!==expected)return false
  try{
   const entry=JSON.parse(current.raw)
   entry.name=slotName(name)
   return commit(tag,index,entry,expected)
  }catch{return false}
 }
 return {read,write,rename}
}
