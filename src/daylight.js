import './daylight.css'
import {sourceText} from './languages.js'
import './weather-view.css'
import {visualWeather} from './weather-view.js'
import {weatherSource} from './weather-site-ui.js'
import {weatherOptions,weatherHint} from './weather-scenarios.js'
import {dayModel} from './energy.js'
import {PANELS,mod,byID as $,config,num} from './rules.js'
const time=m=>{const t=(Math.floor(m)%1440+1440)%1440;return [Math.floor(t/60),t%60].map(n=>String(n).padStart(2,'0')).join(':')}
const minutes=s=>{const [h,m]=s.split(':').map(Number);return h*60+m}
const duration=d=>(d.to-d.from+1440)%1440||1440
const watts=w=>Math.round(w)+' W'
const decimal=new Intl.NumberFormat('de-DE',{minimumFractionDigits:2,maximumFractionDigits:2})
const format=(v,u='kWh')=>decimal.format(v)+' '+u
const direction=deg=>{
 const angle=((deg%360+540)%360)-180
 const name=['Süd','Südwest','West','Nordwest','Nord','Nordost','Ost','Südost'][(Math.round(angle/45)+8)%8]
 return angle%45===0?name:name+' ('+(angle>0?'+':'')+num(angle)+'°)'
}
const weather=weatherOptions.map(([id,label])=>[id,id==='normal'?'Typischer Tag':label])
const periods=[['24 h',0,0],['Morgen',300,660],['Abend',960,1320],['Über Nacht',1080,480]]
const opts=(items,selected)=>items.map(([v,t])=>'<option value="'+v+'"'+(v===selected?' selected':'')+'>'+t+'</option>').join('')
const models=PANELS.map(a=>[a.id,a.name+' · '+a.wp+' Wp'])
const mark=(id,value)=>{const el=$(id);if(el&&sourceText(el)!==value)el.textContent=value}
const sum=a=>a.reduce((s,n)=>s+n,0)

