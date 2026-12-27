// One sample end on the first paid DC run. Tool families and on-screen
// checks refer to Stäubli MA273 (MC4-Evo 2), with no live installation.
import {num} from './rules.js'
import {cablePlan} from './purchase.js'

export function newBench(receipt){
 if(!receipt?.items?.some(item=>item.metres&&item.label.startsWith('NEUT ')))return null
 const plan=cablePlan(receipt.cuts||[])
 if(!plan)return null
 // Preserve the actual packing partition, even if two reels share a SKU.
 const i=plan.groups.findIndex(group=>group&1)
 return {phase:0,die:6,strokes:0,runs:0,roll:i+1,metres:plan.rolls[i].metres}
}
export function doBench(g,action){
 const b=g.bench
 if(g.phase!=='cableBench'||!b||b.phase>=6)return false
 if(['4','6','10'].includes(action)){
  if(b.phase!==0)return false
  b.die=+action
  return true
 }
 if(b.die!==6||action!==(b.phase===3?'crimp':'next'))return false
 if(b.phase===3)b.strokes++
 if(++b.phase===6)b.runs=g.receipt.cuts.length
 return true
}

const stages=[
 ['Werkzeug','Werkzeug für 6 mm² prüfen','Schere, Abisolierzange, Crimpzange mit Einsatz und Lokator, Montageschlüssel, Drehmomentschlüssel und Prüfstift liegen bereit.','Werkzeug bereitstellen','Wrench'],
 ['Zuschnitt','Rote Leitung ablängen','Die Schere folgt dem ersten Weg aus deinem Plan.','Nach Plan schneiden','Scissors'],
 ['Kabelende','Ein Ende vorbereiten','Die Abisolierzange bereitet das Ende für den Kontakt vor.','Ende abisolieren','Wrench'],
 ['Crimp','Einen Kontakt crimpen','Halte die Zange bis zum Anschlag oder tippe sie einmal an.','Zange schließen','Wrench'],
 ['Gehäuse','Kontakt einsetzen','Prüfe den Crimp und setze den Kontakt ins Gehäuse ein.','Prüfen und einsetzen','Check'],
 ['Prüfung','Kontaktsitz prüfen','Prüfstift und Drehmomentschlüssel dienen im Spiel der letzten Kontrolle.','Prüfen und zum Gerät','ShieldCheck']
]

function artwork(s){
 const reel='<g transform="translate(103 116)">'+Array.from({length:10},(_,i)=>'<circle r="'+(86-i*6.8)+'" stroke="#f7614c" stroke-width="5.8" fill="#9c302a"/>').join('')+
  '<circle r="26" fill="#9eb1c0"/><circle r="17" fill="#1b3647"/></g><path d="M103 202H358" stroke="#f36149" stroke-width="11"/><path d="M103 200H358" stroke="#ff9285" stroke-width="2"/>'
 const dies='<g transform="translate(204 75)"><rect width="149" height="76" rx="8" fill="#091e2c"/>'+
  [4,6,10].map((n,i)=>'<g transform="translate('+(i*46+11)+' 12)"><path d="M0 0h12a6 6 0 0 0 12 0h12v29H0Z" fill="'+(n===6?'#ffbf3e':'#c3d6e5')+'"/><text x="18" y="51" fill="white" text-anchor="middle" font-size="15">'+n+'</text></g>').join('')+'</g>'
 const scissors='<g stroke-linecap="round"><path d="M212 52L306 213M320 52L226 213" stroke="#bfd3de" stroke-width="13"/><path d="M212 52L245 108M320 52L287 108" stroke="#ffbf3e" stroke-width="20"/><circle cx="266" cy="145" r="13" fill="#25394b"/><circle cx="266" cy="145" r="6" fill="#a5b8c5"/></g>'
 const cable='<path d="M26 126H179" stroke="#d64c3c" stroke-width="30"/><path d="M26 119H179" stroke="#fb8265" stroke-width="7"/>'
 const strip='<path d="M182 126H269" stroke="#df5947" stroke-width="30"/><path d="M178 66V108M178 144V188" stroke="#b3c9d6" stroke-width="18"/><path d="M151 68H206M151 187H206" stroke="#ffbf3e" stroke-width="20"/>'
 const tip=Array.from({length:6},(_,i)=>'<path d="M179 '+(119+i*2.7)+'h63" stroke="#fda767" stroke-width="2.1"/>').join('')+
  '<g class="benchSleeve" transform="translate(0 126) scale(1 '+(s>3?.68:1)+')"><rect x="202" y="-15" width="49" height="30" rx="5" fill="#c39748"/><rect x="202" y="-10" width="49" height="7" fill="#f3d37e"/></g><path d="M249 126H321" stroke="#c3d6e5" stroke-width="16"/><path d="M249 122H321" stroke="white" stroke-width="3"/>'
 const pivot='<rect x="162" y="60" width="22" height="132" rx="9" fill="#8195a3"/><rect x="168" y="68" width="10" height="116" rx="5" fill="#314c5b"/>'
 const jaws='<g stroke-linecap="round">'+[-1,1].map(side=>'<g transform="translate(0 126) scale(1 '+side+')"><g class="benchJaw"><path d="M77 88L182 54H251" stroke="#9eb3bd" stroke-width="19"/><path d="M65 91L149 65" stroke="#eb5a47" stroke-width="25"/><rect x="191" y="40" width="72" height="31" rx="6" fill="#172a3a"/><path d="M205 40V68H247V40H237Q226 54 215 40Z" fill="#b0c5d1"/></g></g>').join('')+'</g>'
 const shell='<rect x="139" y="92" width="150" height="68" rx="12" fill="#0c1925"/><rect x="257" y="101" width="67" height="50" rx="8" fill="#0c1925"/>'+
  Array.from({length:6},(_,i)=>'<rect x="'+(151+10*i)+'" y="96" width="5" height="60" rx="2" fill="#384b5c"/>').join('')+
  '<path d="M231 90V162" stroke="#8096a1" stroke-width="9"/><path d="M307 126H359" stroke="#e84f43" stroke-width="17"/><path d="M336 117V135" stroke="white" stroke-width="5"/>'
 const ok='<circle cx="257" cy="51" r="23" fill="#143d3b"/><path d="M244 50L254 60L271 42" stroke="#65edc4" stroke-width="6" fill="none"/>'
 return '<svg class="cableDrawing" viewBox="0 0 380 250" aria-hidden="true">'+
  (s<2?reel+(s?scissors:dies):(s===3?pivot:'')+cable+(s===2?strip:tip)+(s===3?jaws:s===4?ok:s===5?shell+ok:''))+
  Array.from({length:34},(_,i)=>'<path d="M'+(25+i*10)+' 240v-'+(i%5?7:13)+'" stroke="#849bb0" stroke-width="1.5"/>').join('')+'</svg>'
}

