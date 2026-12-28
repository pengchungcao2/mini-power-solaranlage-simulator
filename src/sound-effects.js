import recording from '../public/tools.wav'
import {audioLevel} from './audio-settings.js'

// Cuts from the game's tool recording, in seconds. Use the two separate
// latches for a quick clip and a deeper plug, both for a mounted panel.
// Each cut is [start, duration, gain, optional speed, optional delay].
const cues={
 step:[[.26,.2,.82]],
 tap:[[7.34,.08,.54,1.18]],
 stamp:[[.26,.16,.93,.8],[7.49,.12,.64,.91,.08]],
 brake:[[5.55,.18,2.4,.75],[.26,.19,.92,.6,.095]],
 seat:[[.26,.18,.79,.87],[3.68,.1,.51,.89,.06]],
 reject:[[.26,.16,.75,.63],[.26,.12,.54,.59,.096]],
 unlock:[[7.49,.12,.84,.86],[3.68,.1,.72,1.19,.078]],
 credit:[[3.68,.09,.68,1.35],[3.39,.08,.67,1.45,.061],[3.68,.09,.43,1.35,.105]],
 lock:[[3.33,.2,.77]],
 plug:[[3.62,.21,.76]],
 mount:[[3.325,.49,.8,.91]],
 tool:[[7.33,.34,.82]],
 lift:[[5.2,1.98,2.1]],
 unbox:[[.255,.32,.94,.68],[7.34,.1,.51,.77,.21]],
 crimp:[[7.335,.15,.78,.85],[3.62,.21,.63,1.08,.46]],
 relay:[[7.49,.18,.72],[3.62,.21,.72,.92,.19]]
}
const priority={tap:1,step:1,lock:2,tool:2,reject:4,unlock:4,credit:4}
const active=new Set()
let ctx,bus,buffer,lift,sequence=0,action=0,last='',lastAt=-Infinity
function stopAction(){
 ++action
 for(const source of active)source.stop()
 active.clear()
}
window.addEventListener('mp-audio-change',event=>{
 if(!bus||event.detail==='radio')return
 bus.gain.value=audioLevel('effects')
 // Silence queued cuts too. Unmuting must never replay a pending decode.
 if(!bus.gain.value){stopLift();stopAction();last='';lastAt=-Infinity}
})
export function stopLift(){
 ++sequence
 if(lift){lift.stop();lift=null}
}
// A first AudioContext can block the main thread while the device opens.
// Initialise the shared bus under the loading screen after a user action.
// No source is started here. Muted sessions never acquire a device.
export function prepareEffects(){
 if(!audioLevel('effects')||!window.AudioContext)return
 try{
  if(!ctx){
   const next=new AudioContext(),output=next.createGain()
   output.gain.value=audioLevel('effects')
   output.connect(next.destination)
   ctx=next;bus=output
  }
  if(!buffer){
   const binary=atob(recording.split(',')[1])
   const bytes=new Uint8Array(binary.length)
   for(let i=0;i<bytes.length;i++)bytes[i]=binary.charCodeAt(i)
   buffer=ctx.decodeAudioData(bytes.buffer).catch(()=>{buffer=null;return null})
  }
  return buffer
 }catch{return null}
}
export async function sound(kind){
 if(!audioLevel('effects')||!window.AudioContext||!Object.hasOwn(cues,kind))return
 const lifting=kind==='lift',now=performance.now()
 if(lifting)stopLift()
 else{
  const age=now-lastAt
  if(kind===last&&age<(kind==='reject'?260:kind==='tap'?95:75))return
  if(age<80&&(priority[kind]??3)<(priority[last]??3))return
  stopAction()
  last=kind;lastAt=now
 }
 const id=lifting?sequence:action
 try{
  const pending=prepareEffects()
  if(!pending)return
  if(ctx.state==='suspended')await ctx.resume()
  const clip=await pending
  if(!clip||!audioLevel('effects')||id!==(lifting?sequence:action))return
  const at=ctx.currentTime
  for(const [offset,len,volume,rate=1,delay=0] of cues[kind]){
   const source=ctx.createBufferSource(),gain=ctx.createGain()
   const begin=at+delay,end=begin+len/rate
   source.buffer=clip
   source.playbackRate.value=rate
   gain.gain.setValueAtTime(0,begin)
   gain.gain.linearRampToValueAtTime(volume,begin+.004)
   gain.gain.setValueAtTime(volume,end-.023)
   gain.gain.linearRampToValueAtTime(0,end)
   source.connect(gain);gain.connect(bus)
   source.onended=()=>{
    source.disconnect();gain.disconnect()
    active.delete(source)
    if(lift===source)lift=null
   }
   source.start(begin,offset,len)
   if(lifting)lift=source
   else active.add(source)
  }
 }catch{} // A blocked audio device must not interrupt the game.
}
