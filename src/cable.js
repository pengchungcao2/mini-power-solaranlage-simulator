import {Vector3} from 'three'
import {shellMetrics,wallObstacles,boundary,insideFloors,indoors,interiorPlan,deckWidth,deckDepth,mm} from './surfaces.js'
import {wallSegments,size as itemSize} from './room-plan.js'
import {trunkSpace,fixtureSize,isFixture} from './parcel.js'

// Coordinates and centreline lengths in scene metres. A face uses two in-plane
// coordinates; on a pitched roof v measures distance up/down the slope.
const V=(x,y,z)=>new Vector3(x,y,z)
const {abs,min,max,sin,cos,tan,hypot}=Math
const clamp=(x,a,b)=>min(b,max(a,x))
// Keep the conduit under the drainpipes and clear of the masonry plinth.
export const wallGap=.049
const eps=1e-7
const external=new WeakMap(),internal=new WeakMap()

function rectangle(f,u,v,w,h,yaw=0,padding=.03){
 const t=yaw*Math.PI/180,c=cos(t),s=sin(t),a=w/2,b=h/2
 const corners=[]
 for(const i of [-a,a])for(const j of [-b,b])corners.push([u+c*i+s*j,v-s*i+c*j])
 f.blocks.push({u,v,c,s,a,b,corners,padding})
}
function inside(r,u,v){
 const x=u-r.u,y=v-r.v
 return abs(x*r.c-y*r.s)<r.a-eps&&abs(x*r.s+y*r.c)<r.b-eps
}
function clear(f,u,v){
 return u>=f.l-eps&&u<=f.r+eps&&v>=f.b-eps&&v<=f.t+eps&&!f.blocks.some(r=>inside(r,u,v))
}
// Separating axes for a line segment and a rotated obstacle. Tangency at a
// padded corner is allowed, but a chord across the interior is not.
function visible(a,b){
 const x=(a.u+b.u)*.5,y=(a.v+b.v)*.5,du=b.u-a.u,dv=b.v-a.v
 for(const r of a.f.blocks){
  const u=x-r.u,v=y-r.v,dx=du*r.c-dv*r.s,dy=du*r.s+dv*r.c
  if(abs(u*r.c-v*r.s)>=r.a-eps+abs(dx)*.5||abs(u*r.s+v*r.c)>=r.b-eps+abs(dy)*.5)continue
  if(abs(du*v-dv*u)>=(r.a-eps)*abs(dy)+(r.b-eps)*abs(dx))continue
  return false
 }
 return true
}

