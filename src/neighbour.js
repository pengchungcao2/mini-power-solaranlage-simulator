import * as T from 'three'

// Dimensional envelope of each detached house variant, in metres. The roof
// ridge follows the local X axis. Both the mesh and the solar model use this.
const sections=[
 {width:7.24,depth:6.87,h:5.32},
 {width:7.44,depth:7.10,h:4.76},
 {width:7.14,depth:6.99,h:5.51}
]
export function neighbourMetrics(variant=0){
 const {width,depth,h}=sections[Math.abs(Math.trunc(variant))%sections.length]||sections[0]
 const peak=7.858,run=3.82,roofWidth=7.97
 const slope=(peak-h)/(depth/2)
 return {width,depth,h,peak,run,roofWidth,al:Math.atan(slope),edge:peak-run*slope}
}

// Close-range buildings use a different elevation for each type. Low-detail
// houses on the fixed street never create these meshes.
const {PI,sin,cos}=Math
const designs=new Map(),finishes=new WeakMap()
let common
const both=[-1,1]
const win=(x,y,w,h,style='pair')=>({x,y,w,h,style,recess:.218})
const door=(x,w)=>({...win(x,1.29,w,2.2,'door'),recess:.59})
const slider=(x,w)=>win(x,1.29,w,2.2,'slider')
function openings(type,front,side){
 const a=[]
 if(type===0){
  if(side){
   for(const s of both)for(const y of [1.50,4.05])a.push(win(s*1.63,y,1.22,1.44,'transom'))
   a.push(win(0,5.93,.84,1.02))
  }else{
   a.push(front?door(0,1.57):slider(0,1.81),win(0,4.03,.96,1.39,'transom'))
   for(const s of both)for(const y of [1.49,4.03])a.push(win(s*2.18,y,1.09,1.39,front?'shutters':'transom'))
  }
 }else if(type===1){
  if(side){
   for(const s of both){
    a.push(win(s*1.47,1.46,1.49,1.48,'transom'),win(s*1.47,3.83,1.49,1.37,'transom'))
    a.push(win(s*.52,5.68,.64,1.03,'single'))
   }
  }else{
   if(front)a.push(door(-2.16,1.5),win(1.11,1.45,2.91,1.51,'bay'))
   else a.push(slider(-1.64,2.25),win(1.56,1.45,1.92,1.51,'transom'))
   for(const x of [-2.16,0,2.16])a.push(win(x,3.73,1.35,1.14,'transom'))
  }
 }else{
  if(side){
   a.push(win(-1.02,1.49,2.88,1.44,'unequal'),win(1.89,1.65,.91,1.12,'single'))
   a.push(win(-1.02,4.13,2.88,1.56,'unequal'),win(1.89,4.13,.91,1.56,'single'))
  }else if(front){
   a.push(door(1.94,1.88),win(-1.31,1.64,3.12,1.13,'unequal'))
   a.push(win(-1.31,4.13,3.12,1.56,'unequal'),win(1.94,4.13,.92,1.56,'single'))
  }else{
   a.push(slider(-1.35,3.06),slider(1.91,1.88))
   a.push(win(-1.35,4.13,3.06,1.56,'unequal'),win(1.91,4.13,1.88,1.56))
  }
 }
 return a
}
function geometry(pos,uv,rgb,indices){
 const g=new T.BufferGeometry()
 for(const [attr,arr,n] of [['position',pos,3],['uv',uv,2],['color',rgb,3]])
  g.setAttribute(attr,new T.Float32BufferAttribute(arr,n))
 g.setIndex(indices);g.computeVertexNormals()
 return g
}

