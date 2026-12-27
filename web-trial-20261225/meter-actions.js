if(k==='meter'){
  if(menuPage||hold)return
  if(v==='switch'){
   if(screen!=='play')return
   openMeterChoice(g,()=>{
    const scroll=ui.querySelector('.dock')?.scrollTop||0
    render();checkpoint()
    const dock=ui.querySelector('.dock')
    if(dock)dock.scrollTop=scroll
    ui.querySelector('.meterChoice')?.focus({preventScroll:true})
   })
   return
  }
  if(g.phase!=='meter'||!g.receipt||g.gridApprovedFor!==g.dev)return
  let step=g.smartPage||0
  g.wrongReading=false
  if(v==='back'&&step>0)step--
  else if(step<3&&v==='next'||step===3&&v==='1')step++
  else if(step===3&&v==='2')g.wrongReading=true
  else return
  g.smartPage=step
  if(step===4){sound('lock');phase('check',true);tell('Richtig · 120 W Netzbezug',true)}
  else{render();checkpoint()}
  return
 }