function network(plan,wx,preview,entries=false,equipment=false){
 const cache=entries?internal:external
 const design=entries?interiorPlan(plan):null
 const walls=design?.levels.map(level=>level.walls)
 // Work in the same centimetre footprints as the floor editor. Only
 // geometry invalidates the graph, never a timer or energy counter.
 // An equipment cutaway also shows the default furniture before the
 // house editor is opened. A bare surface survey has no such contents.
 const fixtures=entries&&(plan.houseDesign||equipment)?design.home.map(a=>[a.level,a.x,a.z,...itemSize(a)]):null
 const post=design?.outlet
 const furnished=plan.career||preview
 const withFence=plan.id==='fence'||plan.layout?.some(s=>s.site==='fence')
 const withGarden=plan.id==='garden'||plan.layout?.some(s=>s.site==='garden')
 const key=JSON.stringify([plan.id,withFence,withGarden,plan.unitBalcony,plan.houseType,plan.houseWidth,plan.houseDepth,plan.width,plan.depth,plan.flow,furnished,plan.scenery,wx.bw,wx.w,wx.dh,wx.extent,wx.run,wx.al,walls,fixtures,post])
 if(cache.get(plan)?.key===key)return cache.get(plan)
 const faces={},nodes=[]
 function face(id,l,r,b,t,lift,uv){
  return faces[id]={id,l,r,b,t,lift,uv,nodes:[],blocks:[]}
 }
 function add(f,u,v){
  if(!clear(f,u,v))return
  let n={f,u,v,p:f.lift(u,v),id:nodes.length,edges:[]}
  nodes.push(n);f.nodes.push(n);return n
 }
 function link(a,b,mid=[],slide){
  if(!a||!b)return
  let d=0,p=a.p
  for(const q of mid){d+=p.distanceTo(q);p=q}
  d+=p.distanceTo(b.p)
  a.edges.push({to:b,d,mid,slide});b.edges.push({to:a,d,mid:mid.length?[...mid].reverse():mid,slide})
 }
 // Two faces communicate only along real seams, including the return
 // underneath the roof overhang. Never join arbitrary points through space.
 function seam(a,b,lo,hi,at,axis='x',spacing=.58){
  const steps=max(1,Math.ceil((hi-lo)/spacing))
  const slide=axis?{axis,lo,hi}:null
  for(let i=0;i<=steps;i++){
   const gate=at(lo+(hi-lo)*i/steps)
   if(!gate)continue
   const [u,v,x,y,...mid]=gate
   if(clear(a,u,v)&&clear(b,x,y))link(add(a,u,v),add(b,x,y),mid,slide)
  }
 }
 const {id}=plan,park=id==='park',flat=wx.flat
 // The yard and solar park use 42 mm raised paving. Keep the centreline
 // above it and the lawn paths, even when the preview stroke is shown.
 const floor=park||withGarden?.066:.044
 const offset=wallGap,ground=face('ground',-60,60,-60,60,(x,z)=>V(x,floor,z),p=>[p.x,p.z])
 for(const {kind,x,z,scale=1,yaw,crownOnly} of plan.scenery||[]){
  // Previously commissioned surveys must still reproduce the paid lengths.
  const size=kind==='house'?8*scale:['tree','pine'].includes(kind)?(crownOnly?trunkSpace:.78*scale):0
  if(size)rectangle(ground,x,z,size+.12,size+.12,crownOnly?0:yaw)
 }
 if(park){
  rectangle(ground,1.14,4.04,.94,.33)
 }else{
  const {bw,w,extent,dh,run,al,flatY,deckY}=wx
  const half=bw/2+offset,backZ=-extent-offset,top=dh-(flat?.07:.38),ridge=.5-run
  const front=face('wall',-half,half,floor,top,(x,y)=>V(x,y,offset),p=>[p.x,p.y])
  const back=face('back',-half,half,floor,top,(x,y)=>V(x,y,backZ),p=>[p.x,p.y])
  ground.shell={half:bw/2,extent}
  rectangle(ground,0,-extent/2,2*half,extent+2*offset)
  rectangle(ground,0,.573,2.14,1.23)
  if(furnished&&!(id==='balcony'&&deckY<1))for(const x of [-4.26,4.22,-1.63])rectangle(ground,x,1.18,.74,.74)
  const doorScale=id==='wall'?.91:1,doorTop=2.55*doorScale
  rectangle(front,0,doorTop/2,1.60,doorTop)
  rectangle(front,0,.14,2.14,.28)
  rectangle(front,-1.05,1.46,.49,1.13)
  rectangle(front,.996,1.77*doorScale,.304,.304*doorScale)
  rectangle(front,.831,1.324*doorScale,.171,.245*doorScale)
  const blockers=wallObstacles(plan,wx)
  for(const a of blockers.wall)if(a.entry){
   rectangle(ground,a.x,.47,1.71,1.01)
   if(entries)rectangle(front,a.x,.14,1.71,.28)
  }
  function guardWindows(view){
   for(const a of blockers[view.id])rectangle(view,a.x,a.y,a.w+.14,a.h+.15)
  }
  guardWindows(front);guardWindows(back)
  const roofW=w/2-.155,cs=flat?1:cos(al),slope=flat?0:tan(al)
  const z0=flat?-extent-.24:ridge+.215,z1=flat?.24:.5
  const roofY=z=>flat?flatY+.046:dh+(.5-z)*slope+.084/cs
  const uv=p=>[p.x,p.z/cs]
  const roof=face('roof',-roofW,roofW,z0/cs,z1/cs,(x,v)=>V(x,roofY(v*cs),v*cs),uv)
  const rear=flat?roof:face('rearRoof',-roofW,roofW,(.5-2*run)/cs,(ridge-.215)/cs,
   (x,v)=>V(x,roofY(2*ridge-v*cs),v*cs),uv)
  if(furnished){
   if(flat){
    rectangle(roof,-bw*.37,1-extent,1.36,1.76)
    for(const k of [.22,.265])rectangle(roof,bw*k,1-extent,.44,.44)
   }else rectangle(rear,-bw*.355,(ridge-.8)/cs,1.16,1.36)
  }
  for(const item of plan.scenery||[]){
   if(!isFixture(item))continue
   const f=item.face==='rearRoof'?rear:roof,{w,d}=fixtureSize(item)
   rectangle(f,item.x,item.z/cs,w+.16,d+.16,item.yaw||0)
  }
  if(!flat){
   const peak=dh+run*slope
   seam(roof,rear,-roofW,roofW,x=>[x,roof.b,x,rear.t,V(x,peak+.108,ridge+.215),
    V(x,peak+.222,ridge+.092),V(x,peak+.222,ridge-.092),V(x,peak+.108,ridge-.215)])
  }
  if(id==='balcony'){
   const span=deckWidth(plan)/2,depth=deckDepth(plan)
   const inside=mm(depth-.075),outside=mm(depth+.05),edge=plan.unitBalcony?1.90:2.115
   const base=deckY+.07,upper=deckY+1.33,soffit=deckY-.41
   const deck=face('balcony',-span,span,offset,inside,(x,z)=>V(x,base,z),p=>[p.x,p.z])
   deck.shell=ground.shell
   const lip=face('balconyLip',-span,span,outside,edge,deck.lift,deck.uv)
   const rail=face('rail',-span,span,base,upper,(x,y)=>V(x,y,outside),p=>[p.x,p.y])
   const inner=face('railIn',-span,span,base,upper,(x,y)=>V(x,y,inside),p=>[p.x,p.y])
   rectangle(front,0,deckY-.12,2*span+.3,.36)
   seam(lip,rail,-span,span,x=>[x,outside,x,base])
   seam(deck,inner,-span,span,x=>[x,inside,x,base])
   seam(inner,rail,-span,span,x=>[x,inner.t,x,rail.t])
   // Through an actual gap between the balusters, not through a post.
   for(let x=-span+.168;x<span-.1;x+=.448)link(add(deck,x,deck.t),add(lip,x,lip.b))
   seam(deck,front,-span,span,x=>[x,offset,x,base])
   if(deckY<1){
    rectangle(ground,0,1.023,2*span+.26,2.15)
    rectangle(ground,-span-.27,.74,.51,1.32)
    seam(lip,ground,-span,span,x=>[x,edge,x,edge])
   }else{
    seam(lip,front,-span,span,x=>[x,edge,x,soffit,V(x,soffit,edge)])
    for(const x of [-span,span]){
     const outsidePost=mm(depth+.10)
     rectangle(ground,x,mm(depth-.09),.36,.36)
     link(add(lip,x,edge),add(ground,x,outsidePost),[V(x,soffit,edge),V(x,soffit,outsidePost)])
    }
   }
  }
  if(withFence){
   const {start,pitch,bays,z}=boundary,end=start+pitch*bays
   const fence=face('fence',start,end,.14,1.55,(x,y)=>V(x,y,z+.125),p=>[p.x,p.y])
   const inner=face('inner',start,end,.14,1.55,(x,y)=>V(x,y,z-.1),p=>[p.x,p.y])
   rectangle(ground,(start+end)/2,z,end-start+.21,.17)
   seam(inner,fence,start,end,x=>[x,inner.t,x,fence.t])
   seam(fence,ground,start,end,x=>[x,fence.b,x,z+.125])
   seam(inner,ground,start,end,x=>[x,inner.b,x,z-.1])
  }
  for(const sign of [-1,1]){
   const x=sign*half
   const side=face(sign<0?'left':'right',backZ,offset,floor,top,(z,y)=>V(x,y,z),p=>[p.z,p.y])
   guardWindows(side)
   // Keep the original right-hand entry for older paid surveys. New
   // indoor runs can cross any facade, once, on the actual device floor.
   if(sign===1)for(const f of insideFloors(plan,wx)){
    const {x:cx,y:cy,z:cz}=f.origin,y=cy+.034
    const room=face(f.id,cx-f.width/2,cx+f.width/2,cz-f.height/2,cz+f.height/2,
     (u,v)=>V(u,y,v),p=>[p.x,p.z])
    if(entries){
     room.indoor=true
     // Clear the 18.5 mm jamb lip, the jacket and the rounded bend.
     for(const wall of walls[f.level]||[])for(const [x,z,width,depth] of wallSegments(wall))
      rectangle(room,cx+x/100,cz+z/100,width/100+.10,depth/100+.10,0,.05)
     for(const [level,x,z,w,d] of fixtures||[])if(level===f.level)
      rectangle(room,cx+x/100,cz+z/100,w/100+.08,d/100+.08,0,.04)
     if(post?.level===f.level&&(post.side==='floor'||post.side==='inside'&&post.height<=24)){
      // Low sockets can also meet a passing cable at skirting height.
      const low=post.height<=24,offset=post.side==='inside'?.20:0
      const x=cx+post.x/100+offset*[0,1,0,-1][post.turn]
      const z=cz+post.z/100+offset*[1,0,-1,0][post.turn]
      rectangle(room,x,z,low?.325:.18,low?.25:.17,post.turn*90,.04)
     }
     // Restrict each sliding seam to a clear strip. Include both ends
     // of narrow strips between doorways and adjoining partitions.
     for(const [facade,axis,at] of [[front,'x',room.t],[back,'x',room.b],
       [faces.left,'z',room.l],[faces.right,'z',room.r]]){
      const horizontal=axis==='x'
      let spans=[horizontal?[room.l+.08,room.r-.08]:[room.b+.08,room.t-.08]]
      function exclude(lo,hi){
       spans=spans.flatMap(([l,r])=>[[l,min(r,lo)],[max(l,hi),r]]).filter(([l,r])=>r-l>.006)
      }
      for(const r of facade.blocks)if(abs(r.v-y)<r.b+eps)exclude(r.u-r.a-.012,r.u+r.a+.012)
      for(const r of room.blocks){
       const [u,v,a,b]=horizontal?[r.u,r.v,r.a,r.b]:[r.v,r.u,r.b,r.a]
       if(abs(v-at)<b+eps)exclude(u-a-.012,u+a+.012)
      }
      for(const [lo,hi] of spans)
       seam(room,facade,lo,hi,u=>horizontal?[u,at,u,y]:[at,u,u,y],axis,1.35)
     }
     continue
    }
    for(let z=min(room.t-.14,-.46);z>=room.b;z-=.12){
     if(!clear(side,z,y))continue
     link(add(room,room.r,z),add(side,z,y))
     break
    }
   }
   seam(front,side,floor,top,y=>[x,y,offset,y],'y')
   seam(back,side,floor,top,y=>[x,y,backZ,y],'y')
   seam(side,ground,backZ,offset,z=>[z,floor,x,z],'z')
   // Follow the fascia around the gable and down the side. The pitched
   // section varies in height and avoids the small gable window.
   const outer=sign*(w/2+.11),rx=sign*roofW
   for(const r of flat?[roof]:[roof,rear]){
    seam(r,side,max(r.b*cs,-extent),min(r.t*cs,0),z=>{
     if(!flat&&abs(z+extent/2)<.55)return
     const y=r.lift(rx,z/cs).y,lip=flat?flatY+.38:y,under=flat?top:y-.394/cs
     return [rx,z/cs,z,top,V(rx,lip,z),V(outer,lip,z),V(outer,under,z),V(x,under,z)]
    },flat?'z':null)
   }
  }
  for(const [f,r,sign] of [[front,roof,1],[back,rear,-1]]){
   seam(f,ground,-half,half,x=>[x,floor,x,f.lift(x,floor).z])
   const v=sign>0?r.t:r.b,edgeZ=r.lift(0,v).z+sign*(flat?.17:.245)
   const lip=flat?flatY+.135:roofY(.5)
   seam(r,f,-bw/2+.28,bw/2-.28,x=>[x,v,x,top,V(x,lip,v*cs),V(x,lip,edgeZ),V(x,top,edgeZ)])
  }
 }
 for(const f of Object.values(faces)){
  for(const r of f.blocks)for(const [u,v] of r.corners)add(f,u,v)
  // Two storeys with dozens of partitions can produce thousands of
  // corners. Cache their sight lines only if the search reaches them.
  if(f.indoor&&f.nodes.length>256){f.lazy=true;continue}
  for(let i=0;i<f.nodes.length;i++)for(let j=0;j<i;j++){
   const a=f.nodes[i],b=f.nodes[j]
   if(visible(a,b))link(a,b)
  }
 }
 const graph={key,faces,nodes,floor}
 cache.set(plan,graph);return graph
}

