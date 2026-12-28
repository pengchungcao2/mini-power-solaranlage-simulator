import {detailsOf} from './lab-offers.js'
import {map0Pair} from './huawei-map0.js'
import {bankHead,inputWatts,sxtWarning,isSXT} from './bank-spec.js'
import {maxArray,maxStrings,maxWarning} from './solarbank-max-spec.js'
import evidence from './lab-evidence.json' with {type:'json'}
import advanced from './lab-advanced.json' with {type:'json'}
// Daily yield depends on the test stand. Only the comparable measured
// EU efficiency enters the conversion model, before the game factor.
const observations=advanced.inverters.filter(x=>x.realTest?.euroEfficiency>0).map(({id,realTest:t})=>({
 id,metric:'eu',watts:null,value:t.euroEfficiency,source:'COMPUTER BILD',type:'Prüfstand',url:t.source,
 details:'Gemessener EU-Wirkungsgrad. Die Simulation nutzt ihn als gewichteten Mittelwert über die Lastbereiche.'
}))
const sources=[...evidence,...observations]
export const sourcesFor=(id)=>sources.filter(x=>x.id===id)
// One observation per publisher and test point. Capacity, one-way EU efficiency,
// estimates, testimonials and round-trip tests are intentionally separate.
export function pointsFor(id,metric,margin=0){
 const byLoad=new Map()
 for(const row of sourcesFor(id)){
  if(row.metric!==metric||!Number.isFinite(row.value)||row.value<=0||row.value>100)continue
  // KTH measured only one 375 W input. The six channel values remain in
  // the source panel. They cannot model four inputs with an unknown split.
  if(id==='hm1500'&&metric==='inv'&&row.source==='KTH Stockholm · M. Seisay')continue
  const w=row.watts, labs=byLoad.get(w)||new Map()
  if(!labs.has(row.source))labs.set(row.source,row.value)
  byLoad.set(w,labs)
 }
 return [...byLoad.entries()].map(([w,labs])=>{
  const vals=[...labs.values()],n=vals.length,lo=Math.min(...vals),hi=Math.max(...vals),avg=vals.reduce((s,v)=>s+v,0)/n
  // Unknown load profiles do not establish a common measurement point.
  const mixed=!(w>0)&&n>1
  return {w,n,avg:mixed?null:avg,lo,hi,mixed,value:margin>0?hi:mixed||margin<0?lo:avg}
 }).sort((a,b)=>(a.w??Infinity)-(b.w??Infinity))
}
export function lookup(id,metric,assumption,margin=0,manual=0,manufacturer=0){
 const tests=pointsFor(id,metric,margin), exact=tests.filter(x=>x.w>0)
 const pool=exact.length?exact:tests.slice(0,1)
 const mode=manual?'Eingabe':exact.length?'Messpunkt':pool[0]?.mixed?(margin>0?'Abweichende Tests · oberer Wert':'Abweichende Tests · vorsichtiger Wert'):pool.length?'Einzeltest':manufacturer?'Hersteller · EU':'Annahme'
 const pts=manual||!pool.length?[{w:0,n:0,value:manual||manufacturer||assumption}]:pool
 function at(w){
  if(pts.length===1||w<=pts[0].w)return pts[0].value/100
  for(let i=1;i<pts.length;i++){
   const a=pts[i-1],b=pts[i]
   if(w<=b.w)return (a.value+(b.value-a.value)*(w-a.w)/(b.w-a.w))/100
  }
  return pts.at(-1).value/100
 }
 return {mode,at,pts,tests,peak:Math.max(...pts.map(x=>x.value))*.01,measured:!manual&&pool.length>0}
}
export function pvCheck(spec,voltage,withDcBattery=false){
 if(spec?.rangeType==='string'&&spec.minOperatingV>0){
  const lo=spec.minOperatingV,maxV=spec.maxOpenCircuitV
  const caution=voltage<lo?'Strangspannung unter dem angegebenen Betriebsminimum. Der Ertrag ist hier nur theoretisch.':
   voltage>=maxV?'Die Betriebsspannung liegt bereits am oder über dem absoluten Eingangslimit. Konfiguration prüfen.':''
  return {lo,label:'Betrieb ab',maxV,caution}
 }
 const range=withDcBattery&&spec?.withBatteryV||spec?.rangeV
 if(!range)return null
 const [lo,hi]=range,maxV=spec.maxV
 const label=({mppt:'MPPT',operating:'Betrieb',pvInput:'PV-Eingang',nominalMppt:'MPPT bei Nennleistung',fullMppt:'MPPT bei Volllast'})[spec.rangeType]
 const caution=maxV>0&&voltage>=maxV?'Die Betriebsspannung liegt bereits am oder über dem absoluten Eingangslimit. Konfiguration prüfen.':
  voltage<lo||voltage>hi?'Strangspannung außerhalb des angegebenen Bereichs. Der errechnete Ertrag ist hier nur theoretisch.':''
 return {lo,hi,label,maxV,caution}
}
export function resolveRig(p,r,catalog){
 const {b,selected,extra,host,choices,options,kit,capacity,combo,useful,nominal,expansion,offer}=detailsOf(r,catalog)
 const i=catalog.inverters.find(x=>x.id===r.inv)
 const has=!!r.bat,auto=b?.coupling||(b?.kind==='ac'||(!b&&r.bat!=='custom')?'ac':'dc')
 let route=has?r.route==='auto'?auto:r.route:'pv'
 const notices=[],errors=[]
 if(r.pack&&!expansion)errors.push('Der Zusatzakku oder seine Anzahl passt nicht zum Grundgerät.')
 if(has&&b?.kind==='ac'&&route==='dc')errors.push('AC-Speicher brauchen den AC-Pfad.')
 if(b?.coupling==='dc'&&route==='dc'&&i?.kind!=='micro')errors.push('Für diesen DC-Speicher einen separaten Mikrowechselrichter wählen.')
 if(has&&b&&route==='ac'&&!b.acIn&&b.kind!=='ac')errors.push('AC-Ladung für diese Variante nicht belegt. Automatik wählen.')
 const integrated=route==='dc'&&b?.kind==='integrated'
 // Only exact, unmodified single-tower combinations use Huawei's S1
 // compatibility data. A custom battery or expansion still needs review.
 const map0=route==='dc'&&b&&!r.pack&&!r.kit&&!r.group&&!r.capacity&&!r.charge&&!r.discharge&&map0Pair(i?.id,b.id)
 if(extra&&!host)errors.push('Erweiterung ohne zugeordnetes Grundgerät. Grundsystem wählen und Gesamtkapazität ergänzen.')
 if(b?.kind==='controller')errors.push('Ein Steuergerät allein speichert keinen Strom. Ein vollständiges Speichersystem wählen.')
 if(b?.kind==='rack'&&i?.kind!=='hybrid')errors.push('Dieser Speicher braucht einen passenden Hybridwechselrichter. Anschluss und Spannungsklasse beim Hersteller prüfen.')
 if(b?.kind==='rack'&&i?.kind==='hybrid'&&!map0)notices.push('Nur ein Rechenvergleich. Der Wechselrichter muss freigegeben sein und zum Spannungsbereich der Batterie passen.')
 const inverter=integrated?b:i
 if(!integrated&&i?.kind==='battery')errors.push('Für die Solarmodule fehlt ein PV-Wechselrichter. Der gewählte Batteriewechselrichter allein reicht nicht aus.')
 const cap=has?r.capacity||capacity||b?.usable||0:0
 const germanMax=({x3ult25:24900,x3ult30:29900,x3ult30afci:29900})[inverter?.id]
 if(germanMax)notices.push('Deutsches Datenblattlimit bei Leistungsfaktor 1 berücksichtigt.')
 const ac=Math.min(p.limit,germanMax||inverter?.acOut||p.limit,b?.acPvInVA||Infinity)
 if(b?.acPvInVA<inverter?.acOut)notices.push('Der PV-Eingang des AC-Speichers begrenzt die Einspeisung des Wechselrichters auf '+b.acPvInVA+' VA.')
 const pvMax=route==='dc'&&!integrated&&b&&b.kind!=='rack'?b.pvMax||Infinity:inverter?.pvMax||Infinity
 const inverterMax=Math.min(inverter?.pvMax||Infinity,b?.kind==='dc'&&route==='dc'?b.dcDischarge||Infinity:Infinity)
 const estimated=route==='dc'&&b?.voltageV>0&&b.continuousA>0?b.voltageV*b.continuousA:0
 const spec=(field)=>Object.hasOwn(combo,field)?combo[field]:kit&&Object.hasOwn(kit,field)?kit[field]:b?.[field]
 const powerIn=route==='ac'?b?.acIn:spec('dcCharge'),powerOut=route==='dc'?spec('dcDischarge'):b?.acOut
 const ch=has?r.charge||powerIn||estimated||0:0
 const dis=has?r.discharge||powerOut||estimated||b?.acOut||0:0
 if(estimated&&(!r.charge&&!powerIn||!r.discharge&&!powerOut))notices.push('Leistung aus Nennspannung × Dauerstrom geschätzt. Betriebsspannung und Batteriemanagement können die tatsächliche Grenze ändern.')
 if(!cap&&has)errors.push('Nutzbare Speicherkapazität ergänzen.')
 if(!inverter?.acOut)notices.push('AC-Nennleistung fehlt. Der eingestellte Anschlusswert gilt als Obergrenze.')
 if(host?.virtual)notices.push('Referenzsystem mit '+host.modules+' Batteriemodulen und '+host.controller+'. Das einzelne Modul ist nicht einsatzbereit.')
 else if(host)notices.push('Ein Zusatzakku ist im Gesamtwert berücksichtigt. Ohne eigenen Test gilt der Wirkungsgrad des Grundsystems.')
 if(useful&&useful!==nominal&&!r.capacity)notices.push('Nutzbare Energie laut Hersteller statt Nennenergie. Die eingestellte Reserve geht zusätzlich ab.')
 if(b?.bus==='commercial')notices.push('Gewerbespeicher. Ein Haushaltsprofil bildet einen Gewerbebetrieb nur bedingt ab.')
 if(!host&&kit?.kwh>b?.nominal&&!kit.dcCharge&&!kit.dcDischarge&&!combo.dcCharge&&!combo.dcDischarge)notices.push('Die Setkapazität ist berücksichtigt. Für Leistungsgrenzen und Wirkungsgrad bleibt das Basisgerät maßgeblich. Eine zusätzliche Einheit erhöht im Modell nicht die Anschlussleistung.')
 if(kit?.available===false||b?.availability==='unavailable'||(!integrated&&i?.availability==='unavailable'))notices.push('Mindestens ein Artikel war beim Abruf nicht verfügbar. Für vorhandene Anlagen lässt er sich weiterhin berechnen.')
 if(!integrated&&i?.kind==='hybrid'&&b?.kind==='rack'&&i?.bus&&b.bus&&i.bus!==b.bus)errors.push('Spannungsklassen des Akkus und des Wechselrichters stimmen nicht überein.')
 if(route==='dc'&&!integrated&&has&&!map0)notices.push('Die Kombination mit dem PV-Wechselrichter ist rein rechnerisch. Herstellerfreigabe separat prüfen.')
 if(b&&!r.capacity&&!useful&&cap)notices.push('Nennkapazität vor Reserve. Nutzbare Kapazität nicht gesondert belegt.')
 if(b&&r.capacity&&capacity&&r.capacity>capacity+.01)notices.push('Erweiterte Kapazität simuliert. Anzahl und Freigabe der benötigten Akkus sind offen.')
 if(!Number.isFinite(pvMax))notices.push('Keine feste PV-Leistungsgrenze hinterlegt. Spannung, Strom und Stränge separat prüfen.')
 else if(p.panels.reduce((s,v)=>s+v.wp,0)>pvMax)notices.push('Generator größer als der erfasste PV-Wert. Das Modell begrenzt die Leistung.')
 const parallel=integrated&&bankHead(b.id)&&(p.panels.some(a=>a.mppt)||isSXT(b.id)&&p.panels.length>4)
 if(integrated&&b.id==='sbmax'){
  notices.push(maxWarning)
  if(!maxArray(p.panels.length))notices.push('Außerhalb des Spielbereichs von 8–20 Modulen. Nur theoretischer Vergleich.')
  else if(p.strings!==maxStrings(p.panels.length))notices.push('Im Max-Modell werden die Module auf '+maxStrings(p.panels.length)+' Stränge verteilt.')
 }
 if(parallel){
  const third=b.id==='sb3pro'
  if(isSXT(b.id))notices.push(sxtWarning)
  else notices.push('Vier parallele Eingangsgruppen mit je '+inputWatts(b.id).toLocaleString('de-DE')+' W im Modell. Spannung und Strom je Eingang müssen separat geprüft werden.')
  if(third&&p.panels.length>8)notices.push('Mehr als acht Module liegen außerhalb des Spielmodells der Solarbank 3. Dieser Vergleich ist theoretisch.')
 }else if(inverter?.mppt&&p.strings>inverter.mppt)notices.push('Mehr Stränge als MPPT. Unabhängige Regelung und Eingangsstrom prüfen.')
 if(p.strings>p.panels.length)notices.push('Strangzahl auf die Modulanzahl begrenzt.')
 const voltage=route==='dc'&&b?.kind==='dc'?null:pvCheck(inverter?.input,p.voltage,route==='dc'&&has)
 if(voltage?.caution)notices.push(voltage.caution)
 const code=inverter?.id
 const direct=lookup(code,pointsFor(code,'inv').length?'inv':'eu',p.etaInv,r.margin,0,inverter?.euroEfficiency)
 const cycle=lookup(b?.id,route,route==='dc'?p.etaDC:p.etaAC,r.margin,r.manual)
 if(direct.mode==='Annahme')notices.push('Kein vergleichbarer Direktwirkungsgrad. Die Rechnung verwendet die Annahme aus „Standort“.')
 if(code==='hm1500'&&direct.measured)notices.push('HM-1500 im Versuch an nur einem Eingang. Der gewichtete Wert von 93 % ist eine Näherung. Die Teillastpunkte sind keine Kennlinie aller vier Eingänge.')
 if(code==='hms800w2t'&&direct.measured)notices.push('Zwei unterschiedliche EU-Messungen. Testbegrenzung nicht eindeutig. Der Vergleich verwendet zunächst den niedrigeren Tabellenwert.')
 if(code==='mi80'&&direct.measured)notices.push('Mittelwert aus einem Test mit Begrenzung auf 600 W, kein nachgewiesener Messpunkt bei 800 W.')
 if(direct.mode==='Messpunkt')notices.push(direct.pts.length>1?'PV-Wirkungsgrad zwischen den gemessenen AC-Lastpunkten linear geschätzt. Außerhalb gilt der nächste Randwert.':'Ein einzelner AC-Lastpunkt gilt für alle Leistungen. Teillast kann abweichen.')
 if(direct.mode==='Hersteller · EU')notices.push('Gewichteter EU-Wert als Näherung. Die tatsächliche Effizienz hängt von der Last ab.')
 const fallback=(expansion?b.usable||b.nominal:cap)*500
 // Manual discharge and saved studies cannot grant the E2700 Pro a
 // higher AC rating. Only a signed live comparison can lift this cap.
 const outputLimit=route==='dc'?ac:b?.id==='sb3pro'?b.acOut:Infinity
 const chargeLimit=ch||fallback,dischargeLimit=Math.min(p.limit,dis||fallback,outputLimit)
 if(has&&(!ch||!dis))notices.push('Fehlende Leistungswerte mit 0,5 C geschätzt. Unter Variante ändern.')
 if(has&&!cycle.measured&&!r.manual)notices.push('Für diesen Ladeweg fehlt ein passender Zyklustest. Es gilt die einstellbare Annahme.')
 if(has&&cycle.measured&&cycle.pts.length===1)notices.push('Nur ein Lastpunkt oder ein gemischter Test. Der Wirkungsgrad bleibt über die Last konstant.')
 if(has&&cycle.measured&&cycle.pts.length>1)notices.push('Zwischen Lastpunkten linear geschätzt, außerhalb gilt der nächste Randwert.')
 const baseName=b?.name.split(' + ')[0]
 const label=expansion?b.name+' + '+expansion.name+' × '+expansion.count:host?.virtual?host.name:host?baseName+' + '+selected.name:b?.name.includes(' + ')?baseName+' · '+String(+cap.toFixed(3)).replace('.',',')+' kWh':b?.name||(has?'Eigener Speicher':i?.name)
 if(expansion)notices.unshift('Zusatzakku: '+expansion.name+' × '+expansion.count+' · '+String(nominal).replace('.',',')+' kWh gesamt. Ohne separate Leistungsdaten gelten die Grenzen des Grundgeräts.')
 const price=r.price??null
 const parts=expansion?{expansion,units:{[b.id]:1,[expansion.id]:expansion.count+expansion.included}}:
  offer?{units:{...offer.units},...(r.offerVariant?{offerVariant:r.offerVariant}:{})}:{}
 return {i,b,selected,extra,choices,host,options,kit,has,integrated,voltage,route,cap,nominal,useful,usable:cap*(1-p.reserve/100),ac,pvMax,inverterMax,chargeLimit,dischargeLimit,direct,cycle,notices,errors,label,price,...parts}
}
