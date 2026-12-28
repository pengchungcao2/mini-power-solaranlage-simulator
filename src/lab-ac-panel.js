import {acDeviceName,acFileText} from './lab-ac.js'

export const acButton='<button type="button" class="lv-ac-open" data-ac="open" aria-haspopup="dialog">'+
 '<span>AC</span><b></b><svg viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="1.8" aria-hidden="true">'+
 '<path d="M2 6h4m4 0h8M2 14h8m4 0h4M6 4h4v4H6zM10 12h4v4h-4z"/></svg></button>'

function save(doc){
 const url=URL.createObjectURL(new Blob(['\uFEFF',acFileText(doc)],{type:'text/plain;charset=utf-8'}))
 const link=document.createElement('a')
 link.download='SPIELSIMULATION-Mini-Power-'+'ABC'[doc.i]+'-'+doc.watts+'W-'+(doc.signed?'NPC':'Entwurf')+'.txt'
 link.href=url;link.click()
 setTimeout(()=>URL.revokeObjectURL(url),30000)
}

export function wireAC(board,live,paint,notify,signal){
 const buttons=[...board.querySelectorAll('.lv-ac-open')]
 const ac=live.ac
 const sync=i=>{
  const b=buttons[i]
  if(!b)return
  const {acWatts:w,acMax:max}=live.lanes[i]
  b.disabled=!max
  b.dataset.wide=w>=10000
  b.dataset.signed=!!ac.current(i)
  b.querySelector('b').textContent=max?w+' W':'–'
  b.title='Anlage '+'ABC'[i]+' · AC-Grenze '+w+' W ändern'+(ac.current(i)?' · Im Spiel unterschrieben':'')
  b.setAttribute('aria-label',b.title)
 }
 buttons.forEach((b,i)=>{
  sync(i)
  b.addEventListener('click',()=>open(i),{signal})
 })
 function open(i){
  const lane=live.lanes[i],{acWatts,acMax:max,run}=lane
  const name='Anlage '+'ABC'[i],v=run.rig
  const resume=live.playing
  if(resume){live.toggle();paint()}
  const dialog=document.createElement('dialog')
  dialog.className='lv-ac'
  dialog.setAttribute('aria-labelledby','lv-ac-title')
  const presets=[...new Set([400,800,max].filter(w=>w<=max))]
  dialog.innerHTML='<h2 id="lv-ac-title">'+name+' · AC-Grenze</h2><p data-ac-device></p>'+
   '<div data-ac-inputs><label>Leistung<input data-ac="watts" type="number" inputmode="numeric" min="1" max="'+max+'" step="1" required value="'+acWatts+'">W</label>'+
   '<input aria-label="AC-Grenze in Watt" data-ac="slider" type="range" min="1" max="'+max+'" value="'+acWatts+'">'+
   '<div class="lv-ac-actions">'+presets.map(w=>'<button type="button" data-watts="'+w+'">'+(w===max?'Max. ':'')+w+' W</button>').join('')+'</div></div>'+
   '<p class="lv-ac-note" role="status"></p>'+
   '<div class="lv-ac-doc" hidden><b></b><pre></pre><button type="button" data-ac="save">Simulationsdatei speichern</button></div>'+
   '<div class="lv-ac-actions"><button type="button" data-ac="cancel">Abbrechen</button>'+
   '<button type="button" data-ac="back" hidden>Ändern</button>'+
   '<button type="button" class="l-primary" data-ac="apply"></button></div>'
  board.append(dialog)
  const get=q=>dialog.querySelector(q)
  const field=get('[data-ac=watts]'),slider=get('[data-ac=slider]'),note=get('.lv-ac-note')
  const paper=get('.lv-ac-doc'),apply=get('[data-ac=apply]'),back=get('[data-ac=back]')
  const inputs=get('[data-ac-inputs]'),shortcuts=[...dialog.querySelectorAll('[data-watts]')]
  let doc=ac.current(i)
  const pvLimit=v.acPvLimit??v.i?.acOut
  get('[data-ac-device]').textContent=acDeviceName(v)+' · max. '+max+' W im Spiel'+
   (v.acStorage==='sbmaxac'&&max>800?' · > 800 W · Eigener Stromkreis im Test':'')+
   (v.route==='ac'&&max>pvLimit?' · PV-Wechselrichter bis '+pvLimit+' W':'')
  function show(){
   const w=field.valueAsNumber,ok=field.validity.valid
   const review=doc&&doc===ac.current(i)
   if(ok)slider.value=w
   for(const b of shortcuts)b.setAttribute('aria-pressed',String(+b.dataset.watts===w))
   inputs.hidden=!!doc
   paper.hidden=back.hidden=!doc
   if(doc){
    paper.querySelector('b').textContent=doc.heading
    paper.querySelector('pre').textContent=acFileText(doc).slice(doc.heading.length).trim()
   }
   note.textContent=!ok?'Bitte eine ganze Zahl von 1 bis '+max+' W eingeben.':
    doc?.signed?'Im Spiel freigegeben. Bei einem Geräte- oder Akkuwechsel erlischt die Freigabe.':
    w>800?'Über 800 W muss im Spiel die Elektrikerin unterschreiben. Kläre bei echten Anlagen die fachgerechte Installation und Anmeldung vorab mit Elektrofachbetrieb und Netzbetreiber.':''
   note.hidden=!note.textContent
   apply.disabled=!ok
   apply.dataset.step=review?'review':doc&&!doc.signed?'sign':!doc&&w>800?'request':'apply'
   apply.textContent=review?'Schließen':doc&&!doc.signed?'Mila (NPC) unterschreiben lassen':
    !doc&&w>800?'Spieldokument erstellen':'Übernehmen'
  }
  function close(){
   ac.cancel(i)
   dialog.close()
   dialog.remove()
   if(resume&&!live.playing&&!live.ended)live.toggle()
   paint()
  }
  function stale(){
   close()
   notify('Die Konfiguration hat sich geändert. Bitte öffne die AC-Grenze erneut.')
  }
  dialog.addEventListener('cancel',e=>{e.preventDefault();close()})
  dialog.addEventListener('input',e=>{
   if(e.target===slider)field.value=slider.value
   show()
  })
  dialog.addEventListener('click',e=>{
   const b=e.target.closest('button')
   if(!b||b.disabled)return
   if(b.dataset.watts){field.value=b.dataset.watts;show();return}
   switch(b.dataset.ac){
    case 'cancel':close();return
    case 'save':if(doc)save(doc);return
    case 'back':ac.cancel(i);doc=null;show();field.focus();return
    case 'apply':break
    default:return
   }
   const w=field.valueAsNumber
   if(doc&&doc===ac.current(i)){close();return}
   if(!field.validity.valid)return
   if(!doc&&w>800)doc=ac.request(i,w)
   else if(doc&&!doc.signed)doc=ac.sign(doc)
   else{
    if(!ac.apply(i,w,doc))return stale()
    sync(i);close()
    notify('ABC'[i]+' · '+w+' W AC · neu berechnet')
    return
   }
   if(!doc)return stale()
   show()
   back.focus({preventScroll:true})
   dialog.scrollTop=0
  })
  show()
  dialog.showModal()
 }
 return sync
}