function snap(f,p){
 let [u,v]=f.uv(p)
 u=clamp(u,f.l,f.r);v=clamp(v,f.b,f.t)
 if(!clear(f,u,v)){
  let d=Infinity,at
  function offer(x,y){
   const m=hypot(u-x,v-y)
   if(m<d&&clear(f,x,y)){d=m;at=[x,y]}
  }
  for(const r of f.blocks)if(inside(r,u,v)){
   const a=clamp((u-r.u)*r.c-(v-r.v)*r.s,-r.a,r.a),b=clamp((u-r.u)*r.s+(v-r.v)*r.c,-r.b,r.b)
   for(const i of [-1,1]){
    offer(r.u+r.c*r.a*i+r.s*b,r.v-r.s*r.a*i+r.c*b)
    offer(r.u+r.c*a+r.s*r.b*i,r.v-r.s*a+r.c*r.b*i)
   }
  }
  if(!at)for(const n of f.nodes)offer(n.u,n.v)
  if(!at)return null
  ;[u,v]=at
 }
 return {f,u,v,p:f.lift(u,v)}
}

// Project a shared Y onto the same protected face as both branch runs.
// In particular a horizontal roof is well below its tilted module backs.
export function cableAnchor({plan,wx,from,start,preview=false}){
 const {faces}=network(plan,wx||shellMetrics(plan),preview)
 const face=faces[from==='fence'?'inner':from]
 if(!face)return null
 // The moulding protrudes up to 9 cm from the common outlet. Leave
 // space for the whole connector, even at a roof edge or a rooflight.
 const roof=from==='roof'||from==='rearRoof'
 const support=roof?{...face,l:face.l+.12,r:face.r-.12,b:face.b+.12,t:face.t-.12,
  blocks:face.blocks.map(r=>({...r,a:r.a+.05,b:r.b+.05}))}:face
 return snap(support,start)?.p??null
}

