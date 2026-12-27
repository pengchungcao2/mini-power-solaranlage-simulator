// Edit an isolated daily schedule. Only a confirmed batch reaches the three
// simulations, so a partially typed time cannot invalidate a running comparison.
export const loadButton='<button type="button" class="lv-load-open" data-load="open" aria-haspopup="dialog">'+
 '<svg aria-hidden="true" viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round">'+
 '<path d="M7 2v5m6-5v5M4 7h12v2a6 6 0 0 1-12 0ZM10 15v3"/></svg>'+
 '<span>Geräte und E-Auto</span><b></b></button>'

const clock=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')
const fold=value=>value.toLocaleLowerCase().normalize('NFD').replace(/\p{M}/gu,'').trim()
const percent=m=>m/14.4+'%'

function device(row,index){
 const label='lv-appliance-'+index
 const item=document.createElement('div')
 item.className='lv-appliance'
 item.dataset.loadId=row.id
 item.dataset.loadType=row.type
 const field=(key,title)=>'<label><span id="'+label+'-'+key+'">'+title+'</span><input data-load="'+key+
  '" aria-labelledby="'+label+' '+label+'-'+key+'" required '+(key==='duration'?
  'type="number" inputmode="numeric" min="1" max="1440" step="1"':'type="time" step="60"')+'></label>'
 item.innerHTML='<label class="lv-use"><input type="checkbox" role="switch" data-load="enabled" aria-labelledby="'+label+'">'+
  '<span><b id="'+label+'"></b><small>'+(row.ev?'<span>Ladefenster</span> · ':'')+Number(row.watts.toFixed(2))+' W</small></span></label>'+
  '<div class="lv-hours">'+field('start','Von')+field('end','Bis')+field('duration','Dauer (min)')+
  '<div class="lv-span" aria-hidden="true"><i></i><i></i></div></div>'
 item.querySelector('b').textContent=row.name
 const get=key=>item.querySelector('[data-load="'+key+'"]')
 const enabled=get('enabled'),start=get('start'),end=get('end'),duration=get('duration')
 const [first,second]=item.querySelectorAll('i')
 enabled.checked=row.enabled
 start.value=clock(row.start)
 end.value=clock(row.end)
 duration.value=row.duration
 function sync(key){
  const on=enabled.checked
  const fields=[start,end,duration]
  if(!on&&fields.some(field=>!field.validity.valid)){
   // Discard incomplete input when switching off, not the saved schedule.
   start.value=clock(row.start);end.value=clock(row.end);duration.value=row.duration
  }
  for(const field of fields)field.disabled=!on
  if(!on)return
  const from=start.valueAsNumber/60000
  if(start.validity.valid){
   if(key==='end'){
    if(end.validity.valid)duration.value=(end.valueAsNumber/60000-from+1440)%1440||1440
   }
   else if(duration.validity.valid)end.value=clock((from+duration.valueAsNumber)%1440)
  }
  if(!fields.every(f=>f.validity.valid))return
  const stop=from+duration.valueAsNumber
  first.style.left=percent(from)
  first.style.right=percent(Math.max(0,1440-stop))
  second.style.width=percent(Math.max(0,stop-1440))
 }
 function change(){
  const value={id:row.id,enabled:enabled.checked,start:start.valueAsNumber/60000,duration:duration.valueAsNumber}
  if(value.enabled!==row.enabled||value.start!==row.start||value.duration!==row.duration)return value
 }
 sync()
 return {row,item,enabled,sync,change}
}