// All four elevations, including the gables, splayed light at the returns
// and upright soldier courses above the openings, in a single draw.
function masonry(type,faces,{h,peak}){
 const pos=[],uv=[],rgb=[],indices=[]
 for(const {angle,distance,width,side,holes} of faces){
  const outer=new T.Shape()
  outer.moveTo(-width/2,0);outer.lineTo(width/2,0);outer.lineTo(width/2,h)
  if(side)outer.lineTo(0,peak)
  outer.lineTo(-width/2,h);outer.closePath()
  const c=cos(angle),s=sin(angle)
  const point=(x,y,z,light,u=x/7.43,v=y/4.83)=>{
   pos.push(x*c+(distance+z)*s,y,(distance+z)*c-x*s)
   rgb.push(light,light,light);uv.push(u,v)
  }
  function quad(){
   const i=pos.length/3-4
   indices.push(i,i+1,i+2,i,i+2,i+3)
  }
  for(const {x,y,w,h:height,recess:d} of holes){
   const l=x-w/2,r=x+w/2,t=y+height/2,b=y-height/2
   const cut=new T.Path()
   cut.moveTo(l,b);cut.lineTo(l,t);cut.lineTo(r,t);cut.lineTo(r,b);cut.closePath()
   outer.holes.push(cut)
   for(const [x0,y0,x1,y1,k] of [[l,b,l,t,.88],[r,t,r,b,.88],[l,t,r,t,.69],[r,b,l,b,.84]]){
    const shift=x0===x1?(x0===l?d:-d):0
    point(x0,y0,0,k);point(x0,y0,-d,k*.45,(x0+shift)/7.43,(y0+(shift?0:d))/4.83)
    point(x1,y1,-d,k*.45,(x1+shift)/7.43,(y1+(shift?0:d))/4.83)
    point(x1,y1,0,k);quad()
   }
   if(type===1){
    const span=w+.04
    for(const [i,j] of [[0,0],[1,0],[1,1],[0,1]]){
     const u=(.09+.2*j)/5.8,v=(x+span*i)/4.83
     point(l-.02+span*i,t+.24*j,.005,j?1.06:.86,u,v)
    }
    quad()
   }
  }
  const contour=new T.ShapeGeometry(outer),p=contour.attributes.position,first=pos.length/3
  for(let i=0;i<p.count;i++){
   const x=p.getX(i),y=p.getY(i)
   const rim=y>h-.01&&(Math.abs(x)>width/2-.01||y>peak-.01)
   const light=y<.18?.64:rim?.62:1
   point(x,y,0,light)
  }
  for(const j of contour.index.array)indices.push(first+j)
  contour.dispose()
 }
 return geometry(pos,uv,rgb,indices)
}

