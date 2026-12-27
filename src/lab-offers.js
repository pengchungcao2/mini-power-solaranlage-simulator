import bundles from './lab-sets.json' with {type:'json'}
import {expansionOf} from './lab-expansion.js'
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
 const combo=selected?.hostSpecs?.[host?.id]||{}
 const basesKwh=kit?.kwh||b?.nominal
 const nominal=host?.virtual?host.nominal:host?combo.nominal||Math.round((b.nominal+selected.nominal)*1e5)/1e5:basesKwh
 const useful=host?.virtual?host.usable:host?combo.usable||(b.usable&&selected.usable?b.usable+selected.usable:null):kit?.usable||(basesKwh===b?.nominal?b?.usable:null)
 const capacity=useful||nominal
 return {selected,extra,choices,host,b,kit,options,nominal,capacity,combo,useful}
}
