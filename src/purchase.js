// The site contract is a frozen game estimate. Unlock coins never pay invoices.
import {mod,device,num,supports,bankLimit,groupedPV} from './rules.js'
import {validBankGroups} from './retrofit-towers.js'
import {tally} from './assembly.js'
import {preparation,ballast} from './construction.js'
import {MOUNTS} from './mounts.js'
import {stringMap} from './wiring.js'
import {maxPorts} from './solarbank-max-spec.js'
import {collectorCuts} from './pv-collector.js'
import {meterFor,meterOptions,meterKey,resetMeter} from './smart-meter.js'
const unit={flex:95,ulica:89,joly:99,aiko:119,hms:139,hms4:229,solix:949,eco:769,hiX:1199,hiAC:999}
export const acOrderMetres=v=>Math.max(1,Math.ceil(v*2)/2)
export function deviceCents(id){
 const d=device(id)
 if(d?.micros)return d.micros.reduce((sum,key)=>sum+deviceCents(key),0)
 return Math.round((d?.euro??unit[id])*100)
}
// One positive/negative pair per occupied group of two or three modules.
// The keys are not interchangeable. A three-way branch is a separate item.
export function branchNeeds(id,cables){
 const result={2:0,3:0}
 if(!bankLimit(id)||!Array.isArray(cables))return result
 const loads=[0,0,0,0]
 for(const port of cables)if(Number.isInteger(port)&&port>=1&&port<=4)loads[port-1]++
 for(const n of loads)if(n>=2&&n<=bankLimit(id)/4)result[n]++
 return result
}

// Keep both installed and set-aside pairs. Historical paid installations
// predate the separate line items. Infer only their peak need by size.
export function branchStock(g){
 const stock={2:0,3:0},r=g?.receipt
 if(!r)return stock
 function add(items){
  for(const item of items??[]){
   if((item?.branch===2||item?.branch===3)&&Number.isInteger(item.qty)&&item.qty>0)
    stock[item.branch]+=item.qty
  }
 }
 function legacy(id,cables){
  const need=branchNeeds(id,cables)
  for(const size of [2,3])stock[size]=Math.max(stock[size],need[size])
 }
 add(r.items)
 if(!r.branchVersion&&!r.rig&&bankLimit(r.model)){
  const n=r.items?.reduce((s,x)=>x.group===0?s+x.qty:s,0)??0
  if(groupedPV({count:n},r.model)){
   const ports=r.lengths?.mppt??g.cables?.slice(0,n)
   legacy(r.model,ports?.length===n&&validBankGroups(ports,r.model)?ports:stringMap(n,r.model).map(i=>i+1))
  }
 }
 for(const order of g.retrofit?.history??[]){
  if(order.branchVersion)add(order.parts)
  else if(order.bankGroups)legacy(order.dev,order.cablesAfter)
 }
 return stock
}
// Game estimates per pair, in cents. These are not live shop quotes.
const branchPrice={2:990,3:1490}
export const branchName=branch=>'Y-Stecker '+branch+'→1 · Paar'
export function branchPurchase(g,id,cablesAfter){
 const needs=branchNeeds(id,cablesAfter),stock=branchStock(g)
 const items=[]
 for(const branch of [2,3]){
  const qty=needs[branch]-stock[branch]
  if(qty<=0)continue
  const cents=branchPrice[branch]
  items.push({group:3,branch,label:branchName(branch),qty,price:cents/100,
   measure:'',cents:qty*cents,estimated:true})
 }
 return items
}
// A reviewed expansion already includes these totals. Read its committed
// rows, not today's prices or the stock after a later installation.
export function branchSummary(id,offer){
 if(offer?.kind!=='panel'||!offer.bankGroups||offer.branchVersion!==1||!Array.isArray(offer.parts))return []
 const needs=branchNeeds(id,offer.cablesAfter),rows=[]
 for(const branch of [2,3]){
  if(!needs[branch])continue
  const part=offer.parts.find(x=>x?.branch===branch)
  const qty=part?.qty??0,cents=part?.price??0
  if(!Number.isInteger(qty)||qty<0||qty>needs[branch]||!Number.isSafeInteger(cents)||cents<0)continue
  rows.push({branch,qty,cents,reused:needs[branch]-qty})
 }
 return rows
}
// Mini Power snapshot in research/spielhaus-20261225/preise.json. The wall
// kit has no confirmed retail price, so its comparable price is marked below.
const pricing='2026-12-25-ac1'
export const mc4PairCents=279
const kits={'55103':29.90,'55102':29.90,'55100':49.90,'LV-B094':42}
const neut=[
 [10,3490,'51201'],[15,4990,'51202'],[25,6490,'51204'],
 [40,10490,'51205'],[50,13990,'51206'],[70,18990,'51207'],
 [80,20490,'51208'],[100,23990,'51200'],[200,46990,'51203']
].map(([metres,cents,sku])=>({metres,cents,sku}))

