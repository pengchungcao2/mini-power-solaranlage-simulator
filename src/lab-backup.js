import stations from './lab-portable.json' with {type:'json'}
import {active} from './lab-project.js'
export {stations}
// Isolated AC outlets only. No implicit transfer to the building circuit.
// On the battery side the idle draw is separate from delivered AC energy.
export function backupDemand(p){
 const h=p.backup
 const picks=h.loads.map(i=>p.home[i]).filter(Boolean)
 const series=new Float64Array(1440)
 let peak=0,wh=0
 for(let m=0;m<1440;m++){
  const t=(m+h.start+1440-p.shift)%1440
  let w=h.w
  for(const a of picks)if(active(a,t))w+=a.w*p.loadScale/100
  series[m]=w;peak=Math.max(peak,w);wh+=w/60
 }
 return {series,peak,wh}
}
export function backupResult(h,unit,demand){
 const {series,peak}=demand
 const available=unit.wh*Math.max(0,h.startPct-h.minPct)/100
 let left=available,served=0
 if(!peak)return {minutes:0,reason:'idle',served,left}
 if(!left)return {minutes:0,reason:'empty',served,left}
 for(let m=0;m<4320;m++){
  const ac=series[m%1440]
  if(ac>unit.ac+1e-8)return {minutes:m,reason:'overload',watts:ac,served,left}
  const need=(h.idle+100*ac/h.eff)/60
  if(need>left+1e-9){
    const part=left/need
    return {minutes:m+part,reason:'empty',served:served+ac*part/60,left:0}
  }
  left-=need
  served+=ac/60
  // Stop at the reserve before checking the next load or the 72 h cap.
  if(left<=1e-9)return {minutes:m+1,reason:'empty',served,left:0}
 }
 return {minutes:4320,reason:'limit',served,left:Math.max(0,left)}
}
