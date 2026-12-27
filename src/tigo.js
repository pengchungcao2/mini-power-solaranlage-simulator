// HIT-10/12/15/20L-G3: four independent trackers, one series string
// per tracker. Keep the grouping identical to wiring.stringMap().
import {retrofitSurface} from './retrofit-surfaces.js'
export const hitSeries=dev=>/^hit(10|12|15|20)b?$/.test(dev)
const modules={joly:33.50,aiko:34.50,ulica:33.22} // front-side STC Vmp
function group(g,i){
 const n=g.built?.length||0
 if(!hitSeries(g.dev)||n<5||n>40||!Number.isInteger(i)||i<0||i>=n)return null
 const k=Math.ceil(n/10),s=Math.floor(i*k/n)
 const first=Math.ceil(s*n/k),end=Math.ceil((s+1)*n/k)
 const all=[],p=g.plan
 let mixed=false,plane,voltage=0
 for(let j=first;j<end;j++){
  const a=p.layout?.[j]||{},model=g.built[j].model??a.model??p.model
  const area=a.site&&a.site!==p.id?retrofitSurface(p,a.site):p
  const here=[area?.tilt,(a.yaw||0)%360,model].join('/')
  if(!Object.hasOwn(modules,model))return null
  voltage+=modules[model]
  if(plane&&plane!==here)mixed=true
  plane=here
  all.push(j)
 }
 return voltage>=150&&voltage<=900?{mixed,all}:null
}
export function tigoIndices(g,i){
 const s=group(g,i)
 if(!s||g.built[i].tigo)return []
 return (s.mixed?s.all:[i]).filter(j=>!g.built[j].tigo)
}
export function tigoReason(g,i){
 if(/^huawei/.test(g.dev))return 'Für diesen Huawei-Wechselrichter ist die Tigo-Kompatibilität im Spiel nicht bestätigt.'
 if(!hitSeries(g.dev))return 'Im Spiel nur für HIT-Stränge. Am Mikrowechselrichter mit eigenem MPPT je Modul entfallen Verluste durch schwächere Module in Reihe. Am Y-Stecker teilen sich parallele Module einen MPPT.'
 if(!group(g,i))return 'Nur für HIT-Stränge mit geprüften starren Modulmodellen und 150–900 V im Modell.'
 return g.built[i].tigo?'An diesem Modul ist bereits ein TS4-A-O montiert.':''
}
export function tigoLayoutOK(g){
 return g.built.every((a,i)=>{
  if(!a.tigo)return true
  const s=group(g,i)
  return !!s&&(!s.mixed||s.all.every(j=>g.built[j].tigo))
 })
}
