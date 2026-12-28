import {ArrowRight,ArrowRightLeft,BatteryCharging,Boxes,Cable,ChartNoAxesColumn,ChevronLeft,ChevronRight,CircleCheck,Mail,Package,PackageOpen,PanelTop,ShieldCheck,Sun,Truck,X} from 'lucide'
import {device,mod,site,retrofitCapacity,bankLimit} from './rules.js'
import {sxtWarning,isSXT} from './bank-spec.js'
import {meterFor,meters,meterKey,meterOptions,meterMatch} from './smart-meter.js'
import {acStation} from './ac-connection.js'
import {branchNeeds,branchName,branchSummary} from './purchase.js'
import {threeWayWarning} from './lead-installation.js'
import {MOUNTS} from './mounts.js'
import {retrofitBudget,retrofitOptions,retrofitOrder,retrofitStep,retrofitParallel,retrofitTowers,startPanelPlan,panelQuote,swapQuote,beginSwapLocation,finishSwapLocation,tigoQuote,retrofitChoices} from './retrofit.js'
import {panelPlanner,editPanelPlan} from './retrofit-planner-ui.js'
import {upgradeFigures} from './economics-ui.js'
import {quoteActions,shopLinks} from './material-list.js'
import {acStorage} from './ac-retrofit.js'
import {surfaces} from './surfaces.js'
import {maxSiteMount,maxSiteWarning} from './retrofit-layout.js'
import {maxShelfPacks} from './max-stand.js'

const esc=x=>String(x).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[c])
const svg=([tag,attrs,children=[]])=>'<'+tag+' '+Object.entries(attrs).map(([k,v])=>k+'="'+v+'"').join(' ')+'>'+children.map(svg).join('')+'</'+tag+'>'
const icon=def=>svg(def).replace('<svg ','<svg aria-hidden="true" ')
const number=new Intl.NumberFormat('de-DE',{maximumFractionDigits:3})
const euros=new Intl.NumberFormat('de-DE',{style:'currency',currency:'EUR'})
const money=cents=>euros.format(cents/100)
const capacity=wh=>number.format(wh/1000)+' kWh'
const deviceName=id=>esc(device(id)?.name||'Wechselrichter')
const groups={panel:['Solarmodule',PanelTop],pack:['Zusatzakku',BatteryCharging],parallel:['Zweites Hauptgerät',Boxes],ac:['AC-Speicher ergänzen',BatteryCharging],swap:['Wechselrichter tauschen',ArrowRightLeft]}
const hubs={dock:'Power Dock',cable:'STREAM Parallelkabel',gateway:'STREAM Gateway'}
const towerNumber=o=>(o.tower??(o.kind==='parallel'?1:0))+1
const target=o=>'Gerät '+towerNumber(o)
const wp=n=>number.format(n)+' Wp'
const quantity=o=>o.qty??1
const moduleCount=n=>n+(n===1?' Modul':' Module')
const addedWp=o=>o.addedWp??o.wp
const gain=o=>o.kind==='panel'?'<b class="rt-gain">+'+wp(addedWp(o))+'</b>':''
const arrayAfter=o=>o.nextCount+' Module · '+wp(o.totalWp)
function pvSocket(s){
 const d=device(s.dev)
 if(d?.micros){
  const first=device(d.micros[0]).ports,i=s.port>first?1:0
  return {host:'Gerät '+(i+1)+' · '+device(d.micros[i]).short,port:s.port-(i?first:0)}
 }
 return {host:d?.acOnly?device('hms4').short:target(s),port:s.port}
}
const stringLabel=(ports,port)=>'Strang '+([...new Set(ports)].indexOf(port)+1)+' · Eingang '+port
function pvInput(o,s=o){
 if(o.bankGroups){
  const group=s.cable??s.port,n=o.cablesAfter?.filter(x=>x===group).length
  return 'MPPT-Gruppe '+group+(n>1?' · '+branchName(n):'')
 }
 if(o.cablesAfter)return stringLabel(o.cablesAfter,s.port)
 const {host,port}=pvSocket(s)
 return host+' · PV-Eingang '+port
}
const slots=o=>o.slots??[o]
const hasSlot=o=>slots(o).length===quantity(o)&&slots(o).every(s=>Number.isFinite(s.u)&&Number.isFinite(s.v))
const mountType=id=>MOUNTS[id==='park'?'garden':id].name
const mounts=(g,o)=>(o.mounts??quantity(o))+' × '+esc(mountType(o.model==='flex'?'fence':o.site??g.plan.id))
const cableRun=o=>number.format(o.metres)+' m Kabelweg'
const third=o=>o.kind==='parallel'&&towerNumber(o)===3
const packOnly=o=>o.kind==='pack'||o.kind==='ac'&&!!o.pack
const title=o=>third(o)?'Drittes Hauptgerät':groups[packOnly(o)?'pack':o.kind][0]
const limit={
 dock:'Power Dock · Im Spiel bis zu 3 Hauptgeräte. Anker nennt bis zu 4 mit passendem Dock.',
 gateway:'STREAM Gateway · Bis zu 3 Hauptgeräte pro Gateway.',
 cable:'STREAM Parallelkabel · 2 STREAM Ultra'
}
const freight=o=>o.ship==='pallet'?'Spedition':'Paketdienst'
const parts=o=>o.parts?.length?o.parts:[o]
const button=(key,label,cls='',attrs='')=>'<button type="button" class="rt-btn '+cls+'" data-do="retrofit:'+esc(key)+'" '+attrs+'>'+label+'</button>'
const primary=(key,label,attrs='')=>button(key,'<span>'+label+'</span>'+icon(ArrowRight),'rt-primary',attrs)
const box=(screen,inner,cls='')=>'<section class="rt-wrap '+cls+'" data-retrofit-screen="'+screen+'" lang="de">'+inner+'</section>'
const close=()=>button('close',icon(X),'rt-icon','aria-label="Schließen"')
const row=(label,value,cls='')=>'<div class="rt-row '+cls+'"><span>'+label+'</span><b>'+value+'</b></div>'
const attributes=o=>'data-kind="'+esc(o.kind)+'"'+(o.hub?' data-hub="'+esc(o.hub)+'"':'')+
 (o.kind==='ac'?' data-ac-storage="'+esc(o.acStorage)+'"':o.kind==='swap'?'':' data-tower="'+towerNumber(o)+'"')+
 (o.kind==='panel'?' data-model="'+esc(o.model)+'" data-wp="'+o.wp+'" data-port="'+(o.port??'')+'" data-slot="'+hasSlot(o)+
  '" data-qty="'+quantity(o)+'" data-added-wp="'+addedWp(o)+'" data-mounts="'+(o.mounts??quantity(o))+'"':'')
