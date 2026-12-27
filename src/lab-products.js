import {resolveScenario} from './lab-fleet.js'
import pages from './lab-shop.json' with {type:'json'}
import c,{commercialStorage,lockedStorage,storageHint} from './lab-home-catalog.js'
import {detailsOf} from './lab-offers.js'
import {newRig} from './lab-project.js'
import {generate,trial} from './lab-energy.js'
import {stations} from './lab-backup.js'

export const groupNames=['Alle Bereiche','Komplettsets','Speicher','Wechselrichter','Solarmodule','Powerstations','Zähler & Steuerung','Befestigung','Kabel & Stecker','Weiteres']
const group=(m,t)=>m.count?1:m.station?5:m.unit?4:m.bat?2:m.inv?3:m.control||/zähler|Sensor|Energiemanagement|Stromwandler|Smart Meter|Smart Plug|Dongle/i.test(t)?6:/Halterung|Montag|Dachhaken/i.test(t)?7:/kabel|steckverb|anschlussleitung|mc4/i.test(t)?8:9
const indexById=items=>new Map(items.map(item=>[item.id,item]))
const batteries=indexById(c.batteries),inverters=indexById(c.inverters),power=indexById(stations),controls=indexById(c.controls)
export const fold=x=>x.toLowerCase().normalize('NFD').replace(/ß/g,'ss').replace(/[^a-z0-9]/g,'')
const standardBrand=v=>({ankersolix:'Anker',marstekvenus:'Marstek',solaxpower:'SolaX',solax:'SolaX',tigoenergy:'Tigo',felicityess:'Felicity',staubil:'Stäubli'})[fold(v)]||v
function brandsOf(vendor,inv,bat,label){
 const sources=[vendor,inv?.brand,bat?.brand].filter(Boolean).map(standardBrand)
 for(const [id,re] of [['Aiko Solar',/\baiko/i],['Jolywood',/\bjolywood/i],['Ulica Solar',/\bulica/i],['RENEPV',/\brenepv/i],['Anker',/\banker\b|\bsolix\b/i],['Hoymiles',/\bhoymiles/i],['EcoFlow',/\becoflow/i],['Zendure',/\bzendure/i],['München Solar',/münchen solar/i]])if(re.test(label))sources.push(id)
 return [...new Set(sources)]
}
let cache
export function products(){
 if(cache)return cache
 cache=new Map()
 for(const [name,brand,type,handle,vs] of pages)for(const [id,sku,variant,price,m] of vs){
  if(commercialStorage(m.bat))continue
  const inv=inverters.get(m.inv),bat=batteries.get(m.bat),station=power.get(m.station),controller=controls.get(m.control)
  const url='https://miniminipower.com/products/'+handle+'?variant='+id
  const brands=brandsOf(brand,inv,bat,name+' '+variant)
  const search=fold([name,sku,variant,...brands,inv?.name,bat?.name,type,...Object.keys(m.units||{}).map(id=>batteries.get(id)?.name)].join(' '))
  cache.set(id,{id,sku,variant,brand,type,name,price,m,inv,bat,station,controller,url,handle,search,brands,group:group(m,name+' '+type)})
 }
 return cache
}
export const pageCount=pages.filter(page=>page[4].some(row=>!commercialStorage(row[4].bat))).length
export function matching({find='',section=0,stock=false,brand=''}) {
 const words=find.trim().split(/\s+/).map(fold).filter(Boolean)
 const grouped=new Map(),article=fold(find)
 const exact=[]
 for(const item of products().values()){
  if(section&&item.group!==section||brand&&!item.brands.includes(brand)||stock&&item.price==null)continue
  if(article&&(article===item.id||article===fold(item.sku)))exact.push(item)
  else if(!words.every(w=>item.search.includes(w)))continue
  if(!grouped.has(item.handle))grouped.set(item.handle,[])
  grouped.get(item.handle).push(item)
 }
 if(exact.length){
  const wanted=new Set(exact)
  return [...grouped.values()].map(g=>g.filter(x=>wanted.has(x))).filter(g=>g.length)
 }
 return [...grouped.values()]
}
// Preserve complete retail bundles. A standalone archived device needs
// the same receipt here as in the direct, live and search pickers.
export function lockedOffer({m,bat}){
 return lockedStorage(m.bat)&&!m.count&&!m.multi&&!m.inv&&!(m.kwh>bat.nominal)
}
export function equipmentFor(item,p){
 const {m,inv,bat}=item
 if(commercialStorage(m.bat)||lockedOffer(item))return null
 const a=p.rigs[0]
 if(!inv&&!bat&&!m.wp||m.multi&&!m.units||m.control&&!inv)return null
 // An AC battery inverter is never a PV inverter. Keep the project's PV unit
 // for the AC system. Do not silently add an expansion to the bare controller.
 if(inv?.kind==='battery'&&!bat)return null
 const v=inv&&inv.kind!=='battery'?inv.id:a.inv
 if(m.withoutHub){
  // Price refers to the loose modules only. The rig uses a documented
  // controller with the same module count, never another starter battery.
  const pair=m.hostExamples.find(d=>a.bat===d.host)||m.hostExamples.find(d=>!lockedStorage(d.host))
  if(!pair)return null
  return {...newRig(v,pair.host),kit:pair.kit}
 }
 const b=bat?.id||(!inv&&m.unit?a.bat:'')
 const r=m.unit?{...a,price:null}:newRig(v,b)
 if(m.multi)r.group=item.id
 if(bat){
  if(bat.kind==='expansion'){
   const {host,choices}=detailsOf(r,c)
   if(lockedStorage(host?.id)){
    r.host=choices.find(x=>!lockedStorage(x.id))?.id
    if(!r.host)return null
   }
  }
  r.kit=m.kit||''
  if(bat.kind!=='expansion'&&m.kwh&&Math.abs(m.kwh-(bat.nominal||0))>.00001&&!r.kit)r.capacity=m.kwh
  if(m.units&&!m.multi)r.offerVariant=item.id
  if(bat.id==='hione8bg3'&&m.kwh&&m.kwh%8===0){
   const units=m.kwh/8
   r.capacity=units*bat.usable
   r.charge=units*bat.dcCharge
   r.discharge=units*bat.dcDischarge
  }
 }
 return r
}
export function caseFor(item,p){
 const {m}=item,rig=equipmentFor(item,p)
 if(!rig)return null
 const panels=m.wp?Array.from({length:m.count||p.panels.length},(_,i)=>({...p.panels[i],angle:p.panels[i]?.angle||0,shade:p.panels[i]?.shade||0,wp:m.wp})):p.panels
 const same=panels.length===p.panels.length
 const n=same?Math.min(p.strings,panels.length):Math.min(4,panels.length)
 const plan={...p,panels,strings:n,voltage:same?p.voltage:38*panels.length/n,limit:Math.min(p.limit,m.limit||Infinity),rigs:[rig]}
 const resolved=resolveScenario(plan,rig,c)
 return {plan,rig,resolved}
}
export function adopt(item,p){
 if(!item)return
 if(item.inv?.id==='sf2400acinv'&&!item.bat){
  const inv=p.rigs[0].inv==='sf2400acinv'?'hms8002wb':p.rigs[0].inv
  return {...p,name:'SolarFlow 2400 AC + AB3000X',origin:'Test',rigs:[newRig(inv),newRig(inv,'sf2400ac')]}
 }
 const e=caseFor(item,p)
 if(!e)return
 const {plan,rig,resolved}=e
 const alt=rig.bat?newRig(rig.inv):newRig(rig.inv,'sb3pro')
 const name=(item.m.withoutHub?'Rechenbeispiel mit PVHub · ':'')+(item.sku?'Art. '+item.sku+' · ':'')+(resolved.fleet?resolved.label:item.name)
 return {...plan,name,origin:'Test',rigs:[rig,alt]}
}
export function evaluateProducts(p){
 const sky=new Map()
 return p.picks.map(id=>{
  const item=products().get(id)
  if(!item)return null
  const example=caseFor(item,p)
  if(!example||example.resolved.errors.length)return {item,why:lockedOffer(item)?storageHint(item.m.bat):example?.resolved.errors.join(' ')}
  const {plan,resolved}=example
  const key=[item.m.wp,item.m.count].join('/')
  if(!sky.has(key))sky.set(key,generate(plan))
  const weather=sky.get(key)
  const run=trial(plan,resolved,weather)
  return {item,plan,run,drop:weather.largestDrop}
 }).filter(Boolean)
}