// Each module (or balanced string) needs one unbroken cut per colour.
// Check every split of up to twelve paths across whole red/black roll pairs.
export function cablePlan(cuts){
 if(!cuts.length||cuts.length>12||cuts.some(n=>!Number.isFinite(n)||n<=0))return null
 const best=[{cents:0,rolls:[],groups:[]}]
 const metres=[0],stock=[]
 for(let mask=1;mask<(1<<cuts.length);mask++){
  // Every split has exactly one roll containing the highest numbered
  // cut. Price each subset once and reuse it while combining the rolls.
  const i=31-Math.clz32(mask),last=1<<i
  metres[mask]=metres[mask^last]+cuts[i]
  stock[mask]=neut.find(r=>metres[mask]<=r.metres+1e-9)
  for(let group=mask;group>=last;group=(group-1)&mask){
   const rest=best[mask^group]
   if(!rest)continue
   const roll=stock[group]
   if(!roll)continue
   const cents=rest.cents+roll.cents
   if(!best[mask]||best[mask].cents>cents)best[mask]={cents,rolls:[...rest.rolls,roll],groups:[...rest.groups,group]}
  }
 }
 return best[(1<<cuts.length)-1]??null
}
export const euros=n=>num(n,2)+' €'
export const steps=['Module','Montagesystem','Technik','Leitungen']
export function quote(p,id,lengths){
 const d=device(id)
 if(!supports(p,d)||!lengths?.complete||!Array.isArray(lengths.dc)||lengths.dc.length!==p.count
   ||![...lengths.dc].every(x=>Number.isFinite(x)&&x>0)||!Number.isFinite(lengths.net)||lengths.net<0)return null
 const grouped=groupedPV(p,id)
 const mppt=grouped?(lengths.mppt??stringMap(p.count,id).map(i=>i+1)):id==='sbmax'?lengths.mppt:null
 if(id==='sbmax'&&mppt!=null&&(mppt.length!==p.count||!maxPorts(mppt)))return null
 if(grouped&&(!Array.isArray(mppt)||mppt.length!==p.count||!validBankGroups(mppt,id)))return null
 const items=[],add=(group,label,qty,price,measure='',meta={})=>{
  if(qty>0)items.push({group,label,qty,price,measure,cents:Math.round(qty*price*100),...meta})
 }
 const qty={}
 for(const a of p.layout)qty[a.model]=(qty[a.model]||0)+1
 for(const [model,n] of Object.entries(qty))add(0,mod(model).name+' '+mod(model).wp+' Wp',n,unit[model])
 const t=tally(p),kit=MOUNTS[p.id==='park'?'garden':p.id]
 const racks=p.id==='balcony'?p.count-(qty.flex||0):p.count
 if(p.id!=='fence'&&racks){
  const label=p.id==='wall'?kit.name+' · im Spiel geschätzt':'KSENG '+kit.sku+' · Set'
  add(1,label,racks,kits[kit.sku],'',{sku:kit.sku})
 }
 add(1,'Halteband',t.strap,1.25,'',{estimated:true})
 if(p.id==='balcony'&&racks){
  add(1,'J-Haken',2*racks,0)
  add(1,'Kurzschiene',2*racks,0)
  if(p.tilt!==90)t.brace=2*racks
 }
 for(const [k,name] of [['mid','Mittelklemme'],['end','Endklemme'],['bolt','Rahmenschraube'],['anchor','Wandanker'],['brace','Teleskoparm']])add(1,name,t[k],0)
 if(p.id==='pitch'||ballast(p)){
  const counts={},done=new Set()
  for(let i=0;i<p.count;i++){
   if(done.has(i))continue
   const prep={step:0},job={plan:p,prep,pick:i}
   const first=preparation(job)
   for(const j of first.slots)done.add(j)
   for(;prep.step<first.total;prep.step++){
    const q=preparation(job).q
    const k=q.splice?'splice':q.kind
    counts[k]=(counts[k]||0)+1
   }
  }
  for(const [k,name] of [['hooks','Dachhaken'],['rails','Schienenprofil'],['joints','Schienenbefestigung'],['splice','Profilverbinder'],['leads','Leitungsclipsatz'],['stands','Ballastträger']])add(1,name,counts[k],0)
  add(1,'Ballastplatte',counts.stones,5,'',{estimated:true})
 }
 if(d.acOnly){
  const inv='hms4'
  add(2,device(inv).name,1,unit[inv])
 }
 if(d.micros){
  for(const key of new Set(d.micros)){
   const micro=device(key),qty=d.micros.filter(k=>k===key).length
   add(2,micro.name,qty,deviceCents(key)/100,'',{dev:key,...(micro.sku?{sku:micro.sku}:{})})
  }
 }else if(d.map0){
  const inv=device(d.inverterId)
  add(2,inv.name,1,inv.euro,'',{dev:inv.id,sku:inv.sku})
  if(d.s1Modules)add(2,d.batteryName,1,d.batteryEuro,'',{dev:d.labBattery,sku:d.batterySku,battery:true})
 }else if(d.id==='sbmax'){
  add(2,d.name,1,d.euro,'',{dev:d.id,sku:d.sku})
 }else if(d.strings&&d.brand!=='Huawei'){
  add(2,'Hoymiles '+d.short,1,d.euro-(d.kwh?1799:0))
  if(d.kwh)add(2,'Speicher · 10 kWh (Simulation)',1,1799)
 }else add(2,d.name,1,deviceCents(id)/100,'',d.sku?{sku:d.sku}:{})
 const meterId=p.meterId??meterOptions(id)[0]
 if(meterId!=null&&!meterKey(id,meterId))return null
 const meter=meterFor(id,meterId)
 if(meter)add(2,meter,1,0,'',{meter:true})
 const shared=grouped?collectorCuts(lengths,mppt):null
 if(lengths.junctions&&!shared)return null
 const map=d.strings?stringMap(p.count,id):null
 const cuts=shared?shared.cuts:Array(map?map.at(-1)+1:p.count).fill(0)
 if(!shared)lengths.dc.forEach((v,i)=>{cuts[map?map[i]:i]+=v})
 const plan=cablePlan(cuts)
 if(!plan)return null
 for(const roll of neut){
  const count=plan.rolls.filter(r=>r===roll).length
  add(3,'NEUT 6 mm² · Rot/Schwarz 2 × '+roll.metres+' m',count,roll.cents/100,'',{sku:roll.sku,metres:roll.metres})
 }
 add(3,'Stäubli MC4-EVO 2 · Paar',(cuts.length+(shared?.extra.length||0))*2,mc4PairCents/100,'',{sku:'31002'})
 if(grouped)items.push(...branchPurchase(null,id,mppt))
 add(3,'AC-Leitung zum Haus · 1 €/m',acOrderMetres(lengths.net),1,'m')
 const cents=items.reduce((s,x)=>s+x.cents,0),start=Number(p.budget??50000)*100
 if(!Number.isSafeInteger(cents)||cents<=0||!Number.isSafeInteger(start)||start<0)return null
 return {meterLan:false,...(meter?{meterId}:{}),items,cents,start,left:start-cents,model:id,
  ...(bankLimit(id)?{branchVersion:1}:{}),lengths:{...lengths,dc:[...lengths.dc],...(mppt?{mppt:[...mppt]}:{})},pricing,cuts,checked:false}
}
// Only unpaid offers are repriced when restoring a save. A changed offer
// requires a fresh check and a paid receipt always keeps its original total.
function currentMeter(q,id){
 if(q?.meterLan||q?.meterId!=null&&!meterKey(id,q.meterId))return false
 const meter=meterFor(id,q?.meterId),rows=Array.isArray(q?.items)?q.items.filter(x=>x?.meter):[]
 if(meter&&!q?.meterId)return false
 return meter?rows.length===1&&rows[0].group===2&&rows[0].label===meter&&rows[0].qty===1&&rows[0].cents===0&&rows[0].price===0:!rows.length
}
export function chooseMeter(g,key){
 const model=g.dev||g.plan.design?.dev
 if(g.receipt||!['layout','place','device','order'].includes(g.phase)||!meterKey(model,key))return false
 if(g.phase==='order'){
  if(!g.offer||model!==g.offer.model)return false
  const updated=quote({...g.plan,meterId:key},model,g.offer.lengths)
  if(!updated||updated.cents!==g.offer.cents||updated.left!==g.offer.left)return false
  g.offer=updated
 }
 g.plan.meterId=key
 g.plan.meterLan=false
 return true
}
function currentBranches(g){
 const q=g.offer
 if(g.dev==='sbmax'){
  const {design,count}=g.plan,ports=q?.lengths?.mppt
  return maxPorts(g.cables)&&g.cables.length===count&&
   (!design||design.dev===g.dev&&design.cables?.length===count&&g.cables.every((v,i)=>v===design.cables[i]))&&
   (!ports||maxPorts(ports)&&ports.length===count&&ports.every((v,i)=>v===g.cables[i]))
 }
 if(!groupedPV(g.plan,g.dev))return true
 const ports=q?.lengths?.mppt
 if(q?.branchVersion!==1||!Array.isArray(ports)||ports.length!==g.plan.count||!validBankGroups(ports,g.dev))return false
 if(Array.isArray(g.cables)&&ports.some((port,i)=>port!==g.cables[i]))return false
 const expected=branchPurchase(null,g.dev,ports),rows=q.items.filter(x=>x.branch)
 return rows.length===expected.length&&expected.every((item,i)=>Object.entries(item).every(([k,v])=>rows[i][k]===v))
}
export function restoreOffer(g){
 // A pending per-module quote cannot be turned into shared cuts from
 // lengths alone. Keep the design and remeasure its actual 3D routes.
 if(g.phase==='order'&&g.planning&&!g.receipt&&(
    g.dev==='sbmax'&&!currentBranches(g)||
    g.plan.design?.cables&&groupedPV(g.plan,g.dev)&&g.offer?.lengths?.entryVersion!==2)){
  g.offer=null;g.phase='wire'
  return 'remeasure'
 }
 const oldZen=g.dev==='zen'&&g.offer?.items?.some(x=>x.group===2&&!x.meter&&x.cents!==deviceCents('zen'))
 if(g.phase!=='order'||g.receipt)return
 resetMeter(g.plan,g.dev)
 if(!oldZen&&g.offer?.pricing===pricing&&currentMeter(g.offer,g.dev)&&
    g.offer.meterId===(g.plan.meterId??meterOptions(g.dev)[0])&&!g.offer.rig&&currentBranches(g))return
 const lengths=g.offer?.lengths
 g.offer=quote(g.plan,g.dev,groupedPV(g.plan,g.dev)&&g.cables?{...lengths,mppt:g.cables}:lengths)
 if(!g.offer)g.phase='wire'
}
export function pay(g){
 const q=g.offer
 if(g.phase!=='order'||!g.planning||!q?.checked||g.receipt||q.model!==g.dev||q.pricing!==pricing||
    !currentMeter(q,g.dev)||q.rig||!currentBranches(g))return false
 const fresh=quote(g.plan,g.dev,q.lengths)
 if(!fresh||fresh.meterId!==q.meterId||fresh.cents!==q.cents||fresh.start!==q.start||fresh.left<0)return false
 return {...fresh,checked:true}
}
export function partsList(q,group){
 const rows=q.items.filter(x=>x.group===group).map(x=>{
  const qty=num(x.qty,x.qty%1?1:0)+(x.measure?' '+x.measure:' ×')
  const unit=x.branch?' (+ und −) · Paar à '+euros(x.price)+' · geschätzt':
   x.sku&&x.qty>1?' à '+euros(x.price):x.estimated?' · geschätzt':''
  const amount=x.meter?(q.model==='sbmax'?'0 € im Spiel':'inklusive'):x.group===1&&x.cents===0?'im Set':euros(x.cents/100)
  return '<div><span>'+qty+' '+x.label+unit+'</span><b>'+amount+'</b></div>'
 })
 if(group===3&&q.lengths?.junctions?.length){
  const count=q.lengths.junctions.length
  rows.push('<small>'+count+' × Y direkt am Modulfeld · '+q.cuts.length+' Leitungspaare zum Gerät. Im Spiel je 1 m Modulanschluss enthalten. Zusätzliche Längen sind im Zuschnitt enthalten.</small>')
 }else if(group===3&&q.cuts)rows.push('<small>H1Z2Z2-K · '+num(q.cuts.reduce((s,n)=>s+n,0),2)+' m DC-Weg · 2 Steckerpaare je Weg</small><small>Werkzeug im Spiel · Kabelschere, Abisolier- und Crimpzange, Prüfstift</small>')
 return '<div class="order-lines">'+rows.join('')+'</div>'
}
