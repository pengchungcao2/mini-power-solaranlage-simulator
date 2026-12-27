// Hardware for the comparison scene. Resolved scenarios provide all choices.
// Never infer a real pack count from a hand-edited kWh field.
import {workshop} from './lab-hardware-geometry.js'
import {batteryModel, batteryWidth, inverterModel} from './lab-hardware-models.js'
import {hmsIds,hmsLayout} from './hms-terminals.js'
import {hmsHarness} from './mc4.js'

const kitExpansion={
 sb2pro:'bp2700', sb3pro:'bp2700', sb4pro:'bp5000', sbmax:'bp7000', sbmaxac:'bp7000',
 sf1600acplus:'ab2000x', sf2400acplus:'ab3000l', sf2400pro:'ab3000l',
 sf800pro:'ab2000x', sf800pro2:'ab2000l', hb4020x:'hb4020s', hb4020ac:'hb4020s',
 jupitercplus:'jupitercplusext', venusa:'venusaext'
}
// A hub is a separate head on top of the *included* storage modules.
// The first battery is part of the starter kit, not an extra.
const headPacks={
 sf800:'ab2000x', sf2400ac:'ab3000x', hyper2000:'ab2000x', hallhyper2000:'ab2000', venusd:'venusdext',
 pvhub1200:'ab1000', pvhub1200ab2000:'ab2000', pvhub2000ab1000:'ab1000',
 pvhub2000:'ab2000', pvhub2000s:'ab2000s', bosg25pro:'bosg51pro', ths102:'tbhs51'
}
const count=n=>Number.isSafeInteger(n)&&n>0?Math.min(16,n):0
function columns(v){
 const device=v.b||v.selected||{id:'custom',name:'Speicher'}
 const id=device.id,main=[],aux=[]
 const make=(key,packs=[])=>({key,packs,spec:key===id?device:{id:key}})
 if((v.installed||v.fleet)&&v.plant){
  const q=v.plant
  // The installation journal, unlike a catalogue bundle, assigns each
  // exact module to its own inverter. Keep that order even for identical heads.
  if(q.towers?.length){
   for(const {key,packs} of q.towers)main.push(make(key,[...packs]))
  }else{
   main.push(make(q.primary,q.pack?Array(count(q.n)).fill(q.pack):[]))
   if(q.secondary)main.push(make(q.secondary))
  }
  return {main,aux}
 }
 if(v.units&&v.fleet){
  // Mixed fleets keep every independent head. Only assign real add-on modules.
  const expansion=[]
  for(const [key,n] of Object.entries(v.units)){
   for(let j=0;j<count(n);j++){
    if(/^bp\d+$/.test(key))expansion.push(key)
    else (v.aux&&key==='streamacpro'?aux:main).push(make(key))
   }
  }
  expansion.forEach((pack,j)=>main[j%main.length]?.packs.push(pack))
  if(main.length)return {main,aux}
 }
 const first=make(id)
 main.push(first)
 // The material list includes starter batteries. An expansion count alone
 // covers only the additional modules, never those shipped with the head.
 if(v.expansion?.id&&!v.units&&!v.fleet&&!v.extra&&count(v.expansion.count)){
  if(headPacks[id])first.packs.push(...Array(count(v.expansion.included)||(id==='pvhub2000s'?2:1)).fill(headPacks[id]))
  first.packs.push(...Array(count(v.expansion.count)).fill(v.expansion.id))
  return {main,aux}
 }
 if(v.units&&!v.fleet&&!v.extra){
  // A standalone controller has no cells of its own. Its material list
  // contains only the attached modules. A HiOne / AXE list counts the
  // first block too. STREAM 5000 extensions stack beneath the head.
  for(const [key,n] of Object.entries(v.units)){
   for(let j=key===id?1:0;j<count(n);j++){
    first.packs.push(key)
   }
  }
  return {main,aux}
 }
 const qty=count(Number(/^(\d+)\s*[×x]/i.exec(v.kit?.label||'')?.[1]))
 if(device.virtual&&device.componentId){
  first.packs=Array(count(device.modules)).fill(device.componentId)
 }else if(headPacks[id]){
  const pack=id==='hyper2000'&&/AB2000S/i.test(v.kit?.label)?'ab2000s':headPacks[id]
  const starter=id==='pvhub2000s'?2:1
  first.packs=Array(v.extra?starter:qty||starter).fill(pack)
 }else if(!v.extra&&id==='streamac5000'&&qty>1){
  for(let n=1;n<qty;n++)main.push(make(id))
 }else if(!v.extra&&id==='axe50l'&&qty>1){
  first.packs=Array(qty-1).fill(id)
 }else if(!v.extra&&kitExpansion[id]&&v.kit?.kwh>device.nominal){
  first.packs=Array(qty||1).fill(kitExpansion[id])
 }
 if(v.extra&&v.host&&!device.virtual&&v.selected?.id){
  first.packs.push(v.selected.id)
 }
 return {main,aux}
}

