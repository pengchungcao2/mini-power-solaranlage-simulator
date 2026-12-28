// Imported hardware is evidence of the commissioned topology. Do not infer a
// second inverter from kWh or from the name of a similarly sized retail kit.
const controls={dock:'Anker SOLIX Power Dock',gateway:'EcoFlow STREAM Gateway',cable:'STREAM Parallelkabel'}
export const installedIds={solix:'sb3pro',solix4:'sb4pro',sbmax:'sbmax',hiX:'hb4020x',hiAC:'hb4020ac',eco:'streamultra',eco5:'stream5000',zen:'sf800pro2',sxt500:'sxt500',sxt500pro:'sxt500pro',sf2400pro:'sf2400pro'}
const allowedPacks={solix:['bp2700','bp5000'],solix4:['bp2700','bp5000'],sbmax:['bp7000'],eco5:['stream5000'],hiX:['hb4020s'],hiAC:['hb4020s'],zen:['ab2000l'],eco:[],sxt500:['sxtb500'],sxt500pro:['sxtb500'],sf2400pro:['ab3000l']}
const bankType=id=>id==='solix'||id==='solix4'?'dock':id==='eco5'?'gateway':id==='eco'?'cable':null

// Keep the original /1 fields for tower one. Old files have no additional
// pack fields, so their second unit remains bare. Check limits per tower.
export function installedStacks(r){
 if(!r?.primary)return null
 const stacks=[]
 for(const [dev,pack,count=0] of [
  [r.primary,r.pack,r.count],[r.secondary,r.secondaryPack,r.secondaryCount],[r.tertiary,r.tertiaryPack,r.tertiaryCount]
 ]){
  if(dev==null){
   if(count!==0||pack!=null)return null
   continue
  }
  if(typeof dev!=='string'||!Object.hasOwn(allowedPacks,dev))return null
  const limit=pack==='hb4020s'?3:pack==='stream5000'?2:5
  if(!Number.isInteger(count)||count<0||count>limit||count&&!allowedPacks[dev].includes(pack))return null
  stacks.push({dev,pack:count?pack:null,count})
 }
 if(stacks.length===1)return stacks[0].count&&!r.hub?stacks:null
 if(!r.secondary||!r.hub||stacks.some(t=>bankType(t.dev)!==r.hub))return null
 if(stacks.length===3&&r.hub==='cable')return null
 return stacks
}
export function installedParts(spatial,dev,catalog){
 const r=spatial?.rig
 const stacks=installedStacks(r)
 if(!stacks||r.primary!==dev)return null
 const towers=stacks.map(({dev,pack,count})=>({
  key:installedIds[dev],packs:Array(count).fill(pack==='stream5000'?'stream5000ext':pack)
 }))
 const primary=towers[0].key,secondary=towers[1]?.key??null,tertiary=towers[2]?.key??null
 const pack=towers[0].packs[0]??null,units={}
 for(const {key} of towers)units[key]=(units[key]||0)+1
 for(const {packs} of towers)for(const id of packs)units[id]=(units[id]||0)+1
 let wh=0
 for(const [id,n] of Object.entries(units)){
  const b=catalog.batteries.find(b=>b.id===id)
  if(!(b?.nominal>0))return null
  wh+=Math.round(1000*b.nominal)*n
 }
 return {units,kwh:wh/1000,primary,secondary,tertiary,towers,pack,n:stacks[0].count,hub:controls[r.hub]||'',multi:!!secondary}
}
export function asBuilt(p,r,catalog){
 if(!r.installed||r.kit||r.group||r.host||r.offerVariant||r.route!=='auto')return null
 const plant=installedParts(p.spatial,p.dev,catalog)
 return plant&&plant.primary===r.bat&&Math.abs(plant.kwh-r.capacity)<.00001?plant:null
}