// A long overlapping ridge rendered with shallow rolls, including a slightly
// raised socket at the start of each tile. The crown stays at y = 7.998 m.
function ridgeRoll(width){
 const pos=[],uv=[],rgb=[],idx=[]
 const rows=21,n=6
 for(let row=0;row<rows;row++){
  for(const [t,r] of [[0,.118],[.16,.116],[1,.104]]){
   const u=(row+t)/rows,x=width*(u-.5)
   for(let j=0;j<=n;j++){
    const a=PI*(j/n-.5)*1.13,l=.79+.14*cos(a)+(t<.14?-.09:.01)
    pos.push(x,r*cos(a),r*sin(a));uv.push(u,.467+j*.005);rgb.push(l,l,l)
    if(t&&j){
     const i=pos.length/3-1,q=i-n-1
     idx.push(q-1,q,i-1,i-1,q,i)
    }
   }
  }
 }
 return geometry(pos,uv,rgb,idx)
}
// Stepped courses on close-range roofs. A shaded return at the bottom of
// each course is a real overhang: it casts a thin moving shadow at low sun.
// All 504 tile profiles on a slope share one indexed geometry, also when the
// player adds a second house of this style.
function roofPan(type){
 const pos=[],uv=[],rgb=[],idx=[]
 const shape=[
  [.031,.016,.005,.004,.006,.02,.031],
  [.02,.005,.005,.005,.006,.008,.02],
  [.018,.003,.003,.018,.003,.003,.018]
 ][type]
 const num=36,rows=14,n=num*(shape.length-1)
 for(let row=0;row<rows;row++){
  const z=row/rows,lip=type===1?.014:.019
  for(let i=0;i<=n;i++){
   const x=i/n,y=shape[i%(shape.length-1)]
   const tone=.95+.074*cos(PI*6*x+z)+.058*sin(271*x+z*28)+.05*cos(row*37+x*17)
   const start=pos.length/3
   for(const [delta,top,light] of [[0,0,.84],[1,1,1.05],[1,1,.71],[1,0,.42]]){
    pos.push(x-.5,y+lip*top,z+delta/rows-.5)
    uv.push(x,1-z-delta/rows)
    const value=tone*light
    rgb.push(value,value,value)
   }
   if(i)for(const j of [start-4,start-2])idx.push(j,j+1,j+4,j+4,j+1,j+5)
  }
 }
 return geometry(pos,uv,rgb,idx)
}
function louvres(){
 const pos=[],uv=[],rgb=[],idx=[]
 for(let i=0;i<18;i++){
  for(const [u,v] of [[0,0],[1,0],[1,1],[0,1]]){
   const y=(i+v)/18
   const light=v?.44:1.04
   pos.push(u-.5,y-.5,v?0:.023)
   uv.push(u,y);rgb.push(light,light,light)
  }
  const i0=pos.length/3-4
  idx.push(i0,i0+1,i0+2,i0,i0+2,i0+3)
 }
 return geometry(pos,uv,rgb,idx)
}
// Mitred sash, dark glass spacer, folded sill and threshold share one mesh.
// Only visible faces are needed. An open section uses fewer triangles than
// the earlier stack of rectangular frame members at every window.
function profiles(type,faces){
 const pos=[],uv=[],rgb=[],idx=[]
 const satin=new T.Color(0x9ca3a1),seal=new T.Color(0x2a2b29)
 const pvc=new T.Color(0xe4e1d8),dark=new T.Color(0x3c4447)
 const frame=type===2?dark:pvc,blind=new T.Color(0xb7b5af)
 let number=type*3
 for(const {angle,distance,holes} of faces){
  const c=cos(angle),s=sin(angle)
  // Elevation coordinates in metres, with positive z facing the garden.
  function quad(color,...corners){
   const i=pos.length/3
   for(const [x,y,z,k=1] of corners){
    pos.push(c*x+s*(distance+z),y,c*(distance+z)-s*x)
    uv.push(x,y);rgb.push(color.r*k,color.g*k,color.b*k)
   }
   idx.push(i,i+1,i+2,i,i+2,i+3)
  }
  function sill(x,w,y,z,h,d,color,low=1,high=1){
   const l=x-w/2,r=x+w/2
   quad(color,[l,y,z,low],[r,y,z,low],[r,y+h,z+d,high],[l,y+h,z+d,high])
  }
  function upright(x,y,h,z,w,d,color,low=1,high=1){
   const b=y-h/2,t=y+h/2
   quad(color,[x,b,z,low],[x+w,b,z+d,high],[x+w,t,z+d,high],[x,t,z,low])
  }
  for(const {x,y,w,h,style,recess} of holes){
   if(style==='door'){
    const hand=type===1?-1:1,span=w-1.11,centre=x-hand*span*.35
    const front=Math.min(3.92-distance,type===2?.42:.317)
    if(type===1)sill(x,w+.006,y-h/2,-recess+.073,h,0,pvc)
    // Zinc drip edge and the return around the entry reveal.
    sill(x,w+.47,2.516,front+.011,.047,-.002,satin,.64,1.14)
    sill(x,w+.46,2.509,front+.008,.006,-.035,dark)
    for(const sign of both){
     const x0=x+sign*(w/2-.022)
     upright(x0-.018,y,h,.006,.036,.001,type===1?seal:frame,.69,.97)
     const side=x+hand*.537+sign*(span-.077)*.5
     upright(side-.009,y,h-.125,-recess+.116,.018,.002,satin,.59,.78)
    }
    sill(x,w+.022,y+h/2-.022,.003,.038,.002,type===1?seal:frame,.58,.82)
    // Flush scraper with alternating recessed strips and a metal frame.
    sill(centre,.78,.205,.03,0,-.413,satin,.87,.68)
    for(let i=0;i<7;i++)sill(centre,.746,.208,.016-.055*i,0,-.047,seal,.62,1.18)
    sill(x,w-.054,.212,-recess+.176,.003,-.106,satin,1.06,.58)
    sill(x,w-.054,.202,-recess+.176,.01,0,dark)
    continue
   }
   const index=number++,l=x-w/2,r=x+w/2,t=y+h/2,b=y-h/2
   const z=-recess+.109
   function rim(edge,depth,k){
    return [[l+edge,b+edge,z+depth,k],[r-edge,b+edge,z+depth,k],
     [r-edge,t-edge,z+depth,k],[l+edge,t-edge,z+depth,k]]
   }
   let previous=rim(-.002,-.027,.61)
   for(const [offset,d,color,light] of [[.013,0,frame,1.08],[.032,0,frame,.87],[.037,-.01,frame,.55],
     [.06,-.019,frame,1.01],[.072,-.056,frame,.83],[.081,-.073,seal,.68]]){
    const next=rim(offset,d,light)
    for(let j=0;j<4;j++)quad(color,previous[j],previous[(j+1)%4],next[(j+1)%4],next[j])
    previous=next
   }
   if(style!=='single'){
    const mid=style==='bay'?[-w*.249,w*.249]:[style==='unequal'?w*.204:0]
    const half=style==='slider'?.045:.031
    for(const dx of mid){
     upright(x+dx-half-.012,y,h-.115,z-.067,.012,.055,frame,.49,.79)
     upright(x+dx-half,y,h-.115,z-.012,half*2,0,frame)
     upright(x+dx+half,y,h-.115,z-.012,.012,-.055,frame,.79,.49)
    }
   }
   if(['transom','bay','shutters'].includes(style)){
    const cross=y+h*.205
    sill(x,w-.118,cross-.035,z-.067,.013,.059,frame,.46,.82)
    sill(x,w-.118,cross-.022,z-.008,.044,0,frame)
    sill(x,w-.118,cross+.022,z-.008,.013,-.059,frame,1.12,.52)
   }
   // The folded front lip and raised end dams meet the side of the reveal.
   sill(x,w+.092,b-.039,.096,.033,.001,satin,.51,1.04)
   sill(x,w+.092,b-.006,.097,.012,-.011,satin,1.08,1.25)
   sill(x,w+.092,b+.006,.086,.013,z-.108,satin,1.06,.68)
   sill(x,w+.092,b-.041,.094,-.003,-.096,dark)
   for(const side of both)sill(x+side*(w/2+.033),.025,b+.013,.091,.012,z-.108,satin)
   if(type!==1&&style!=='slider'&&style!=='shutters'&&(index%4===0||type===2&&index%3===0)){
    const n=3+index%7
    for(let j=0;j<n;j++)sill(x,w-.029,t-.048-j*.052,z+.033,.05,-.012,blind,1,.62)
    sill(x,w-.019,t-n*.052-.017,z+.033,.031,0,frame,.71,.99)
   }
  }
 }
 return geometry(pos,uv,rgb,idx)
}