// A sampled crossing determines which way around an obstacle to go. Refine
// its position continuously by unfolding the two adjoining planes. The
// overhang between them translates rigidly; its length is unchanged.
function refine(route,edges){
 for(let pass=0;pass<10;pass++){
  let shift=0
  for(let k=1;k<route.length-2;k++){
   const gate=edges[k]?.slide
   if(!gate)continue
   const {axis,lo,hi}=gate,p=route[k-1],a=route[k],b=route[k+1],q=route[k+2]
   if(p.f!==a.f||q.f!==b.f)continue
   const start=a.p[axis],l=p.p[axis],r=q.p[axis]
   const d1=Math.sqrt(max(0,p.p.distanceToSquared(a.p)-(l-start)**2))
   const d2=Math.sqrt(max(0,q.p.distanceToSquared(b.p)-(r-start)**2))
   if(d1+d2<eps)continue
   let t=clamp((l*d2+r*d1)/(d1+d2),lo,hi),good=start
   if(abs(t-start)<eps)continue
   function move(n,x){
    const p=n.p.clone();p[axis]=x
    const [u,v]=n.f.uv(p)
    return {f:n.f,p,u,v}
   }
   // Stop at the corner if the unrestricted optimum would cross a blocker.
   let bad=t
   for(let j=0;j<14;j++){
    const m=move(a,t),n=move(b,t)
    if(clear(a.f,m.u,m.v)&&clear(b.f,n.u,n.v)&&visible(p,m)&&visible(n,q)){
     good=t
     if(!j)break
    }else bad=t
    t=(good+bad)/2
   }
   if(good===start)continue
   route[k]=move(a,good);route[k+1]=move(b,good)
   edges[k]={...edges[k],mid:edges[k].mid.map(pt=>{
    const v=pt.clone();v[axis]=good;return v
   })}
   shift=max(shift,abs(good-start))
  }
  if(shift<.00005)break
 }
 const pts=[route[0].p]
 for(let i=1;i<route.length;i++)pts.push(...(edges[i-1]?.mid||[]),route[i].p)
 return pts
}