const canBuy=o=>o?.ok===true&&o.left>=0
const categories={
 panel:[PanelTop,'Module','Solarmodule platzieren'],
 optimizer:[Sun,'Tigo','Tigo-Optimierer nach Modulnummer auswählen'],
 storage:[BatteryCharging,'Speicher','Speicher oder Zusatzakkus auswählen'],
 hub:[Boxes,'Verbund','Hauptgerät mit Power Dock, Gateway oder Parallelkabel ergänzen']
}
function navigation(g){
 return '<div class="rt-nav" role="group" aria-label="Erweiterung auswählen">'+Object.entries(categories).map(([id,[symbol,label,hint]])=>
  button(id==='optimizer'?id:'category:'+id,icon(symbol)+label,'rt-qty',
   'aria-label="'+hint+'" title="'+hint+'"'+(id==='optimizer'?'':' aria-pressed="'+(g.retrofitCategory===id)+'"'))).join('')+'</div>'
}
function checkout(o,fallback){
 if(o.meterRequired)return '<div class="rt-footer"><small role="alert">Bitte zuerst einen passenden Zähler wählen.</small></div>'
 if(!canBuy(o))return '<div class="rt-footer">'+fallback+'</div>'
 return '<div class="rt-footer rt-actions" data-rt-total="'+o.cents+'">'+button('compareQuote',icon(ChartNoAxesColumn)+'Vergleichen','rt-check')+
  primary('buy:'+o.id,'Für '+money(o.cents)+' kaufen',attributes(o))+'</div>'
}