export function wireLoads(board,live,paint,notify,signal){
 const open=board.querySelector('.lv-load-open')
 if(!open)return
 const count=()=>{open.querySelector('b').textContent=live.loadPlan.filter(a=>a.enabled).length}
 count()
 open.addEventListener('click',()=>{
  const resume=live.playing
  if(resume){live.toggle();paint()}
  const dialog=document.createElement('dialog')
  dialog.className='lv-loads'
  dialog.setAttribute('aria-labelledby','lv-load-title')
  const profile=live.lanes[0].p.profile
  dialog.innerHTML='<div class="lv-load-head"><h2 id="lv-load-title">Geräte und E-Auto</h2>'+
   '<p>Täglich für A, B und C. Dein Spielstand bleibt unverändert.</p>'+
   '<div class="lv-filter"><input type="search" data-load="search" aria-label="Gerät suchen" placeholder="Gerät suchen">'+
   '<button type="button" data-load="all" aria-pressed="true" autofocus>Alle</button>'+
   '<button type="button" data-load="active" aria-pressed="false"><span>Aktiv</span><b></b></button></div></div>'+
   '<div class="lv-load-list"><p>Gleiche Uhrzeit bedeutet 24 Stunden.</p>'+
   (profile&&profile!=='own'?'<p class="lv-load-warn">Aktive Geräte zählen zusätzlich zum Messprofil.</p>':'')+
   '<p data-load="empty" hidden>Keine Treffer</p></div>'+
   '<p role="alert" hidden>Bitte prüfe die Zeiten.</p>'+
   '<div class="lv-load-actions"><button type="button" data-load="reset">Original</button>'+
   '<button type="button" data-load="cancel">Abbrechen</button>'+
   '<button type="button" class="l-primary" data-load="apply">Neu berechnen</button></div>'
  const get=key=>dialog.querySelector('[data-load="'+key+'"]')
  const search=get('search'),all=get('all'),active=get('active'),empty=get('empty')
  const error=dialog.querySelector('[role=alert]'),list=dialog.querySelector('.lv-load-list')
  const order=a=>a.ev?0:a.installed?1:2
  const items=[...live.loadPlan].sort((a,b)=>order(a)-order(b)).map(device)
  for(const {item,row} of items){
   if(row.ev)item.insertAdjacentHTML('beforeend','<p>Das Ladefenster erlaubt das Laden, garantiert aber keinen vollen Akku.</p>')
   if(row.ev||row.type==='wallbox')item.insertAdjacentHTML('beforeend','<p>E-Auto und Wallbox schließen sich aus.</p>')
   list.append(item)
  }
  let onlyActive=false
  function filter(reset){
   const term=fold(search.value)
   let found=0,enabled=0
   for(const {item,enabled:box} of items){
    if(box.checked)enabled++
    item.hidden=(onlyActive&&!box.checked)||!!term&&!fold(item.querySelector('b').textContent).includes(term)
    if(!item.hidden)found++
   }
   active.querySelector('b').textContent=enabled
   all.setAttribute('aria-pressed',String(!onlyActive))
   active.setAttribute('aria-pressed',String(onlyActive))
   empty.hidden=!!found
   if(reset)list.scrollTop=0
  }
  function close(changed=false){
   dialog.close();dialog.remove()
   if(resume&&!live.playing&&!live.ended)live.toggle()
   if(changed){count();notify('Ab Startzeit neu berechnet')}
   paint()
  }
  function apply(){
   const invalid=list.querySelector('input:invalid')
   if(invalid){
    onlyActive=false;search.value='';filter()
    invalid.focus();invalid.reportValidity();return
   }
   const changes=items.map(d=>d.change()).filter(Boolean)
   if(!changes.length)return close()
   if(!live.setLoads(changes)){error.hidden=false;return}
   close(true)
  }
  dialog.addEventListener('cancel',e=>{e.preventDefault();close()})
  dialog.addEventListener('input',e=>{
   error.hidden=true
   if(e.target===search){filter(true);return}
   const entry=items.find(a=>a.item.contains(e.target))
   if(!entry)return
   const key=e.target.dataset.load
   entry.sync(key)
   if(key!=='enabled')return
   if(entry.enabled.checked&&(entry.row.ev||entry.row.type==='wallbox')){
    for(const a of items)if(entry.row.ev?a.row.type==='wallbox':a.row.ev){
     a.enabled.checked=false;a.sync()
    }
   }
   filter()
  })
  dialog.addEventListener('click',e=>{
   const action=e.target.closest('button')?.dataset.load
   if(action==='all'||action==='active'){onlyActive=action==='active';filter(true)}
   if(action==='cancel')close()
   if(action==='reset'){if(live.resetLoads())close(true);else error.hidden=false}
   if(action==='apply')apply()
  })
  filter()
  board.append(dialog)
  dialog.showModal()
 },{signal})
}
