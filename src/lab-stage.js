import {projectFor,factors} from './lab-variation.js'
import {limits,labSpeeds} from './lab-project.js'
import {reading} from './lab-profiles.js'
import {furniture} from './room-plan.js'
const e=x=>String(x??'').replace(/[<>"'&]/g,k=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[k]))
const tag=i=>'ABCD'[i]
const short=t=>e(t.replace(/ \([^)]*\)$/,'').replace(/^Anker SOLIX Solarbank /,'Anker ')).replace(/^Zendure SolarFlow /,'Zendure ')
const btn=(action,text,attr='')=>'<button type="button" data-act="'+action+'" '+attr+'>'+text+'</button>'
const shortName={sb3pro:'3 Pro',sb4pro:'4 Pro',stream5000:'5000',streamultra:'Ultra'}
function hardwareCaption(v){
 const p=v.plant
 if(!p?.secondary)return v.has?short(v.label):'Ohne Speicher'
 const models=[p.primary,p.secondary,p.tertiary].filter(Boolean).map(id=>shortName[id])
 if(models.some(name=>!name))return short(v.label)
 const unit=[...new Set(models)].map(name=>{
  const qty=models.filter(model=>model===name).length
  return qty>1?qty+' × '+name:name
 }).join(' + ')
 return unit+' · '+(p.primary==='stream5000'?'Gateway':p.primary==='streamultra'?'Parallelkabel':'Dock')+
  ' · '+Number(p.kwh.toFixed(3)).toLocaleString('de-DE',{maximumFractionDigits:3})+' kWh'
}
function hardwareTitle(v){
 const stacks=v.plant?.towers
 if(!stacks?.some(t=>t.packs.length)||stacks.length<2)return e(v.label)
 const labels=stacks.map(({key,packs},i)=>{
  const pack=packs[0]==='stream5000ext'?'STREAM 5000':packs[0]?.toUpperCase()
  return 'Turm '+(i+1)+' · '+shortName[key]+(pack?' + '+packs.length+' × '+pack:'')
 })
 return e([v.label,...labels].join('\n'))
}
const slot=(i,r,x,color,ev)=>{
 const v=r.rig
 const caption=hardwareCaption(v),detail=hardwareTitle(v)
 const title=tag(i)
 return '<section class="b-view v-cell" data-slot="'+i+'" style="--v:'+color+'">'+
 '<div class="v-name"><b>'+title+'</b><button type="button" class="b-change" data-change="'+i+'" aria-label="Speicher '+title+' auswählen · '+detail+'" aria-haspopup="dialog" title="'+detail+'">'+caption+'</button>'+
 btn('study:'+i,'<svg viewBox="0 0 24 24" width="18" height="18" stroke="currentColor" fill="none" stroke-width="1.8"><path d="M2 7h3m5 0h12M2 17h12m5 0h3"/><circle cx="7.5" cy="7" r="2.5"/><circle cx="16.5" cy="17" r="2.5"/></svg>','aria-label="Anlage '+title+' anpassen" title="Nur '+title+' anpassen"'+(x.study?' class="v-set"':''))+'</div>'+
 '<div class="v-field" tabindex="0" role="group" aria-label="3D-Ansicht '+title+' · Ziehen zum Drehen, Plus und Minus zum Zoomen"><div class="v-pins"></div><span class="v-guide"></span></div>'+
 '<div class="v-select"><button type="button" data-prev="'+i+'" aria-label="Zurück '+title+'">‹</button><button type="button" data-change="'+i+'">'+(v.has?'Speicher tauschen':'Speicher wählen')+'</button><button type="button" data-next="'+i+'" aria-label="Weiter '+title+'">›</button></div>'+
 (r.year?''+(ev?'<div class="ev-live" data-val="garage"></div>':'')+'<div class="v-metrics"><div>Module <b data-val="pv"></b></div><div>'+(ev?'Gesamt':'Haus')+' <b data-val="load"></b></div><div><span data-val="direction">Netz</span> <b data-val="grid"></b></div><div><span data-val="status">Akku</span> <b data-val="soc"></b></div></div>'+
 '<div class="v-total"><div><strong data-val="sum">–</strong><small>Vorteil seit 1. Jan.</small></div><div><b data-val="saving"></b><small data-val="bill"></small></div></div>':
 '<p class="l-warn">'+e(r.error)+'</p>')+
 '<div class="v-open">'+btn('edit:'+i,e(v.integrated?'Integrierter Wechselrichter':v.i.name),'title="Technik ändern"')+
 btn('study:'+i,x.study?'Angepasst':'Anpassen',x.study?'class="v-modified"':'')+'</div></section>'
}
const cameras={installation:'Anlage',house:'Haus',panels:'Module',battery:'Speicher',home:'Innen'}
export function liveDeck(s,ink){
 const {runs}=s.result
 return '<div class="v-bar">'+
 '<div class="v-cams">'+Object.entries(s.p.ev?.enabled?{...cameras,garage:"Auto"}:cameras).map(([v,t])=>'<button data-cam="'+v+'" aria-pressed="'+(v===s.camera.view)+'">'+t+'</button>').join('')+'</div>'+
 '<div class="v-zoom"><select id="v-weather-fx" aria-label="Wetter und Messzeiten" title="Vorschau ändert nur die Ansicht. Zeitsprung zeigt die Werte der Messstunde.">'+
 option('auto','Wetter · Auto',s.camera.weatherFX||'auto')+'<optgroup label="Vorschau · nur Ansicht">'+[['clear','Sonnig'],['cloudy','Bewölkt'],['rain','Regen'],['snow','Schnee']].map(([key,title])=>option(key,title,s.camera.weatherFX)).join('')+'</optgroup>'+(/^dwd(2019|2022|2024)$/.test(s.p.weather)?'<optgroup label="Zeitsprung · Messjahr"><option value="jump-liquid">Zum Regen</option><option value="jump-solid">Zur Winterstunde · fest</option></optgroup>':'')+'</select><button id="v-floor" hidden>EG</button><button data-zoom="1" aria-label="Vergrößern">+</button><button data-zoom="-1" aria-label="Verkleinern">−</button><button data-zoom="0" aria-label="Ansicht zurücksetzen">↺</button></div></div>'+
 '<div class="v-time"><button type="button" id="v-play" aria-label="Zeit starten">▶</button><button id="v-date" title="Datum wählen" aria-expanded="false"></button>'+
 '<b id="v-time"></b><input type="range" min="0" max="287" id="v-clock" aria-label="Tageszeit" value="'+s.step+'">'+
 '<select id="v-rate" aria-label="Zeitraffer">'+labSpeeds.map(x=>'<option value="'+x+'"'+(x===s.tempo?' selected':'')+'>'+x.toLocaleString('de-DE')+' ×</option>').join('')+'</select></div>'+
 '<div id="v-calendar" hidden><button data-day="-1" aria-label="Vortag">‹</button><input id="v-day" aria-label="Tag des Modelljahres" type="range" min="0" max="364" value="'+s.day+'"><button data-day="1" aria-label="Folgetag">›</button><button data-day="0">1. Januar</button></div>'+
 '<div class="v-grid b-deck" style="--slots:'+runs.length+'">'+runs.map((r,j)=>slot(j,r,s.p.rigs[j],ink[j],s.p.ev?.enabled)).join('')+'</div>'+
 '<div class="v-readout"><button id="v-back" aria-label="Voriges Modul">‹</button><b id="v-index">M1</b><button id="v-next" aria-label="Nächstes Modul">›</button><div id="v-watts">'+runs.map((r,i)=>'<b style="color:'+ink[i]+'"></b>').join('')+'</div></div>'+
 '<div class="v-hint"><span id="v-note"></span><span>Modellwerte · 5-Minuten-Mittel</span></div>'+
 '<details class="v-account"><summary>Wie viel Strom nutze ich selbst?</summary><div class="l-scroll"><table><thead><tr><th>Seit 1. Januar</th>'+runs.map((r,i)=>'<th>'+tag(i)+'</th>').join('')+'</tr></thead><tbody>'+
 [['pv','PV vor Leitung'],['used','Selbst versorgt'],['load',s.p.ev?.enabled?'Haus und Auto':'Hausbedarf'],['grid','Netzbezug'],['feed','Einspeisung'],['bill','Stromkosten nach Vergütung']].map(([key,title])=>'<tr><th>'+title+'</th>'+runs.map((r,i)=>'<td data-ytd="'+i+'-'+key+'">–</td>').join('')+'</tr>').join('')+'</tbody></table></div><p class="l-dim">PV zeigt die verfügbare DC-Leistung vor Leitungsverlust und Abregelung. Die Summe gilt jeweils bis zum Ende der fünf angezeigten Minuten. Der Vorteil enthält keine Anschaffungskosten. Bei abweichendem Verbrauch auch die verbleibenden Stromkosten vergleichen.</p></details>'
}
const option=(v,t,chosen)=>'<option value="'+v+'"'+(chosen===v?' selected':'')+'>'+e(t)+'</option>'
const field=(key,label,value,lo,hi,unit,step='any')=>'<label>'+e(label)+' · '+unit+'<input type="number" step="'+step+'" min="'+lo+'" max="'+hi+'" required name="'+key+'" value="'+Number(value.toFixed(5))+'"></label>'
export function editStudy(root,s,i,commit,homeIndex=-1){
 const p=s.p,r=p.rigs[i],q=projectFor(p,r),j=Math.min(s.camera?.panel||0,p.panels.length-1)
 const dlg=document.createElement('dialog')
 dlg.className='v-study';dlg.setAttribute('aria-label','Anlage '+tag(i)+' anpassen')
 const header='<div class="l-line"><h2>Nur '+tag(i)+' anpassen</h2><button type="button" id="v-cancel" aria-label="Schließen">×</button></div>'
 const group=keys=>'<div class="v-pair">'+keys.map(k=>field(k,factors[k][0],q[k],...limits[k],factors[k][1],k==='shift'?1:'any')).join('')+'</div>'
 const body=group(['azimuth','tilt','limit','reserve'])+'<details><summary>Leitung, Schatten & Haushalt</summary>'+group(['metres','shadow','night','standby','shift','loadScale'])+'</details>'
 const individual=()=>{
  const b=p.panels[j],v=q.panels[j]
  return '<details '+(homeIndex<0?'open':'')+'><summary>Modul '+(j+1)+' · '+e(b.model||b.wp+' Wp')+'</summary><div class="v-pair">'+field('wp','Nennleistung',v.wp,1,1500,'Wp')+field('shade','Verlust',v.shade*100,0,100,'%')+'</div></details>'
 }
 const loads=reading(p)&&!p.addHome?'<p class="l-dim">Zählerprofil aktiv. Zusätzliche Geräte im Haushalt freigeben.</p>':
 q.home.length?'<details '+(homeIndex>=0?'open':'')+'><summary>Geräte im Haus</summary>'+q.home.map((a,index)=>{
   const mode=a.on?a.manual?'on':'plan':'off'
   return '<div class="v-pair" data-idx="'+index+'"><label>'+e(furniture[a.type][0])+'<select name="mode'+index+'">'+
   ['off','plan','on'].map((m,k)=>option(m,['Aus','Zeitplan','Immer an'][k],mode)).join('')+'</select></label>'+field('power'+index,'Verbrauch',a.w,1,22000,'W')+'</div>'
 }).join('')+'</details>':''
 dlg.innerHTML='<form>'+header+'<div class="v-inside">'+body+individual()+loads+'</div><div class="v-buttons"><button type="button" id="v-reset">Wie im Original</button><button type="submit" class="l-primary">Übernehmen</button></div></form>'
 root.append(dlg)
 const close=()=>dlg.close()
 dlg.addEventListener('close',()=>dlg.remove(),{once:true})
 dlg.querySelector('#v-cancel').onclick=close
 dlg.querySelector('#v-reset').onclick=()=>{close();commit({})}
 dlg.addEventListener('click',ev=>ev.stopPropagation())
 dlg.addEventListener('cancel',ev=>ev.stopPropagation())
 dlg.querySelector('form').onsubmit=ev=>{
  ev.preventDefault()
  const form=new FormData(ev.target),num=k=>Number(form.get(k)),delta={}
  const changed=(input,old)=>Number(old.toFixed(5))!==input
  for(const k of Object.keys(factors))if(form.has(k)&&changed(num(k),p[k]))delta[k]=changed(num(k),q[k])?num(k):q[k]
  const panels=(r.study?.panels||[]).filter(a=>a.index!==j)
  const patch={index:j}
  if(changed(num('wp'),p.panels[j].wp))patch.wp=changed(num('wp'),q.panels[j].wp)?num('wp'):q.panels[j].wp
  if(changed(num('shade'),p.panels[j].shade*100))patch.shade=changed(num('shade'),q.panels[j].shade*100)?num('shade')/100:q.panels[j].shade
  const angle=r.study?.panels?.find(a=>a.index===j)?.angle
  if(angle!=null)patch.angle=angle
  if(Object.keys(patch).length>1)panels.push(patch)
  if(panels.length)delta.panels=panels
  delta.home=form.has('mode0')?p.home.flatMap((a,index)=>{
   const mode=form.get('mode'+index),w=num('power'+index)
   const different=mode!==(a.on?a.manual?'on':'plan':'off'),power=changed(w,a.w)
   return different||power?[{index,type:a.type,...(different?{mode}:{}),...(power?{w:changed(w,q.home[index].w)?w:q.home[index].w}:{})}]:[]
  }):r.study?.home
  close();commit(delta)
 }
 dlg.showModal()
 if(homeIndex>=0)dlg.querySelector('[name="mode'+homeIndex+'"]')?.focus()
}