function panelGroup(g){
 const qty=g.retrofitPanelQty??1
 const choices=Array.from({length:8},(_,i)=>button('qty:'+(i+1),i+1,'rt-qty',
  'data-rt-qty="'+(i+1)+'" aria-label="'+moduleCount(i+1)+'" aria-pressed="'+(qty===i+1)+'"')).join('')
 return '<div class="rt-group"><div class="rt-label">'+icon(PanelTop)+'Neue Solarmodule</div>'+
  '<div class="rt-quantities" role="group" aria-label="Anzahl der neuen Solarmodule">'+choices+'</div>'+
  primary('plan',moduleCount(qty)+' platzieren','data-rt-plan data-qty="'+qty+'"')+'</div>'
}
function planView(g){
 return box('plan','<div class="rt-head">'+button('back',icon(ChevronLeft),'rt-icon','aria-label="Zur Auswahl"')+
  '<h2>Module platzieren</h2>'+close()+'</div><div class="rt-scroll">'+panelPlanner(g,{button,icon,esc})+
  '</div><div class="rt-footer">'+primary('estimate','Plan prüfen & Kosten berechnen')+'</div>','rt-panel rt-planner')
}
function offer(o,multiple){
 const available=canBuy(o)
 const destination=multiple&&o.kind==='pack'?'Für '+target(o)+' · ':''
 return button('offer:'+o.id,
  '<span><b>'+esc(o.name)+'</b><small>'+destination+capacity(o.wh)+' gesamt · '+freight(o)+'</small>'+
  (!available?'<small class="rt-error">'+esc(o.reason||'Budget reicht nicht.')+'</small>':'')+'</span>'+
  '<strong>'+money(o.cents)+'</strong>'+icon(ChevronRight),'rt-offer',attributes(o)+(available?'':' disabled'))
}
function towerGroup(t,options){
 const rows=options.filter(o=>o.kind==='pack'&&towerNumber(o)===t.tower+1)
 const packs=t.packs?t.packs+' × '+esc(t.pack==='stream5000'?'STREAM 5000':t.pack.toUpperCase()):'Ohne Zusatzakku'
 return '<div class="rt-group rt-tower" data-rt-tower="'+(t.tower+1)+'">'+
  row(target(t)+' · '+esc(device(t.dev).short),capacity(t.wh),'rt-label')+
  '<small>'+packs+(rows.length?'':' · Voll ausgebaut')+'</small>'+
  rows.map(o=>offer(o,true)).join('')+'</div>'
}
function oldMountAlert(g){
 const warning=maxSiteWarning(g)
 return warning?'<p class="rt-error" role="alert"><b>Alter Spielstand · Montage prüfen</b> <span>'+esc(warning)+'</span></p>':''
}
function shop(g,options){
 const budget=retrofitBudget(g),current=retrofitCapacity(g)
 const link=retrofitParallel(g),towers=link?retrofitTowers(g):[]
 const category=g.retrofitCategory,show=kind=>!category||category===kind
 const ac=acStorage(g.plan.acStorage,g.plan.acPacks)
 const summary=link?towers.length+' Hauptgeräte · '+capacity(current*1000)+' gesamt':deviceName(g.dev)+(ac?' + '+esc(ac.name):'')+(current?' · '+capacity(current*1000):'')
 const body=Object.entries(groups).map(([kind,[,symbol]])=>{
  if(!show(kind==='panel'?'panel':kind==='parallel'?'hub':'storage'))return ''
  const rows=options.filter(o=>o.kind===kind)
  if(!rows.length||link&&kind==='pack')return ''
  if(kind==='panel')return panelGroup(g)
  if(third(rows[0])&&g.plan.count<rows[0].connections)return '<div class="rt-group"><small>Für Gerät 3 brauchst du im Spiel mindestens 3 Solarmodule.</small></div>'
  const info=kind==='ac'?'Wechselrichter und PV-Leitungen bleiben erhalten.':
   kind==='swap'?'50 % Rücknahme sind abgezogen. Standort und Zusatzakkus wählst du im Angebot.':
   kind==='parallel'?(link?'Das vorhandene '+hubs[link.hub]+' wird weiterverwendet.':limit[rows[0].hub]):''
  return '<div class="rt-group"><div class="rt-label">'+icon(symbol)+title(rows[0])+(kind==='parallel'?' · optional':'')+'</div>'+
   (info?'<p>'+info+'</p>':'')+rows.map(o=>offer(o,false)).join('')+'</div>'
 }).join('')+(show('storage')&&link&&link.hub!=='cable'?towers.map(t=>towerGroup(t,options)).join(''):'')
 const empty=category==='hub'?(link?'Der Verbund ist bereits vollständig.':'Für dieses Gerät ist derzeit kein passender Verbund verfügbar.'):
  category==='storage'?'Für dieses System ist kein weiterer Speicher verfügbar.':'Für diese Anlage gibt es im Spiel keine weitere passende Erweiterung.'
 return box('shop','<div class="rt-head"><div><small>Mini Power · Spielshop</small><h2>Anlage erweitern</h2></div>'+close()+'</div>'+
  '<div class="rt-balance">'+row('Spielbudget',money(budget))+'<small>'+summary+'</small></div>'+
  navigation(g)+'<div class="rt-scroll">'+(link&&show('hub')?'<small class="rt-limit">'+limit[link.hub]+'</small>':'')+
  oldMountAlert(g)+(body||'<p>'+empty+'</p>')+shopLinks+'</div>','rt-panel')
}
function describe(o){
 if(o.kind==='ac')return 'Der AC-Speicher lädt mit überschüssigem Solarstrom aus dem Hausnetz. Die Module bleiben am bisherigen Wechselrichter angeschlossen.'
 if(o.kind==='panel')return 'Der Fachbetrieb montiert '+moduleCount(quantity(o))+' vom Typ '+esc(mod(o.model).model)+'. Das AC-Limit bleibt bei '+number.format(o.watts)+' W.'
 if(o.kind==='swap')return 'Nach der Lieferung gehst du zum Montageort. Dort tauschst du Gerät und Leitungen im Spiel. Der Fachbetrieb übernimmt Freischaltung, Smart Meter und Netzanschluss.'
 if(o.kind==='pack')return (o.quantity>1?'Die Zusatzakkus erweitern':'Der Zusatzakku erweitert')+' nur '+target(o)+' ('+esc(device(o.dev).short)+').'
 const info={
  dock:'Der Fachbetrieb verbindet die Solarbänke über das Power Dock. Geräteversion und Firmware müssen passen.',
  gateway:'Der Fachbetrieb bindet die Geräte einzeln über das STREAM Gateway ein. Zwischen den Hauptgeräten gibt es kein Direktkabel.',
  cable:'Die beiden STREAM Ultra werden über das passende Parallelkabel verbunden.'
 }
 return info[o.hub]+' Im Spiel liefern die Geräte zusammen bis zu '+number.format(o.watts)+' W ins Hausnetz.'
}
function items(g,o){
 const meter=o.meterId?meterFor(o.acStorage||o.dev,o.meterId,o.hub):o.kind==='swap'&&meterFor(o.dev)
 const lines=parts(o)
 const reused=branchSummary(g.dev,o).filter(p=>p.reused>0).map(p=>row(
  '<span data-rt-reused="'+p.reused+'">'+p.reused+' × <span>Y-Stecker</span> '+p.branch+'→1 · <span>Paar (+ und −)</span></span>'+
  '<small>Bestand</small>',money(0))).join('')
 return lines.map((p,i)=>{
  if(p.lead)return row(esc(p.name),money(p.price))
  if(p.branch)return row(esc(p.qty)+' × <span>Y-Stecker</span> '+esc(p.branch)+'→1 · <span>Paar (+ und −)</span>'+
   '<small>Paar à '+money(p.price/p.qty)+' · In der Kabelkiste · geschätzter Spielpreis</small>',money(p.price))
  if(o.quantity>1||o.extraPacks>1){
   const matches=lines.filter(x=>x.name===p.name&&x.price===p.price)
   if(matches[0]!==p)return ''
   if(matches.length>1)return row(matches.length+' × '+esc(p.name)+'<small>Je '+money(p.price)+' · ca. '+number.format(matches.length*p.kg)+' kg gesamt</small>',money(matches.length*p.price))
  }
  const detail=o.kind==='panel'&&(i===1?mounts(g,o):i===2&&o.metres?cableRun(o):'')
  return row((detail?'<strong '+(i===1?'data-rt-mounts':'data-rt-cable')+'>'+detail+'</strong><small>'+esc(p.name)+'</small>':esc(p.name))+
   '<small>'+(p.estimated?'ca. ':'')+number.format(p.kg)+' kg mit Verpackung</small>',money(p.price))
 }).join('')+reused+(meter?row(meter,o.acStorage==='sbmaxac'||o.dev==='sbmax'?'0 € im Spiel':'inklusive'):'')
}
function connections(o){
 if(o.cablesAfter){
  const counts=new Map()
  for(const port of o.cablesAfter)counts.set(port,(counts.get(port)??0)+1)
  if(o.bankGroups){
   const need=branchNeeds(o.dev,o.cablesAfter)
   const installed=[2,3].filter(n=>need[n]).map(n=>need[n]+' × '+branchName(n)).join(' · ')
   return [1,2,3,4].map(group=>row('MPPT-Gruppe '+group,moduleCount(counts.get(group)??0))).join('')+
    (installed?'<small data-rt-branches>Nach der Montage · '+installed+'</small>':'')+
    (need[3]?'<p class="branchWarning">'+threeWayWarning+'</p>':'')
  }
  return [...counts].map(([port,count])=>row(stringLabel(o.cablesAfter,port),moduleCount(count))).join('')
 }
 if(quantity(o)===1)return row('Anschluss',pvInput(o))
 const inputs=new Map()
 for(const s of slots(o)){
  const {host,port}=pvSocket(s)
  if(!inputs.has(host))inputs.set(host,[])
  inputs.get(host).push(port)
 }
 return [...inputs].map(([host,ports])=>row(host,(ports.length===1?'PV-Eingang ':'PV-Eingänge ')+ports.join(', '))).join('')
}
function panelReview(g,o){
 const siteId=o.site??g.retrofitPlan.site,available=canBuy(o)
 const title=esc(site(siteId).name)
 const quoted=o.cents>0&&o.parts?.length
 const met=o.metres??'',ports=o.freePorts,watts=o.freeWp
 const plan='<div class="rt-label" data-rt-quote data-site="'+esc(siteId)+'" data-qty="'+quantity(o)+
  (o.bankGroups?'" data-bank-groups="4" data-free-modules="'+(ports??''):'')+
  '" data-metres="'+met+'" data-cents="'+o.cents+'" data-free-ports="'+(ports??'')+'" data-free-wp="'+(watts??'')+
  '" data-total-wp="'+o.totalWp+'">'+icon(PanelTop)+title+gain(o)+'</div>'
 const capacity=Number.isFinite(watts)?row('Freie Leistung vorher',wp(watts)):
  Number.isFinite(ports)?row(o.bankGroups?'Freie Modulplätze vorher':'Freie PV-Eingänge vorher',String(ports)):''
 const after=available?(Number.isFinite(watts)?row('Danach frei',wp(watts-addedWp(o))):
  Number.isFinite(ports)?row('Danach frei',o.bankGroups?moduleCount(ports-quantity(o)):String(ports-quantity(o))):''):''
 const invoice=quoted?'<div class="rt-lines">'+items(g,o)+'</div>'+row('Lieferung',freight(o)):
  '<div class="rt-lines">'+esc(o.name)+'<small data-rt-mounts>'+mounts(g,o)+'</small></div>'
 const hardware='<div class="rt-equipment"><b>Wechselrichter</b><small>'+retrofitTowers(g).map(t=>esc(device(t.dev).acOnly?device('hms4').short:device(t.dev).short)).join(' + ')+'</small></div>'
 const payment=checkout(o,button('replan','Plan ändern'+icon(ChevronLeft),'rt-primary'))
 const reason=available?'':button('blocked','<span><small class="rt-error">'+esc(o.reason||'Bitte den Montageplan ändern.')+'</small></span>','rt-offer rt-blocked',attributes(o)+' disabled')
 return box('review','<div class="rt-head">'+button('back',icon(ChevronLeft),'rt-icon','aria-label="Zur Planung"')+
  '<h2>'+(available?'Bestellung prüfen':'Plan prüfen')+'</h2>'+close()+'</div><div class="rt-scroll">'+
  plan+reason+(available?upgradeFigures(g,o):'')+invoice+row('PV danach',arrayAfter(o))+hardware+
  (o.bankGroups?'<small>4 parallele MPPT-Gruppen · je bis zu '+bankLimit(o.dev)/4+' Module im Spiel. Keine Installationsanleitung.</small>':'')+
  (isSXT(o.dev)&&o.nextCount>4?'<p class="branchWarning">'+sxtWarning+'</p>':'')+capacity+after+
  (available?connections(o):'')+row('Spielbudget',money(retrofitBudget(g)))+
  (quoted?row('Gesamt',money(o.cents))+row('Restbudget',money(o.left)):'')+
  (available?'<p>'+describe(o)+'</p>'+quoteActions(g,o):'')+'</div>'+payment,'rt-panel rt-quote')
}
const metres=n=>number.format(n)+' m'
function swapSite(o){
 const changed=!!o.relocated,available=canBuy(o),a=o.anchor
 const route=o.lengths
 const totals=route&&Number.isFinite(route.total)?'<small>DC '+metres(route.pv)+' · AC '+metres(route.net)+' · gesamt '+metres(route.total)+'</small>':''
 return '<div class="rt-location" data-rt-location="'+esc(a?.face||'')+'" data-relocated="'+changed+'">'+
  row('Montageort',esc(o.label||'Standort prüfen'))+
  '<div class="rt-location-buttons">'+
   button('keepLocation','Bisheriger Standort','', 'aria-pressed="'+!changed+'"')+
   button('chooseLocation',changed?'Standort ändern':'Neu platzieren','', 'aria-pressed="'+changed+'"')+
  '</div>'+totals+(!available?'<small role="alert">'+esc(o.reason||'Anderen Standort wählen.')+'</small>':'')+'</div>'
}
function swapLeads(o){
 if(o.kind!=='swap'||!o.lengths)return ''
 const extra=[o.replacedDC?.length?o.replacedDC.length+' × DC':'',o.replacedAC?'AC '+metres(o.replacedAC):''].filter(Boolean).join(' · ')
 return row(extra?'Neue Leitungen<small>'+extra+'</small>':'Vorhandene Leitungen',money(o.wiringCents??0))
}
function batteries(g,o){
 const options=retrofitChoices(g,o)
 if(!options.length)return ''
 const single=packOnly(o)
 const heading=single?'Anzahl der Zusatzakkus':'Zusatzakkus mitbestellen'
 const chosen=single?options[0]:options.find(p=>p.id===o.extraPack)
 const qty=single?o.quantity??1:o.extraPacks
 const selected=chosen&&qty?'<small class="rt-pack-total" role="status">'+qty+' × '+esc(chosen.name)+' · '+capacity(o.wh)+' gesamt</small>':''
 return '<div class="rt-pack-picker" data-rt-packs><b>'+heading+'</b>'+options.map(p=>{
  const active=single?o.quantity??1:o.extraPack===p.id?o.extraPacks:0
  const start=single?1:0
  const counts=Array.from({length:p.max+1-start},(_,i)=>{
   const n=i+start
   return button('packs:'+p.id+':'+n,n,'rt-qty','aria-label="'+n+' × '+esc(p.name)+'" aria-pressed="'+(n===active)+'"')
  }).join('')
  return '<small>'+esc(p.name)+' · '+capacity(p.wh)+' · je '+money(p.price)+'</small>'+
   '<div class="rt-pack-count" role="group" aria-label="'+esc(p.name)+'">'+counts+'</div>'
 }).join('')+(selected||(options.length>1?'<small>Pro Gerät ist nur ein Akkutyp möglich.</small>':''))+'</div>'
}
function meterReview(o){
 if(!o.meterId&&!o.meterRequired)return ''
 const id=o.acStorage||o.dev,options=meterOptions(id,o.hub)
 const hint=o.hub==='dock'?'<small class="rt-error">EcoTracker IR ist mit dem Power Dock nicht kompatibel. Wähle Anker oder Shelly.</small>':''
 return '<details class="rt-pack-picker" data-rt-meter'+(o.meterRequired?' open':'')+'><summary>Smart Meter · '+
  (meters[o.meterId]||'Zähler wählen')+'</summary>'+hint+options.map(key=>{
   const note=meterMatch(id,key,o.hub).note
   return button('meter:'+key,meters[key],'rt-meter','aria-pressed="'+(o.meterId===key)+'"')+(note?'<small>'+esc(note)+'</small>':'')
  }).join('')+'</details>'
}
function mountReview(g,o){
 if(o.acStorage==='sbmaxac'&&o.acPacks)return row('Montageort','Bodensockel mit Stützrahmen')
 if(!o.installedAt)return ''
 const location=row('Montageort',esc(surfaces(g.plan)[o.installedAt.face].label))
 if(o.dev!=='sbmax')return location
 const mount=maxSiteMount(g,o)
 const support=mount.type==='wall'?'Wandsockel · bis 3 BP7000':
  mount.wallGap==null?'Bodensockel mit Stützrahmen':'Bodensockel mit Wandsicherung'
 const moved=mount.packs>maxShelfPacks&&mount.type==='floor'&&maxSiteMount(g).type==='wall'
 const leads=o.siteVersion===3&&o.lengths?row('Leitungswege','DC '+metres(o.lengths.pv)+' · AC '+metres(o.lengths.net))+
  '<small>'+(o.wiringCents?'Neue Leitungen · '+money(o.wiringCents):'Vorhandene Leitungen')+'</small>':''
 return location+'<small>'+support+'</small>'+(moved?'<p role="status">Für 4 oder 5 BP7000 wechselt die Anlage auf einen Bodensockel.</p>':'')+leads
}
function review(g,o){
 const swap=o.kind==='swap',available=canBuy(o)
 const trade=o.kind==='swap'?row('Rücknahme · 50 %<small>'+deviceName(o.from)+' · Kaufpreis '+money(o.original)+'</small>',money(-o.credit),'rt-credit'):''
 const fallback=swap&&o.left>=0?primary('chooseLocation','Anderen Standort wählen'):
  '<small class="rt-issue" role="alert">'+esc(o.reason||'Bitte Auswahl prüfen.')+'</small>'
 return box('review','<div class="rt-head">'+button('back',icon(ChevronLeft),'rt-icon','aria-label="Zur Auswahl"')+
  '<h2>Bestellung prüfen</h2>'+close()+'</div><div class="rt-scroll">'+
  '<div class="rt-label">'+icon(groups[o.kind][1])+(o.kind==='ac'?esc(o.name)+' · '+capacity(o.wh):title(o))+(o.kind==='pack'?' für '+target(o):'')+'</div>'+
  (swap?swapSite(o):'')+(o.kind==='ac'?row('Bleibt installiert',deviceName(o.dev)+(o.pack?' + Solarbank Max AC':'')):'')+
  (o.acStorage==='sbmaxac'?row('AC-Limit',number.format(o.watts)+' W'):'')+meterReview(o)+batteries(g,o)+
  mountReview(g,o)+(available?upgradeFigures(g,o):'')+
  (third(o)?row(hubs[o.hub]+' vorhanden',money(0),'rt-credit'):'')+
  '<div class="rt-lines">'+items(g,o)+trade+swapLeads(o)+'</div>'+row('Lieferung',freight(o))+row('Speicher danach',capacity(o.wh))+
  (available?row('Restbudget',money(o.left))+'<p>'+describe(o)+'</p>'+quoteActions(g,o):'')+
  '</div>'+checkout(o,fallback),'rt-panel')
}
function inbox(g,o,opened){
 if(!opened)return box('notice',button('mail',icon(Mail)+
  '<span><small>Mini Power · Neue E-Mail</small><b>Deine Bestellung ist bestätigt</b><span>E-Mail öffnen</span></span>'+icon(ChevronRight),'rt-notify'),'rt-phone')
 const ship=o.ship==='pallet'?'Die Spedition bringt deine Bestellung auf einer Palette.':'Deine Bestellung kommt mit dem Paketdienst.'
 return box('mail','<div class="rt-head"><div class="rt-label">'+icon(Mail)+' Mini Power</div><small>Posteingang</small></div>'+
  '<div class="rt-scroll"><h2>Bestellung bestätigt</h2><p>'+(o.kind==='pack'?packLabel(o)+' für '+target(o)+' · ':third(o)?'Drittes Hauptgerät · ':'')+ship+'</p><div class="rt-lines">'+items(g,o)+'</div>'+
  (oldMountAlert(g)||mountReview(g,o))+
  (o.kind==='panel'?row('Montageort',esc(site(o.site??g.plan.id).name))+row('PV danach',arrayAfter(o)):'')+
  (o.kind==='swap'&&o.label?row('Montageort',esc(o.label))+swapLeads(o):'')+
  (o.credit?row('Gutschrift',money(-o.credit),'rt-credit'):'')+row('Bezahlt',money(o.cents))+
  '</div><div class="rt-footer">'+primary('next:unread:0','Lieferung ansehen')+'</div>','rt-panel rt-mail')
}

