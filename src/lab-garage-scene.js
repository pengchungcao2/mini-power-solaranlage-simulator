// Optional EV in the comparison plot. Metres, +Z to the street.
// No electrical or driving calculations live in this visual layer.
import * as T from 'three'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
const {PI,sin,cos,abs,min,max,sqrt,hypot}=Math
const deg=PI/180,clamp=T.MathUtils.clamp,sides=[-1,1]
const point=(x,y,z)=>new T.Vector3(x,y,z)
const box=(x,z,w,d)=>({x,z,w,d})
const overlap=(a,b,gap=.035)=>abs(a.x-b.x)<(a.w+b.w)*.5+gap&&abs(a.z-b.z)<(a.d+b.d)*.5+gap
function footprint(o,w=o.w||.5,d=o.d||.45){
 const t=(o.yaw||0)*deg,c=abs(cos(t)),s=abs(sin(t))
 return box(o.x,o.z,w*c+d*s,w*s+d*c)
}
function occupied(plan){
 const obstacles=[...(plan.fences||[]).map(o=>footprint(o)),box(0,6,1.93,12)]
 if(plan.house.type==='duplex'){
  const w=plan.house.width,n=min(9,max(1,2*Math.floor(w/5.6)+1))
  if(n>=5)obstacles.push(box(2*w/(n+.22),1.01,2.1,2.04))
 }
 for(const a of plan.objects||[])if(a.y<2)obstacles.push(footprint(a))
 for(const a of [plan.device,plan.outlet,plan.battery,plan.rig?.second,plan.rig?.third,plan.rig?.box]){
  if(a&&a.y<2)obstacles.push(footprint(a,max(.55,a.w||0),max(.48,a.d||0)))
 }
 for(const p of plan.panels){
  if(p.y-.5*p.h*abs(sin(deg*p.tilt))<2)
   obstacles.push(footprint(p,p.w+.27,p.h*abs(cos(deg*p.tilt))+.29))
 }
 for(const wire of plan.wires||[]){
  for(let i=1;i<wire.points.length;i++){
   const a=wire.points[i-1],b=wire.points[i]
   if(min(a.y,b.y)>1.93)continue
   const n=max(1,Math.ceil(hypot(a.x-b.x,a.z-b.z)/.23))
   for(let j=0;j<=n;j++)obstacles.push(box(a.x+(b.x-a.x)*j/n,a.z+(b.z-a.z)*j/n,.15,.15))
  }
 }
 return obstacles
}
// Match the façade cadence in lab-estate-building. Reserve space for the
// cable hanger, both shutters, frame, doorway and the zinc rainwater pipe.
function gaps(h,front,width){
 const n=min(9,max(1,2*Math.floor(width/5.6)+1)),span=width/(n+.22)
 const single=h.type==='bungalow',unit=h.type==='apartment'
 const opening=min(span*.77,single?2.39:unit?1.64:1.41)
 const spaces=[]
 let lo=-width*.5+.53
 const add=hi=>{
  if(hi>=lo)spaces.push((lo+hi)*.5)
  if(hi-lo>.65)spaces.push(lo,hi)
 }
 for(let k=-(n-1)/2;k<=(n-1)/2;k++){
  const door=front&&(!k||h.type==='duplex'&&k===2)
  const shutter=front&&!unit&&!single&&k!==0&&span>2.58
  const inset=(door?.99:shutter?.896*opening:opening*.5+.096)+.259
  add(span*k-inset)
  lo=span*k+inset
 }
 add(width*.5-.53)
 return spaces
}
export function garageLayout(plan){
 const h=plan.house,w=h.width,d=h.depth,blocks=occupied(plan)
 const poses=[[0,0,0,w],[90,w*.5,-d*.5,d],[-90,-w*.5,-d*.5,d],[180,0,-d,w]]
 let chosen=null,best=Infinity
 function test(x,z,yaw,side,back,cost,screen=false,offset=0){
  const c=Math.round(cos(deg*yaw)),s=Math.round(sin(deg*yaw))
  const toWorld=(u,v,a,b)=>box(x+c*side*u+s*v,z-s*side*u+c*v,abs(c)*a+abs(s)*b,abs(c)*b+abs(s)*a)
  const bay=toWorld(-1.39-offset,back+2.55,2.77,5.1)
  const wall=screen?toWorld(0,-.04,.91,.59):toWorld(0,.15,.50,.31)
  const lead=toWorld(-.143-offset*.5,.54+back*.5,.76+offset,back+1.12)
  if(blocks.some(q=>overlap(q,bay)||overlap(q,wall)||overlap(q,lead)))return
  for(const f of plan.fences||[]){
   if(abs(sin((f.yaw||0)*deg))>.99&&abs(f.x)>w*.5&&abs(bay.x)+bay.w*.5>=abs(f.x))return
   if(abs(cos((f.yaw||0)*deg))>.99&&f.z>0&&bay.z+bay.d*.5>=f.z)return
  }
  if(plan.site==='balcony'&&h.deckY<2.1&&overlap(box(0,h.deckDepth/2,h.deckWidth,h.deckDepth),bay))return
  if(cost<best){
   best=cost;chosen={x,z,yaw,side,back,bay,wall,lead,screen,offset}
  }
 }
 for(const [yaw,x0,z0,width] of poses){
  for(const u of gaps(h,yaw===0,width))for(const side of [1,-1]){
   const x=x0+cos(yaw*deg)*u,z=z0-sin(yaw*deg)*u
   const penalty=(yaw===0?0:yaw===180?70:35)+(side<0?1:0)+abs(u-side*1.39)*.5
   test(x,z,yaw,side,yaw===0?1.08:.32,penalty)
   if(yaw===0)test(x,z,yaw,side,1.08,penalty+12,false,1.2)
  }
  if(best<28)break
 }
 // Dense imported plots may have no uninterrupted wall. Try a short, detached
 // mounting wall on an open section of the plot before giving up the 3D bay.
 if(!chosen){
  for(const z of [1.32,3.8,5.6])for(const x of [1.49,2.96,4.56,6.16]){
   for(const side of [1,-1])test(-side*x,z,0,side,.37,100+z+x,true)
  }
 }
 return chosen
}