// A* over cached surface visibility edges. Moving endpoints connect
// only to their own faces and are never retained in the static graph.
function path(nodes,start,end){
 if(start.f===end.f&&visible(start,end))return [start.p,end.p]
 const n=nodes.length,cost=new Float64Array(n).fill(Infinity),rank=cost.slice(),prev=[],via=[]
 let tail=null
 for(const q of start.f.nodes)if(visible(start,q)){
  cost[q.id]=start.p.distanceTo(q.p);rank[q.id]=cost[q.id]+q.p.distanceTo(end.p)
 }
 while(true){
  let i=-1,m=Infinity
  for(let j=0;j<n;j++)if(rank[j]<m){m=rank[j];i=j}
  if(i<0)break
  const cur=nodes[i];rank[i]=Infinity
  if(cur.f===end.f&&visible(cur,end)){tail=cur;break}
  if(cur.f.lazy&&!cur.expanded){
   for(const q of cur.f.nodes)if(q!==cur&&visible(cur,q))cur.edges.push({to:q,d:cur.p.distanceTo(q.p)})
   cur.expanded=true
  }
  for(const e of cur.edges){
   // An interior is never a shortcut between two exterior faces or
   // between floors. Explicit player waypoints split the route into legs.
   if(e.to.f!==cur.f&&((e.to.f.indoor&&e.to.f!==end.f)||(cur.f.indoor&&cur.f!==start.f)||
     (cur.f.indoor&&start.f===end.f)))continue
   const j=e.to.id,d=cost[i]+e.d
   if(d+eps<cost[j]){
    cost[j]=d;rank[j]=d+e.to.p.distanceTo(end.p);prev[j]=cur;via[j]=e
   }
  }
 }
 if(!tail)return null
 const route=[end],edges=[null]
 for(let q=tail;q;q=prev[q.id]){
  route.push(q);edges.push(via[q.id])
 }
 route.push(start)
 return refine(route.reverse(),edges.reverse())
}