const packLabel=o=>o.quantity>1?o.quantity+' Zusatzakkus':'Zusatzakku'
const packText=o=>o.extraPacks?' + '+packLabel({quantity:o.extraPacks}):''
function connection(o,index){
 if(o.kind==='ac')return 'AC-Speicher'
 if(o.kind==='panel')return 'Modul '+(o.nextCount-quantity(o)+index)
 if(o.kind==='swap')return 'Modul '+index
 if(o.kind==='parallel')return 'Gerät '+index
 return o.connections===1?packLabel(o):'Zusatzakku '+index
}
function swapStage(o,g){
 const next=o.connected+1,part=device(o.from).short,unit=device(o.dev).short+packText(o)
 const location=g.loc===3?g.custom?.face:null
 const where=({floor0:'Erdgeschoss',floor1:'1. OG',floor2:'2. OG',roof:'Dach',wall:'Hauswand',ground:'Garten',
  rail:'Geländer',railIn:'Geländer innen',balcony:'Balkon'})[location]||(g.loc===2?'Garten':'Montageort')
 switch(o.phase){
  case 'collect':return [Package,'Lieferung abgestellt',part+' · '+where,'Zum Montageort gehen']
  case 'approach':return [ArrowRight,'Zum Montageort',where+' · '+part,'Paket auspacken','Am Gerät angekommen']
  case 'unpack':return [PackageOpen,'Speicher auspacken',where+' · '+unit,'Anlage sichern lassen','Speicher ausgepackt']
  case 'isolate':return [ShieldCheck,'Anlage sichern',where+' · Freischaltung durch den Fachbetrieb','Alte Leitungen lösen','Anlage freigeschaltet']
  case 'disconnect':return [Cable,'Alte Leitungen lösen',part+' · AC und '+o.connections+' × PV','Altgerät abnehmen','Leitungen entfernt']
  case 'remove':return [ArrowRightLeft,'Altgerät abnehmen',part+' · '+money(o.credit)+' Rücknahmegutschrift','Speicher montieren','Altgerät abgenommen']
  case 'place':return [Package,'Speicher montieren',esc(o.label||where)+' · '+unit,'Modul 1 neu anschließen','Speicher montiert']
  case 'connect':return [Cable,'Neue Leitung anschließen','Modul '+next+' → PV '+g.cables[o.connected]+' · '+next+' von '+o.connections,
   next<o.connections?'Modul '+(next+1)+' neu anschließen':'Freigabe einholen','Modul '+next+' verbunden']
  case 'grid':return [Cable,'Freigabe einholen',unit+' · Netzanschluss und Smart Meter durch den Fachbetrieb prüfen lassen','','Freigabe erteilt']
 }
}
function stage(o,g){
 if(o.kind==='swap'&&!['delivery','test'].includes(o.phase))return swapStage(o,g)
 const next=(o.connected||0)+1
 const parallel=o.kind==='parallel',pack=o.kind==='pack',panel=o.kind==='panel'
 const modules=panel&&(quantity(o)===1?connection(o,1):moduleCount(quantity(o)))
 const hooks=panel&&o.site==='balcony'&&o.model!=='flex'
 const hardware=panel&&(o.mountName?(o.mounts??quantity(o))+' × '+esc(o.mountName==='Haltebänder'?'Bandset':o.mountName):'Montageset')
 const place=panel?modules+' montieren':packOnly(o)?packLabel(o)+' einsetzen':parallel?target(o)+' aufstellen':'Speicher aufstellen'
 const item=(pack||parallel?target(o)+' · ':'')+(o.quantity>1?o.quantity+' × '+esc(parts(o)[0].name):o.extraPacks&&o.kind!=='ac'?esc(device(o.dev).short)+packText(o):esc(o.name))
 const count=parts(o).length
 const branches=parts(o).filter(x=>x.branch).map(x=>x.qty+' × '+x.branch+'→1')
 const delivery=panel?item+' · '+hardware+' · Kabel'+(branches.length?' · Y-Stecker '+branches.join(', '):''):
  o.siteVersion===3&&o.wiringCents?item+' · Kabel':item
 switch(o.phase){
  case 'delivery':return [Truck,freight(o)+' unterwegs',panel?delivery:count>1?count+' Artikel · '+delivery:item,'']
  case 'unpack':return [PackageOpen,'Lieferung auspacken',delivery,'Anlage sichern lassen','Lieferung ausgepackt']
  case 'isolate':return [ShieldCheck,'Anlage sichern','Freischaltung durch den Fachbetrieb',place,'Anlage freigeschaltet']
  case 'place':return panel?[PanelTop,place,hooks?'Haken am Modul befestigen, am Geländer einhängen und unten sichern.':(o.site?esc(site(o.site).name)+' · ':'')+hardware+' · '+esc(o.name),'Bestätigen & verbinden',modules+' montiert']:
   [Package,place,item,connection(o,1)+' verbinden',pack?packLabel(o)+' eingesetzt':parallel?target(o)+' aufgestellt':'Speicher aufgestellt']
  case 'connect':return o.kind==='ac'?[Cable,'AC-Speicher anschließen','Anschluss ans Hausnetz durch den Fachbetrieb · PV-Leitungen unverändert','Anlage prüfen','AC-Speicher angeschlossen']:[Cable,connection(o,next)+' verbinden',
   pack&&o.connections===1?target(o)+' · '+packLabel(o):
    (panel?pvInput(o,slots(o)[next-1]):parallel?hubs[o.hub]:pack?target(o):'Direkt am Speicher')+' · '+next+' von '+o.connections,
   next<o.connections?connection(o,next+1)+' verbinden':'Anlage prüfen',connection(o,next)+' verbunden']
  case 'test':return [ShieldCheck,'Systemtest',(panel?arrayAfter(o):capacity(o.wh)+' Speicher')+' · '+number.format(o.watts)+' W AC-Limit'+(o.kind==='swap'?' · Smart Meter':''),o.kind==='swap'?'':'Test abschließen','Systemtest bestanden']
 }
}
const progress=o=>Math.min(1,Math.max(0,o.progress||0))
function work(o,g){
 if(o.kind==='swap'&&o.phase==='grid'&&progress(o)>=1)return acStation(g,true)
 const [symbol,title,detail,action,complete=title]=stage(o,g)
 return box('work','<div class="rt-status"><div class="rt-symbol">'+icon(symbol)+'</div>'+
  '<div class="rt-copy"><b data-rt-title>'+(progress(o)>=1?complete:title)+'</b><small>'+detail+'</small></div>'+
  '<progress data-rt-progress aria-label="'+title+'" max="1" value="'+progress(o)+'"></progress></div>'+
  (action?primary('next:'+o.phase+':'+(o.connected||0),action,'data-rt-next'+(progress(o)<1?' disabled':'')):''),
  'rt-work'+(action?'':' rt-delivery'))
}
function done(g,o){
 const parallel=retrofitParallel(g),panel=o.kind==='panel'
 const heading=o.kind==='ac'?'AC-Speicher aktiv':panel?(quantity(o)===1?connection(o,1):moduleCount(quantity(o)))+' aktiv · +'+wp(addedWp(o)):(o.kind==='pack'?packLabel(o)+' an '+target(o):parallel?target(o):'Erweiterung')+packText(o)+' aktiv'
 const total=panel?wp(o.totalWp)+' gesamt':capacity(o.wh)+' Speicher'
 return box('done','<div class="rt-status"><div class="rt-symbol">'+icon(CircleCheck)+'</div><div class="rt-copy">'+
  '<b>'+heading+'</b><small>'+total+' · '+money(retrofitBudget(g))+' übrig</small></div></div>'+
  (panel?button('open','Weiter nachrüsten','rt-compare'):parallel?button('compare',third(parallel)?'Verbund vergleichen':'Lohnt sich Gerät 2?','rt-compare'):'')+
  primary('done','Zum Betrieb'),'rt-work rt-done')
}

