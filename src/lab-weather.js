// Deutscher Wetterdienst, Climate Data Center. A full non-leap calendar from
// 18 true-solar hourly exposures per day. See research/labor27/weather-manifest.json.
// Shift the solar clock only, not the demand file. DST switches before sunrise.
import stations from './lab-weather.json' with {type:'json'}
export const observedWeather=[['dwd2019','Messjahr 2019'],['dwd2022','Messjahr 2022'],['dwd2024','Messjahr 2024']]
export const observedWeatherFor=id=>Object.hasOwn(stations,id)?observedWeather.filter(([key])=>Object.hasOwn(stations[id],key)):[]
export const observationInfo=(p)=>Object.hasOwn(stations,p.city)&&Object.hasOwn(stations[p.city],p.weather)?stations[p.city][p.weather]:undefined
const cache=new Map()
export function observationYear(p){
 const info=observationInfo(p)
 if(!info)return null
 if(cache.has(info))return cache.get(info)
 const year=+p.weather.slice(3)
 const lastSunday=m=>31-new Date(Date.UTC(year,m,31)).getUTCDay()
 const bytes=Uint8Array.from(atob(info.data),c=>c.charCodeAt(0))
 if(bytes.byteLength!==6570*6)throw Error('Wetterdaten unvollständig.')
 const view=new DataView(bytes.buffer)
 const list=Array.from({length:365},(_,day)=>{
  const at=new Date(Date.UTC(2023,0,1+day)),m=at.getUTCMonth(),d=at.getUTCDate()
  const utcOffset=m>2&&m<9||m===2&&d>=lastSunday(2)||m===9&&d<lastSunday(9)?2:1
  const ghi=[],dhi=[],air=[]
  for(let i=0;i<18;i++){
    const start=6*(day*18+i)
    // 0.1 J/cm² over 3600 s => 1 / 3.6 W/m².
    ghi.push(view.getUint16(start,true)/3.6)
    dhi.push(view.getUint16(start+2,true)/3.6)
    air.push(view.getInt16(start+4,true)/10)
  }
  return {doy:day+1,utcOffset,profiles:[[ghi,dhi]],air}
 })
 cache.set(info,list)
 return list
}
