import {outletWorld,outletName} from './ac-outlet.js'
import {pdfDocument,wrap} from './report-pdf.js'
import {operationEconomics,comparisonEconomics} from './economics.js'
import {retrofitOptions,tigoQuote} from './retrofit.js'
import {appliances,operationYear,operationYearDays} from './operation.js'
import {weatherSite,weatherSource,siteCoordinates} from './weather-site-ui.js'
import {GAME_PV_FACTOR} from './yield-factor.js'
import {site,mod,device,retrofitCapacity,initialHubs} from './rules.js'
import {acStorage} from './ac-retrofit.js'
import {houseType} from './house-types.js'
import {Vector3} from 'three'
import {surfaces,shellMetrics,wallObstacles} from './surfaces.js'
import {installedPose,installedDevice} from './retrofit-layout.js'
import {installedPanel,panelTerminal} from './lab-spatial.js'
import {wiring,groupedInputs,savedRun} from './wiring.js'
import {threeWayWarning} from './lead-installation.js'
import {dimensions,exclusionArea,props} from './parcel.js'
import {footprint,gap,rowGap,pinned} from './layout.js'
import {MOUNTS} from './mounts.js'
import {tally} from './assembly.js'
import {ballast,preparation} from './construction.js'
import {retrofitSurface} from './retrofit-surfaces.js'
import {installedMeter,meterFor} from './smart-meter.js'
import {history,packs,retrofitTowers,retrofitParallel} from './retrofit-towers.js'
import {designEnergy} from './house-design.js'
import {interiorFinish} from './house-finishes.js'
import {furniture,titleFor,watts,isOn,roomOf,size} from './room-plan.js'