// Bake fixed details into vertex-coloured buffers once for the three houses.
// Smooth normals survive the merge, including wheel rims and glass curvature.
class Surface {
 constructor(){this.xyz=[];this.norm=[];this.rgb=[]}
 add(g,col,x=0,y=0,z=0,rx=0,ry=0,rz=0){
  if(rx)g.rotateX(rx)
  if(ry)g.rotateY(ry)
  if(rz)g.rotateZ(rz)
  const p=g.attributes.position,n=g.attributes.normal,index=g.index,c=new T.Color(col)
  for(let i=0;i<(index?.count||p.count);i++){
   const j=index?index.getX(i):i
   this.xyz.push(p.getX(j)+x,p.getY(j)+y,p.getZ(j)+z)
   this.norm.push(n.getX(j),n.getY(j),n.getZ(j));this.rgb.push(c.r,c.g,c.b)
  }
 }
 box(col,x,y,z,w,h,d,r=0,angle=0){
  this.add(r?new RoundedBoxGeometry(w,h,d,1,r):new T.BoxGeometry(w,h,d),col,x,y,z,0,0,angle)
 }
 tube(col,r,points,n=0,round=6){
  const path=new T.CatmullRomCurve3(points.map(([x,y,z])=>point(x,y,z)))
  this.add(new T.TubeGeometry(path,n||max(5,points.length*2),r,round),col)
 }
 skin(color,rows,invert=false){
  const xyz=[],idx=[],m=rows[0].length
  for(const [i,row] of rows.entries())for(const [j,v] of row.entries()){
   xyz.push(...v)
   if(j&&i){
    const b=i*m+j,a=b-m
    if(invert)idx.push(a-1,a,b-1,b-1,a,b)
    else idx.push(a-1,b-1,a,a,b-1,b)
   }
  }
  const g=new T.BufferGeometry()
  g.setAttribute('position',new T.Float32BufferAttribute(xyz,3));g.setIndex(idx);g.computeVertexNormals()
  this.add(g,color)
 }
 geometry(){
  const g=new T.BufferGeometry()
  for(const [name,arr] of [['position',this.xyz],['normal',this.norm],['color',this.rgb]]){
   g.setAttribute(name,new T.Float32BufferAttribute(arr,3))
  }
  g.computeBoundingSphere()
  return g
 }
}
const sample=(n,f)=>Array.from({length:n+1},(_,i)=>f(i/n))
const black=0x121921,rubber=0x1b1e20,silver=0xb9c6cb,paint=0x4e8d9f,deep=0x315e6e
const tyreY=.349,axles=[-1.355,1.385]
// Longitudinal stations: length, half-width, shoulder, roof and half-roof.
// Original five-door compact, four full wheel openings and short overhangs.
const stations=[
 [-2.145,.642,.825,.881,.54],[-2.064,.798,.925,1.006,.69],
 [-1.854,.883,1.011,1.169,.723],[-1.55,.91,1.013,1.407,.687],
 [-1.15,.914,.998,1.518,.658],[-.62,.908,.968,1.555,.657],
 [0,.902,.941,1.54,.642],[.435,.91,.922,1.463,.644],
 [.838,.912,.893,1.226,.668],[1.252,.915,.852,.987,.704],
 [1.63,.90,.802,.899,.714],[1.93,.84,.739,.817,.642],
 [2.095,.745,.696,.752,.595],[2.16,.602,.668,.708,.535]
]
function profile(z){
 let i=0
 while(i<stations.length-2&&stations[i+1][0]<z)i++
 const a=stations[i],b=stations[i+1],u=stations[max(0,i-1)],v=stations[min(i+2,stations.length-1)]
 const dz=b[0]-a[0],t=clamp((z-a[0])/dz,0,1),k=1-t
 return a.map((q,j)=>q*k*k*(1+2*t)+b[j]*t*t*(1+2*k)+t*k*dz*(
  k*(b[j]-u[j])/(b[0]-u[0])-t*(v[j]-q)/(v[0]-a[0])))
}
const arch=z=>{
 const d=min(...axles.map(c=>abs(c-z)))
 return d<.39?tyreY+sqrt(.39*.39-d*d):.186
}
const sections=[[.923,0],[.972,.061],[.981,.136],[.964,.22],[.984,.5],[1,.747],
 [1.01,.851],[1.003,.889],[.984,.934],[.953,1]]
