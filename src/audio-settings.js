// The radio retains its original storage key. Remember the last positive
// effects level so the existing toolbar mute button can restore it.
const channels={
 master:['Gesamtlautstärke','mp-master-volume-2027',100],
 effects:['Effekte','mp-effects-volume-2027',100],
 radio:['Radio','mp-volume-2027',30]
}
const clamp=n=>Math.max(0,Math.min(100,Math.round(n)))
const levels={}
for(const [key,[,storage,initial]] of Object.entries(channels)){
 levels[key]=initial
 try{
  const raw=localStorage.getItem(storage)
  if(raw?.trim()&&Number.isFinite(+raw))levels[key]=clamp(+raw)
 }catch{}
}
let state={muted:false},saveMute=()=>false,mutePending=false
export function bindAudioMute(data,save){
 state=data
 saveMute=save
}
export const channelValue=key=>key==='effects'&&state.muted?0:levels[key]
export const audioLevel=key=>levels.master*channelValue(key)/10000
export const audioOptions=()=>Object.entries(channels).map(([key,[label]])=>({key,label,value:channelValue(key)}))
export function setAudioOption(key,value){
 if(!Object.hasOwn(channels,key)||!Number.isFinite(+value))return false
 const next=clamp(+value),muted=key==='effects'&&!next
 let saved=true
 if(!muted){
  levels[key]=next
  const storage=channels[key][1]
  try{
   localStorage.setItem(storage,String(next))
   saved=localStorage.getItem(storage)===String(next)
  }catch{saved=false}
 }
 if(key==='effects'&&(!!state.muted!==muted||mutePending)){
  state.muted=muted
  mutePending=!saveMute()
  saved=saved&&!mutePending
 }
 window.dispatchEvent(new CustomEvent('mp-audio-change',{detail:key}))
 return saved
}
export function toggleEffectsMute(){
 return setAudioOption('effects',state.muted?levels.effects||100:0)
}
