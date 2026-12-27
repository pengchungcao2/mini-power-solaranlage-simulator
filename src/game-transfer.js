// Only the selected game travels. The profile, purchases in other
// modes, automatic progress and other slots belong to the receiving browser.
import {playable,gameMode,slotName} from './game-saves.js'
import {CITIES} from './energy.js'
import {site} from './rules.js'
import {restoreRetrofit} from './retrofit.js'
import {furniture,maxItems} from './room-plan.js'

export const maxSaveBytes=1024*1024
const format='solarwerk.slot'
const finite=x=>Number.isFinite(x)&&Math.abs(x)<=Number.MAX_SAFE_INTEGER
const simpleText=/^[\p{L}\p{M}\p{N}\p{Zs}.,·:!?%#°€²³+×/()\[\]_–—’&→✓−-]*$/u
const plainObject=v=>v&&typeof v==='object'&&!Array.isArray(v)
// A local file is untrusted. Do not let markup, attribute delimiters or
// object-prototype keys reach any of the game's template renderers.
function plainData(v,depth=0,key=''){
 if(depth>32)return false
 if(v===null||typeof v==='boolean')return true
 if(typeof v==='number')return finite(v)
 if(typeof v==='string'){
  if(v.length>1024)return false
  return simpleText.test(key==='label'?v.replaceAll("'",'’'):v)
 }
 if(Array.isArray(v))return v.length<=4096&&v.every(x=>plainData(x,depth+1))
 return plainObject(v)&&Object.entries(v).every(([k,x])=>
  /^[\w.-]{1,80}$/.test(k)&&!Object.hasOwn(Object.prototype,k)&&k!=='prototype'&&plainData(x,depth+1,k))
}
function valid(data){
 if(data?.format!==format||data.version!==1||!Number.isSafeInteger(data.saved)||data.saved<0||
    !Number.isFinite(new Date(data.saved).getTime()))return false
 const {name,...record}=data
 if(name!==undefined&&name!==slotName(name)||!plainData(record))return false
 const g=data.game,p=g?.plan,s=g?.operation
 if(!playable(g,data.mode)||gameMode(g)!==data.mode||!CITIES.some(x=>x.id===p.city))return false
 if(![p.width,p.depth].every(n=>finite(n)&&n>0&&n<=1000)||![p.azimuth,p.tilt,p.demand,p.rate].every(finite))return false
 if(!Array.isArray(p.layout)||p.layout.some(a=>!finite(a.u)||!finite(a.v)||a.site&&!site(a.site)))return false
 if(s){
  if(s.home&&(s.home.length>maxItems||s.home.some(a=>!Object.hasOwn(furniture,a?.type)||!finite(a.x)||!finite(a.z))))return false
  if(s.active!=null&&!Array.isArray(s.active)||s.issues!=null&&!Array.isArray(s.issues))return false
  if(s.solarHistory!=null&&(!Array.isArray(s.solarHistory)||s.solarHistory.length>30))return false
 }
 // The normal recovery path can truncate a damaged upgrade journal. Never
 // offer a partially restored installation as a successful file transfer.
 return !g.retrofit||restoreRetrofit(structuredClone(g))
}
export function saveFile(mode,slot){
 // A live game can contain transient render callbacks. Check the same
 // serialized snapshot that will be read by the receiving browser.
 const json=JSON.stringify({format,version:1,mode,saved:slot.saved,name:slotName(slot.name)||undefined,game:slot.game})
 const file=new Blob([json],{type:'application/json'})
 if(file.size>maxSaveBytes)throw Error('Spielstand zu groß')
 if(!valid(JSON.parse(json)))throw Error('Ungültiger Spielstand')
 return file
}
export async function readSaveFile(file,mode){
 if(!file?.size||file.size>maxSaveBytes)return {error:'Bitte eine JSON-Datei bis 1 MiB auswählen.'}
 try{
  const data=JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(await file.arrayBuffer()))
  if(valid(data)){
   if(data.mode!==mode)return {error:'Anderer Spielmodus. Bitte unter „'+modeName(data.mode)+'“ importieren.'}
   return {game:data.game,saved:data.saved,name:data.name}
  }
 }catch{}
 return {error:'Spielstand nicht lesbar oder inkompatibel. Es wurde nichts gespeichert.'}
}
export const modeName=mode=>mode==='free'?'Freies Spiel':mode==='park'?'Solarpark':'Karriere'
