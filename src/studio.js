import {PROJECTS,PANELS,capacity,ready,site,num,devicesFor,mod,isBankMPPT,bankLimit,isMicroPair} from './rules.js'
import {panelLimit,widthLimit,allowsPanel} from './layout.js'
import {compass,directions} from './compass.js'
import {siteSelect,sitePicker,weatherSite} from './weather-site-ui.js'
import {planFigures} from './economics-ui.js'
import {quoteActions,shopLinks} from './material-list.js'
import {houseType,HOUSE_TYPES,canMount} from './house-types.js'
import {houseEditor,shapeNotice} from './house-editor.js'
import {steps,partsList,euros,deviceCents} from './purchase.js'
import {threeWayWarning} from './lead-installation.js'
import {sxtWarning,isSXT} from './bank-spec.js'
import {maxStrings,maxWarning,maxPlacement} from './solarbank-max-spec.js'

// Small silhouettes are drawn in the same orientation as the floor plan.
const facades={
 family:'M2 13 14 3l12 10M5 11v12h18V11M12 23v-7h4v7M13 10h2',
 duplex:'M1 12 8 5l6 6 6-6 7 7M3 10v13h22V10M14 11v12M7 23v-6h3v6M18 23v-6h3v6',
 apartment:'M5 23V3h18v20M3 23h22M10 8h1m6 0h1m-8 5h1m6 0h1M12 23v-5h4v5',
 bungalow:'M2 13 7 8h14l5 5ZM4 13v9h20v-9M9 22v-5h3v5M17 17h3'
}
const houseMark=id=>'<svg aria-hidden="true" viewBox="0 0 28 26" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="'+facades[id]+'"/></svg>'
const bankNotice=(n,id)=>'<small data-bank-groups="4">4 parallele MPPT-Gruppen im Spiel'+(id?' · je bis zu '+bankLimit(id)/4+' Module':'')+
 (n>4?' · Y-Stecker '+(n===12?'3→1':n>8?'2→1 und 3→1':'2→1'):' · ohne Y-Stecker')+'</small>'+
 (n>8?'<p class="branchWarning">'+threeWayWarning+'</p>':
  isSXT(id)&&n>4?'<p class="branchWarning">'+sxtWarning+'</p>':'')

