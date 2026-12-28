// Anker SOLIX Solarbank Max AE111, user guide §§6.3, 8.1
// https://support.ankersolix.com/s/articlemanual?pn=AE111
// Germany, fixed connection by a professional. One series string per
// tracker. The game models power limits, not electrical suitability.
export const solarbankMax={
 id:'sbmax',name:'Anker SOLIX Solarbank Max (AE111)',short:'Solarbank Max',brand:'Anker SOLIX',
 sku:'10121',euro:1919,price:0,size:[.670,.356,.350],kg:76.5,kwh:7,
 strings:true,ports:3,mppt:3,minPanels:8,maxPanels:20,
 watts:4600,pvWatts:10000,inputWatts:5000,dcCharge:3500,dcDischarge:3500
}
// AE111 and A17E2, datasheet p. 2, AC-Backup-Ausgangsparameter.
// Rated active output of the separate socket, not 3.68 kVA or surge power.
// https://bilder.obi.de/ded7b4b8-a6af-49ef-bd7d-739ec4dd6143/document.pdf#page=2
// https://b2b.offgridtec.com/media/product_attachements/Anker_SOLIX_Solarbank-Max-AC_7000_Datenblatt.pdf#page=2
export const maxBackupW=3500
export const maxArray=n=>Number.isInteger(n)&&n>=solarbankMax.minPanels&&n<=solarbankMax.maxPanels
// Two even strings for eight modules, three balanced strings from nine.
// The socket order can be chosen independently by the route planner.
export const maxStrings=n=>n===8?2:3
export function maxPorts(cables){
 if(!Array.isArray(cables)||!maxArray(cables.length))return false
 const n=cables.length,k=maxStrings(n),ports=[...new Set(cables)]
 return ports.length===k&&ports.every(v=>Number.isInteger(v)&&v>=1&&v<=solarbankMax.ports)&&
  cables.every((v,i)=>v===ports[Math.floor(i*k/n)])
}
export function maxBatteryPower(packs){
 return {dcCharge:Math.min(10000,3500*(1+packs)),dcDischarge:packs?5000:3500}
}
export const maxPlacement='Auf dem Boden oder auf einem geeigneten Sockel aufstellen'
export const maxWarning='Nur Simulation · Nur in Reihe, keine Y-Adapter · 1 String / MPPT · ≤ 5 kW / MPPT · 30–550 V · Imax 18 A · Uoc ≤ 600 V · Isc ≤ 25 A · Festanschluss durch Fachbetrieb'
