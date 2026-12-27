// The station climatology has bright, intermediate and overcast classes.
// Precipitation is a scenario, not an additional measured radiation class.
export const weatherOptions=[['normal','Auto'],['clear','Sonnig'],['cloudy','Bewölkt'],['rain','Regen'],['snow','Schnee']]
export const overcast=weather=>weather==='cloudy'||weather==='rain'||weather==='snow'
export const lightSnowLoss=.15
export const weatherHint=weather=>weather==='snow'?'Bewölkt · leichte Schneedecke −15 %':
 weather==='rain'?'Regen · gleiche Ertragskurve wie bewölkt':weather==='normal'?'Typisches Wetter am Standort':''

// Keep the experiment out of serialized games, installation quotes and the
// annual projection. Accumulated meter readings remain real game progress.
const trials=new WeakMap()
const minute=s=>s.days*1440+s.minute
export const stopWeatherTrial=s=>trials.delete(s)
export function startWeatherTrial(s,weather){
 if(!s||!weatherOptions.some(([id])=>id===weather&&id!=='normal'))return false
 trials.set(s,{weather,end:minute(s)+1440})
 return true
}
export const weatherTrial=s=>trials.get(s)
export const trialRemaining=s=>Math.max(0,(trials.get(s)?.end??0)-minute(s))
