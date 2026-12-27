// Project finite panes of glass, not infinite rows. World axes are the same
// as panelSurface(): +Y up, +Z towards the front before the site rotation.
const EPS = 1e-10
const { sin, cos, abs, min, max } = Math
const unit = [0,0, 1,0, 1,1, 0,1]

export function glass(surface, tilt) {
  if (!surface || !(surface.w > 0 && surface.h > 0)) return null
  const {x,y,z,w,h,yaw=0} = surface
  const a = yaw * Math.PI / 180, ca = cos(a), sa = sin(a), ct = cos(tilt), st = sin(tilt)
  const u = [ca,0,-sa], v = [-ct*sa,st,-ct*ca], normal = [st*sa,ct,st*ca]
  const corners = []
  for (let i=0; i<8; i+=2) {
    const r = (unit[i]-.5)*w, t = (unit[i+1]-.5)*h
    corners.push([x+r*u[0]+t*v[0], y+t*v[1], z+r*u[2]+t*v[2]])
  }
  return {x,y,z,w,h,u,v,normal,corners}
}

const dot = (a,x,y,z) => a[0]*x + a[1]*y + a[2]*z

// Coordinates in the receiver's frame. U,V are fractions of its width and
// height, D is signed distance in metres. Only glass in front can cast onto it.
function candidate(t, s) {
  const local = s.corners.map(([x,y,z]) => {
    x-=t.x; y-=t.y; z-=t.z
    return [.5+dot(t.u,x,y,z)/t.w,.5+dot(t.v,x,y,z)/t.h,dot(t.normal,x,y,z)]
  })
  const poly = []
  let a = local[3]
  for (const b of local) {
    if ((a[2]>EPS)!==(b[2]>EPS)) {
      const f = (a[2]-EPS)/(a[2]-b[2])
      poly.push(a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,EPS)
    }
    if (b[2]>EPS) poly.push(...b)
    a=b
  }
  if (!poly.length) return null
  // Parallel racks are the common case. Reject non-overlapping translated
  // rectangles before visiting their vertices, including large 40-panel arrays.
  const rect = poly.length===12 && abs(poly[2]-poly[5])+abs(poly[2]-poly[8])<EPS &&
    abs(poly[1]-poly[4])+abs(poly[3]-poly[6])<EPS
  return {poly,rect,x:min(poly[0],poly[6]),right:max(poly[0],poly[6]),
    y:min(poly[1],poly[7]),top:max(poly[1],poly[7]),d:poly[2]}
}

function signedArea(p) {
  let a=0
  for(let i=0,j=p.length-2;i<p.length;j=i,i+=2) a+=p[j]*p[i+1]-p[j+1]*p[i]
  return a*.5
}

// Sutherland–Hodgman clipping against ax + by + c >= 0.
function clip(p, out, a,b,c) {
  out.length=0
  if(!p.length)return
  let x=p[p.length-2],y=p[p.length-1],s=x*a+y*b+c
  for(let j=0;j<p.length;j+=2){
    const u=p[j],v=p[j+1],e=u*a+v*b+c
    if((s<0)!==(e<0)){
      const f=s/(s-e)
      out.push(x+f*(u-x),y+f*(v-y))
    }
    if(e>=0)out.push(u,v)
    x=u;y=v;s=e
  }
}

// Integrate only the light still transmitted by the existing scenery grid.
// The projected glass cuts through each cell continuously, even at its edges.
function transmitted(p,light,nx,ny,a,b) {
  let area=abs(signedArea(p))
  if(!light||area<EPS)return area
  for(let i=0;i<nx;i++)for(let j=0;j<ny;j++){
    const opacity=1-light[i*ny+j]
    if(!opacity)continue
    clip(p,a,1,0,-i/nx);clip(a,b,-1,0,(i+1)/nx)
    clip(b,a,0,1,-j/ny);clip(a,b,0,-1,(j+1)/ny)
    area-=opacity*abs(signedArea(b))
  }
  return max(0,area)
}

