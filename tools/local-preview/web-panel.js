import {fields,groups,presets,apply,tune,weatherNames} from './web-render.js'
import {id} from './web-storage.js'
import './web-panel.css'

export function mountPanel(clearMotion){
 const dialog=document.createElement('dialog')
 const events=new AbortController()
 const on=(target,key,fn,capture=false)=>target.addEventListener(key,fn,{capture,signal:events.signal})
 dialog.id='mp-preview'
 dialog.setAttribute('aria-label','实时调节面板')
 dialog.lang='zh-CN'
 dialog.translate=false
 dialog.innerHTML='<div class="mp-p-top"><strong>实时调节</strong><span id="mp-preview-state">B · 工作版</span>'+
  '<button type="button" id="mp-preview-side" title="换到另一侧">换边</button>'+
  '<button type="button" id="mp-preview-close" aria-label="关闭面板" title="关闭 · Esc">×</button></div>'+
  '<select id="mp-preview-group" aria-label="调节分类">'+groups.map((text,i)=>'<option value="'+i+'">'+text+'</option>').join('')+
  '<option value="all">全部参数</option></select><div id="mp-preview-fields"></div>'+
  '<small>私人预览 · 仅改表现，关闭后保留本次调整</small>'
 const pick=selector=>dialog.querySelector(selector)
 const close=pick('#mp-preview-close'),group=pick('#mp-preview-group'),holder=pick('#mp-preview-fields')
 const stage=pick('#mp-preview-state')
 let previous,inside,frame
 function describe(){
  if(!inside)return
  const weather=inside.querySelector('input[name=wxMode]')
  weather.closest('label').querySelector('output').textContent=weatherNames[tune.wxMode]
  weather.setAttribute('aria-valuetext',weatherNames[tune.wxMode])
 }
 function paint(values){
  apply(values)
  document.documentElement.toggleAttribute('data-mp-font',values.uiText!==100)
  document.documentElement.toggleAttribute('data-mp-curve',values.corners!==0)
  queueMicrotask(describe)
 }
 const controller=window.VisualDirector.mount(holder,{id,fields,presets,storage:true,apply:paint,
  onCompare:isA=>{stage.textContent=isA?'A · 对照':'B · 工作版';stage.classList.toggle('mp-a',isA)}})
 inside=holder.firstElementChild.shadowRoot
 const style=document.createElement('style')
 style.textContent=[
  ':host{display:flex;flex-direction:column;min-height:0;flex:1;overflow:hidden;color-scheme:light}',
  '.choices{margin:0;padding:4px}.choices select{font-size:13px;border:1px solid #ccdbd6;color:#21423d;background:white}',
  'fieldset{flex:1 1 0;overflow:auto;overscroll-behavior:contain;margin:4px 0;padding:0 10px 0 5px;scrollbar-color:#94b4ac transparent;scrollbar-width:thin}',
  '.setting{padding:9px 0}.setting+.setting{border-top:1px solid #dfeae5}.setting[hidden]{display:none}',
  'input[type=range]{height:24px;touch-action:pan-y}.caption output{font-size:13px}.caption{font-size:14px}',
  '.sep,.minor{padding:7px 4px 0;margin:0}.minor{padding-top:2px}.minor button{font-size:13px;white-space:nowrap;min-height:32px}',
  '.status{margin:3px 4px;color:#3b625b}.status.error{color:#982b18}',
  '@media(max-height:600px){.status{margin-top:0}.choices{display:none}.minor,.sep{padding-top:3px}.minor button,.row button{min-height:29px;padding-block:4px}.setting{padding:4px 0}}'
 ].join('')
 inside.append(style)
 const rows=[...inside.querySelectorAll('label.setting')],box=inside.querySelector('fieldset')
 const mark=()=>{
  rows.forEach((row,i)=>{row.hidden=group.value!=='all'&&fields[i].group!==+group.value})
  box.scrollTop=0
 }
 mark()
 on(group,'change',mark)
 const locate=()=>{
  const front=[...document.querySelectorAll('dialog:modal')].at(-1)??document.body
  if(dialog.parentElement===front)return
  const open=dialog.open
  front.append(dialog)
  if(open)close.focus({preventScroll:true})
 }
 locate()
 const observer=new MutationObserver(()=>{
  if(!frame)frame=requestAnimationFrame(()=>{frame=0;locate()})
 })
 observer.observe(document.body,{childList:true,subtree:true,attributes:true,attributeFilter:['open']})
 function show(open){
  if(open===dialog.open)return
  if(open){
   previous=document.activeElement
   clearMotion()
   locate()
   dialog.show()
   close.focus({preventScroll:true})
  }else{
   dialog.close()
  }
  if(!open&&previous?.isConnected&&previous!==document.body)previous.focus({preventScroll:true})
 }
 on(close,'click',()=>show(false))
 on(pick('#mp-preview-side'),'click',()=>dialog.classList.toggle('mp-other'))
 on(window,'keydown',event=>{
  const hotkey=event.key==='F12'||event.altKey&&event.shiftKey&&event.code==='KeyP'
  if(hotkey||dialog.open&&event.key==='Escape'){
   event.preventDefault();event.stopImmediatePropagation()
   if(!event.repeat)show(!dialog.open)
  }
 },true)
 on(dialog,'keydown',e=>{
  if(e.key!=='Tab')return
  const first=pick('#mp-preview-side')
  const last=[...inside.querySelectorAll('button:not(:disabled)')].at(-1)
  if(e.shiftKey&&e.target===first){e.preventDefault();last.focus()}
  if(!e.shiftKey&&inside.activeElement===last){e.preventDefault();first.focus()}
 })
 for(const event of ['keydown','keyup','pointerdown','pointermove','pointerup','click','dblclick','input','change','wheel','touchstart','touchend']){
  on(dialog,event,e=>e.stopPropagation())
 }
 on(window,'pagehide',e=>{
  if(e.persisted)return
  events.abort();observer.disconnect();cancelAnimationFrame(frame)
  controller.destroy();dialog.remove()
 })
}