// The saved state contains controls and time only. Never persist the curves or
// feed a comparison, a timelapse or a demo back into the career balance.
export function makeDaylight({w,B,I,months,save}){
 let d,base,plant,pair,key,playing=false,elapsed=0
 function init(g){
  const first=g.built[0].model
  const settings=g.settings||{}
  d=g.sunview??={from:0,to:0,cursor:780,month:5,weather:settings.weather||'normal',rate:30,tab:'live',a:first,b:first==='aiko'?'joly':'aiko',ref:0}
  base=config(g)
  // Use the phone's battery strategy. Keep the local weather experiment
  // separate from the phone and from the career's reference-year score.
  for(const name of ['mode','reserve','backupReserve','demand'])if(settings[name]!=null)base[name]=settings[name]
  if(!base.panels[d.ref])d.ref=0
  const k=JSON.stringify([base,d.weather,d.month,d.ref,d.a,d.b])
  if(k===key)return
  key=k
  plant=dayModel({...base,weather:d.weather},d.month)
  // Two single modules at the same reference position, before the inverter limit.
  pair=dayModel({...base,weather:d.weather,watts:10000,occludingPanels:base.panels.filter((_,i)=>i!==d.ref),panels:[d.a,d.b].map(id=>({...base.panels[d.ref],wp:mod(id).wp}))},d.month)
 }
 function curve(){
  const span=duration(d),comp=d.tab==='compare'
  const values=Array.from({length:121},(_,i)=>{
   const m=d.from+span*i/120
   if(comp)return pair.at(m).panels
   const s=plant.at(m);return [sum(s.panels),s.ac]
  })
  const max=Math.max(1,...values.flat())*1.08
  const path=j=>'M'+values.map((row,i)=>(i*2.5)+','+(62-row[j]/max*60).toFixed(2)).join(' L')
  const lead=path(0),trail=path(1)
  return '<div class="sungraph"><svg viewBox="0 0 300 64" preserveAspectRatio="none" aria-hidden="true">'+
   '<defs><linearGradient id="sunfill" x1="0" x2="0" y1="0" y2="1"><stop stop-color="#ffcf52" stop-opacity=".32"/><stop offset="1" stop-color="#ffcf52" stop-opacity=".015"/></linearGradient></defs>'+
   '<path d="M0 10H300M0 36H300M0 62H300M75 0V64M150 0V64M225 0V64" stroke="white" opacity=".16" stroke-dasharray="2 4"/>'+
   '<path d="'+lead+' L300 64H0Z" fill="url(#sunfill)"/><path d="'+lead+'" stroke="#ffcf52" stroke-width="2" fill="none" vector-effect="non-scaling-stroke"/>'+
   '<path d="'+trail+'" stroke="#69edc6" stroke-width="2" fill="none" stroke-dasharray="5 3" vector-effect="non-scaling-stroke"/></svg>'+
   '<div class="sunline" id="suncursor"></div><input aria-label="Uhrzeit im gewählten Zeitraum" id="sunseek" type="range" min="0" step="1" max="'+span+'" value="'+Math.floor(d.cursor)+'"></div>'+
   '<div class="sunticks">'+[0,.25,.5,.75,1].map(f=>'<span>'+time(d.from+span*f)+'</span>').join('')+'</div>'
 }
 function comparison(){
  const face=base.panels[d.ref],az=((face.azimuth+540)%360)-180
  const shade=(base.scenery||base.panels.some(p=>p.surface))?'<span id="refshade"></span>':num(face.shade*100,1)+' % Schatten'
  const energy=pair.energy(d.from,d.to).panels
  return '<div class="sunpair">'+['a','b'].map((k,i)=>{
   const a=mod(d[k]),area=a.l*a.h
   return '<div><select data-sun="'+k+'" aria-label="Vergleichsmodul '+k.toUpperCase()+'">'+opts(models,a.id)+'</select>'+
    '<b id="duel'+i+'"></b><strong>'+format(energy[i])+'</strong><span>'+num(a.l*1000)+' × '+num(a.h*1000)+' mm</span><span>'+num(a.wp/area)+' Wp/m²</span></div>'
  }).join('')+'</div>'+
  '<div class="sameplace"><select data-sun="ref" aria-label="Gleicher Montageplatz">'+opts(base.panels.map((_,j)=>[j,'Platz '+(j+1)]),d.ref)+'</select>'+
  '<span>'+base.tilt+'° Neigung · '+direction(az)+' · '+shade+'</span></div>'+
  '<small>Gleicher Platz, ohne AC-Limit. Energie im gewählten Zeitraum. Passform nicht geprüft.</small>'
 }
 function plantView(g){
  const battery=base.kwh>0&&base.mode!=='direct'
  return '<div class="sunout"><div><span>AC jetzt</span><b id="sunac"></b></div><div><span title="Solarstrom einschließlich direkt geladener Energie">PV heute</span><b id="suntoday"></b></div>'+
   '<div title="Heute selbst genutzter Solarstrom × Strompreis"><span>Gespart</span><b id="sunsaved"></b></div></div>'+
   '<div class="sunrows"><div class="sunlabels"><span>Vor AC-Limit</span><span title="Anteil des abgeschatteten Direktlichts">Schatten</span><span>Jetzt</span><span>Heute</span></div>'+
   g.built.map((v,j)=>{
    const m=mod(v.model)
    return '<div><span class="sunmodule" title="'+m.name+' · '+m.wp+' Wp"><i>'+(j+1)+'</i><span>'+m.name+'</span>'+
     (v.shade?' <span class="sunloss">−'+num(v.shade*100)+'%</span>':'')+
     '</span><span class="sun-obscured" title="Schattenanteil am Direktlicht" id="pshade'+j+'"></span><b id="pout'+j+'"></b><em id="penergy'+j+'"></em></div>'
   }).join('')+'</div>'+
   '<div class="sunflow"><span>Selbst genutzt <strong id="sunused"></strong></span>'+
   (battery?'<span>Akku <strong id="sunsoc"></strong></span>':'<span>Ins Netz <strong id="sunfeed"></strong></span>')+'</div>'
 }
 function card(g){
  init(g)
  const tab=d.tab,cmp=tab==='compare'
  const select=(k,label,items)=>'<select data-sun="'+k+'" aria-label="'+label+'">'+opts(items,d[k])+'</select>'
  const heading=cmp?'Anlage':'Vergleichen'
  const tariff=num(base.rate*100,2)+' ct/kWh'
  const span=duration(d)===1440?'24 h':time(d.from)+' – '+time(d.to)
  const date='15. '+months[d.month]
  const legend=cmp?'<div class="sunlegend sunduel"><span>'+mod(d.a).name+'</span><span>'+mod(d.b).name+'</span></div>':
   '<div class="sunlegend"><span>'+g.built.length+(g.built.length===1?' Modul':' Module')+' <b id="sunraw"></b></span><span>AC <b id="sunplotAC"></b></span>'+
   '<span>Abgeregelt <b id="suncut"></b></span><span title="AC-Ertrag im gewählten Zeitraum">'+span+' · '+format(plant.energy(d.from,d.to).ac)+'</span></div>'
  return '<section class="sunpanel'+(d.setting?' settingsOpen':'')+'" aria-label="Sonnenlauf">'+
   '<div class="sunbody"><div class="suncontrols"><div class="sunhead">'+B(g.demo?'home':'summary','','ArrowLeft','sunback',false,g.demo?'Hauptmenü':'Zur Bilanz')+
   '<h2>Sonnenlauf</h2>'+B('solar:tab',heading,cmp?'Zap':'PanelTop','sunmode',false,heading)+'</div>'+
   '<div class="sunplay">'+B('solar:play','',playing?'Pause':'Play','sunrun',false,playing?'Anhalten':'Abspielen')+
   '<time id="sunclock"></time><span id="sunphase"></span>'+select('rate','Zeitraffer in Minuten pro Sekunde',[[1,'1 min/s'],[6,'6 min/s'],[30,'30 min/s'],[90,'90 min/s'],[180,'10.800×'],[600,'36.000×'],[1800,'108.000×']])+'</div></div>'+
   (cmp?comparison():plantView(g))+
   (cmp?'':B('monitor:start','Dauerbetrieb · mehrere Tage','Play','sunmode'))+
   '<small class="sunfoot" title="Modellwerte, keine Wettervorhersage.">Modell · '+date+' · '+direction(base.azimuth)+' · '+(cmp?weatherSource(base,false):tariff)+(weatherHint(d.weather)&&d.weather!=='normal'?' · '+weatherHint(d.weather):'')+'</small></div>'+
   '<div class="sunplot">'+legend+
   curve()+
   '<div class="sunform">'+select('month','Monat',months.map((t,i)=>[i,t]))+select('weather','Wetter',weather)+'</div>'+
   '<div class="sunperiod">'+periods.map(([s,start,end],i)=>B('solar:range'+i,s,'',d.from===start&&d.to===end?'sel':'')).join('')+'</div>'+
   '<div class="sunbound">'+[['from','Von'],['to','Bis']].map(([k,label])=>'<label>'+label+'<input type="time" required data-sun="'+k+'" value="'+time(d[k])+'"></label>').join('')+
   (d.to<=d.from?'<b>+1 Tag</b>':'')+'</div>'+
   B('solar:settings',(weather.find(x=>x[0]===d.weather)||weather[0])[1]+' · '+span,d.setting?'ChevronDown':'Settings2','sunsettings',false,'Wetter, Monat und Zeitraum')+
   '</div></section>'
 }
 function paint(){
  const m=d.from+d.cursor,s=plant.at(m)
  w.daylight(s,d.weather,visualWeather({weather:d.weather,days:0,minute:m%1440},d.weather==='normal'?'auto':d.weather))
  if(!$('sunseek'))return
  $('sunseek').value=Math.floor(d.cursor)
  $('sunseek').setAttribute('aria-valuetext',time(m))
  $('suncursor').style.left=(100*d.cursor/duration(d))+'%'
  mark('sunclock',time(m))
  mark('sunphase',s.up<-.1?'Nacht':s.up<.12?(s.west>0?'Abend':'Morgen'):'Tag')
  mark('sunraw',watts(sum(s.panels)))
  mark('sunac',watts(s.ac))
  if(d.tab!=='compare'){
   const today=plant.today(m%1440)
   mark('sunplotAC',watts(s.ac))
   mark('suncut',watts(Math.max(0,s.limited-Math.min(s.dcSurplus,today.captureW))))
   mark('suntoday',format(today.ac+today.captured))
   mark('sunsaved',format(today.used*base.rate,'€'))
   mark('sunused',format(today.used))
   mark('sunfeed',format(today.feed))
   mark('sunsoc',Math.round(today.soc*100)+' %')
   s.panels.forEach((v,j)=>{
    mark('pout'+j,watts(v))
    mark('penergy'+j,format(today.panels[j]))
   })
  }
  const shadeLabel=i=>Math.round(100*(s.shade?.[i]??0))+' %'
  if(d.tab==='compare'){
   if($('refshade'))mark('refshade',s.up<=0?'Nacht':shadeLabel(d.ref)+' Schatten')
  }else s.panels.forEach((v,j)=>{
   const node=$('pshade'+j)
   if(!node)return
   const blocked=s.shade?.[j]??0
   node.classList.toggle('shaded',s.up>0&&blocked>=.005)
   mark('pshade'+j,s.up<=0?'–':shadeLabel(j))
  })
  if(d.tab==='compare')pair.at(m).panels.forEach((v,j)=>mark('duel'+j,watts(v)))
 }
 function playback(on){
  playing=on;elapsed=0
  const b=document.querySelector('[data-do="solar:play"]')
  if(b){b.innerHTML=I(on?'Pause':'Play');b.title=on?'Anhalten':'Abspielen';b.setAttribute('aria-label',b.title)}
 }
 function tick(dt){
  if(!playing)return
  elapsed+=dt
  if(elapsed<1/24)return
  d.cursor=(d.cursor+elapsed*d.rate)%duration(d)
  elapsed=0;paint()
 }
 function redraw(g){
  const el=document.querySelector('.sunpanel')
  if(!el)return
  const y=el.scrollTop
  el.outerHTML=card(g);document.querySelector('.sunpanel').scrollTop=y
  paint();save()
 }
 function action(g,v){
  if(v==='play'){playback(!playing);save();return}
  if(v==='settings')d.setting=!d.setting
  if(v==='tab'){d.tab=d.tab==='compare'?'live':'compare';d.setting=false}
  if(v.startsWith('range')){
   const [,start,end]=periods[Number(v.slice(-1))]
   d.from=start;d.to=end;d.cursor=0;d.setting=false
  }
  redraw(g)
 }
 function change(g,el){
  if(el.id==='sunseek'){save();return}
  const k=el.dataset.sun
  if(!k)return
  const v=el.value
  if(k==='from'||k==='to'){
   if(!el.validity.valid||!v){el.value=time(d[k]);return}
   d[k]=minutes(v);d.cursor=0
  }else if(['rate','month','ref'].includes(k))d[k]=Number(v)
  else if(['a','b'].includes(k)){
   const other=k==='a'?'b':'a'
   if(v===d[other])d[other]=d[k]
   d[k]=v
  }else if(k==='weather')d[k]=v
  redraw(g)
  document.querySelector('[data-sun="'+k+'"]')?.focus({preventScroll:true})
 }
 function seek(el){
  playback(false)
  d.cursor=Number(el.value);paint()
 }
 return {card,paint,change,action,seek,tick,play:()=>playback(true),stop:()=>playback(false)}
}
