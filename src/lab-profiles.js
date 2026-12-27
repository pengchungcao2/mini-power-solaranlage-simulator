// Open Power System Data, 2020, Data Package Household Data v2020-04-15.
// Source: CoSSMic, https://data.open-power-system-data.org/household_data/2020-04-15/
// CC BY 4.0 https://creativecommons.org/licenses/by/4.0/ . Changes: difference
// cumulative DE_KN readings in recorded order, Wh rounding, omit 29 February.
import profiles from './lab-opsd.json' with {type:'json'}
export const profileOptions=[['own','Eigene Planung'],...Object.entries(profiles).map(([id,y])=>[id,'Konstanz · '+y.name+' · '+Math.round(totalWh(y.wh)/1000)+' kWh'])]
export function totalWh(v){return v.reduce((a,x)=>a+x,0)}
export function reading(p){return p.profile==='import'?p.readings:profiles[p.profile]?.wh}
export function normalizeMeter(p){
 const id=p.profile
 let retained={}
 if(id==='import'||p.readings!=null){
   if(!Array.isArray(p.readings)||p.readings.length!==35040||!p.readings.every(v=>Number.isFinite(v)&&v>=0&&v<=250000))throw Error('Ungültige Zählerreihe.')
   retained={readings:p.readings.slice()}
   if(id==='import')return {profile:id,...retained,addHome:!!p.addHome}
 }
 const valid=typeof id==='string'&&Object.hasOwn(profiles,id)
 return {...retained,profile:valid?id:'own',addHome:valid&&!!p.addHome}
}
export function loadFromCsv(text){
 const parts=text.replace(/^\uFEFF/,'').trim().split(/\r?\n/)
 if(!/^Zeit;Verbrauch_kWh$/i.test(parts.shift()))throw Error('Kopfzeile „Zeit;Verbrauch_kWh“ fehlt.')
 const leap=parts.length===35136||parts.length===8784
 const step=parts.length===8760||parts.length===8784?60:15
 if(parts.length!==(leap?366:365)*1440/step)throw Error('Vollständiges Jahr in Stunden oder Viertelstunden erforderlich.')
 const year=Number(parts[0].slice(0,4)),zero=Date.UTC(year,0,1),leapYear=new Date(Date.UTC(year,1,29)).getUTCDate()===29
 if(year<1900||year>2200||leapYear!==leap)throw Error('Jahr oder Anzahl der Zeiträume prüfen.')
 const readings=[]
 for(const [j,line] of parts.entries()){
  const [stamp,v,...rest]=line.trim().split(';')
  const expected=new Date(zero+j*step*60000).toISOString().slice(0,16).replace('T',' ')
  if(stamp!==expected)throw Error('Zeile '+(j+2)+' erwartet '+expected+'. Doppelte Zeiten und Lücken prüfen.')
  if(rest.length||!/^\d{1,4}(?:[.,]\d{1,6})?$/.test(v||''))throw Error('Verbrauch in Zeile '+(j+2)+' prüfen. Keine Zählerstände eintragen.')
  const wh=Number(v.replace(',','.'))*1000/(step/15)
  if(wh>250000)throw Error('Wert zu groß in Zeile '+(j+2)+'. Bitte kWh je Intervall verwenden.')
  if(stamp.slice(5,10)==='02-29')continue
  for(let i=0;i<step/15;i++)readings.push(+wh.toFixed(5))
 }
 return readings
}
export function template(){
 const zero=Date.UTC(2025,0,1)
 return '\ufeffZeit;Verbrauch_kWh\r\n'+Array.from({length:35040},(_,i)=>
  new Date(zero+i*900000).toISOString().slice(0,16).replace('T',' ')+';').join('\r\n')+'\r\n'
}
