// Coordinates are in metres, origin at the centre of the selected working face.
// u = right, v = up the slope / towards the back of a horizontal site.
import {mod} from './rules.js'
import {apartmentFieldWidth} from './house-types.js'
import {blockingProp,props,firstConflict} from './parcel.js'
export const rotatable=p=>['garden','park','flat'].includes(p.id)
export const pinned=p=>['fence','balcony'].includes(p.id)
export const gap=p=>p.id==='pitch'?.022:p.id==='fence'||p.id==='balcony'&&p.model==='flex'?.04:p.id==='balcony'&&p.tilt===90?.12:.02
// For R059 the end clamps project sideways, not towards the next row.
export const rowGap=p=>p.id==='pitch'?.022:p.id==='wall'?.07:.05
// The rail is one continuous run on one side of the entrance. Other large
// arrays use several rows. Physical fit is still checked for every panel.
export const panelLimit=p=>pinned(p)?Math.min(p.id==='fence'?11:8,Math.floor((widthLimit(p)+gap(p))/(plane(p).w+gap(p)))):p.id==='park'?4:40
export const widthLimit=p=>p.id==='fence'?14:p.id==='balcony'&&p.unitBalcony?apartmentFieldWidth:15
export const allowsPanel=(p,id,individual=false)=>p.id==='fence'?id==='flex':
 p.id==='balcony'&&p.unitBalcony?!individual||(id==='flex')===(p.model==='flex'):id!=='flex'
