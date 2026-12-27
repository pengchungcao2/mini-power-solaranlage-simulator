// CPU and plan views have no GPU particle pass. The thin wash and
// deterministic precipitation marks leave terminals and labels readable.
export function drawWeather(c,kind,seconds=0,fall=1){
 if(!['clear','cloudy','rain','snow','hail','fog'].includes(kind))return
 const w=c.canvas.width,h=c.canvas.height
 const snow=kind==='snow'||kind==='hail'
 c.save()
 c.fillStyle=snow?'#daedff32':kind==='clear'?'#ffcd6920':kind==='fog'?'#c3d6e23b':'#42627f3b'
 c.fillRect(0,0,w,h)
 if((snow||kind==='rain')&&fall>0){
  const density=Math.min(440,Math.max(28,w*h/4050)),unit=Math.min(1.6,Math.max(.7,h/440))
  c.strokeStyle=snow?'#ffffffde':'#b9dcf9bb';c.lineCap='round'
  c.lineWidth=unit*(snow?2.45:1.13)
  c.beginPath()
  for(let i=0;i<density*fall;i++){
   const y=((i*.618034+seconds*(snow?.17:.78)*(1+i%4*.19))%1)*h
   const x=(i*.349425*w+y*.17)%w
   c.moveTo(x,y)
   c.lineTo(x+(snow?0:1.4*unit),y+(snow?.27:7.8)*unit)
  }
  c.stroke()
 }
 c.restore()
}
