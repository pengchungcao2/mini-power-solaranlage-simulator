import {weatherOptions,weatherHint,startWeatherTrial,stopWeatherTrial,weatherTrial} from './weather-scenarios.js'
import {weatherKind} from './weather-history.js'
const choices=Object.fromEntries(weatherOptions.map(([id,label])=>[id==='normal'?'auto':id,label]))
export function weatherPreview(){
 let mode='auto',owner,testing=false
 function sync(s){
  // A restored slot can open on the device list, before controls render.
  // Bind the sky to the same operation as the meter on the first frame.
  if(s!==owner){mode='auto';owner=s}
  const trial=weatherTrial(s)
  if(testing&&!trial)mode='auto'
  testing=!!trial
  if(trial)mode=trial.weather
 }
 function controls(g,route){
  sync(g.operation)
  const trial=route==='monitor'&&mode!=='auto'
  const detail=weatherHint(mode)
  const status=testing?'PV-Test · <b id="runWeatherPv"></b> · noch <b id="runWeatherTime"></b>':'Wettervorschau · ohne Einfluss auf den Ertrag'
  return '<div class="weatherSwitch" role="group" aria-label="Wetter"><small>'+status+'</small>'+
   Object.entries(choices).map(([id,name])=>'<button class="bt" data-do="'+route+':view-'+id+'" type="button" aria-pressed="'+(mode===id)+'">'+name+'</button>').join('')+
   (trial?'<div class="weatherTrial"><small>'+(detail?detail+'<br>':'')+(testing?(g.operation.paused?'Simulation pausiert.':'Zähler laufen mit Testwetter.'):'Test ändert den PV-Ertrag und die Zähler für 24 Spielstunden.')+'</small>'+
    (testing&&g.operation.paused?'<button class="bt" data-do="monitor:weather-start" type="button">Starten</button>':'')+
    '<button class="bt" data-do="monitor:view-'+(testing?'stop':'test')+'" type="button">'+(testing?'Beenden':'24 h testen')+'</button></div>':'')+'</div>'
 }
 function change(v){
  if(!v?.startsWith('view-'))return false
  const next=v.slice(5),s=owner
  if(next==='test'){
   if(testing||!startWeatherTrial(s,mode))return false
   testing=true
  }else if(next==='stop'||Object.hasOwn(choices,next)){
   if(next!==mode){stopWeatherTrial(s);testing=false}
   mode=next==='stop'?'auto':next
  }else return false
  return true
 }
 return {controls,change,read(s,city){
  sync(s)
  return visualWeather(s,mode,city)
 }}
}

export function visualWeather(s,mode='auto',city=s.city){
 const n=s.notice
 const now=s.days*1440+s.minute
 const left=n?Math.max(0,Math.min(1,(n.end-now)/(n.end-n.start))):0
 // The snow event lasts two model days. Flurries ease first, snow on the
 // ground then recedes with the model's remaining 15% production loss.
 if(mode==='auto'&&left>0){
  if(n.key==='snow')return {kind:'snow',fall:Math.max(0,(left-.6)/.4),cover:left,event:true}
  if(n.key==='hail')return {kind:'hail',fall:1,cover:0}
  if(n.key==='fog')return {kind:'fog',fall:0,cover:0,mist:left}
 }
 // Keep the old visual showers for the explicit overcast scenario only.
 const shower=s.weather==='cloudy'&&Number.isFinite(s.minute)&&(s.minute+47*s.days)%240<85
 const kind=mode!=='auto'?mode:shower?'rain':weatherKind(city,s.month,s.date,s.weather)
 return {kind,fall:['rain','snow','hail'].includes(kind)?1:0,cover:kind==='snow'?1:0}
}
