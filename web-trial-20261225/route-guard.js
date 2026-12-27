if(busy)return
 if(screen==='home'&&!launching&&!explicitPlan&&['resume','readSlot'].includes(k)){
  // An old restart URL may still specify #plan. That is not a property of a save.
  if(location.hash==='#plan')setDisplayOption('quality','auto')
  else if(w?.renderer.diagram&&!switchGraphics(requestedQuality()))notice2D()
 }
 if(!w&&['career','free','demo','resume','readSlot','solarpark'].includes(k))return launchWorld(a)
 if(photo?.actions(k,v)||workshop?.controls(k,v))return
