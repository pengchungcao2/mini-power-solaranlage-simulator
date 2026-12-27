import {eventControl} from './event-target.js'
import {settingsOpen} from './settings-session.js'
// A shared clock and array. Art is picked by catalogue ID, never by a fuzzy SKU.
import art from './lab-art-bounds.json' with {type:'json'}
import photos from './lab-photos.json' with {type:'json'}
import catalogue,{commercialStorage,lockedStorage,storageHint,passForModel} from './lab-home-catalog.js'
import {newRig,defaultLab} from './lab-project.js'
import {detailsOf,kitsFor} from './lab-offers.js'
import {projectFor} from './lab-variation.js'
import {groupOffer,resolveScenario} from './lab-fleet.js'
import {fold,products} from './lab-products.js'
const e=x=>String(x??'').replace(/[<>"'&]/g,k=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[k]))
const formats=[0,1,2,3].map(d=>new Intl.NumberFormat('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}))
const fmt=(x,d=0)=>Number.isFinite(x)?formats[d].format(x):'–'
const letter=i=>'ABCD'[i]
let model,unique,searchCards,bundles,indexed
const featured=['sb3pro','sb4pro','sf2400acplus','hb4020ac','hb1920ac','streamac5000','sf2400ac','sb2ac','stream5000','sf2400pro','hb4020x','sf4000mixpro']
const clock=t=>String(Math.floor(t/12)).padStart(2,'0')+':'+String(t%12*5).padStart(2,'0')
const short=x=>x.replace(/ \([^)]*\)$/,'').replace(/^Anker SOLIX Solarbank ([34]) /,'Anker Solarbank $1 ')
const arrow=(side)=>'<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><path d="'+(side?'M9 5l7 7-7 7':'M15 5l-7 7 7 7')+'"/></svg>'
const swapIcon='<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M4 8h16l-4-4M20 16H4l4 4"/></svg>'
const batteryName=id=>model.get(id)?.name||(id?'Eigener Speicher':'Ohne Speicher')
const urlFor=id=>photos.pool[photos.index[id]]
function device(id){
 const url=urlFor(id),bat=!catalogue.inverters.some(v=>v.id===id)
 if(url)return '<span class="b-frame"><img src="'+url+'" alt="" style="--s:'+art[id][0]+'" draggable="false" decoding="async"></span>'
 return '<svg class="b-symbol" viewBox="0 0 90 76" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linejoin="round">'+
 (bat?'<rect x="21" y="13" width="48" height="54" rx="6"/><path d="M36 13V8h18v5M39 54l12-16H41l8-14"/>':'<rect x="10" y="18" width="70" height="42" rx="6"/><path d="M4 27h6M80 27h6M19 48l19-20M20 30h7m22 13q6-13 12 0t12 0"/>')+'</svg>'
}
export function freshBench(){
 const p=defaultLab(catalogue)
 // This sample is an AC retrofit. All three units use the same microinverter.
 p.rigs=['sb3pro','sb4pro','sf2400acplus'].map(id=>({...newRig('hms8002wb',id),route:'ac'}))
 return p
}
function array(n,id){
 const cols=Math.min(n,Math.ceil(Math.sqrt(n*1.55))),rows=Math.ceil(n/cols)
 const w=Math.min(105/cols,88/rows/1.53),h=w*1.53
 const ox=79-cols*w/2,oy=68-rows*h/2
 let r=''
 for(let i=0;i<n;i++){
  const row=Math.floor(i/cols),spaces=cols-Math.min(cols,n-row*cols)
  const x=ox+(i%cols+spaces/2)*w,y=oy+row*h
  const gap=w<17?.32:1
  const t=(w-gap).toFixed(2),u=(h-gap).toFixed(2)
  r+='<g transform="translate('+x.toFixed(2)+' '+y.toFixed(2)+')"><rect y="2.1" width="'+t+'" height="'+u+'" rx=".7" fill="#556377"/>'+
   '<rect width="'+t+'" height="'+u+'" rx=".7" fill="url(#panel'+id+')" stroke="#162639" stroke-width=".66"/>'+
   (w<17?'':'<rect x="1.5" y="1.5" width="'+(t-3)+'" height="'+(u-3)+'" fill="url(#cells'+id+')" stroke="#d3e1f1" stroke-opacity=".22" stroke-width=".5"/>')+'</g>'
 }
 return '<g transform="matrix(.985 .063 -.205 .95 13 -4)">'+r+'</g>'
}
const circuit=(id,path)=>'<path d="'+path+'" class="b-duct"/><path d="'+path+'" class="b-current" data-circuit="'+id+'"/>'
function stage(p,v,j){
 const id='lab'+j,n=p.panels.length
 const full=v.integrated,early=v.route==='dc'&&!full,empty=!v.has
 const batteryId=v.selected?.id||v.b?.id||'custom'
 const invName=v.microPair?v.label:v.i.name
 const hint=v.aux?'Integrierter Wechselrichter und zusätzlicher AC-Speicher':full?'Wechselrichter im Speicher':early?'DC-Speicher vor dem Wechselrichter':empty?'Photovoltaik ohne Speicher':'Wechselrichter und Speicher am Hausnetz'
 const [,left,,,bottom]=art[batteryId]||[1,-26,26,-32,37]
 const [,,right,top]=art[v.i.id]||[1,-21,21,-12]
 const bLeft=274+Math.min(-16,left),bBase=78+Math.max(14,bottom)
 const iUpper=155+Math.min(-9,top)+2,iSide=79+Math.max(15,right)-1
 const input=full||early?'M'+(n===1?101:120)+' 75H'+bLeft:'M79 97V'+iUpper
 const bPath=early?'M274 '+bBase+'V121Q274 128 267 128H86Q79 128 79 133V'+iUpper:full?'M274 '+bBase+'V145Q274 155 264 155H190':'M185 155H264Q274 155 274 145V'+bBase
 const wires=circuit('pv',input)+(v.aux?circuit('aux','M166 155H100'):'')+(!full?circuit('inv','M'+iSide+' 155H174'):'')+(!empty?circuit('bat',bPath):'')
 const amount=v.fleet?(v.plant?.towers?.length??Object.entries(v.units).reduce((n,[id,qty])=>n+(model.get(id)?.kind==='expansion'?0:qty),0)):0
 const expanded=!v.extra&&v.kit?.kwh>v.selected?.nominal
 return '<div class="b-stage" data-route="'+(empty?'pv':full?'integrated':early?'dc':'ac')+'" title="'+e(hint)+'">'+
 '<svg aria-hidden="true" class="b-array" viewBox="0 0 360 194"><defs>'+
 '<linearGradient id="panel'+id+'" x2=".82" y2="1"><stop stop-color="#394657"/><stop offset=".48" stop-color="#111e2c"/><stop offset=".86" stop-color="#07111b"/><stop offset="1" stop-color="#182536"/></linearGradient>'+
 '<pattern id="cells'+id+'" width="7" height="7" patternUnits="userSpaceOnUse"><path d="M7 0H0V7" stroke="#adbfcc" stroke-width=".5" stroke-opacity=".32" fill="none"/></pattern>'+
 '<radialGradient id="shadow'+id+'"><stop stop-color="#2f414c" stop-opacity=".25"/><stop offset="1" stop-color="#455e70" stop-opacity="0"/></radialGradient></defs>'+
 '<ellipse cx="70" cy="111" rx="73" ry="9" fill="url(#shadow'+id+')"/>'+wires+
 array(n,id)+'<g transform="translate(181 155)"><circle r="19" fill="#fff" stroke="#b3c5d0"/><path d="m-11 0 11-10 11 10M-8 -3V9h6V2h4v7h6V-3" stroke="#183444" stroke-width="1.9" fill="none" stroke-linecap="round" stroke-linejoin="round"/></g></svg>'+
 '<span class="b-panelcount">'+n+' × PV</span>'+
 (v.aux?'<button type="button" class="b-inv b-aux" data-act="edit:'+j+'" title="Zusätzlicher AC-Speicher" aria-label="AC-Zusatzspeicher '+letter(j)+' ändern">'+device('streamacpro')+'<span>×'+v.units.streamacpro+'</span></button>':full?'<span class="b-integrated">WR integriert</span>':'<button type="button" class="b-inv" data-act="edit:'+j+'" title="'+e(invName)+'" aria-label="Wechselrichter '+letter(j)+' ändern, '+e(invName)+'">'+device(v.i.id)+'</button>')+
 '<button type="button" class="b-hero" data-change="'+j+'" data-model="'+e(batteryId)+'" aria-haspopup="dialog" aria-label="Speicher '+letter(j)+' '+(empty?'hinzufügen':'tauschen, '+e(v.label))+'">'+
 (empty?'<span class="b-socket">+</span>':device(batteryId))+
 (empty?'':amount?'<span class="b-count">'+amount+' Geräte</span>':v.expansion?'<span class="b-count">'+e(v.expansion.name)+' × '+v.expansion.count+'</span>':photos.components.includes(batteryId)?'<span class="b-count">Nur Akkumodul</span>':!urlFor(batteryId)?'<span class="b-count">Symbolbild</span>':v.extra?'<span class="b-count">+ Basis</span>':expanded?'<span class="b-count">Set · '+e(v.kit.sku)+'</span>':'')+
 '</button></div>'
}
export function benchCard(r,i,p,color,reference){
 indexModels()
 const v=r.rig,label=v.microPair?short(v.label):v.has?short(v.label):'Ohne Speicher'
 const title=letter(i)
 const mode=v.aux?'DC-Speicher und AC-Erweiterung · Modell aus getrennten Werten':v.has?v.cycle.mode:v.direct.mode
 const basis=mode.replace('Abweichende Tests · vorsichtiger Wert','Test min.').replace('Abweichende Tests · oberer Wert','Test max.').replace('Hersteller · EU','EU-Wert')
 const sameInv=reference?.rig.i.id===v.i.id
 const valid=reference?.year&&r.year&&(!p.ev?.enabled||Math.abs(r.year.evEnd-reference.year.evEnd)<.01&&Math.abs(r.year.evDrive-reference.year.evDrive)<.01&&r.year.evShort===reference.year.evShort&&r.year.evUnmet<.01)&&v.has&&!v.voltage?.caution&&!reference.rig.voltage?.caution
 const delta=valid?r.year.euros-reference.year.euros:0
 const difference=reference&&reference.year&&!reference.rig.voltage?.caution?'<div class="b-vs">'+(valid?((delta>=.005?'+':'')+fmt(delta,2)+' €/Jahr '+(sameInv&&!v.integrated?'mit Akku':'ggü. PV-Basis')):!v.has?'PV-Basis':'Basis prüfen')+'</div>':''
 const summary=v.aux?'DC + AC · Modell':v.fleet?v.route.toUpperCase()+' · Modell':[v.has?v.route.toUpperCase():'',basis].filter(Boolean).join(' · ')
 return '<section class="l-config b-view" data-slot="'+i+'" style="--v:'+color+'">'+
 '<div class="b-title"><b class="l-id">'+title+'</b><h3 title="'+e(v.label)+'">'+e(label)+'</h3>'+
 '<button type="button" class="b-adjust" data-act="edit:'+i+'" title="Technik ändern" aria-label="Technik '+title+' ändern"><svg width="19" height="19" viewBox="0 0 24 24" stroke="currentColor" stroke-width="1.7" fill="none"><path d="M3 7h3m5 0h10M3 17h10m5 0h3"/><circle cx="8.5" cy="7" r="2.5"/><circle cx="15.5" cy="17" r="2.5"/></svg></button></div>'+
 stage(p,v,i)+'<div class="b-volts"><span class="b-power"></span><span class="b-soc"></span></div>'+
 '<div class="b-actions"><button type="button" data-prev="'+i+'" aria-label="Vorheriger Speicher '+title+'">'+arrow(0)+'</button>'+
 '<button type="button" class="b-change" data-change="'+i+'" aria-label="Speicher '+title+' auswählen" aria-haspopup="dialog">'+swapIcon+(v.has?'Speicher tauschen':'Speicher wählen')+'</button>'+
 '<button type="button" data-next="'+i+'" aria-label="Nächster Speicher '+title+'">'+arrow(1)+'</button></div>'+
 (r.error?'<p class="l-warn">'+e(r.error)+'</p>':'<div class="b-year"><div><strong>'+fmt(r.year.euros,2)+' €</strong><small>'+(v.voltage?.caution?'Spannung prüfen':'Vorteil / Jahr')+'</small></div><div><b>'+(v.has?fmt(v.cap,2)+' kWh':'Nur PV')+'</b><small title="'+e(mode)+'">'+e(summary)+'</small></div>'+difference+'</div>')+
 '</section>'
}
export function sharedClock(s){
 const ref=s.result.runs.find(r=>r.days)
 if(!ref)return ''
 const day=ref.days[s.day],id=s.p.rigs[0].inv,same=s.p.rigs.every(r=>r.inv===id)&&!s.result.runs.some(r=>r.rig.integrated)
 const name=same?ref.rig.i.name.replace('HiFlow Pro ',''):(s.result.runs.every(r=>r.rig.integrated)?'Wechselrichter integriert':'')
 const wp=s.p.panels.reduce((sum,z)=>sum+z.wp,0)
 const heading=[s.p.panels.length+' × '+fmt(wp/s.p.panels.length)+' Wp',name].filter(Boolean)
 if(s.p.panels.some(x=>x.wp!==s.p.panels[0].wp))heading[0]=s.p.panels.length+' Module · '+fmt(wp)+' Wp'
 return '<div class="b-clock"><button type="button" data-act="tab:2" title="Standort und Module ändern">'+e(heading.join(' · '))+'</button>'+
 '<span>'+day.date+'.'+String(day.m+1).padStart(2,'0')+'.</span><button type="button" id="b-play" aria-label="Tagesverlauf abspielen"><svg width="17" height="17" viewBox="0 0 20 20" fill="currentColor"><path d="M5 3l12 7-12 7z"/></svg></button>'+
 '<b id="b-t">'+clock(s.step)+'</b><input id="b-dial" aria-label="Gemeinsame Uhrzeit" type="range" min="0" max="287" value="'+s.step+'">'+
 '<span id="b-watts"></span></div>'
}
export function syncBench(root,s,init=false){
 if(!root.querySelector('#b-dial'))return
 if(init)s.bCurves=s.result.runs.map(r=>r.curve?.(s.day))
 if(!s.bCurves)return
 const ref=s.bCurves.find(Boolean)?.[s.step]
 root.querySelector('#b-t').textContent=clock(s.step)
 root.querySelector('#b-watts').textContent=(s.p.rigs.some(r=>r.study)?'A · PV ':'PV brutto ')+fmt(ref?.available)+(s.p.ev?.enabled?' W · Haus + Auto ':' W · Haus ')+fmt(ref?.load)+' W'
 const stop=s.p.incident==='outage'&&s.day===318&&s.step>=216&&s.step<264
 for(const el of root.querySelectorAll('.b-view')){
  const i=+el.dataset.slot,v=s.result.runs[i].rig,t=s.bCurves[i]?.[s.step]
  let kind='',power='',value=''
  if(!t){power='Konfiguration prüfen'}
  else if(stop){power='Netzausfall'}
  else if(!v.has){power='Ohne Speicher';value=fmt(t.ac)+' W AC'}
  else{
   kind=t.charge>.5?'in':t.out>.5?'out':''
   power=kind==='in'?'Lädt '+fmt(t.charge)+' W':kind?'Liefert '+fmt(t.out)+' W':'Bereit'
   value=fmt(t.soc,2)+' kWh frei nutzbar'
  }
  el.querySelector('.b-power').textContent=power+(t&&s.p.rigs.some(r=>r.study)?' · PV '+fmt(t.available)+' W':'')
  el.querySelector('.b-soc').textContent=value
  el.style.setProperty('--fill',fmt(100*(t&&v.usable?t.soc/v.usable:0))+'%')
  // The gross irradiance readout also counts curtailed PV. Animate only actual energy.
  const alive=t&&!stop,dc=v.route==='dc'
  el.dataset.pv=alive&&(t.ac-t.out>.5||dc&&t.charge-(t.ain||0)>.5)?'1':'0'
  el.dataset.inv=alive&&t.ac-(dc?t.aout||0:t.out)>.5?'1':'0'
  el.dataset.aux=alive&&t.ain>.5?'in':alive&&t.aout>.5?'out':''
  el.dataset.flow=el.dataset.aux&&Math.max(t.out-t.aout,t.charge-t.ain)<=.5?'':kind
 }
}


// "2400 AC+" identifies a different device from "2400 AC + 1 × AB3000X".
const searchable=s=>fold(s.replace(/([a-z0-9])\+/gi,'$1plus'))
// Purchases can change the catalogue without a page reload.
function indexModels(){
 if(indexed===catalogue.batteries)return
 indexed=catalogue.batteries
 model=new Map(indexed.map(b=>[b.id,b]))
 unique=[...new Set([...featured,...model.keys()])].filter(id=>model.has(id))
 searchCards=unique.map(id=>{
  const b=model.get(id)
  const kind=b.kind==='expansion'?'expansion Zusatzakku Erweiterungsakku Zusatzbatterie Erweiterung':b.kind
  const part=searchable(b.name.match(/\(([^()]*)\)$/)?.[1]||'')
  return {id,b,part,query:[searchable(b.name),id,fold(b.sku||''),fold(kind)]}
 })
 bundles=searchCards.flatMap(x=>kitsFor(x.id).map(kit=>({...x,kit,code:fold(kit.sku),query:[...x.query,fold(kit.sku),searchable(kit.label)]})))
}
// Some article numbers have been reused. An exact shop variant identifies
// the delivery model. Keep the older installed model searchable by name/SKU.
let alternatives
function byCode(code){
 const direct=bundles.filter(x=>x.code===code||x.kit.variant===code)
 if(!/^\d{5,}$/.test(code))return direct
 if(!alternatives){
  alternatives=[]
  for(const {m,bat:b,id,sku} of products().values()){
   if(!b||m.kit||m.units||m.inv||m.count||m.kwh!==b.nominal)continue
   alternatives.push({id:b.id,b,sku,variant:id,delivery:!!m.listedBat})
  }
 }
 const variant=alternatives.find(x=>x.variant===code)
 if(variant)return [variant]
 for(const x of alternatives)if(x.sku===code&&!direct.some(a=>a.id===x.id))direct.push(x)
 return direct
}
export function matchBench(term,current){
 indexModels()
 if(current)return bundles.filter(x=>x.id===current)
 const exact=term.trim().toLowerCase()
 if(model.has(exact))return searchCards.filter(x=>x.id===exact)
 const words=term.split(/\s+/).map(searchable).filter(Boolean)
 if(!words.length)return searchCards
 const code=words.join(''),direct=byCode(code)
 if(direct.length)return direct
 const parts=searchCards.filter(x=>x.part===code)
 if(parts.length)return parts
 // A single digit can identify a generation or a kit quantity. Never treat a
 // random digit from a variant ID as a match for either.
 const match=(x,quantity)=>words.every(w=>{
  if(words.length===1||!/^\d$/.test(w))return x.query.some(t=>t.includes(w))
  return x.b.name.split(/\s+/).includes(w)||quantity&&x.kit.label.split(/\s+/).includes(w)
 })
 const common=searchCards.filter(x=>match(x,false))
 const have=new Set(common.map(x=>x.id))
 return [...common,...bundles.filter(x=>!have.has(x.id)&&match(x,!common.length))]
}
// Preserve the existing generator and the external PV inverter on AC retrofits.
// An integrated PV unit on a DC path replaces the inverter in the energy model.
export function candidate(p,slot,id,kit=''){
 indexModels()
 const old=p.rigs[slot]
 if(commercialStorage(id)||lockedStorage(id,old.bat)||id&&id!=='custom'&&!model.has(id))return old
 return swap(old,resolveScenario(p,old,catalogue),id,kit)
}
function swap(old,prior,id,kit){
 const r=newRig(old.inv,id)
 if(old.study)r.study=structuredClone(old.study)
 if(kit&&kitsFor(id).some(x=>x.variant===kit))r.kit=kit
 if(r.kit&&groupOffer(r.kit,id))r.group=r.kit
 let b=model.get(id)
 if(b?.kind==='expansion'){
  // Resolve the installed host (also for an existing expansion), then let the
  // catalogue whitelist the pairing before preserving its charging path.
  let {host,choices}=detailsOf({...r,host:prior.b?.id},catalogue)
  if(lockedStorage(host?.id,prior.b?.id))host=choices.find(x=>!lockedStorage(x.id))
  if(host&&!host.virtual){
   r.host=host.id
   // A pack swap on the same host must not apply a new model's wiring defaults.
   if(host.id===prior.b?.id){
    r.route=old.route
    return r
   }
  }
  b=host
 }
 if(b?.acIn&&b.kind==='integrated'&&(!old.bat||prior.route==='ac')&&!(passForModel(b.id)&&old.inv==='hms8002wb'))r.route='ac'
 return r
}
const sameVariant=(r,id,kit)=>r.bat===id&&(!kit||r.group===kit||!r.pack&&!r.capacity&&!r.group&&!groupOffer(kit,id)&&(r.kit||kitsFor(id)[0]?.variant)===kit)
function option(p,i,prior,{id,b,kit,sku,delivery}){
 if(lockedStorage(id,p.rigs[i].bat))return '<button type="button" class="b-choice" disabled><span class="b-info">'+e(b.name)+'<small>'+storageHint(id)+'</small></span></button>'
 const active=sameVariant(p.rigs[i],id,kit?.variant)
 const v=active?prior:resolveScenario(p,swap(p.rigs[i],prior,id,kit?.variant),catalogue)
 const hint=v.errors.length?(v.b?.kind==='rack'?'Hybridgerät prüfen':'Daten ergänzen'):v.integrated?'WR integriert':v.route.toUpperCase()
 const host=v.host,changed=host&&prior.has&&prior.b?.id!==host.id
 const pairing=host?(changed?'Systemwechsel · ':'')+'mit '+short(host.name):''
 const cap=v.cap,capacity=cap?fmt(cap,Number(cap.toFixed(2))===cap?2:3)+' kWh'+(host?' gesamt':'')+(v.useful&&v.useful!==v.nominal&&v.useful===cap?' nutzbar':''):''
 const variants=!kit&&!sku&&kitsFor(id).length>1?kitsFor(id).length+' Varianten':''
 const info=[pairing,capacity,hint,kit?.sku||sku,variants,photos.components.includes(id)?'Nur Akkumodul':''].filter(Boolean).join(' · ')
 const shown=kit||(active&&v.kit?.kwh>b.nominal?v.kit:null)
 const base=shown?b.name.split(' + ')[0]:active&&v.fleet?v.label:b.name
 const label=delivery?'Liefermodell':v.extra&&shown?.label==='Basis'?'Zusatzakku':shown?.label
 const name=[short(base),label].filter(Boolean).join(' · ')
 const title=[base,label,shown?.sku||sku||b.sku,pairing,...v.errors].filter(Boolean).join(' · ')
 return '<button type="button" class="b-choice" draggable="true" data-kit="'+e(kit?.variant)+'" data-pick="'+e(id)+'" aria-pressed="'+active+'" title="'+e(title)+'">'+
 '<span class="b-mini">'+device(id)+'</span><span class="b-info">'+e(name)+'<small'+(v.errors.length?' class="b-check"':'')+'>'+e(info)+'</small></span></button>'
}
export function wireBench(root,s,evaluate,save,announce){
 indexModels()
 let interval=0,target=-1,drag='',dragKit='',undo=null,scrollStart=0
 const sel=q=>root.querySelector(q)
 const focus=q=>sel(q)?.focus({preventScroll:true})
 const slot=i=>sel('[data-slot="'+i+'"]')
 const deck=()=>sel('.b-deck,.v-grid')
 const setPlay=play=>{
  const b=sel('#b-play')
  if(!b)return
  b.setAttribute('aria-label',play?'Tagesverlauf anhalten':'Tagesverlauf abspielen')
  b.firstElementChild.firstElementChild.setAttribute('d',play?'M4 3h4v14H4zM12 3h4v14h-4z':'M5 3l12 7-12 7z')
 }
 function halt(persist=false){
  if(interval){clearInterval(interval);interval=0;setPlay(false);if(persist)save()}
 }
 function pauseOnBlur(){if(document.hidden)halt(true)}
 document.addEventListener('visibilitychange',pauseOnBlur)
 root.addEventListener('close',()=>{halt();document.removeEventListener('visibilitychange',pauseOnBlur)},{once:true})
 function clean(){
  for(const a of root.querySelectorAll('.b-target,.b-drop'))a.classList.remove('b-target','b-drop')
  for(const a of root.querySelectorAll('[data-change][aria-expanded]'))a.removeAttribute('aria-expanded')
  drag=''
 }
 function closeTray(restore=true){
  if(!sel('.b-tray'))return
  sel('.b-tray').remove()
  sel('main').scrollTop=scrollStart
  clean()
  if(restore)focus('.b-change[data-change="'+target+'"]')
  target=-1
 }
 function showList(){
  const tray=sel('.b-tray')
  if(!tray)return
  const only=sel('#b-kits')?.getAttribute('aria-pressed')==='true'
  const rig=s.p.rigs[target],p=projectFor(s.p,rig),prior=resolveScenario(p,rig,catalogue)
  const list=matchBench(tray.querySelector('input').value.trim(),only?prior.b?.id:'')
  tray.querySelector('.b-match').textContent=String(list.length)
  tray.querySelector('.b-list').innerHTML=list.length?list.map(x=>option(p,target,prior,x)).join(''):'<p>Kein Treffer. Modell oder Artikelnummer prüfen.</p>'
  tray.querySelector('.b-list').scrollTop=0
 }
 function trayFor(i){
  if(!slot(i))return
  const q=sel('#b-find')?.value||''
  closeTray(false);halt(true);target=i
  scrollStart=sel('main').scrollTop
  const base=detailsOf(s.p.rigs[i],catalogue).b
  const more=kitsFor(base?.id).length>1?'<button type="button" id="b-kits" aria-pressed="false" title="Kapazitäten für '+e(short(base.name))+'">Ausbau</button>':''
  root.insertAdjacentHTML('beforeend','<section role="dialog" aria-label="Speicher für '+letter(i)+' wählen" class="b-tray" style="--v:'+slot(i).style.getPropertyValue('--v')+'">'+
    '<div class="b-pickbar"><div class="b-letters">'+s.p.rigs.map((r,j)=>'<button type="button" data-target="'+j+'" aria-label="Speicher für '+letter(j)+'" aria-pressed="'+(i===j)+'">'+letter(j)+'</button>').join('')+'</div>'+
    '<label><input id="b-find" type="search" autocomplete="off" placeholder="Modell oder Art.-Nr." aria-label="Speicher suchen"><span class="b-match" aria-live="polite"></span></label>'+
    more+'<button type="button" data-pick="">Ohne Speicher</button><button type="button" id="b-close" aria-label="Speicherauswahl schließen">×</button></div>'+
    '<div class="b-list"></div></section>')
  slot(i).classList.add('b-target')
  for(const b of slot(i).querySelectorAll('[data-change]'))b.setAttribute('aria-expanded','true')
  sel('#b-find').value=q;showList()
  if(window.innerWidth>740){focus('#b-find');sel('#b-find').select()}else focus('#b-close')
  const rect=slot(i).getBoundingClientRect(),top=sel('main').getBoundingClientRect().top,bottom=sel('.b-tray').getBoundingClientRect().top
  if(rect.top<top||rect.bottom>bottom)sel('main').scrollTop+=rect.top-top-6
 }
 function focusView(i,selector){
  const view=slot(i)
  if(!view)return
  view.classList.add('b-fitted')
  const btn=view.querySelector(selector)||view.querySelector('[data-change]')
  btn?.focus({preventScroll:true})
  function reveal(){
   if(!view.isConnected||slot(i)!==view)return
   const main=sel('main'),limits=main.getBoundingClientRect(),bounds=view.getBoundingClientRect()
   const top=Math.max(limits.top,0)+5,bottom=Math.min(limits.bottom,window.innerHeight)-5
   if(bounds.top<top||bounds.bottom>bottom)main.scrollTop+=bounds.height>bottom-top||bounds.top<top?bounds.top-top:bounds.bottom-bottom
  }
  reveal()
  requestAnimationFrame(reveal)
 }
 function replace(i,id,selector='.b-change',add=false,kit=''){
  if(lockedStorage(id,s.p.rigs[i]?.bat)||id&&!model.has(id)||!add&&!slot(i)||add&&i>=4)return
  const p=s.p
  closeTray(false);halt()
  if(!add&&sameVariant(p.rigs[i],id,kit)){focus('.b-change[data-change="'+i+'"]');return}
  const back=structuredClone(p.rigs)
  const before=s.result.runs[i]?.year
  const reset=!add&&(i===0?back.slice(1).some(r=>r.price!=null):back[i].price!=null)
  if(add)p.rigs.push(candidate(p,0,''))
  else p.rigs[i]=candidate(p,i,id,kit)
  if(!i)p.rigs.slice(1).forEach(b=>b.price=null)
  s.index=i;evaluate()
  const rig=s.result.runs[i].rig
  const name=short(rig.extra?rig.label:batteryName(id))+(kit||rig.extra?' · '+fmt(rig.cap,2)+' kWh':'')
  const after=s.result.runs[i]?.year,change=before&&after?Math.round((after.euros-before.euros)*100)/100:null
  const difference=change==null?'':change===0?' · Gleicher Jahresvorteil':' · '+(change>0?'+':'')+fmt(change,2)+' €/Jahr zum vorigen Modell'
  undo={i,back,deck:deck()}
  undo.deck.insertAdjacentHTML('afterend','<div class="b-undo" role="status"><span>'+letter(i)+' · '+e(name)+difference+(reset?' · Mehrkosten zurückgesetzt':'')+'</span><button type="button" id="b-undo">Rückgängig</button></div>')
  focusView(i,selector)
 }
 function cycle(i,dir){
  const used=new Set(s.p.rigs.map(r=>r.bat)),start=unique.indexOf(s.p.rigs[i].bat)
  const p=projectFor(s.p,s.p.rigs[i]),prior=resolveScenario(p,p.rigs[i],catalogue)
  for(let n=1;n<=unique.length;n++){
   const id=unique[((start<0?(dir===1?-1:0):start)+dir*n+unique.length)%unique.length]
   if(used.has(id)||lockedStorage(id)||model.get(id).kind==='expansion')continue
   const v=resolveScenario(p,swap(p.rigs[i],prior,id),catalogue)
   if(!v.errors.length&&!v.extra&&!v.voltage?.caution){
    replace(i,id,dir===1?'[data-next]':'[data-prev]');return
   }
  }
  trayFor(i)
 }
 root.addEventListener('cancel',e=>{if(sel('.b-tray')){e.preventDefault();closeTray()}})
 root.addEventListener('input',e=>{
  if(e.target.id==='b-find'){sel('#b-kits')?.setAttribute('aria-pressed','false');showList()}
  if(e.target.id==='b-dial'){halt();s.step=+e.target.value;syncBench(root,s)}
 })
 root.addEventListener('change',e=>{if(e.target.id==='b-dial')save()})
 root.addEventListener('keydown',e=>{
  if(e.target.id==='b-find'&&e.key==='Enter'){
   e.preventDefault()
   const items=root.querySelectorAll('.b-list [data-pick]')
   if(items.length===1)items[0].click();else items[0]?.focus()
  }
 })
 root.addEventListener('dragstart',e=>{
  const c=eventControl(e,'.b-choice')
  if(!c||!e.dataTransfer)return
  drag=c.dataset.pick;dragKit=c.dataset.kit;e.dataTransfer.setData('text/plain',drag);e.dataTransfer.effectAllowed='copy'
 })
 root.addEventListener('dragover',e=>{
  if(!drag)return
  const card=eventControl(e,'.b-view,.v-cell')
  if(!card)return
  e.preventDefault();e.dataTransfer.dropEffect='copy'
  for(const other of root.querySelectorAll('.b-drop'))if(other!==card)other.classList.remove('b-drop')
  card.classList.add('b-drop')
 })
 root.addEventListener('dragend',()=>{drag='';sel('.b-drop')?.classList.remove('b-drop')})
 root.addEventListener('drop',e=>{
  const card=eventControl(e,'.b-view,.v-cell')
  if(!card||!drag)return
  e.preventDefault();replace(+card.dataset.slot,drag,'.b-change',false,dragKit)
 })
 root.addEventListener('click',e=>{
  if(s.tab!==0)return
  const btn=eventControl(e,'button')
  if(!btn){if(!eventControl(e,'.b-tray'))closeTray(false);return}
  const d=btn.dataset
  if(d.act){halt();closeTray(false);return}
  if(d.change!=null||d.target!=null){trayFor(+(d.change??d.target));return}
  if(d.pick!=null){replace(target,d.pick,'.b-change',false,d.kit);return}
  if(btn.id==='b-kits'){
   btn.setAttribute('aria-pressed',String(btn.getAttribute('aria-pressed')!=='true'))
   sel('#b-find').value='';showList();return
  }
  if(d.prev!=null||d.next!=null){cycle(+(d.prev??d.next),d.prev!=null?-1:1);return}
  if(btn.id==='b-close'){closeTray();return}
  if(btn.id==='b-pv'){replace(s.p.rigs.length,'','.b-change',true);return}
  if(btn.id==='b-undo'&&undo?.deck===deck()){
   closeTray(false);halt()
   s.p.rigs=undo.back;s.index=Math.min(undo.i,s.p.rigs.length-1)
   evaluate();focusView(s.index,'.b-change');undo=null;announce('Vorherige Auswahl wiederhergestellt.');return
  }
  if(btn.id!=='b-play')return
  closeTray(false)
  if(interval){halt(true);return}
  setPlay(true)
  interval=setInterval(()=>{
   if(s.tab!==0||!btn.isConnected||!root.open){halt();return}
   if(settingsOpen())return
   s.step=(s.step+1)%288;sel('#b-dial').value=s.step
   syncBench(root,s)
  },85)
 })
}
