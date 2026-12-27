// Compare two *commissioned copies*. A forecast must never debit an order,
// advance the house clock or replace a stored free-test draft.
const decimals=new Intl.NumberFormat('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})
const signed=x=>!Number.isFinite(x)?'–':(x>0?'+':'')+decimals.format(x)
const cash=x=>Number.isFinite(x)?decimals.format(x)+' €':'–'
import {acStorage} from './ac-retrofit.js'
const title={panel:'Solarmodule',pack:'Zusatzakku',tigo:'Tigo Optimierer',parallel:'Speicherverbund',swap:'Gerätetausch',ac:'AC-Speicher'}

export function upgradeReturn(cents,originalCents,amounts){
 if(!Number.isSafeInteger(cents)||cents<0||amounts.length!==2||!amounts.every(Number.isFinite))return null
 const [a,b]=amounts.map(n=>Math.round(n*100))
 const known=Number.isSafeInteger(originalCents)&&originalCents>0
 const gain=b-a
 const before=known?100*a/originalCents:null,after=known?100*b/(originalCents+cents):null
 return {before,after,change:known?after-before:null,delta:gain/100,
  rate:cents>0?gain*100/cents:null,payback:cents>0&&gain>0?cents/gain:null,
  cost:cents/100,firstYear:(gain-cents)/100,savings:[a/100,b/100]}
}

export function upgradeHeadline(upgrade){
 return 'Ausbau vergleichen · '+(title[upgrade.kind]||'Anlage')
}

export function upgradeOverview(live){
 const r=live.returnYear
 if(!r)return '<section class="lv-returns" role="status">Für diese Kombination ist keine Ertragsprognose verfügbar.</section>'
 const item=(name,value,cls='')=>'<div class="'+cls+'"><span>'+name+'</span><strong>'+value+'</strong></div>'
 const delta=r.delta>0?'plus':r.delta<0?'minus':''
 const fmt=n=>decimals.format(n)+' %'
 const from=live.start,stamp=[from.date,from.month,from.year].join('.')
 const ac=live.operating&&acStorage(live.lanes[1]?.run.rig.acStorage)
 const branchRows=(live.upgrade?.branches??[]).map(({branch,qty,cents,reused})=>{
  const label=' × <span>Y-Stecker</span> '+branch+'→1 · <span>Paar (+ und −)</span>'
  return (qty?'<p><span>davon</span> '+qty+label+' · <span>Paar à '+cash(cents/qty/100)+'</span> = '+cash(cents/100)+'</p>':'')+
   (reused?'<p><span>Bestand</span> · '+reused+label+' · '+cash(0)+'</p>':'')
 }).join('')
 return '<section class="lv-returns" aria-label="Wirtschaftlichkeit ab '+stamp+'">'+
  item('Investition für den Ausbau',cash(r.cost))+
  item('Mehrersparnis im 1. Jahr',signed(r.delta)+' €',delta)+
  item('Rückfluss pro Jahr',r.rate==null?'–':fmt(r.rate),delta)+
  item('Amortisation',r.payback!=null?decimals.format(r.payback)+' J.':r.cost>0?'Nicht erreicht':'–')+
  item('Renditeänderung gesamt',r.change==null?'–':signed(r.change)+' %-Pkt.',r.change>0?'plus':r.change<0?'minus':'')+
  '</section><details class="lv-method"><summary>Jahresrechnung ab '+stamp+' · Schätzung</summary>'+branchRows+
  '<p>Stromkostenersparnis vor und nach dem Ausbau in den ersten zwölf Monaten bei gleichem Wetter, Verbrauchsprofil und Strompreis. '+cash(r.savings[0])+' → '+cash(r.savings[1])+
  '. Nach Abzug der Erweiterung bleiben im ersten Jahr '+cash(r.firstYear)+'.</p>'+
  (r.gridKWh?'<p><b>Netzbezug</b> '+r.gridKWh.map(x=>decimals.format(x)+' kWh').join(' → ')+
   '</p><p>Mehr Speicher spart nur dann Stromkosten, wenn Überschüsse später Netzstrom ersetzen.</p>':'')+
  (ac?'<p>Der Mikro-Wechselrichter bleibt in Betrieb. Nur überschüssiger Wechselstrom lädt den Speicher. '+
   'AC-Rundlauf '+(ac.cycle*100).toLocaleString('de-DE')+' %'+(ac.testWatts?' bei '+ac.testWatts+' W':'')+
   ' · <a target="_blank" rel="noopener noreferrer" href="'+ac.url+'">'+ac.source+' ↗</a>. Entladestrom zählt nur zum Eigenverbrauch.</p>':'')+
  '<p>Der jährliche Rückfluss ist die zusätzliche Ersparnis geteilt durch den Aufpreis. Die einfache Amortisation setzt gleichbleibende Ersparnisse voraus.'+
  (r.change==null?' Für die gesamte Anlage fehlt der ursprüngliche Kaufbetrag.':' Die Jahresersparnis bezogen auf alle bisherigen und neuen Anschaffungskosten verändert sich von '+fmt(r.before)+' auf '+fmt(r.after)+'.')+
  ' Der Test läuft '+r.days+' Tage bis zum Jahrestag.'+
  (live.operating?(!live.civil&&r.days===366?' Der ältere Spielstand hat ein Modelljahr mit 365 Tagen.':' Minutenwerte wie im Dauerbetrieb, ohne Störungen.'):' Das Messjahr nutzt die Wetterdaten und Wirkungsgrade des Labors.')+
  ' Finanzierung und Wartung sind nicht eingerechnet.</p></details>'
}

export function upgradeLabel(lane,i,esc){
 const p=lane.p
 const storage=lane.run.rig.cap||0
 const data=[p.panels.length+(p.panels.length===1?' Modul':' Module'),cash(lane.investment)]
 const extra=p.panels.filter(a=>a.tigo).length
 if(storage)data.splice(1,0,storage.toLocaleString('de-DE',{maximumFractionDigits:3})+' kWh')
 if(extra)data.splice(1,0,extra+' × Tigo')
 return '<div class="lv-installed"><strong title="'+esc(lane.name||p.name)+'">'+esc((lane.name||p.name).replace(/ \([A-Z0-9-]+\)/g,''))+'</strong><span>'+data.map(part=>'<span>'+part.replaceAll(' ','\u00a0')+'</span>').join(' · ')+'</span></div>'
}
