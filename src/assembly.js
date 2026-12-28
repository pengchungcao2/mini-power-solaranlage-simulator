import {mod} from './rules.js'
import {plane,ensure,rails} from './layout.js'
import {hardware,wallAnchors,wallBraces,balconyBases} from './hardware.js'

// Each extension was installed against the hooks that were already there.
// Recreate the batches from the append-only orders, without adding save fields.
export function installationPlan(g,order){
 const p=g.plan,history=g.retrofit?.history??[]
 if(!order&&!history.some(o=>o.kind==='panel'))return p
 const layout=p.layout.slice()
 function mark(first,end){
  for(let i=first;i<end;i++)if((layout[i].site??p.id)==='pitch')
   layout[i]={...layout[i],roofBatch:first}
 }
 let end=p.count
 for(let j=history.length-1;j>=0;j--){
  const o=history[j]
  if(o.kind!=='panel')continue
  const first=end-(o.slots?.length??o.qty??1)
  mark(first,end)
  end=first
 }
 if(order){
  for(const {model,u,v,yaw,site} of order.slots??[order])
   layout.push({model,u,v,yaw,site:site??order.site??p.id})
  mark(p.count,layout.length)
 }
 return {...p,count:layout.length,layout}
}
export function mounting(p,i,model){
 const panel=ensure(p)[i]
 const a=mod(model||panel.model),{w,h}=plane(p,a.id),n=rails(p,i)
 const site=p.id==='park'?'garden':p.id
 // Rail ends and clamps follow all neighbours. Hook positions only depend
 // on the row surveyed together, so extending either end never moves a foot.
 let rowIndex=0,rowCount=1
 const batchAt=j=>p.layout[j].roofBatch??0
 if(site==='pitch'){
  for(let j=n.left;j!=null&&batchAt(j)===batchAt(i);j=rails(p,j).left)rowIndex++
  rowCount+=rowIndex
  for(let j=n.right;j!=null&&batchAt(j)===batchAt(i);j=rails(p,j).right)rowCount++
 }
 const options={model:a.id,left:n.left!=null,right:n.right!=null,rowIndex,rowCount,includeShared:true,fasteners:false}
 // One pair of fishplates per new seam, carried by the newer segment.
 if(n.left!=null&&batchAt(n.left)<batchAt(i))options.spliceLeft=true
 if(n.right!=null&&batchAt(n.right)!==batchAt(i))options.spliceRight=batchAt(n.right)<batchAt(i)
 return {w,h,t:a.th,model:a.id,site,options,neighbours:n,args:[site,w,h,p.tilt,a.th,options]}
}
// Each shared clamp belongs to a physical seam. Only the later panel in the
// installation order offers the seam. The fully assembled scene renders it once.
export function clips(p,i,known=null,model=null){
 const m=mounting(p,i,model),parts=hardware(...m.args)
 return parts.filter(q=>{
  if(q.kind!=='mid')return true
  const j=q.side<0?m.neighbours.left:m.neighbours.right
  return j!=null&&(known?!!known[j]:q.side>0)
 })
}
export function batch(g,ph=g.phase){
 const p=g.plan,i=g.pick
 if(p.id==='balcony'&&!byBand(p)){
  if(ph==='fix')return clips(p,i,g.built,g.pickModel).filter(q=>q.hook)
  if(ph==='balconyBase'){
   const m=mounting(p,i,g.pickModel)
   return balconyBases(m.w,m.h,p.tilt,m.t,m.options)
  }
 }
 if(ph==='brace'||ph==='wallAnchor'){
  const a=mounting(p,i,g.pickModel)
  return (ph==='brace'?wallBraces:wallAnchors)(a.w,a.h,p.tilt,a.t)
 }
 return clips(p,i,g.built,g.pickModel)
}
export const kindName={end:'Endklemme',mid:'Mittelklemme',bolt:'Rahmenschraube',strap:'Halteband',anchor:'Wandanker',brace:'Teleskoparm'}
export const partName=q=>q.label||kindName[q.kind]
export const isFix=ph=>['fix','brace','wallAnchor','balconyBase'].includes(ph)
export const byBand=p=>p.id==='fence'||p.id==='balcony'&&p.model==='flex'
export const byBack=p=>p.id==='wall'||p.id==='balcony'&&!byBand(p)
// Old balcony saves mixed upper and lower fixings in the same four-item
// list. Keep any completed hooks, then do the lower fixings after hanging.
export function restoreBalconyFix(g){
 if(g.hookStage||g.phase!=='fix'||g.plan.id!=='balcony'||byBand(g.plan))return
 const old=clips(g.plan,g.pick,g.built,g.pickModel),hooks=old.filter(q=>q.hook)
 const index=i=>hooks.indexOf(old[i])
 g.fixed=(g.fixed||[]).map(index).filter(i=>i>=0)
 const bolt=index(g.bolt)
 g.bolt=bolt<0?null:bolt
 g.fitting=null
 if(g.fixed.length===hooks.length){g.phase='lift';g.fixed=[];g.bolt=null}
 g.hookStage=true
}
export function description(g){
 const s=g.plan.id
 if(g.phase==='wallAnchor')return ['Wandanker setzen','Wähle einen Schlitz im Wandschenkel. Der Bohrer greift nur in die Fassade.']
 if(g.phase==='brace')return ['Teleskoparme sichern','Die beiden Streben halten den gewählten Wandwinkel von '+(90-g.plan.tilt)+'°.']
 if(s==='pitch')return ['Rahmen klemmen','Endklemmen außen, Mittelklemmen zwischen zwei Rahmen. Verschraube die Klemmen mit der Schiene.']
 if(s==='wall')return ['Rahmen vormontieren','LV-B094 · Die beiden Klappträger sitzen an den rückseitigen Rahmenbohrungen.']
 if(byBand(g.plan))return ['Bänder schließen','Befestige das flexible Modul an den Langlöchern am Rand.']
 if(g.phase==='balconyBase')return g.plan.tilt===90?
  ['Endklemmen befestigen','Das Modul hängt am Handlauf. Sichere den Rahmen links und rechts an den Kurzschienen.']:
  ['Teleskoparme sichern','Das Modul hängt am Handlauf. Verbinde die beiden Teleskoparme mit den Kurzschienen am Geländer.']
 if(s==='balcony')return ['J-Haken vormontieren','Schraube zuerst beide J-Haken an die Rückseite des Modulrahmens. Danach kannst du das Modul am Handlauf einhängen.']
 return ['Rahmen verschrauben','Nutze die vier vorhandenen Montagelöcher am rückseitigen Rahmen.']
}
export function tally(p){
 const out={end:0,mid:0,bolt:0,strap:0,anchor:0,brace:0}
 for(let i=0;i<p.count;i++){
  for(let f of clips(p,i))out[f.kind]++
  if(p.id==='wall'){out.anchor+=4;out.brace+=2}
 }
 return out
}

export function runMembers(p,index){
 const a=ensure(p)
 let start=index,result=[]
 for(let j=rails(p,index).left;j!=null;j=rails(p,j).left)start=j
 for(let j=start;j!=null&&result.length<a.length;j=rails(p,j).right)result.push(j)
 return result
}
