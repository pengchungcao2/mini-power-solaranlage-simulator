import {V,Y,rad,litWindows} from './art.js'
import {makeDaySky} from './day-sky.js'
import {makePrecipitation} from './weather-field.js'

// The roof faces local +Z, positive azimuth turns it westward. Use the same
// solar vector as the production model for the light, sky and moving shadows.
export function makeSunClock(scene,sun,invalidate,renderer){
 const weatherField=makePrecipitation(scene,renderer)
 const sky=makeDaySky(scene,sun)
 const original={sun:sun.position.clone()}
 const direction=V(),defaultSun=original.sun.clone().sub(sun.target.position).normalize()
 let active=false
 function construction(){
  sky.illuminate(defaultSun,'normal','normal')
  sun.position.copy(original.sun)
 }
 construction()
 function set(solar,azimuth,weather,preview){
  active=true
  direction.set(solar.west,solar.up,solar.south).normalize().applyAxisAngle(Y,-rad(azimuth))
  const view=preview||{kind:weather},kind=view.kind
  const day=sky.illuminate(direction,weather,kind,view)
  if(preview)weatherField.set(view,day)
  else weatherField.clear()
  litWindows(1-day);invalidate()
 }
 function reset(){
  if(!active)return
  active=false;weatherField.clear();construction()
  litWindows(0);invalidate()
 }
 return {set,reset,tick:weatherField.tick,reframe:weatherField.reframe,airDensity:sky.airDensity}
}
