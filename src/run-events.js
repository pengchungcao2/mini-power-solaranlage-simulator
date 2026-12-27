// A local simulation. There is no network request or vendor account involved.
// The first three cases only affect the remote display, never the meter.
const cases={
 wifi:{name:'WLAN',title:'WLAN unterbrochen',symptom:'Die Anlage meldet der App keine neuen Werte.',
  check:'WLAN-Signal prüfen',finding:'Das Signal am Gerät ist zu schwach. Die lokale Regelung läuft weiter.',action:'Empfang verbessern und verbinden'},
 app:{name:'App',title:'App offline',symptom:'Die App zeigt nur den letzten bekannten Stand.',
  check:'Verbindung zur Cloud prüfen',finding:'Die App hat die Synchronisierung verloren. Lokale Messwerte sind weiter verfügbar.',action:'App neu synchronisieren'},
 api:{name:'API',title:'API-Limit erreicht',symptom:'Der externe Datenabruf bleibt stehen. Die lokale Anzeige aktualisiert sich weiter.',
  check:'Antwort der API prüfen',finding:'HTTP 429 · Zu viele Anfragen. Im Spiel werden die Abrufe nach einer Pause seltener wiederholt.',action:'Abruf pausieren und erneut testen'},
 outage:{name:'Netz',title:'Stromausfall',symptom:'Das Haus kann keinen Netzstrom beziehen.',
  check:'Netzstatus abfragen',finding:'Der Netzbetreiber meldet einen Ausfall im Viertel. Prüfe Restlaufzeit und Last im Spiel.',action:'Netzrückkehr simulieren'}
}
export {cases as incidentTypes}
const duration={snow:2880,hail:45,fog:240,shade:180}
export const labels={...Object.fromEntries(Object.entries(cases).map(([k,c])=>[k,c.title])),
 snow:'Leichter Schnee',hail:'Hagel · diesmal kein Schaden',fog:'Morgennebel',shade:'Vorübergehend Schatten'}
const isCase=key=>Object.hasOwn(cases,key)
const active=s=>[...new Set([...(s.issues||[]),s.fault].filter(isCase))]
const focus=s=>active(s).includes(s.eventFocus)?s.eventFocus:s.fault
function assign(s,issues){
 s.issues=issues
 // Preserve the single fault field for older saves and the power model.
 s.fault=issues.includes('outage')?'outage':issues[0]??null
 if(!issues.includes(s.eventFocus)){s.eventFocus=s.fault;s.eventChecked=false}
}
export function restoreEvents(s){
 if(s.autoEvents==null){
  if(isCase(s.fault))s.paused=false // previous versions paused on receipt
  s.autoEvents=true
 }
 if(s.phone){s.eventOpen=true;s.phone=false}
 assign(s,active(s))
}
export function startEvent(s,key,automatic=false,pv=null){
 if(isCase(key)){
  const issues=active(s)
  if(issues.includes(key))return false
  assign(s,[...issues,key])
  if(automatic&&key==='outage')s.outageEnd=s.days*1440+s.minute+360
  // Freeze only the simulated remote reading. Local power remains live.
  if(key!=='outage'&&Number.isFinite(pv)){
   const readings=s.lastRemote??={}
   readings[key]={at:s.days*1440+s.minute-(automatic?1:0),watts:Math.round(pv)}
  }
 }else if(Object.hasOwn(duration,key)){
  const start=s.days*1440+s.minute
  s.notice={key,start,end:start+duration[key]}
 }else return false
 s.events.push({day:s.days+1,key})
 if(s.events.length>12)s.events.shift()
 return true
}
export function reportIncident(s,issue){
 const remaining=active(s)
 if(!remaining.includes(issue))return false
 assign(s,remaining.filter(id=>id!==issue))
 if(issue==='outage')delete s.outageEnd
 if(s.lastRemote)delete s.lastRemote[issue]
 s.resolved++
 return true
}
export function eventAction(s,k,v,readPV){
 if(k==='monitor'&&(v==='phone'||v==='closePhone')){
  s.eventOpen=v==='phone'
  return true
 }
 if(!s.eventOpen)return false
 if(k==='service')return s.eventChecked&&v===focus(s)&&reportIncident(s,v)
 if(k!=='monitor')return false
 if(v==='auto-events'){s.autoEvents=!s.autoEvents;return true}
 if(v==='restore-events'){
  for(const key of active(s))reportIncident(s,key)
  s.notice=null
  return true
 }
 if(v==='event-check'&&focus(s)){s.eventChecked=true;return true}
 if(!v?.startsWith('event-'))return false
 const key=v.slice(6)
 if(!isCase(key))return false
 if(!active(s).includes(key))startEvent(s,key,false,readPV?.())
 if(s.eventFocus!==key){s.eventFocus=key;s.eventChecked=false}
 return true
}
export function eventControls(s,B){
 const issues=active(s),key=focus(s),c=cases[key]
 const auto=s.autoEvents?'an':'aus'
 const alert=issues.length>0,summary=alert?labels[s.fault]+(issues.length>1?' +'+(issues.length-1):''):s.eventOpen?'Ereignisse':'Ereignisse · Auto '+auto
 const trigger=B('monitor:'+(s.eventOpen?'closePhone':'phone'),summary,s.eventOpen?'ChevronUp':'Wrench',alert?'runAlarm':'tertiary')
  .replace('data-do=', 'aria-expanded="'+!!s.eventOpen+'" data-do=')
 if(!s.eventOpen)return trigger
 const tabs=Object.entries(cases).map(([id,t])=>{
  const on=issues.includes(id)
  return B('monitor:event-'+id,(on?'● ':'')+t.name,'',id===key?'sel':on?'runAlarm':'',false,on?t.title+' anzeigen':t.title+' simulieren')
 }).join('')
 const recent=s.events.slice(-6).reverse().map(e=>'Tag '+e.day+' · '+labels[e.key]).join('<br>')
 const last=s.lastRemote?.[key],two=n=>String(n).padStart(2,'0')
 const stale=last?'<small>Letzter Abruf · Tag '+(1+Math.floor(last.at/1440))+' · '+two(Math.floor(last.at/60)%24)+':'+two(last.at%60)+' · '+last.watts+' W</small>':''
 const check=c?(s.eventChecked?B('service:'+key,c.action,'Check','main'):B('monitor:event-check',c.check,'Scan')):''
 return '<section class="servicePhone runEvents" aria-label="Ereignisse">'+
  '<div class="runEventBar">'+trigger+B('monitor:auto-events','Auto '+auto,'',s.autoEvents?'sel':'').replace('data-do=', 'aria-pressed="'+s.autoEvents+'" data-do=')+'</div>'+
  '<small>Simulation · Fall starten oder auswählen</small><div class="runEventTabs">'+tabs+'</div>'+
  (c?'<div role="status"><b>'+c.title+'</b> · '+(s.eventChecked?c.finding:c.symptom)+'</div>'+stale+check:'')+
  (alert||s.notice?B('monitor:restore-events','Alle Ereignisse beenden','Repeat2','bare'):'')+
  '<details><summary>Verlauf · Behoben '+s.resolved+'</summary><small>'+recent+'</small></details></section>'
}
