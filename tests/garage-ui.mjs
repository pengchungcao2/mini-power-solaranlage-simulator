import test from 'node:test'
import assert from 'node:assert/strict'
import {normalizeEV} from '../src/ev-charge.js'
import {profileOptions} from '../src/lab-profiles.js'
import {changeGarage,garageView} from '../src/lab-garage.js'

const ledger={evAc:8,evPv:5,evGrid:3,evCost:1.05,evGain:7.2,evLoss:.8,evDrive:7.2,evUnmet:0,evMiss:0}
function fixture(settings={},data={}){
 const ev=normalizeEV({enabled:true,...settings}),e={...ledger,...data}
 return {p:{ev,profile:'own',home:[],rate:.35},day:0,result:{runs:[{rig:{ac:800},year:e,days:[{m:0,date:1,e}]}]}}
}

test('Car opt-in and changing phase respect an existing project, including its legacy wallbox',()=>{
 const s=fixture({enabled:false,capacity:51,limit:2100})
 s.p.home.push({type:'wallbox'})
 const p=structuredClone(s.p)
 assert.doesNotMatch(garageView(s),/ev\.km|ev\.limit|ev-results|ev\.mode/)
 const active=changeGarage(s.p,'enabled','true')
 assert.deepEqual(s.p,p)
 s.p.ev=active
 assert.match(garageView(s),/separate Wallbox/)
 assert.match(garageView(s),/data-k="ev.limit" required min="0" max="3680"/)
 s.p.ev=changeGarage(s.p,'phases','3')
 assert.deepEqual([s.p.ev.phases,s.p.ev.limit],[3,11000])
 assert.match(garageView(s),/data-k="ev.limit" required min="0" max="22000"/)
 s.p.ev=changeGarage(s.p,'limit',22000)
 s.p.ev=changeGarage(s.p,'phases','3')
 assert.equal(s.p.ev.limit,22000)
 s.p.ev=changeGarage(s.p,'phases','1')
 assert.equal(s.p.ev.limit,3680)
 s.p.ev=changeGarage(s.p,'enabled','false')
 assert.equal(s.p.ev.enabled,false)
 assert.equal(s.p.ev.capacity,51)
 assert.deepEqual(s.p.home,p.home)
})

test('The daily ledger displays AC, battery energy, driving energy, grid bill and genuinely unserved km independently',()=>{
 const s=fixture({},{evInitial:28,evEnd:28,evShort:0,evDepartures:1})
 let html=garageView(s)
 for(const x of ['8,00 kWh','5,00 kWh aus PV','7,20 kWh','0,80 kWh Verlust','40,0 km','1,05 €','3,00 kWh aus dem Netz','0,35 €/kWh'])assert.ok(html.includes(x),x)
 assert.doesNotMatch(html,/km fehlen|fehlten|ev\.cheap/)
 assert.match(html,/Ladeziel bei 1 von 1 Abfahrten erreicht/)
 s.result.runs.push(fixture({},{evDrive:3.6,evUnmet:3.6,evMiss:45}).result.runs[0],{error:true})
 s.result.runs[0].days[0].e.evMiss=2
 s.result.runs[0].days[0].e.evEnd=27
 html=garageView(s)
 assert.match(html,/Akku 28,00 → 27,00 kWh/)
 assert.match(html,/20,0 km fehlen/)
 assert.match(html,/fehlten 2,00 kWh zum Ladeziel/)
 assert.match(html,/Keine Ladebilanz/)
 assert.doesNotMatch(html,/NaN|undefined|250,0 km fehlen/)
 s.result.runs=[{error:true}]
 assert.doesNotMatch(garageView(s),/data-k="day"|data-k="month"/)
})

test('Price window, late return, imported metering and model warnings adapt to settings',()=>{
 const s=fixture({mode:'cheap',leave:1320,back:360},{evCost:.69})
 const edit=(key,value)=>{s.p.ev=changeGarage(s.p,key,value)}
 let html=garageView(s)
 assert.match(html,/0,23 €\/kWh/)
 assert.match(html,/0,69 €/)
 assert.match(html,/data-k="ev.cheapFrom"[^>]+22:00/)
 assert.doesNotMatch(html,/24 Stunden/)
 edit('back',1321);edit('cheapTo',1320);edit('cheapRate',.1967)
 html=garageView(s)
 assert.match(html,/24 Stunden/)
 assert.match(html,/ganztägig/)
 assert.match(html,/0,1967 €\/kWh/)
 edit('mode','solar')
 assert.match(garageView(s),/Reines Überschussladen/)
 edit('limit',1000)
 assert.match(garageView(s),/Laden pausiert/)
 edit('km',700)
 assert.match(garageView(s),/Tagesstrecke braucht mehr Energie/)
 s.p.profile=profileOptions[1][0]
 assert.match(garageView(s),/Zählerprofil/)
 s.p.profile='import';s.p.readings=Array(35040).fill(1)
 assert.match(garageView(s),/Zählerprofil/)
})
