import cases from './lab-cases.json' with {type:'json'}
import {defaultLab,normalize} from './lab-project.js'
import {compare} from './lab-energy.js'
// Each pair changes just one variable. The customer's hardware and location
// are retained. The demand series is a separate example, never the active file.
export const examples=cases.map((c,i)=>({...c,...[
 {key:'tariff',before:.08,labels:['8 ct/kWh','0 ct/kWh'],metric:'feed',unit:'kWh',name:'Ins Netz',tip:'Ohne Vergütung lohnt sich nur der selbst genutzte Teil. Auch hohe Erzeugung kann fast vollständig ins Netz fließen.'},
 {key:'shift',before:0,labels:['Mittags','Abends'],metric:'direct',unit:'kWh',name:'Direkt genutzt',tip:'Eine Verschiebung verändert den Zeitpunkt, aber nicht die verbrauchten kWh. Ein Speicher kann die Lücke abends nur bis zu seiner Lade- und Leistungsgrenze schließen.'},
 {key:'spread',before:0,labels:['Süd','Ost / West'],metric:'solar',unit:'kWh',name:'Vor Kabel',tip:'Unterschiedliche Richtungen verschieben die Erzeugung. Gute Deckung am Morgen und Abend kann trotz niedrigerer Mittagsspitze den Netzbezug senken.'},
 {key:'shadow',before:0,labels:['Ohne Schatten','Mit Schatten'],metric:'solar',unit:'kWh',name:'Vor Kabel',tip:'Verlust am Modul und Mehrbezug sind verschieden. Trifft der Schatten überwiegend einen Überschuss, muss kaum mehr Strom zugekauft werden.'},
 {key:'exportLimit',before:800,labels:['800 W erlaubt','0 W erlaubt'],metric:'clipped',unit:'kWh',name:'Abgeregelt',tip:'Sind Last und Ladebedarf gedeckt, wird der Rest bei Nulleinspeisung abgeregelt. Das ist im Modell kein Gerätedefekt.'},
 {key:'night',before:0,labels:['Wie bisher','+100 W nachts'],metric:'out',unit:'kWh',name:'Aus Akku',tip:'Die zusätzliche Last braucht jede Nacht 0,9 kWh. Ob die Ladung bis morgens reicht, hängt auch vom Vortag ab.'},
 {key:'reserve',before:10,labels:['10 % Reserve','20 % Reserve'],metric:'empty',unit:'h',name:'An der Reserve',tip:'Eine größere Reserve verringert die nutzbare Menge. Ohne Akku wirkt diese Einstellung nicht.'},
 {key:'standby',before:0,labels:['0 W','13 W'],metric:'idle',unit:'kWh',name:'Zusatzlast',tip:'Die 13 W sind eine Testannahme. Strom für den Leerlauf kann aus Überschüssen oder aus dem Netz stammen.'}
 ][i]}))
export function experiment(p,catalog,i){
 const item=examples[i],base=defaultLab(catalog)
 if(!item)throw Error('Beispiel nicht vorhanden.')
 const patch={...item.changes,...(i===7?{profile:'ops2018'}:{})}
 const after=normalize({...p,name:'Beispiel '+(i+1),origin:'Test',spent:0,
   home:base.home,profile:'own',readings:undefined,addHome:false,
   night:0,demand:base.demand,loadScale:100,standby:0,shift:0,incident:'none',
   ...(i===2?{panels:p.panels.map(x=>({...x,angle:0}))}:{}),...patch},catalog)
 const before=normalize({...after,[item.key]:item.before},catalog)
 const runs=x=>compare(x,catalog).runs.map(r=>r.error?{error:r.error}:{...r.year,empty:r.empty})
 return {item,i,before,after,first:runs(before),next:runs(after)}
}