function design(type){
 if(designs.has(type))return designs.get(type)
 const shape=neighbourMetrics(type),{width,depth,roofWidth}=shape
 const faces=[]
 for(const s of both)for(const side of [false,true])faces.push({
  angle:side?PI/2*s:s===1?0:PI,distance:(side?width:depth)/2,width:side?depth:width,
  side,front:!side&&s===1,holes:openings(type,s===1,side)
 })
 // Shared fittings only need to be created when the first home is placed.
 common??={
  ridge:ridgeRoll(roofWidth),pipe:new T.CylinderGeometry(.5,.5,1,8,1,true),
  gutter:new T.CylinderGeometry(.073,.073,1,10).rotateZ(-PI/2),
  pane:new T.PlaneGeometry(1,1),trim:new T.MeshStandardMaterial({vertexColors:true,roughness:.48,metalness:.1})
 }
 const d={shape,faces,walls:masonry(type,faces,shape),roof:roofPan(type),details:profiles(type,faces),
  shutters:type===0?louvres():null,common}
 designs.set(type,d)
 return d
}
function coatings(type,{neighborWalls,villageTiles,ridgePaint,shutters}){
 const source=neighborWalls[type]
 if(finishes.has(source))return finishes.get(source)
 const wall=source.clone(),clay=villageTiles[type].clone()
 wall.vertexColors=clay.vertexColors=true
 // Reuse the main roof's real surface scan over the low-poly corrugations.
 // The tile courses and lichen stains can now vary independently.
 if(ridgePaint?.map)clay.onBeforeCompile=shader=>{
  shader.uniforms.weather={value:ridgePaint.map}
  shader.fragmentShader='uniform sampler2D weather;\n'+shader.fragmentShader.replace('#include <map_fragment>',`
   #include <map_fragment>
   vec3 tint=texture2D(weather,vMapUv*vec2(5.1,3.8)).rgb;
   diffuseColor.rgb*=clamp(vec3(1.)+(tint-vec3(.30,.136,.083))*vec3(3.2,4.4,6.1),vec3(.6),vec3(1.34));
  `)
 }
 const slats=type===0?shutters.clone():null
 if(slats)slats.vertexColors=true
 const result={wall,clay,slats}
 finishes.set(source,result)
 return result
}