const ink='133447',soft='466377',green='017567',light='E4F4EF',grey='F1F6F8',gold='FFBE4F'
const na='k. A.',valid=Number.isFinite,pad=n=>String(n).padStart(2,'0')
const num=(n,d=2)=>valid(n)?n.toLocaleString('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}):na
const fmt=(n,unit,d=2)=>valid(n)?num(n,d)+' '+unit:na
const euros=n=>fmt(n,'€'),amount=cents=>valid(cents)?euros(cents/100):na
const kwh=n=>fmt(n,'kWh'),pct=(n,d)=>valid(n)&&d>0?fmt(n/d*100,'%',1):na
const clock=m=>pad(Math.floor(m/60))+':'+pad(m%60)
const stamp=s=>s?[pad(s.date),pad(s.month+1),operationYear(s)].join('.')+' · '+clock(s.minute)+' Uhr':'Beginn nicht erfasst'
const qty=(n,u)=>valid(n)?num(n,n%1?2:0)+(u?' '+u:''):na

// A4, in points. Reserve the footer on every page, including overflow from
// large installations. A row is kept intact with its column labels.
function reportLayout(city,date){
 const doc=pdfDocument(),{rect,text}=doc
 let y,title,sub,section=0,continuation=0
 function page(){
  doc.page()
  rect(0,0,595,6,green)
  for(let i=0;i<4;i++)rect(40+(i%2)*9,28+Math.floor(i/2)*9,7,7,i===1?gold:green)
  text(64,40,'MINI POWER',11,true,ink)
  text(144,40,'/   SOLARANLAGE SIMULATOR 2027',9,true,soft)
  text(555,40,pad(section)+'    /    '+city,10,true,green,'right')
  text(40,84,title,25,true,ink)
  if(continuation++)text(555,82,'Fortsetzung '+(continuation-1),9,true,soft,'right')
  text(40,105,sub,10,false,soft,'left',515)
  y=128
 }
 function start(name,detail){
  title=name;sub=detail;section++;continuation=0;page()
 }
 function space(h){
  if(y+h>779){page();return true}
  return false
 }
 function heading(name,next=42){
  space(30+next)
  text(40,y+14,name,13,true,ink)
  y+=25
 }
 function note(s){
  const lines=wrap(s,515,9.5)
  space(lines.length*14+10)
  for(const line of lines){text(40,y+10,line,9.5,false,soft);y+=14}
  y+=8
 }
 function numbers(rows){
  for(const [name,value,rname,rvalue] of rows){
   space(25)
   for(const [x,k,v] of [[40,name,value],[306,rname,rvalue]]){
    if(!k)continue
    rect(x,y+21,249,.6,'D4E1E7')
    text(x,y+14,k,10,false,soft,'left',136)
    text(x+249,y+14,v,10.5,true,ink,'right',110)
   }
   y+=25
  }
  y+=14
 }
 function total(name,value){
  space(36)
  rect(40,y,515,27,light)
  text(49,y+18,name,10,true,green)
  text(546,y+18,value,10.5,true,green,'right')
  y+=36
 }
 function table(headers,widths,rows,right=[],tail=0,compact=false){
  function draw(data,height,bg,size,bold,col){
   if(bg)rect(40,y,515,height,bg)
   let x=40
   data.forEach((lines,i)=>{
    const end=right.includes(i)
    lines.forEach((line,j)=>text(end?x+widths[i]-7:x+7,y+14+12*j,line,size,bold,col,end?'right':'left',widths[i]-14))
    x+=widths[i]
   })
   y+=height
  }
  const header=()=>draw(headers.map(x=>[x]),22,ink,9,true,'FFFFFF')
  rows.forEach((row,i)=>{
   const data=row.map((v,k)=>wrap(v,widths[k]-14,9.5))
   const h=Math.max(...data.map(x=>x.length))*12+(compact?8:10)
   if(space(h+(i===0?22:0)+(i===rows.length-1?tail:0))||!i)header()
   draw(data,h,i%2?null:grey,9.5,false,ink)
  })
  y+=6
 }
 function finish(){
  for(let i=0;i<doc.count;i++){
   doc.select(i)
   rect(40,791,515,.7,'BCCED6')
   text(40,811,'Energiebericht   /   Simulation   /   '+date,9,false,soft)
   text(555,811,'Seite '+(i+1)+' von '+doc.count,9,true,ink,'right')
  }
  return doc.finish('Mini Power · Energiebericht · '+city)
 }
 return {start,note,numbers,heading,total,table,finish,rect,text,space,path:doc.path,clip:doc.clip,get y(){return y},set y(v){y=v}}
}

function overview(r,s,e,cap,rate,days){
 const {start,heading,note,numbers,text,rect}=r
 start('Energiebericht',stamp(s.start)+'    bis    '+stamp(s))
 const minutes=s.start&&valid(s.start.minute)?s.days*1440+s.minute-s.start.minute:null
 const duration=minutes!=null?Math.floor(minutes/1440)+' T. '+clock(minutes%1440)+' Std.':'Tag '+(s.days+1)
 rect(40,r.y,515,84,ink)
 const top=[['PV-Erzeugung',kwh(s.ac)],['Stromkosten gespart',euros(e.saved)],['Autarkiegrad',pct(s.used,s.load)]]
 top.forEach(([label,value],i)=>{
  const x=56+i*175
  text(x,r.y+25,label,10,true,'CFE5E8')
  text(x,r.y+57,value,18,true,i===1?gold:'FFFFFF','left',155)
 })
 r.y+=107
 heading('Strombedarf des Haushalts')
 text(555,r.y-11,kwh(s.load),12,true,ink,'right')
 let x=40
 const sources=[['Eigenversorgung',s.used,green],['Netzbezug',s.grid,'526F96'],['Ungedeckt',s.shortfall,gold]]
 rect(40,r.y,515,11,grey)
 sources.forEach(([label,n,color],i)=>{
  const w=s.load>0?515*n/s.load:0
  rect(x,r.y,w,11,color);x+=w
  rect(40+175*i,r.y+25,7,7,color)
  text(52+175*i,r.y+32,label,9,false,soft)
  text(52+175*i,r.y+49,kwh(n),11,true,ink)
 })
 r.y+=72
 heading('Photovoltaik und Speicher')
 numbers([
  ['PV-Eigenverbrauch',kwh(s.ac-s.feed),'Einspeisung',kwh(s.feed)],
  ['Direktverbrauch',kwh(valid(s.discharged)?Math.max(0,s.used-s.discharged):null),'Eigenverbrauchsquote',pct(s.ac-s.feed,s.ac)],
  ...(cap>0?[['Speicherladung',kwh(s.charged),'Speicherentladung',kwh(s.discharged)],
   ['Ladezustand',pct(s.stored,cap),'Gespeichert',kwh(s.stored)],
   ['Anfangsbestand',kwh(s.initialStored),'Speicherverluste',kwh(s.loss)]]:[]),
 ])
 note('Der Eigenverbrauch umfasst Direktverbrauch und Speicherladung. Die Eigenversorgung umfasst Direktverbrauch und Entladung. Der Autarkiegrad bezieht sich auf den gesamten Strombedarf.')
 heading('Kosten und Amortisation')
 numbers([
  ['Simulationsdauer',duration,'Strompreis',fmt(rate,'€/kWh',4)],
  ['Kosten für Netzstrom',euros(valid(rate)?s.grid*rate:null),'Investition',euros(e.investment)],
  ['Ersparnis bisher',euros(e.saved),'Saldo nach Investition',euros(e.net)],
  ['Prognose pro Jahr',euros(e.annual),'Amortisationsdauer',fmt(e.payback,'Jahre',1)],
  ['Voraussichtlich noch',fmt(e.remaining,'Jahre',1),'Amortisiert',e.paid==null?na:!e.paid?'Nein':e.paybackDay?'Ja, an Tag '+e.paybackDay:'Ja'],
  ...(e.firstPayback?[['Erstmals amortisiert','Tag '+e.firstPayback.day,'Damals investiert',euros(e.firstPayback.investment)]]:[])
 ])
 note('Ersparnis = Eigenversorgung × Strompreis. Prognose für '+days+' Tage mit aktueller Anlage und heutigem Verbrauch. Amortisationsdauer = Investition / Jahresersparnis. Alle Werte sind simuliert. „k. A.“ steht für fehlende Angaben.')
}

function projectionPage(r,g,value,days){
 const station=weatherSite(g.plan.city)
 const {rect,text,path}=r
 r.start('Jahresprognose',days+' Tage ab Modellstart   ·   Aktuelle Anlage und heutige Geräteeinstellungen   ·   Monatswerte in kWh')
 if(!value){r.note('Mit den verfügbaren Angaben lässt sich keine Jahresprognose berechnen.');return}
 const {months,ac,load,grid,used,annual,rate,feed}=value
 const names=['Jan','Feb','Mär','Apr','Mai','Jun','Jul','Aug','Sep','Okt','Nov','Dez']
 const summary=[['PV-Erzeugung',kwh(ac)],['Netzbezug',kwh(grid)],['Ersparnis',euros(annual)]]
 rect(40,r.y,515,55,ink)
 summary.forEach(([label,n],i)=>{
  text(52+i*172,r.y+17,label,9.5,true,'D3E5EB')
  text(52+i*172,r.y+41,n,16,true,i===2?gold:'FFFFFF','left',149)
 })
 r.y+=77
 rect(40,r.y-7,10,8,'5E91B5')
 text(56,r.y,'PV-Erzeugung',9.5,true,ink)
 rect(172,r.y-7,10,8,green)
 text(188,r.y,'Vermiedener Netzbezug',9.5,true,ink)
 text(555,r.y,'Monatsvergleich in kWh',9.5,false,soft,'right')
 const peak=Math.max(1,...months.flatMap(m=>[m.ac,m.used]))
 const mag=10**Math.floor(Math.log10(peak))
 const max=Math.ceil(peak/mag*2)/2*mag
 const y=r.y+115
 for(let k=0;k<=2;k++){
  const h=46*k
  text(77,y+3-h,num(max*k/2,max<10?1:0),9,false,soft,'right')
  path([[83,y-h],[555,y-h]],'CDDFE4',.6)
 }
 months.forEach((m,i)=>{
  const x=83+472/12*(i+.5)
  for(const [n,dx,color] of [[m.ac,-11,'5E91B5'],[m.used,1,green]]){
   const h=n/max*92
   rect(x+dx,y-h,10,h,color)
  }
  text(x,y+15,names[i],9,true,ink,'center')
 })
 r.y=y+30
 const row=(name,m,saved)=>[name,...[m.ac,m.load,m.used,m.grid,m.feed].map(n=>num(n,1)),euros(saved)]
 r.table(['Monat','Erzeugt','Bedarf','Vermieden','Netzbezug','Einspeisung','Ersparnis'],
  [54,67,65,75,78,82,94],[...months.map((m,i)=>row(names[i],m,m.saved)),row('Jahr',{ac,load,used,grid,feed},annual)],[1,2,3,4,5,6],0,!!value.kwh)
 r.note('Deckung des Strombedarfs   '+pct(used,load)+'   ·   Netzstrom ohne Anlage   '+euros(load*rate)+'   ·   Mit Anlage   '+euros(grid*rate))
 const weather={clear:'klar',cloudy:'bewölkt',rain:'Regen (bewölkt)',snow:'leichte Schneedecke',normal:'Auto'}[value.weather]??na
 const battery=value.kwh?(fmt(value.kwh,'kWh',3)+' Speicher'+(value.mode==='direct'?' (inaktiv)':' mit '+pct(value.reserve,1)+' Reserve')):'ohne Speicher'
 r.note(weatherSource({city:g.plan.city,weather:value.weather})+' · '+siteCoordinates(station)+' · '+weather+'   ·   AC-Limit   '+fmt(value.watts,'W',0))
 r.note(battery+'   ·   Grundlast '+fmt(value.demand,'kWh je 365 Tage',0)+' plus Geräte   ·   '+fmt(rate,'€/kWh',4))
 r.note('PV-Faktor '+num(GAME_PV_FACTOR,3)+' für neue Erträge. Monatswerte erst nach der Summe gerundet. Frühere Zählerstände bleiben erhalten.'+
  (g.plan.acStorage?' Nur AC-Überschuss lädt den Speicher. Entladestrom zählt zum Eigenverbrauch.':
   value.kwh?' Die PV-Erzeugung enthält die direkte Batterieladung. Das AC-Limit gilt am Hausnetz.':''))

}

// Same coordinates as the installation editor. Width and depth refer to
// the editable work area, which is deliberately smaller than the roof.
const mm=n=>num(n*1000,0),pair=(a,b)=>mm(a)+' × '+mm(b)
const xyz=p=>[p.x,p.y,p.z].map(x=>num(x,3)).join(' / ')
const red='A13F2C',blue='194B72'
function fields(g){
 const p=g.plan,areas=new Map()
 for(const [index,slot] of (p.layout??[]).entries()){
  const id=slot?.site??p.id,model=g.built?.[index]?.model??slot?.model
  if(!mod(model)||![slot?.u,slot?.v,slot?.yaw??0].every(valid))continue
  if(!areas.has(id)){
   const a=retrofitSurface(p,id)
   if(!a||!(a.width>0&&a.depth>0))continue
   areas.set(id,{...a,layout:[],blocks:[]})
  }
  const area=areas.get(id),item={...slot,model,index}
  const f=footprint(area,item)
  area.layout.push({...item,shape:f,rightSpan:f.u,verticalSpan:f.h})
 }
 // Keep object IDs stable between plan views and the inventory. Account for
 // elements on an inactive face too, e.g. the rear half of a pitched roof.
 const objects=[]
 for(const item of p.scenery??[]){
  if(!props[item.kind]?.roof)continue
  const n=objects.length+1,record={id:'H'+n,item,label:props[item.kind].label,...dimensions(item)}
  objects.push(record)
  for(const area of areas.values()){
   const box=exclusionArea(area,item)
   if(!box||Math.abs(box.u)*2>area.width+box.w||Math.abs(box.v)*2>area.depth+box.h)continue
   const x=(area.width-box.w)/2+box.u,y=(area.depth-box.h)/2-box.v
   area.blocks.push({...record,x,y,w:box.w,h:box.h})
   record.visible=true
  }
 }
 const wall=areas.get('wall')
 if(wall){
  const wx=shellMetrics(p)
  for(const b of wallObstacles(p,wx).wall){
   const x=b.x+(wall.width-b.w)/2,y=wx.wallY+wall.depth-b.y-b.h/2
   if(x+b.w<=0||x>=wall.width||y+b.h<=0||y>=wall.depth)continue
   wall.blocks.push({id:'F'+(wall.blocks.length+1),label:b.kind==='door'?'Tür':'Fenster',x,y,w:b.w,h:b.h})
  }
 }
 return {areas:[...areas.values()],other:objects.filter(o=>!o.visible)}
}

// Convert local axes (right, uphill) to the page (right, down). A tilted
// panel on the ground uses the planner's projected support footprint.
function footprintPath(slot,x,y){
 const {w,v,c,s}=slot.shape
 return [[-1,-1],[1,-1],[1,1],[-1,1]].map(([i,j])=>[
  x(slot.u+(i*w*c-j*v*s)/2),y(slot.v+(i*w*s+j*v*c)/2)
 ])
}
function drawField(r,a){
 const {rect,text,path}=r,top=r.y
 const plotHeight=277-Math.min(63,Math.max(0,a.blocks.length-1)*21)
 const scale=Math.min(440/a.width,plotHeight/a.depth)
 const w=a.width*scale,h=a.depth*scale,l=315-w/2,t=top+31
 const x=u=>315+u*scale,y=v=>t+h/2-v*scale
 rect(40,top,515,h+50,grey)
 const guide=(x1,y1,x2,y2)=>{
  path([[x1,y1],[x2,y2]],soft,.6)
  for(const [u,v] of [[x1,y1],[x2,y2]])path([[u-2.5,v+2.5],[u+2.5,v-2.5]],soft)
 }
 guide(l,t-15,l+w,t-15)
 rect(285,t-22,60,14,grey);text(315,t-12,mm(a.width)+' mm',9,true,ink,'center')
 guide(l-23,t,l-23,t+h)
 rect(l-51,t+h/2-7,55,14,grey)
 text(l-24,t+h/2+3,mm(a.depth)+' mm',9,true,ink,'center')
 path([[l,t],[l+w,t],[l+w,t+h],[l,t+h]],'96AFBE',.8,'FFFFFF')
 r.clip(l,t,w,h,()=>{
  for(let i=1;i<a.width;i++)path([[l+i*scale,t],[l+i*scale,t+h]],'DFE9ED',.5)
  for(let i=1;i<a.depth;i++)path([[l,t+i*scale],[l+w,t+i*scale]],'DFE9ED',.5)
  for(const b of a.blocks){
   const x1=l+b.x*scale,x2=x1+b.w*scale,y1=t+b.y*scale,y2=y1+b.h*scale
   path([[x1,y1],[x2,y1],[x2,y2],[x1,y2]],red,1,'FBE7DB')
   path([[x1,y1],[x2,y2]],'CC8B72',.7)
   path([[x1,y2],[x2,y1]],'CC8B72',.7)
   if(b.w*scale>=16&&b.h*scale>=12)text((x1+x2)/2,(y1+y2)/2+3,b.id,9,true,red,'center',b.w*scale-1)
  }
  for(const slot of a.layout){
   const poly=footprintPath(slot,x,y),cx=x(slot.u),cy=y(slot.v)
   path(poly,'FFFFFF',.85,blue)
   const mid=(i,j,f)=>poly[i].map((n,k)=>n+(poly[j][k]-n)*f)
   for(const f of [.25,.5,.75])path([mid(0,1,f),mid(3,2,f)],'477895',.55)
   path([mid(0,3,.5),mid(1,2,.5)],'477895',.55)
   const size=Math.min(12,Math.min(slot.shape.w,slot.shape.v)*scale*.53)
   const label=String(slot.index+1)
   rect(cx-size*.74,cy-size*.56,size*1.48,size*1.12,blue)
   text(cx,cy+size*.34,label,size,true,'FFFFFF','center')
  }
 })
 r.y=top+h+60
}

function fieldPage(r,a){
 const slots=a.layout,pitch=a.id==='pitch',ground=['flat','garden','park'].includes(a.id)
 const count=slots.length,power=slots.reduce((n,m)=>n+mod(m.model).wp,0)
 const axis=pitch?'Schräglänge':ground?'Tiefe':'Höhe'
 r.start('Belegungsplan · '+(site(a.id)?.name??a.id),count+(count===1?' Modul':' Module')+'   ·   '+fmt(power,'Wp',0)+'   ·   Breite × '+axis+'   '+pair(a.width,a.depth)+' mm   ·   '+fmt(a.width*a.depth,'m²'))
 drawField(r,a)
 const edge=(axis,half,size,sign)=>mm(Math.min(...slots.map(s=>half+sign*s[axis]-s[size]/2)))
 const sides=[edge('u',a.width/2,'rightSpan',1),edge('u',a.width/2,'rightSpan',-1)]
 const ends=[edge('v',a.depth/2,'verticalSpan',-1),edge('v',a.depth/2,'verticalSpan',1)]
 r.note('Montagefläche mit 1-m-Raster. Blau zeigt die Modulplätze'+(ground?' einschließlich Aufstellfläche':'')+'. Freier Rand links / rechts '+sides.join(' / ')+' mm, oben / unten '+ends.join(' / ')+' mm.')
 const tilt=a.tilt*Math.PI/180
 if(pitch)r.note('Dachneigung '+fmt(a.tilt,'°',1)+'   ·   Horizontale Tiefe '+mm(a.depth*Math.cos(tilt))+' mm   ·   Höhenunterschied '+mm(a.depth*Math.sin(tilt))+' mm')
 const mount=MOUNTS[a.id==='park'?'garden':a.id]
 const rows=[]
 for(const key of new Set(slots.map(s=>s.model))){
  const m=mod(key),n=slots.filter(s=>s.model===key).length
  const kit=key==='flex'?MOUNTS.fence:mount
  rows.push([m.name+' '+m.wp+' Wp · '+m.kind,String(n),pair(m.l,m.h)+' × '+mm(m.th),kit?.name??na])
 }
 r.table(['Modultyp','Stück','L × B × D (mm)','Befestigung'],[160,45,138,172],rows,[1])
 r.note('Planungsraster im Spiel   ·   Neigung '+fmt(a.tilt,'°',1)+'   ·   Fuge '+mm(gap(a))+' mm'+(pinned(a)?'':'   ·   Reihenabstand '+mm(rowGap(a))+' mm'))
 if(a.blocks.length){
  r.heading('Hindernisse und Sperrflächen',60)
  r.table(['Nr.','Typ','B × H (mm)','Von links (mm)','Von oben (mm)'],[43,122,108,119,123],
   a.blocks.map(b=>[b.id,b.label,pair(b.w,b.h),mm(b.x),mm(b.y)]),[2,3,4],78)
  r.note('Die gekreuzten Rechtecke markieren belegte Bereiche. Maße ab der linken oberen Ecke der Montagefläche. Negative Werte kennzeichnen Überstände.')
 }
 r.note('Maße und erforderliche Freiräume vor Ort prüfen. Die Skizze enthält keine Messreserve und ersetzt keine statische, elektrische oder bauliche Freigabe.')
}

// Consume the assembly tasks once per connected rail run. Hardware on
// retrofitted surfaces is counted here even when sold in a set. No prices.
function fastening(a){
 const t=tally(a)
 if(a.id==='balcony'&&a.model!=='flex'){
  t.hooksJ=t.short=2*a.layout.length
  if(a.tilt!==90)t.brace=2*a.layout.length
 }
 if(a.id==='pitch'||ballast(a)){
  const done=new Set()
  for(let i=0;i<a.layout.length;i++){
   if(done.has(i))continue
   const job={plan:a,pick:i,prep:{step:0}},first=preparation(job)
   for(const j of first.slots)done.add(j)
   for(;job.prep.step<first.total;job.prep.step++){
    const q=job.prep.step?preparation(job).q:first.q,key=q.splice?'splice':q.kind
    t[key]=(t[key]||0)+1
   }
  }
 }
 const names={hooks:'Dachhaken',rails:'Schienenprofil',joints:'Schienenbefestigung',splice:'Profilverbinder',
  leads:'Leitungsclipsatz',stands:'Ballastträger',stones:'Ballastplatte',strap:'Halteband',hooksJ:'J-Haken',
  short:'Kurzschiene',mid:'Mittelklemme',end:'Endklemme',bolt:'Rahmenschraube',anchor:'Wandanker',brace:'Teleskoparm'}
 return Object.keys(names).filter(k=>t[k]).map(k=>num(t[k],0)+' × '+names[k]).join(', ')
}
function installationPlans(r,g,{areas,other}){
 const p=g.plan
 for(const a of areas)fieldPage(r,a)
 if(other.length){
  const faces=surfaces(p)
  r.heading('Weitere Sperrflächen und Dachaufbauten',60)
  r.table(['Nr.','Typ','Position','B × H (mm)','X / Y / Z (m)'],[38,105,114,103,155],other.map(o=>
   [o.id,o.label,faces[o.item.face]?.label??na,pair(o.w,o.h),xyz(o.item)]))
 }
}

// Reuse the game's mounted terminals and routing engine, including bends
// saved by the user. Rebuilt runs can differ from the original paid cuts.
function routes(g){
 const p=g.plan
 if(![0,1,2,3].includes(g.loc)||!device(g.dev)||!Array.isArray(g.cables)||!p.layout?.length||
   p.layout.length!==g.cables.length||!p.layout.every((slot,i)=>mod(g.built[i]?.model)&&valid(slot?.u)&&valid(slot?.v)))return null
 const wx=shellMetrics(p),frames=surfaces(p,wx),d=installedDevice(g)
 const {anchor,pose}=installedPose(g,frames,d)
 const panels=p.layout.map((slot,i)=>installedPanel(p,slot,mod(g.built[i].model)))
 const outlet=outletWorld(p,wx).point
 const loom=wiring(g,wx,panels.map(v=>panelTerminal(v,false,p.id)),outlet,pose,anchor,d)
 const grouped=groupedInputs(g)
 const runs=[],groups=new Map()
 for(const [i,port] of g.cables.entries()){
  const connected=Number.isInteger(port)&&port>0&&port<=(d.rig?.ports.length??d.ports)
  const path=connected?loom.run(i):null
  const run={index:i,path,terminal:loom.terminal(i),area:site(p.layout[i].site??p.id)?.name}
  const tower=d.rig?.hosts[i]??0
  const socket=d.rig?.localPorts[i]??port
  const target=connected?((d.rig?.second?'G'+(tower+1)+' · ':'')+'PV '+socket):na
  run.end=path?.trunk?'Y '+port:run.terminal?target:'M'+(i+2)
  runs.push(run)
  if(!connected)continue
  if(!groups.has(port))groups.set(port,{port,target,rows:[]})
  groups.get(port).rows.push(run)
 }
 const ac=g.ac?loom.run('ac'):null
 return {panels,runs,ac,anchor,outlet,pose,grouped,strings:d.strings,groups:[...groups.values()]}
}

const routeColors=['007868','3164A0','7C5190','BA6A1C']
function routeDiagram(r,data){
 const {panels,ac,groups,pose,outlet}=data
 const xAxis=new Vector3(1,0,0),yAxis=new Vector3(0,1,0)
 const polygons=panels.map(p=>[[-1,-1],[1,-1],[1,1],[-1,1]].map(([i,j])=>
  new Vector3(i*p.w/2,j*p.h/2,0).applyAxisAngle(xAxis,(p.tilt-90)*Math.PI/180)
   .applyAxisAngle(yAxis,p.yaw*Math.PI/180).add(p)))
 const project=p=>[p.x-.22*p.z,.48*p.z-.85*p.y+.11*p.x]
 const points=[...polygons.flat(),...data.runs.flatMap(o=>[...(o.path?.pts??[]),...(o.path?.trunk?.pts??[])]),...(ac?.pts??[]),pose.center,outlet].map(project)
 const us=points.map(p=>p[0]),vs=points.map(p=>p[1])
 const left=Math.min(...us),top=Math.min(...vs)
 const w=Math.max(.2,Math.max(...us)-left),h=Math.max(.2,Math.max(...vs)-top)
 const scale=Math.min(466/w,198/h)
 const height=Math.max(138,scale*h+39)
 const map=p=>{
  const [u,v]=project(p)
  return [297.5+(u-left-w/2)*scale,r.y+height/2+(v-top-h/2)*scale]
 }
 r.rect(40,r.y,515,height,grey)
 for(const poly of polygons)r.path(poly.map(map),'84A6BA',.7,'D9E7ED')
 groups.forEach((g,i)=>{
  for(const {path} of g.rows)if(path?.available){
   r.path(path.pts.map(map),routeColors[i%4],1.3)
   if(path.trunk&&!path.branch.slot){
    r.path(path.trunk.pts.map(map),routeColors[i%4],1.85)
    const [x,y]=map(path.trunk.pts[0])
    r.rect(x-4,y-4,8,8,ink)
    r.rect(x-2,y-2,4,4,'FFFFFF')
   }
  }
 })
 if(ac?.available)r.path(ac.pts.map(map),red,2.1)
 panels.forEach((p,i)=>{
  const [x,y]=map(p)
  const radius=6
  r.rect(x-radius,y-radius,2*radius,2*radius,'FFFFFF')
  r.text(x,y+3,String(i+1),9,true,ink,'center')
 })
 for(const [p,fill] of [[pose.center,ink],[outlet,red]]){
  const [x,y]=map(p)
  r.rect(x-4.5,y-4.5,9,9,'FFFFFF')
  r.rect(x-3.5,y-3.5,7,7,fill)
 }
 r.y+=height+17
 ;[[ink,'Gerätestandort'],[red,'AC und Übergabepunkt'],[green,'DC nach Gruppe (Farbfolge)']].forEach(([color,label],i)=>{
  const x=[40,193,369][i]
  r.rect(x,r.y-7,7,7,color)
  r.text(x+13,r.y,label,9,false,soft)
 })
 r.y+=17
}
function purchasedWire(g){
 // Retrofit invoices store all pairs on one bundled line. Do not infer
 // purchased lengths from today's routes or add a new charge.
 const items=g.receipt?.items?.filter(x=>x.group===3&&valid(x.metres))
 if(!items?.length)return null
 let pairs=items.reduce((s,x)=>s+x.qty,0)
 let length=items.reduce((s,x)=>s+x.qty*x.metres,0)
 for(const order of history(g)){
  if(order.kind==='pack'&&order.siteVersion===3){
   for(const p of order.parts)if(p.lead==='dc'){pairs++;length+=p.metres}
   continue
  }
  if(order.kind!=='panel')continue
  const wire=order.parts?.find(x=>x.name?.startsWith('NEUT '))
  const extra=[...wire?.name?.matchAll(/2 × (\d+) m\b/g)??[]]
  if(!extra.length)return null
  pairs+=extra.length
  length+=extra.reduce((s,m)=>s+Number(m[1]),0)
 }
 return {pairs,length}
}
const distance=path=>path?.available?path.meters:NaN
const sumRuns=rows=>rows.reduce((n,x)=>n+distance(x.path)+(x.path?.trunk&&!x.path.branch.slot?distance(x.path.trunk):0),0)

function cablePlan(r,g){
 const data=routes(g),stock=purchasedWire(g)
 r.start('Kabelwege und Eingänge','Installierter Stand   ·   Räumliche Skizze   ·   Längen im Spiel, ohne zusätzliche Montagezugabe')
 // Match the planner's STC operating-current warning. Isc is a separate check.
 const hms=g.dev==='hms'||g.dev==='hmsmix'?'HMS-800-2WB':g.dev==='hms4'||device(g.dev)?.acOnly?'HMS-1600-4WB':null
 if(hms&&g.built.some(b=>b.model==='joly')){
  r.rect(40,r.y,515,43,'FCE9DD')
  r.text(50,r.y+16,'Betriebsstrom am Eingang prüfen',10,true,red)
  r.text(50,r.y+32,'Jolywood 500 Wp bei STC: 14,92 A am MPP. '+hms+': 14 A je Eingang. Keine Anschlussfreigabe.',9.5,false,ink,'left',495)
  r.y+=54
 }
 if(!data){
  r.note('Für diesen Spielstand sind keine vollständigen Positions- und Anschlussdaten verfügbar. Die Materialliste enthält die dokumentierten Bestellpositionen.')
  return
 }
 const {groups,runs,ac,grouped,strings}=data
 const warning=grouped&&groups.some(g=>g.rows.length>=3)
 if(warning){
  r.rect(40,r.y,515,43,'FCE9DD')
  r.text(50,r.y+16,'Überstromgefahr bei Dreifachbelegung',10,true,red)
  r.text(50,r.y+32,threeWayWarning,9.5,true,red,'left',495)
  r.y+=54
 }
 routeDiagram(r,data)
 const length=sumRuns(runs)
 r.numbers([['DC-Kabelweg, einfach',fmt(length,'m',3),'DC-Leiter, hin und zurück',fmt(length*2,'m',3)],
  ['AC-Kabelweg · '+outletName(g.plan),fmt(distance(ac),'m',3),'Bestellte DC-Leiter',stock?fmt(stock.length*2,'m',0):na]])
 if(stock)r.note('Einkauf   ·   NEUT H1Z2Z2-K 6 mm², Rot/Schwarz   ·   '+stock.pairs+(stock.pairs===1?' Rollenpaar mit zwei Leitungen.':' Rollenpaare mit je zwei Leitungen.')+' Die bestellte Länge kann Verschnitt enthalten und nach Umbauten von den aktuellen Wegen abweichen.')
 if(groups.length){
  r.heading(strings?'Stränge':grouped?'Parallele MPPT-Gruppen':'Eingangsbelegung',70)
  r.table(['Gruppe','Module','Anschluss','Belegung','DC einfach (m)'],[72,157,86,100,100],
   groups.map(({target,port,rows},i)=>{
    const label=strings?'Strang '+(i+1):grouped?'MPPT '+port:'Gruppe '+(i+1)
    const type=strings?'Strang':grouped&&rows.length>1?'Y '+rows.length+' zu 1':'Einzeln'
    return [label,rows.map(o=>o.index+1).join(', '),target,type,num(sumRuns(rows),3)]
   }),[4])
 }
 r.note('Die Gruppen zeigen ausschließlich die Spielsimulation. Die Skizze ist kein Anschlussplan. Leitungsführung, Eingangsgrenzen und Schutzmaßnahmen sind vor Ort fachlich zu prüfen.')
 const rows=runs.map(({index:i,area,end,path})=>['M'+(i+1),area??na,end,runLabel(g,i,path),num(distance(path),3)])
 for(const {target,port,rows:members} of groups){
  const trunk=members[0].path?.trunk
  if(trunk)rows.push(['Y '+port,members[0].area??na,target,'Gemeinsame Leitung',num(distance(trunk),3)])
 }
 rows.push(['AC','Gerätestandort','Übergabepunkt',runLabel(g,'ac',ac),num(distance(ac),3)])
 r.heading('Einzelwege',Math.min(245,rows.length*22+47))
 r.table(['Start','Montagefläche','Ziel','Wegführung','Länge (m)'],[53,119,122,136,85],rows,[4])
 const bends=[...runs.map(x=>x.path),ac].flatMap((path,i)=>(path?.pins??[]).map((p,j)=>[
  i===runs.length?'AC':'M'+(i+1),String(j+1),xyz(p)
 ]))
 if(bends.length){
  r.heading('Gespeicherte Wegpunkte',68)
  r.table(['Start','Reihenfolge','X / Y / Z (m)'],[85,110,320],bends,[1])
 }
 r.note('M steht für die Modulnummer, G für die Gerätenummer. Alle Weglängen folgen der dreidimensionalen Spielroute. Fehlende oder blockierte Abschnitte werden mit „k. A.“ ausgewiesen.')
}
function runLabel(g,i,path){
 if(!path?.available)return na
 const n=path.pins.length,track=savedRun(g,i).track
 return [n?n+' Wegpunkt'+(n>1?'e':''):'',valid(track)?'Spur '+fmt(track,'m',2):''].filter(Boolean).join(' · ')||'Automatisch'
}

function location(g){
 if(g.loc==null||!device(g.dev))return na
 const faces=surfaces(g.plan),{anchor:a}=installedPose(g,faces)
 return (faces[a.face]?.label||na)+'   ·   X / Y / Z in m   '+[a.x,a.y,a.z].map(v=>num(v)).join(' / ')
}

function equipment(r,g,cap,city,areas){
 const p=g.plan,rows=[],d=device(g.dev)
 const modules=(g.built??[]).map((b,i)=>{
  const slot=p.layout?.[i],id=slot?.site??p.id,m=mod(b.model)
  const tilt=retrofitSurface(p,id)?.tilt
  return [String(i+1)+(b.tigo?' *':''),site(id)?.name??na,m?m.name+' '+m.model:na,num(m?.wp,0),
   num(slot?.u,3)+' / '+num(slot?.v,3),num(tilt,1)+' / '+num(p.azimuth+(slot?.yaw??0),1)]
 })
 const wp=(g.built??[]).reduce((sum,b)=>sum+mod(b.model)?.wp,0)
 const home=p.id==='park'?site(p.id).name:p.houseType?houseType(p).name:site(p.id)?.name??na
 r.start('Installierte Anlage',[city,home,modules.length+' Module',fmt(wp,'Wp',0),fmt(cap,'kWh Speicher',3)].join('    ·    '))
 if(p.id!=='park'){
  const wx=shellMetrics(p)
  r.heading('Gebäude im Spiel')
  r.note('Breite × Tiefe   '+pair(wx.bw,wx.extent)+' mm   ·   Wandhöhe   '+mm(wx.dh)+' mm   ·   '+(wx.flat?'Flachdach':'Satteldach mit '+num(wx.al*180/Math.PI,1)+'° Neigung'))
  if(!wx.flat)r.note('Dachbreite   '+mm(wx.w)+' mm   ·   Schräglänge je Dachseite   '+mm(wx.run/Math.cos(wx.al))+' mm   ·   Firsthöhe   '+mm(wx.peak)+' mm')
 }
 r.heading('Wechselrichter und Speicher')
 r.note('Standort im Spiel    '+location(g)+'    ·    AC-Limit   '+fmt(d?.watts,'W',0))
 for(const t of retrofitTowers(g)){
  const dev=device(t.dev)
  if(dev.micros){
   for(const id of dev.micros)rows.push(['Mikrowechselrichter',device(id).name,'1','-'])
   continue
  }
  if(dev.acOnly)rows.push(['Mikrowechselrichter',device('hms4').name,'1','-'])
  rows.push(['Gerät '+(t.tower+1),dev.name,'1',dev.kwh?num(dev.kwh,3):'-'])
  if(t.packs)rows.push(['Zusatz für Gerät '+(t.tower+1),packs[t.pack][0],String(t.packs),num(t.packs*packs[t.pack][1]/1000,3)])
 }
 const storage=acStorage(p.acStorage)
 if(storage)rows.push(['AC-Speicher',storage.name,'1',num(storage.wh/1000,3)])
 if(storage?.id==='sbmaxac'&&p.acPacks)rows.push(['Zusatzakku',packs.bp7000[0],String(p.acPacks),num(p.acPacks*packs.bp7000[1]/1000,3)])
 const meter=installedMeter(g),hub=retrofitParallel(g)?.hub
 if(hub)rows.push(['Verbund',hub==='cable'?'EcoFlow STREAM Parallelkabel':initialHubs[hub]?.name??na,'1','-'])
 if(meter)rows.push(['Stromzähler',meter,'1','-'])
 if(rows.length)r.table(['Komponente','Modell','Stück','Summe kWh'],[114,257,55,89],rows,[2,3])
 else r.note('Geräte nicht erfasst.')
 r.y+=10
 if(areas.length){
  r.heading('Montagematerial nach Fläche',75)
  r.table(['Fläche','Positionen im Spiel, einschließlich Setbestandteilen'],[92,423],
   areas.map(a=>[site(a.id)?.name??na,fastening(a)||na]),[],36)
  r.note('Die Mengen folgen dem aktuellen Spielaufbau. Es gelten die Preise der Einkaufsliste. Das Spiel berechnet keine Windlasten oder statischen Nachweise.')
 }
 r.heading('Module nach Montagefläche')
 if(modules.length)r.table(['Nr.','Fläche','Modell','Wp','U / V (m)','Neigung / Azimut (°)'],[38,72,156,40,103,106],modules,[3,4,5],40,modules.length>12)
 else r.note('Keine Modulpositionen erfasst.')
 r.note('U und V geben den Modulmittelpunkt relativ zur Flächenmitte an. U verläuft nach rechts, V nach oben. Ein Azimut von 0° steht für Süden.'+(g.built?.some(x=>x.tigo)?' Ein Stern (*) kennzeichnet ein Modul mit Tigo-Optimierer.':''))
}

const kind={panel:'Module',parallel:'Verbund',pack:'Batterie',tigo:'Optimierer',swap:'Gerätetausch',ac:'AC-Speicher'}
function lines(o){
 if(o.kind==='tigo')return [[o.name??'Tigo',qty(o.qty),amount(o.unit),amount(o.cents)]]
 const parts=o.parts??[]
 const rows=parts.map((x,i)=>{
  // Mounts and cable sets can bundle different quantities in one line.
  const mount=o.kind==='panel'&&i===1&&!x.name.includes('+')?Number(x.name.match(/^(\d+) × /)?.[1]):0
  const n=x.branch?x.qty:o.kind==='panel'&&!i?o.qty??1:mount||1
  const label=i===0||x.branch||mount?x.name.replace(/^\d+ × /,''):x.name
  return [label,qty(n),amount(x.price/n),amount(x.price)]
 })
 // A combined delivery lists a separate carton per battery. The bill
 // shows one ordered quantity and its unit price, retaining one hub row.
 const modules=parts.filter(p=>p.pack)
 if(modules.length>1){
  const first=modules[0]
  rows.splice(parts.indexOf(first),modules.length,
   [first.name,qty(modules.length),amount(first.price),amount(first.price*modules.length)])
 }
 if(!rows.length)rows.push([o.name??kind[o.kind],na,na,amount(o.price??o.cents)])
 // The MAX retail units do not include a meter. The selected accessory
 // is simulated at zero cost and belongs on its original order only.
 if(o.meterId&&(o.acStorage==='sbmaxac'||o.dev==='sbmax')){
  const meter=meterFor(o.acStorage||o.dev,o.meterId,o.hub)
  if(meter)rows.push([meter+' (separat)','1','0 € im Spiel',amount(0)])
 }
 if(o.wiringCents>0&&!parts.some(p=>p.lead))rows.push(['Leitungen für den neuen Standort','1',amount(o.wiringCents),amount(o.wiringCents)])
 if(o.credit>0)rows.push(['Gutschrift für '+(device(o.from)?.name??'Altgerät'),'1',amount(-o.credit),amount(-o.credit)])
 return rows
}
function purchases(r,g,e){
 const receipt=g.receipt,orders=history(g)
 const sum=orders.reduce((a,b)=>a+b.cents,0)
 r.start('Einkauf und Nachrüstung','Alle Beträge in Euro    ·    Spielpreise zum jeweiligen Kaufzeitpunkt')
 const credit=orders.reduce((a,b)=>a+(b.credit||0),0)
 const known=valid(e.investment)
 r.heading('Investition im Überblick',105)
 r.numbers([['Erstanschaffung',amount(receipt?.cents),'Zukäufe',known?amount(sum+credit):na],
  ['Gutschriften',known?amount(credit):na,'Nachrüstung netto',known?amount(sum):na]])
 r.total('Gesamtinvestition',euros(e.investment))
 if(e.reserved>0)r.note('Für offene Aufträge sind weitere '+euros(e.reserved)+' reserviert.')
 r.note('Die Investition umfasst die Erstanschaffung und alle in Betrieb genommenen Nachrüstungen abzüglich Gutschriften. Bei Artikelsets beziehen sich Menge und Einzelpreis auf das gesamte Set.')
 const bill=rows=>r.table(['Artikel oder Set','Menge','Einzelpreis','Betrag'],[276,60,88,91],rows,[1,2,3],36)
 r.heading('Erstanschaffung',90)
 const items=receipt?.items??[]
 if(items.length)bill(items.map(i=>{
  const separate=i.meter&&receipt.model==='sbmax'
  return [i.label+(separate?' (separat)':'')+(i.estimated?' *':''),qty(i.qty,i.measure),
   separate?'0 € im Spiel':i.price===0?'inkl.':euros(i.price),amount(i.cents)]
 }))
 else r.note('Im Spielstand ist keine Einzelaufstellung der Erstanschaffung hinterlegt.')
 r.total('Erstanschaffung',amount(receipt?.cents))
 if(items.some(i=>i.estimated))r.note('* Der Preis ist im Spiel geschätzt.')
 if(orders.length){
  orders.forEach((o,i)=>{
   const rows=lines(o)
   r.heading('Nachrüstung '+(i+1)+'   /   '+(kind[o.kind]??'Zubehör')+(o.site?'   ·   '+(site(o.site)?.name??na):''),70+rows.length*25)
   bill(rows)
   r.total('Nachrüstung '+(i+1)+(o.credit?' nach Gutschrift':''),amount(o.cents))
  })
 }
}

// The design defines the shell. Movable items come from the live household,
// so a later move, added appliance or retired device is reflected in print.
function printRooms(r,g,days){
 const p=g.plan,d=p.houseDesign
 if(!d||p.id==='park')return
 const items=g.operation.home??d.home,{floor,wall}=interiorFinish(p)
 const surfaces={putz:'Putz',klinker:'Klinker',holz:'Holz',default:'Original',sand:'Sand',stone:'Steingrau',
  ivory:'Elfenbein',white:'Weiß',anthracite:'Anthrazit',oak:'Eiche',terracotta:'Terrakotta',slate:'Schiefergrau',brown:'Dunkelbraun'}
 const finish=k=>surfaces[d.finish[k]]??'Original'
 const skin=[(surfaces[p.facade??houseType(p).finish]??'Fassade')+' / '+finish('exterior'),'Rahmen   '+finish('frame'),'Dach   '+finish('roof')].join('     ·     ')
 d.levels.forEach((f,i)=>{
  const {rect,text}=r,q=Math.min(444/d.width,313/d.depth),X=x=>297.5+x*q,Z=z=>334+z*q
  const x0=X(-d.width/2),z0=Z(-d.depth/2),w=d.width*q,h=d.depth*q
  r.start('Grundriss im '+(p.houseType==='apartment'?'Apartment':i?'Obergeschoss':'Erdgeschoss'),skin)
  rect(40,127,515,32,grey)
  text(51,147,'Boden   '+floor.name+'     ·     Wände   '+wall.name,10,true,ink,'left',274)
  text(545,147,'Innenmodell   '+num(d.width/100)+' × '+fmt(d.depth/100,'m'),10,true,green,'right',211)
  rect(x0-3,z0-3,w+6,h+6,ink)
  rect(x0,z0,w,h,'FCF9F4')
  for(const a of f.walls){
   const dx=Math.sign(a.x2-a.x1),dz=Math.sign(a.z2-a.z1)
   const draw=(s,t)=>rect(X(a.x1+dx*s)-1.5,Z(a.z1+dz*s)-1.5,dx*(t-s)*q+3,dz*(t-s)*q+3,soft)
   // Negative wall directions need their rectangle origin at the smaller coordinate.
   const wallPart=(s,t)=>dx<0||dz<0?draw(t,s):draw(s,t)
   let at=0
   for(const door of [...a.doors].sort((a,b)=>a.offset-b.offset)){
    wallPart(at,door.offset-door.width/2)
    at=door.offset+door.width/2
   }
   wallPart(at,Math.abs(a.x2-a.x1)+Math.abs(a.z2-a.z1))
  }
  const keys=[],labels=[]
  items.forEach((a,j)=>{
   if(a.level!==i)return
   const x=X(a.x),y=Z(a.z),[bw,bh]=size(a),on=!!watts(a)
   rect(x-q*bw/2,y-q*bh/2,q*bw,q*bh,on?'A1E3CE':'DECDB6')
   keys.push({a,j,x,y,hue:on?green:soft})
  })
  keys.forEach(({a,j,x,y,hue},k)=>{
   let best=Infinity,bx=x,by=y
   for(let v=-10;v<=10;v++)for(let u=-12;u<=12;u++){
    const xx=Math.max(x0+7,Math.min(x0+w-7,x+u*14)),yy=Math.max(z0+6,Math.min(z0+h-6,y+v*11))
    const dist=(x-xx)**2+(y-yy)**2
    if(dist>=best||labels.some(([tx,ty])=>Math.abs(tx-xx)<13&&Math.abs(ty-yy)<10))continue
    best=dist;bx=xx;by=yy
   }
   labels.push([bx,by])
   if(best>1)r.path([[x,y],[bx,by]],hue,.7)
   rect(bx-6,by-4.5,12,9,hue)
   text(bx+4,by+2.55,pad(j+1),7,true,'FFFFFF','right')
   const tx=40+174*(k%3),ty=538+Math.floor(k/3)*13.2
   text(tx,ty,pad(j+1),8.7,true,hue)
   text(tx+17,ty,titleFor(a,items),8.7,false,ink,'left',149)
  })
  rect(40,509,8,8,green);text(53,516,'Elektrogerät',9,false,soft)
  rect(135,509,8,8,soft);text(148,516,'Möbel',9,false,soft)
  text(555,516,'Einrichtung am Berichtstag   /   Schema ohne Baumaßstab',9,false,soft,'right',300)
  if(keys.length<=33){
   const state=g.operation.home?g.operation:d
   const powered=keys.filter(({a})=>watts(a))
   const run=powered.reduce((sum,{a})=>sum+(isOn(state,a)?watts(a):0),0)
   rect(40,690,515,55,grey)
   const figures=[['Geräte je Etage',powered.length+''],['Eingeschaltet',fmt(run,'W',0)],['Bedarf ohne Grundlast*',fmt(designEnergy(state,i)*days,'kWh/Jahr',1)]]
   figures.forEach(([label,value],j)=>{
    text(49+j*170,708,label,9,false,soft)
    text(49+j*170,732,value,14,true,j===2?green:ink,'left',157)
   })
   text(40,768,'* Schätzung für '+days+' Tage mit aktueller Nutzung. Hausgrundlast und Ausfälle sind hier nicht eingerechnet.',9,false,soft,'left',515)
  }
 })
}

function household(r,g,rate,days){
 const s=g.operation,home=s.home
 const items=home?.filter(a=>furniture[a.type]?.[1]>0)
 const total=items?.reduce((sum,a)=>sum+(valid(a.energy)?a.energy:NaN),0)
 const removed=Object.entries(s.removedDevices?.byType??{})
 const historical=removed.reduce((sum,[,row])=>sum+row.energy,0)
 const complete=s.removedDevices?.complete&&!removed.some(([,row])=>row.missing)
 const supplied=s.used+s.grid,residual=supplied-total-historical
 r.start('Haushaltsgeräte','Gerätestand am '+stamp(s)+'    ·    Verbrauch seit Beginn des Messzeitraums')
 const rows=items?.map(a=>{
  const room=roomOf(a,g.plan.houseDesign)?.label,level=a.level?'1. OG':'EG'
  const place=room?(g.plan.houseType==='apartment'?'':level+' · ')+room:na
  const plan=!a.program?'Manuell':a.from===a.to?'Ganztägig':clock(a.from)+' - '+clock(a.to)
  return [titleFor(a,home),place,num(watts(a),0),plan,isOn(s,a)?'Ein':'Aus',num(a.energy,3)]
 })??appliances.map(([id,name,w])=>[name,na,num(w,0),'Manuell',s.active?.includes(id)?'Ein':'Aus',na])
 if(rows.length){
  r.table(['Gerät','Raum','W','Zeitplan','Status','kWh'],[133,115,53,85,51,78],rows,[2,5],36)
  r.total('Verbrauch der vorhandenen Geräte',fmt(total,'kWh',3))
 }else r.note('Im Haushalt sind keine elektrischen Geräte eingerichtet.')
 if(removed.length){
  r.heading('Entfernte Geräte',90)
  r.table(['Gerätetyp','Entfernt (Stück)','Erfasste kWh'],[260,122,133],removed.map(([id,row])=>[
   furniture[id]?.[0]??id,num(row.count,0),row.missing&&!row.energy?na:num(row.energy,3)
  ]),[1,2],36)
  r.total('Erfasster Verbrauch der entfernten Geräte',fmt(historical,'kWh',3))
 }
 if(!complete)r.note('Für diesen älteren Spielstand fehlen frühere Gerätedaten. Bereits verbrauchte, nicht mehr zuordenbare Energie bleibt im übrigen Verbrauch enthalten.')
 r.heading('Verbrauch im Haushalt',75)
 r.numbers([['Alle Geräte, erfasst',fmt(total+historical,'kWh',3),complete?'Grundlastprofil':'Übriger Verbrauch',fmt(residual>=-.000001?Math.max(0,residual):null,'kWh',3)],
  ['Versorgter Bedarf',fmt(supplied,'kWh',3),'Ungedeckter Bedarf',fmt(s.shortfall,'kWh',3)],
  ['Strom aus dem Netz',kwh(s.grid),'Kosten für Netzstrom',euros(valid(rate)?s.grid*rate:null)]])
 r.note('Die Spalte W zeigt die Leistung im eingeschalteten Zustand. Der Status folgt Schalter oder Zeitplan. Bei einem Stromausfall zählt nur die tatsächlich bereitgestellte Energie.')
 r.heading('Grenzen der Simulation')
 r.note('Das Modell verwendet für jeden Monat einen repräsentativen Tag. Die Prognose umfasst '+days+' Tage ohne ungeplante Ausfälle. Standort, Wetter, Verschattung und Verbraucher beeinflussen die Ergebnisse.')
 r.note('Die Rechnung verwendet einen festen Strompreis. Sie enthält keine Einspeisevergütung, Finanzierung, Wartung oder Alterung. Die Werte sind Modellschätzungen und keine Stromabrechnung oder Ertragsgarantie.')
}

// The bill already includes all orders. Compare further changes one at a
// time using the same offer, time origin and consumption as the in-game shop.
function alternatives(r,g,cap){
 const s=g.operation
 if(!g.receipt||!s||g.retrofit?.order||!Array.isArray(s.home))return
 const proposals=retrofitOptions(g).filter(x=>x.ok&&['swap','pack','parallel','ac'].includes(x.kind))
 for(let i=0;i<g.built.length;i++){
  const q=tigoQuote(g,i)
  if(q.ok){proposals.unshift(q);break}
 }
 const rows=[]
 for(const option of proposals){
  const impact=comparisonEconomics(g,option,{fromStart:true})
  if(!impact)continue
  rows.push({option,impact})
  if(rows.length===3)break
 }
 const item=s.home.filter(a=>(a.program||s.active?.includes(a.id))&&watts(a)>0).sort((a,b)=>watts(b)-watts(a))[0]
 const example=item?comparisonEconomics(g,{kind:'appliance',item,cents:0},{fromStart:true}):null
 if(!rows.length&&!example)return
 const signed=x=>(x>=.005?'+':x<=-.005?'-':'')+euros(Math.abs(x))
 const {rect,text}=r
 r.start('Was bringt die Nachrüstung?', 'Jeweils eine Änderung   ·   Dasselbe Modelljahr und derselbe Startladestand wie in der Jahresprognose')
 rect(40,128,515,68,ink)
 text(53,149,'INSTALLIERT    /    '+fmt(cap,'kWh',3),9,true,'B9F5DD')
 const storage=acStorage(g.plan.acStorage,g.plan.acPacks)
 text(53,177,storage?device(g.dev).short+' + '+storage.name:device(g.dev)?.name??na,14,true,'FFFFFF','left',307)
 const annual=rows[0]?.impact.before??example.after
 text(542,149,'Ersparnis pro Jahr',10,false,'FFFFFF','right')
 text(542,178,euros(annual),19,true,'B9F5DD','right',170)
 let y=209
 if(!rows.length){
  text(40,y+17,'Aktuell steht kein passender Gerätewechsel zur Auswahl.',11,false,soft)
  y+=48
 }
 for(const {option:o,impact:d} of rows){
  const label=o.kind==='ac'?'Mikro-Wechselrichter bleibt':o.kind==='pack'?(o.quantity>1?'Zusatzakkus':'Zusatzakku')+' für Gerät '+(o.tower+1):
   o.kind==='parallel'?'Zusatzgerät':o.kind==='tigo'?'Auswahl ab Modul '+pad(o.requested[0]+1):'Tausch nach Gutschrift von '+amount(o.credit)
  const detail=o.kind==='tigo'?(o.qty===1?'Einzelmodul':o.qty+' Module'):fmt(o.wh/1000,'kWh gesamt',3)
  const title=o.name
  rect(40,y,515,100,grey)
  rect(40,y,3,100,d.annual>=.005?green:soft)
  text(53,y+21,title,12,true,ink,'left',337)
  text(53,y+38,label+'    /    '+detail,9,false,soft,'left',337)
  text(542,y+18,'Änderung pro Jahr',9,false,soft,'right')
  text(542,y+38,signed(d.annual),14,true,d.annual>=.005?green:ink,'right',138)
  rect(53,y+49,489,.7,'BCCED6')
  const labels=['Zuzahlung','Ersparnis / Jahr','Saldo im 1. Jahr','Zusatz amortisiert']
  const values=[euros(d.cost),euros(d.after),signed(d.net),valid(d.payback)?d.payback>30?'Über 30 Jahre':num(d.payback,1)+' Jahre':'Kein Rückfluss']
  for(let i=0;i<4;i++){
   const x=[53,168,287,419][i],w=[108,110,121,123][i]
   text(x,y+67,labels[i],9,false,soft,'left',w)
   text(x,y+87,values[i],11,true,ink,'left',w)
  }
  y+=110
 }
 if(example){
  y+=10
  text(40,y+14,'Was kostet das Gerät im Haushalt?',14,true,ink)
  text(40,y+35,titleFor(item,s.home)+'    /    '+fmt(watts(item),'W',0)+'    /    '+(item.program?'Zeitplan':'Dauerbetrieb')+' im Vergleich zu ausgeschaltet',10,false,soft,'left',515)
  rect(40,y+49,515,61,grey)
  const labels=['Mehrverbrauch','Zusätzliche PV-Ersparnis','Änderung der Stromrechnung']
  const values=[kwh(example.loadAfter-example.loadBefore),signed(example.annual),signed(example.extraBill)]
  for(let i=0;i<3;i++){
   const x=53+i*158
   text(x,y+69,labels[i],9,false,soft,'left',i===2?170:153)
   text(x,y+95,values[i],13,true,ink,'left',150)
  }
  text(40,y+128,'Ein höherer Eigenverbrauch kann die PV-Ersparnis und zugleich die Stromrechnung erhöhen.',9.5,false,soft,'left',515)
 }
 rect(40,710,515,.7,'BCCED6')
 const lines=['Die Optionen sind Beispiele aus dem Spiel. Sie sind weder bestellt noch im bisherigen Saldo enthalten.',
  'Saldo im ersten Jahr = zusätzliche Ersparnis abzüglich Zuzahlung. Die Rücklaufzeit gilt nur für den Aufpreis.',
  'Ohne Finanzierung, Alterung und Montagekosten. Vor dem Kauf die elektrische Auslegung prüfen lassen.']
 lines.forEach((v,i)=>text(40,730+i*17,v,9.5,false,soft,'left',515))
}

export function operationReport(g){
 const s=g.operation,e=operationEconomics(g)
 if(!s||!e)throw new Error('Betriebsdaten fehlen')
 const rate=g.settings?.rate??g.plan.rate,cap=retrofitCapacity(g)
 const city=weatherSite(g.plan.city).name
 const report=reportLayout(city,stamp(s))
 const days=e.projection?.days??operationYearDays({...s,...s.start})
 overview(report,s,e,cap,rate,days)
 projectionPage(report,g,e.projection,days)
 alternatives(report,g,cap)
 const views=fields(g)
 equipment(report,g,cap,city,views.areas)
 installationPlans(report,g,views)
 printRooms(report,g,days)
 cablePlan(report,g)
 purchases(report,g,e)
 household(report,g,rate,days)
 return report.finish()
}

export function downloadReport(g){
 const bytes=operationReport(g),s=g.operation
 const url=URL.createObjectURL(new Blob([bytes],{type:'application/pdf'}))
 const a=document.createElement('a')
 try{
  a.download='Mini-Power-Energiebericht-'+operationYear(s)+pad(s.month+1)+pad(s.date)+'-'+clock(s.minute).replace(':','')+'.pdf'
  a.href=url
  document.body.append(a)
  a.click()
 }finally{
  a.remove()
  setTimeout(()=>URL.revokeObjectURL(url),30000)
 }
}

