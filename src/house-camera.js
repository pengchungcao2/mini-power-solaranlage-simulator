import {Vector3,MathUtils} from 'three'

// On software WebGL the live scene has a low pixel budget. Keep it during
// movement, then resample the stationary editor once. Set the backing size
// in the render pass itself so a cleared canvas never reaches the screen.
export function housePreviewResolution(renderer,request){
 let normal=null,timer=null,still=false
 function reset(){
  clearTimeout(timer);timer=null;still=false
  if(normal!=null){renderer.setPixelRatio(normal);normal=null}
 }
 function motion(){
  clearTimeout(timer);timer=null;still=false
 }
 function prepare(width,height,dragging){
  if(renderer.diagram||renderer.fixedResolution||!renderer.pixelBudget||!width||!height)return
  if(dragging){reset();return}
  if(!still){
   if(normal!=null)reset()
   if(timer==null)timer=setTimeout(()=>{timer=null;still=true;request()},210)
   return
  }
  if(normal!=null)return
  const ratio=renderer.getPixelRatio()
  // Keep the manual saving mode's still frame within twice its moving budget.
  const budget=renderer.saving?renderer.pixelBudget*2:1760000
  const target=Math.min(1.6,Math.sqrt(budget/(width*height)))
  if(target<=ratio*1.04)return
  normal=ratio;renderer.setPixelRatio(target)
 }
 return {motion,prepare,reset}
}

// Project the actual eaves, ridge and balcony into the free rectangle beside
// the editor. On a portrait screen it is often above the controls instead.
export function houseView(wx,inside,viewport,camera,deck=0){
 const v=(x,y,z)=>new Vector3(x,y,z),edges=[]
 const [x0,y0,x1,y1]=viewport||[.04,.1,.96,.92]
 let center,direction
 if(inside){
  center=inside.center
  direction=inside.eye.clone().sub(center).normalize()
  for(const a of [-1,1])for(const b of [-1,1])for(const y of [-.72,wx.floorRise-.72])
   edges.push(v(a*inside.span/2,y,b*inside.run/2).add(center))
 }else{
  center=v(0,wx.peak*.45,-wx.extent*.47)
  direction=v(.54,wx.flat?.58:.36,1).normalize()
  for(const side of [-1,1]){
   for(const z of [.6,-wx.extent-.6]){
    edges.push(v(side*wx.w/2,wx.flat?wx.peak:wx.dh,z))
    edges.push(v(side*wx.bw/2,0,z))
   }
   edges.push(v(side*wx.w/2,wx.peak,-wx.extent/2))
   if(deck)edges.push(v(side*wx.bw*.35,wx.deckY,deck))
  }
 }
 const right=v(0,1,0).cross(direction).normalize()
 const up=direction.clone().cross(right).normalize()
 const tangent=Math.tan(MathUtils.degToRad(camera.fov)*.5)
 const horizontal=tangent*Math.max(.09,x1-x0)*camera.aspect,vertical=tangent*Math.max(.09,y1-y0)
 let reach=1
 for(const point of edges){
  const delta=point.sub(center)
  reach=Math.max(reach,delta.dot(direction)+1.08*Math.max(
   Math.abs(delta.dot(right))/horizontal,Math.abs(delta.dot(up))/vertical))
 }
 return {eye:center.clone().addScaledVector(direction,reach),center,x:(x0+x1-1)/2,y:(1-y0-y1)/2}
}
