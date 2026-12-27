import {readings} from './locale-readings.js'
import catalogue from './lab-catalog.json' with {type:'json'}
import extensions from './lab-advanced.json' with {type:'json'}
import lexicon from './lexicon.json' with {type:'json'}
import conclusions from './lab-conclusions.json' with {type:'json'}

export const languages=[
 ['de','Deutsch'],['en','English'],['da','Dansk'],['es','Español'],
 ['fr','Français'],['hu','Magyar'],['it','Italiano'],['nl','Nederlands'],
 ['pl','Polski'],['pt-PT','Português (Portugal)'],['ro','Română'],['uk','Українська']
]
const indexOf=code=>languages.findIndex(([id])=>id===code)
// A few catalogue names contain the same separators used by status lines.
// Protect the complete name even when it appears between two captions.
const products=new Set()
for(const section of [catalogue,extensions]){
 for(const group of Object.values(section))if(Array.isArray(group))for(const item of group){
  if(item.name&&item.brand)products.add(item.name)
 }
}
const compositeNames=[...products].filter(name=>/ [·|/] /.test(name))
const key='mp.solarwerk.language.v1'
const normalize=s=>s.trim().replace(/\s+/gu,' ')
const slot=/\{(\d+)\}/g

// Match literal parts in order. Even a failed match against a long number
// of placeholders takes linear time and cannot trigger regexp backtracking.
function fill({parts,slots,row},text,column,resolve){
 const translation=row[column]
 if(!translation||!text.startsWith(parts[0])||!text.endsWith(parts.at(-1)))return
 let start=parts[0].length
 const values=new Map()
 for(let i=0;i<slots.length;i++){
  const next=parts[i+1],end=i===slots.length-1?text.length-next.length:text.indexOf(next,start+1)
  if(end<=start)return
  const id=slots[i],value=text.slice(start,end)
  // A wildcard must not eat the end of one meter and the start of the next.
  if(value.includes(' · ')&&!row[0].includes(' · '))return
  if(values.has(id)&&values.get(id)!==value)return
  values.set(id,value)
  start=end+next.length
 }
 return translation.replace(slot,(match,id)=>{
  const raw=values.get(id)
  return raw===undefined?match:resolve(raw)||raw
 })
}

export function dictionary(rows){
 const exact=new Map(),templates=new Map(),cache=new Map()
 for(const row of rows){
  if(!row[0])continue
  const source=normalize(row[0]),tokens=source.split(slot)
  if(tokens.length===1){exact.set(source,row);continue}
  const parts=tokens.filter((_,i)=>!(i%2)),slots=tokens.filter((_,i)=>i%2)
  const first=parts[0][0]||''
  if(!templates.has(first))templates.set(first,[])
  templates.get(first).push({parts,slots,row,size:parts.join('').length})
 }
 for(const list of templates.values())list.sort((a,b)=>b.size-a.size)
 let column=0
 function lookup(text,depth=0){
  if(products.has(text))return text
  const direct=exact.get(text)?.[column]
  if(direct)return direct
  if(!/[A-Za-zäöüßÄÖÜ]/.test(text))return
  if(cache.has(text))return cache.get(text)
  // Placeholders can contain another UI label, such as a view or limit.
  // Never feed translated output back in. Numeric readings need no lookup.
  if(depth>4)return
  const nested=part=>lookup(part,depth+1)
  let result
  for(const first of [text[0],'']){
   for(const pattern of templates.get(first)||[]){
    result=fill(pattern,text,column,nested)
    if(result)break
   }
   if(result)break
  }
  // The UI often composes a translated heading, device name and live
  // readings with middle dots. Keep unrecognized parts verbatim.
  if(!result&&/ [·|/] /.test(text)){
   const combined=compositeNames.find(name=>text.includes(name))
   if(combined){
    const first=text.indexOf(combined)
    const prefix=text.slice(0,first),suffix=text.slice(first+combined.length)
    const caption=s=>s.replace(/[^·|/]+/g,raw=>raw.replace(raw.trim(),()=>nested(raw.trim())||raw.trim()))
    result=caption(prefix)+combined+caption(suffix)
   }else result=text.split(/( [·|/] )/).map((s,i)=>i%2?s:nested(s)||s).join('')
  }
  if(!result&&text.endsWith(' ↗')){
   const label=exact.get(text.slice(0,-2))?.[column]
   if(label)result=label+' ↗'
  }
  // Live gauges and clocks continually produce new strings.
  if(!depth&&text.length<=256){
   if(cache.size>=2048)cache.delete(cache.keys().next().value)
   cache.set(text,result)
  }
  return result
 }
 return {
  use(code){column=Math.max(0,indexOf(code));cache.clear()},
  translate(value){
   if(!column||!value)return value
   const source=normalize(value)
   if(!source||/^mini\s*power(?:\s*↗| · (?:R\d+|New Power GmbH))?$/i.test(source))return value
   const translated=lookup(source)
   if(!translated||translated===source)return value
   const begin=value.length-value.trimStart().length
   return value.slice(0,begin)+translated+value.slice(value.trimEnd().length)
  }
 }
}

