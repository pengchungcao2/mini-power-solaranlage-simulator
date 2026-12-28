import {site,mod,device} from './rules.js'
import {steps,branchName} from './purchase.js'
import handles from './shop-handles.json' with {type:'json'}
import {meterFor,meters} from './smart-meter.js'
import {pdfDocument,wrap} from './report-pdf.js'

// Links are constants. No plan, save data or referring URL is sent.
const shop='https://miniminipower.com/'
const contact='info@miniminipower.com'
const external=(href,text)=>'<a href="'+href+'" target="_blank" rel="noopener noreferrer" referrerpolicy="no-referrer">'+text+'</a>'
const inquiry=external(shop+'pages/angebotsanfrage#solarwerk','Angebot anfragen ↗')
const home=external(shop,'Mini Power ↗')
export const shopLinks='<nav class="mp-supplier mp-sales" aria-label="Mini Power">'+home+inquiry+'</nav>'
// These controls never include a game state or a quote in the external URL.
export function installedActions(g){
 if(!g.receipt?.items?.length||g.demo||g.trial||g.plan?.id==='park')return ''
 return '<nav class="mp-supplier mp-sales" aria-label="Mini Power">'+
  '<button type="button" data-do="installedList">Materialliste als PDF</button>'+(g.phase==='operation'?'':inquiry)+'</nav>'
}
export const supplierLinks='<nav class="mp-supplier" aria-label="Mini Power">'+home+inquiry+'</nav>'
export const homeQuote='<nav class="mp-supplier" aria-label="Mini Power">'+inquiry+'</nav>'
export const materialActions='<aside class="mp-materials" aria-label="Materialliste und Anfrage">'+
 '<button type="button" data-do="materials">Materialliste als PDF</button>'+
 '<div>'+inquiry+'<a href="mailto:'+contact+'" referrerpolicy="no-referrer">E-Mail-Entwurf</a></div>'+
 '<small>Nur Spielpreise. Für ein Angebot die PDF selbst anhängen und an '+contact+' senden.</small></aside>'

// Only verified catalogue IDs may create an external product link. A game
// save, free-form label or invoice can never override the host or handle.
const parts={
 sbmaxac:'Anker SOLIX Solarbank Max AC (A17E2)',bp7000:'Anker SOLIX BP7000',
 streamac5000:'EcoFlow STREAM AC 5000',sf2400ac:'Zendure SolarFlow 2400 AC + AB3000X',sf2400acplus:'Zendure SolarFlow 2400 AC+',
 bp2700:'Anker SOLIX BP2700',bp5000:'Anker SOLIX BP5000',hb4020s:'Hoymiles HiBattery 4020 S',
 sxtb500:'SunEnergyXT B500',ab2000l:'Zendure AB2000L',ab3000l:'Zendure AB3000L',
 stream5000:'EcoFlow STREAM 5000 · Erweiterungsbatterie',dock:'Anker SOLIX Power Dock',
 luna7s1:'Huawei LUNA2000-7-S1',luna14s1:'Huawei LUNA2000-14-S1',luna21s1:'Huawei LUNA2000-21-S1'
}
export function productLinks(g,change){
 const chosen=change?change.kind==='ac'?(change.pack?null:change.acStorage):
  ['pack','panel','tigo'].includes(change.kind)?null:change.dev:g.dev
 const model=chosen&&device(chosen)
 const codes=new Set([...(model?.micros||[model?.inverterId||chosen]),model?.labBattery,
  change?.pack,change?.extraPack,change?.hub,change?change.meterId:g.offer?.meterId])
 const links=[]
 for(const key of codes){
  if(typeof key!=='string'||!Object.hasOwn(handles,key))continue
  const label=device(key)?.name||parts[key]||meters[key]
  if(!label)continue
  const safe=label.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;')
  links.push(external(shop+'products/'+handles[key],'<span translate="no">'+safe+'</span> ↗'))
 }
 return links.length?'<nav class="mp-supplier mp-products" aria-label="Mini Power">'+links.join('')+'</nav>':''
}
export function quoteActions(g,change){
 return materialActions.replace('</aside>',()=>productLinks(g,change)+'</aside>')
}

const euros=new Intl.NumberFormat('de-DE',{style:'currency',currency:'EUR'})
const money=c=>euros.format(c/100)
const format=n=>n.toLocaleString('de-DE',{maximumFractionDigits:3})
const kinds={tigo:'Optimierer',panel:'Solarmodule',ac:'AC-Speicher',pack:'Zusatzakku',parallel:'Geräteverbund',swap:'Gerätetausch'}
const line=(label,cents,qty=1,unit='',included='')=>({label,cents,qty,unit,included})

