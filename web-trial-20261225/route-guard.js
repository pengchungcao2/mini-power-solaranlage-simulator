if(busy)return
 if(pendingRead){
  if(pendingRead.action===a&&pendingRead.current())return
  cancelRead()
 }
 if(screen==='home'&&!launching&&!explicitPlan&&['resume','readSlot'].includes(k)){
  // An old restart URL may still specify #plan. That is not a property of a save.
  if(location.hash==='#plan')setDisplayOption('quality','auto')
  else if(w?.renderer.diagram&&!switchGraphics(requestedQuality()))notice2D()
 }
 if(!w&&['career','free','demo','resume','readSlot','solarpark'].includes(k))return launchWorld(a)
 if(w&&k==='readDispatch'&&g.phase==='dispatch'&&g.receipt&&!w.renderer.hasShipment(g))
  return switchShipment(a,null,g)
 if(w&&!launching&&(k==='resume'||k==='readSlot'&&menuPage==='loadSlot'&&selectedSlot===+v)){
  const index=k==='readSlot'?+v:0,mode=index?saveTab:v
  const next=index?slotList[index-1]?.game:data.ongoing[mode]
  if(next?.phase==='delivery'&&next.receipt&&playable(next,mode)&&!w.renderer.hasShipment(next))
   return switchShipment(a,mode,next,index)
 }
 if(photo?.actions(k,v)||workshop?.controls(k,v))return