// Parallel panes stay rectangular in this frame. Keep the uncovered parts
// as disjoint rectangles in a reusable flat array instead of splitting four
// edges for every pane and for every solar position in an observation year.
function rectangles(sources) {
  // Keep the high-water mark. Resetting Array.length on each pass causes
  // short-lived backing stores during a 365-day replay.
  const clear=[]
  const sorted=sources.slice().sort((a,b)=>a.d-b.d)
  let count=0
  function push(x,y,r,t) {
    clear[count++]=x;clear[count++]=y;clear[count++]=r;clear[count++]=t
  }
  return function union(u,v){
    count=0
    push(0,0,1,1)
    let area=0
    for(let i=0;i<sorted.length;i++){
      const s=sorted[i],dy=v*s.d
      if(s.y-dy>=1||s.top<=dy)continue
      const dx=u*s.d
      if(s.x-dx>=1||s.right<=dx)continue
      for(let j=count-4;j>=0;j-=4){
        const x=clear[j],y=clear[j+1],r=clear[j+2],t=clear[j+3]
        const l=max(x,s.x-dx),b=max(y,s.y-dy),h=min(r,s.right-dx),a=min(t,s.top-dy)
        if(l>=h||b>=a)continue
        area+=(h-l)*(a-b)
        if(area>=1-EPS)return 1
        const last=count-4
        if(j!==last)for(let k=0;k<4;k++)clear[j+k]=clear[last+k]
        count=last
        if(l>x+EPS)push(x,y,l,t)
        if(h<r-EPS)push(h,y,r,t)
        if(b>y+EPS)push(l,y,h,b)
        if(a<t-EPS)push(l,a,h,t)
      }
    }
    return area
  }
}

export function panelOcclusion(target, panes) {
  if(!target)return null
  const sources=[]
  for(const s of panes)if(s&&s!==target){
    const cast=candidate(target,s)
    if(cast)sources.push(cast)
  }
  if(!sources.length)return null
  const parallel=sources.every(s=>s.rect)?rectangles(sources):null
  // Scratch storage belongs to this receiver, never to the animation frame.
  const shadow=[],pool=[],a=[],b=[]
  const take=()=>pool.pop()||[]
  let clear=[],next=[]
  // trace receives a borrowed polygon in normalized glass coordinates.
  // Only the 2D view requests it. Energy calculations never store paths.
  return function shade(x,y,z,light=null,nx=0,ny=0,trace=null){
    const n=dot(target.normal,x,y,z)
    if(n<=EPS||y<.06)return 0
    const u=dot(target.u,x,y,z)/(target.w*n),v=dot(target.v,x,y,z)/(target.h*n)
    if(parallel&&!light&&!trace)return parallel(u,v)
    let covered=0
    clear.push(unit)
    for(let k=0;k<sources.length&&clear.length;k++){
      const s=sources[k],p=s.poly
      if(s.rect){
        const dx=u*s.d,dy=v*s.d
        if(s.x-dx>=1||s.right<=dx||s.y-dy>=1||s.top<=dy)continue
      }
      let x0=Infinity,y0=Infinity,x1=-Infinity,y1=-Infinity
      shadow.length=0
      for(let j=0;j<p.length;j+=3){
        const r=p[j]-p[j+2]*u,t=p[j+1]-p[j+2]*v
        x0=min(x0,r);x1=max(x1,r);y0=min(y0,t);y1=max(y1,t)
        shadow.push(r,t)
      }
      if(x0>=1||x1<=0||y0>=1||y1<=0)continue
      const area=signedArea(shadow)
      if(abs(area)<EPS)continue
      const sign=area>0?1:-1
      // Subtract each convex shadow from the *remaining* clear polygons.
      // A spot behind two rows, or behind a tree and a row, is charged once.
      for(let j=0;j<clear.length;j++){
        let inside=clear[j]
        for(let i=0,h=shadow.length-2;i<shadow.length&&inside;i+=2){
          const dx=sign*(shadow[i+1]-shadow[h+1]),dy=sign*(shadow[h]-shadow[i])
          const c=dx*shadow[i]+dy*shadow[i+1]
          h=i
          if(abs(dx)+abs(dy)<EPS)continue
          let lo=Infinity,hi=-Infinity
          for(let t=0;t<inside.length;t+=2){
            const d=dx*inside[t]+dy*inside[t+1]-c
            lo=min(lo,d);hi=max(hi,d)
          }
          if(hi<=EPS)continue
          if(lo>=-EPS){next.push(inside);inside=null;break}
          const outside=take(),rest=take()
          clip(inside,outside,dx,dy,-c);clip(inside,rest,-dx,-dy,c)
          next.push(outside)
          if(inside!==unit)pool.push(inside)
          inside=rest
        }
        if(inside){
          if(trace)trace(inside)
          covered+=transmitted(inside,light,nx,ny,a,b)
          if(inside!==unit)pool.push(inside)
        }
      }
      clear.length=0
      const tmp=clear;clear=next;next=tmp
    }
    for(let i=0;i<clear.length;i++)if(clear[i]!==unit)pool.push(clear[i])
    clear.length=0
    return min(1,covered)
  }
}