let active='de',observer,words
const originals=new WeakMap()
const ignore='script,style,textarea,noscript,template,[translate="no"],[contenteditable="true"],.brand'
const attrs=['title','aria-label','aria-valuetext','alt','placeholder','label','data-label']
// Preserve the two lines of the cover even when the localized title uses
// a wider fallback font. Measure only on mount, font load, switch or resize.
let pendingTitle=false
function fitTitle(){
 if(pendingTitle)return
 pendingTitle=true
 requestAnimationFrame(()=>{
  pendingTitle=false
  const heading=document.querySelector('#ui .trial h1.gameTitle')
  if(!heading)return
  heading.style.removeProperty('font-size')
  if(active==='de')return
  const width=innerWidth<=innerHeight?Math.min(innerWidth*.88,550):innerWidth*.48
  const natural=heading.scrollWidth
  if(natural>width)heading.style.fontSize=(parseFloat(getComputedStyle(heading).fontSize)*width/natural*.99)+'px'
 })
}
// Controls comparing a fresh model value to their displayed text must use
// the source. Otherwise an unchanged translated label is rewritten each tick.
export function sourceText(element,attr=''){
 const value=attr?element.getAttribute(attr):element.textContent
 if(active==='de')return value
 const node=attr?element:element.firstChild
 const last=originals.get(node)?.get(attr)
 return last?.output===value?last.source:value
}
export function localizeText(text){
 if(active==='de')return text
 const source=String(text)
 return readings(words.translate(source),source,active)
}
function contextual(source,element){
 if(active==='de')return source
 if(source.trim()==='Hoch'&&['shift:1','nudge:1','dshift:1'].includes(element.dataset?.do)){
  const up=words.translate('Nach oben')
  if(up!=='Nach oben')return source.replace('Hoch',up)
 }
 if(/^\s*Laden\b/.test(source)&&(element.dataset?.solarValue==='batTitle'||element.closest('.sp-store')||
    element.closest('#solar-lab')&&/^Laden (?:· W|\(W\))$/.test(source.trim()))){
  const charge=words.translate('Batterieladung')
  if(charge!=='Batterieladung')return source.replace('Laden',charge)
 }
 return words.translate(source)
}
function apply(node,attr=''){
 if(attr==='data-label'&&!node.classList.contains('lv-picker'))return
 const value=attr?node.getAttribute(attr):node.data
 const history=originals.get(node),last=history?.get(attr)
 if(!value){history?.delete(attr);return}
 const source=last?.output===value?last.source:value
 const output=readings(contextual(source,attr?node:node.parentElement),source,active)
 if(output===source)history?.delete(attr)
 else{
  if(!history)originals.set(node,new Map())
  originals.get(node).set(attr,{source,output})
 }
 if(output===value)return
 if(attr)node.setAttribute(attr,output)
 else{
  // Translating the visible name of an option must not change its ID.
  const parent=node.parentElement
  if(parent?.tagName==='OPTION'&&!parent.hasAttribute('value'))parent.setAttribute('value',parent.value)
  node.data=output
 }
}
function visit(node){
 if(node.nodeType===3){apply(node);return}
 if(node.nodeType!==1||node.matches(ignore))return
 if(node.classList.contains('gameTitle'))fitTitle()
 if(node.hasAttributes())for(const attr of attrs)if(node.hasAttribute(attr))apply(node,attr)
 for(let child=node.firstChild;child;child=child.nextSibling)visit(child)
}
export function localizeFragment(node){
 if(node&&active!=='de')visit(node)
}
function update(records){
 // Only new subtrees and explicitly changed text/attributes are visited.
 // Drop our synchronous output records before yielding to the next frame.
 for(const r of records){
  if(!r.target.isConnected)continue
  if(r.type==='childList'){
   if(!r.addedNodes.length||r.target.closest(ignore))continue
   for(const node of r.addedNodes)if(node.isConnected)visit(node)
  }else if(r.type==='characterData'){
   if(!r.target.parentElement?.closest(ignore))apply(r.target)
  }else if(!r.target.closest(ignore))apply(r.target,r.attributeName)
 }
 observer.takeRecords()
}
export function languagePicker(){
 return '<label class="mp-language" data-code="'+active.slice(0,2).toUpperCase()+'">'+
  '<select data-mp-language aria-label="Sprache" title="Sprache">'+languages.map(([id,name])=>
   '<option translate="no" lang="'+id+'" value="'+id+'"'+(active===id?' selected':'')+'>'+name+'</option>').join('')+
  '</select></label>'
}
export function setLanguage(code,remember=true){
 if(indexOf(code)<0)return false
 if(remember)try{localStorage.setItem(key,code)}catch{}
 const changed=active!==code
 if(changed){
  active=code
  words??=dictionary([...lexicon,...conclusions])
  words.use(code)
  observer??=new MutationObserver(update)
  observer.disconnect()
  visit(document.body)
  const title=document.querySelector('head title')
  if(title)visit(title)
  if(code!=='de')observer.observe(document.body,{subtree:true,childList:true,characterData:true,attributeFilter:attrs})
 }
 document.documentElement.lang=code
 for(const input of document.querySelectorAll('[data-mp-language]')){
  input.value=code
  input.parentElement.dataset.code=code.slice(0,2).toUpperCase()
 }
 if(changed)window.dispatchEvent(new Event('mp-language-change'))
 return true
}
export function installLanguages(){
 let stored
 try{stored=localStorage.getItem(key)}catch{}
 setLanguage(indexOf(stored)<0?'de':stored,false)
 window.addEventListener('resize',fitTitle)
 document.fonts?.ready.then(fitTitle)
 document.fonts?.addEventListener('loadingdone',fitTitle)
 document.addEventListener('change',event=>{
  if(event.target.matches?.('[data-mp-language]'))setLanguage(event.target.value)
 },true)
}