function bank(parts,role,make){
 if(!parts.length)return null
 const shop=make(role),counts={}
 const widths=parts.map(({key,packs})=>batteryWidth(key,packs))
 const gap=.085
 let left=-(widths.reduce((x,y)=>x+y,0)+gap*(parts.length-1))/2
 for(let n=0;n<parts.length;n++){
  const column=parts[n]
  // A standalone reference row can be supplied without a material list.
  // The head and starter pack are one kit, even in the equipment-only view.
  if(!column.packs.length&&['hallhyper2000','pvhub1200','pvhub2000'].includes(column.key))
   column.packs.push(headPacks[column.key])
  shop.offset(left+widths[n]/2,0,0,()=>batteryModel(shop,column))
  left+=widths[n]+gap
  for(const key of [column.key,...column.packs])counts[key]=(counts[key]||0)+1
 }
 const id=parts[0].key
 const caseCentred=parts.length===1&&['sb3pro','sb4pro','stream5000','streamultra','sxt500','sxt500pro','sf800pro2','sf2400pro'].includes(id)
 return shop.finish({id,units:counts,columns:parts.map(({key,packs})=>({key,packs}))},caseCentred)
}

const neutral=0x70d6ff,ready=0x47e9bc,idle=0x537283,missing=0xffac59
const ratio=(energy,cap)=>Number.isFinite(energy)&&cap>0?energy/cap:null

/** Bottom-centred, metres, +Y up, +Z to viewer. Geometry and maps belong
 * to this instance. Call dispose() before discarding a scenario. */
export function makeLabHardware(v={}){
 const shops={}
 const make=role=>shops[role]=workshop(role)
 const parts=(v.has??!!v.b)?columns(v):{main:[],aux:[]}
 const battery=bank(parts.main,'battery',make)
 const aux=bank(parts.aux,'aux',make)
 let inverter=null
 const builtIn=v.integrated??(v.b?.kind==='integrated'&&v.route!=='ac')
 if(v.i?.id&&!builtIn){
  const inv=make('inverter')
  const id=Object.keys(hmsIds).find(key=>hmsIds[key]===v.i.id)
  inverterModel(inv,id?{...v.i,omitLeads:true,inspection:true}:v.i)
  inverter=inv.finish({id:v.i.id,units:{[v.i.id]:1}},!!id)
  if(id){
   // Share the installation's flexible pairs and contact locations.
   // Ground the case, not the slightly lower end of a hanging connector.
   const {size,ports}=inverter.userData
   // The mounting lugs and radio antenna project beyond the nominal case.
   Object.assign(size,id==='hms'?{x:.261,y:.180,z:.0351}:{x:.331,y:.218,z:.0406})
   const layout=hmsLayout({id,ports:id==='hms'?2:4,innerTail:v.innerTail},size.x,size.y)
   const harness=hmsHarness(inverter,layout)
   harness.position.y=size.y/2
   // The workshop disposes its own materials on a lane change.
   harness.material=harness.material.clone()
   const tip=lead=>lead.tip.clone().add(harness.position).toArray()
   layout.dc.forEach((lead,n)=>{ports['pv'+n]=tip(lead)})
   ports.pv=ports.pv0
   ports.ac=tip(layout.ac)
   inverter.userData.leadAxes={ac:layout.ac.axis.toArray(),
    ...Object.fromEntries(layout.dc.map((lead,n)=>['pv'+n,lead.axis.toArray()]))}
   inverter.userData.mc4=true
  }
 }
 const cap=v.usable??v.cap,auxCap=v.aux?.usable??v.aux?.cap??0
 const mainCap=cap-auxCap
 function update(state={}){
  const t=state?.trace??state??{}
  const unpowered=state?.outage||t.short>0
  const charge=(t.charge||0)-(t.ain||0),out=(t.out||0)-(t.aout||0)
  const energy=Number.isFinite(t.stored)?t.stored:t.soc-(t.secondary||0)
  const status=(into,from)=>unpowered?missing:into>.01?ready:from>.01?neutral:idle
  const displayed=Number.isFinite(state.displaySOC)&&!auxCap?state.displaySOC/100:ratio(energy,mainCap)
  shops.battery?.update(status(charge,out),displayed)
  shops.aux?.update(status(t.ain,t.aout),ratio(t.secondary,auxCap))
  shops.inverter?.update(unpowered?missing:t.ac>.01||t.w>.01?ready:idle)
 }
 function dispose(){
  for(const shop of Object.values(shops))shop.dispose()
 }
 return {battery,inverter,aux,update,dispose}
}

