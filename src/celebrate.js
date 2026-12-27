// Gold and mint fireworks, limited to a single disposable layer.
const active=new WeakMap()
export function celebrate(root=document.body,wp=0){
 active.get(root)?.()
 const layer=document.createElement('div')
 layer.dataset.celebration=''
 layer.setAttribute('role','status')
 layer.style.cssText='position:fixed;inset:0;pointer-events:none;overflow:hidden;z-index:7;display:grid;place-items:start center;padding-top:clamp(72px,14dvh,155px)'
 const title=document.createElement('strong')
 title.textContent='Deine Anlage läuft!'
 title.style.cssText='color:#072c37;background:linear-gradient(112deg,#ffd068,#ffe9a8 62%,#ffb541);border:2px solid #fff4bf;border-radius:21px;box-shadow:0 14px 44px #05131e88,0 0 52px #ffc34280,inset 0 -5px 0 #92541240;padding:12px 25px 20px;font:italic 700 clamp(25px,7vw,68px)/1 Barlow,Arial,sans-serif;position:relative;z-index:1;white-space:nowrap;text-transform:uppercase;text-align:center'
 const subtitle=document.createElement('span')
 subtitle.style.cssText='display:block;font:800 clamp(12px,2.4vw,20px)/1.1 Manrope,Arial,sans-serif;letter-spacing:.11em;margin:4px 0 10px'
 subtitle.textContent='★  '+Number(wp).toLocaleString('de-DE')+' Wp  ★'
 title.prepend(subtitle)
 layer.append(title)
 root.append(layer)
 const reduce=matchMedia('(prefers-reduced-motion: reduce)').matches||!title.animate
 if(!reduce){
  title.animate([{opacity:0,transform:'translateY(40px) rotate(8deg) scale(.36)'},{offset:.11,opacity:1,transform:'rotate(-5deg) scale(1.12)'},{offset:.2,transform:'rotate(-2deg) scale(1)'},{offset:.83,opacity:1,transform:'rotate(-2deg) scale(1)'},{opacity:0,transform:'translateY(-44px) scale(.9)'}],{duration:2980,easing:'ease-out',fill:'both'})
  const colors=['#ffbe39','#fef3ad','#76ffda','#f37e50','#c1efff']
  const dist=Math.min(innerWidth*.29,200)
  for(const side of [-1,1])for(let n=0;n<45;n++){
   const piece=document.createElement('i'),angle=Math.PI*(n/14+.11),speed=.55+.65*Math.random()
   const x=(side*.26+Math.cos(angle))*dist*speed,y=(Math.sin(angle)-.62)*dist*.65*speed
   piece.setAttribute('aria-hidden','true')
   piece.style.cssText='position:absolute;left:calc(50% + '+side*dist*.76+'px);top:calc(clamp(72px,16dvh,165px) + 32px);width:6px;height:'+(n%3?12:6)+'px;border-radius:'+(n%3?1:6)+'px;background:'+colors[n%colors.length]
   layer.append(piece)
   const frames=Array.from({length:13},(_,k)=>{
    const t=k/12
    return {transform:'translate('+x*t*(1.72-.72*t)+'px,'+(y*t*1.9+275*t*t)+'px) rotate('+side*(n*29+630*t)+'deg) scaleX('+Math.cos(n+t*10)+')',opacity:Math.min(1,4*(1-t))}
   })
   piece.animate(frames,{duration:1540+Math.random()*580,delay:side>0?155:45,fill:'both'})
  }
  for(const [x,y,delay,tint] of [[19,41,160,'#85ffdc'],[81,35,440,'#ffd265'],[67,49,1140,'#a1ffef'],[27,30,1490,'#ffb951']]){
   for(let j=0;j<20;j++){
    const spark=document.createElement('i'),angle=j*18,dist=Math.min(innerWidth*.2,124)*(1+j%2*.25)
    spark.style.cssText='position:absolute;width:3px;height:26px;border-radius:4px;left:'+x+'%;top:'+y+'%;background:'+tint+';box-shadow:0 0 11px '+tint
    layer.append(spark)
    spark.animate([{opacity:0,transform:'rotate('+angle+'deg) scaleY(.2)'},{opacity:1,offset:.12},{opacity:0,transform:'rotate('+angle+'deg) translateY('+dist+'px) scaleY(1.8)'}],{delay,duration:1080,easing:'ease-out',fill:'both'})
   }
  }
 }
 const clear=()=>{clearTimeout(timer);layer.remove();active.delete(root)}
 const timer=setTimeout(clear,reduce?2100:3000)
 active.set(root,clear)
 return clear
}
