import {quoteFigures} from './lab-upgrade-quote.js'
import {planEconomics,comparisonEconomics,currentEconomics} from './economics.js'
import {furniture,makeItem,watts} from './room-plan.js'
import {operationYearDays} from './operation.js'

const money=new Intl.NumberFormat('de-DE',{style:'currency',currency:'EUR'})
const decimal=new Intl.NumberFormat('de-DE',{maximumFractionDigits:1})
const forecastNumber=new Intl.NumberFormat('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})
const valid=Number.isFinite
const euro=n=>valid(n)?money.format(Math.abs(n)<.005?0:n):'–'
const signed=n=>valid(n)&&n>=.005?'+'+euro(n):euro(n)
const years=n=>valid(n)?n<1/12?'unter 1 Monat':decimal.format(n)+' '+(n>=.95&&n<1.05?'Jahr':'Jahre'):'–'
const row=(label,value,key='')=>'<div class="ec-row"><span>'+label+'</span><b'+(key?' data-eco="'+key+'"':'')+'>'+value+'</b></div>'
const note=text=>'<small>'+text+'</small>'
const box=(kind,body)=>'<div class="ec-box" data-economics="'+kind+'">'+body+'</div>'
const unavailable=note('Für diese Auswahl ist keine Prognose verfügbar.')

// Only run the model for the selected offer. Never calculate all upgrades
// while building the catalogue or a discarded review.
let serial=0
function forecast(kind,read,extended){
 if(typeof document==='undefined')return box(kind,read())
 const id='ec-forecast-'+(++serial)
 const draw=()=>{
  const slot=document.getElementById(id)
  if(!slot)return
  slot.innerHTML=read()
  const ref=slot.querySelector('[data-eco-meter]')
  if(ref&&extended)ref.addEventListener('toggle',()=>{
   if(!ref.open||!ref.isConnected||ref.dataset.ready)return
   ref.dataset.ready='true'
   ref.querySelector('[role=status]').innerHTML=extended()
  })
 }
 if(window.requestIdleCallback)window.requestIdleCallback(draw,{timeout:160})
 else setTimeout(draw,0)
 return box(kind,'<div id="'+id+'">'+note('Jahresvergleich wird berechnet …')+'</div>')
}
const payback=e=>valid(e.payback)?years(e.payback):valid(e.annual)&&e.annual<.005?'Keine':'–'
export function planFigures(g){
 return forecast('plan',()=>{
  const e=planEconomics(g)
  if(!e)return unavailable
  return row('Anlage gesamt',euro(e.cost),'cost')+
   row('Ersparnis pro Jahr',euro(e.annual),'annual')+
   row('Amortisationszeit',payback(e),'payback')+
   note('Schätzung für '+e.days+' Tage mit deinem Strompreis. Keine Garantie.')
 })
}
// The same minute balance drives both views. The older meter's year
// remains 365 days even when the interactive test crosses a leap day.
function meterComparison(g,o){
 let r
 try{r=comparisonEconomics(g,o)}catch{return unavailable}
 if(!r)return unavailable
 const change=(Math.round(100*r.after)-Math.round(100*r.before))/100
 return row('Ohne Nachrüstung',euro(r.before),'run-before')+
  row('Mit Nachrüstung',euro(r.after),'run-after')+
  row('Mehrersparnis in '+r.days+' Tagen',signed(change),'run-delta')+
  row('Nach Abzug des Zukaufs',signed(change-r.cost),'run-net')+
  note('Ab jetzt mit deinem Ladezustand und Zeitplan, ohne Störungen.')
}
// Compare the two savings on one scale. A zero or negative change must
// never look like an improvement. The numeric labels stay authoritative.
function upgradeSavings(e){
 const top=Math.max(e.before,e.after)
 const comparable=valid(top)&&top>0&&e.before>=0&&e.after>=0
 const direction=e.annual>=.005?'up':e.annual<=-.005?'down':'same'
 const lane=(name,amount,key)=>{
  const fill=comparable?'<i aria-hidden="true" style="--share:'+(100*amount/top).toFixed(3)+'%"></i>':''
  return '<span>'+name+'</span>'+fill+'<b data-eco="'+key+'">'+euro(amount)+'</b>'
 }
 return '<div class="rt-savings" data-change="'+direction+'">'+
  row(direction==='same'?'Änderung pro Jahr':direction==='down'?'Weniger Ersparnis/Jahr':'Zusätzliche Ersparnis/Jahr',signed(e.annual),'annual')+
  '<div class="rt-lanes'+(comparable?'':' rt-text-only')+'">'+
  lane('Ohne Nachrüstung',e.before,'before')+lane('Mit Nachrüstung',e.after,'after')+'</div></div>'
}
export function upgradeFigures(g,o){
 return forecast(o.kind,()=>{
  let result
  try{result=quoteFigures(g,o)}catch{return unavailable}
  if(!result)return unavailable
  const days=operationYearDays(g.operation)
  const e={cost:result.cost,annual:result.delta,net:result.firstYear,
   payback:result.payback,before:result.savings[0],after:result.savings[1]}
  const compact=o.kind==='tigo'
  const cost=row('Nettoausgabe',euro(e.cost),'cost')
  const rate=valid(result.rate)?forecastNumber.format(result.rate)+' %':'–'
  const duration=e.payback>=1/12?forecastNumber.format(e.payback)+' J.':payback(e)
  const policy=result.storage&&result.paused?note('Speicher pausiert. In der Solar-App ist Direktverbrauch aktiv. Die Rechnung enthält weder Ladung noch Entladung.'):
   valid(result.reserve)?note('Notstromreserve '+decimal.format(result.reserve)+' %. Dieser Anteil bleibt im Netzbetrieb reserviert.'):
   o.kind==='pack'&&e.annual<=.005?note('Kein zusätzlicher Gewinn im Modelljahr. Prüfe, wie oft mittags Strom übrig bleibt und abends noch Netzstrom nötig ist.'):''
  const figures=compact?cost+row(e.annual<=-.005?'Weniger Ersparnis/Jahr':'Zusätzliche Ersparnis/Jahr',
   e.annual<=-.005?'<span class="ec-reduction">'+signed(e.annual)+'</span>':signed(e.annual),'annual')+
   row('Rückfluss pro Jahr',rate,'return')+row('Amortisation des Zukaufs',duration,'payback'):
   upgradeSavings(e)+policy+'<div class="rt-metrics">'+cost+row('Rückfluss/Jahr',rate,'return')+
   row('Amortisation',duration,'payback')+'</div>'
  return note('Anlagentest · '+result.days+' Tage')+figures+
   '<details><summary>'+(compact?'Jahresvergleich im Test':'Bilanz im ersten Jahr')+'</summary>'+
   (compact?row('Ohne Nachrüstung',euro(e.before),'before')+row('Mit Nachrüstung',euro(e.after),'after'):'')+
   (result.gridKWh?row('Netzbezug',result.gridKWh.map(x=>forecastNumber.format(x)+' kWh').join(' → '),'grid')+
    note('Mehr Speicher spart nur dann Stromkosten, wenn Überschüsse später Netzstrom ersetzen.'):'')+
   row('Bilanz nach einem Jahr',signed(e.net),'net')+
   note('Wie im Anlagentest, mit identischem Wetter, Verbrauchsprofil und Strompreis. Die Bilanz zieht den Zukauf ab. Ohne Wartung und Finanzierung.')+'</details>'+
   '<details data-eco-meter><summary>Dauerbetrieb · '+days+' Tage</summary><div role="status">'+note('Berechnung läuft …')+'</div></details>'+
   (days===result.days?'':note('Dieser ältere Spielstand rechnet mit 365 Tagen. Der Anlagentest zählt bis zum Jahrestag einen Tag mehr.'))+
   (policy?(compact?policy:''):note('Modellrechnung für ein Jahr. Keine Garantie.'))
 },()=>meterComparison(g,o))
}

const time=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')
export function applianceFigures(g){
 const s=g.operation
 if(s.view!=='inside'||s.editor&&s.editor!=='add')return ''
 const preview=s.editor==='add'
 const item=preview&&Object.hasOwn(furniture,s.kind)?
  {...makeItem(s.kind,0,0,s.level,'preview-'+s.kind),program:true}:
  s.home.find(a=>a.id===s.focus&&a.level===s.level)
 if(!item||!watts(item))return ''
 if(!item.program&&!s.active.includes(item.id))return box('appliance',note('Ausgeschaltet. Für den Jahresvergleich einschalten oder einen Zeitplan wählen.'))
 const schedule=item.program&&item.from!==item.to?time(item.from)+'–'+time(item.to)+' Uhr':'ganztägig'
 return forecast('appliance',()=>{
  const e=comparisonEconomics(g,{kind:'appliance',item,cents:0})
  if(!e)return unavailable
  return note('Mit Gerät · '+schedule+' · pro Modelljahr')+
   row('Zusätzliche PV-Ersparnis',signed(e.annual),'annual')+
   row('Änderung der Stromrechnung',signed(e.extraBill),'bill')+
   note((preview?'Beispiel mit Zeitplan. Das Gerät startet ausgeschaltet. ':'')+
    'Ohne Anschaffungspreis. Vergleich mit demselben Haus ohne dieses Gerät.')
 })
}

// The annual forecast stays fixed between configuration changes. Only
// arithmetic on the current counters belongs in the live animation loop.
export function operationFigures(e){
 if(!e||!valid(e.investment))return ''
 return '<div class="ec-operation" data-economics="operation">'+
  '<div class="ec-balance"><div><small>Investiert</small><b data-eco="investment">'+euro(e.investment)+'</b></div>'+
   '<div><small>Netto seit Start</small><b id="runNet" data-eco="net"></b></div></div>'+
  '<details><summary>Amortisation <b id="runPayback" data-eco="payback"></b></summary>'+
   '<progress id="runRecovery" max="1" value="0" aria-label="Anteil der gedeckten Investition"></progress>'+
   row('Ersparnis pro Jahr',euro(e.annual),'annual')+
   row('Geschätzte Gesamtdauer',payback(e),'total')+
   (e.firstPayback?row('Erstmals gedeckt · Tag '+e.firstPayback.day,euro(e.firstPayback.investment),'firstPayback'):'')+
   note('Netto = bisherige Ersparnis abzüglich aller installierten Käufe. Prognose mit aktuellem Verbrauch und Tarif, ohne Störungen. Keine Garantie.')+
  '</details></div>'
}
export function paintOperation(e,s,rate,write){
 const status=document.getElementById('runRecovery')
 if(!status||!e)return
 const now=currentEconomics(s,rate,Math.round(e.investment*100),e.annual)
 write('runNet',signed(now.net))
 write('runPayback',now.paid?now.paybackDay?'Erreicht an Tag '+now.paybackDay:'Erreicht':
  valid(now.remaining)?(now.remaining<1/12?'Noch ':'Noch ca. ')+years(now.remaining):now.annual===0?'Keine':'–')
 const ratio=Math.max(0,Math.min(1,now.saved/now.investment))
 if(status.value!==ratio)status.value=ratio
}