// Only the active order drives installation. A reload can discard the open
// review without ever charging again or skipping an installation step.
export function retrofitView(g){
 const o=g.retrofit?.order,screen=g.retrofitScreen
 if(o)return o.phase==='unread'?inbox(g,o,screen==='mail'):work(o,g)
 if(!screen)return ''
 const latest=g.retrofit?.history?.at(-1)
 if(screen==='done'&&latest)return done(g,latest)
 if(g.retrofitPlan){
  if(screen==='review'){
   const q=panelQuote(g)
   if(q&&sameOffer(g,q))return panelReview(g,q)
   return box('review','<div class="rt-head"><h2>Plan geändert</h2>'+close()+'</div><div class="rt-footer">'+
    primary('back','Zurück zur Planung')+'</div>','rt-panel')
  }
  return planView(g)
 }
 if(screen==='review'&&g.retrofitChoice?.kind==='swap'){
  const quote=swapQuote(g,g.retrofitChoice.dev)
  if(quote&&sameOffer(g,quote))return review(g,quote)
  return box('review','<div class="rt-head"><h2>Angebot geändert</h2>'+close()+'</div><div class="rt-footer">'+primary('back','Zur Auswahl')+'</div>','rt-panel')
 }
 const options=retrofitOptions(g),choice=options.find(x=>x.id===g.retrofitChoice?.id)
 return screen==='review'&&choice&&sameOffer(g,choice)?review(g,choice):shop(g,options)
}
export function paintRetrofit(g,root=document){
 const o=g.retrofit?.order
 if(!o||o.phase==='unread')return
 const bar=root.querySelector('[data-rt-progress]')
 if(!bar)return
 const amount=progress(o)
 if(bar.value!==amount)bar.value=amount
 const button=root.querySelector('[data-rt-next]')
 if(button&&button.disabled!==(amount<1)){
  button.disabled=amount<1
  const heading=root.querySelector('[data-rt-title]')
  if(heading)heading.textContent=stage(o,g)[amount<1?1:4]??stage(o,g)[1]
 }
}
// A later panel may have the same model and price but another slot or input.
function reviewed(o){
 const {id,cents,left,nextCount,totalWp,dev,tower,port,u,v,yaw,qty,mounts,mountName}=o
 const equipment={id,cents,left,kind:o.kind,dev,ok:o.ok,tower,quantity:o.quantity??1,extraPack:o.extraPack??null,extraPacks:o.extraPacks??0}
 if(o.meterId)equipment.meterId=o.meterId
 if(o.meterRequired)equipment.meterRequired=true
 if(o.kind==='ac')return {...equipment,acStorage:o.acStorage,acPacks:o.acPacks,wh:o.wh,
  acFace:o.acAt?.face,acX:o.acAt?.x,acY:o.acAt?.y,acZ:o.acAt?.z}
 if(o.installedAt)return {...equipment,location:JSON.stringify(o.installedAt),
  ...(o.siteVersion===3?{routes:JSON.stringify([o.lengths,o.replacedDC,o.replacedAC,o.wiringCents,o.parts])}:{})}
 if(o.kind==='swap')return {...equipment,loc:o.loc,relocated:o.relocated,
  location:JSON.stringify(o.anchor),routes:JSON.stringify([o.lengths,o.replacedDC,o.replacedAC,o.wiringCents])}
 return o.kind==='panel'?{id,cents,left,nextCount,totalWp,dev,tower,port,u,v,yaw,qty,mounts,mountName,site:o.site,
  allocation:JSON.stringify([o.slots,o.cablesAfter,!!o.bankGroups]),materials:JSON.stringify(o.parts)}:equipment
}
const sameOffer=(g,o)=>Object.entries(reviewed(o)).every(([k,v])=>g.retrofitChoice?.[k]===v)
// The comparison key above stays primitive. The scene gets a separate
// copy of the exact site already surveyed for this quote, never a new order.
function reviewSelection(o){
 const choice=reviewed(o)
 if(o.ok&&o.kind==='pack'&&o.dev==='sbmax'&&o.installedAt){
  choice.pack=o.pack
  choice.installedAt={...o.installedAt}
 }
 return choice
}
const equipmentQuote=(g,c)=>c.kind==='swap'?swapQuote(g,c.dev):retrofitOptions(g).find(o=>o.id===c.id)
function changePacks(g,[pack,count]){
 const choice=g.retrofitChoice
 if(!choice||g.retrofitPlan||!/^\d+$/.test(count))return
 const q=equipmentQuote(g,choice)
 if(!q||!sameOffer(g,q))return
 const item=retrofitChoices(g,q).find(x=>x.id===pack),n=Number(count),single=packOnly(q)
 if(!item||n>item.max||n<(single?1:0)||!n&&q.extraPack!==pack)return
 const cart=single?{id:q.id,quantity:n}:{id:q.id,extraPack:pack,extraPacks:n}
 if(g.retrofitCart?.meterId)cart.meterId=g.retrofitCart.meterId
 const next=n?cart:cart.meterId?{id:q.id,meterId:cart.meterId}:null
 const updated=equipmentQuote({...g,retrofitCart:next},choice)
 if(!updated)return
 if(next)g.retrofitCart=next
 else delete g.retrofitCart
 if(updated.kind==='swap')showSwap(g,updated)
 else g.retrofitChoice=reviewSelection(updated)
}
// Comparisons and checkout must refer to the same reviewed configuration.
export function currentUpgradeQuote(g){
 if(g?.phase!=='operation'||g.retrofit?.order)return null
 if(g.operation?.view==='modules'&&g.tigoReview){
  const o=g.tigoReview,q=tigoQuote(g,o.requested)
  return canBuy(q)&&q.id===o.id&&q.left===o.left&&q.cents===o.cents?q:null
 }
 const choice=g.retrofitChoice
 if(g.retrofitScreen!=='review'||!choice)return null
 const q=g.retrofitPlan?panelQuote(g):equipmentQuote(g,choice)
 return canBuy(q)&&!q.meterRequired&&sameOffer(g,q)?q:null
}
function showSwap(g,quote){
 if(quote){g.retrofitChoice={...reviewed(quote),anchor:quote.anchor&&{...quote.anchor}};g.retrofitScreen='review'}
 else{delete g.retrofitSwap;delete g.retrofitChoice;delete g.retrofitCart;g.retrofitScreen='shop'}
}
export function finishSwapEdit(g,apply){
 const model=g.swapLocation?.model
 if(!model)return ''
 const quote=finishSwapLocation(g,apply)
 showSwap(g,apply?quote:swapQuote(g,model))
 return apply&&!quote?'Standort nicht mehr verfügbar. Bitte erneut wählen.':''
}
export function retrofitAction(g,act,fromAC=false){
 if(!act?.startsWith('retrofit:'))return false
 const [,verb,...args]=act.split(':'),id=args.join(':'),o=g.retrofit?.order
 if(o){
  if(verb==='next'&&o.kind==='swap'&&['grid','test'].includes(o.phase)&&!fromAC)return false
  if(verb==='mail'&&o.phase==='unread')g.retrofitScreen='mail'
  else if(verb==='next'&&args[0]===o.phase&&args[1]===String(o.connected||0)&&
    (o.phase==='unread'?g.retrofitScreen==='mail':progress(o)>=1)){
   if(retrofitStep(g,o.phase,o.connected||0))g.retrofitScreen=g.retrofit.order?'work':'done'
  }else if(verb==='open')g.retrofitScreen=o.phase==='unread'?'notice':'work'
  return true
 }
 if(verb==='replan'&&g.retrofitPlan&&g.retrofitScreen==='review')return retrofitAction(g,'retrofit:back')
 if(verb==='open'||verb==='back'||verb==='close'||verb==='done'){
  delete g.retrofitChoice
  delete g.retrofitSwap
  delete g.retrofitCart
  if(verb==='back'&&g.retrofitPlan&&g.retrofitScreen==='review'){
   g.retrofitScreen='plan'
   return true
  }
  delete g.retrofitPlan
  if(verb!=='back'){delete g.retrofitPanelQty;delete g.retrofitCategory}
  g.retrofitScreen=verb==='open'||verb==='back'?'shop':''
 }else if(verb==='category'&&g.retrofitScreen==='shop'&&['panel','storage','hub'].includes(id)){
  if(g.retrofitCategory===id)delete g.retrofitCategory
  else g.retrofitCategory=id
 }else if(verb==='meter'&&g.retrofitScreen==='review'){
  const choice=g.retrofitChoice
  if(!choice||g.retrofitPlan)return true
  const q=equipmentQuote(g,choice)
  if(!q||!sameOffer(g,q)||!q.meterId&&!q.meterRequired||!meterKey(q.acStorage||q.dev,id,q.hub))return true
  const cart={...g.retrofitCart,id:q.id,meterId:id}
  const updated=equipmentQuote({...g,retrofitCart:cart},choice)
  if(!updated||updated.meterId!==id||updated.cents!==q.cents||updated.left!==q.left)return true
  g.retrofitCart=cart
  if(updated.kind==='swap')showSwap(g,updated)
  else g.retrofitChoice=reviewed(updated)
 }else if(verb==='packs'&&g.retrofitScreen==='review'){
  changePacks(g,args)
 }else if(g.retrofitScreen==='review'&&g.retrofitChoice?.kind==='swap'&&(verb==='chooseLocation'||verb==='keepLocation')){
  const model=g.retrofitChoice.dev
  if(verb==='chooseLocation')return beginSwapLocation(g,model)
  delete g.retrofitSwap
  showSwap(g,swapQuote(g,model,true))
 }else if(verb==='qty'&&g.retrofitScreen==='shop'&&/^[1-8]$/.test(id)){
  g.retrofitPanelQty=Number(id)
  delete g.retrofitChoice
 }else if(verb==='plan'&&g.retrofitScreen==='shop'){
  if(startPanelPlan(g,g.plan.id,g.retrofitPanelQty??1))g.retrofitScreen='plan'
 }else if(g.retrofitPlan&&g.retrofitScreen==='plan'){
  if(verb==='estimate'){
   const q=panelQuote(g)
   if(q){g.retrofitChoice=reviewed(q);g.retrofitScreen='review'}
  }else editPanelPlan(g,verb,id)
 }else if(verb==='offer'||verb==='buy'){
  let option=retrofitOptions(g).find(x=>x.id===id)
  if(!canBuy(option)||option.kind==='panel'&&(!g.retrofitPlan||verb!=='buy')||g.retrofitPlan&&option.kind!=='panel')return true
  if(option.kind==='swap'){
   if(verb==='offer'&&g.retrofitScreen==='shop'){
    delete g.retrofitSwap
    showSwap(g,swapQuote(g,option.dev,true))
    return true
   }
   if(verb!=='buy'||g.retrofitChoice?.id!==id)return true
   option=swapQuote(g,option.dev)
   if(!canBuy(option))return true
  }
  if(verb==='offer'&&['shop','review'].includes(g.retrofitScreen)){
   g.retrofitChoice=reviewSelection(option)
   g.retrofitScreen='review'
  }else if(verb==='buy'&&g.retrofitScreen==='review'&&sameOffer(g,option)){
   if(!retrofitOrder(g,id,option))return true
   delete g.retrofitChoice
   delete g.retrofitSwap
   delete g.retrofitPlan
   delete g.retrofitPanelQty
   delete g.retrofitCart
   delete g.retrofitCategory
   g.retrofitScreen=g.retrofit.order?'notice':'shop'
  }
 }
 return true
}
