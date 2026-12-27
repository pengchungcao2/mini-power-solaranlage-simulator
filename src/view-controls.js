// Native pointer events for a mouse, pen or touch screen. Defer the first
// touch until it is a tap or an intentional drag: a pinch must never place a
// component, alter a route or consume an undo step.
export function gestures(canvas,{begin,move,release,scale,canPan}){
 const contacts=new Map()
 let wait=null,pair=null,active=null,previous=null
 const point=e=>({x:e.clientX,y:e.clientY})
 function shape(){
  const [a,b]=contacts.values()
  return {x:(a.x+b.x)/2,y:(a.y+b.y)/2,d:Math.max(3,Math.hypot(a.x-b.x,a.y-b.y))}
 }
 const start=e=>{
  wait=null
  active=e.pointerId
  begin(e)
 }
 const reset=()=>{
  wait=pair=active=previous=null
  contacts.clear()
  release(false)
 }
 canvas.onpointerdown=e=>{
  if(contacts.has(e.pointerId))return
  canvas.setPointerCapture(e.pointerId)
  contacts.set(e.pointerId,point(e))
  if(contacts.size>1){
   wait=active=null
   release(false)
   pair=shape()
   return
  }
  if(e.pointerType==='touch')wait=e
  else{
   if(e.button===1&&canPan()){e.preventDefault();previous=point(e)}
   else start(e)
  }
 }
 canvas.onpointermove=e=>{
  if(!contacts.has(e.pointerId))return
  const p=point(e)
  contacts.set(e.pointerId,p)
  if(contacts.size>1){
   const q=shape()
   scale(pair.d/q.d,q.x,q.y,q.x-pair.x,q.y-pair.y)
   pair=q
   return
  }
  if(previous){
   scale(1,p.x,p.y,p.x-previous.x,p.y-previous.y)
   previous=p
   return
  }
  if(wait&&Math.hypot(wait.clientX-p.x,wait.clientY-p.y)>4)start(wait)
  if(e.pointerId===active)move(e)
 }
 const end=e=>{
  if(!contacts.delete(e.pointerId))return
  if(e.type==='pointerup'&&wait?.pointerId===e.pointerId)start(wait)
  if(e.pointerId===active)release(e.type==='pointerup')
  previous=wait=active=null
  pair=contacts.size>1?shape():null
 }
 canvas.onpointerup=canvas.onlostpointercapture=canvas.onpointercancel=end
 canvas.oncontextmenu=e=>{if(canPan())e.preventDefault()}
 canvas.onwheel=e=>{
  e.preventDefault()
  const n=e.deltaMode===1?16:e.deltaMode===2?canvas.clientHeight:1
  scale(Math.exp(Math.min(1,Math.max(-1,e.deltaY*.0012*n))),e.clientX,e.clientY,0,0)
 }
 window.addEventListener('blur',reset)
 return reset
}