function lead(point,dir,f,ac){
 const pts=[point.clone()]
 // Reject endpoints in a solid object but allow a flush socket to
 // extend into the extra clearance used for rounded bends.
 const obstructed=p=>f.blocks.some(r=>{
  const u=p.x-r.u,v=p.z-r.v
  return abs(u*r.c-v*r.s)<r.a-r.padding-eps&&abs(u*r.s+v*r.c)<r.b-r.padding-eps
 })
 if(f.indoor&&obstructed(point))return {pts,anchor:null}
 if(dir){
  let reach=.057
  if(f.indoor&&!clear(f,point.x+dir.x*reach,point.z+dir.z*reach)){
   // A turned side port can lie only a few centimetres from a partition.
   // Shorten the straight plug before dropping to the floor on this side.
   let lo=0,hi=reach
   for(let i=0;i<9;i++){
    const m=(lo+hi)/2
    if(clear(f,point.x+dir.x*m,point.z+dir.z*m))lo=m
    else hi=m
   }
   reach=lo
  }
  if(f.shell){
   // A rotated unit can be flush against the house with its socket facing
   // the wall. Keep the short connector outside the building even then.
   const {half,extent}=f.shell
   for(const [gap,approach] of [[point.z,-dir.z],[-point.z-extent,dir.z],
    [point.x-half,-dir.x],[-point.x-half,dir.x]]){
    if(gap>0&&approach>eps)reach=min(reach,.5*gap/approach)
   }
  }
  const tip=point.clone().addScaledVector(dir,reach)
  pts.push(tip)
  const drop=ac?.178:.102
  if(['wall','back','left','right','rail','railIn','fence'].includes(f.id)){
   pts.push(tip.clone().add(V(0,-min(drop,max(0,tip.y-f.b)),0)))
  }else if(dir.y>.62){
   pts.push(tip.clone().addScaledVector(V(0,-abs(dir.z),Math.sign(dir.z)*dir.y),drop))
   if(f.indoor&&!clear(f,pts.at(-1).x,pts.at(-1).z))pts.pop()
  }
 }
 return {pts,anchor:snap(f,pts.at(-1))}
}

