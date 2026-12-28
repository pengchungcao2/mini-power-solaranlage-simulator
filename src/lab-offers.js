import bundles from './lab-sets.json' with {type:'json'}
import {expansionOf} from './lab-expansion.js'
import {maxBatteryPower} from './solarbank-max-spec.js'
import shelf from './lab-shop.json' with {type:'json'}
const map=new Map(),packs=new Map()
for(const [,,,,vs] of shelf)for(const [id,,,,m] of vs){
 if(m.multi&&m.units)map.set(id,m)
 else if(m.bat&&m.units&&!m.withoutHub)packs.set(id,m)
}
export function groupOffer(id,bat){
 const m=map.get(id)
 return m&&m.bat===bat?m:null
}
// A single battery stack and two independent inverters can have identical
// kWh. Restore the parts list only from a matching local shop variant.
export function materialOffer(r,c){
 const m=packs.get(r.offerVariant)
 if(!m||r.group||r.host||r.bat!==m.bat||(r.kit||'')!==(m.kit||''))return null
 // For an AC battery inverter the rig selects the separate PV inverter.
 if(m.inv&&m.inv!==r.inv&&c.inverters.find(x=>x.id===m.inv)?.kind!=='battery')return null
 const b=c.batteries.find(x=>x.id===m.bat)
 if(!b||!(m.kwh>0))return null
 let kwh=0
 for(const [key,n] of Object.entries(m.units)){
  const module=c.batteries.find(x=>x.id===key)
  if(!(module?.nominal>0)||!Number.isInteger(n)||n<1)return null
  kwh+=module.nominal*n
 }
 if(Math.abs(kwh-m.kwh)>.00001)return null
 const expected=m.bat==='hione8bg3'?m.units.hione8bg3*b.usable:
  !m.kit&&Math.abs(m.kwh-b.nominal)>.00001?m.kwh:0
 return Number.isFinite(r.capacity)&&Math.abs(expected-r.capacity)<.00001?m:null
}

// Selected, documented pairs only. Numbers added are complete base packs,
// including any cell already included with a controller.
const bases={
 // BP1600 (A17C13Z1-85), including a single module beneath either main unit.
 // https://www.ankersolix.com/de/products/a17c53z1-85sr (FAQ on Solarbank 3)
 // https://support.ankersolix.com/s/articlemanual?pn=AE103 (Solarbank 4, step 2)
 bp1600:['sb2pro','sb2ac','sb2plus','sb3pro','sb4pro'],
 bp2700:['sb3pro','sb2pro','sb2ac','sb2plus','sb4pro'],
 bp5000:['sb4pro','sb3pro','sb2pro','sb2ac','sb2plus'],
 bp7000:['sbmax','sbmaxac'],stream5000ext:['stream5000','streamac5000'],
 hb4020s:['hb4020x','hb4020ac'],ab2000x:['sf800pro','sf1600acplus','sf800','hyper2000'],
 ab2000l:['sf800pro2'],ab3000x:['sf2400ac'],ab3000l:['sf2400pro','sf2400acplus'],
 sxtb500:['sxt500','sxt500pro'],jupitercplusext:['jupitercplus']
}
export const kitsFor=id=>Object.hasOwn(bundles,id)?bundles[id]:[]
export function detailsOf(r,catalog){
 const selected=catalog.batteries.find(x=>x.id===r.bat)
 const extra=selected?.kind==='expansion'
 const choices=extra?(bases[r.bat]||selected.hosts||[]).map(id=>catalog.batteries.find(x=>x.id===id)).filter(Boolean):[]
 let host=choices.find(x=>x.id===r.host)||choices[0]
 if(extra&&!host){
  const sys=catalog.systems?.find(m=>m.componentId===selected.id)
  if(sys)host=sys.x3G4Specs&&/^x3(?:hyb|ult)/.test(r.inv)?{...sys,...sys.x3G4Specs,name:'SolaX T-HS15.3 · Referenzsystem'}:sys
 }
 const b=host||selected
 const options=kitsFor(r.bat)
 const expansion=r.pack&&expansionOf(r,catalog)
 if(expansion){
  const {combo,total:nominal}=expansion
  const useful=combo.usable??(b.usable===b.nominal?nominal:null)
  return {selected,extra,choices,host,b,kit:null,options,nominal,capacity:useful||nominal,combo,useful,expansion}
 }
 const kit=options.find(q=>q.variant===r.kit)||options[0]
 // Resolve the actual parts BEFORE applying power limits. The detailed
 // editor supplies the kit alone, the shop can also supply a PV bundle.
 const offer=r.pack?null:r.offerVariant?materialOffer(r,catalog):
  r.kit?materialOffer({...r,offerVariant:r.kit},catalog):null
 const u=offer?.units
 const max=b?.id==='sbmax'||b?.id==='sbmaxac'
 const stack=max&&u?.[b.id]===1&&Object.keys(u).length===2&&u.bp7000>=1&&u.bp7000<=5
 const count=stack?u.bp7000:host&&selected?.id==='bp7000'?1:0
 const combo=b?.id==='sbmax'&&count?maxBatteryPower(count):selected?.hostSpecs?.[host?.id]||{}
 const basesKwh=stack?offer.kwh:kit?.kwh||b?.nominal
 const nominal=host?.virtual?host.nominal:host?combo.nominal||Math.round((b.nominal+selected.nominal)*1e5)/1e5:basesKwh
 const useful=host?.virtual?host.usable:host?combo.usable||(b.usable&&selected.usable?b.usable+selected.usable:null):kit?.usable||(basesKwh===b?.nominal?b?.usable:null)
 const capacity=useful||nominal
 return {selected,extra,choices,host,b,kit,options,nominal,capacity,combo,useful,offer}
}