// Use the original invoice and the reviewed expansion's integer cents.
// Panel sets already carry the quantities for the individual parts in their names.
function orderRows(q){
 if(q.items)return steps.map((name,i)=>({name,rows:q.items.filter(x=>x.group===i).map(x=>{
  const sku=x.sku&&!x.label.includes(x.sku)?' · Art. '+x.sku:''
  const separate=x.meter&&q.model==='sbmax'
  return line(x.label+sku+(separate?' (separat)':'')+(x.branch?' (+ und −)':'')+(x.estimated?' · geschätzt':''),x.cents,x.qty,x.measure,separate?'0 € im Spiel':x.meter?'inklusive':x.cents===0?'im Set':'')
 })})).filter(s=>s.rows.length)
 const rows=[]
 if(q.kind==='tigo')rows.push(line(q.name,q.cents,q.qty))
 for(const part of q.parts||[]){
  if(part.branch){
   rows.push(line(branchName(part.branch)+' (+ und −)',part.price,part.qty))
   continue
  }
  const many=q.kind==='panel'&&!part.name.includes(' + ')&&part.name.match(/^(\d+) × (.+)$/)
  if(many){rows.push(line(many[2],part.price,Number(many[1])));continue}
  const same=rows.find(x=>x.label===part.name&&x.cents===part.price*x.qty)
  if(same){same.qty++;same.cents+=part.price}
  else rows.push(line(part.name,part.price))
 }
 const meter=q.meterId&&meterFor(q.acStorage||q.dev,q.meterId,q.hub)
 if(meter){
  const separate=q.acStorage==='sbmaxac'||q.dev==='sbmax'
  rows.push(line(meter+(separate?' (separat)':''),0,1,'',separate?'0 € im Spiel':'inklusive'))
 }
 if(q.kind==='swap'){
  if(q.wiringCents){
   const leads=[q.replacedDC?.length&&q.replacedDC.length+' × DC',q.replacedAC&&format(q.replacedAC)+' m AC'].filter(Boolean)
   rows.push(line('Neue Leitungen · '+leads.join(' + '),q.wiringCents))
  }
  if(q.credit)rows.push(line('Rücknahme · '+(device(q.from)?.name||'Altgerät'),-q.credit))
 }
 return [{name:kinds[q.kind],rows}]
}