// Keep at most one year's weather and only scalar results per distinct rig.
// A shared score never implies a shared price, stock status or product ID.
export async function screenShelf(p,items,tick,alive){
 const optics=x=>[x.m.wp,x.m.count].join('/')
 const queue=items.map((entry,j)=>({entry,j,key:optics(entry)})).sort((a,b)=>a.key.localeCompare(b.key))
 const rows=Array(items.length),known=new Map()
 let previous,sky,start=performance.now(),done=0
 for(const {entry:x,j,key} of queue){
  if(!alive())return null
  let value
  const test=caseFor(x,p)
  if(!test)value={state:'info',why:lockedOffer(x)?storageHint(x.m.bat):x.station?'Notstromtest':x.inv?.kind==='battery'?'Akku und PV ergänzen':'Datenvergleich'}
  else{
   const {plan,rig,resolved}=test
   if(resolved.errors.length)value={state:'check',why:resolved.errors.join(' ')}
   else{
    // Appearance metadata must not force another year of energy calculations.
    const {offerVariant,...calculation}=rig
    const token=JSON.stringify([key,calculation,plan.limit])
    value=known.get(token)
    if(!value){
     if(previous!==key){previous=key;sky=generate(plan)}
     const r=trial(plan,resolved,sky)
     const caution=resolved.voltage?.caution
     const quality=[x.m.withoutHub?'Beispiel mit '+resolved.b.name:x.m.listedBat?'Liefermodell '+x.bat.name:'',resolved.fleet?'Verbundmodell':'','PV · '+resolved.direct.mode,resolved.has?'Akku · '+resolved.cycle.mode:'',resolved.aux?'AC · '+resolved.aux.cycle.mode:''].filter(Boolean).join(' · ')
     value={state:caution?'check':'ok',why:caution||quality,quality,kwh:resolved.cap,wp:plan.panels.reduce((s,z)=>s+z.wp,0),direct:r.year.direct,out:r.year.out,
      total:r.year.euros,grid:r.year.grid,feed:r.year.feed,loss:r.year.loss,clipped:r.year.clipped,cover:r.autonomy*100,ac:resolved.ac,warning:sky.largestDrop>.05}
     known.set(token,value)
    }
   }
  }
  // Catalogue notes belong to an individual offer, never to the shared simulation cache.
  rows[j]=x.m.caution?{...value,item:x,state:value.state==='ok'?'check':value.state,why:[x.m.caution,value.why].filter(Boolean).join(' ')}:{...value,item:x}
  if(++done%5===0&&performance.now()-start>=38){
   tick(done)
   await new Promise(res=>setTimeout(res,4));start=performance.now()
  }
 }
 if(!alive())return null
 tick(done)
 return rows
}
export function batchCsv(rows){
 const cell=x=>{
  if(x==null)return ''
  if(typeof x==='number')return x.toFixed(5).replace('.',',')
  const s=String(x).replace(/[\t\r\n]/g,' ').replaceAll('"','""')
  return '"'+(/^[=+@-]/.test(s.trimStart())?"'":'')+s+'"'
 }
 const line=x=>x.map(cell).join(';')
 const head=['Artikel','Variante','Produkt','Ausführung','Preis_EUR','Bewertung','Hinweis','PV_Wp','AC_W','Speicher_kWh','Direkt_kWh','Akkuabgabe_kWh','Netz_kWh','Einspeisung_kWh','Akkuverlust_kWh','Abgeregelt_kWh','Autarkie_%','Vorteil_EUR_Jahr','Grundlage','Abfall_ueber_5_Prozent','Link']
 return '\ufeff'+[line(head),...rows.map(r=>{
  const x=r.item
  return line([x.sku,x.id,x.name,x.variant,x.price,r.state==='ok'?'Modellwert':r.state==='info'?'Nur Daten':'Prüfen',r.why,r.wp,r.ac,r.kwh,r.direct,r.out,r.grid,r.feed,r.loss,r.clipped,r.cover,r.total,r.quality,r.warning==null?null:r.warning?'Ja':'Nein',x.url])
 })].join('\r\n')
}