export function cableRoute({plan,wx,start,end,from,to,startDir,endDir,track=null,bends=[],index=0,preview=false,legacyEntry=false,equipment=false}){
 const entries=!legacyEntry&&plan.id!=='park'&&(indoors(from)||indoors(to)||bends.some(b=>indoors(b.face)))
 const {faces,nodes,floor}=network(plan,wx||shellMetrics(plan),preview,entries,equipment)
 const fail={pts:[],pins:[],meters:Infinity,available:false,groundStart:null}
 if(!faces[from]||!faces[to])return fail
 const inner=from==='fence'&&!startDir
 const a=lead(start,startDir,inner?faces.inner:faces[from],true)
 // A Y outlet on the rear surface does not need to cross the fence.
 const b=lead(end,endDir,inner&&to==='fence'&&!endDir&&abs(end.z-(boundary.z-.1))<eps?faces.inner:faces[to])
 if(!a.anchor||!b.anchor)return fail
 const pins=bends.map(p=>snap(faces[p.face]||faces.ground,p))
 if(pins.includes(null))return fail
 const stops=[a.anchor]
 if(Number.isFinite(track)){
  const {f,v}=a.anchor
  const cross=f!==b.anchor.f
  const height=cross?(from==='roof'?f.t:from==='ground'?v:f.b):(v+b.anchor.v)/2
  const point=snap(f,f.lift(track+(index-1.5)*.032,height))
  if(point)stops.push(point)
 }
 stops.push(...pins,b.anchor)
 const points=[...a.pts]
 for(let i=1;i<stops.length;i++){
  const leg=path(nodes,stops[i-1],stops[i])
  if(!leg)return fail
  points.push(...leg)
 }
 points.push(...b.pts.reverse())
 const pts=[],pinPoints=pins.map(n=>n.p.clone())
 let meters=0
 for(const p of points){
  const d=pts.length?p.distanceTo(pts.at(-1)):0
  if(pts.length&&d<eps)continue
  meters+=d;pts.push(p.clone())
 }
 return {pts,meters,pins:pinPoints,groundStart:pts.find(p=>abs(p.y-floor)<eps)||null,available:true}
}

// Distinct sockets. In a microinverter pair both devices must be in use.
export function bestPorts(matrix,split=0){
 // Larger systems have up to twelve separate sockets. Reuse the best
 // suffix for each occupied subset instead of enumerating permutations.
 if(matrix[0]?.length>4&&matrix[0].length<=12){
  const n=1<<matrix[0].length,chosen=new Int8Array(n).fill(-1)
  const costs=new Float64Array(n).fill(NaN)
  function cost(i,mask){
   if(i===matrix.length)return split&&(!(mask&((1<<split)-1))||!(mask>>split))?Infinity:0
   if(!Number.isNaN(costs[mask]))return costs[mask]
   let best=Infinity
   for(let j=0;j<matrix[i].length;j++){
    if((mask&(1<<j))||!Number.isFinite(matrix[i][j]))continue
    const total=matrix[i][j]+cost(i+1,mask|(1<<j))
    if(total<best){best=total;chosen[mask]=j}
   }
   return costs[mask]=best
  }
  if(!Number.isFinite(cost(0,0)))return null
  let mask=0
  return matrix.map(()=>{const j=chosen[mask];mask|=1<<j;return j})
 }
 let best=Infinity,answer=null
 const ports=[]
 function visit(i,total){
  if(total>=best)return
  if(i===matrix.length){best=total;answer=[...ports];return}
  matrix[i].forEach((cost,j)=>{
   if(!Number.isFinite(cost)||ports.includes(j))return
   ports.push(j);visit(i+1,total+cost);ports.pop()
  })
 }
 visit(0,0)
 return answer
}
