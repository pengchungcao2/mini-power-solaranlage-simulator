import {farmCapacity,farmCost,maxGroups} from './solar-park.js'

const months='Januar Februar März April Mai Juni Juli August September Oktober November Dezember'.split(' ')
const views=['Übersicht','Technik','PV-Feld']
const whole=new Intl.NumberFormat('de-DE',{maximumFractionDigits:0})
const decimal=new Intl.NumberFormat('de-DE',{maximumFractionDigits:2})
const n=x=>whole.format(x)
const points=x=>Math.abs(x)<1e10?n(x):decimal.format(x/1e9)+' Mrd.'
const quantity=x=>x>=1e9?decimal.format(x/1e9)+' Mrd.':x>=1e7?decimal.format(x/1e6)+' Mio.':n(x)
function scaled(value,unit){
 const prefixes=['k','M','G','T','P']
 let i=0
 while(value>=1000&&i<prefixes.length-1){value/=1000;i++}
 return decimal.format(value)+' '+prefixes[i]+unit
}
const energy=x=>scaled(x,'Wh')
const paths={
 back:'M19 12H5m7-7-7 7 7 7',
 camera:'M9 5h6l2 3h4v11H3V8h4zM15 13a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
 wide:'M8 4H4v4m12-4h4v4M4 16v4h4m12-4v4h-4',
 panel:'M3 5h18v14H3zM14 5v14',
 cycle:'M5 9a7.5 7.5 0 0 1 13-2l2 2m0-5v5h-5M4 15l2 2a7.5 7.5 0 0 0 13-2M4 20v-5h5',
 wrench:'M14 5a5 5 0 0 0-5 6l-6 6a2.8 2.8 0 0 0 4 4l6-6a6 6 0 0 0 7-7l-4 4-4-4 3-3z',
 next:'M5 12h14m-6-6 6 6-6 6'
}
const icon=key=>'<svg aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="'+paths[key]+'"/></svg>'
const art={
 2:'<path fill="#486888" d="M12 27h4v11h-4zm22-2h4v13h-4z"/><path fill="#235690" stroke="#bce6ff" stroke-width="1.7" d="M11 8h33l-7 22H4z"/><path stroke="#8dc4e0" d="M22 8l-7 22M33 8l-7 22M8 19h32"/><path stroke="#ffcd69" stroke-width="2" d="M7 39h14m8 0h14"/>',
 4:'<path fill="#a4bdc9" d="M10 7l19-4 10 5v32l-19 4-10-6z"/><path fill="#e1eff0" d="M10 7l10 5 19-4-10-5z"/><path fill="#c6d9e1" d="M20 12l19-4v32l-19 4z"/><path fill="#294556" d="M23 15l13-3v20l-13 3z"/><path stroke="#67efd2" stroke-width="2" d="M26 19l7-1"/><path stroke="#64829a" d="M24 39l11-3"/>',
 5:'<path fill="#8397a8" d="M2 14l32-7 12 6v21l-32 7-12-7z"/><path fill="#dbe6ed" d="M2 14l32-7 12 6-32 8z"/><path fill="#c0d3dd" d="M14 21l32-8v21l-32 7z"/><path stroke="#6b859a" d="M20 20v19m6-21v20m6-21v19m6-21v20"/><path stroke="#28485b" stroke-width="2.1" d="M5 20l6 3m-6 2 6 3m-6 2 6 3"/>'
}
const products=[
 [2,'PV-Feld','SUN2000-330KTL-H1','groups'],
 [4,'Speicherschrank','LUNA2000-215-2S10','cabinets'],
 [5,'Speichercontainer','LUNA2000-2.0MWH-2H1','containers']
]
function purchase(f,watts,batch,[option,name,model,prop]){
 const cost=farmCost(f,option,batch),full=!Number.isFinite(cost)||f[prop]+batch>maxGroups,locked=full||cost>f.budget
 const specs=option===2?'600 Module · '+scaled(600*watts/1000,'Wp'):option===4?'215 kWh · 108 kW':'2.032 kWh · 1 MW'
 const label=n(batch)+' × '+name+' kaufen · '+(full?'Mengenlimit':n(cost)+' Spielpunkte')+' · Bestand '+n(f[prop])
 return '<button class="sp-buy" data-do="park-'+option+'" aria-label="'+label+'" title="'+label+' · Huawei '+model+'"'+(locked?' disabled':'')+'>'+
  '<svg viewBox="0 0 48 48" aria-hidden="true">'+art[option]+'</svg>'+
  '<span><strong>'+name+'</strong><small>'+specs+'</small><small class="sp-model">Huawei '+model+'</small></span>'+
  '<span class="sp-price">'+(full?'Mengenlimit':points(cost)+' P.')+'<small>'+(locked&&!full?'Zu wenig Punkte':'Bestand '+quantity(f[prop]))+'</small></span></button>'
}
function service(f){
 const cost=farmCost(f,3),healthy=f.health>=1,locked=healthy||!Number.isFinite(cost)||f.budget<cost
 return '<button class="sp-service" data-do="park-3"'+(locked?' disabled':'')+'>'+icon('wrench')+
  '<span>Zustand '+n(100*f.health)+' %<i><i style="width:'+Math.min(100,Math.max(0,100*f.health))+'%"></i></i></span>'+
  '<b>'+(healthy?'Gewartet':'Wartung · '+points(cost)+' P.')+'</b></button>'
}
function ledger(f,watts,previous){
 const line=(label,value)=>'<div><span>'+label+'</span><b>'+value+'</b></div>'
 const sum=(label,quantity)=>line(label,energy(quantity))
 const count=600*f.groups
 return '<div class="sp-ledger">'+
  (previous?'<strong>'+previous+' · letzte Abrechnung</strong>'+sum('Solarertrag (AC)',f.lastPV)+sum('Verkauft',f.lastSold)+
   sum('Speicherentladung',f.lastDischarge)+sum('Abgeregelt',f.lastLoss)+line('Erlös',points(f.lastRevenue)+' P.'):
   '<strong>Erste Abrechnung noch offen</strong>')+
  '<small>Von 19 bis 23 Uhr bringt der Verkauf 0,23 Punkte pro kWh, sonst 0,08. Speicher verschieben Überschüsse in den Abend.</small>'+
  '<strong>Seit Betriebsbeginn</strong>'+sum('Solarertrag (AC)',f.generated)+sum('Verkauft',f.sold)+
  line('Verkaufserlöse',points(f.revenue)+' P.')+line('Ausbau und Wartung',points(f.spent)+' P.')+
  '<strong>Im Betrieb</strong>'+line('Speicherladung',energy(f.stored)+' / '+energy(farmCapacity(f)))+
  line(n(count)+' Module à '+n(watts)+' Wp',scaled(count*watts/1000,'Wp'))+
  line('Wechselrichter (AC)',scaled(300*f.groups,'W'))+line('Netzlimit',scaled(150*f.groups,'W'))+
  products.map(([,,model,prop])=>line('Huawei '+model,n(f[prop])+' ×')).join('')+
  '<small>Ein Feld umfasst 600 Module und einen Wechselrichter. Das Musterfeld zählt nicht zusätzlich.</small></div>'
}

