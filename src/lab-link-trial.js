import {compare,netBill} from './lab-energy.js'
import {asBuilt} from './lab-installed.js'

// Compare the entire connected fleet with tower one, including any packs
// subsequently added to that tower. Both runs use A's individual overrides.
export function compareLink(p,catalog){
 const r=p.rigs[0],parts=asBuilt(p,r,catalog)
 if(!parts?.secondary)return null
 if(r.towerPacks)return {error:'Für die geänderten Zusatzakkus fehlt ein Kaufpreis. Für den Kaufvergleich die ursprüngliche Bestückung wiederherstellen.'}
 const head=catalog.batteries.find(b=>b.id===parts.primary)
 // In this game each installed DC branch needs its own physical input.
 // Never present a payback on a roof the reference head cannot connect.
 const branches=p.panels.every(v=>v.mppt)?new Set(p.panels.map(v=>v.mppt)).size:Math.min(p.strings,p.panels.length)
 if(branches>head.mppt)return {error:'Für '+branches+' Stränge hat das erste Gerät allein zu wenige PV-Eingänge ('+head.mppt+'). Ein Kostenvergleich auf demselben Dach ist damit nicht möglich.'}
 const before=structuredClone({...p,rigs:[r]})
 const after={...p,rigs:[r]}
 const {primary,count,pack,linkCostCents}=p.spatial.rig
 const extension=count?catalog.batteries.find(b=>b.id===parts.pack):null
 const cap=Math.round(1000*(head.nominal+count*(extension?.nominal??0)))/1000
 if(count)before.spatial.rig={primary,count,pack,hosts:p.panels.map(()=>0)}
 else delete before.spatial.rig
 before.rigs[0]={...r,capacity:count?cap:0,installed:count>0}
 const a=compare(before,catalog).runs[0],b=compare(after,catalog).runs[0]
 if(!a.year||!b.year||a.rig.voltage?.caution||b.rig.voltage?.caution)
  return {error:a.error||b.error||'Bitte zuerst die Spannung und die Eingänge des Einzelgeräts prüfen.'}
 const cost=Number.isSafeInteger(linkCostCents)&&linkCostCents>0&&linkCostCents<=Math.round(p.spent*100)?linkCostCents/100:null
 const sameTrip=!p.ev.enabled||Math.abs(a.year.evDrive-b.year.evDrive)<.01&&Math.abs(a.year.evEnd-b.year.evEnd)<.01&&a.year.evShort===b.year.evShort&&a.year.evUnmet<.01&&b.year.evUnmet<.01
 const matched=sameTrip&&Math.abs(a.year.load-b.year.load)<.01&&Math.abs(a.year.short-b.year.short)<.01
 const value=x=>({kwh:x.rig.cap,usable:x.rig.usable,peak:Math.max(...x.days.map(y=>y.peakStored)),out:x.year.out,draw:x.year.grid,bill:netBill(x.year,x.plan),feed:x.year.feed,loss:x.year.loss,idle:x.year.idle,end:x.stored,car:p.ev?.enabled?x.year.evEnd:null})
 const single=value(a),pair=value(b)
 const saving=single.bill-pair.bill
 // Compare daily peak SOC above reserve, with a 1 Wh tolerance.
 const above=b.days.filter(day=>day.peakStored>single.usable+.001).length
 return {single,pair,cost,above,hub:parts.hub,heads:parts.towers.length,extraPacks:parts.towers.slice(1).reduce((n,t)=>n+t.packs.length,0),
  matched,saving,years:matched&&saving>.005&&cost?cost/saving:null}
}
