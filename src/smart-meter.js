import {device} from './rules.js'
// Verified meter combinations and URLs in tmp/orbit36/meters.md. A match
// applies to one system, never to every device from the same manufacturer.
export const meters={
 gen2:'Anker SOLIX Smart Meter Gen 2',anker:'Anker SOLIX Smart Meter',
 pro:'Shelly Pro 3EM',shelly:'Shelly 3EM',pro400:'Shelly Pro 3EM-400',pro63:'Shelly Pro 3EM-3CT63',em50:'Shelly Pro EM-50',
 ir:'everHome EcoTracker IR',tracker:'everHome EcoTracker',ep1:'everHome EcoTracker P1',
 ct:'Zendure Smart Meter 3CT',d0:'Zendure Smart Meter D0',p1:'Zendure Smart Meter P1',satellite:'Zendure Satellite Monitor CT',
 hmeter:'Hoymiles HMeter-CT-T120-RW',hit:'Hoymiles HIT · Set-Zähler + CT',
 ef:'EcoFlow Smart Meter',efpro:'EcoFlow × Shelly Smart Meter',efp1:'EcoFlow P1 Meter',dual:'EcoFlow Dual Channel Smart Meter',
 wizard:'HomeWizard P1',tibber:'Tibber Pulse IR',
 dtsu:'Huawei DTSU666-H',yds:'YDS60-C24',dtsu71:'DTSU71',dhsu:'DHSU1079-CT'
}
const anker=['gen2','anker','pro','shelly'],bank=[...anker,'ir']
const zendure=['ct','d0','p1','pro','shelly','ir']
const solarflow=[...zendure,'tracker'],sf24=[...zendure,'ep1','pro400','pro63']
const sxt=['pro','shelly','em50','ir','ep1'],hi=['hmeter','pro','ir']
const stream=['ef','efpro','pro'],stream5=[...stream,'shelly','efp1','dual','wizard','ir','tibber']
const mb=['dtsu','yds'],map=[...mb,'dtsu71','dhsu']
const hyper=['pro','shelly','satellite']
const systems={
 solix:bank,solix4:bank,zen:solarflow,sf2400pro:sf24,hiX:hi,hiAC:hi,
 eco:stream,eco5:stream5,sxt500:sxt,sxt500pro:sxt,huawei15:mb,huawei15b:['dtsu'],
 sf2400ac:solarflow,sf2400acplus:sf24,streamac5000:stream5,
 // Laboratory catalogue IDs. Include only exact matches, e.g. HIT G3S
 // remains separate from the documented game HIT G3.
 // Anker Germany's AE111 FAQ confirms the same meter list for Max and Max AC.
 sb3pro:bank,sb4pro:bank,sbmax:anker,sbmaxac:anker,sb2pro:anker,sb2plus:anker,sb2ac:anker,
 sf800pro2:solarflow,sf800pro:solarflow,sf800plus:zendure,sf1600acplus:sf24,sf800:['pro','shelly'],
 hb4020x:hi,hb4020ac:hi,hb1920ac:['hmeter','pro','tracker'],
 streamultra:stream,stream5000:stream5,sun15mb0:mb,hyper2000:hyper,hyper2000inv:hyper,msa2:['pro','tracker']
}
export function meterOptions(id,hub){
 if(typeof id!=='string')return []
 if(/^sun(5|6|8|10|12)map0$/.test(id)||device(id)?.map0)return map
 if(/^hit(10|12|15|20)b?$/.test(id))return ['hit']
 const options=Object.hasOwn(systems,id)?systems[id]:[]
 return hub==='dock'&&options===bank?anker:options
}
export const meterFixed=id=>meterOptions(id).length===1
export const meterKey=(id,key,hub)=>meterOptions(id,hub).includes(key)?key:null
const p1=['ep1','p1','efp1','wizard'],optical=['ir','d0','tibber','tracker']
const serial=['hit',...map]
export function meterMatch(id,key,hub){
 const options=meterOptions(id,hub)
 if(!options.includes(key)){
  if(!options.length)return {status:'unknown',note:'Keine bestätigte Kopplung für dieses Gerät.'}
  if(hub==='dock'&&key==='ir')return {status:'incompatible',note:'Für das Power Dock ist ein Anker- oder Shelly-Zähler erforderlich.'}
  if((options===bank||options===anker)&&['pro400','pro63'].includes(key))
   return {status:'incompatible',note:'Die Anker-App unterstützt nur die Standardmodelle ohne Zusatz. Auch 3EM-63T Gen3 und Pro 3EM 2×50A sind ausgeschlossen.'}
  if(id==='huawei15b')return {status:'fixed',note:'Der DTSU666-H gehört zu diesem Set.'}
  if(options===mb&&['dtsu71','dhsu'].includes(key))
   return {status:'unknown',note:'SUN2000MB ab V200R023C10SPC200 erforderlich. Firmware im Spiel unbekannt.'}
  if(serial.includes(options[0])!==serial.includes(key)||key==='hit'&&options[0]!=='hit')
   return {status:'incompatible',note:'Der direkte Anschluss am vorgesehenen Messport passt nicht.'}
  return {status:'unknown',note:'Für dieses System ist keine direkte Kopplung belegt.'}
 }
 const notes=[]
 if(p1.includes(key))notes.push('Freier P1-Anschluss am Hauszähler nötig.')
 if(optical.includes(key))notes.push('Passende, freigeschaltete optische Schnittstelle nötig.')
 if((options===bank||options===anker)&&['shelly','pro'].includes(key))notes.push('Nur die Standardversion ohne Zusatz. Aktuelle Anker-App, passende Firmware und Shelly Cloud nötig.')
 if((id==='solix'||id==='sb3pro')&&key==='ir')notes.push('Nur mit aktueller Firmware und Freigabe für „Eigenverbrauch“ in der Anker-App. Eine Verbrauchsanzeige allein reicht nicht.')
 if(options===hi)notes.push(key==='hmeter'?'Mit S-Miles Home im selben Heimnetz koppeln.':'Erst in der Hersteller-App koppeln, dann im selben WLAN mit S-Miles Home verbinden.')
 if(options===stream5&&['pro','shelly','tibber'].includes(key))notes.push('Online-Verbindung nötig. Keine lokale Steuerung.'+(key==='pro'?' Nur SPEM-003CEBEU120 oder SPEM-003CEBEU.':''))
 if(id==='msa2'&&key==='tracker')notes.push('Gleiches WLAN. Kommunikation V01.04.01, Wechselrichter V1.04.01, App ab V1.5.0.')
 // HIT-(5–20)L-G3 manual, p.43. Both supplied variants have the same model name.
 if(key==='hit')notes.push('Hoymiles Meter-1T-G3 · RS485')
 if(map.includes(key))notes.push('RS485 · Ausführung durch den Fachbetrieb prüfen lassen.')
 return {status:'compatible',note:notes.join(' ')}
}
export const meterFor=(id,key,hub)=>{
 const selected=key==null||key===false?meterOptions(id,hub)[0]:meterKey(id,key,hub)
 return selected?meters[selected]:''
}
export function resetMeter(plan,id){
 if(!meterKey(id,plan.meterId))delete plan.meterId
 plan.meterLan=false
}
// Earlier paid receipts retain the shorter SunEnergyXT compatibility-list
// spelling. Recognize it during inspection without rewriting the receipt.
export const meterIdOf=label=>label==='Shelly EM-50'?'em50':Object.keys(meters).find(k=>meters[k]===label)

