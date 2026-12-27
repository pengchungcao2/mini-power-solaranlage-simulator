import {CITIES,solarVector} from './energy.js'
import {observationYear} from './lab-weather.js'

const clamp=x=>Math.min(1,Math.max(0,x))
const offsets=new WeakMap()

// Recover the solar hour angle at civil noon from the same ephemeris as
// the yield model. This includes longitude, equation of time and DST once.
function solarOffset(city,day){
 if(!offsets.has(day)){
  const lat=CITIES.find(s=>s.id===city).lat*Math.PI/180
  const {west,south,up}=solarVector(city,0,720,day)
  const hourAngle=Math.atan2(west,up*Math.cos(lat)+south*Math.sin(lat))
  offsets.set(day,hourAngle*12/Math.PI)
 }
 return offsets.get(day)
}

// Visual multipliers only. DWD bins span 03–04 through 20–21 true solar
// time. Interpolate the unshaded horizontal components at the frame centre.
export function daylight(p,day,minute,sun){
 const row=observationYear(p)?.[day]
 if(!row)return {beam:1,sky:1}
 if(sun.y<=0)return {beam:0,sky:1}
 const t=(minute+2.5)/60+solarOffset(p.city,row)-3.5
 const i=Math.floor(t),f=t-i
 const at=a=>(a[i]??0)*(1-f)+(a[i+1]??0)*f
 const [global,diffuse]=row.profiles[0],ghi=at(global)
 // Below the lab's low-sun threshold, all irradiance is diffuse. Scale
 // direct light to a bright 850 W/m² normal beam and retain ambient fill.
 const beam=clamp((ghi-at(diffuse))/(850*Math.max(.06,sun.y)))*clamp((sun.y-.06)/.04)
 const sky=1-.12*(1-clamp(ghi/(900*Math.max(.1,sun.y))))*clamp(sun.y/.15)
 return {beam,sky}
}
