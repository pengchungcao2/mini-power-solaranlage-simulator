if(screen==='home'){
  const items=[...ui.querySelectorAll('.gameMenu button')],i=items.indexOf(document.activeElement)
  if(['ArrowDown','ArrowUp'].includes(key)){
   e.preventDefault()
   items[i<0?(key==='ArrowDown'?0:items.length-1):(i+items.length+(key==='ArrowDown'?1:-1))%items.length]?.focus()
  } else if((key==='Enter'||key==='NumpadEnter')&&!e.repeat){
   e.preventDefault();items[Math.max(i,0)]?.click()
 } else if(key==='KeyB'&&!e.repeat){route('shop')}
  else if(/^(Digit|Numpad)[123]$/.test(key)&&!e.repeat){
   e.preventDefault()
   chooseGraphics(key.endsWith('2')?'plan':key.endsWith('1')?'eco':'auto')
  }
  return
 }
 if(screen==='career'){
  const jobs=[...ui.querySelectorAll('.jobs button:not(:disabled)')],i=jobs.indexOf(document.activeElement)
  if(['ArrowDown','ArrowUp'].includes(key)&&jobs.length){
   e.preventDefault()
   jobs[i<0?(key==='ArrowDown'?0:jobs.length-1):(i+(key==='ArrowDown'?1:-1)+jobs.length)%jobs.length].focus()
  }
  if(['Enter','NumpadEnter'].includes(key)&&e.target.tagName!=='BUTTON'&&!e.repeat){
   e.preventDefault();jobs.at(-1)?.click()
  }
  return
 }
 if(screen==='plan'&&['Enter','NumpadEnter'].includes(key)&&e.target.tagName!=='BUTTON'&&!e.repeat){
  e.preventDefault();ui.querySelector('.studio button.main:not(:disabled)')?.click();return
 }