function windowFrame(face,{x,y,w,h,recess:d,style},index,design,slats,parts){
 const {obj,group,box,windowGlass,shutters}=parts
 const t=group(face,x,y,-d)
 obj(t,design.common.pane,0,0,.043,w-.136,h-.139,1,windowGlass[index%5])
 if(style!=='shutters')return
 for(const s of both){
  const wing=group(face,x+s*(w*.755+.028),y,.055)
  wing.rotation.y=.095*s
  obj(wing,design.shutters,0,0,0,w*.46,h-.058,1,slats)
  box(wing,0,0,-.013,w*.46,h,.019,shutters)
  for(const a of both)box(wing,a*w*.224,0,.012,.054,h+.02,.05,shutters)
  box(wing,0,0,.017,w*.46,.059,.046,shutters)
 }
}

// Set the entry back into the existing wall so the threshold, landing and
// transverse access strip all fit the lot. No surprise path into the next lot.
// Raised troughs sit beside the stoop, inside the existing paving strip.
// Keep the full entrance width clear, including the offset doors.
function doorstep(face,x,w,type,{obj,group,box,shade,gravel,zinc,soil,anthracite,crown,greens,sconce,flower,blooms}){
 const colour=[0x8e4731,anthracite,0x64675c][type]
 const side=type===1?1:-1
 const lamp=group(face,x+side*(w*.5+.209),1.918,.03)
 box(lamp,0,0,.02,.127,.308,.112,anthracite)
 box(lamp,0,0,.079,.114,.241,.077,sconce)
 for(const s of [-1,1])box(lamp,0,.14*s,.058,.134,.044,.14,zinc)
 for(const k of (type===0?[1,-1]:[side])){
  const offset=w*.5+(type===0?.621:1.034)
  const t=group(face,x+k*offset,.041,.197)
  const width=type===0?.748:type===1?1.235:1.507,h=type===2?.328:.211
  shade(t,0,.001,0,width+.177,.428,false,true)
  box(t,0,.024,0,width-.073,.048,.207,gravel)
  box(t,0,h*.5+.02,0,width-.043,h-.033,.232,colour)
  box(t,0,h,0,width,.05,.25,colour)
  box(t,0,h+.025,0,width-.055,.012,.208,soil)
  const n=type===0?7:12
  for(let i=0;i<n;i++){
   const dx=width*((i+.5)/n-.5),dy=h+.135+.066*sin(i*2.35+k),dz=.038*cos(i*2.7)
   const leaf=obj(t,crown,dx,dy,dz,.252,.32+.102*cos(.6*i),.198,greens[i%3])
   leaf.rotation.y=.6*sin(i*3+.4)+i*2.16
   if(type===2)continue
   for(let j=0;j<2;j++){
    const bloom=obj(t,flower,dx-.055*j,dy+.139+.047*sin(i*1.12+j),dz+.031+.061*j,
      .073,.069,.073,blooms[type===1?0:3+(i%3===0?1:0)])
    bloom.rotation.set(.81+.43*sin(i),i*2.39,.69*cos(j+i))
   }
  }
 }
}
function entrance(face,{x,y,w,h,recess:d},type,edge,pane,parts){
 const {group,box,obj,windowGlass,anthracite,frontOak,paving,zinc,gravel}=parts
 doorstep(face,x,w,type,parts)
 const t=group(face,x,y,-d),frame=anthracite
 const hand=type===1?-1:1,span=w-1.11
 box(t,0,0,.03,w+.02,h+.02,.08,frame)
 box(t,-hand*span/2,0,.092,1.005,h-.125,.054,type===1?anthracite:frontOak)
 obj(t,pane,hand*.537,0,.11,span-.075,h-.133,1,windowGlass[2])
 if(type===0){
  box(t,-span/2+.189,.19,.122,.251,1.097,.018,frame)
  obj(t,pane,-span/2+.189,.19,.14,.211,1.057,1,windowGlass[3])
 }else if(type===1){
  for(const s of [-1,0,1])obj(t,pane,span/2-.094,.366+s*.209,.132,.601,.128,1,windowGlass[0])
 }else{
  for(const s of [-1,1])box(t,s*(w/2-.018),0,d*.56,.037,h,d*.91,frontOak)
  box(t,0,h*.5-.025,d*.56,w,.05,d*.91,frontOak)
 }
 const pull=-hand*(span/2+.389)
 box(t,pull,-.047,.182,.037,type===2?1.008:.59,.036,zinc)
 for(const s of both)box(t,pull,-.047+s*(type===2?.403:.23),.154,.025,.023,.068,zinc)
 const local=group(face,x,0,0),landing=.084
 box(local,0,.106,(landing-d)/2,w+.096,.154,d+landing,gravel)
 box(local,0,.182,(landing-d)/2,w+.135,.039,d+landing+.025,paving)
 box(local,0,.072,.204,w+.218,.078,.256,gravel)
 box(local,0,.107,.211,w+.258,.028,.271,paving)
 parts.shade(local,0,.039,.161,w+.66,.465,false,true)
 const projection=Math.min(edge-.05,type===2?.42:.317)
 box(local,0,2.52,projection*.5,w+.44,.081,projection,type===1?zinc:frame)
 box(local,0,2.562,projection*.5,w+.462,.019,projection+.016,zinc)
 // Letterbox with a recessed slot and a small doorbell next to the handle.
 if(type===0){
  box(t,-.235,-.426,.125,.318,.074,.022,anthracite)
  box(t,-.235,-.409,.141,.306,.031,.023,zinc)
 }else{
  const sx=-hand*(w*.5+.242)
  box(local,sx,1.184,.054,.31,.334,.111,anthracite)
  box(local,sx,1.273,.114,.262,.025,.023,zinc)
 }
 box(local,-hand*(w*.5-.011),1.366,-.094,.055,.142,.08,zinc)
}
function apron(t,width,depth,parts){
 const {box,shade,gravel,chips,paving}=parts
 const d=depth/2
 box(t,0,.094,0,width+.046,.188,depth+.045,gravel)
 box(t,0,.004,0,width+.448,.008,depth+.482,chips)
 shade(t,0,.011,0,10.22,10.2,false,true)
 const pitch=(width+.42)/13,step=3.971-d
 // The path turns alongside the facade so the step never ends in turf.
 for(let i=0;i<13;i++)box(t,(i-6)*pitch,.019,d+.013+step*.5,pitch-.01,.038,step-.031,i%5===1?gravel:paving)
 box(t,0,.023,3.971,width+.436,.038,.045,gravel)
}
function downspout(face,x,edge,d,pipe,{obj,rod,zinc,anthracite}){
 obj(face,pipe,x,(edge-.295)/2,.106,.102,edge-.295,.102,zinc)
 rod(face,new T.Vector3(x,edge-.319,.106),new T.Vector3(x,edge-.106,3.877-d),.05,zinc,pipe)
 obj(face,pipe,x,.211,.106,.126,.361,.126,anthracite)
 for(const y of [.425,2.44,edge-.375])obj(face,pipe,x,y,.106,.118,.045,.118,zinc)
}

