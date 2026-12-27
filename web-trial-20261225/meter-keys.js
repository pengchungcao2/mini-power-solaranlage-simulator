if(screen==='play'&&key==='KeyZ'&&!e.repeat&&!g.receipt&&['layout','place','device','order'].includes(g.phase)){
  e.preventDefault();route('meter:switch');return
 }
 if(screen==='play'&&g.phase==='meter'){
  const action=key==='Backspace'?'back':key==='KeyE'?'next':['Digit1','Numpad1'].includes(key)?'1':['Digit2','Numpad2'].includes(key)?'2':null
  if(action){e.preventDefault();if(!e.repeat)route('meter:'+action)}
  return
 }