export function parkUI(g,watts){
 const f=g.farm,page=g.parkTab===1?1:0,view=g.parkView||0,next=(view+1)%3
 const batch=g.parkBatch||1,month=months[f.month]
 const previous=f.years||f.month?months[(f.month+11)%12]:''
 const partial=Math.max(f.groups,f.cabinets,f.containers)>16
 const controls='<div id="parkControls">'+
  (partial?'<small class="sp-cut">Ausschnitt · '+views[view]+'</small>':'')+
  '<button data-do="summary" aria-label="Zur Bilanz des Musterfelds" title="Zur Bilanz des Musterfelds">'+icon('back')+'</button>'+
  '<button data-do="park-view" title="Ansicht wechseln · '+views[next]+'">'+icon('camera')+views[next]+'</button>'+
  '<button data-do="park-fold" aria-controls="parkDesk" aria-expanded="'+!g.parkFold+'">'+icon(g.parkFold?'panel':'wide')+(g.parkFold?'Verwalten':'Nur Park')+'</button></div>'
 if(g.parkFold)return controls
 const tab=(i,text)=>'<button data-do="park-tab" aria-pressed="'+(page===i)+'"'+(page===i?' disabled':'')+'>'+text+'</button>'
 return controls+'<section id="parkDesk" data-page="'+page+'" aria-label="Solarpark verwalten">'+
  '<div class="sp-top"><div><small>Jahr '+n(f.years+1)+'</small><strong>'+month+'</strong></div>'+
   '<div title="'+n(f.budget)+' Spielpunkte"><small>Spielpunkte</small><strong>'+points(f.budget)+'</strong></div></div>'+
  '<div class="sp-stats"><span title="'+n(600*f.groups)+' Module">'+quantity(600*f.groups)+' Module</span><span>'+scaled(600*f.groups*watts/1000,'Wp')+'</span><span>'+energy(farmCapacity(f))+'</span></div>'+
  '<div class="sp-tabs">'+tab(0,'Ausbau')+tab(1,'Bilanz')+
   (page?'':'<button data-do="park-batch" title="Kaufmenge wechseln" aria-label="Kaufmenge wechseln, aktuell '+batch+'">'+icon('cycle')+n(batch)+' ×</button>')+'</div>'+
  '<div class="sp-scroll" tabindex="0">'+(page?ledger(f,watts,previous):
   products.map(item=>purchase(f,watts,batch,item)).join('')+service(f))+'</div>'+
  (previous&&!page?'<div class="sp-last"><span>'+previous+' · '+energy(f.lastSold)+' verkauft</span><b>+'+points(f.lastRevenue)+' P.</b></div>':'')+
  '<div class="sp-actions"><button data-do="park-1">'+month+' abrechnen'+icon('next')+'</button>'+
  '<button data-do="park-6" title="Bis einschließlich Dezember abrechnen">Bis Jahresende</button></div></section>'
}

// setPhase can precede DOM replacement. Match the panel breakpoints for
// the first camera frame, then measure the actual clear rectangle.
export function parkViewport(g){
 const w=window.innerWidth,h=window.innerHeight
 const desk=document.getElementById('parkDesk')?.getBoundingClientRect()
 const controls=document.getElementById('parkControls')?.getBoundingClientRect()
 const top=document.querySelector('[data-phase=park] #ui > header')?.getBoundingClientRect().bottom??56
 const bottom=w<568||w<=h
 const folded=g?!!g.parkFold:!desk&&!!controls
 const width=w<=940?Math.min(330,Math.max(268,w*.41)):Math.min(390,Math.max(320,w*.29))
 const right=folded||bottom?w:desk?.left??w-width-12
 const foot=folded||!bottom?h:desk?.top??h-Math.min(440,h*.51)
 const edge=controls&&!!desk!==folded?controls.top:foot-56
 return [0,top/h,Math.max(.4,(right-6)/w),Math.max((top+60)/h,(edge-5)/h)]
}
