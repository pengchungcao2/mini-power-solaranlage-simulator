// Deutscher Wetterdienst, Climate Data Center, hourly precipitation, CC BY 4.0.
// WRTR 6 = liquid, 7 = solid, 8 = mixed. A solid observation does not
// establish that the precipitation was snow or that panels were covered.
import series from './lab-rain.json' with {type:'json'}
const cache=new Map()
export function wetHour(p,day,minute){
 const source=Object.hasOwn(series,p.city)?series[p.city]:null
 if(!source || !Object.hasOwn(source,p.weather))return null
 const i=day*24+Math.floor(minute/60)
 if(!Number.isInteger(i)||i<0||i>=8760)return null
 const key=p.city+':'+p.weather
 if(!cache.has(key)){
  const decoded=Uint8Array.from(atob(source[p.weather]),c=>c.charCodeAt(0))
  if(decoded.byteLength!==17520)throw Error('Niederschlagsdaten unvollständig.')
  cache.set(key,new DataView(decoded.buffer))
 }
 const code=cache.get(key).getUint16(2*i,true)
 if(code===65535)return {kind:'missing',mm:null}
 return {kind:['dry','liquid','solid','mixed','unknown'][code>>12],mm:(code&4095)*.1}
}
export function wetFrame(p,frame){
 const sample=wetHour(p,frame.day,frame.minute)
 if(!sample||!sample.mm)return null
 const power=Math.min(1,.31+Math.sqrt(sample.mm)*.285)
 // Unknown / mixed types show damp paving only. Warm-season solid
 // precipitation has no visual snow classification. No energy corrections.
 if(sample.kind==='liquid')return {snow:0,wet:.36+.64*power,fall:power}
 if(sample.kind==='solid'&&(frame.day<90||frame.day>=304))return {snow:.23*power,wet:.42,fall:power}
 return {snow:0,wet:.35+.4*power,fall:0}
}
export function conditionText(p,d,minutes,mode){
 if(mode&&mode!=='auto')return 'Wettervorschau · nur Ansicht'
 if(p.incident==='snow'&&d>=11&&d<14)return 'Szenario · Schneefall und Tauwetter'
 if(p.weather==='snow')return 'Schnee · leicht bedeckte Module (−15 %)'
 if(p.weather==='rain')return 'Regen · gleiche Ertragskurve wie bewölkt'
 const obs=wetHour(p,d,minutes)
 if(!obs)return ''
 if(obs.mm==null)return 'DWD · Datenlücke'
 if(obs.kind==='dry')return 'DWD · 0 mm'
 return 'DWD · '+({liquid:'Regen',solid:'fest',mixed:'gemischt',unknown:'Form unbekannt'})[obs.kind]+' · '+obs.mm.toFixed(1).replace('.',',')+' mm/h'
}

// From the hour after the displayed one. Prefer daytime readings so the
// viewer can see the roof. Never fabricate a reading for an empty station.
export function nextWetHour(p,day,step,kind){
 const start=day*24+Math.floor(step/12)
 let night=null
 for(let ahead=1;ahead<=8760;ahead++){
  const i=(start+ahead)%8760,d=Math.floor(i/24),h=i%24
  if(kind==='solid'&&d>=90&&d<304 || p.incident==='snow'&&d>=11&&d<14)continue
  if(wetHour(p,d,h*60)?.kind!==kind)continue
  const destination={day:d,step:h*12+6}
  if(h>=9&&h<=15)return destination
  night??=destination
 }
 return night
}
