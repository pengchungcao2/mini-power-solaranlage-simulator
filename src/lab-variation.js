// Sparse differences, relative to the installed house. A changed tariff,
// weather file or meter profile must always reach all copies together.
export const factors={
 azimuth:['Ausrichtung ab Süd','°'], tilt:['Modulneigung','°'],metres:['Leitung je Strang','m'],
 limit:['AC-Grenze','W'],reserve:['Reserve','%'],standby:['Standby','W'],
 shadow:['Schatten im Zeitfenster','%'],night:['Zusatzlast 22–7 Uhr','W'],
 shift:['Geräte später / früher','min'],loadScale:['Geräteleistung','%']
}
export const studyLimits={
 azimuth:[-180,180],tilt:[0,90],metres:[0,1000],limit:[1,500000],reserve:[0,100],standby:[0,300],
 shadow:[0,100],night:[0,5000],shift:[-720,720],loadScale:[0,500]
}
function overrides(rows,src,max,extract,indices){
 if(!Array.isArray(rows)||!Array.isArray(src))return []
 const byId=new Map()
 for(const a of rows){
  if(!a||!Number.isInteger(a.index)||a.index<0||a.index>=max)continue
  const index=indices?indices.get(a.index):a.index
  const target=src[index]
  if(!target)continue
  const item=extract(a,target)
  // Duplicate rows may contain different edits. Last valid value wins per field.
  if(item&&Object.keys(item).length)byId.set(index,{index,...byId.get(index),...item})
 }
 return [...byId.values()].sort((a,b)=>a.index-b.index)
}
export function normalizeStudy(a,p,limits=studyLimits,homeIndices){
 if(!a||typeof a!=='object')return {}
 const study={}
 for(const k of Object.keys(factors)){
  const [lo,hi]=limits[k],v=a[k]
  if(Number.isFinite(v)&&v>=lo&&v<=hi)study[k]=k==='shift'?Math.round(v):v
 }
 const valid=(v,lo,hi)=>Number.isFinite(v)&&v>=lo&&v<=hi
 const panels=overrides(a.panels,p.panels,48,t=>({
   ...(valid(t.wp,1,1500)?{wp:t.wp}:{}),...(valid(t.shade,0,1)?{shade:t.shade}:{}),
   ...(valid(t.angle,-180,180)?{angle:t.angle}:{})
 }))
 const home=overrides(a.home,p.home,60,(t,b)=>{
  if(typeof b.type!=='string'||t.type!==b.type)return
  const power=valid(t.w,1,22000),mode=['off','plan','on'].includes(t.mode)
  if(!mode&&!power)return
  return {type:b.type,...(mode?{mode:t.mode}:{}),...(power?{w:t.w}:{})}
 },homeIndices)
 if(panels.length)study.panels=panels
 if(home.length)study.home=home
 return Object.keys(study).length?{study}:{}
}
export function projectFor(p,r){
 // A replay can outlive the editor that created it. Isolate unchanged rows too.
 const q=structuredClone(p)
 const {study}=normalizeStudy(r?.study,p)
 if(!study)return q
 const {panels=[],home=[],...changes}=study
 Object.assign(q,changes)
 // Older snapshots need their original mounting angles to recover the house.
 if(!p.spatial&&p.panels?.some(a=>a?.surface)){
  const {site,origin,azimuth,tilt,spread,panels,scenery}=p.spatialBase||p
  Object.defineProperty(q,'spatialBase',{value:structuredClone({site,origin,azimuth,tilt,spread,panels,scenery})})
 }
 for(const {index,...patch} of panels){
  const b=p.panels[index],c={...q.panels[index],...patch}
  if(c.wp!==b.wp)c.model=''
  if(b.surface&&c.angle!==b.angle)c.surface={...c.surface,yaw:b.surface.yaw+c.angle-b.angle}
  q.panels[index]=c
 }
 for(const {index,mode,w} of home){
  const b={...q.home[index]}
  if(mode)Object.assign(b,{manual:mode!=='plan',on:mode!=='off'})
  if(w!=null)b.w=w
  q.home[index]=b
 }
 return q
}
export function copyThree(rigs){
 const a=rigs[0]
 return [structuredClone(a),{...structuredClone(a),price:0},{...structuredClone(a),price:0},...rigs.slice(3).map(v=>structuredClone(v))]
}
export function removeLoad(p,index){
 if(!Number.isInteger(index)||index<0||index>=p.home.length)return
 p.home.splice(index,1)
 p.backup.loads=p.backup.loads.filter(i=>i!==index).map(i=>i>index?i-1:i)
 for(const r of p.rigs)if(r.study?.home){
  const rows=Array.isArray(r.study.home)?r.study.home:[]
  const home=rows.filter(a=>Number.isInteger(a?.index)&&a.index!==index).map(a=>({...a,index:a.index>index?a.index-1:a.index}))
  const {study}=normalizeStudy({...r.study,home},p)
  if(study)r.study=study
  else delete r.study
 }
}