function sidePoint(z,t,s,extra=0){
 const [,w,h]=profile(z),y=arch(z)
 let j=0
 while(j<sections.length-2&&sections[j+1][1]<t)j++
 const [a,u]=sections[j],[b,v]=sections[j+1]
 const r=a+(t-u)*(b-a)/(v-u)
 return [s*(w*r+extra),y+t*(h-y),z]
}
function bodywork(shell,glazing,parts,plates){
 const zs=[...new Set([...sample(56,t=>-2.145+t*4.305),...axles.flatMap(c=>sample(22,t=>c-.389*cos(t*PI))),...stations.map(a=>a[0])])].sort((a,b)=>a-b)
 const roof=(z,u,lift=0)=>{
  const [,w,h,top,rx]=profile(z)
  const hood=clamp(min((z-1.11)*4,(2.16-z)*4),0,1)
  return [rx*u,top-(top-h)*.102*u*u+lift+hood*.027*Math.exp(-((abs(u)-.79)**2)/.022),z]
 }
 const sidePane=(z,t,s,gap=0)=>{
  const [,w,h,top,rx]=profile(z)
  return [s*(w*.953+(rx-w*.953)*t+.019*sin(t*PI)+gap),h+(top-h)*.898*t,z]
 }
 shell.skin(paint,zs.map(z=>sample(12,t=>roof(z,t*2-1))))
 for(const s of sides){
  shell.skin(paint,zs.map(z=>sections.map(([,t])=>sidePoint(z,t,s))),s===1)
  shell.skin(paint,zs.map(z=>sample(6,t=>sidePane(z,t,s))),s===1)
  const sideGlass=(u,t)=>{
   const a=-1.738+.31*t+.039*cos(t*PI),b=1.177-.823*t
   return sidePane(a+u*(b-a),.045+t*.89,s,.012)
  }
  glazing.skin(0x122432,sample(30,u=>sample(7,t=>sideGlass(u,t))),s===1)
  for(const t of [0,1])parts.tube(t?black:silver,.013,sample(24,u=>sideGlass(u,t)),26)
  for(const u of [0,1])parts.tube(black,.017,sample(10,t=>sideGlass(u,t)),12)
  for(const [b,r] of [[-1.11,.031],[-.256,.057],[.914,.014]]){
   parts.tube(black,r,sample(6,t=>sidePane(b-.083*t,.05+t*(b>.8?.24:.88),s,.019)),7)
  }
  // Sills and panel gaps follow the beltline and stop at the wheel wells.
  parts.tube(black,.041,[[-.865*s,.205,-.967],[-.879*s,.196,-.3],[-.875*s,.202,.97]],7)
  parts.tube(0x78848c,.008,sample(14,t=>sidePoint(-.932+t*1.86,.107,s,.006)),15)
  for(const z of [-1.105,-.23,.846]){
   parts.tube(0x1e363e,.0047,sample(25,t=>sidePoint(z+(1-t)*(z<-1?.295:.049),t,s,.001)),26)
  }
  for(const z of [-.912,-.033]){
   const [,w,h]=profile(z)
   parts.box(0x293f47,s*w*1.007,h-.089,z,.019,.033,.183,.009)
  }
  for(const z of axles){
   parts.add(new T.CylinderGeometry(.376,.376,.12,32),black,s*.743,tyreY+.026,z,0,0,PI/2)
   parts.tube(0x27343a,.024,[[s*.886,.19,z-.385],...sample(30,t=>{
    const a=PI*(1-t),u=z+.389*cos(a)
    return [s*profile(u)[1]*.997,tyreY+.39*sin(a),u]
   }),[s*.885,.19,z+.383]],34,6)
  }
  parts.tube(black,.023,[[s*.857,.957,.815],[s*.972,.991,.801],[s*1.025,1.008,.788]],5)
  parts.add(new T.SphereGeometry(1,12,6).scale(.116,.065,.09),black,s*1.015,1.026,.79)
  shell.add(new T.SphereGeometry(1,12,6,0,PI*2,0,PI*.49).scale(.117,.067,.093),paint,s*1.015,1.032,.79)
  glazing.add(new T.SphereGeometry(1,10,5).scale(.097,.046,.017),0x445861,s*1.015,1.026,.724)
 }
 // Panoramic roof and windscreen, outlined by the body-colour A pillars.
 glazing.skin(0x142533,sample(46,u=>sample(12,t=>roof(-1.885+3.095*u,(2*t-1)*.988,.009))))
 for(const z of [-1.464,.394,1.203])parts.tube(black,.012,sample(10,t=>roof(z,t*1.93-.965,.015)),12)
 for(const s of sides)parts.tube(black,.013,sample(32,t=>roof(-1.885+3.095*t,.989*s,.009)),35)
 for(const s of sides){
  parts.tube(black,.009,sample(8,t=>roof(1.165-.035*t,s*.433+t*.411-.221,.014)),10)
  parts.tube(0x2d5663,.005,sample(14,t=>roof(1.218+t*.878,s*(.959-.101*t),.002)),14)
 }
 shell.box(paint,0,1.431,-1.567,1.374,.042,.18,.019)
 parts.box(black,0,1.405,-1.601,1.374,.031,.13,.012)
 parts.box(0x912233,0,1.403,-1.672,.766,.018,.014)
 shell.box(deep,0,.346,.012,1.618,.285,3.884,.105)
 parts.box(black,0,.188,0,1.67,.094,3.85,.042)
 for(const s of sides){
  const z=s===1?2.16:-2.145
  const rows=sections.map(([,t])=>sample(12,q=>{
   const [x,y]=sidePoint(z,t,1),u=q*2-1
   return [x*u,y,z+s*.029*(1-u*u)*sin(PI*t)]
  }))
  rows.push(sample(12,q=>roof(z,q*2-1)))
  shell.skin(paint,rows,s===1)
  const lamps=(q,a,thickness)=>{
   const f=clamp((a-.55)/.45,0,1),u=1-(1-f)**1.22
   const v=profile(z)[2]
   const pos=z-s*u*(s>0?.355:.328)
   const [x]=sidePoint(pos,s>0?.84:.835,1)
   const px=a<.55?x*a/.55:x
   const level=v-.076+.012*min(a/.55,1)**2+u*(s>0?.126:.134)
   const turn=clamp(f*3,0,1)
   return [q*(px+turn*(thickness-.009)),level,pos+s*(1-turn)*(thickness+.003)]
  }
  for(const q of sides){
   parts.tube(black,.026,sample(24,t=>lamps(q,t,.006)),28)
   parts.tube(s>0?0xc0dadf:0xb61022,.0085,sample(24,t=>lamps(q,t,.031)),28)
   const lens=(t,b,offset)=>{
    const [x,y,z]=lamps(q,.316+t*.676,offset)
    return [x,y-b*(.09*sin(PI*t)**.52+.009)+.017,z]
   }
   parts.skin(s>0?0x283642:0x781b25,sample(20,t=>sample(4,b=>lens(t,b,.024))),s*q<0)
   for(const b of [.056,.824]){
    parts.tube(s>0?0xe1f2f3:0xdc203a,.011,sample(18,t=>lens(t,b,.035)),24)
   }
   parts.add(new T.BoxGeometry(.128,.207,.052),black,.681*q,.335,s*2.102,0,.52*s*q,.155*q)
   parts.add(new T.BoxGeometry(.018,.181,.017),0x63767b,.705*q,.329,s*2.124,0,.52*s*q,.155*q)
  }
  parts.box(black,0,.276,s*2.151,1.115,.144,.069,.032)
  parts.box(black,0,.191,s*2.117,1.227,.047,.124,.021)
  for(const y of [.237,.267,.297,.327])parts.box(0x445159,0,y,s*2.188,1.069,.01,.014)
  parts.box(black,0,.452,s*2.177,.552,.149,.032,.011)
  parts.box(0xe5e8e4,0,.452,s*2.196,.509,.108,.012)
  plates.box(0x234880,-.229*s,.452,s*2.204,.047,.108,.006)
  const alphabet=['101111111101101','110101110100100','111100110100111','101101101101010','110001010100111','101101111001001','111100110100111']
  alphabet.forEach((code,i)=>{
   const left=-.185+.051*i+(i>=2?.03:0)+(i>=4?.024:0)
   for(let j=0;j<15;j++)if(code[j]==='1')plates.box(0x1f282d,(left+.012*(j%3))*s,.48-.014*Math.floor(j/3),s*2.205,.012,.014,.005)
  })
 }
}
function wheels(p){
 for(const s of sides)for(const z of axles){
  const wheel=(r,x,w,c)=>p.add(new T.CylinderGeometry(r,r,w,32),c,s*x,tyreY,z,0,0,PI/2)
  wheel(.343,.788,.195,rubber)
  p.add(new T.TorusGeometry(.298,.047,8,36),0x212327,.876*s,tyreY,z,0,PI*.5)
  for(const [r,x,c] of [[.259,.903,0x15181c],[.237,.91,silver],[.221,.912,black],[.166,.915,0x71777a]]){
   wheel(r,x,.014,c)
  }
  for(let i=0;i<5;i++){
   const spoke=(a,b,r0,r1,delta,x,c)=>{
    const polar=(t,r)=>[s*x,tyreY+cos(t)*r,z+sin(t)*r]
    p.skin(c,[[polar(a,r0),polar(b,r0)],[polar(a+delta,r1),polar(b+delta,r1)]],s<0)
   }
   const a=2*PI*i/5
   spoke(a-.32,a+.44,.043,.224,.16,.924,0x27323a)
   spoke(a-.32,a+.02,.043,.224,.16,.927,0xb7c2c6)
   spoke(a+.08,a+.16,.043,.224,.25,.928,0x84949b)
  }
  wheel(.068,.928,.011,black);wheel(.041,.936,.008,silver)
 }
}

