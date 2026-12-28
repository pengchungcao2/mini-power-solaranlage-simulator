let explicitPlan=!!window.trialPlanRecovery,launching=false
function graphicsMode(){
 if(w?.renderer.diagram)return 'plan'
 return requestedQuality()
}
function graphicsPreference(mode){
 const url=new URL(location.href)
 url.hash=mode==='eco'||mode==='plan'?mode:''
 if(url.href!==location.href){
  try{history.replaceState(history.state,'',url.href)}catch{location.hash=url.hash}
 }
}
function chooseGraphics(mode){
 if(busy||window.trialHalted)return
 const ok=setDisplayOption('quality',mode)
 const field=$('trial-graphics')
 if(field)field.value=graphicsMode()
 if(ok)tell(mode==='plan'?'2D-Planansicht aktiv':'Grafikqualität · '+displayOptions()[0].options.find(o=>o.value===mode).label,true)
}
function landing(){
 const graphics='<select id="trial-graphics" aria-label="Grafikmodus" title="Grafikmodus">'+
  displayOptions()[0].options.map(({value,label})=>'<option value="'+value+'"'+(graphicsMode()===value?' selected':'')+'>Grafik · '+label+'</option>').join('')+'</select>'
 const label=title=>'<b>'+title+'</b>'
 return '<div class="mp-onair"><label class="mp-graphics">'+I('Settings2')+graphics+'</label>'+languagePicker()+radio('game')+settingsButton()+'</div><section class="landing trial">'+
  '<div class="brand"><i><b></b><b></b><b></b></i>MINI POWER</div>'+
  '<h1 class="gameTitle">Solaranlage<br><em>Simulator <span>2027</span></em></h1><div class="gameMenu">'+
  B('free',label('Freies Spiel')+I('ArrowRight'),'SunMedium','start')+
  B('career',label('Herausforderung'),'Trophy','start alt')+
  B('labor',label('Freier Test'),'ChartNoAxesColumn','start alt')+
  saveMenu('Copy')+B('shop','Münzen einlösen'+money(profile.wallet),'Store','start alt shopEntry')+'</div>'+
  '<div class="mp-home-links">'+supplierLinks+'<button type="button" class="mp-about" data-settings-info>Impressum &amp; Datenschutz</button></div></section>'
}
