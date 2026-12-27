// Only the household comparison excludes these three commercial cabinets.
// Keep the full catalogue, supporting assets and industrial park intact.
import all from './lab-catalog.json' with {type:'json'}
import sets from './lab-sets.json' with {type:'json'}
import advanced from './lab-advanced.json' with {type:'json'}
import {collection,hall,labUnlocked} from './lab-unlocks.js'

const industrial=new Set(['luna1071s11','luna1612s11','luna2152s10'])
const variants=new Set([...industrial].flatMap(id=>(sets[id]||[]).map(k=>k.variant)))
export const commercialStorage=id=>industrial.has(id)
export const commercialVariant=id=>variants.has(id)
export const commercialTitle=name=>all.batteries.some(b=>industrial.has(b.id)&&name.startsWith(b.name))
const home={...all,batteries:all.batteries.filter(b=>!commercialStorage(b.id))}
const catalog={...home}
const groups=['batteries','inverters']
const passes=new Map(groups.flatMap(group=>advanced[group].map(x=>[x.id,x.hall?hall:collection])))
for(const b of home.batteries)if(b.hall)passes.set(b.id,hall)
passes.set('streamacpro',collection)
export const passForModel=id=>passes.get(id)
const access=new Set()
// Only the local game profile grants access. Project imports, the shop
// inventory, and existing regular models never confer a workshop pass.
export function syncLabAccess(profile){
 access.clear()
 for(const pass of [collection,hall])if(labUnlocked(profile,pass.id))access.add(pass)
 for(const group of groups){
  const rows=advanced[group].filter(x=>access.has(passForModel(x.id)))
  catalog[group]=rows.length?[...rows,...home[group]]:home[group]
 }
}
// Archived models stay resolvable in old studies and complete retail
// kits. Only a fresh selection requires the corresponding receipt.
export const lockedStorage=(id,current)=>id!==current&&passes.has(id)&&!access.has(passes.get(id))
export const storageHint=id=>'Werkstatt → '+passes.get(id).name
export default catalog
