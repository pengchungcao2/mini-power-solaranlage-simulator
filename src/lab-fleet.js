import {asBuilt} from './lab-installed.js'
import {towerPlan,towerSource} from './lab-expansion.js'
import {lookup,resolveRig} from './lab-efficiency.js'
import {acStorage} from './ac-retrofit.js'
import shelf from './lab-shop.json' with {type:'json'}
const map=new Map(),packs=new Map()
for(const [,,,,vs] of shelf)for(const [id,,,,m] of vs){
 if(m.multi&&m.units)map.set(id,m)
 else if(m.bat&&m.units&&!m.withoutHub)packs.set(id,m)
}
export function groupOffer(id,bat){
 const m=map.get(id)
 return m&&m.bat===bat?m:null
}
// A single battery stack and two independent inverters can have identical
// kWh. Restore the parts list only from a matching local shop variant.
export function materialOffer(r,c){
 const m=packs.get(r.offerVariant)
 if(!m||r.group||r.host||r.bat!==m.bat||(r.kit||'')!==(m.kit||''))return null
 // For an AC battery inverter the rig selects the separate PV inverter.
 if(m.inv&&m.inv!==r.inv&&c.inverters.find(x=>x.id===m.inv)?.kind!=='battery')return null
 const b=c.batteries.find(x=>x.id===m.bat)
 if(!b||!(m.kwh>0))return null
 let kwh=0
 for(const [key,n] of Object.entries(m.units)){
  const module=c.batteries.find(x=>x.id===key)
  if(!(module?.nominal>0)||!Number.isInteger(n)||n<1)return null
  kwh+=module.nominal*n
 }
 if(Math.abs(kwh-m.kwh)>.00001)return null
 const expected=m.bat==='hione8bg3'?m.units.hione8bg3*b.usable:
  !m.kit&&Math.abs(m.kwh-b.nominal)>.00001?m.kwh:0
 return Number.isFinite(r.capacity)&&Math.abs(expected-r.capacity)<.00001?m:null
}
export function resolveScenario(p,r,c){
 const ac=r.installed&&p.acStorage===r.bat&&r.route==='ac'&&acStorage(r.bat)
 const pair=(p.dev==='hmsduo'||p.dev==='hmsmix')&&r.installed&&r.inv==='hms20004wb'&&(!r.bat||ac)
 if(ac||pair){
  const v=resolveRig(p,r,c)
  v.installed=true
  if(ac){
   v.acStorage=ac.id
   v.units??=ac.id==='sf2400ac'?{ab3000x:1}:{[ac.id]:1}
   v.notices.unshift('AC-Nachrüstung. Der Mikro-Wechselrichter bleibt in Betrieb. Nur sein Überschuss lädt den Speicher.')
  }
  if(!pair){
   v.label=v.i.name+' + '+ac.name
   return v
  }
  const mixed=p.dev==='hmsmix'
  const rig=p.spatial?.rig,small=c.inverters.find(x=>x.id==='hms8002wb')
  const second=mixed?small:v.i
  v.microPair=rig?.microPair&&rig.primary==='hms'?[second,v.i]:[v.i,second]
  v.label=(mixed?'Hoymiles HMS-800 + HMS-2000':'2 × Hoymiles HMS-2000')+(ac?' + '+ac.name:'')
  v.ac=Math.min(p.limit,800)
  v.notices=v.notices.filter(s=>!s.startsWith('Mehr Stränge als MPPT'))
  v.notices.unshift('Zwei Mikro-Wechselrichter mit gemeinsamem 800-W-Limit im Spiel. Die Direktumwandlung ist eine Näherung für den Verbund.')
  return v
 }
 const original=asBuilt(p,r,c)
 const group=groupOffer(r.group,r.bat)
 const edited=r.towerPacks&&towerPlan(original||group,r.towerPacks,c)
 if(r.towerPacks&&(!edited||r.pack)){
  const v=resolveRig(p,r,c)
  v.errors.push('Die Zusatzakkus passen nicht zum gespeicherten Verbund.')
  return v
 }
 const plant=original&&(edited||original)
 if(plant){
  const v=resolveRig(p,{...r,capacity:plant.kwh},c)
  const value=plant.multi?fleet(p,plant,v,c):v
  value.installed=true
  value.units=plant.units
  value.nominal=plant.kwh
  value.plant=plant
  const label=Object.entries(plant.units).map(([id,k])=>k+' × '+c.batteries.find(b=>b.id===id).name).join(' + ')
  value.label=label+(plant.hub?' + '+plant.hub:'')
  if(!plant.multi){
   // A missing charge rating uses the same base-unit estimate before and
   // after a pack is installed. A pack adds energy but no new inverter.
   if(value.route==='dc'&&!r.charge&&!value.b.dcCharge)value.chargeLimit=value.b.nominal*500
   value.notices=value.notices.filter(x=>!x.startsWith('Erweiterte Kapazität'))
   value.notices.unshift(label+'. Nachrüstung aus dem Spiel. Die Grundgeräte-Leistung bleibt unverändert.')
  }
  else if(plant.hub==='EcoFlow STREAM Gateway')value.fleetSource='https://de.ecoflow.com/products/stream-gateway'
  else if(plant.hub==='STREAM Parallelkabel')value.fleetSource='https://de.ecoflow.com/products/stream-parallel-cable'
  return value
 }
 const m=edited||group
 if(!m){
  const v=resolveRig(p,r,c),offer=materialOffer(r,c)
  if(offer){v.units={...offer.units};v.offerVariant=r.offerVariant}
  // The detailed editor can select an exact retail SKU without opening the
  // shop. Only its verified bill of materials identifies the supplied pack.
  else if(r.kit&&!r.offerVariant){
   const kit=materialOffer({...r,offerVariant:r.kit},c)
   if(kit)v.units={...kit.units}
  }
  return v
 }
 const v=fleet(p,m,resolveRig(p,{...r,capacity:m.kwh,kit:'',route:'auto',charge:0,discharge:0,manual:0,margin:0},c),c)
 const source=towerSource(m)
 if(source){v.plant=source;v.nominal=source.kwh}
 return v
}