function finish(glass=false){
 const m=new T.MeshStandardMaterial({vertexColors:true,metalness:glass?.29:.32,roughness:glass?.17:.31,side:T.DoubleSide})
 // A soft sky and hedgerow response moves with the curved normals. No second
 // scene, per-frame cube capture or external environment data is required.
 m.customProgramCacheKey=()=>glass?'lab-ev-window':'lab-ev-body'
 m.onBeforeCompile=shader=>{
  shader.fragmentShader=shader.fragmentShader.replace('#include <opaque_fragment>',`
   vec3 viewEV=normalize(vViewPosition);
   vec3 dirEV=reflect(-viewEV,normal)*mat3(viewMatrix);
   float kEV=pow(1.-saturate(dot(viewEV,normal)),3.);
   float border=.138+.043*sin(dirEV.x*21.)+.029*cos(dirEV.z*35.)+.012*cos(dirEV.x*68.);
   float horizon=smoothstep(border-.029,border+.029,dirEV.y);
   float underEV=smoothstep(-.4,.08,dirEV.y);
   vec3 landEV=mix(vec3(.118,.133,.125),vec3(.023,.037,.036),underEV);
   vec3 shine=mix(landEV,mix(vec3(.75,.85,.96),vec3(.20,.39,.66),smoothstep(.09,.95,dirEV.y)),horizon);
   float daylightEV=clamp(length(irradiance)*.34,.12,1.);
   shine+=vec3(.22,.24,.25)*smoothstep(.85,1.,sin(dirEV.z*5.+dirEV.x*4.))*smoothstep(.15,.43,dirEV.y);
   outgoingLight+=shine*daylightEV*`+(glass?'(.147+.46*kEV)':'(.105+.32*kEV)')+`;
   #include <opaque_fragment>
  `)
 }
 return m
}
const fixed=(parent,g,m,cast=true)=>{
 const mesh=new T.Mesh(g,m)
 mesh.castShadow=cast;mesh.receiveShadow=true;parent.add(mesh)
 return mesh
}
function group(parent,name,x=0,y=0,z=0){
 const g=new T.Group();g.name=name;g.position.set(x,y,z);parent.add(g);return g
}
function decalTexture(shadow){
 if(typeof document==='undefined')return null
 const canvas=document.createElement('canvas'),n=shadow?128:512
 canvas.width=canvas.height=n
 const ctx=canvas.getContext('2d'),image=ctx.createImageData(n,n)
 let seed=5
 const random=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
 for(let y=0;y<n;y++)for(let x=0;x<n;x++){
  const at=(y*n+x)*4
  if(shadow){
   const d=(abs(x/64-1)**4+abs(y/64-1)**4)**.25
   const a=clamp((1-d)*2.46,0,1)
   image.data.set([15,20,20,190*a*a*(3-2*a)],at)
  }else{
   const u=(x/64+Math.floor(y/16)*.5)%1,v=(y/16)%1
   const tone=143+24*random()+8*sin(Math.floor(y/16)*1.6+Math.floor(x/64+y/32)*6.92)
   const k=u<.018||v<.043?tone*.56:u<.032||v<.09?tone*1.08:tone
   image.data.set([k,k-.9,k-5,255],at)
  }
 }
 ctx.putImageData(image,0,0)
 const map=new T.CanvasTexture(canvas);map.colorSpace=T.SRGBColorSpace;map.anisotropy=4
 return map
}
let cache
function library(){
 if(cache)return cache
 const shell=new Surface(),glass=new Surface(),parts=new Surface(),unit=new Surface(),loop=new Surface(),plates=new Surface()
 bodywork(shell,glass,parts,plates);wheels(parts)
 // Rounded enclosure with a separate weather lip, inset face and lower
 // cable gland. All decorative dimensions are for the visual model only.
 unit.box(black,0,1.32,.049,.309,.434,.093,.037)
 unit.box(0xd8dcd9,0,1.32,.127,.35,.484,.154,.055)
 unit.box(0x253139,0,1.32,.182,.316,.449,.096,.043)
 unit.box(0x101c23,0,1.37,.231,.23,.139,.009,.004)
 unit.box(0x9ca5a2,0,1.193,.233,.041,.039,.009,.004)
 unit.box(black,0,1.066,.138,.074,.071,.061,.018)
 unit.box(black,.196,1.271,.112,.071,.123,.082,.021)
 unit.tube(0x535f64,.013,[[0,1.14,.049],[0,.86,.036],[0,.49,.036],[0,.26,.061],[0,.071,.061]],9)
 for(const y of [.76,.35])unit.box(0x92999c,0,y,.041,.046,.026,.043)
 // Holstered when the car has left. The coil rests on the housing.
 const coil=sample(70,u=>{
  const a=PI*(1.025+u*4.58)
  return [.195*sin(a),1.179+.409*cos(a),.105+u*.061]
 })
 loop.tube(0x142127,.016,[[0,1.059,.138],[0,.906,.144],...coil,[.226,.995,.19],[.24,1.168,.181]],80)
 loop.tube(black,.037,[[.238,1.13,.185],[.241,1.211,.203],[.209,1.28,.148]],7)
 loop.box(0xb9c7ce,.231,1.23,.193,.052,.086,.051,.014)
 const paved=decalTexture(false),shade=decalTexture(true)
 const details=new T.MeshStandardMaterial({vertexColors:true,roughness:.59,side:T.DoubleSide})
 const floor=new T.MeshStandardMaterial({color:paved?0xf9fafc:0x9b9b94,roughness:.88,map:paved,bumpMap:paved,bumpScale:.0018})
 const under=new T.MeshBasicMaterial({map:shade,transparent:true,opacity:.91,depthWrite:false,toneMapped:false})
 const plane=new T.PlaneGeometry(1,1).rotateX(-PI/2)
 cache={shell:shell.geometry(),glass:glass.geometry(),parts:parts.geometry(),unit:unit.geometry(),loop:loop.geometry(),
  plane,plates:plates.geometry(),paint:finish(),window:finish(true),details,floor,under,cords:new Map()}
 return cache
}
function connection(back,offset){
 const ref=library(),key=back+offset
 if(ref.cords.has(key))return ref.cords.get(key)
 const lead=new Surface(),z=back+2.55-1.42
 const end=[-.257,.744,z]
 // Origin is the car's plug. A shifted bay uses a longer diagonal drape.
 lead.tube(0x14232a,.0175,[[offset,1.057,.138],[offset,.935,.149],[offset*.92-.008,.806,.32],
   [offset*.75-.023,.67,.67],[offset*.55-.04,.515,1.02],[offset*.27-.078,.325,z*.83],
   [-.157,.421,z-.056],[-.211,.588,z],end],32,8)
 lead.box(0x18272d,-.479,.873,z,.061,.173,.188,.027)
 lead.box(0x9aacb7,-.467,.975,z,.114,.019,.182,.008)
 lead.tube(black,.054,[[-.495,.873,z],[-.354,.873,z],[-.305,.848,z],[-.259,.733,z]],11,9)
 lead.tube(0xc3ccd1,.043,[[-.362,.894,z],[-.306,.871,z],[-.264,.792,z]],8,8)
 lead.tube(black,.026,[end,[-.243,.688,z]],4)
 const geo=lead.geometry()
 ref.cords.set(key,geo);return geo
}
function lights(root,ref){
 const status=new T.MeshBasicMaterial({color:0x77c8ff,toneMapped:false})
 status.userData.weatherSkip=true
 const bar=new T.BoxGeometry(.185,.021,.014)
 const light=fixed(root,bar,status,false);light.position.set(0,1.376,.241);light.name='Ladestatus'
 const port=fixed(root,bar,status,false);port.name='Ladebuchse'
 port.scale.set(.34,.55,.72);port.rotation.y=PI/2
 port.position.set(-.442-ref.offset,.935,ref.back+1.13)
 const glow=new T.MeshBasicMaterial({color:0x72fec6,transparent:true,opacity:0,depthWrite:false,blending:T.AdditiveBlending})
 const halo=fixed(root,bar,glow,false);halo.position.copy(light.position);halo.scale.set(1.19,3.8,.72)
 return {update(away,watts,outage,night,t){
  const pulse=.5+.5*sin(t*3.1)
  const loading=!away&&watts>.5&&!outage
  status.color.setHex(outage?0x1d282c:away?0x8db6ce:loading?0x50ffab:0x4ab6ff)
  if(loading)status.color.multiplyScalar(.72+.28*pulse)
  port.visible=!away&&!outage
  glow.color.copy(status.color)
  glow.opacity=outage?0:(.065+.16*night)*(loading?.6+.4*pulse:.56)
 },dispose(){bar.dispose();status.dispose();glow.dispose()}}
}
export function mountGarage(body,plan,p){
 if(!p?.ev?.enabled)return null
 const layout=garageLayout(plan)
 if(!layout)return null
 const ref=library(),{side,x,z,yaw,back,offset}=layout
 const root=group(body.panelRoot.parent,'Ladeplatz',x,0,z)
 root.rotation.y=deg*yaw
 const lot=group(root,'Stellplatz')
 lot.scale.x=side
 const pad=fixed(lot,ref.plane,ref.floor,false)
 pad.scale.set(2.77,1,5.1);pad.position.set(-1.39-offset,.009,back+2.55)
 const car=group(lot,'E-Auto',-1.39-offset,.01,back+2.55)
 fixed(car,ref.shell,ref.paint);fixed(car,ref.glass,ref.window)
 fixed(car,ref.parts,ref.details)
 fixed(car,ref.plates,ref.details,false).scale.x=side
 const shadow=fixed(car,ref.plane,ref.under,false)
 shadow.scale.set(2.58,1,5.04);shadow.position.y=.003
 for(const s of sides)for(const z0 of axles){
  const tyre=fixed(car,ref.plane,ref.under,false)
  tyre.position.set(.785*s,.004,z0);tyre.scale.set(.54,1,.6)
 }
 const charger=fixed(lot,ref.unit,ref.details);charger.name='Wallbox'
 const cord=fixed(lot,connection(back,offset),ref.details);cord.position.x=-offset;cord.name='Ladekabel'
 const hook=fixed(lot,ref.loop,ref.details);hook.name='Kabelhalter'
 let support
 if(layout.screen){
  const screen=new Surface()
  screen.box(0xaaa79c,0,.91,-.142,.86,1.82,.285,.015)
  screen.box(0x525d61,0,1.839,-.142,.91,.04,.325)
  support=screen.geometry();fixed(lot,support,ref.details)
 }
 const lamp=lights(lot,layout)
 root.updateWorldMatrix(true,true)
 const center=lot.localToWorld(point(-1.32-offset*.68,.82,back*.5+2.18))
 const focus={center,radius:3.47+offset*.32}
 // When the eye moves outside the fence, lift it just above the sightline.
 // A large clipping plane would also cut away the pavement under the car.
 function minTilt(phi,distance){
  let low=1
  for(const f of plan.fences||[]){
   const a=(f.yaw||0)*deg,heading=cos(phi-a)
   if(abs(heading)<.001)continue
   const dx=f.x-center.x,dz=f.z-center.z
   const near=(dx*sin(a)+dz*cos(a))/heading
   const along=near*sin(phi-a)-(dx*cos(a)-dz*sin(a))
   if(near<=0||near>distance||abs(along)>f.w*.5+1)continue
   const lift=Math.atan2(f.h+.15,max(.75,near-1.6))/deg
   low=max(low,min(46,lift)*clamp((distance-near)/.65,0,1))
  }
  return low
 }
 const original=body.focus.house
 const bounds=new T.Box3(point(-plan.house.width/2,0,-plan.house.depth),point(plan.house.width/2,plan.house.peak,0))
 bounds.expandByObject(lot)
 for(const object of [body.panelRoot,...(body.towers||[body.battery]),body.hub,body.inverter,body.device])if(object)bounds.expandByObject(object)
 const sphere=bounds.getBoundingSphere(new T.Sphere())
 body.focus.garage=focus
 body.focus.house={center:sphere.center,radius:max(original.radius,sphere.radius*1.015)}
 function update(frame,params,t=0){
  const value=frame.trace||{},away=value.evAway===true||value.evAway===1
  root.visible=!['home','battery','panels'].includes(params.view)
  car.visible=cord.visible=!away;hook.visible=away
  lamp.update(away,value.evW||0,frame.outage||value.outage,1-(frame.sun?.light??1),t)
 }
 function dispose(){
  lamp.dispose();support?.dispose()
  root.removeFromParent()
  if(body.focus.garage===focus){delete body.focus.garage;body.focus.house=original}
 }
 update({},{view:'house'})
 // Keep the eye on the exterior side of the wall even at high zoom.
 return {root,focus,layout,yaw:yaw+side*45,minTurn:-88-side*45,maxTurn:88-side*45,minTilt,tilt:14,scale:.88,update,dispose}
}
