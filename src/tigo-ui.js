import {device,mod,num} from './rules.js'
import {upgradeFigures} from './economics-ui.js'
import {materialActions} from './material-list.js'
import {tigoReason,hitSeries} from './tigo.js'
import {retrofitBudget,tigoQuote,tigoOrder,tigoUnit,tigoName} from './retrofit.js'

const money=cents=>num(cents/100,2)+' €'
const names=indices=>indices.map(i=>'M'+(i+1)).join(', ')
const selection=g=>Array.isArray(g.tigoSelection)?g.tigoSelection.filter(i=>Number.isInteger(i)&&i>=0&&i<g.built.length):[]
const clear=g=>{delete g.tigoSelection;delete g.tigoReview;delete g.tigoUpdated}

export function tigoAction(g,act){
 if(g.phase!=='operation'||g.operation?.view!=='modules'||!act?.startsWith('tigo:'))return
 const verb=act.slice(5)
 if(verb==='close'){clear(g);return 'close'}
 if(verb==='back'){delete g.tigoReview;return}
 if(verb==='install'){
  const done=tigoOrder(g,g.tigoReview)
  delete g.tigoReview
  if(done){clear(g);g.tigoUpdated=true;return 'installed'}
  return
 }
 if(g.tigoReview)return
 const chosen=selection(g)
 if(verb==='review'){
  const q=tigoQuote(g,chosen)
  if(q.ok)g.tigoReview=q
 }else if(/^pick-\d+$/.test(verb)){
  const index=Number(verb.slice(5))-1
  if(index<0||index>=g.built.length||tigoReason(g,index))return
  delete g.tigoUpdated
  g.tigoSelection=chosen.includes(index)?chosen.filter(i=>i!==index):[...chosen,index]
 }
}

function review(g,sample,{B,H,ico}){
 const o=g.tigoReview,q=tigoQuote(g,o.requested)
 const stale=o.id!==q.id||o.left!==q.left||o.cents!==q.cents
 const row=(name,value)=>'<div class="trow"><span>'+name+'</span><b>'+value+'</b></div>'
 return '<div class="trow">'+H('Nachrüstung prüfen')+ico('tigo:back','ArrowLeft','Zurück zur Auswahl')+'</div>'+
  '<b>'+q.name+'</b><p class="tg-targets">'+names(q.indices)+'</p>'+
  (q.qty>q.requested.length?'<p>Bei unterschiedlichen Modultypen, Ausrichtungen oder Neigungen erhält im Spiel der ganze Strang Optimierer.</p>':'')+
  row(q.qty+' × '+money(q.unit),money(q.unit*q.qty))+
  '<div class="tg-total">'+row('Gesamt',money(q.cents))+row('Verbleibendes Budget',money(q.left))+'</div>'+
  (q.ok&&!stale?upgradeFigures(g,q):'')+
  (!q.indices.some(i=>sample.shade?.[i]>0)?'<small>Kein Schatten auf der Auswahl. Aktueller Mehrertrag 0 W.</small>':'')+
  '<small>Spielpreis ohne Lohn und Versand. Keine Anschlussfreigabe.</small>'+
  (stale||!q.ok?'<p>Die Auswahl hat sich geändert. Bitte erneut prüfen.</p>':'')+
  (q.ok&&!stale?materialActions+B('retrofit:compareQuote','Vergleichen','ChartNoAxesColumn'):'')+
  B('tigo:install','Für '+money(q.cents)+' nachrüsten','Check','main',!q.ok||stale)+
  B('tigo:back','Auswahl ändern','ArrowLeft','bare')
}

export function tigoCard(g,sample,helpers){
 const {B,H,ico}=helpers
 const wrap=body=>'<section class="dock run tigo" aria-label="Module und Optimierer">'+body+'</section>'
 if(g.tigoReview)return wrap(review(g,sample,helpers))
 const indices=selection(g),q=indices.length?tigoQuote(g,indices):null
 const selected=new Set(q?.indices??indices)
 const compatible=hitSeries(g.dev)
 const rows=g.built.map((b,i)=>{
  const power=Math.round(sample.panels?.[i]??0),shade=sample.shade?.[i]??0
  const reason=tigoReason(g,i)
  const name=mod(b.model)?.name??'Modul'
  const target=selected.has(i),direct=indices.includes(i)
  const icon=b.tigo?'Check':target?'Check':''
  const tag=b.tigo?'Tigo':target&&!direct?'Strang':name
  const text='<b>M'+(i+1)+'</b><span>'+tag+'</span><b>'+power+' W</b><span class="'+(shade>.005?'tg-shaded':'')+'">'+num(100*shade)+' %</span>'
  return B('tigo:pick-'+(i+1),text,icon,'tg-module'+(target?' selected':'')+(b.tigo?' installed':''),!!reason,
   'Modul '+(i+1)+' · '+name+' · '+power+' W · '+num(100*shade)+' % Schatten'+(reason?' · '+reason:''))
   .replace('data-do=','aria-pressed="'+target+'" data-do=')
 }).join('')
 const next=g.built.findIndex(b=>!b.tigo)
 const unavailable=next<0?'Alle Module sind mit Tigo ausgestattet.':
  !compatible?tigoReason(g,next):g.built.every((b,i)=>!!tigoReason(g,i))?tigoReason(g,next):''
 return wrap('<div class="trow">'+H(g.tigoShop?'Tigo-Optimierer':'Module',device(g.dev)?.short)+ico('tigo:close',g.tigoShop?'ArrowLeft':'X',g.tigoShop?'Zurück zur Auswahl':'Zurück zum Betrieb')+'</div>'+
  '<div class="tg-head"><span>Modul</span><span>Leistung</span><span>Schatten</span></div>'+
  '<div class="tg-scroll">'+rows+'</div>'+
  (g.tigoUpdated?'<b class="tg-done" role="status">Tigo installiert · Leistung aktualisiert</b>':'')+
  '<div class="trow"><b>'+tigoName+'</b><span>'+money(tigoUnit)+' / Modul</span></div>'+
  (unavailable?'<small>'+unavailable+'</small>':
   '<small>Bei gleicher Ausrichtung und Neigung kann ein einzelnes Modul Tigo erhalten, wenn der Strang allein am MPPT liegt. Simulation ohne Anschlussfreigabe.</small>'+
   (!(q?.indices??g.built.map((_,i)=>i)).some(i=>sample.shade?.[i]>0)?
    '<small>Aktuell ohne Schatten'+(sample.up<=0?' · 0 W Mehrertrag':'')+'. Vorabmontage möglich.</small>':'')+
   (q?.qty>indices.length?'<small>Der gemischte Strang benötigt Optimierer an allen Modulen.</small>':'')+
   (q&&!q.ok?'<small class="tg-shaded">'+q.reason+'</small>':'')+
   B('tigo:review',q?q.qty+' × Tigo prüfen · '+money(q.cents):'Module auswählen','ArrowRight','main',!q?.ok)+
   '<small>Restbudget '+money(retrofitBudget(g))+'</small>'))
}
