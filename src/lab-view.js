import {sb3ComparisonWatts} from './bank-spec.js'
import {fieldRows} from './lab-field.js'
import {sourceText} from './languages.js'
import {supplierLinks} from './material-list.js'
import {benchCard,sharedClock} from './lab-bench.js'
import {CITIES} from './energy.js'
import {site} from './rules.js'
import {meters,meterOptions,meterMatch} from './smart-meter.js'
import {estimatedRows,surveyedRuns} from './lab-spatial.js'
import {siteSelect,sitePicker,weatherSource} from './weather-site-ui.js'
import {observedWeatherFor,observationInfo} from './lab-weather.js'
import {profileOptions,reading,totalWh} from './lab-profiles.js'
import {limits,dailyWh,labSpeeds} from './lab-project.js'
import {furniture,applianceGroups} from './room-plan.js'
import {netBill} from './lab-energy.js'
import {garageView} from './lab-garage.js'
import {liveDeck} from './lab-stage.js'
import {projectFor} from './lab-variation.js'
import {resolveScenario} from './lab-fleet.js'
import {packMenu} from './lab-expansion.js'
import {sourcesFor,pointsFor,pvCheck} from './lab-efficiency.js'
import catalog,{passForModel,lockedStorage,storageHint} from './lab-home-catalog.js'
import {GAME_PV_FACTOR} from './yield-factor.js'
export const esc=x=>String(x??'').replace(/[<>"'&]/g,k=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[k]))
const formats=Array.from({length:5},(_,d)=>new Intl.NumberFormat('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}))
export const n=(v,d=0)=>Number.isFinite(v)?formats[d].format(v):'–'
const plus=(v,d=0)=>(v>.5*10**-d?'+':'')+n(v,d)
const letter=i=>'ABCD'[i]
export const ink=['#82cfff','#ffcf52','#69edc6','#d4afff']
export const month='Jan Feb Mär Apr Mai Jun Jul Aug Sep Okt Nov Dez'.split(' ')
export const time=t=>String(Math.floor(t/60)%24).padStart(2,'0')+':'+String(t%60).padStart(2,'0')
const city=p=>CITIES.find(c=>c.id===p.city)
const path={pv:'Nur PV',dc:'PV → Akku → Haus',ac:'AC → Akku → AC'}
export const anchor=(t,url)=>typeof url==='string'&&/^https:\/\//.test(url)?'<a href="'+esc(url)+'" target="_blank" rel="noopener noreferrer">'+esc(t)+' ↗</a>':''
export const button=(act,t,kind='',attr='')=>'<button type="button" class="'+kind+'" data-act="'+act+'" '+attr+'>'+t+'</button>'
const badge=(i)=>'<b class="l-id" style="--v:'+ink[i]+'">'+letter(i)+'</b>'
const heading=(t,action='')=>'<div class="l-line"><h2>'+t+'</h2>'+action+'</div>'
const note=t=>'<p class="l-dim">'+t+'</p>'
const warning=t=>'<p class="l-warn">'+t+'</p>'
const choose=(key,v,options,label='')=>'<select aria-label="'+esc(label||key)+'" data-k="'+key+'">'+options.map(([a,t])=>'<option value="'+esc(a)+'"'+(String(a)===String(v)?' selected':'')+'>'+esc(t)+'</option>').join('')+'</select>'
const advanced=(group,title,fields,open=false)=>'<details data-group="'+group+'"'+(open?' open':'')+'><summary>'+title+'</summary>'+fields+'</details>'
const field=(key,label,control)=>'<label class="l-field"><span>'+label+'</span>'+control+'</label>'
const selection=(k,t,v,options)=>field(k,t,choose(k,v,options,t))
const number=(k,t,v,lo,hi,place='')=>field(k,t,'<input type="number" '+(k.startsWith('rig.')||place==='Gemischt'?'':'required ')+'step="'+(['count','year','strings','shift'].includes(k)?'1':'any')+'" min="'+lo+'" max="'+hi+'" data-k="'+k+'" value="'+(v??'')+'" placeholder="'+esc(place)+'">')
const param=(p,k,t)=>number(k,t,+p[k].toFixed(4),...limits[k])
const setTime=(k,t,v)=>field(k,t,'<input type="time" required data-k="'+k+'" value="'+time(v)+'">')
const grid=(s,cls='')=>'<div class="l-grid '+cls+'">'+s+'</div>'
const routeName=x=>({rack:'Batterie mit Hybridwechselrichter',commercial:'Gewerbespeicher',ac:'Nachrüsten · AC',integrated:'Mit Wechselrichter',dc:'DC-Speicher',expansion:'Zusatzakku',controller:'Steuerung',hybrid:'Hybrid',string:'String',micro:'Mikro',battery:'Batteriewechselrichter'})[x]||x
function picker(key,value,products,opts='',label='Modell'){
 const groups=new Map()
 for(const x of products){
  const group=passForModel(x.id)?.name||x.kind
  if(!groups.has(group))groups.set(group,[])
  groups.get(group).push(lockedStorage(x.id,value)?{...x,disabled:true,name:x.name+' · '+storageHint(x.id)}:x)
 }
 const html=[...groups].map(([k,arr])=>'<optgroup label="'+routeName(k)+'">'+arr.sort((a,b)=>a.name.localeCompare(b.name,'de')).map(x=>'<option value="'+x.id+'"'+(x.disabled?' disabled':'')+(x.id===value?' selected':'')+'>'+esc(x.name)+(x.availability==='unavailable'?' · Bestand':'')+'</option>').join('')+'</optgroup>').join('')
 return field(key,label,'<select aria-label="'+label+'" data-k="'+key+'">'+opts+html+'</select>')
}
function testYield(x){
 const t=x.realTest
 if(!t&&x.testSource){
  const source=sourcesFor(x.id).find(row=>row.url===x.testSource)?.source
  const publisher=source||(/computerbild\.de/.test(x.testSource)?'COMPUTER BILD':'')
  return note(anchor((publisher?publisher+' · ':'')+'Speichertest',x.testSource)+
   (x.id==='indevolt3000pro'?' · Der größere Testaufbau dient zum Vergleich. Für das Einzelgerät gilt die einstellbare Annahme zum Speicherwirkungsgrad.':''))
 }
 if(!t||!Number.isFinite(t.maxDay)||!Number.isFinite(t.variableDay))return x.kind==='micro'&&passForModel(x.id)?note('Kein vergleichbarer Tagesertrag aus dem Wechselrichtertest von COMPUTER BILD belegt.'):''
 const sample=(label,kwh)=>row(label,[n(kwh,2)+' kWh',n(kwh*GAME_PV_FACTOR,3)+' kWh'])
 return '<h3>'+anchor((t.publisher||'COMPUTER BILD')+' · Tagesertrag',t.source)+'</h3>'+
  table(['Prüftag','Messung','Spielwert × '+n(GAME_PV_FACTOR,3)],
   sample('Höchster Tagesertrag',t.maxDay)+sample('Wechselhafter Sommertag',t.variableDay))+
  note('Für dein Modelljahr zählen Standort, Wetter und der gemessene EU-Wirkungsgrad von '+n(t.euroEfficiency,1)+' %. Der Spielfaktor gilt einmal nach der Leistungsbegrenzung. Die Prüftage dienen zum Vergleich.')
}
const voltageRange=v=>v.label+' '+n(v.lo,1)+(v.hi?'–'+n(v.hi,1):'')+' V'
function dataSheet(x,inv=false){
 if(!x)return ''
 const metrics=[['Nennenergie',x.nominal,'kWh'],['Nutzbare Energie',x.usable,'kWh'],['AC-Ausgang',x.acOut,'W'],['AC-Ladung',x.acIn,'W'],['PV-Wert',x.pvMax,'W'],['MPPT',x.mppt,''],['DC-Ladung',x.dcCharge,'W'],['DC-Entladung',x.dcDischarge,'W'],['EU-Wirkungsgrad',x.euroEfficiency,'%'],['Spitze',x.peakEfficiency,'%'],['Tracking '+(x.mpptRelation==='>'?'>':''),x.mpptEfficiency,'%'],['Nennspannung',x.voltageV,'V'],['Dauerstrom',x.continuousA,'A']].filter(([,v])=>v>0)
 const specs=metrics.map(([k,a,u])=>'<div><dt>'+esc(k)+'</dt><dd>'+n(a,u==='kWh'?(Number.isInteger(a*1000)?3:4):u==='%'?2:0)+' '+u+'</dd></div>').join('')
 const check=pvCheck(x.input,0)
 const range=check?note(voltageRange(check)+' · Absolute Obergrenze '+(check.maxV?check.maxV+' V':'offen')+(x.input.note?' · '+esc(x.input.note):'')):''
 const pass=passForModel(x.id),unlocked=pass&&!lockedStorage(x.id)
 const line=[x.sku?'Art. '+x.sku:'',x.bus?x.bus.toUpperCase():'',unlocked?pass.name+' · freigeschaltet':x.virtual?'Rechenbeispiel':x.availability==='unavailable'?'Bestandsgerät':x.price!=null?n(x.price,2)+' €':'Preis offen'].filter(Boolean).map(esc).join(' · ')
 const docs=[[x.virtual||pass&&!x.sku?'Hersteller':'Mini Power',x.url],['Produktunterlagen',x.manual],['EU-Wert',x.euroSource],['DC-Leistung',x.dcSource],['Spitzenwert',x.peakSource],['MPPT',x.mpptSource],['Tracker',x.trackerSource],['PV-Spannung',x.input?.source],['Batteriespannung',x.busSource]]
 const links=docs.map(([title,url],i)=>unlocked&&docs.findIndex(d=>d[1]===url)<i?'':anchor(title,url)).join('')
 const compatible=meterOptions(x.id)
 const meterInfo=compatible.length?'<details><summary>Passende Smart Meter · '+compatible.length+'</summary>'+
  compatible.map(k=>note('<b>'+esc(meters[k])+'</b> '+esc(meterMatch(x.id,k).note))).join('')+'</details>':''
 return '<section class="l-sheet"><strong>'+esc(x.name)+'</strong><div class="l-spec">'+
 line+'</div><dl class="l-metrics">'+specs+'</dl>'+range+note(esc(x.notes))+meterInfo+'<div class="l-links">'+links+'</div>'+testYield(x)+'</section>'
}
// Keep axis text at the font size of the page while only the drawing scales.
function graph(labels,values,ticks,svg,house=false,slider=''){
 const key=labels.map((label,i)=>label?'<span style="--v:'+ink[i]+'">'+label+'</span>':'').join('')
 return '<div class="l-key">'+key+(house?'<span style="--v:#fff">Hausbedarf</span>':'')+'</div>'+
  '<div class="l-axes"><div class="l-scale">'+values.map(v=>'<span>'+v+'</span>').join('')+'</div>'+svg+
  '<div class="l-ticks">'+ticks.map(t=>'<span>'+t+'</span>').join('')+'</div>'+slider+'</div>'
}
export function annualChart(runs,metric){
 const max=Math.max(1,...runs.flatMap(r=>r.months?.map(m=>Math.abs(m[metric]))||[0])),hi=Math.ceil(max/5)*5
 const a=runs.length, span=900/12, neg=runs.some(r=>r.months?.some(m=>m[metric]<0)),h=neg?82:158
 const svg=month.map((m,j)=>{
   const x=j*span+45
   return runs.map((r,i)=>{
     if(!r.months)return ''
     const v=r.months[j][metric],dh=h*Math.abs(v)/hi
     return '<rect width="'+(47/a-2)+'" height="'+dh+'" x="'+(x+14+47*i/a)+'" y="'+(h+13-(v>0?dh:0))+'" rx="2" fill="'+ink[i]+'"><title>'+m+' · '+letter(i)+'  '+n(v,2)+'</title></rect>'
   }).join('')
 }).join('')
 const labels=[hi,neg?0:hi/2,neg?-hi:0].map(v=>n(v,Number.isInteger(v)?0:1))
 return graph(runs.map((r,i)=>r.months&&letter(i)),labels,month,
  '<svg class="l-annual" viewBox="45 13 900 '+h*(neg?2:1)+'" preserveAspectRatio="none" role="img" aria-label="Monatswerte aller Varianten. Genaue Zahlen in der Monatstabelle.">'+svg+'</svg>')
}
const row=(label,cells)=>'<tr><th scope="row">'+label+'</th>'+cells.map(c=>'<td>'+c+'</td>').join('')+'</tr>'
const table=(heads,body)=>'<div class="l-scroll" tabindex="0"><table><thead><tr>'+heads.map(h=>'<th scope="col">'+h+'</th>').join('')+'</tr></thead><tbody>'+body+'</tbody></table></div>'
const optMetric=[['euros','Vorteil · €'],['grid','Netzbezug · kWh'],['feed','Einspeisung · kWh'],['out','Akkuabgabe · kWh'],['clipped','Abregelung · kWh'],['loss','Speicherverlust · kWh'],['load','Hausverbrauch · kWh'],['solar','PV vor Kabel · kWh']]
const codes=['Vorteil','Verbrauch','Direkt genutzt','Aus Akku','Aus Netz','Eingespeist']
function linkReport(t){
 if(!t)return ''
 const close=button('linkTest','Schließen','l-small')
 const rowFor=(label,key,suffix,digits=1)=>row(label,[t.single,t.pair].map(x=>n(x[key],digits)+' '+suffix))
 if(t.error)return '<div class="l-link-report" tabindex="-1">'+warning(esc(t.error))+close+'</div>'
 const triple=t.heads===3,withHeads=triple?'mit drei Geräten':'mit zwei Geräten'
 const extra=t.extraPacks===1?' und einem Zusatzakku':t.extraPacks?' und '+t.extraPacks+' Zusatzakkus':''
 const delta=Math.abs(t.saving)<.005?'Gleiche Stromkosten':n(Math.abs(t.saving),2)+' € '+(t.saving>0?'weniger':'mehr')+' Stromkosten'
 const details=(Math.abs(t.saving)<1?' Weniger als 1 € Unterschied im Modelljahr.':'')+
  (t.above?' An '+t.above+(t.above===1?' Tag lag':' Tagen lag')+' der Ladestand über der nutzbaren Kapazität des ersten Geräts.':
   ' Auch '+withHeads+' lag der Höchststand bei '+n(t.pair.peak,2)+' kWh. Das erste Gerät bietet bereits '+n(t.single.usable,2)+' nutzbare kWh.')
 const result=!t.matched?warning('Energiebedarf, Fahrstrecke oder Ladestand des Autos weichen ab. Ein Kostenvergleich wäre nicht aussagekräftig.'):
  '<p class="'+(t.saving<-.005?'l-warn':'l-answer')+'"><b>'+delta+'</b> im Modelljahr '+withHeads+'.'+details+
  (t.cost?(triple?' Geräte 2 und 3 mit ':' Zweites Gerät mit ')+esc(t.hub)+extra+(triple?' kosten':' kostet')+' im Spiel '+n(t.cost,2)+' €.'+
    (t.years?t.years>50?' Rechnerisch mehr als 50 Jahre bis zum Ausgleich.':' Rechnerischer Ausgleich nach '+n(t.years,1)+' Jahren.':' Keine Amortisation bei diesen Jahreswerten.'):'')+'</p>'
 return '<section class="l-link-report" tabindex="-1">'+heading(triple?'Anlage A · Was bringen Gerät 2 und 3?':'Anlage A · Was bringt das zweite Gerät?',close)+result+
  table(['Modelljahr','Erstes Gerät',triple?'Alle drei Geräte':'Beide Geräte'],rowFor('Kapazität','kwh','kWh',3)+rowFor('Maximal gespeichert über Reserve','peak','kWh',2)+rowFor('Aus dem Speicher','out','kWh')+rowFor('Netzbezug','draw','kWh')+
   rowFor('Einspeisung','feed','kWh')+rowFor('Speicherverluste','loss','kWh')+rowFor('Standby gesamt','idle','kWh')+rowFor('Rest im Speicher','end','kWh',2)+
   (t.pair.car!=null?rowFor('Rest im Auto','car','kWh',2):'')+rowFor('Stromkosten','bill','€',2))+
  note('Gleiches Dach, Wetter, Lastprofil und AC-Limit. Das erste Gerät behält seine eigenen Zusatzakkus. Das Modell rechnet mit einem gemeinsamen Ladestand über der Reserve, am Anfang 0 kWh. Standby ist ein Schätzwert für die gesamte Anlage. Ohne Restwert der Energie, Alterung, Wartung, Montage oder Zinsen.')+'</section>'
}
export function overview(s){
 const {p,result:{runs,field:byPanel,drop},metric}=s,ref=runs[0],base=ref.year
 const heads=['Im Modelljahr',...runs.map((r,i)=>badge(i)+' '+button('edit:'+i,'Ändern','l-small'))]
 const metricRow=(name,fn)=>row(name,runs.map((r,i)=>r.year?fn(r,i):'–'))
 const reference=runs.filter(r=>!r.rig.has).length===1?runs.find(r=>!r.rig.has):null
 const bare=runs.some(r=>!r.rig.has)?'':'<button type="button" class="l-small" id="b-pv">+ <span>Ohne Speicher</span></button>'
 const mods=p.ev.enabled||p.rigs.some(x=>x.study),original=projectFor(p,p.rigs[0])
 const switcher='<div class="v-toolbar">'+(ref.rig?.installed&&ref.rig?.plant?.secondary&&!s.linkTest?button('linkTest',ref.rig.plant.tertiary?'Verbund vergleichen':'Lohnt sich Gerät 2?','l-small'):'')+button('spatial',s.live?'Schaltbild':'3D-Vergleich','l-primary v-mode')+
 (s.live?button('triplicate','A × 3','l-small','title="A auf B und C kopieren" aria-label="A auf B und C kopieren"'):'')+
 (s.history?button('reverse','Rückgängig','l-small'):'')+
 (runs.length<4?bare+(!s.live?button('clone:0','+ Variante','l-small'):''):'')+'</div>'
 const link=ref.rig?.installed&&ref.rig?.plant?.secondary
 const lead=(s.p.ev.enabled?'<div class="l-links">'+(s.live&&s.camera.view==='garage'?'':button('driveview','E-Auto in 3D'))+button('evconfig','Wallbox einstellen')+
 button('evjump:arrival','Heimkehr','l-small')+button('evjump:power','Ladestart','l-small')+button('evjump:pvcharge','Solarladung','l-small')+'</div>':'')+heading(s.live?'Anlagenvergleich':'Jahresvergleich',switcher)+(link?linkReport(s.linkTest):'')+(s.live?liveDeck(s,ink):sharedClock(s)+
 '<div class="l-cards b-deck" style="--size:'+runs.length+'">'+runs.map((r,j)=>benchCard(r,j,projectFor(p,p.rigs[j]),ink[j],reference)).join('')+'</div>')
 const best=runs.reduce((a,r,i)=>r.year&&!r.rig.voltage?.caution&&(!runs[a].year||r.year.euros>runs[a].year.euros)?i:a,0)
 const winner=runs[best]
 const delta=base&&winner.year?winner.year.euros-base.euros:0
 const close=winner.year?runs.findIndex((r,i)=>i!==best&&r.year&&!r.rig.voltage?.caution&&Math.abs(winner.year.euros-r.year.euros)<Math.abs(winner.year.euros)*.01):-1
 const differentLoad=runs.some(r=>r.year&&base&&Math.abs(r.year.load-base.load)>.01)
 const tripGap=p.ev.enabled&&runs.some(r=>r.year&&base&&(Math.abs(r.year.evEnd-base.evEnd)>.01||Math.abs(r.year.evDrive-base.evDrive)>.01||r.year.evShort!==base.evShort||r.year.evUnmet>.01))
 const insight=tripGap ?note('Die Autos erreichen unterschiedliche Ladestände oder schaffen nicht jede Fahrt. Vergleiche zuerst die Fahrleistung und das Restguthaben im Akku. Ein niedrigerer Netzbezug allein ist kein Gewinn.'):differentLoad?note('Der Verbrauch unterscheidet sich. Vergleiche die verbleibenden Stromkosten und den Strombedarf je Anlage.'):base&&!ref.rig.voltage?.caution&&runs.slice(1).some(r=>r.year&&!r.rig.voltage?.caution)?'<p class="l-answer">'+(delta>.01?'<b>'+letter(best)+'</b> spart im Modell '+n(delta,2)+' € mehr pro Jahr als A.':'A hat den höchsten Jahresvorteil im Modell.')+
  (winner.year&&best>0&&Math.abs(base.grid-winner.year.grid)>.05?' <span>Netzbezug gegenüber A '+n(Math.abs(winner.year.grid-base.grid),1)+' kWh '+(base.grid>winner.year.grid?'niedriger.':'höher.')+'</span>':'')+
  (close>=0?' <span>'+letter(best)+' und '+letter(close)+' liegen weniger als 1 % auseinander. Ein anderes Wetterjahr kann die Reihenfolge ändern.</span>':'')+
  ' <span>Anschaffung und Wartung sind nicht abgezogen.</span></p>':''
 const rows=(mods?metricRow('Stromkosten nach Vergütung',r=>n(r.year.bill??(r.year.grid*p.rate-r.year.feed*p.tariff),2)+' €')+metricRow('PV vor Leitung',r=>n(r.year.solar-r.year.derate,1)+' kWh'):'')+metricRow('Vorteil zum Netzstrom',r=>n(r.year.euros,2)+' €')+metricRow('Davon Einspeiseerlös',r=>n(r.year.feed*p.tariff,2)+' €')+
 metricRow('Mehrwert zu A',(r,i)=>i&&base&&!tripGap?plus(r.year.euros-base.euros,2)+' €':'–')+
 metricRow('Zusatzkosten zu A',(r,i)=>i?(r.rig.price==null?button('edit:'+i,'Eintragen','l-small'):n(r.rig.price,2)+' €'):'–')+
 metricRow('Einfache Amortisation',(r,i)=>i&&base&&!tripGap&&!differentLoad&&r.rig.price!=null?r.year.euros>base.euros?n(r.rig.price/(r.year.euros-base.euros),1)+' Jahre':'kein Mehrertrag':'–')+
 metricRow('Autarkie',r=>n(r.autonomy*100,1)+' %')+metricRow('Eigenversorgung',r=>n(r.self,1)+' kWh')+
 [['load','Bedarf'],['grid','Netzbezug'],['direct','Direkt genutzt'],['charge','In den Akku'],['out','Aus dem Akku'],['change','Rest im Akku'],['feed','Ins Netz'],['clipped','Abgeregelt'],['wire','Kabelverluste'],['converter','Umwandlung direkt'],['loss','Akkuverluste'],['idle','Zusatzverbrauch'],['derate','Szenarioverlust'],['short','Nicht versorgt']].map(([k,name])=>metricRow(name,r=>n(r.year[k],1)+' kWh')).join('')+
 (p.ev.enabled?metricRow('Auto · Abfahrt unter Ziel',r=>n(r.year.evShort)+' / '+n(r.year.evDepartures))+
 [['evAc','Zur Wallbox'],['evPv','Davon Solarstrom'],['evGrid','Davon Netzstrom'],['evDrive','Gefahren (Energie)'],['evUnmet','Für Fahrten gefehlt'],['evEnd','Auto am Jahresende']].map(([k,title])=>metricRow(title,r=>n(r.year[k],2)+' kWh')).join(''):'')+
 metricRow('Akku voll',r=>r.rig.usable?n(r.full)+' h':'–')+metricRow('Reserve erreicht',r=>r.rig.usable?n(r.empty)+' h':'–')+
 metricRow('Daten zum Speicher',r=>r.rig.has?button('source:'+runs.indexOf(r),r.rig.aux?'DC + AC · Modell':r.rig.cycle.mode,'l-small'):'–')
 const plot=heading('Monatsverlauf',choose('metric',metric,optMetric,'Monatswert'))+'<div class="l-plot">'+annualChart(runs,metric)+'</div>'+
 '<details data-group="monthTable"><summary>Monatstabelle</summary>'+table([optMetric.find(a=>a[0]===metric)[1],...runs.map((r,i)=>badge(i))],month.map((v,j)=>row(v,runs.map(r=>n(r.months?.[j]?.[metric],2)))).join(''))+'</details>'
 const same=(mods?'<div class="v-diff">'+p.rigs.map((r,j)=>r.study?button('study:'+j,letter(j)+' · Anpassungen','l-small'):'').join('')+'<span>Abweichungen vom Ausgangssystem</span></div>':'')+'<div class="l-common"><span>'+(mods?'Ausgangssystem · ':'')+esc(city(p).name)+' · '+weatherSource(p)+' · '+p.panels.length+' Module · '+n(p.panels.reduce((v,a)=>v+a.wp,0)/1000,2)+' kWp</span><span>'+n(p.limit)+' W Limit · '+n(p.rate*100,2)+' ct/kWh</span></div>'
 return lead+insight+same+supplierLinks+(drop>.05?warning('Maximaler modellierter Spannungsabfall '+n(drop*100,1)+' %. Strangspannung und einfache Kabellänge prüfen.'):'')+
 (runs.some(r=>r.year&&r.rig.has&&(!r.rig.cycle.measured||r.rig.aux&&!r.rig.aux.cycle.measured))?note('Mindestens eine Batterie wird mit Eingabe oder Annahme gerechnet. Unter „Messdaten“ stehen Lastpunkte und Quellen.'):'')+
 plot+'<div id="l-extremes">'+yearComparison(s)+'</div><div class="l-links">'+button('tab:7','Praxisfragen')+button('tab:8','Stromausfall testen')+button('tab:9','Sortiment vergleichen')+'</div>'+heading('Energiebilanz',button('csv','CSV exportieren'))+table(heads,rows)+
 note('Vorteil = vermiedener Netzbezug × Bezugspreis + Einspeisung × Vergütung. Ungedeckter Bedarf ist keine Ersparnis. Amortisation ohne Zins und Preisänderungen.')+
 '<details><summary>Einzelmodule vor Leitungs- und Szenarioverlusten</summary>'+table(['Modul','Wp · A','ab Süd · A',...runs.map((_,j)=>letter(j)+' · kWh/Jahr')],byPanel.map((v,i)=>row('M'+(i+1),[original.panels[i].wp,n(original.azimuth+original.panels[i].angle+(i%2?1:-1)*original.spread)+'°',...runs.map(row=>n(row.field[i],2))])).join(''))+'</details>'
}
export function rigTabs(s,src=false){
 return '<div class="l-tabs">'+s.p.rigs.map((r,i)=>button((src?'source:':'edit:')+i,badge(i)+(i?'Variante '+letter(i):'Referenz'),i===s.index?'l-sel':'')).join('')+'</div>'
}
export function systems(s){
 const j=s.index,r=s.p.rigs[j],p=projectFor(s.p,r),v=resolveScenario(p,r,catalog),t='rig.'
 const nav=heading('Technik wählen',p.rigs.length<4?button('clone:'+j,'+ Kopie von '+letter(j)):'')+rigTabs(s)
 const battery=picker(t+'bat',r.bat,catalog.batteries,'<option value=""'+(r.bat?'':' selected')+'>Ohne Speicher</option><option value="custom"'+(r.bat==='custom'?' selected':'')+'>Eigener Speicher</option>','Speicher · '+catalog.batteries.length+' Modelle')
 const inverter=picker(t+'inv',r.inv,catalog.inverters,'','PV-Wechselrichter · '+catalog.inverters.length+' Varianten')
 const baseOptions=v.options.map(x=>[x.variant,[n(x.kwh,3)+' kWh',x.label,x.price==null?'Bestand':n(x.price,2)+' €',x.sku].join(' · ')])
 const menu=packMenu(r,v,catalog)
 if(v.fleet)return nav+
  '<h3>'+esc(v.label)+'</h3>'+note(n(v.cap,3)+' kWh vor Reserve · '+n(v.ac)+' W max. PV-Ausgang im Modell')+
  (v.plant?table(['Turm','Hauptgerät','Zusatzakkus','Kapazität'],v.plant.towers.map(({key,packs},i)=>{
   const head=catalog.batteries.find(b=>b.id===key),models=[...new Set(packs)]
   const list=models.map(id=>packs.filter(k=>k===id).length+' × '+esc(catalog.batteries.find(b=>b.id===id).name)).join(' + ')
   const total=packs.reduce((sum,id)=>sum+catalog.batteries.find(b=>b.id===id).nominal,head.nominal)
   return row(i+1,[esc(head.name),list||'–',n(total,3)+' kWh'])
  }).join('')):'')+
  (menu.towers?advanced('tower-packs','Zusatzakkus je Turm',menu.towers.map((tower,i)=>
   '<h4>Turm '+(i+1)+' · '+esc(tower.name)+' · '+tower.capacity+'</h4>'+grid(tower.rows.map(row=>
    selection('rig.pack.'+i+'.'+row.id,row.name,row.value,row.items.map(a=>[a.id,a.name]))).join(''))).join('')+
   (menu.changed?selection('rig.pack.reset','Bestückung','',[['','Wie im Test'],['tower:reset','Zurück zum ursprünglichen Verbund']]):'')):menu.reason?note(esc(menu.reason)):'')+
  '<div class="l-grid">'+battery+(baseOptions.some(([id])=>id===r.group)?selection('rig.kit','Angebot und Kapazität',r.group,baseOptions):'')+
  (v.integrated?'':inverter)+'</div>'+(v.errors.length?warning(v.errors.map(esc).join(' ')):'')+
  (j?number('rig.price','Zusätzlicher Kaufpreis gegenüber A (€)',r.price,0,999999,'Optional, inklusive Zubehör'):'')+
  '<div class="l-line">'+button('tab:0','Alle vergleichen','l-primary')+button('source:'+j,'Daten und Annahmen')+
  button('single','Auf ein Grundgerät wechseln')+(j?button('remove:'+j,'Variante entfernen'):'')+'</div>'+
  '<ul>'+v.notices.map(x=>'<li>'+esc(x)+'</li>').join('')+'</ul>'+
  '<div class="l-links">'+anchor('Geräteverbund',v.fleetSource)+anchor('Angebot',products().get(r.group)?.url)+'</div>'
 const route=v.has?selection(t+'route','Ladeweg',r.route,[['auto','Automatisch'],['ac','AC-Nachrüstung'],['dc','DC-Ladung']]):''
 const packs=menu.disabled?'':selection('rig.pack','Zusatzakku · Gesamtkapazität',menu.value,menu.items.map(x=>[x.id,x.name]))
 const preset='<div id="l-kit">'+packs+(v.expansion?
  '<div class="l-links">'+anchor('Kompatibilität · '+v.expansion.name,v.expansion.source)+'</div>':
  r.capacity&&v.has?
  (baseOptions.length?selection('rig.kit','Gesamtkapazität im Test','',[['',n(v.cap,3)+' kWh · Eigene Anlage'],...baseOptions]):note('Gesamtkapazität im Test · '+n(v.cap,3)+' kWh'))+
  (v.installed?note('In Betrieb · '+esc(v.label)):'')+
  (v.b?note('Die Werte des Grundgeräts stehen unten.'+(baseOptions.length?' Die Auswahl eines anderen Angebots ersetzt die eingetragene Kapazität.':'')):''):
  v.options.length>1?selection('rig.kit','Angebot und Kapazität',v.kit.variant,baseOptions)+
  '<div class="l-links">'+anchor('Art. '+v.kit.sku+' · '+v.kit.label,v.kit.url)+'</div>':'')+'</div>'
 const host=v.host?.virtual?note(esc(v.host.name)+' · '+v.host.modules+' Module · '+esc(v.host.controller)):v.host?selection('rig.host','Grundgerät für den Zusatzakku',v.host.id,v.choices.filter(x=>!lockedStorage(x.id,v.host.id)).map(x=>[x.id,x.name])):''
 const cost=v.kit?.price??v.b?.price
 const maxStack=['sbmax','sbmaxac'].includes(v.b?.id)&&(v.units?.bp7000||v.selected?.id==='bp7000')
 const amount=j&&cost>0&&!v.extra&&!v.expansion?'<div class="l-line">'+button('useprice',n(cost,2)+' € für das Grundangebot ansetzen','l-small',r.capacity?'disabled':'')+'</div>':''
 const fieldAuto=(k,label,max,value)=>number(t+k,label,r[k]||'',k==='manual'?1:0,max,value||'Automatisch')
 const overrides=v.has?grid(fieldAuto('capacity','Gesamtkapazität (kWh)',500,v.cap?n(v.cap,3):'Offen')+
 fieldAuto('charge','Max. laden (W)',500000,n(v.chargeLimit))+fieldAuto('discharge','Max. abgeben (W)',v.b?.id==='sb3pro'?sb3ComparisonWatts:500000,n(v.dischargeLimit))+
 fieldAuto('manual','Gesamtwirkungsgrad (%)',100,'Aus Daten')+
 selection('rig.margin','Messwert pro Lastpunkt',r.margin,[[0,'Mittelwert'],[-1,'Unterer Wert'],[1,'Oberer Wert']]))+
 note('Leere Felder folgen den Daten. Eine eigene Gesamtkapazität vor Reserve ersetzt die Auswahl des Zusatzakkus.'):''
 return nav+'<label class="l-field"><span>Modell oder Artikelnummer</span><input id="l-find" type="search" placeholder="z. B. 4020 oder HMS-800" autocomplete="off"></label><div id="l-found" aria-live="polite"></div>'+
 grid(battery+route,'l-two')+preset+host+
 (v.integrated?note('Der Wechselrichter ist integriert. Für einen separaten PV-Wechselrichter den AC-Pfad prüfen.'):inverter)+
 (j?number('rig.price','Zusätzlicher Kaufpreis gegenüber A (€)',r.price,0,999999,'Optional, inklusive Zubehör'):'')+amount+
 (v.errors.length?warning(v.errors.map(esc).join(' ')):'')+
 (!v.integrated&&v.i?.id==='sf2400acinv'?button('pairAC','Neuer Test mit PV-Wechselrichter und AB3000X')+note('Beispiel mit HMS-800-2WB und 2,88 kWh. Beide Geräte kommen zum einzelnen AC-Wechselrichter hinzu. Der bisherige Test wird gesichert.'):'')+(overrides?advanced('spec','Eigene Kapazität, Leistung und Wirkungsgrad',overrides,r.bat==='custom'):'')+
 '<div class="l-line">'+button('tab:0','Alle vergleichen','l-primary')+button('source:'+j,'Messdaten')+(j?button('remove:'+j,'Variante entfernen'):'')+'</div>'+
 heading('Rechengrenzen')+note(n(v.ac)+' W max. PV-Ausgang im Modell · '+path[v.route]+(v.has?p.storageMode==='direct'?' · Speicher pausiert':' · '+n(v.usable,2)+' kWh oberhalb der Reserve':''))+
 (maxStack?'<dl class="l-metrics"><div><dt>Kapazität</dt><dd>'+n(v.cap)+' kWh</dd></div>'+
  '<div><dt>Max. laden (W)</dt><dd>'+n(v.chargeLimit)+'</dd></div>'+
  '<div><dt>Max. abgeben (W)</dt><dd>'+n(v.dischargeLimit)+'</dd></div></dl>':'')+
 (v.voltage?'<details data-group="vcheck"><summary>'+(v.voltage.caution?'Spannung prüfen · ':'Strang · ')+n(p.voltage,1)+' V / '+voltageRange(v.voltage)+'</summary>'+note('Absolute Eingangsspannung '+(v.voltage.maxV?v.voltage.maxV+' V':'nicht erfasst')+'. Für das Limit zählt die Leerlaufspannung bei Kälte. Die Betriebsspannung allein reicht zur Prüfung nicht aus. '+anchor('Datenblatt',(v.integrated?v.b:v.i).input.source)+' · '+anchor('Auslegung', 'https://files.sma.de/downloads/DC-PL-de-11.pdf#page=23'))+'</details>':'')+
 '<ul>'+v.notices.map(x=>'<li>'+esc(x)+'</li>').join('')+'</ul>'+
 (v.has&&(r.capacity||maxStack)&&v.b?heading(v.installed?'Installierte Anlage · Daten des Grundgeräts':v.offerVariant&&!maxStack?'Bestandteile des gewählten Sets':'Grundgerät · ohne weitere Akkus'):'')+(v.host?dataSheet(v.selected):'')+dataSheet(v.b)+(v.integrated?'':dataSheet(v.i,true))+note('Preise sind Momentaufnahmen der angegebenen Produkte oder Sets. Die tatsächlichen Mehrkosten für B bis D bitte selbst eintragen.')
}

export function conditions(s){
 const p=s.p
 const mixed=new Set(p.panels.map(x=>x.wp)).size>1
 const areas=p.panels.some(x=>x.site&&x.site!==p.site)
 const measured=surveyedRuns(p.spatial,p.panels.length)
 const placement=x=>areas?' · '+site(x.site??p.site).name+(x.tilt!=null?' · '+n(x.tilt,1)+'°':''):''
 const top=heading('Standort und Dach',button('tab:0','Vergleichen','l-primary'))+
 grid(field('city','Standort',siteSelect(p.city,'data-k="city"'))+
 selection('weather','Wetter',p.weather,[['normal','Auto'],['clear','Sonnig'],['cloudy','Bewölkt'],['rain','Regen · wie bewölkt'],['snow','Schnee · bewölkt mit leichter Schneedecke (−15 %)'],...observedWeatherFor(p.city)])+sitePicker(p)+
 number('count','Anzahl Module',p.panels.length,1,48)+number('wp','Alle Module (Wp)',mixed?'':p.panels[0].wp,1,1500,mixed?'Gemischt':'')+
 param(p,'azimuth','Azimut ab Süd (°)')+param(p,'tilt',areas?'Neigung · '+site(p.site).name+' (°)':'Neigung (°)')+param(p,'spread','Versatz Ost/West (±°)')+param(p,'limit','Gesamtes AC-Limit (W)'))+
  note('Ost −90°, Süd 0°, West +90°. Der Versatz dreht abwechselnd nach Ost und West, zusätzlich zur Richtung jedes Moduls.'+
   (estimatedRows(p)?' Modulpositionen geschätzt. Die Verschattung folgt der 3D-Ansicht.':''))
 const panel='<details data-group="panels"><summary>Module einzeln bearbeiten</summary>'+p.panels.map((x,i)=>'<div class="l-unit"><strong>M'+(i+1)+placement(x)+'</strong>'+grid(number('panel.'+i+'.wp','Leistung (Wp)',x.wp,1,1500)+number('panel.'+i+'.angle','Drehung (°)',x.angle,-360,360)+number('panel.'+i+'.shade','Abzug (%)',+(x.shade*100).toFixed(2),0,100))+'</div>').join('')+'</details>'
 const sun=grid(param(p,'shadow','Schatten im Zeitfenster (%)')+setTime('shadowFrom','Schatten ab',p.shadowFrom)+setTime('shadowTo','Schatten bis',p.shadowTo)+
  selection('flush','Hinterlüftung',p.flush,[[false,'Frei belüftet'],[true,'Gebäudeintegriert']])+param(p,'albedo','Bodenreflexion (%)')+param(p,'wind','Wind (m/s)')+param(p,'offset','Temperaturkorrektur (°C)')+param(p,'otherLoss','Weitere PV-Verluste (%)')+param(p,'year','Betriebsjahr')+param(p,'lossYear','Alterung der Module (%/Jahr)'))+
  note('Zusätzlicher Schatten wirkt auf das gesamte Feld. Gleiche Uhrzeiten bedeuten ganztägig. '+(p.scenery.length?p.scenery.length+' Schattenkörper aus dem Spiel, als Geometrie angenähert.':'Keine weiteren Hindernisse erfasst.'))
 const wire=grid(param(p,'metres',measured?'Mittlere Länge je Strang (m)':'Einfache Länge je Strang (m)')+param(p,'strings','Parallele Stränge')+
  param(p,'section','Querschnitt (mm²)')+param(p,'voltage','Betriebsspannung je Strang (V)'))+
  (measured?note(measured.map(r=>r.branches?
   'MPPT '+r.mppt+' · '+r.branches.map(b=>'M'+(b.index+1)+' '+n(b.metres,2)+' m').join(' + ')+
    (r.trunkMetres?' + gemeinsame Leitung '+n(r.trunkMetres,2)+' m':''):
   (r.indices.some((k,i)=>k!==r.start+i)?r.indices.map(k=>'M'+(k+1)).join(' → '):
    'M'+(r.start+1)+(r.start===r.end?'':'–M'+(r.end+1)))+' · '+n(r.metres,2)+' m').join(' / '))+
   note('Die Verluste werden für jeden verlegten Strang einzeln berechnet. Bei geänderter Länge oder Strangzahl gilt der eingegebene Wert für alle Stränge.'):'')+
  note('Länge bei Übernahme als Mittel der Leitungswege. Spannung anfangs mit 38 V je Modul geschätzt. Den Wert des tatsächlichen Strangs bei Betrieb eintragen. Das Modell ersetzt keine elektrische Auslegung.')
 const info=observationInfo(p)
 const observed=info?note('DWD · '+esc(city(p).station)+' · '+n(info.ghi,1)+' kWh/m² horizontal. '+n(info.sun)+' von 6.570 Strahlungswerten mit derselben Sonnenstunde benachbarter Tage ergänzt. Weitere '+n(info.temp)+' Temperaturwerte ersetzt. Verlauf ohne Schalttag. '+anchor('Strahlung','https://opendata.dwd.de/climate_environment/CDC/observations_germany/climate/hourly/solar/')+' · '+anchor('Temperatur','https://opendata.dwd.de/climate_environment/CDC/observations_germany/climate/hourly/air_temperature/historical/')+' · '+anchor('Niederschlag','https://opendata.dwd.de/climate_environment/CDC/observations_germany/climate/hourly/precipitation/historical/')+' · '+anchor('CC BY 4.0','https://creativecommons.org/licenses/by/4.0/')+'. Die 3D-Ansicht zeigt stündliche Summen in Ortszeit. Fester Niederschlag wird im Winter als Flocken dargestellt. Eine Schneedecke ist nicht gemessen. Keine zusätzliche Ertragsminderung durch die Ansicht.'):''
 return top+observed+panel+advanced('light','Schatten, Temperatur und Alterung',sun)+advanced('wire','Leitungsweg und Strangspannung',wire)+heading('Strom und Speicher')+grid(param(p,'rate','Bezug (€/kWh)')+param(p,'tariff','Vergütung (€/kWh)')+param(p,'exportLimit','Einspeisegrenze (W)')+
  selection('storageMode','Speicherbetrieb',p.storageMode??'auto',[['auto','Eigenverbrauch'],['direct','Speicher pausiert']])+param(p,'reserve','Akku-Reserve (%)')+param(p,'standby','Zusatzlast im Leerlauf (W)'))+
 note('Nur einen nicht im Test erfassten Standby-Verbrauch eintragen. Die Zusatzlast wird bei weder Ladung noch Entladung aus PV oder Netz versorgt.')+
 advanced('assume','Annahmen bei fehlenden Messwerten',grid(param(p,'etaAC','AC-Rundlauf (%)')+param(p,'etaDC','PV über Akku ins Haus (%)')+param(p,'etaInv','PV direkt ins Haus (%)')))+button('tab:0','Vergleich öffnen','l-primary')
}
export function household(s){
 const p=s.p
 const options=Object.entries(applianceGroups).map(([name,ids])=>'<optgroup label="'+name+'">'+ids.map(id=>'<option value="'+id+'">'+esc(furniture[id][0])+' · '+furniture[id][1]+' W</option>').join('')+'</optgroup>').join('')
 const samples=reading(p),base=samples?totalWh(samples)/1000:p.demand,withLoads=!samples||p.addHome
 const sum=!withLoads?0:p.home.reduce((a,x)=>a+(p.ev.enabled&&x.type==='wallbox'?0:dailyWh(x)),0)*.365*p.loadScale/100
 return heading('Haushalt',button('tab:0','Vergleichen','l-primary'))+garageView(s)+
 (p.ev.enabled?'<div class="l-links">'+button('driveview','E-Auto in 3D','l-primary')+button('evday','Ladekurve')+'</div><div class="mp-mode-report">'+chargeReport(s)+'</div>':'')+
 selection('profile','Grundlage',p.profile,p.readings?[...profileOptions,['import','Eigene Messreihe']]:profileOptions)+
 '<details data-group="loadfile"><summary>Zählerdaten lokal verwenden</summary><p>Eine vollständige, gleichmäßige Zeitreihe mit 15 oder 60 Minuten Abstand importieren. Jede Zeile enthält den Beginn des Intervalls und den Hausverbrauch in kWh. Ein Netzbezug nach Abzug der eigenen PV-Erzeugung wäre zu niedrig.</p>'+
 '<p>Beispiel <code>2025-01-01 00:00;0,125</code>. Keine kumulierten Zählerstände oder Zeitumstellungen. Der 29. Februar entfällt im Modell. Die Daten bleiben im Browser und werden in die lokale Projektdatei übernommen.</p>'+
 '<div class="l-links">'+button('template','CSV-Vorlage')+button('meterfile','Messreihe öffnen','l-primary')+'</div></details>'+
 (samples?selection('addHome','Geräte aus der Planung',p.addHome,[[false,'Im Profil enthalten'],[true,'Zusätzlich simulieren']]):'')+
 (samples&&p.ev.enabled?warning('Die Wallbox wird zusätzlich gezählt. Nur ein Messprofil ohne Autoladung verwenden.'):'')+
 (samples&&p.profile!=='import'?note('Gemessener Netzbezug in Konstanz als Lastbeispiel. Viertelstundenwerte aus Zählerdifferenzen, Lücken durch den Anbieter ergänzt. Zeitfolge beibehalten, 29. Februar ausgelassen. '+anchor('Open Power System Data 2020 · CoSSMic','https://data.open-power-system-data.org/household_data/2020-04-15/')+' · '+anchor('CC BY 4.0','https://creativecommons.org/licenses/by/4.0/')):'')+
 grid((samples?'':param(p,'demand','Übriger Bedarf (kWh/Jahr)'))+param(p,'night','Zusätzlich 22–7 Uhr (W)')+(withLoads?param(p,'shift','Zeitpläne verschieben (min)')+param(p,'loadScale','Geräteleistung (%)'):''))+
 '<p class="l-answer"><b>'+n(base+sum+p.night*9*.365)+' kWh im Haus pro Jahr'+(p.ev.enabled?' ohne Auto':'')+'</b> · davon '+n(sum,1)+' kWh durch die unten eingetragenen Geräte.</p>'+
 (withLoads?note('Beim übrigen Bedarf nur Verbraucher angeben, die nicht zusätzlich unten stehen. Die Leistung ist der Durchschnitt während der Laufzeit. Gleiche Start- und Endzeit bedeutet ganztägig.'):'')+
 (withLoads?'<div class="l-add"><select aria-label="Gerät hinzufügen" id="l-new">'+options+'</select>'+button('addload','+ Gerät','l-primary')+'</div>'+
 (p.home.length?p.home.map((a,i)=>{
   const key='load.'+i+'.'
   if(p.ev.enabled&&a.type==='wallbox')return '<div class="l-load"><div class="l-line"><h3>Wallbox</h3><span>Pausiert · Auto wird separat berechnet</span>'+button('delload:'+i,'Entfernen','l-small')+'</div></div>'
   return '<div class="l-load"><div class="l-line"><h3>'+esc(furniture[a.type][0])+(a.level?' · OG':'')+'</h3><span>'+n(dailyWh(a)*p.loadScale/100*.365,1)+' kWh/Jahr</span>'+button('delload:'+i,'Entfernen','l-small')+'</div>'+
   grid(selection(key+'mode','Betrieb',!a.on?'off':a.manual?'on':'plan',[['plan','Zeitplan'],['on','Dauerbetrieb'],['off','Aus']])+number(key+'w','Leistung (W)',a.w,1,22000)+
   (a.on&&!a.manual?setTime(key+'from','Von',a.from)+setTime(key+'to','Bis',a.to):''),'l-four')+'</div>'
 }).join(''):note('Ohne Zusatzgeräte gilt nur der übrige Bedarf.')):note('Deine Geräteliste bleibt gespeichert. „Zusätzlich simulieren“ nur für Lasten wählen, die in der Messreihe noch fehlen.'))
}
const metricName={dc:'PV → Speicher → Haus',ac:'AC → Speicher → AC',inv:'PV direkt',eu:'EU-Wirkungsgrad',capacity:'Einmal entnommen',info:'Einordnung',field:'Praxiserfahrung'}
function tests(id,used){
 if(!id)return ''
 const rows=sourcesFor(id)
 const points=['ac','dc','inv','eu'].map(k=>pointsFor(id,k).map(x=>row((k===used?'✓ ':'')+metricName[k],[x.w?n(x.w,Number.isInteger(x.w)?0:1)+' W':'gemischt',x.n,x.mixed?'–':n(x.avg,2)+' %',x.n<2?'–':n(x.lo,2)+'–'+n(x.hi,2)+' %'])).join('')).join('')
 return (points?table(['Pfad','Last','Quellen','Mittel','Spanne'],points):note('Kein vergleichbarer unabhängiger Wirkungsgrad belegt.'))+
 rows.map(x=>'<div class="l-cite">'+anchor(x.source+' · '+x.type,x.url)+'<strong>'+esc(metricName[x.metric])+(x.watts?' · '+n(x.watts,Number.isInteger(x.watts)?0:1)+' W':'')+(x.value==null?'':' · '+n(x.value,2)+(x.metric==='capacity'?' kWh':' %'))+'</strong><span>'+esc(x.details)+'</span></div>').join('')
}
function measurements(v){
 if(!v.has||v.fleet||v.errors.length||v.voltage?.caution)return ''
 const rows=fieldRows(v)
 if(v.route!=='ac'&&!rows.length)return ''
 const other=rows.length?note('Andere Lasten und Messgrenzen. Diese Werte werden einzeln ausprobiert, nicht in die Prüfkurve eingerechnet.')+
   rows.map((r,j)=>'<div class="l-cite">'+anchor(r.source+' · '+r.type,r.url)+button('checkField:'+j,(r.watts?r.watts+' W · ':'')+n(r.value,2)+' % testen','l-small')+'<span>'+esc(r.details)+'</span></div>').join(''):''
 const measure=(id,name)=>field(id,name,'<input type="text" inputmode="decimal" id="'+id+'" maxlength="15" placeholder="kWh" autocomplete="off">')
 if(v.route==='dc')return advanced('field-test','PV → Akku → Haus · '+rows.length+' Messwerte testen',other+'<div id="l-field-result" aria-live="polite"></div>'+note('Vergleich mit konstantem Wirkungsgrad über das Jahr. Die direkte PV-Versorgung bleibt unverändert. Kein zusätzlicher Standby-Verbrauch.'))
 return advanced('field-test','AC-Verluste testen'+(rows.length?' · '+rows.length+' Praxiswerte':''),other+
   '<h3>Eigene Zählerwerte</h3>'+note('Nur Energien am selben AC-Anschluss des Speichers vergleichen. Start und Ende mit gleichem Ladezustand, ohne direkte PV-Ladung. Keine Zählerstände des Haushalts verwenden.')+
   grid(measure('l-inKwh','Aufgenommen (kWh)')+measure('l-outKwh','Abgegeben (kWh)'))+
   '<div class="l-links">'+button('checkField:own','Wirkungsgrad testen')+anchor('Messverfahren · HTW Berlin','https://solar.htw-berlin.de/studien/stromspeicher-inspektion-2026/')+'</div>'+
   '<div id="l-field-result" aria-live="polite"></div>'+
   note('Der Test setzt den Gesamtwirkungsgrad für alle Leistungen an. Verluste im Ruhezustand gelten als enthalten. Jahreswerte sind Näherungen.'))
}
export function evidenceView(s){
 const v=s.result.runs[s.index].rig
 const point=(k,name)=>'<div class="l-point">'+name+' · '+k.mode+'<strong>'+k.pts.map(pt=>n(pt.value,2)+' %'+(pt.w?' bei '+n(pt.w,Number.isInteger(pt.w)?0:1)+' W':'')).join(' · ')+'</strong></div>'
 return heading('Wirkungsgrade',button('edit:'+s.index,'Modell ändern'))+rigTabs(s,true)+
 '<h3>'+esc(v.label)+'</h3>'+point(v.direct,'Direktstrom')+(v.has?point(v.cycle,path[v.route]):'')+
   (v.fleet?note('Einzelgeräte als Modell. Die Leistungswerte gelten je Gerät, kein Test des Verbunds. '+anchor('Hersteller',v.fleetSource))+(v.aux?point(v.aux.cycle,'Zusätzlicher AC-Speicher'):''):'')+
 note('✓ kennzeichnet den verwendeten Messpfad. Konkrete Lastpunkte gehen vor gemischten Tests. Tests ohne gemeinsame Last werden nicht gemittelt. Bei unterschiedlichen Ergebnissen gilt hier zunächst der niedrigere Wert. Für den höheren Wert unter „Technik“ den oberen Messwert wählen. Die Kurve verbindet benachbarte Punkte linear. Randwerte bleiben konstant. Mit nur einer Quelle gibt es keinen Mehrquellenvergleich.')+
 measurements(v)+(v.b?heading('Speicher')+(v.host?dataSheet(v.selected):'')+dataSheet(v.b)+tests(v.b.id,v.cycle.measured?v.route:''):'')+
 (v.fleet?Object.keys(v.units).filter(id=>id!==v.b.id).map(id=>dataSheet(catalog.batteries.find(b=>b.id===id))+tests(id,'')).join(''):'')+
 (v.integrated?'':heading('Wechselrichter')+dataSheet(v.i,true)+tests(v.i.id,v.direct.measured?(pointsFor(v.i.id,'inv').length?'inv':'eu'):''))+
 heading('Was steckt in den Zahlen?')+
 '<p>Je Modell, Pfad und Last wird pro Redaktion höchstens ein Wert verwendet. Jede Redaktion erhält gleiches Gewicht. Reserven, Temperaturen und Messgeräte können abweichen. Die Spanne beschreibt nur die vorhandenen Messungen.</p>'+
 '<p>Ein Video oder Forumsbeitrag ohne nachvollziehbaren Messweg liefert eine Beobachtung. Eine Entladung in kWh ist kein Ladezyklus. Unbestätigte Messwerte und Spitzenwirkungsgrade gehen nicht in das Mittel ein.</p>'+
 '<p>Die Regelung folgt idealisiert dem Verbrauch. Ein Gerät ohne passende Zählersteuerung kann davon abweichen. Das Modell verteilt einen gemessenen Rundlauf rechnerisch auf Laden und Entladen. Dadurch bleibt der gemessene Gesamtwert erhalten. Der tatsächliche Ladezustand kann davon abweichen. Die direkte Umwandlung verwendet bei fehlendem Test einen dokumentierten EU-Wert oder die unter „Standort“ gewählte Annahme.</p>'+
 (weatherSource(s.p).startsWith('DWD')?'<p>Für ein typisches Jahr dienen DWD-Stationsdaten 2005–2024. Je Monat werden trübe, mittlere und sonnige Tage gleichmäßig angeordnet. Bei „Messjahr“ zählen stattdessen stündliche Strahlung und Lufttemperatur der gewählten Station in der beobachteten Reihenfolge. Die 5-Minuten-Leistung ist interpoliert. Haushalt und Wetter sind voneinander unabhängige Beispiele.</p>':'<p>Die Tagesmittel stammen aus NASA POWER (2021–2025). Sie zeigen einen modellierten Jahresverlauf.</p><p>Die fünfminütigen Leistungswerte sind modelliert. Wetter und Haushalt sind voneinander unabhängige Beispiele.</p>')+
 '<p>Einstrahlung nach Hay–Davies, Modultemperatur nach Faiman und Leistung nach Huld. Die Leitungsverluste verwenden I²R für Hin- und Rückleiter bei 20 °C. Querschnitte außer 4 und 6 mm² sind angenähert.</p>'+
 '<p>Alle Varianten starten ohne nutzbare Ladung und rechnen über 365 Tage in 5-Minuten-Schritten. Kein Laden aus dem Netz. Die Reserve bleibt gesperrt. Die Batterie deckt den Bedarf mit der angeforderten Leistung bis zur Entladegrenze. Der Netzbezug füllt die Lücke. Der Test berechnet neu mit eigener Verlustrechnung. Das vereinfachte Spiel und die reale Anlage können abweichen.</p>'+
 note('Katalogstand '+esc(catalog.updated)+' · '+catalog.batteries.length+' Speicher · '+catalog.inverters.length+' Wechselrichtervarianten. Keine Zusage zu Ertrag, Einsparung oder Kompatibilität.')+
 '<div class="l-links">'+catalog.sources.map(a=>anchor(a.title,a.url)).join('')+'</div>'+
 sourcesFor('*').map(x=>'<div class="l-cite">'+anchor(x.source,x.url)+'<span>'+esc(x.details)+'</span></div>').join('')
}
export function scenarios(p){
 const cases=[
 ['none','Normalbetrieb','Regulärer Betrieb ohne zusätzliche Störung.'],
 ['wifi','WLAN fällt aus','Die Anzeige verliert Daten. Für den Test bleibt die lokale Regelung aktiv. Lokalen Zähler und App-Verbindung getrennt prüfen. Das Verhalten hängt vom Gerät ab.'],
 ['outage','Stromausfall','Am 15. November von 18 bis 22 Uhr ist das Netz aus. Ohne bestätigte Inselfunktion bleiben die Verbraucher unversorgt. Die fehlenden kWh stehen in der Bilanz.'],
 ['snow','Schneedecke','Vom 12. bis 14. Januar sinkt der Ertrag beispielhaft um 45, 30 und 15 %. Danach ist die Fläche frei.'],
 ['heat','Temperaturbegrenzung','10.–14. Juli, jeweils 11–16 Uhr. Beispielhaft 25 % weniger Leistung zusätzlich zum Temperatureffekt. Messverlauf und Hinweise des Geräts prüfen.'],
 ['shade','Baum am Nachmittag','April bis September ab 16 Uhr. Im Beispiel kommen 45 % weniger an. Mit einer anderen Modulausrichtung vergleichen.']
 ]
 return selection('incident','Ereignis für alle Varianten',p.incident,cases)+note(cases.find(x=>x[0]===p.incident)[2])
}
export function dayView(s){
 const p=s.p,runs=s.result.runs, ref=runs.find(r=>r.days)
 if(!ref)return warning('Zuerst eine gültige Variante auswählen.')
 const d=ref.days[s.day],curve=ref.curve(s.day),curves=runs.map(r=>r.curve?.(s.day))
 const options=[['ac','AC-Ausgang · W'],['available','PV vor Kabel · W'],['load','Hausbedarf · W'],['pvAC','PV am AC-Ausgang · W'],['grid','Netzbezug · W'],['feed','Einspeisung · W'],['charge','Laden · W'],['out','Entladen · W'],['soc','Verfügbar · kWh'],['short','Nicht versorgt · W']]
 if(p.ev.enabled)options.push(['evW','Wallbox · W'],['evPv','Auto aus PV · W'],['evGrid','Auto aus Netz · W'],['evSoc','Auto · kWh'])
 const [channel,caption]=options.find(([x])=>x===s.signal)||options[0],stored=channel==='soc'||channel==='evSoc'
 const shared=curves.every(arr=>!arr||arr.every((x,j)=>x.load===curve[j].load))
 const showHouse=!stored&&shared&&channel!=='load'
 const vMax=Math.max(stored ? .1 : 100,...(!showHouse?[]:curve.map(a=>a.load)),...curves.flatMap(c=>c?c.map(a=>a[channel]):[]))
 const digits=stored&&vMax<10?2:0
 const line=(arr,key,color)=>'<polyline fill="none" stroke="'+color+'" stroke-width="2.5" points="'+arr.map((r,j)=>(48+860*j/287).toFixed(1)+','+(185-160*r[key]/vMax).toFixed(1)).join(' ')+'"/>'
 // On identical days, the last stroke covers the others. Name all of
 // those variants together in the colour that is actually visible.
 const labels=curves.map((c,i)=>c&&letter(i))
 curves.forEach((c,i)=>{
  if(!c)return
  const j=curves.findIndex((other,k)=>k>i&&other&&c.every((x,t)=>x[channel]===other[t][channel]))
  if(j>=0){labels[j]=labels[i]+' = '+labels[j];labels[i]=''}
 })
 const chart='<div class="l-plot">'+graph(labels,[1,.5,0].map(f=>n(vMax*f,digits)),['0 h','6 h','12 h','18 h','24 h'],
  '<svg class="l-day" viewBox="48 25 860 160" preserveAspectRatio="none" role="img" aria-label="'+esc(caption)+(showHouse?' und Hauslast in Watt':'')+'">'+
  (showHouse?line(curve,'load','#ffffff'):'')+curves.map((c,i)=>c?line(c,channel,ink[i]):'').join('')+
  '<line id="l-marker" x1="0" x2="0" y1="20" y2="188" stroke="#fff" stroke-dasharray="4 4" /></svg>',showHouse,
  '<input type="range" min="0" max="287" aria-label="Tageszeit" id="l-slider" value="'+s.step+'">')+'</div>'
 s.curves=curves
 const mOptions=month.map((x,i)=>[i,x])
 const dayOptions=ref.days.flatMap((x,i)=>x.m===d.m?[[i,x.date+'.']]:[])
 return heading('Tagesverlauf',button('play',s.playing?'Pause':'Abspielen','l-primary'))+
 grid(selection('month','Monat',d.m,mOptions)+selection('day','Tag',s.day,dayOptions)+selection('tempo','Tempo',s.tempo,labSpeeds.map(x=>[x,n(x)+'×'])))+
 '<div class="l-line"><h3 id="l-time"></h3><span>'+(channel==='evSoc'?'Energie im Auto':stored?'Über der Reserve':shared?'':'Unterschiedlicher Hausbedarf')+'</span>'+choose('signal',channel,options,'Messgröße im Tagesverlauf')+'</div>'+chart+
 '<div id="l-live"></div>'+note(({ac:'AC-Ausgang inklusive Akkustrom. Ist der Speicher voll, kann die Einspeisung sprunghaft steigen.',w:'Gleiche Module und Wetterlage für alle Varianten. Identische Kurven liegen übereinander.',grid:'Netzbezug ist der Strom, den der Haushalt noch zukaufen muss.',feed:'Überschuss nach Hausverbrauch, Ladung und Einspeisegrenze.',soc:'Nutzbare Energie am Ende jedes Fünf-Minuten-Abschnitts. Die Reserve ist bereits abgezogen.',charge:'Ladeleistung vor Speicherverlusten.',out:'Akkuleistung nach Verlusten, die tatsächlich im Haus ankommt.',short:'Fehlende Leistung während eines Netzausfalls. Separate Notstromausgänge sind hier nicht eingerechnet.'})[channel])+
 heading('Störungen ausprobieren',button('tab:8','Stromausfall testen'))+scenarios(p)+
 heading('Fragen aus der Praxis',button('tab:7','Beispiele rechnen'))+
 '<details><summary>Warum ist der Akku bei Sonnenuntergang nicht voll?</summary><p>Unter „Vergleich“ zuerst Einspeisung und Abregelung prüfen. Fehlt Überschuss, bringt mehr Kapazität wenig. Dann Süd und Ost/West sowie die Ladegrenze vergleichen.</p></details>'+
 '<details><summary>Warum bringt ein größerer Speicher nachts so wenig?</summary><p>Die Restladung morgens prüfen. Bei nur 70–140 W im Haushalt kann schon ein kleiner Akku reichen. Unter „Haushalt“ die Nachtlast ändern und die Messpunkte für Teillast prüfen.</p></details>'+
 '<details><summary>Warum zeigt die App mehr Ertrag als der Zähler?</summary><p>Die App kann auch Energie vor Umwandlung und Speicherung zählen. Für die Rechnung zählt, was tatsächlich im Haus ankommt. Zeitfenster und Messstelle abgleichen.</p></details>'
}
export function paintDay(root,s){
 if(!root.querySelector('#l-live'))return
 const d=s.result.runs.find(r=>r.days).days[s.day]
 root.querySelector('#l-marker').setAttribute('transform','translate('+(48+860*s.step/287)+' 0)')
 root.querySelector('#l-time').textContent=d.date+'. '+month[d.m]+' · '+time(s.step*5)+' Uhr'
 root.querySelector('#l-slider').value=s.step
 const at=s.curves.map(c=>c?.[s.step])
 const cells=root.querySelectorAll('#l-live td')
 if(cells.length===at.length*8){
  let j=0
  for(const key of ['load','ac','grid','feed','charge','out','soc','short'])for(const x of at){
   const value=x?n(x[key],key==='soc'?3:0):'–'
   if(sourceText(cells[j])!==value)cells[j].textContent=value
   j++
  }
  return
 }
 const rowV=(t,k,d=0)=>row(t,at.map(x=>x?n(x[k],d):'–'))
 root.querySelector('#l-live').innerHTML=table(['Im Moment',...at.map((x,i)=>badge(i))],rowV('Bedarf (W)','load')+rowV('Am AC-Ausgang (W)','ac')+rowV('Netzbezug (W)','grid')+rowV('Ins Netz (W)','feed')+rowV('Laden (W)','charge')+rowV('Entladen (W)','out')+rowV('Verfügbar (kWh)','soc',3)+rowV('Nicht versorgt (W)','short'))
}

import {examples,experiment} from './lab-practice.js'
import {questions,actions,dishTest} from './lab-mission.js'
function chargeReport(s){
 const rows=s.modeTest
 if(!rows)return '<div class="l-links">'+button('modes','4 Ladearten vergleichen')+'</div>'
 const names={fixed:'Sofort',solar:'Nur PV',reserve:'Vor Abfahrt',cheap:'Niedrigtarif'}
 if(rows.find(r=>r.error))return warning('Zum Vergleichen bitte zuerst die Technik von A prüfen.')
 const same=rows.every(r=>r.evUnmet<.01&&Math.abs(rows[0].evEnd-r.evEnd)<.01&&Math.abs(rows[0].change-r.change)<.01&&Math.abs(rows[0].short-r.short)<.01)
 const layout=rows.map(({mode,evPv,evGrid,evAc,evDrive,evDepartures,evShort,evUnmet,evEnd,evCost,bill,gap})=>{
  const missing=evUnmet*100/s.p.ev.consumption
  return '<section><div class="l-line"><h3>'+names[mode]+'</h3>'+button('chooseMode:'+mode,mode===s.p.ev.mode?'Aktiv':'Testen',mode===s.p.ev.mode?'l-sel':'l-small')+'</div>'+
  '<b>'+n(bill,2)+' €</b> im Jahr für Haus und Auto'+
  '<div class="mp-solarshare" title="Anteil Solarstrom an der Wallbox"><i style="width:'+(evAc?Math.min(100,100*evPv/evAc):0)+'%"></i></div>'+
  '<p>'+n(evPv,1)+' kWh PV · '+n(evGrid,1)+' kWh Netz für '+n(evCost,2)+' €</p>'+
  '<p>'+n(evDrive*100/s.p.ev.consumption)+' km gefahren · '+n(evDepartures-evShort)+' von '+n(evDepartures)+' Abfahrten mit Zielstand · '+n(evEnd,1)+' kWh am Jahresende</p>'+
  (gap>=0?button('miss:'+mode,'Fehlende '+n(missing,1)+' km prüfen','l-small'):'')+'</section>'
 }).join('')
 return '<div class="l-line"><h3>Dein Arbeitsweg · Anlage A</h3>'+button('hideModes','Schließen','l-small')+'</div>'+
 note('Gleiches Wetter, gleiche Ladegrenze und dieselben Fahrten. Grün zeigt den PV-Anteil an der Wallbox. Nur „Niedrigtarif“ nutzt den eingestellten Sonderpreis, ausschließlich für das Auto.')+
 '<div class="mp-modes">'+layout+'</div>'+(same?'':warning('Die verfügbare Energie, der Reststand oder die gefahrene Strecke weichen ab. Ein kleinerer Rechnungsbetrag bedeutet hier nicht automatisch einen günstigeren Arbeitsweg.'))
}

function askList(){
 return '<details class="mp-asks" data-group="questions"><summary>Auto, Haushalt &amp; Speicher · '+questions.length+' Fragen</summary>'+
 questions.map(({q,a,refs,action},i)=>'<details data-group="ask-'+i+'"><summary>'+esc(q)+'</summary><p>'+esc(a)+'</p><div class="l-links">'+
 button('try:'+i,actions[action][0],'l-primary')+refs.map(r=>anchor(r.title,r.url)).join('')+'</div></details>').join('')+'</details>'
}
function dishView(s){
 const load=s.mission
 if(!load)return '<div class="mp-exercise"><b>Bis 21 Uhr soll das Geschirr sauber sein.</b><p>Wann lohnt sich der Start? Spiele denselben Spülgang mit Anlage A zu zwei Uhrzeiten durch.</p>'+button('dish:13','Spülgang testen','l-primary')+'</div>'
 if(load.error)return warning(esc(load.error))+button('tab:3','Haushalt öffnen')
 const {before,after,begin,power,summary,year,pvGain,valid}=load
 const day=s.dishDay??s.day
 const d=before.days[day]
 const diff=summary[day],win=diff>.005,loss=diff<-.005
 const when=h=>h+'–'+(h+2)+' Uhr'
 const bands=[before,after].map((r,i)=>{
  const t=i?begin:19,data=r.curve(day)
  const watts=Array.from({length:24},(_,h)=>data.slice(h*12,h*12+12).reduce((a,v)=>a+v.grid/12,0))
  return {e:r.days[day].e,t,watts,stored:r.days[day].end}
 })
 const peak=Math.max(1,...bands.flatMap(b=>b.watts))
 const rows=bands.map(({watts,t,e,stored})=>'<div class="mp-hour"><div><strong>'+when(t)+'</strong><span>'+n(e.grid,2)+' kWh Netz · '+n(netBill(e,s.p),2)+' €</span></div><div class="mp-hours">'+watts.map((w,h)=>'<i class="'+(h===t||h===t+1?'mp-slot':'')+'" title="'+h+' Uhr · '+n(w)+' W Netz"><b style="height:'+Math.max(1,w/peak*100)+'%"></b></i>').join('')+'</div><div><small>0 Uhr</small><small>12 Uhr</small><small>24 Uhr</small></div></div>').join('')
 const result=win?n(diff,2)+' € weniger':loss?n(-diff,2)+' € mehr':'Unter 1 Cent Unterschied'
 const raw=before.curve(day)
 const energy=(start,k)=>raw.slice(12*start,12*(start+2)).reduce((a,x)=>a+x[k]/12000,0)
 const extra=energy(begin,'feed'),startPV=energy(begin,'available'),nightPV=energy(19,'available')
 const why=begin===19?'Beide Startzeiten sind gleich.':startPV<.001&&nightPV<.001?'In beiden Zeitfenstern fehlt Solarstrom.':
  'PV vor Kabelverlusten im neuen Fenster '+n(startPV,2)+' kWh, ab 19 Uhr '+n(nightPV,2)+' kWh. Vor der Verschiebung gingen im neuen Fenster '+n(extra,2)+' kWh ins Netz.'
 const unfinished=bands.some(b=>b.e.short>.0001)
 const changing=Math.abs(bands[0].stored-bands[1].stored)>.01||s.p.ev.enabled&&Math.abs(bands[0].e.evEnd-bands[1].e.evEnd)>.01
 const sample=want=>summary.findIndex(x=>want?x>.005:Math.abs(x)<.005)
 const jump=(k,t)=>k<0?'':button('sample:'+k,t,'l-small')
 return '<div class="mp-exercise"><div class="l-line"><h3>Sauberes Geschirr bis 21 Uhr</h3>'+button('enddish','Schließen','l-small')+'</div>'+
 note('Anlage A · je 2 h bei '+n(power)+' W · '+n(power/500,2)+' kWh je Spülgang. Ein vorhandener Geschirrspüler wird im Versuch ersetzt. Sonst kommt ein Beispielgerät hinzu.')+
 '<div class="l-links">'+[8,11,13,16,19].map(h=>button('dish:'+h,h+' Uhr',h===begin?'l-sel':'l-small','aria-pressed="'+(h===begin)+'"')).join('')+'</div>'+
 '<div class="l-line"><h3>'+d.date+'. '+month[d.m]+' · '+result+'</h3>'+button('sample:'+((day+1)%365),'Nächster Tag ›','l-small')+'</div>'+
 '<div class="mp-strips">'+rows+'</div>'+note('Stündlicher Netzbezug des Haushalts. Gold zeigt die Laufzeit. '+why)+
 (unfinished?warning('Versorgungslücke am Testtag. Ein vollständig beendeter Spülgang ist nicht gesichert.'):'')+
 (changing?note('Die Akkus beenden den Tag mit unterschiedlicher Ladung. Das beeinflusst den Folgetag.'):'')+
 '<div class="l-links">'+jump(sample(true),'Tag mit Vorteil')+jump(sample(false),'Kaum Unterschied')+'</div>'+
 '<p class="l-answer">'+(valid?'Im Modelljahr '+n(Math.abs(year),2)+' € '+(year<0?'mehr':'weniger')+' Stromkosten · '+n(Math.abs(pvGain),1)+' kWh '+(pvGain<0?'mehr':'weniger')+' Netzbezug.':'Kein fairer Jahressieger bei abweichendem Verbrauch, Fahrziel oder Restladung.')+
 ' '+summary.filter(x=>x>.005).length+' Tage günstiger, '+summary.filter(x=>x<-.005).length+' teurer, '+summary.filter(x=>Math.abs(x)<=.005).length+' nahezu gleich.</p>'+
 note('Gleiches Wetter und gleicher Start. Die beiden Zeitpläne laufen je ein Jahr fort. Beträge enthalten die Einspeisevergütung. Der Entwurf bleibt unverändert.')+'</div>'
}

export function practice(s){
 if(!s.experiment||s.experiment.i!==s.lesson||s.experiment.project!==s.p){
   s.experiment={project:s.p,...experiment(s.p,catalog,s.lesson)}
 }
 const {item,first,next}=s.experiment
 const choice=selection('lesson','Frage auswählen',s.lesson,examples.map((c,i)=>[i,(i+1)+' · '+c.question]))
 const results=s.result.runs.map((r,j)=>{
  const a=first[j],b=next[j]
  const lead='<div class="l-line">'+badge(j)+'<h3>'+esc(r.rig.label)+'</h3></div>'
  if(a.error||b.error)return lead+warning(esc(a.error||b.error))
  const diff=b.grid-a.grid,amt=b.euros-a.euros
  const lines=[[item.metric,item.name,item.unit],['grid','Netzbezug','kWh'],['euros','Vorteil','€']].map(([key,title,unit])=>
   row(title+' · '+unit,[n(a[key],2),n(b[key],2)])).join('')
  return '<section>'+lead+table(['Im Jahr',...item.labels],lines)+
   '<p class="l-dim">Änderung · '+plus(diff,2)+' kWh Netzbezug · '+plus(amt,2)+' € Vorteil</p></section>'
 }).join('')
 return heading('Aus der Praxis',button('tab:0','Zur eigenen Bilanz'))+askList()+dishView(s)+choice+
 '<h3>'+esc(item.question)+'</h3>'+
 '<p>'+esc(item.brief)+'</p><p class="l-answer">'+esc(item.tip)+'</p>'+
 '<div class="l-lessons">'+results+'</div>'+
 note('Zwei getrennte Rechenläufe mit deiner Technik und einem Beispielhaushalt. Deine Messreihe und dein Entwurf bleiben unverändert. Messwerte und Modellannahmen unter „Messdaten“.')+
 '<div class="l-links">'+anchor('Frage im Forum',item.discussion)+anchor('Hintergrund',item.primary)+'</div>'
}

import {stations,backupDemand,backupResult} from './lab-backup.js'
export function backupView(s){
 const p=projectFor(s.p,s.p.rigs[s.index||0]),h=p.backup,d=backupDemand(p)
 const badge=r=>r.reason==='idle'?'Keine Last':r.reason==='overload'?'Überlast · '+n(r.watts)+' W':r.reason==='limit'?'72 h simuliert':'Reserve erreicht'
 const duration=r=>r.reason==='idle'?'–':r.reason==='limit'?'≥ 72 h':r.minutes>0&&r.minutes<1?'&lt; 1 min':Math.floor(r.minutes/60)+' h '+Math.floor(r.minutes%60)+' min'
 const rows=stations.map(unit=>{
  const r=backupResult(h,unit,d)
  const label=esc(unit.name)
  return row(label,[duration(r),badge(r),n(r.served)+' Wh',n(unit.wh)+' Wh',n(unit.ac)+(unit.id==='ar500'?' VA':' W'),unit.pv?n(unit.pv)+' W':'–',unit.available&&unit.price?n(unit.price,2)+' €':'Bestand',anchor('Daten',unit.ref)+' · '+anchor('Shop',unit.url)])
 }).join('')
 const selected=p.home.map((a,i)=>button('protect:'+i,esc(furniture[a.type][0])+' · '+(a.on?n(a.w*p.loadScale/100)+' W':'aus'),h.loads.includes(i)?'l-sel':'','aria-pressed="'+h.loads.includes(i)+'" '+(a.on?'':'disabled'))).join('')
 return heading('Wie lange reicht eine Powerstation?',button('tab:3','Geräte bearbeiten'))+
 '<div class="l-links">'+p.rigs.map((r,i)=>button('backupRig:'+i,'Geräteplan '+letter(i),i===(s.index||0)?'l-sel':'','aria-pressed="'+(i===(s.index||0))+'"')).join('')+'</div>'+
 note('Nur ausgewählte Geräte des jeweiligen Plans, direkt an einer separaten Powerstation. Keine PV-Nachladung oder Hausnetzversorgung. Anlagenspeicher und Jahresbilanz bleiben unberührt.')+
 '<div class="l-links">'+selected+'</div>'+
 grid(setTime('backup.start','Ausfall ab',h.start)+number('backup.startPct','Startladung (%)',h.startPct,0,100)+number('backup.w','Weitere Dauerlast (W)',h.w,0,20000))+
 '<details data-group="reserve"><summary>Reserve und Verluste schätzen</summary>'+
 grid(number('backup.minPct','Restladung (%)',h.minPct,0,100)+number('backup.eff','Entladung bis AC (%)',h.eff,30,100)+number('backup.idle','Eigenbedarf DC (W)',h.idle,0,250))+
 note('Gleiche Annahmen für alle Geräte. Die Reserve wird von der Startladung abgezogen. Der Eigenbedarf läuft auch ohne Verbraucher weiter.')+'</details>'+
 '<div class="l-backup"><p class="l-answer"><b>'+n(d.series[0])+' W zu Beginn</b> · Spitze '+n(d.peak)+' W · Bedarf in 24 h '+n(d.wh)+' Wh'+
 (!d.peak?' · Aktive Geräte auswählen oder Dauerlast ergänzen.':h.startPct<=h.minPct?' · Die Startladung liegt nicht über der Reserve.':'')+'</p>'+
 table(['Gerät','Laufzeit','Grenze','Geliefert','Akku','AC max.','PV max.','Preis','Quelle'],rows)+'</div>'+
 note('Minute für Minute bis zur ersten Überlast oder bis zur Reserve, höchstens 72 h. Tagespläne wiederholen sich. Gerätewerte sind Mittelwerte, Anlaufströme und Abschaltautomatik können die Zeit verkürzen. Beim AR500 sind 300 VA nur bei Leistungsfaktor 1 mit 300 W vergleichbar.')+
 note('Keine Freigabe zur Versorgung sicherheitskritischer Geräte. Preis und Verfügbarkeit nach Katalogstand, ohne Zubehör.')
}

import {products,pageCount,groupNames,matching,evaluateProducts,lockedOffer} from './lab-products.js'
import {controllerFor,controllerMM} from './controller-spec.js'
const controllerButton=x=>controllerFor(x)?button('controller:'+x.id,'3D-Vorschau','l-small'):''
const itemName=x=>esc(x.name)+(x.variant?'<br><span class="l-dim">'+esc(x.variant)+'</span>':'')
const price=x=>x.price==null?'Bestand':n(x.price,2)+' €'
const specs=x=>{
 const a=x.m
 const wp=a.wp?(a.count?a.count+' × ':'')+n(a.wp)+' Wp'+(a.wpChoices?' (auch 505 / 510 Wp auf Anfrage)':''):''
 const unitNames=a.units?Object.entries(a.units).map(([id,count])=>count+' × '+esc(catalog.batteries.find(b=>b.id===id).name)).join(' + '):''
 const parts=a.listedBat?'Liefermodell '+esc(x.bat.name):a.withoutHub?unitNames+' ohne PVHub · Beispiel mit separatem Hub':a.multi||a.listedModule?unitNames:a.packCount?a.packCount+' Geräte / Akkus':''
 const ac=!a.multi&&(x.inv?.acOut||x.station?.ac||x.bat?.acOut)
 return [wp,parts,a.kwh?n(a.kwh,3)+' kWh':x.station?n(x.station.wh)+' Wh':'',ac?n(ac)+(a.station==='ar500'?' VA':' W AC'):'',a.limit?n(a.limit)+' W Limit':''].filter(Boolean).join(' · ')
}
const pickControl=(x,p)=>button('pick:'+x.id,p.picks.includes(x.id)?'Entfernen':'+ Vergleich',p.picks.includes(x.id)?'l-sel':'',!p.picks.includes(x.id)&&p.picks.length>=4?'disabled':'')
export function shopResults(s){
 const f=s.shop,list=matching(f),num=list.reduce((sum,group)=>sum+group.length,0)
 const per=8,limit=Math.max(0,Math.ceil(list.length/per)-1)
 f.page=Math.max(0,Math.min(f.page,limit))
 const pager=()=>list.length>per?'<div class="l-links">'+button('list:-1','‹','l-small','aria-label="Zurück" '+(!f.page?'disabled':''))+n(f.page+1)+' / '+n(limit+1)+button('list:1','›','l-small','aria-label="Weitere Artikel" '+(f.page===limit?'disabled':''))+'</div>':''
 return '<div class="l-line"><p>'+n(list.length)+' Produkte · '+n(num)+' Varianten</p>'+pager()+'</div>'+
 (num?list.slice(f.page*per,(f.page+1)*per).map(items=>{
  const x=items.find(a=>a.id===f.choice.get(a.handle))||items.find(a=>s.p.picks.includes(a.id))||items.find(a=>a.price!==null)||items[0]
  const select=items.length>1?selection('shop.'+x.handle,'Ausführung',x.id,items.map(a=>[a.id,[a.variant,'Art. '+a.sku,price(a)].filter(Boolean).join(' · ')])):x.variant?note(esc(x.variant)):''
  return '<section class="l-stock"><div><strong>'+esc(x.name)+'</strong>'+select+
    '<span class="l-dim">Art. '+esc(x.sku||'–')+(specs(x)?' · '+specs(x):'')+'</span>'+(x.m.caution?note(esc(x.m.caution)):'')+'</div>'+
    '<div class="l-offer"><b>'+price(x)+'</b>'+controllerButton(x)+pickControl(x,s.p)+anchor('Produkt',x.url)+'</div></section>'
 }).join('')+pager():note('Kein Treffer. Suchwort verkürzen oder die Filter lösen.'))
}
export function shopSelection(s){
 const p=s.p,items=p.picks.map(x=>products().get(x)).filter(Boolean)
 if(!items.length)return ''
 const nav=heading('Auswahl · '+items.length+' / 4',button('clearPicks','Leeren','l-small'))
 const cards='<div class="l-choices">'+items.map((x,i)=>'<div>'+badge(i)+'<span>'+esc(x.sku||x.brand)+' · '+price(x)+'</span>'+(s.scored?'':controllerButton(x))+button('pick:'+x.id,'×','l-small','aria-label="'+letter(i)+' aus dem Vergleich entfernen"')+'</div>').join('')+'</div>'
 const summary=nav+cards+'<div class="l-links">'+button('evaluatePicks','Vergleichen','l-primary')+button('tab:2','Standort und AC-Limit')+button('tab:3','Verbrauch')+'</div>'
 if(!s.scored)return summary
 const runs=s.scored
 const rows=(label,fn)=>row(label,runs.map(({item:x,run:r,plan:q,why,drop})=>fn(x,r,q,why,drop)||'–'))
 const g=(v,d=0,u='')=>v!=null?n(v,d)+u:null
 const data=rows('Produkt',x=>'<div class="l-label">'+itemName(x)+'</div>')+
 rows('Preis',price)+rows('Konfiguration',x=>specs(x)+(x.m.caution?note(esc(x.m.caution)):''))+
 rows('Eigener Test',x=>lockedOffer(x)?storageHint(x.m.bat):x.inv?.kind==='battery'&&!x.bat?button('adopt:'+x.id,'+ AB3000X und PV testen','l-small'):x.inv||x.bat||x.m.wp?button('adopt:'+x.id,x.m.withoutHub?'Mit PVHub testen':'Als Anlage testen','l-small'):x.station?button('tab:8','Laufzeit testen','l-small'):'')+
 rows('Module im Test',(x,r,q)=>q?q.panels.length+' · '+n(q.panels.reduce((s,m)=>s+m.wp,0)/1000,3)+' kWp':'')+
 rows('Abmessungen',x=>x.m.mm?x.m.mm.join(' × ')+' mm':controllerFor(x)?controllerMM[controllerFor(x)].map(a=>n(a,Number.isInteger(a)?0:1)).join(' × ')+' mm':'')+
 rows('Flächenleistung',x=>x.m.mm?n(x.m.wp*1e6/(x.m.mm[0]*x.m.mm[1]),1)+' Wp/m²':'')+
 rows('Wechselrichter',(x,r)=>'<div class="l-label">'+esc(r?.rig.integrated?'Integriert':x.inv?.name||r?.rig.i.name||'–')+'</div>')+
 rows('Energie vor Reserve',(x,r)=>r?.rig.has?g(r.rig.cap,3,' kWh'):'')+
 rows('EU-Wirkungsgrad',x=>g(x.inv?.euroEfficiency,2,' %'))+
 rows('MPPT',(x,r)=>g(r?.rig.trackers??x.inv?.mppt??x.bat?.mppt))+
 rows('AC-Grenze im Test',(x,r)=>g(r?.rig.ac,0,' W'))+
 rows('PV vor Kabel',(x,r)=>g(r?.year.solar,1,' kWh'))+
 rows('Direkt genutzt',(x,r)=>g(r?.year.direct,1,' kWh'))+
 rows('Aus dem Speicher',(x,r)=>g(r?.year.out,1,' kWh'))+
 rows('Aus dem Netz',(x,r)=>g(r?.year.grid,1,' kWh'))+
 rows('Speicherverlust',(x,r)=>g(r?.year.loss,1,' kWh'))+
 rows('Abgeregelt',(x,r)=>g(r?.year.clipped,1,' kWh'))+
 rows('Vorteil / Jahr',(x,r)=>g(r?.year.euros,2,' €'))+
 rows('Grundlage',(x,r,q,why,drop)=>'<div class="l-label">'+(r?esc((r.rig.fleet?'Verbund geschätzt · ':'')+r.rig.direct.mode+(r.rig.has?' · Akku '+r.rig.cycle.mode:''))+(r.rig.voltage?.caution?' · Strangspannung prüfen':drop>.05?' · Spannungsabfall prüfen':''):(esc(why)|| (x.m.multi?'Mehrgeräte-System · Datenvergleich':x.station?'Laufzeit im Notstromtest':x.inv?.kind==='battery'?'Akku und separaten PV-Wechselrichter ergänzen':'Datenvergleich ohne Ertragsmodell')))+'</div>')+
 rows('Details',(x,r)=>controllerButton(x)+anchor('Angebot',x.url)+anchor('Verbund',r?.rig.fleetSource)+anchor('Daten',x.bat?.manual||x.inv?.manual||x.controller?.manual||x.station?.ref))
 return summary+'<section class="l-shop-score">'+
 note('Schätzung für '+esc(city(p).name)+' · '+n(p.limit)+' W gemeinsames AC-Limit · '+n(p.rate*100,2)+' ct/kWh. Kaufpreis nicht abgezogen.')+
 note('„Als Anlage testen“ sichert den bisherigen Test vor dem Wechsel. AC-Wechselrichter ohne eigenen PV-Eingang brauchen ein PV-Gerät und einen Akku.')+
 table(['Merkmal',...items.map((x,i)=>badge(i)+' Art. '+esc(x.sku||'–'))],data)+
 '<details data-group="shopmethod"><summary>Wie wird verglichen?</summary>'+note('Gleiche Wetter- und Lastdaten wie in der Anlage. Sets verwenden ihre eigene Modulanzahl. Einzelmodule ersetzen die Nennleistung aller vorhandenen Module, ohne die Dachbelegung neu zu prüfen. Bei anderer Stückzahl gelten bis zu vier gleichmäßig belastete Stränge, im Mittel 38 V je Modul. Für zusätzliche Module gibt es keine 3D-Hindernisse.')+
 note('Einzelwechselrichter laufen ohne Akku. Einzelne Batterien verwenden bei Bedarf den PV-Wechselrichter aus A. Bei integrierten Systemen zählt nur die eingebaute PV-Stufe. Der reine Datenvergleich rechnet Zubehör und nicht abgebildete Verbünde nicht in Ertrag um. Keine Kompatibilitäts- oder Montagefreigabe.')+
 runs.map(({run:r,plan:q},i)=>r?'<h3>'+letter(i)+' · '+esc(r.rig.label)+'</h3><ul>'+r.rig.notices.map(x=>'<li>'+esc(x)+'</li>').join('')+'</ul>':'').join('')+'</details></section>'
}
export function shopView(s){
 const f=s.shop,brands=[...new Set([...products().values()].flatMap(x=>x.brands))].sort((a,b)=>a.localeCompare(b,'de'))
 return heading('Sortiment',button('tab:1','Technik wählen'))+
 note(n(pageCount)+' Produkte · '+n(products().size)+' Varianten · Stand 25.12.2026. „Bestand“ kennzeichnet beim Abruf nicht lieferbare Geräte.')+
 grid(field('search','Modell oder Artikelnummer','<input type="search" id="l-catalog" placeholder="z. B. 4020 oder 10003" value="'+esc(f.find)+'">')+
 selection('filter.section','Bereich',f.section,groupNames.map((x,i)=>[i,x]))+
 selection('filter.brand','Marke',f.brand,[['','Alle Marken'],...brands.map(x=>[x,x])]))+
 '<div class="l-links">'+button('stock','Nur lieferbar',f.stock?'l-sel':'','aria-pressed="'+f.stock+'"')+button('filters','Filter löschen','l-small')+button('batch','Alle Treffer berechnen')+'</div>'+
 '<div id="l-selection">'+shopSelection(s)+'</div><div id="l-jump-slot">'+(s.p.picks.length?button('jumpPicks','Zur Auswahl · '+s.p.picks.length+' / 4','l-primary'):'')+'</div><div id="l-batch">'+batchView(s)+'</div><div id="l-results"'+(s.batch?' hidden':'')+'>'+shopResults(s)+'</div>'
}

export function batchView(s){
 const a=s.batch
 if(!a)return ''
 if(!a.rows)return '<div class="l-line">'+button('closeBatch','Abbrechen')+
  '<progress id="l-progress" value="0" max="'+a.size+'"></progress><span id="l-step">0 / '+n(a.size)+'</span></div>'
 const all=a.rows,ready=all.filter(x=>x.state==='ok'),data=all.filter(x=>x.state==='info')
 const key=a.order
 const list=key==='check'||key==='info'?all.filter(r=>r.state===key):
  (key==='price'?[...all]:ready).sort((r,t)=>key==='price'?(r.item.price??Infinity)-(t.item.price??Infinity):key==='grid'?r.grid-t.grid:key==='loss'?r.clipped-t.clipped:t.total-r.total)
 const last=Math.max(0,Math.ceil(list.length/6)-1)
 a.page=Math.max(0,Math.min(last,a.page))
 return '<div class="l-line"><h3>Ergebnisse · '+n(all.length)+'</h3>'+
 button('batchCsv','Alle als CSV','l-small')+button('closeBatch','Schließen','l-small')+'</div>'+
 '<div class="l-line">'+choose('orderBatch',key,[['total','Vorteil · absteigend'],['grid','Netzbezug · aufsteigend'],['price','Preis · aufsteigend'],['loss','Abregelung · aufsteigend'],['check','Konfiguration prüfen · '+n(all.length-ready.length-data.length)],['info','Datenvergleich · '+n(data.length)]],'Ergebnisse sortieren')+
 (last?'<div class="l-links">'+button('cycleBatch:-1','‹','l-small','aria-label="Vorige Ergebnisse" '+(!a.page?'disabled':''))+n(a.page+1)+' / '+n(last+1)+button('cycleBatch:1','›','l-small','aria-label="Nächste Ergebnisse" '+(a.page===last?'disabled':''))+'</div>':'')+'</div>'+
 note(n(ready.length)+' berechnet · '+n(all.length-ready.length-data.length)+' prüfen · '+n(data.length)+' nur Daten. '+esc(city(s.p).name)+' · '+n(s.p.limit)+' W. Kein Kaufpreis abgezogen. Nur Varianten gleicher Größe und Ausstattung direkt vergleichen.')+
 (list.length?list.slice(6*a.page,6*a.page+6).map(r=>{
  const x=r.item
  return '<section class="l-stock"><div><strong>'+esc(x.name)+'</strong>'+note(esc([x.sku,x.variant,specs(x)].filter(Boolean).join(' · ')))+
   '<span class="l-dim">'+esc(r.why)+(r.warning?' · Spannungsabfall prüfen':'')+'</span></div><div class="l-offer">'+
   (r.state==='ok'?'<span><b>'+n(r.total,2)+' €/Jahr</b><br>'+(key==='loss'?n(r.clipped,1)+' kWh abgeregelt':n(r.grid,1)+' kWh Netz')+'</span>':'')+
   '<span>'+price(x)+'</span>'+controllerButton(x)+pickControl(x,s.p)+'</div></section>'
 }).join(''):note('Keine Treffer in dieser Gruppe.'))
}

export function yearComparison(s){
 if(observedWeatherFor(s.p.city).length!==3)return ''
 const data=s.weatherCheck
 const ctl=button('weatherRepeat','Drei Wetterjahre testen','l-small')
 if(!data)return ctl
 if(!data.rows)return '<p role="status">Berechne drei Wetterjahre …</p>'
 const rows=data.rows,letters=s.result.runs.map((r,j)=>badge(j))
 const diff=(r,i)=>r.values[i]==null||r.values[0]==null?null:r.values[i]-r.values[0]
 const gaps=letters.map((_,j)=>rows.map(r=>diff(r,j)).filter(Number.isFinite))
 const hasOther=gaps.slice(1).some(g=>g.length===3)
 const body=rows.map(({year,values})=>row(String(year),values.map(x=>x!=null?n(x,2)+' €':'–'))).join('')+
  (hasOther?row('Spanne zu A',gaps.map((a,j)=>j&&a.length?plus(Math.min(...a),2)+' bis '+plus(Math.max(...a),2)+' €':'–')):'')
 const winners=rows.map(r=>r.values.reduce((top,v,i)=>v!=null&&(top<0||v>r.values[top])?i:top,-1))
 const order=winners[0]===-1?'Bitte die technischen Hinweise der Varianten prüfen.':
  rows[0].values.filter(x=>x!=null).length<2?'Für einen Vergleich ist eine weitere gültige Variante nötig.':
  winners.some(w=>w!==winners[0])?'Die Reihenfolge ändert sich mit dem Wetter.':
  rows.some(r=>r.values.filter(v=>v!=null&&Math.abs(v-r.values[winners[0]])<.01).length>1)?'Mindestens zwei Varianten liegen im Centbereich gleichauf.':
  letter(winners[0])+' hat in allen drei Modellrechnungen den höchsten jährlichen Vorteil vor Kaufkosten.'
 return '<section>'+heading('Gleicher Haushalt, anderes Wetter',button('weatherClear','Schließen','l-small'))+table(['DWD · € pro Jahr',...letters],body)+
 note(order+' Wetterstation '+esc(city(s.p).station)+'. Verbrauch und Einstellungen bleiben gleich. Die drei Wetterjahre sind Beispiele, keine Ertragsgarantie. Ungeklärte Spannung wird ausgenommen.')+'</section>'
}
