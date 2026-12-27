// A field observation is a sensitivity check. Never fit it to the laboratory curve.
import {sourcesFor} from './lab-efficiency.js'
import {generate,trial} from './lab-energy.js'
import {resolveScenario} from './lab-fleet.js'
import catalog from './lab-home-catalog.js'
// Load tests outside the usual rating points are optional sensitivity checks.
// A result for a two-pack system must never be applied to a bare inverter.
const observations=[
 {
  "id": "sb3pro",
  "extra": null,
  "path": "ac",
  "value": 80.23,
  "source": "Notebookcheck",
  "url": "https://www.notebookcheck.com/Maechtiges-Balkonkraftwerk-System-mit-KI-Anker-Solix-Solarbank-3-Pro-im-Praxis-Test.1030280.0.html",
  "details": "400 W Abgabe, 10 % Reserve. Aus 2.127 Wh Entladung und 2.651 Wh Netzladung errechnet.",
  "type": "Praxistest"
 },
 {
  "id": "sb4pro",
  "extra": null,
  "path": "ac",
  "value": 78.7,
  "source": "Notebookcheck",
  "url": "https://www.notebookcheck.com/Noch-mehr-Leistung-und-Kapazitaet-Anker-Solix-Solarbank-4-Pro-im-Praxis-Test.1376667.0.html",
  "details": "400 W Abgabe, 5 % Reserve. Rund 4.250 Wh zurück bei etwa 5.400 Wh Netzladung.",
  "type": "Praxistest"
 },
 {
  "id": "sb3pro",
  "extra": "bp2700",
  "path": "ac",
  "value": 83.3,
  "source": "P1meter",
  "url": "https://www.p1meter.nl/anker-solix/solarbank-3-pro/review/",
  "details": "Solarbank 3 Pro mit einem BP2700, 10 % Reserve. Ein AC-Zyklus des gesamten Systems.",
  "type": "Praxistest"
 },
 {
  "id": "sb4pro",
  "extra": "bp5000",
  "path": "ac",
  "value": 81.5,
  "source": "Energienerds",
  "url": "https://energienerds.de/anker-solix-solarbank-4-e5000-pro-test/",
  "details": "Solarbank 4 Pro mit einem BP5000 und 10 % Reserve. Zwei AC-Zyklen bei 800 W.",
  "type": "Praxistest"
 },
 {
  "id": "sb3pro",
  "extra": null,
  "path": "dc",
  "value": 71.6,
  "source": "EnergieMagazin",
  "url": "https://www.energiemagazin.com/anker-solix-solarbank-3-pro-e2700-balkonkraftwerk-speicher-test/",
  "details": "Schwachlast bei 150 W. Berichteter Wert mit 5 % Reserve. Die gerundeten Energiewerte ergeben ca. 72 %.",
  "type": "Praxistest"
 }
]
export function fieldRows(v){
 if(!v?.has||v.fleet||v.errors.length||v.voltage?.caution)return []
 const id=v.b?.id,path=v.route
 const measured=sourcesFor(id).filter(x=>x.metric==='field'&&x.path===path&&x.value>0&&x.value<=100)
 if(!v.b||v.nominal!==v.cap&&v.useful!==v.cap)return measured
 const pack=v.extra?v.selected?.id:null
 const select=observations.filter(o=>o.id===id&&o.path===path&&o.extra===pack&&
   Math.abs(v.nominal-(v.b.nominal+(pack?v.selected.nominal:0)))<.001)
 // Also allow the independently metered path from the regular lab table
 // as a flat scenario, e.g. a household typically drawing 200 W at night.
 const fixed=(!pack&&v.nominal===v.b.nominal&&['sb3pro','sb4pro','stream5000','streamultra','hb4020x'].includes(id))?
   sourcesFor(id).filter(o=>o.metric===path&&o.value>0&&o.value<=100&&
    (o.source==='CHIP'||o.source==='SMARTzone'&&id==='hb4020x'||o.source==='EnergieMagazin')):
   []
 return [...measured,...select,...fixed]
}
export function roundTrip(input,returned){
 const number=s=>/^\d{1,8}(?:[.,]\d{1,6})?$/.test(String(s).trim())?Number(String(s).trim().replace(',','.')):NaN
 const a=number(input),b=number(returned)
 if(!(a>0&&b>0)||b>a||100*b/a<1)return null
 return Math.round(10000*b/a)/100
}
import {projectFor} from './lab-variation.js'
export function checkRoundTrip(p,index,value,observation=null){
 p=projectFor(p,p.rigs[index])
 // All-in measurements already include housekeeping losses during the observation.
 const inputs={...p,standby:0}
 const first=resolveScenario(p,p.rigs[index],catalog)
 if(!first.has||first.errors.length||first.voltage?.caution||first.fleet||!Number.isFinite(value)||!(value>=1&&value<=100))return null
 if(observation){
  if(!fieldRows(first).some(o=>o===observation&&o.value===value))return null
 }else if(first.route!=='ac')return null
 const rig={...p.rigs[index],manual:value}
 const tested=resolveScenario(inputs,rig,catalog)
 const out=trial(inputs,tested,generate(inputs))
 return {...out,rigInput:rig}
}