export function buildNeighbour(parent,variant,parts){
 const {group,box,obj,zinc,frontOak,anthracite}=parts
 const model=design(variant)
 const {shape,faces,walls,roof,common,details}=model
 const {gutter,pipe,pane,ridge}=common
 const {width,depth,peak,run,al,edge,roofWidth}=shape
 const {wall,clay,slats}=coatings(variant,parts)
 const length=run/cos(al)
 apron(parent,width,depth,parts)
 obj(parent,walls,0,0,0,1,1,1,wall)
 obj(parent,details,0,0,0,1,1,1,common.trim)
 for(const s of both){
  const slope=group(parent,0,peak+.024,0)
  slope.rotation.set(al,s>0?0:PI,0,'YXZ')
  box(slope,0,-.082,length*.5,7.87,.153,length,variant===0?frontOak:anthracite)
  obj(slope,roof,0,.005,length*.5,7.9,1,length,clay)
  for(const u of both)box(slope,u*3.939,-.052,length*.5,.091,.205,length+.037,parts.villageTiles[variant])
  obj(parent,gutter,0,edge-.083,3.877*s,7.962,1,1,zinc)
 }
 obj(parent,ridge,0,peak+.022,0,1,1,1,clay)
 let n=variant*3
 for(const {angle,distance,side,holes} of faces){
  const face=group(parent,sin(angle)*distance,0,cos(angle)*distance)
  face.rotation.y=angle
  if(!side)downspout(face,width*.5-.159,edge,distance,pipe,parts)
  if(!side&&angle===0&&variant===1)parts.flowerBox(face,-2.16,3.051,1.416)
  for(const hole of holes){
   if(hole.style==='door')entrance(face,hole,variant,3.97-distance,pane,parts)
   else windowFrame(face,hole,n++,model,slats,parts)
  }
 }
 return true
}