export function materialList(g,upgrade=null,installed=false){
 const current=installed?g.receipt:upgrade||g.offer
 if(installed&&(!current?.items?.length||upgrade))throw Error('Auswahl prüfen')
 if(!current||upgrade&&!upgrade.ok)throw Error('Auswahl prüfen')
 const doc=pdfDocument(),{text,rect}=doc
 const ink='102F42',green='09685D',muted='486377',light='EAF2F6'
 const plan=g.plan,modules=plan.layout.reduce((sum,p)=>sum+mod(p.model).wp,0)
 const context=[site(plan.id)?.name,plan.layout.length+' Module',format(modules)+' Wp',device(g.dev)?.name].filter(Boolean).join(' · ')
 const summary=(upgrade||installed?'Bestand · ':'Planung · ')+context
 const inquiryText=['Mini Power · Materialliste · Simulation','Alle Beträge sind Spielpreise. Keine Bestellung oder Preiszusage.',summary]
 let y,heading
 function page(){
  doc.page()
  rect(0,0,595,8,green)
  text(36,38,'MINI POWER',12,true,green)
  text(559,38,'SOLARANLAGE SIMULATOR 2027',9,true,muted,'right')
  text(36,72,'Materialliste',24,true,ink)
  text(559,70,'SIMULATION',11,true,green,'right')
  text(36,95,summary,10,false,muted,'left',523)
  rect(36,785,523,1,light)
  text(36,804,'Alle Preise sind Spielpreise. Keine Bestellung, Preiszusage oder Montageanleitung.',9,true,muted)
  text(36,819,'Anfrage an '+contact+' · PDF bei Bedarf selbst anhängen.',9,false,muted)
  y=112
 }
 function table(continued){
  if(y>675)page()
  rect(36,y,523,26,ink)
  text(45,y+17,heading+(continued?' · Fortsetzung':''),11,true,'FFFFFF','left',505)
  y+=26
  for(const [x,title] of [[45,'Menge'],[109,'Artikel'],[463,'Je Einheit'],[550,'Spielpreis']])
   text(x,y+15,title,9,true,muted,x>=463?'right':'left')
  y+=20
 }
 function details(value){
  inquiryText.push(value)
  for(const s of wrap(value,506,9)){
   if(y>730){page();table(true)}
   text(45,y+14,s,9,false,muted);y+=17
  }
 }
 function invoice(q,title){
  const groups=orderRows(q)
  if(groups.flatMap(s=>s.rows).reduce((n,x)=>n+x.cents,0)!==q.cents)throw Error('Materialsumme prüfen')
  heading=title
  inquiryText.push('',title)
  table(false)
  for(const group of groups){
   inquiryText.push(group.name)
   let first=true
   for(const r of group.rows){
    const quantity=format(r.qty)+(r.unit?' '+r.unit:' ×')
    const each=!r.included&&r.qty!==1?money(r.cents/r.qty):''
    inquiryText.push(quantity+' '+r.label+(each?' · je '+each:'')+' · '+(r.included||money(r.cents)))
    const lines=wrap(r.label,277,9.5),height=9+lines.length*12
    if(y+height+(first?20:0)>732){page();table(true);first=true}
    if(first){
     rect(36,y,523,20,light)
     text(45,y+14,group.name,9.5,true,green)
     first=false;y+=20
    }
    text(45,y+14,quantity,9.5,false,ink,'left',58)
    lines.forEach((s,i)=>text(109,y+14+i*12,s,9.5,false,ink))
    if(each)text(463,y+14,each,9.5,false,muted,'right',68)
    text(550,y+14,r.included||money(r.cents),9.5,true,ink,'right',79)
    y+=height;rect(36,y-1,523,.5,light)
   }
  }
  if(q.lengths&&Number.isFinite(q.lengths.net)&&Number.isFinite(q.lengths.pv))
   details('Leitungswege · DC '+format(q.lengths.pv)+' m · AC '+format(q.lengths.net)+' m')
  if(q.kind==='panel')details([site(q.site||plan.id)?.name,q.mountName,format(q.metres)+' m Kabelweg',format(q.totalWp)+' Wp danach'].filter(Boolean).join(' · '))
  if(q.kind==='tigo')details('Modulnummern · '+q.indices.map(i=>i+1).join(', '))
  if(q.meterRequired)details('Zähler noch auszuwählen')
  if(q.kind==='pack'||q.kind==='parallel'||q.kind==='swap'||q.kind==='ac')
   details([q.kind==='pack'?'Gerät '+(q.tower+1):'',q.label,format(q.wh/1000)+' kWh danach'].filter(Boolean).join(' · '))
  y+=4
  rect(36,y,523,26,'DAF2EB')
  const total=!installed&&q===current?'Aktuelle Auswahl · Spielpreis':'Bereits im Spiel verrechnet'
  inquiryText.push(total+' · '+money(q.cents))
  text(45,y+17,total,10,true,green)
  text(550,y+17,money(q.cents),11,true,green,'right')
  y+=41
 }
 page()
 if(installed||upgrade){
  if(upgrade){
   invoice(current,'Aktuelle Auswahl · Erweiterung')
   page()
  }
  invoice(g.receipt,'Bisherige Käufe · Erstausstattung')
  for(const [i,order] of (g.retrofit?.history||[]).entries())invoice(order,'Bisherige Käufe · Erweiterung '+(i+1))
 }else invoice(current,'Aktuelle Auswahl · Erstausstattung')
 for(let i=0;i<doc.count;i++){doc.select(i);text(559,819,(i+1)+' / '+doc.count,9,true,muted,'right')}
 // Only the displayed item lines are portable. Never serialize the game or player.
 const plain=inquiryText.join('\n').replace(/\u00a0/g,' ')
 const limited=plain.length>12000?plain.slice(0,11980)+'\n[Liste gekürzt]':plain
 const data=btoa(String.fromCharCode(...new TextEncoder().encode(limited)))
 return doc.finish('Mini Power · Materialliste · Simulation','MPQUOTE1:'+data)
}

export function saveMaterialList(g,upgrade,installed=false){
 const bytes=materialList(g,upgrade,installed)
 const link=document.createElement('a'),url=URL.createObjectURL(new Blob([bytes],{type:'application/pdf'}))
 try{
  link.href=url
  link.download='Mini-Power-Materialliste-'+(installed?'Bestand':upgrade?'Erweiterung':'Planung')+'.pdf'
  document.body.append(link);link.click()
 }finally{
  link.remove()
  setTimeout(()=>URL.revokeObjectURL(url),30000)
 }
}