// One visual identity for the inspected item and its commissioning diagram.
export function meterFamily(label){
 if(label==='Anker SOLIX Smart Meter Gen 2')return 'AE1X0'
 if(label==='Huawei DTSU666-H')return 'DTSU666-H'
 const key=meterIdOf(label)
 if(p1.includes(key))return 'P1'
 if(optical.includes(key))return 'IR'
 if(serial.includes(key))return 'RS485'
 if(key)return key.startsWith('pro')||['shelly','em50'].includes(key)?'Shelly':'CT'
 return label?.includes('LAN')?'LAN':'Funk'
}

// Game equipment, independent of the energy counters and imported load
// profiles. A standalone HMS has no meter. An HMS paired with HiBattery
// is part of the storage system and uses that system's included meter.
export function receiptMeter(receipt){
 const label=Array.isArray(receipt?.items)&&receipt.items.find(i=>i?.meter)?.label
 return label||(receipt?.meterLan?'Smart Meter · LAN · Spielmodell':meterFor(receipt?.model,receipt?.meterId))
}

// The existing system test commissions the complete kit in one step.
// The active device changes only when a retrofit also passes its test.
export function installedMeter(g){
 if(g.checked===false)return ''
 const latest=Array.isArray(g.retrofit?.history)&&g.retrofit.history.findLast(o=>o?.phase==='done'&&o.meterId)
 if(latest)return meterFor(latest.acStorage||latest.dev,latest.meterId,latest.hub)
 const name=meterFor(g.dev)
 if(!name)return ''
 const receipt=g.receipt
 if(!receipt?.model||receipt.model===g.dev){
  const label=Array.isArray(receipt?.items)&&receipt.items.find(i=>i?.meter)?.label
  if(label)return label
 }
 return g.checked?name:''
}