export function studio({B,go,ico,badge,H,select,input,actionRow,ongoing,toolbar,mount,owned}){
 const row=(t,v)=>'<div class="trow amount"><span>'+t+'</span><b>'+v+'</b></div>'
 const street=p=>B('street',p.street?'Umfeld ausblenden':'Umfeld einblenden','Trees',p.street?'sel':'')
 function plan(g){
  const p=g.plan,work=p.career,m=mount(p),s=site(p.id),house=houseType(p),n=capacity(p)
  const head='<header><div class="back">'+ico(g.specs?'toHouse':work?'career':'home','ArrowLeft','Zurück')+badge(work?s.title:'Freies Spiel')+'</div>'+toolbar()+'</header>'
  let body,next
  if(!g.specs){
   const sites=PROJECTS.filter(x=>canMount(house.id,x.id))
   const az=directions.some(([k])=>k===p.azimuth)?directions:[...directions,[p.azimuth,((p.azimuth+180)%360)+'°']]
   next=work?go('specs','Module auswählen'):
    '<div class="houseActions">'+go('houseEdit','Dach & Sperrflächen','Scan')+B('specs','Module auswählen','ArrowRight','tertiary')+'</div>'
   body=(work?'':'<div class="housePaths">'+
    B('quickStart',g.adjusting?'Weiterbauen':'Direkt spielen','Play','',!n&&!ready(p))+
    B('houseStudio','Haus gestalten','House')+'</div>')+
    (g.adjusting?'':ongoing(work?'career':'free'))+
    H(work?'Dein Zuhause':house.name,work?s.desc:p.houseDesign?'Eigener Grundriss · '+p.houseDesign.home.length+' Möbel und Geräte':'')+
    '<div class="houseMenu">'+HOUSE_TYPES.map(h=>B('house:'+h.id,houseMark(h.id)+h.name,'',h.id===house.id?'sel':'',work&&!canMount(h.id,p.id))).join('')+'</div>'+
    '<div class="form">'+select('id','Montageort',sites.map(x=>[x.id,x.name]),work||sites.length===1)+
    '<label>Standort'+siteSelect(p.city,'data-param="city"')+'</label>'+sitePicker(p,true)+
    select('facade','Fassade',[['putz','Putz'],['klinker','Klinker'],['holz','Holz']])+
    select('azimuth','Hausausrichtung',az)+'</div>'+
    houseEditor(p,g.houseEditorOpen??(!work||globalThis.matchMedia?.('(min-width: 900px) and (min-height: 840px)').matches))+
    '<label class="budget"><span>Projektbudget</span><output id="budgetReadout">'+num(p.budget)+' €</output>'+
      '<input aria-label="Projektbudget in Euro" type="range" min="0" max="50000" step="1" value="'+p.budget+'" data-param="budget"></label>'+
    actionRow([street(p),B('streetView',g.wide?'Haus zeigen':'Straßenansicht','Map')])
  }else{
   body=H(s.name,parkName(p)+weatherSite(p.city).name+' · '+num(p.budget)+' €')+
    '<div class="form">'+select('model','Modultyp',PANELS.filter(a=>allowsPanel(p,a.id)).map(a=>[a.id,a.name+' '+a.wp+' Wp']))+
    select('count','Module',Array.from({length:panelLimit(p)},(_,i)=>[i+1,(i+1)+' Stück']))+
    input('width','Freie Breite · m',1,widthLimit(p),.01)+input('depth',p.id==='pitch'?'Dachlänge · m':['balcony','wall','fence'].includes(p.id)?'Höhe · m':'Tiefe · m',.6,12,.01)+
    select('tilt','Neigung',m.angles.map(x=>[x,x+'°']),m.angles.length===1)+
    input('demand','Verbrauch · kWh/Jahr',500,20000,1)+input('rate','Strompreis · €/kWh',.01,1,.0001)+'</div>'+
    '<small>'+m.name+' · Raster für '+n+' Module'+(p.scenery?.length?' vor Abzug der Hindernisse':'')+'</small>'+shapeNotice(p)+
    (ready(p)?'':'<p class="warn">Maße prüfen oder die Module im nächsten Schritt frei anordnen.</p>')
   next=go('launch','Frei anordnen','Move',!n&&!ready(p))
  }
  return head+(g.specs?'':compass(p.azimuth))+'<section class="dock chooser plan studio"><div class="studioFields">'+badge(g.specs?'02 · Module und Fläche':'01 · Standort')+body+'</div>'+next+'</section>'
 }
 function parkName(p){return p.id==='park'?'':houseType(p).name+' · '}
 function devices(g){
  const n=g.plan.count,opts=devicesFor(g.plan)
  const price=d=>euros(deviceCents(d.id)/100)
  function microCard(d){
   if(d.id==='bdm600x')return B('dev:'+d.id,'<b>'+d.name+'</b><small>2 Eingänge · 600 VA Dauerleistung · '+price(d)+'</small><small>Für 2 × RENEPV Flex · 650 VA Spitze</small>','Zap','choice')
   return B('dev:'+d.id,'<b>'+d.name+'</b><small>'+d.ports+' Eingänge · '+price(d)+'</small>','Zap','choice')
  }
  const pairs=opts.filter(d=>isMicroPair(d.id))
  const pairCards=pairs.length?badge('Zwei Mikrowechselrichter · ohne Smart Meter')+pairs.map(microCard).join('')+
   '<small>Zusammen auf 800 W begrenzt im Spiel.</small>':''
  function bankCard(d){
   return B('dev:'+d.id,'<b>1 × '+d.name+'</b><small>'+num(d.kwh,3)+' kWh · '+d.ports+' MPPT · '+price(d)+'</small>'+
    (isSXT(d.id)?'<small>4–8 Module · 4 × 625 W DC · 800 W AC'+(d.id==='sxt500pro'?' · im Test bis 2.400 W':'')+'</small>'+
      (n>4?'<small class="branchWarning">Nur im Spiel · Strom und Leistung je Eingang beachten</small>':''):
     '<small>Bis zu '+bankLimit(d.id)+' Module im Spiel</small>'),'BatteryCharging','choice')
  }
  function map0Cards(){
   const units=opts.filter(d=>d.map0&&!d.s1Modules)
   if(!units.length)return ''
   return badge('Huawei · dreiphasig · 2 MPPT')+units.map((inv,index)=>{
    const choices=opts.filter(d=>d.inverterId===inv.id).map(d=>{
     const title=d.s1Modules?d.batteryName.replace('Huawei ',''):'Ohne Speicher'
     const capacity=d.s1Modules?num(d.kwh,1)+' kWh · ':''
     return B('dev:'+d.id,'<b>'+title+'</b><small>'+capacity+price(d)+'</small>',
      d.kwh?'BatteryCharging':'Zap','choice',false,inv.short+' · '+title+' · '+capacity+price(d))
    }).join('')
    return '<details class="map0"'+(!index?' open':'')+'><summary><b>'+inv.short+'</b>'+
     (!index?'<span>Empfohlen</span>':'')+'<small>'+num(inv.watts/1000)+' kW AC · PV bis '+
     num(inv.pvWatts/1000,inv.pvWatts%1000?1:0)+' kWp · '+num(inv.euroEfficiency,1)+' % EU</small></summary>'+choices+'</details>'
   }).join('')
  }
  if(n>4){
   const wp=g.plan.layout.reduce((s,a)=>s+mod(a.model).wp,0)
   const powerBanks=opts.filter(d=>isBankMPPT(d.id))
   const max=opts.find(d=>d.id==='sbmax')
   const maxCard=max?badge('Anker SOLIX · 8–20 Module')+
    B('dev:'+max.id,'<b>'+max.name+'</b><small>7 kWh · 3 MPPT · '+price(max)+'</small>'+
     '<small>'+maxStrings(n)+' simulierte Stränge · ≤ 10 kWp DC · 4,6 kW AC · Festanschluss durch Fachbetrieb</small>'+
     '<small>'+maxPlacement+'</small>','BatteryCharging','choice'):''
   return H('Technik wählen',n+' Module · '+num(wp/1000,2)+' kWp')+maxCard+map0Cards()+pairCards+
    (powerBanks.length?badge('Einzelgerät mit Speicher · 800 W im Spiel')+powerBanks.map(bankCard).join('')+bankNotice(n):'')+
    badge('Stringwechselrichter · '+Math.ceil(n/10)+' '+(n>10?'Stränge':'Strang'))+
    opts.filter(d=>d.strings&&!d.map0&&d!==max).map(d=>B('dev:'+d.id,'<b>'+d.name+'</b><small>'+num(d.watts/1000)+' kW · '+(d.kwh?num(d.kwh,Number.isInteger(d.kwh)?0:1)+' kWh':'ohne Speicher')+' · '+price(d)+'</small>',d.kwh?'BatteryCharging':'Zap','choice')).join('')+
    '<small>'+(opts.some(d=>d.id==='sbmax')?'Smart Meter · nur im Spiel kostenlos. ':'Smart Meter inklusive. ')+(opts.some(d=>d.map0)?'HIT und MB0':'HIT')+' im Spiel mit bis zu 10 Modulen je Strang. Keine Auslegung für reale Anlagen.</small>'+
    B('endTrial','Zurück zur Modulplanung','ArrowLeft','bare')
  }
  function card(d){
   if(n===4&&isBankMPPT(d.id))return bankCard(d)
   if(!d.kwh&&n<=d.ports)return microCard(d)
   if(d.id==='sf2400pro'||d.id==='zen')return B('dev:'+d.id,'<b>'+d.name+'</b><small>'+num(d.kwh,2)+' kWh · 4 MPPT · '+price(d)+'</small>'+
    '<small>'+(d.id==='sf2400pro'?'4 × 750 W DC · 800 W AC · im Test bis 2.400 W':'4 × 660 W DC · 800 W AC')+'</small>','BatteryCharging','choice')
   const tooSmall=n>d.ports,paired=d.acOnly?'HMS-1600-4WB + ':''
   const label=tooSmall?'Nur '+d.ports+' Eingänge':d.acOnly?'AC-Speicher am Hausnetz · PV am HMS':d.ports+' Eingänge'+(d.kwh?' · '+num(d.kwh,3)+' kWh':'')
   return B('dev:'+d.id,'<b>'+paired+d.name+'</b><small>'+label+' · '+price(d)+'</small>',d.kwh?'BatteryCharging':'Zap','choice',tooSmall)
  }
  const limit=opts.some(d=>d.id==='bdm600x')?'600 oder 800 W im Spiel':'800 W Einspeiselimit im Spiel'
  return H('Technik wählen',n+' Module · '+limit)+
   badge('Mikrowechselrichter · ohne Smart Meter')+opts.filter(d=>!d.kwh&&!d.micros).map(card).join('')+pairCards+
   badge('Mit Speicher · Smart Meter inklusive')+opts.filter(d=>d.kwh).map(card).join('')+
   shopLinks+(g.planning?B('endTrial','Zurück zur Modulplanung','ArrowLeft','bare'):'')
 }
 function shop(g){
  const q=g.offer
  return '<section class="dock chooser quote">'+badge('04 · Einkauf')+H('Material prüfen')+planFigures(g)+
   (isBankMPPT(q.model)&&g.plan.count>=4&&!q.rig?bankNotice(g.plan.count,q.model):'')+
   (q.model==='sbmax'?'<small class="branchWarning">'+maxPlacement+' · '+maxWarning+'</small>':'')+
   '<div class="cartRows">'+steps.map((s,i)=>'<div>'+badge(s)+partsList(q,i)+'</div>').join('')+quoteActions(g)+'</div>'+
   row('Projektbudget',euros(q.start/100))+row('Gesamt',euros(q.cents/100))+row('Danach verfügbar',euros(q.left/100))+
   '<label class="approved"><input type="checkbox" data-order="accept" '+(q.checked?'checked':'')+'>Material und Mengen geprüft. Ich verstehe, dass dies nur eine Simulation ist.</label>'+
   (q.left<0?'<p>Budget überschritten. Bitte passe deine Planung an.</p>':'')+
   go('pay','Im Spiel kaufen · '+euros(q.cents/100),'Store',!q.checked||q.left<0)+
   B('backToWires','Plan ändern','ArrowLeft','bare')+'<small>Spielpreise · Keine echte Bestellung oder Montageanleitung</small></section>'
 }
 function dispatch(g){
  return '<section class="dispatch" aria-label="Smartphone"><div class="phoneNotch"></div><div class="dispatchStatus">08:15 <span>5G ▮▮▮</span></div>'+
   '<div class="dispatchIntro">'+badge('Bestellung bestätigt')+H('Neue Nachricht')+'</div>'+
   B('readDispatch','<b>Spedition <time>jetzt</time></b><span>Wir versenden deine Bestellung heute.</span><small>Lieferung ansehen →</small>','Smartphone','dispatchNote')+
   '<div class="dispatchBill">'+row('Module',g.plan.count)+row('Verbleibend',euros(g.receipt.left/100))+'</div></section>'
 }
 const sceneNames=['Anfahrt','Heckklappe öffnen','Paletten übernehmen','Hebebühne senken','In den Hof fahren','Lieferung prüfen']
 function unloading(t){return sceneNames[t>=1?5:t>=.453?4:t>=.366?3:t>=.25?2:t>=.162?1:0]}
 function dock(g,reviewing=false){
  const t=g.arrival,q=g.receipt,opened=g.openTarget||0
  if(t<1)return '<section class="cinema"><div class="truckProgress" id="arrivalBar" style="width:'+100*t+'%"></div><div><b id="arrivalText">'+unloading(t)+'</b><small>Restbudget '+euros(q.left/100)+'</small></div>'+
    ico('freeze',g.delay?'Play':'Pause',g.delay?'Abspielen':'Anhalten')+B('rate',(g.pace||1)+'×','','bare')+B('arrived','Zum Auspacken','ChevronRight','bare')+'</section>'
  const active=g.freightView??opened
  // The invoice counts ordered modules. The four steps count packages,
  // even when different module models share the same pallet.
  const count=q.items.reduce((n,item)=>item.group===0?n+item.qty:n,0)||g.plan.count
  const quantity=count+(count===1?' Modul':' Module')
  const parcels=[quantity,...steps.slice(1)]
  const views=['Übersicht',...parcels].map((title,i)=>B('parcel:'+i,i?String(i):'Alle','',
   (i===active?'sel ':'')+(i&&g.opening>=i?'done':''),false,i?i+' · '+title:title)).join('')
  const lines=active?q.items.map((item,i)=>{
   if(item.group!==active-1)return ''
   const qty=num(item.qty,item.qty%1?1:0)+(item.measure?' '+item.measure:' ×')
   const price=item.meter?'inklusive':item.cents===0?'im Set':euros(item.cents/100)
   return B('goods:'+i,'<span>'+qty+' '+item.label+'</span><b>'+price+'</b>','',i===g.freightRow?'sel':'',g.opening<active)
  }).join(''):parcels.map((s,i)=>B('parcel:'+(i+1),'<span>'+(i+1)+' · '+s+'</span><b>'+
   (g.opening>i&&g.opening<i+1?'öffnet …':g.opening>=i+1?'offen':'verpackt')+'</b>')).join('')
  return '<section class="dock unload">'+badge('05 · Wareneingang · Pakete '+Math.floor(g.opening)+' / 4')+
   '<div class="parcelViews">'+views+ico('parcel:'+active,'Focus','Ansicht zurücksetzen (F)')+'</div>'+
   H(active===1?'<span data-panel-count="'+count+'">'+quantity+'</span>'+(count>1?' im Stapel':''):active?steps[active-1]:'Alle Pakete')+
   '<div class="parcelRows">'+lines+'</div>'+
   (opened===0?row('Restbudget',euros(q.left/100)):'')+
   (opened===4?go('secure',reviewing?'Lieferung prüfen …':'Montage starten','ArrowRight',g.opening<4||reviewing):go('unbox',parcels[opened]+' auspacken','ArrowUpFromLine',g.opening<opened))+
   (opened===0?B('replay','Anlieferung noch einmal ansehen','Repeat2','bare'):'')+'</section>'
 }
 return {dock,shop,plan,devices,unloading,street,dispatch}
}
