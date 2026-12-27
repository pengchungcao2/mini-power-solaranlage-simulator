import {Vector3,Box3,MathUtils} from 'three'
import {dimensions} from './parcel.js'
import {solarVector} from './energy.js'
const V=(...v)=>new Vector3(...v), y=V(0,1,0)
const {min,max,tan}=Math
const clock=m=>[Math.floor(m/60),m%60].map(n=>String(n).padStart(2,'0')).join(':')

// Fit measured corners, including new buildings. Work in camera coordinates:
// an off-axis frustum preserves vertical lines in the street-level photograph.
export function viewfinder(g,r,slot,camera,width,height){
 const p=g.plan,park=p.id==='park',wx=r.wx
 let view=g.shot||'street'
 if(park&&view==='street')view='array'
 const pts=[]
 function corners(x,z,low,top,rx,rz){
  for(const s of [-1,1])for(const t of [-1,1])for(const h of [low,top])pts.push(V(x+s*rx,h,z+t*rz))
 }
 if(view!=='array'&&!park){
  const peak=wx.flat?wx.flatY+.32:wx.peak+.16
  corners(0,-wx.extent/2,0,wx.dh,wx.w/2+.11,wx.extent/2+.49)
  corners(0,-wx.extent/2,peak,peak,wx.w/2,wx.flat?wx.extent/2:.04)
  if(p.id==='balcony')corners(0,1,0,wx.deckY+1.24,max(4.62,p.width+.18)*.5+.11,1.3)
 }
 for(let i=0;i<p.count;i++){
  const f=slot(i,p.layout[i].model)
  for(const a of [-1,1])for(const b of [-1,1])pts.push(f.at(a*f.w*.5,b*f.h*.5))
 }
 if(view==='plot'&&park&&g.rows>1){
  const ref=pts.slice()
  for(let j=1;j<g.rows;j++){
   const shift=V([0,-1,1][j%3]*max(9.9,p.width+.64),0,-Math.floor(j/3)*(p.depth+.7))
   for(const c of ref)pts.push(c.clone().add(shift))
  }
 }
 for(const item of p.scenery||[]){
  if(view!=='plot'&&!(view==='street'&&item.kind==='chimney'))continue
  const {u,v,t}=dimensions(item)
  corners(item.x,item.z,item.y,item.y+t,u/2,v/2)
 }
 const centre=new Box3().setFromPoints(pts).getCenter(V())
 const pad=height<475?53:76
 const tv=tan(MathUtils.degToRad(camera.fov*.5))
 const limX=tv*width/height*(width<600?.905:.848),limY=tv*max(.38,1-2*pad/height)*.935
 const facing=view==='array'?V(.235,r.pitch?.53:r.roof||park||p.id==='garden'?.94:.225,1):
  view==='plot'?V(.38,1.17,1):V(.415,0,1)
 facing.normalize()
 const right=y.clone().cross(facing).normalize(),up=facing.clone().cross(right)
 let dist=1.5
 if(view==='street')centre.y=1.67
 const projected=pts.map(c=>{const q=c.clone().sub(centre);return {x:q.dot(right),y:q.dot(up),z:q.dot(facing)}})
 for(const q of projected)dist=max(dist,q.z+Math.abs(q.x)/limX)
 // A stepped bisection balances the real silhouette, avoiding the excess
 // foreground typical of a sphere or axis-aligned diagonal fit.
 function edges(d){
  let l=Infinity,b=Infinity,r=-Infinity,t=-Infinity
  for(const q of projected){
   const inv=1/max(.001,d-q.z),vx=q.x*inv,vy=q.y*inv
   l=min(l,vx);r=max(r,vx);b=min(b,vy);t=max(t,vy)
  }
  return {l,r,b,t}
 }
 let low=dist,high=dist
 for(let i=0;i<20;i++){const e=edges(high);if(e.t-e.b<=limY*2)break;high*=1.32}
 for(let i=0;i<13;i++){
  const d=(low+high)*.5,e=edges(d)
  if(e.t-e.b<=limY*2)high=d;else low=d
 }
 dist=high
 const {l,b,t,r:rightEdge}=edges(dist)
 const pos=centre.clone().addScaledVector(facing,dist)
 return [pos,centre,-(rightEdge+l)*.25*height/(width*tv),-(t+b)*.25/tv]
}
export const photoSun=g=>solarVector(g.plan.city,g.photoMonth??8,g.photoMinute??925)
export function makePhoto({w,B,ico,phase,current,tell,months}){
 function card(){
  const g=current(),park=g.plan.id==='park'
  const views=[...park?[]:[['street','Haus']],['array','Anlage'],['plot','Grundstück']]
  const options=months.map((s,i)=>'<option value="'+i+'"'+(g.photoMonth===i?' selected':'')+'>'+s.slice(0,3)+'</option>').join('')
  return '<section class="viewbar">'+ico('leavePhoto','ArrowLeft','Zurück')+
   '<div class="vchoices">'+views.map(([key,title])=>B('shot:'+key,title,'',key===g.shot?'sel':'')).join('')+'</div>'+
   ico('savePhoto','Download','Bild als PNG speichern')+'</section>'+
   '<section class="viewtime"><select aria-label="Monat" id="photoMonth">'+options+'</select><input id="photoMinute" aria-label="Uhrzeit" type="range" min="0" max="1435" step="5" value="'+g.photoMinute+'"><output id="photoClock">'+clock(g.photoMinute)+'</output></section>'
 }
 function change(el){
  if(el.id!=='photoMinute'&&el.id!=='photoMonth')return
  const g=current()
  g[el.id]=Number(el.value);document.getElementById('photoClock').textContent=clock(g.photoMinute)
  w.expose()
 }
 function actions(k,v){
  const g=current()
  if(k==='photo'){
   g.photoReturn=g.phase
   g.shot=g.plan.id==='park'?'array':'street'
   g.photoMinute??=925;g.photoMonth??=8
   phase('photo',true);return true
  }
  if(g.phase!=='photo')return false
  if(k==='shot'){g.shot=v;phase('photo',true)}
  else if(k==='leavePhoto'){
   const ph=g.photoReturn||'layout';delete g.photoReturn
   phase(ph,true)
  }
  else if(k==='savePhoto'){
   const name='Solarwerk-'+g.plan.id+'-'+g.shot+'-'+months[g.photoMonth]+'-'+clock(g.photoMinute).replace(':','')+'.png'
   w.capture().then(blob=>{
    if(!blob)throw Error('PNG')
    const a=document.createElement('a');a.download=name;a.href=URL.createObjectURL(blob)
    document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),60000)
   }).catch(()=>tell('Bild konnte nicht gespeichert werden.'))
  }
  return true
 }
 return {card,actions,change}
}
