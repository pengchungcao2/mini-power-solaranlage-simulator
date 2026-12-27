// Shared car and wallbox settings. The daily ledger always uses the simulated
// AC energy of each installation, not the wallbox rating times the plug-in time.
import {normalizeEV,evLimits,evModes,evMinimum,evMaximum} from './ev-charge.js'
import {reading} from './lab-profiles.js'

const formats=[0,1,2,3,4].map(d=>new Intl.NumberFormat('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}))
const n=(x,d=0)=>Number.isFinite(x)?formats[d].format(x):'–'
const kw=w=>n(w/1000,w%1000===0?0:w%10===0?2:3)+' kW'
const kwh=x=>n(x,2)+' kWh'
const names={fixed:'Sofort laden',solar:'Nur PV-Überschuss',reserve:'PV + Netz vor Abfahrt',cheap:'Nur im Tarifzeitfenster'}
const weekdays=['Mo','Di','Mi','Do','Fr','Sa','So']
const months=['Januar','Februar','März','April','Mai','Juni','Juli','August','September','Oktober','November','Dezember']
const days=['Montag','Mo–Di','Mo–Mi','Mo–Do','Mo–Fr','Mo–Sa','Jeden Tag']
const clock=v=>String(Math.floor(v/60)).padStart(2,'0')+':'+String(v%60).padStart(2,'0')
const label=(title,body)=>'<label class="l-field"><span>'+title+'</span>'+body+'</label>'
const options=(key,title,value,rows)=>label(title,'<select data-k="'+key+'">'+rows.map(([id,text])=>'<option value="'+id+'"'+(id===value?' selected':'')+'>'+text+'</option>').join('')+'</select>')
const field=(v,key,title)=>{
 const [min,upper]=evLimits[key],max=key==='limit'?evMaximum(v.phases):upper
 return label(title,'<input type="number" data-k="ev.'+key+'" required min="'+min+'" max="'+max+'" step="any" value="'+v[key]+'">')
}
const time=(v,key,title)=>label(title,'<input type="time" data-k="ev.'+key+'" step="300" required value="'+clock(v[key])+'">')
const grid=(content,cls='')=>'<div class="ev-grid '+cls+'">'+content+'</div>'
const note=text=>'<p class="l-dim">'+text+'</p>'
const warning=text=>'<p class="ev-warning">'+text+'</p>'

export function changeGarage(p,key,value){
 const ev=normalizeEV(p.ev)
 if(key==='enabled')ev.enabled=value===true||value==='true'
 else if(key==='mode'&&evModes.includes(value))ev.mode=value
 else if(key==='phases'&&[1,3].includes(+value)&&ev.phases!==+value){
  ev.phases=+value
  ev.limit=ev.phases===1?evMaximum(1):11000
 }else if(Object.hasOwn(evLimits,key)&&value!==null&&value!==''&&Number.isFinite(+value))ev[key]=+value
 return normalizeEV(ev)
}

function guidance(s,v){
 const {p}=s,threshold=evMinimum(v.phases)
 const mode={
  fixed:'Zu Hause lädt das Auto sofort bis zum Ziel.',
  solar:'Nur der Überschuss nach Haushalt und Hausspeicher lädt das Auto.',
  reserve:'Zuerst lädt der Überschuss. Vor der Abfahrt ergänzt das Netz bei Bedarf.',
  cheap:'Das Auto lädt nur im Tarifzeitfenster. Der Sonderpreis gilt nur für seinen Netzbezug.'
 }
 const flags=[]
 if(v.limit<threshold)flags.push('Laden pausiert. Das eingestellte Limit liegt unter '+kw(threshold)+'.')
 else if(v.mode==='solar'&&s.result.runs.every(r=>!r.year||r.rig?.ac<threshold)&&s.result.runs.some(r=>r.year))
  flags.push('Die PV-Leistung am Wechselrichter bleibt unter der Mindestleistung der Wallbox. Reines Überschussladen ist hier nicht möglich.')
 if(v.back===v.leave)flags.push('Gleiche Zeiten bedeuten 24 Stunden außer Haus je Fahrtag.')
 if(v.mode==='cheap'&&v.cheapFrom===v.cheapTo)flags.push('Gleiche Tarifzeiten bedeuten, dass der Sonderpreis ganztägig gilt.')
 if(v.km*v.consumption/100>v.capacity*v.target/100)flags.push('Die Tagesstrecke braucht mehr Energie als beim Ladeziel im Akku ist.')
 if(reading(p))flags.push('Enthält das Zählerprofil schon Autostrom? Dann „Ohne E-Auto“ wählen, damit das Laden nicht doppelt zählt.')
 const oldBox=p.home?.some(x=>x.type==='wallbox')
 return note(mode[v.mode]+' Ladebeginn ab '+kw(threshold)+'.'+(oldBox?' Die separate Wallbox in der Geräteliste pausiert, solange das E-Auto aktiv ist.':''))+
  (flags.length?warning(flags.join(' ')):'')
}

function ledger(s,v,annual=false){
 const rows=s.result.runs.map((r,i)=>{
  const id='ABCD'[i],value=annual?r.year:r.days?.[s.day]?.e
  if(!Number.isFinite(value?.evAc))return '<li><b>'+id+'</b><span>Keine Ladebilanz · Technik prüfen</span></li>'
  const {evAc,evPv,evGrid,evGain,evLoss,evDrive,evUnmet,evCost,evMiss,evInitial,evEnd,evShort,evDepartures}=value
  const distance=evDrive*100/v.consumption,missing=evUnmet*100/v.consumption
  const percent=evAc>0?Math.max(0,Math.min(100,100*evPv/evAc)):0
  const detail=(name,figure,extra)=>'<div><small>'+name+'</small><strong>'+figure+'</strong><span>'+extra+'</span></div>'
  const status=[]
  if(Math.abs(evEnd-evInitial)>=.005)status.push('Akku '+n(evInitial,2)+' → '+kwh(evEnd))
  if(annual&&evDepartures>0)status.push('Ladeziel bei '+n(evDepartures-evShort)+' von '+n(evDepartures)+' Abfahrten erreicht')
  const problem=missing>1e-6?(missing<.05?'Unter 0,1':n(missing,1))+' km fehlen für die geplante Strecke.':
   !annual&&evMiss>1e-6?'Bei Abfahrt fehlten '+(evMiss<.005?'unter 0,01 kWh':kwh(evMiss))+' zum Ladeziel. Die Strecke war trotzdem möglich.':''
  return '<li><b>'+id+'</b><div class="ev-values">'+
    detail('Wallbox',kwh(evAc),kwh(evPv)+' aus PV')+
    detail('Im Auto geladen',kwh(evGain),kwh(evLoss)+' Verlust')+
    detail('Gefahren',n(distance,1)+' km',kwh(evDrive)+' verbraucht')+
    detail('Netzkosten',n(evCost,2)+' €',kwh(evGrid)+' aus dem Netz')+
    (evAc>0?'<div class="ev-sources" title="'+n(percent,1)+' % Solarstrom an der Wallbox"><span style="width:'+percent.toFixed(3)+'%"></span></div>':'')+
    (status.length?'<span class="ev-soc">'+status.join(' · ')+'</span>':'')+
    (problem?warning(problem):'')+'</div></li>'
 }).join('')
 return '<div class="ev-results" aria-live="polite"><ul aria-label="'+(annual?'Ladebilanz im Modelljahr':'Ladebilanz am gewählten Tag')+'">'+rows+'</ul></div>'
}

function balance(s,v){
 const ref=s.result.runs.find(r=>r.days?.[s.day])
 if(!ref)return warning('Für die Ladebilanz zuerst unter „Technik“ eine gültige Variante wählen.')
 const d=ref.days[s.day],price=v.mode==='cheap'?v.cheapRate:s.p.rate
 const dates=ref.days.flatMap((x,i)=>x.m===d.m?[[i,weekdays[i%7]+' '+x.date+'.']]:[])
 const calendar='<div class="ev-date"><strong>Ladebilanz</strong>'+
  options('day','Tag der Ladebilanz',s.day,dates)+options('month','Monat der Ladebilanz',d.m,months.map((x,i)=>[i,x]))+
  '<button type="button" class="l-small" data-act="tab:4">Tagesverlauf</button></div>'
 return calendar+ledger(s,v)+
  '<details data-group="garageYear"><summary>Jahresbilanz des E-Autos</summary>'+ledger(s,v,true)+'</details>'+
  '<div class="ev-setting">'+note('Netzkosten = Ladestrom aus dem Netz × '+n(price,Math.abs(price*100-Math.round(price*100))<1e-8?2:4)+' €/kWh. Bereits im Strombezug enthalten. Entgangene Einspeisevergütung und Kaufpreis sind hier nicht eingerechnet.')+'</div>'
}

export function garageView(s){
 const v=normalizeEV(s.p.ev)
 const title=v.enabled?n(v.km,Number.isInteger(v.km)?0:1)+' km je Fahrtag · '+kw(v.limit):'Aus'
 const car=options('ev.enabled','Fahrzeug',v.enabled,[[false,'Ohne E-Auto'],[true,'E-Auto mit Wallbox']])
 const open='<details class="ev-garage" data-group="garage"><summary><b>E-Auto &amp; Wallbox</b><span class="ev-summary">'+title+'</span></summary>'
 if(!v.enabled)return open+grid(car,'ev-start')+'</details>'
 const settings=grid(car+options('ev.mode','Lademodus',v.mode,evModes.map(id=>[id,names[id]]))+
  options('ev.phases','Wallbox',v.phases,[[1,'1-phasig'],[3,'3-phasig']])+field(v,'limit','Ladegrenze (W)'),'ev-config')
 const tariff=v.mode==='cheap'?grid(time(v,'cheapFrom','Tarif ab')+time(v,'cheapTo','Tarif bis')+field(v,'cheapRate','Ladestrom (€/kWh)'),'ev-tariff'):''
 const travel=grid(field(v,'km','km je Fahrtag')+options('ev.days','Fahrtage',v.days,days.map((label,j)=>[j+1,label]))+
  time(v,'leave','Abfahrt')+time(v,'back','Rückkehr'))
 const carDetails='<details data-group="garageCar"><summary><b>Fahrzeug &amp; Akku</b><span class="ev-setting">'+
  n(v.capacity,Number.isInteger(v.capacity)?0:1)+' kWh · Ziel '+n(v.target)+' %</span></summary>'+
  grid(field(v,'capacity','Nutzbarer Akku (kWh)')+field(v,'eff','Ladewirkungsgrad (%)')+field(v,'consumption','Verbrauch (kWh/100 km)')+
   field(v,'initial','Start am 1. Januar (%)')+field(v,'target','Ladeziel (%)'),'ev-car')+
  note('Das Modelljahr beginnt montags um 00:00 Uhr. Die Fahrtenergie wird bei Abfahrt abgezogen. Die Ladegrenze muss zu Auto, Wallbox und Anschluss passen.')+'</details>'
 return open+settings+tariff+travel+carDetails+'<div class="ev-guide">'+guidance(s,v)+'</div>'+balance(s,v)+'</details>'
}