export function cableStation(g,B){
 const b=g.bench,s=b.phase,[,title,desc,action,icon]=stages[s],cuts=g.receipt.cuts
 // The first allocation can also contain short extensions for the
 // panel side. The sample cut is the trunk only, never the whole bundle.
 const {items,lengths}=g.receipt
 const trunk=lengths?.junctions?.find(j=>j.panels[0]===0)
 const length=trunk?.meters??cuts[0],left=Math.max(0,b.metres-(s>1?length:0))
 const pairs=items?.find(i=>i.sku==='31002')?.qty??cuts.length*2
 const paired=!!lengths?.junctions?.length
 const controls=s===0?'<div class="benchSizes">'+[4,6,10].map((n,i)=>B('bench:'+n,(i+1)+' · '+n+' mm²','',n===b.die?'sel':'')).join('')+
  '</div>'+(b.die!==6?'<small role="alert">Falscher Crimpbereich. Mit 2 auf 6 mm² wechseln.</small>':''):''
 const stock='<div class="benchStock"><span>Rollensatz '+b.roll+' · Rot / Schwarz</span><b>2 × '+b.metres+' m</b><span>Rot '+(s>1?'nach dem Schnitt':'vor dem Schnitt')+'</span><b>'+num(left,2)+' m</b><span>Steckerpaare im Auftrag</span><b>'+pairs+'</b></div>'
 return '<section class="cableStation" data-bench-step="'+s+'"><div class="benchHeading"><span class="micro">Kabelwerkstatt</span><b>NEUT 6 mm² · Stäubli MC4-Evo 2</b></div>'+
  '<div class="benchStages">'+stages.map(([label],i)=>'<span class="'+(i===s?'here':i<s?'done':'')+'">'+label+'</span>').join('')+'</div>'+
  '<div class="benchBody"><div class="benchArt"><b>DC 1 · Rot · '+num(length,2)+' m</b>'+artwork(s)+'</div><div class="benchCopy"><h2>'+title+'</h2><p>'+desc+'</p>'+(s===0?controls:stock)+'</div></div>'+
  '<div class="benchFooter"><div><b>Das Team fertigt die übrigen Enden.</b><small>'+(paired?'Y-Stecker am Modulfeld, Hauptleitungen zum Gerät.':'Du steckst die Leitungen am Gerät ein.')+'</small></div><div>'+
  (s===3?'<div class="gauge"><i id="progress"></i></div>':'')+B(s===3?'hold':'bench:next','E · '+(s===5&&paired?'Prüfen und verkabeln':action),icon,s===3?'main hold':'main',b.die!==6)+'</div></div>'+
  '<small>Spielsimulation. Reale Montage durch Fachkräfte nach Herstellerangaben.</small></section>'
}

export function crimpMotion(root,t){
 const motion=Math.min(1,t/.9)
 for(const jaw of root.querySelectorAll('.benchJaw'))jaw.setAttribute('transform','translate(0 '+(-31*motion)+')')
 root.querySelector('.benchSleeve')?.setAttribute('transform','translate(0 126) scale(1 '+(1-.32*Math.max(0,(motion-.76)/.24))+')')
}