const sources={
 eco:'https://de.ecoflow.com/products/ecoflow-stream-ultra-pro',
 mars:'https://de.marstekenergy.com/blogs/kaufberatung/batteriespeicher-kaufen',
 dock:'https://support.ankersolix.com/de/s/article/Wie-hoch-ist-die-maximale-Leistung-wenn-mehrere-Solarbanks-%C3%BCber-das-Anker-SOLIX-Power-Dock-parallel-angeschlossen-werden',
 mixed:'https://service.ankersolix.com/article-description/Does-Anker-SOLIX-Solarbank-4-E5000-Pro-support-multi-unit-parallel-connection'
}
// A shared power limiter never multiplies with the number of devices. For units
// with common routing, evaluate the individual curves at their share of output.
function grouped(devices,metric,defaultEta){
 const total=devices.reduce((sum,d)=>sum+d.weight,0)
 const rows=devices.map(d=>({...d,part:d.weight/total,curve:lookup(d.id,metric,defaultEta)}))
 return {
   measured:rows.every(r=>r.curve.measured),mode:rows.every(r=>r.curve.measured)?'Aus Einzeltests':'Verbund · mit Annahme',
   peak:rows.reduce((s,d)=>s+d.part*d.curve.peak,0),
   pts:rows.flatMap(d=>d.curve.pts),
   at:w=>rows.reduce((sum,d)=>sum+d.part*d.curve.at(w*d.part/d.n),0)
 }
}
export function fleet(plan,m,v,catalog){
 const u=m.units
 if(!m.multi||!u)return v
 const device=id=>catalog.batteries.find(b=>b.id===id)
 const base=v.b,n=u[base.id],reserve=1-plan.reserve/100
 const fleetLabel=Object.entries(u).map(([id,k])=>k+' × '+device(id).name).join(' + ')
 if(!n||Math.abs(Object.entries(u).reduce((s,[id,k])=>s+k*device(id).nominal,0)-m.kwh)>.0001){
  v.errors.push('Gerätezahl und Kapazität des Sets prüfen.');return v
 }
 v.kit=null;v.label=fleetLabel;v.fleet=true;v.units=u
 v.notices=v.notices.filter(x=>!/Erweiterte Kapazität|Gesamtwert|PV-Wert|als MPPT|Setkapazität|Lastpunkt|Zyklustest|Leistungswerte/.test(x))
 v.notices.unshift(fleetLabel+'. Verbund geschätzt, keine Messung des Gesamtsystems. Das AC-Limit ist gemeinsam.')
 if(m.changed)v.notices.unshift('Geänderte Zusatzakkus nur im Test. Der ursprüngliche Einkauf bleibt unverändert.')
 v.cap=m.kwh;v.usable=m.kwh*reserve
 v.fleetSource=u.streamac5000?'https://de.ecoflow.com/products/stream-ac-solar-battery':u.streamultra?sources.eco:u.venuse3?sources.mars:u.sb4pro?sources.mixed:sources.dock
 if(u.streamacpro){
  const aux=device('streamacpro'),qty=u.streamacpro
  v.aux={
   cap:aux.nominal*qty,usable:aux.nominal*qty*reserve,chargeLimit:aux.acIn*qty,dischargeLimit:aux.acOut*qty,
   cycle:grouped([{id:aux.id,n:qty,weight:1}],'ac',plan.etaAC)
  }
  v.chargeLimit=base.dcCharge||base.nominal*500
  v.notices.push('Modell mit getrennten Batterien. Zuerst wird der Ultra direkt geladen, dann die AC Pro aus dem verbleibenden AC-Überschuss. Abends versorgt zuerst der Ultra das Haus. AC Pro mit eigener Verlustrechnung. Für den Verbund gilt im Test höchstens 800 W am Hausnetz.')
  if(!base.dcCharge)v.notices.push('Für die DC-Ladung des Ultra sind 0,5 C angenommen.')
  if(!v.aux.cycle.measured)v.notices.push('AC-Pro-Rundlauf aus der Eingabe unter Standort, kein vergleichbarer Messpunkt.')
  return v
 }
 // Equal head models can carry unequal stacks. Evaluate each installed
 // head at the share of the fleet's energy physically attached to it.
 const list=m.towers?m.towers.map(({key:id,packs})=>({
  id,n:1,b:device(id),weight:packs.reduce((kwh,key)=>kwh+device(key).nominal,device(id).nominal)
 })):Object.entries(u).filter(([id])=>device(id).kind!=='expansion').map(([id,k])=>({id,n:k,b:device(id),weight:device(id).nominal*k}))
 const sum=fn=>list.reduce((s,d)=>s+d.n*fn(d.b),0)
 v.cycle=grouped(list,v.route,v.route==='dc'?plan.etaDC:plan.etaAC)
 v.notices.push('Gleichmäßige Auslastung und ein gemeinsamer Ladezustand angenommen. Wirkungsgrade nach Energieanteil der Geräte, ohne zusätzlichen Verbrauch der Steuerung.')
 if(u.venuse3||u.streamac5000){
  v.chargeLimit=base.acIn*n
  v.dischargeLimit=Math.min(plan.limit,base.acOut*n)
  v.notices.push('Zwei AC-Geräte. Die PV-Grenze richtet sich weiter nach dem separaten PV-Wechselrichter. Geräte- und Netzvorgaben prüfen.')
 }else{
  const output=d=>d.id==='sb3pro'?1200:d.id==='sb2pro'?1000:d.acOut
  v.ac=Math.min(plan.limit,u.streamultra?800:9600,sum(output))
  v.inverterMax=v.pvMax=sum(d=>d.pvMax)
  v.trackers=sum(d=>d.mppt)
  v.dischargeLimit=Math.min(v.ac,sum(d=>d.dcDischarge||d.acOut))
  v.chargeLimit=sum(d=>d.dcCharge||d.nominal*500)
  if(list.some(x=>!x.b.dcCharge))v.notices.push('Fehlende DC-Ladeleistung mit 0,5 C je Grundgerät angesetzt.')
  if(u.streamultra)v.notices.push('Gemeinsame Grenze im Modell 800 W am Hausnetz. Keine zusätzlichen Steckdosenlasten angesetzt.')
  if(u.sb3pro&&!m.hub)v.notices.push('Power Dock mit bis zu 1.200 W je E2700 Pro im Modell. BP2700 erhöht nur die Kapazität.')
  if(m.hub)v.notices.push(m.hub+' · '+list.length+' Hauptgeräte mit einem gemeinsamen Netzlimit. Anschluss und Freigabe mit einem Fachbetrieb klären.')
  else if(u.sb4pro)v.notices.push('Power Dock mit zwei E5000 Pro und einer E1600 Pro. Die Wallbox ist nur dann ein Verbraucher, wenn ein entsprechendes Lastprofil hinterlegt ist.')
  if(plan.panels.reduce((s,x)=>s+x.wp,0)>v.pvMax)v.notices.push('Generator größer als der erfasste PV-Wert. Das Modell begrenzt die Leistung.')
  if(plan.strings>v.trackers)v.notices.push('Strangzahl höher als die Zahl der Tracker. Anschlussdaten prüfen.')
 }
 return v
}
