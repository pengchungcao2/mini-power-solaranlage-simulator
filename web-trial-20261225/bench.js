// Hardware close-ups for the 2D renderer. Only the moving assembly and tools
// are drawn. Use the same meshes, camera and bolt travel as in the 3D renderer.
// A small depth buffer keeps the bit, fingers and clamps in the right order
// when the player drags the view around the joint.
const layers=new WeakMap()
// Read the tiny procedural silk-screen atlas only on software renderers
// and only once per cabinet. House textures never enter this path.
const markings=new WeakMap()
function silkScreen(material){
 const src=material.map?.image
 if(!src?.getContext)return null
 if(!markings.has(src))markings.set(src,src.getContext('2d').getImageData(0,0,src.width,src.height))
 return markings.get(src)
}
// The comparison scene also includes building-sized floors and walls. Clip
// their triangles where they cross the near plane, keeping their depth.
function clipNear(v,next,a,b,c,near,ox,oy,fx,fy){
 const result=[]
 let prev=c
 for(const point of [a,b,c]){
  if(!!v[prev+2]!==!!v[point+2]){
   const mix=(-near-v[prev+5])/(v[point+5]-v[prev+5])
   const x=v[prev+3]+(v[point+3]-v[prev+3])*mix
   const y=v[prev+4]+(v[point+4]-v[prev+4])*mix
   v[next]=ox+fx*x/near;v[next+1]=oy+fy*y/near;v[next+2]=1/near
   v[next+3]=x;v[next+4]=y;v[next+5]=-near
   result.push(next);next+=6
  }
  if(v[point+2])result.push(point)
  prev=point
 }
 return result
}
function makeLayer(ctx,T){
 const canvas=document.createElement('canvas'),out=canvas.getContext('2d')
 const model=new T.Matrix4(),instance=new T.Matrix4(),view=new T.Matrix4()
 const color=new T.Color(),vertex=new T.Color(),tint=new T.Color(),light=new T.Vector3(-.44,.72,.54).normalize()
 const clip=new T.Matrix4(),frustum=new T.Frustum(),oldClip=new T.Matrix4()
 const fixed=[],motion=[],bound=new T.Sphere()
 let retained=[],oldPixels,oldZ
 let frame,zBuffer,vertices=new Float32Array(512*6),pixels=256000
 function render(stage,camera){
  const start=performance.now()
  const scale=Math.min(1,Math.sqrt((stage.roomDetail?1150000:pixels)/(ctx.canvas.width*ctx.canvas.height)))
  const w=Math.max(2,Math.round(ctx.canvas.width*scale)),h=Math.max(2,Math.round(ctx.canvas.height*scale))
  if(w!==canvas.width||h!==canvas.height||!frame){
   canvas.width=w;canvas.height=h
   frame=out.createImageData(w,h)
   zBuffer=new Float32Array(w*h);oldPixels=null;oldZ=null;retained=[]
  }
  const bytes=frame.data,P=camera.projectionMatrix.elements
  bytes.fill(0);zBuffer.fill(0)
  const ox=w*(1-P[8])*.5,oy=h*(1+P[9])*.5,fx=w*P[0]*.5,fy=-h*P[5]*.5
  const mesh=(geom,mat,transform,instanceColor)=>{
   const a=geom.attributes.position,count=a.count
   if((count+2)*6>vertices.length)vertices=new Float32Array((count+2)*6)
   const v=vertices,e=transform.elements
   let left=w,right=0,top=h,bottom=0
   for(let i=0,k=0;i<count;i++,k+=6){
    const x=a.getX(i),y=a.getY(i),z=a.getZ(i)
    const X=x*e[0]+y*e[4]+z*e[8]+e[12],Y=x*e[1]+y*e[5]+z*e[9]+e[13],Z=x*e[2]+y*e[6]+z*e[10]+e[14]
    const iz=Z<-camera.near?-1/Z:0
    const px=ox+fx*X*iz,py=oy+fy*Y*iz
    v[k]=px;v[k+1]=py;v[k+2]=iz;v[k+3]=X;v[k+4]=Y;v[k+5]=Z
    left=Math.min(left,px);right=Math.max(right,px);top=Math.min(top,py);bottom=Math.max(bottom,py)
   }
   if(left>=w||right<=0||top>=h||bottom<=0)return
   const indices=geom.index?.array
   const total=indices?.length||count,mats=Array.isArray(mat)
   const print=mat.userData?.printedCase&&silkScreen(mat)
   let prev,red=0,green=0,blue=0
   for(let t=0,tail=null;t<total;t+=tail?0:3){
    let A=(indices?indices[t]:t)*6,B=(indices?indices[t+1]:t+1)*6,C=(indices?indices[t+2]:t+2)*6
    const vertexIndex=A/6
    if(tail){A=tail[0];B=tail[2];C=tail[3];tail=null}
    else if(!v[A+2]||!v[B+2]||!v[C+2]){
     if(!stage.isScene||geom.type!=='BoxGeometry'||!(v[A+2]||v[B+2]||v[C+2]))continue
     const cut=clipNear(v,count*6,A,B,C,camera.near,ox,oy,fx,fy)
     A=cut[0];B=cut[1];C=cut[2]
     if(cut.length===4)tail=cut
    }
    const iz=v[A+2],jz=v[B+2],kz=v[C+2]
    const ax=v[A],ay=v[A+1],bx=v[B],by=v[B+1],cx=v[C],cy=v[C+1]
    const ux=bx-ax,uy=by-ay,vx=cx-ax,vy=cy-ay
    const det=ux*vy-uy*vx
    if(Math.abs(det)<.01)continue
    const x0=Math.max(0,Math.floor(Math.min(ax,bx,cx))),x1=Math.min(w-1,Math.ceil(Math.max(ax,bx,cx)))
    const y0=Math.max(0,Math.floor(Math.min(ay,by,cy))),y1=Math.min(h-1,Math.ceil(Math.max(ay,by,cy)))
    if(x1<x0||y1<y0)continue
    const m=mats?mat[geom.groups.find(g=>t>=g.start&&t<g.start+g.count)?.materialIndex||0]:mat
    if(!m?.visible||m.opacity<.49)continue
    const rgb=m.vertexColors&&geom.attributes.color
    if(m!==prev||rgb){
     color.copy(m.color||{r:.41,g:.45,b:.47})
     if(instanceColor)color.multiply(instanceColor)
     if(rgb)color.multiply(vertex.fromBufferAttribute(rgb,vertexIndex))
     if(m.userData?.finishColor!=null)color.setHex(m.userData.finishColor)
     else if(stage.isScene&&m.map&&color.r>1)color.setHex(color.r>2?0xd4cab7:0x9d9384)
     color.convertLinearToSRGB()
     red=13+color.r*227;green=17+color.g*227;blue=21+color.b*227;prev=m
    }
    const ex=v[B+3]-v[A+3],ey=v[B+4]-v[A+4],ez=v[B+5]-v[A+5]
    const gx=v[C+3]-v[A+3],gy=v[C+4]-v[A+4],gz=v[C+5]-v[A+5]
    const nx=ey*gz-ez*gy,ny=ez*gx-ex*gz,nz=ex*gy-ey*gx
    const amp=(det<0?1:-1)/Math.sqrt(nx*nx+ny*ny+nz*nz+1e-22)
    const lambert=(nx*light.x+ny*light.y+nz*light.z)*amp
    const shine=Math.pow(Math.max(0,(-.23*nx+.39*ny+.89*nz)*amp),18)*(16+32*(m.metalness||0))
    const floor=m.userData?.floorFinish,cells=m.userData?.pv,uv=(cells||floor||print)&&geom.attributes.uv
    const f=m.isMeshBasicMaterial?1:.73+.28*lambert+.12*Math.max(0,nz*amp)
    const r=red*f+shine,g=green*f+shine,b=blue*f+shine
    const dx1=vy/det,dx2=-uy/det,dy1=-vx/det,dy2=ux/det
    let row1=(x0+.5-ax)*dx1+(y0+.5-ay)*dy1,row2=(x0+.5-ax)*dx2+(y0+.5-ay)*dy2
    for(let y=y0;y<=y1;y++,row1+=dy1,row2+=dy2){
     let u=row1,s=row2,j=y*w+x0
     for(let x=x0;x<=x1;x++,j++,u+=dx1,s+=dx2){
      if(u<0||s<0||u+s>1)continue
      const d=iz+(jz-iz)*u+(kz-iz)*s
      if(d<zBuffer[j])continue
      if(!print)zBuffer[j]=d
      const k=j*4
      if(uv){
       const a0=(1-u-s)*iz,b0=u*jz,c0=s*kz
       const U=(uv.getX(A/6)*a0+uv.getX(B/6)*b0+uv.getX(C/6)*c0)/d-.5
       const V=(uv.getY(A/6)*a0+uv.getY(B/6)*b0+uv.getY(C/6)*c0)/d-.5
       if(print){
        const x=Math.min(print.width-1,Math.max(0,Math.floor((U+.5)*print.width)))
        const y=Math.min(print.height-1,Math.max(0,Math.floor((.5-V)*print.height)))
        const index=4*(y*print.width+x),alpha=print.data[index+3]/255
        if(!alpha)continue
        for(let c=0;c<3;c++)bytes[k+c]+=alpha*(print.data[index+c]-bytes[k+c])
       }else if(floor){
        const wood=floor==='plank',row=(V+.5)*(wood?12:4),j=Math.floor(row)
        const col=(U+.5)*(wood?2:4)+(wood?(j*5%9)/9:0),i=Math.floor(col)
        const seam=Math.abs(col-Math.round(col))<(wood?.004:.012)||Math.abs(row-Math.round(row))<(wood?.026:.012)
        const light=(((j*19+i*11)%13)-6)*(wood?1.64:.73)-(seam?24:0)
        bytes[k]=r+light;bytes[k+1]=g+light;bytes[k+2]=b+light
       }else{
        const row=(V+.5)*cells.rows,col=(U+.5)*cells.cols
        const seam=Math.abs(col-Math.round(col))<.010||Math.abs(row-Math.round(row))<.007
        const refl=(cells.back?7:13)+21*(.5-U)*(.5+V)-8*seam+shine*.31
        bytes[k]=cells.base[0]+refl;bytes[k+1]=cells.base[1]+refl;bytes[k+2]=cells.base[2]+refl*1.35
       }
      }else{
       bytes[k]=r;bytes[k+1]=g;bytes[k+2]=b
      }
      bytes[k+3]=255
     }
    }
   }
  }
  clip.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse)
  frustum.setFromProjectionMatrix(clip)
  fixed.length=0;motion.length=0
  stage.traverseVisible((obj,installed)=>{
   if(!obj.isMesh||!obj.geometry.attributes.position||!frustum.intersectsObject(obj))return
   if(obj.material?.transparent&&obj.material?.map&&!obj.material.depthWrite&&stage.isScene&&!obj.material.userData.printedCase)return
   if(installed===true||obj.staticRoof||obj.material?.userData?.pv)fixed.push(obj)
   else motion.push(obj)
  })
  const paint=obj=>{
   model.multiplyMatrices(camera.matrixWorldInverse,obj.matrixWorld)
   if(!obj.isInstancedMesh)return mesh(obj.geometry,obj.material,model)
   if(obj.staticRoof&&!obj.geometry.boundingSphere)obj.geometry.computeBoundingSphere()
   for(let i=0;i<obj.count;i++){
    obj.getMatrixAt(i,instance)
    if(obj.staticRoof&&!frustum.intersectsSphere(bound.copy(obj.geometry.boundingSphere)
     .applyMatrix4(instance).applyMatrix4(obj.matrixWorld)))continue
    if(obj.instanceColor)obj.getColorAt(i,tint)
    mesh(obj.geometry,obj.material,view.multiplyMatrices(model,instance),obj.instanceColor?tint:null)
   }
  }
  // Facing cells and stationary tiles can cover the entire screen. Reuse
  // their depth test. Moving tiles, tools and clips always get a fresh pass.
  if(fixed.length){
   if(oldPixels&&oldClip.equals(clip)&&fixed.length===retained.length&&fixed.every((o,i)=>
      o.id===retained[i].id&&retained[i].version===o.instanceMatrix?.version&&retained[i].pose.equals(o.matrixWorld))){
    bytes.set(oldPixels);zBuffer.set(oldZ)
   }else{
    fixed.forEach(paint)
    oldClip.copy(clip)
    retained=fixed.map(o=>({id:o.id,pose:o.matrixWorld.clone(),version:o.instanceMatrix?.version}))
    oldPixels??=new Uint8ClampedArray(bytes.length)
    oldZ??=new Float32Array(zBuffer.length)
    oldPixels.set(bytes);oldZ.set(zBuffer)
   }
  }
  motion.forEach(paint)
  out.putImageData(frame,0,0)
  ctx.drawImage(canvas,0,0,ctx.canvas.width,ctx.canvas.height)
  // Back off immediately on older integrated chips. The control panel remains native resolution.
  if(!stage.roomDetail&&performance.now()-start>35&&pixels>112000&&!fixed.length)pixels=Math.max(112000,pixels*.8)
 }
 return render
}
export function assemblyView(ctx,T,stage,camera){
 if(!layers.has(ctx))layers.set(ctx,makeLayer(ctx,T))
 layers.get(ctx)(stage,camera)
}