const rad=x=>x*Math.PI/180, round=x=>Math.round(x*1000)/1000, {abs,min,max,sin,cos}=Math
const clip=(x,l,h)=>Math.max(l,Math.min(x,h))
export const plane=(p,id=p.model)=>{
 const a=mod(id),b=p.id==='pitch',t=rad(p.tilt)
 return {w:b?a.h:a.l,h:b?a.l:a.h,v:b?a.l:rotatable(p)?a.h*cos(t)+.05:a.h*sin(t),th:a.th}
}
export const footprint=(p,m)=>{
 const {w,v}=plane(p,m.model),t=rad(m.yaw||0)
 const c=cos(t),s=sin(t),u=abs(c)*w+abs(s)*v,h=abs(s)*w+abs(c)*v
 return {w,v,c,s,u,h}
}
export const layoutCap=p=>{
 let {w,v}=plane(p),r=rowGap(p),g=gap(p),col=Math.floor((p.width+gap(p)+1e-6)/(w+gap(p)))
 const rows=p.depth+1e-6<v?0:pinned(p)?1:Math.floor((p.depth+r+1e-6)/(v+r))
 if(rotatable(p))return min(panelLimit(p),max(col*rows,Math.floor((p.width+r+1e-6)/(v+r))*Math.floor((p.depth+g+1e-6)/(w+g))))
 return min(panelLimit(p),col*rows)
}
// In the project wizard a larger quantity can request more space. The
// dimensions remain editable. Never silently shrink a hand-sized surface.
export function fitQuantity(p){
 if(p.count<=layoutCap(p))return false
 const {w,v}=plane(p),g=gap(p),r=rowGap(p),columns=Math.floor((widthLimit(p)+g)/(w+g))
 if(columns<1)return false
 const across=pinned(p)?p.count:p.id==='pitch'&&p.count>=10?min(columns,10):min(columns,max(1,Math.ceil(Math.sqrt(p.count*v*1.65/w))))
 const n=max(across,Math.ceil(p.count/Math.max(1,Math.floor((12+r)/(v+r)))))
 const rows=pinned(p)?1:Math.ceil(p.count/n)
 if(n>columns||pinned(p)&&p.count>columns)return false
 const pad=x=>Math.ceil((x+.025)*100)/100
 p.width=max(p.width,min(widthLimit(p),pad(n*(w+g)-g)))
 p.depth=max(p.depth,min(12,pad(rows*(v+r)-r)))
 return true
}
export function regular(p,cols=0){
 const {w,v}=plane(p),n=p.count
 let g=gap(p),r=rowGap(p)
 let cw=w,ch=v,yaw=0
 const across=Math.floor((p.width+g+1e-6)/(cw+g))
 if(!cols&&rotatable(p)&&n>across*Math.floor((p.depth+r+1e-6)/(ch+r))&&n<=layoutCap(p)){
  cw=v;ch=w;yaw=90;[g,r]=[r,g]
 }
 const col=max(1,min(n,cols||Math.floor((p.width+g+.000001)/(cw+g)))),rows=Math.ceil(n/col)
 const base=Array.from({length:n},(_,i)=>{
  const j=Math.floor(i/col),size=min(col,n)
  // A 1159 mm flexible panel has a 1199 mm pitch. Round the row
  // origin once so adjacent half-mm ties cannot consume a strap gap.
  const u=pinned(p)&&p.model==='flex'?round((i%col)*round(cw+g)+round((1-size)/2*(cw+g))):round((i%col-(size-1)/2)*(cw+g))
  return {model:p.model,u,v:pinned(p)?0:((rows-1)/2-j)*(ch+r),yaw}
 })
 // Only generate new slots here. A hand-placed or already paid array
 // passes through ensure() without moving any of its modules.
 if(!n||cols||!p.scenery?.length)return base
 const d=footprint(p,base[0]),clear=m=>!blockingProp(p,m,d)
 const kept=base.filter(clear)
 if(kept.length===n)return base
 // Move the grid against the edges before trying individual empty spots.
 const nx=Math.floor((p.width+g+.000001)/(cw+g)),ny=pinned(p)?1:Math.floor((p.depth+r+.000001)/(ch+r))
 const dx=(p.width-nx*(cw+g)+g)/2,dy=pinned(p)?0:(p.depth-ny*(ch+r)+r)/2
 for(const y of new Set([0,dy,-dy]))for(const x of new Set([0,-dx,dx])){
  const slots=[]
  for(let j=0;j<ny;j++)for(let i=0;i<nx;i++){
   const m={model:p.model,u:round((i-(nx-1)/2)*(cw+g)+x),v:round(((ny-1)/2-j)*(ch+r)+y),yaw}
   if(clear(m))slots.push(m)
   if(slots.length===n)return slots
  }
 }
 const partial={...p,count:kept.length,layout:kept}
 while(partial.count<n)if(!addPanel(partial,p.model))return base
 return partial.layout
}
export function ensure(p){
 if(!p.layout||p.layout.length!==p.count)p.layout=regular(p)
 return p.layout
}
export function rails(p,i){
 const list=ensure(p),a=list[i],t=plane(p,a.model)
 let left=null,right=null
 if(p.id==='pitch')list.forEach((b,j)=>{
  if(i===j||!joint(p,a,b))return
  const dx=b.u-a.u
  if(abs(abs(dx)-(t.w+.022))<.0002)if(dx<0)left=j;else right=j
 })
 return {left,right}
}
function joint(p,a,b){
 const x=plane(p,a.model),y=plane(p,b.model)
 return p.id==='pitch'&&abs(a.v-b.v)<.0002&&x.h===y.h&&x.w===y.w&&x.th===y.th&&a.yaw===b.yaw
}
export function pairState(p,a,b){
 const x=footprint(p,a),y=footprint(p,b),du=b.u-a.u,dv=b.v-a.v
 const sep=(ax,ay)=>{
  const radius=t=>(t.w*abs(ax*t.c+ay*t.s)+t.v*abs(ay*t.c-ax*t.s))/2
  return abs(du*ax+dv*ay)-radius(x)-radius(y)
 }
 const margin=max(sep(x.c,x.s),sep(-x.s,x.c),sep(y.c,y.s),sep(-y.s,y.c))
 if(margin<-.00001)return 'Module überlappen sich.'
 if(p.id==='pitch'&&margin<.1199&&abs(dv)<(x.v+y.v)*.5-.001){
  if(joint(p,a,b)&&abs(margin-.022)<.0002)return ''
  return 'Für gemeinsame Schienen die Kanten bündig einrasten lassen. Sonst mehr Abstand wählen.'
 }
 if(p.id==='pitch'&&abs(du)<(x.w+y.w)*.5&&margin<.0219)return 'Etwas Platz zwischen den Modulreihen lassen.'
 if(p.id==='balcony'&&p.tilt===90&&margin<.1199&&p.model!=='flex')return 'Mehr Platz für die beiden Kurzschienen lassen.'
 if((p.id==='fence'||p.id==='balcony'&&p.model==='flex')&&margin<.0399)return 'Platz für die Befestigungsbänder lassen.'
 if(margin<(p.id==='wall'?.0199:.0099))return 'Mehr Abstand zwischen den Rahmen lassen.'
 return ''
}
export function problems(p,layout=ensure(p)){
 let bad=new Set(),msg=''
 for(let i=0;i<layout.length;i++){
  const a=layout[i],s=footprint(p,a)
  const blocked=blockingProp(p,a,s)
  if(blocked){bad.add(i);msg='Modul '+(i+1)+' kollidiert mit '+props[blocked.kind].label+'.'}
  if(pinned(p)&&abs(a.v)>.0001){bad.add(i);msg="Module auf Höhe der Halteschiene ausrichten."}
  if(abs(a.u)+s.u/2>p.width/2+.0001||abs(a.v)+s.h/2>p.depth/2+.0001){
    bad.add(i);msg='Ein Modul ragt über die Fläche hinaus.'
  }
  for(let j=0;j<i;j++){
   const text=pairState(p,a,layout[j]);if(text){bad.add(i);bad.add(j);msg||=text}
  }
 }
 // On a secondary surface only the footprints of new modules are occupied.
 // The existing building and scenery belong to the original project.
 const conflict=!p.retrofitShell&&firstConflict(p)
 if(conflict){bad.add(-1);msg=conflict.text}
 return {bad,msg}
}
// Try a complete seam before trying alignment along one axis. Test the actual
// oriented rectangles, not their bounding boxes, even at 15° increments.
const fitsAt=(p,a,i,d,plan)=>{
 if(abs(a.u)+d.u/2>p.width/2+.0001||abs(a.v)+d.h/2>p.depth/2+.0001||
    pinned(p)&&abs(a.v)>.0001||blockingProp(p,a,d))return false
 return !plan.some((m,k)=>i!==k&&pairState(p,a,m))
}
function seams(p,a,b,add,extendRow=false){
 const d=footprint(p,a),f=footprint(p,b)
 if(abs(d.c*f.s-d.s*f.c)>.0001)return
 for(const sign of [-1,1]){
  const side=sign*((d.w+f.w)/2+gap(p)),row=sign*((d.v+f.v)/2+rowGap(p))
  if(p.id!=='pitch'||joint(p,{...a,v:b.v},b)){
   add(b.u+d.c*side,b.v+d.s*side,0)
   // Continue the grid when no panel yet exists directly above or below.
   // Only a nearby pointer can start such a row. The Join command still
   // searches for a common edge.
   if(extendRow&&p.id==='pitch')for(const v of [-row,row]){
    add(b.u+d.c*side-d.s*v,b.v+d.s*side+d.c*v,2)
   }
   if(abs(d.v-f.v)>.0001&&!pinned(p))for(const end of [-1,1]){
    const trim=end*(d.v-f.v)/2
    add(b.u+d.c*side-d.s*trim,b.v+d.s*side+d.c*trim,0)
   }
  }
  if(!pinned(p))add(b.u-d.s*row,b.v+d.c*row,1)
 }
}
export function attachNearest(p,i,force=false){
 const list=ensure(p),a=list[i]
 if(!a||list.length<2)return false
 const d=footprint(p,a),spots=[]
 for(const [k,b] of list.entries())if(i!==k)seams(p,a,b,(u,v,axis)=>{
   const dist=Math.hypot(u-a.u,v-a.v)
   if(force||dist<=.150001)spots.push({u,v,dist,axis})
 },!force&&list.length>4)
 spots.sort((a,b)=>a.dist-b.dist||a.axis-b.axis)
 for(const target of spots){
  const next={...a,u:target.u,v:target.v}
  if(fitsAt(p,next,i,d,list)){
   a.u=target.u;a.v=target.v
   return true
  }
 }
 return false
}
export function position(p,i,u,v,snap=true){
 const plan=ensure(p),a=plan[i],s=footprint(p,a),mx=max(0,(p.width-s.u)/2),my=pinned(p)?0:max(0,(p.depth-s.h)/2)
 a.u=clip(round(u),-mx,mx);a.v=clip(round(v),-my,my)
 if(snap&&!attachNearest(p,i)){
  // Match a centreline while leaving the other axis free. A remote
  // row must never pull a module through a skylight or its neighbour.
  let x=a.u,y=a.v,rx=.05,ry=.05
  for(const [j,b] of plan.entries())if(i!==j){
   const dx=abs(a.u-b.u),dy=abs(a.v-b.v)
   if(dx<rx&&abs(b.u)<=mx){rx=dx;x=b.u}
   if(dy<ry&&abs(b.v)<=my){ry=dy;y=b.v}
  }
  if(rx===.05&&abs(a.u)<.022)x=0
  if(ry===.05&&abs(a.v)<.022)y=0
  for(const [u1,v1] of [[x,y],[x,a.v],[a.u,y]]){
   if((u1!==a.u||v1!==a.v)&&fitsAt(p,{...a,u:u1,v:v1},i,s,plan)){a.u=u1;a.v=v1;break}
  }
 }
 return problems(p)
}
export function addPanel(p,model,from=p.count-1,accept=null){
 const list=ensure(p)
 if(list.length>=panelLimit(p)||problems(p).bad.size)return false
 const a={model,u:0,v:0,yaw:0}
 const sources=list.slice().sort((x,y)=>Number(y===list[from])-Number(x===list[from]))
 const store=(u,v,d)=>{
  a.u=u;a.v=v
  if(!fitsAt(p,a,-1,d,list)||accept&&!accept(a))return false
  list.push(a);p.count=list.length;return true
 }
 // First fill the open joint of the selected panel, including rotated arrays.
 for(const b of sources){
  a.yaw=b.yaw||0
  const d=footprint(p,a),spots=[]
  seams(p,a,b,(u,v,axis)=>spots.push({u,v,axis}))
  spots.sort((a,b)=>a.axis-b.axis||b.u-a.u)
  for(const {u,v} of spots)if(store(u,v,d))return true
 }
 for(let yaw of (rotatable(p)?[0,90]:[0])){
  a.yaw=yaw
  const d=footprint(p,a)
  if(store(0,0,d))return true
  const mx=(p.width-d.u)/2,my=pinned(p)?0:(p.depth-d.h)/2
  for(let y=my;y>=-my-.0001;y-=.08)
   for(let x=-mx;x<=mx+.0001;x+=.08)if(store(clip(round(x),-mx,mx),clip(round(y),-my,my),d))return true
 }
 return false
}
export function totals(p){
 const seams=ensure(p).filter((_,i)=>rails(p,i).right!==null).length
 return {mid:2*seams,end:4*(p.count-seams),groups:p.count-seams}
}
export function fitModel(g,i,id){
 const p=g.plan,L=ensure(p),a=L[i]
 if(!a||!allowsPanel(p,id,true))return false
 // A built seam cannot change into an unsupported overhang mid-installation.
 let preview=L.map((v,j)=>j===i?{...v,model:id}:v)
 return !problems(p,preview).bad.size
}
export function bounds(p){
 const l=ensure(p).map(m=>{const b=footprint(p,m);return [m.u-b.u/2,m.u+b.u/2,m.v-b.h/2,m.v+b.h/2]})
 const u0=min(...l.map(x=>x[0])),u1=max(...l.map(x=>x[1])),v0=min(...l.map(x=>x[2])),v1=max(...l.map(x=>x[3]))
 return {w:u1-u0,h:v1-v0,u:(u0+u1)/2,v:(v0+v1)/2}
}
