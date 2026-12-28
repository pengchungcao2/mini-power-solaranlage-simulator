// The fork carriage points along +X. Each boot has a planted and a swing
// phase measured in metres; both gloves stay at the endpoints of the tiller.
import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
import {V,PI,sin,cos,group,mat,soft,post,rod,box,shade,pack,iron,alu,rubber} from './art.js'
import {porterHead} from './delivery-head.js'
import {liftEdge,liftSurface} from './delivery-truck.js'
const sides=[-1,1], cloth=mat(0xffffff,{vertexColors:true,roughness:.83})
const dark=0x202c38,navy=0x314254,cuff=0x18202b,boot=0x222228,trim=0xd4e0d9,leather=0x574b3f
const orange=0xf16a13,amber=0xf4af1d

// Horizontal sections [height, front radius, side radius, offset, front drop,
// crease]. Angle the folds through the loose cloth, pinning the zip and seams.
function shape(p,m,rows,exp=.88,segments=16){
 const pt=[],faces=[],pattern=typeof m==='function',n=pattern?48:segments,curve=a=>Math.sign(a)*Math.abs(a)**exp
 for(const [j,[y,a,b,x=0,drop=0,fold=0]] of rows.entries()){
  for(let i=0;i<n;i++){
   const k=i*2*PI/n,u=cos(k),v=sin(k)
   const pinch=fold*(pattern?Math.abs(v):1)*(.59+.33*sin(k*2+18*y)+.08*cos(4*k))
   const slope=fold?(pattern?.011*Math.abs(v):.012)*(v+.28*cos(k*2+y*23)):0
   pt.push(x+(a+pinch)*curve(u),y+slope-drop*Math.max(0,u)**3,(b+pinch)*curve(v))
   if(j){
    const c=j*n+i,d=j*n+(i+1)%n
    faces.push(c-n,c,d,d,d-n,c-n)
   }
  }
 }
 const geo=new T.BufferGeometry()
 geo.setAttribute('position',new T.Float32BufferAttribute(pt,3));geo.setIndex(faces);geo.computeVertexNormals()
 const obj=new T.Mesh(geo,cloth)
 if(pattern){
  // Preserve continuous normals across sewn panels and reflective bands.
  const c=new T.Color(),rgb=new Float32Array(faces.length*3)
  for(let i=0;i<faces.length;i+=6){
   c.set(m(rows[1+Math.floor(i/(6*n))][0],(i/6%n+.5)*2*PI/n))
   for(let j=0;j<6;j++)c.toArray(rgb,(i+j)*3)
  }
  obj.geometry=geo.toNonIndexed();geo.dispose()
  obj.geometry.setAttribute('color',new T.BufferAttribute(rgb,3))
 }
 obj.userData.rgb=m;p.add(obj)
 return obj
}
// One surface per articulated part. Shared primitives in art.js stay unmodified.
function tailor(p){
 const pieces=[]
 for(const m of p.children){
  m.updateMatrix()
  const g=(m.geometry.index?m.geometry.toNonIndexed():m.geometry.clone()).applyMatrix4(m.matrix)
  g.deleteAttribute('uv')
  if(!g.attributes.color){
   const c=m.userData.rgb?new T.Color(m.userData.rgb):m.material.color
   const rgb=new Float32Array(3*g.attributes.position.count)
   for(let j=0;j<rgb.length;j+=3)c.toArray(rgb,j)
   g.setAttribute('color',new T.BufferAttribute(rgb,3))
  }
  pieces.push(g)
  if(m.userData.rgb)m.geometry.dispose()
 }
 const geo=mergeGeometries(pieces)
 geo.userData.transient=true
 const mesh=new T.Mesh(geo,cloth);mesh.castShadow=mesh.receiveShadow=true
 p.clear();p.add(mesh)
 return p
}
function jacket(g,vest){
 const shell=[[-.055,0,0],[-.027,.127,.158],[.036,.135,.17],[.082,.139,.174],
  [.095,.148,.181],[.117,.14,.177,0,0,.005],[.138,.131,.174,0,0,-.008],
  [.152,.132,.174,0,0,.004],[.172,.142,.173,0,0,.006],
  [.188,.137,.174,0,0,-.006],[.205,.132,.169,0,0,.003],
  [.22,.14,.175],[.265,.145,.18],[.302,.149,.182],[.305,.152,.185],[.35,.153,.189],
  [.371,.154,.193],[.392,.154,.197],[.414,.153,.201],[.435,.147,.209],[.454,.139,.216],[.461,.136,.215],[.484,.12,.207],
  [.495,.114,.184,.001,.006],[.513,.109,.143,.003,.012],[.53,.1,.111,.006,.022],
  [.538,.088,.085,.007,.025]]
 shape(g,(h,k)=>{
  const s=Math.abs(sin(k))
  if(h<=.036)return navy
  if(h<=.082)return cuff
  if(h>.454)return h<=.461?dark:navy
  // Sew the reflective back patch into the curved cloth. A flat badge
  // pokes through the centre of the vest when the shoulders are raised.
  if(cos(k)<0&&h>.371&&h<=.435&&s<.59){
   if(h===.414&&s<.51)return s<.13?amber:trim
   return dark
  }
  if(h===.265||h===.35||h>.35&&s>.34&&s<.57)return trim
  return s>.95?dark:vest
 },shell)
 box(g,.141,.06,0,.017,.041,.087,0x939c99)
 // Open the stand at the zip, then return the lip into the fleece.
 shape(g,dark,[[.506,.104,.107,.005,.014],[.529,.106,.108,.006,.022],[.551,.092,.09,.007,.031],
  [.557,.087,.086,.008,.037],[.556,.082,.08,.008,.037],[.548,.073,.071,.008,.034],
  [.53,.058,.056,.008,.021],[.508,0,0]])
 for(const s of sides){
  soft(g,.148,.395,s*.057,.014,.061,.071,dark).rotation.y=s*.21
  box(g,.155,.411,s*.057,.004,.004,.068,trim).rotation.y=s*.21
  box(g,.153,.422,s*.057,.009,.012,.07,navy).rotation.y=s*.21
  box(g,.158,.387,s*.057,.005,.006,.014,amber).rotation.y=s*.21
  soft(g,.048,.045,s*.168,.117,.091,.032,dark)
  // Double-stitched edges at the collar and tabs on the placket.
  rod(g,V(.098,.515,.018*s),V(.076,.551,.062*s),.0045,navy)
  rod(g,V(.085,.538,.062*s),V(.011,.552,.089*s),.0025,trim)
  for(let i=0;i<3;i++)box(g,.149,.156+i*.017,.011*s,.005,.009,.008,navy)
 }
 const zipper=shell.slice(4,-1).map(([h,r,,x=0,drop=0])=>V(x+r+.001,h-drop,0))
 for(let i=1;i<zipper.length;i++)rod(g,zipper[i-1],zipper[i],.005,cuff)
 box(g,.14,.455,0,.009,.017,.013,alu)
 box(g,.146,.441,0,.006,.021,.009,cuff)
 return tailor(g)
}
function shoe(g){
 shape(g,boot,[[-.093,0,0],[-.092,.15,.058,.049],[-.063,.154,.061,.052],[-.051,.15,.06,.053]],.63)
 shape(g,leather,[[-.056,.151,.06,.049],[-.018,.143,.057,.044],[.002,.111,.056,.019],[.056,.079,.062,-.01],[.075,.07,.053,-.01],[.075,0,0]],.69)
 shape(g,boot,[[-.055,.052,.059,.151],[-.032,.053,.059,.153],[-.01,.039,.049,.153],[.001,.008,.01,.147],[.002,0,0,.147]],.7,14)
 for(let i=0;i<6;i++)box(g,-.068+i*.046,-.091,0,.026,.008,.1,0x15161a)
 for(let i=0;i<3;i++)for(const s of sides){
  const x=.117-i*.014,y=.004+i*.015
  rod(g,V(x,y,.031*s),V(x-.014,y+.013,-.031*s),.0035,boot)
 }
 return tailor(g)
}
function joint(g,type,s){
 const obj=group(g)
 if(type===0){
  shape(obj,navy,[[-.45,.063,.062],[-.394,.074,.074],[-.31,.082,.08,0,0,.003],[-.295,.073,.075,0,0,-.004],[-.28,.083,.086,0,0,.002],[-.13,.098,.086],[-.093,.094,.084,0,0,-.005],[-.073,.099,.085,0,0,.004],[-.04,.101,.091],[.027,.086,.087],[.061,0,0]])
  soft(obj,0,-.212,.078*s,.132,.136,.024,dark)
  box(obj,0,-.164,.092*s,.13,.027,.009,navy)
  box(obj,.041,-.165,.098*s,.025,.009,.005,amber)
  shape(obj,cuff,[[-.465,.056,.06],[-.434,.071,.069],[-.392,.075,.075],[-.349,.081,.078]],.91)
 }else if(type===1){
  shape(obj,navy,[[-.421,.068,.071],[-.408,.076,.073],[-.383,.059,.058,0,0,-.003],[-.364,.067,.065,0,0,.005],[-.345,.065,.063,0,0,-.003],[-.302,.069,.063],[-.239,.068,.067],[-.157,.081,.073,-.014],[-.073,.08,.07],[0,.068,.067],[.027,0,0]])
  shape(obj,trim,[[-.282,.071,.067],[-.243,.072,.07]])
  shape(obj,cuff,[[-.104,.081,.071],[-.072,.083,.073],[-.018,.076,.073],[.014,.059,.06],[.036,.028,.039]],.94)
 }else if(type===2){
  // The sleeve rounds the pivot on both sides, including full elbow bend.
  shape(obj,dark,[[-.375,0,0],[-.366,.035,.035],[-.346,.052,.054],[-.323,.06,.06],[-.3,.063,.064,0,0,.003],
   [-.273,.055,.055,0,0,-.004],[-.253,.067,.067,0,0,.004],[-.229,.063,.064,0,0,-.003],
   [-.191,.062,.066],[-.124,.075,.075],[-.035,.079,.08],[.017,.067,.065],[.054,.031,.036],[.061,0,0]])
  shape(obj,trim,[[-.179,.073,.072],[-.143,.075,.077]])
 }else{
  shape(obj,dark,[[-.301,.043,.044],[-.286,.052,.054],[-.247,.05,.05,0,0,-.004],[-.227,.051,.049,0,0,.003],[-.21,.054,.053,0,0,-.003],[-.163,.057,.055],[-.092,.064,.062,0,0,.005],[-.071,.062,.061,0,0,-.004],[-.051,.067,.067,0,0,.005],[0,.057,.056],[.029,0,0]])
  shape(obj,cuff,[[-.323,0,0],[-.32,.031,.031],[-.315,.043,.043],[-.271,.049,.048]])
  shape(obj,amber,[[-.305,.047,.047],[-.292,.05,.05]])
 }
 return tailor(obj)
}
// The bar runs along local X. Each finger is a single closed tube with
// matching sections in the gripping and relaxed poses. Keep the knuckles
// attached to the palm; vary length, spread and distal curl by finger.
function digits(g,s,index,loose,bar){
 const x=.02*index-.03,length=[.056,.065,.07,.064][index]
 const r=bar+.010,spread=index-1.5
 const a=loose?[
  [-length,-.009,0],[-length+.004,-.006,.79],[-length+.014,.002,.96],
  [-length*.52,.012,.87],[-length*.41,.016,1],[-.008,.022,.92],
  [.005,.024,1.08],[.021,.021,.95],[.025,.02,0]
 ]:[
  [-.004,-r,0],[-.012,-r*.93,.79],[-r*.87,-r*.55,.95],[-r,.05*r,.91],
  [-r*.83,.63*r,1],[-r*.42,.94*r,.94],[.003,r,1.09],[.02,r,.96],[.026,r,0]
 ]
 const pos=[],faces=[],n=8
 for(const [j,[y,z,width]] of a.entries()){
  const p=a[Math.max(0,j-1)],q=a[Math.min(a.length-1,j+1)]
  const slope=Math.atan2(s*(q[1]-p[1]),q[0]-p[0])
  for(let i=0;i<n;i++){
   const k=i*2*PI/n,h=width*.01*sin(k)
   pos.push(x+spread*(loose?.005:0)*Math.max(0,-y/length)+width*.0094*cos(k),
    y-h*sin(slope),s*z+h*cos(slope))
   if(j){
    const c=j*n+i,d=j*n+(i+1)%n
    faces.push(c-n,c,d,d,d-n,c-n)
   }
  }
 }
 const geo=new T.BufferGeometry()
 geo.setAttribute('position',new T.Float32BufferAttribute(pos,3))
 geo.setIndex(faces);geo.computeVertexNormals()
 const finger=new T.Mesh(geo,cloth)
 finger.userData.rgb=index%2?0x253342:cuff
 g.add(finger)
}
function palm(group,s,loose,bar){
 shape(group,cuff,[[.006,.041,.011],[.017,.047,.018],[.033,.047,.026],
  [.043,.039,.022,-.006],[.046,0,0]],.78).position.z=(bar+.01)*s
 shape(group,navy,[[.011,.033,.005],[.016,.036,.009],[.034,.034,.009],[.04,.028,.005],[.041,0,0]],.63,12).position.set(-.005,.002,(bar+.03)*s)
 box(group,-.013,.028,(bar+.039)*s,.032,.006,.003,amber)
 for(let i=0;i<4;i++)digits(group,s,i,loose,bar)
 const thumb=shape(group,navy,[[-.03,0,0],[-.027,.01,.01],[-.017,.012,.013],
  [-.002,.013,.013],[.014,.016,.014],[.028,.012,.011],[.032,0,0]],.87,10)
 thumb.position.set(loose?.043:.023,loose?.005:.024,-s*(bar+.001))
 thumb.rotation.set(.63*s,0,loose?.38:-.58)
 return tailor(group).children[0]
}
function glove(group,s,carrying){
 const mesh=palm(group,s,false,carrying?.012:.018)
 if(carrying){
  const relaxed=palm(new T.Group(),s,true,.012).geometry
  const attributes=mesh.geometry.morphAttributes
  attributes.position=[relaxed.attributes.position]
  attributes.normal=[relaxed.attributes.normal]
  mesh.updateMorphTargets()
  relaxed.dispose()
 }
 return group
}
// Analytic elbow and knee solution. Reuse scratch vectors for both drivers.
const downAxis=V(0,-1,0),dir=V(),arc=V(),jointAxis=V()
function reach(a,b,from,to,L,M,front,drop,side){
 dir.subVectors(to,from)
 const distance=dir.length()
 dir.divideScalar(distance||1)
 const span=T.MathUtils.clamp(distance,Math.abs(L-M)+.0001,L+M-.0001)
 const x=(span*span+L*L-M*M)/(2*span)
 arc.set(front,drop,side)
 arc.addScaledVector(dir,-dir.dot(arc)).normalize()
 a.position.copy(from)
 b.position.copy(from).addScaledVector(dir,x).addScaledVector(arc,Math.sqrt(Math.max(0,L*L-x*x)))
 a.quaternion.setFromUnitVectors(downAxis,jointAxis.subVectors(b.position,from).normalize())
 b.quaternion.setFromUnitVectors(downAxis,jointAxis.subVectors(to,b.position).normalize())
}
function uniform(parent,second,carrying=false){
 const root=group(parent),body=jacket(group(root),second?0xd4d930:orange),aim=porterHead(root,second)
 body.name='Warnjacke'
 const limbs=sides.map(s=>{
  const [hip,knee,shoulder,elbow]=[0,1,2,3].map(i=>joint(root,i,s))
  const foot=shoe(group(root)),hand=glove(group(root),s,carrying)
  foot.name='Arbeitsschuh';hand.name='Arbeitshandschuh'
  return {s,hip,knee,shoulder,elbow,foot,hand}
 })
 const origin=V(),end=V()
 function stride(limb,phase,motion,length,crouch=0,sill=0,stance=.594,plant,groundAt){
  const {s,hip,knee,foot}=limb
  const f=T.MathUtils.euclideanModulo(phase+(s>0?.5:0),1),flight=Math.max(0,2*f-1)
  const step=f<.5?.25-f:-.25+flight*flight*(1.5-flight)
  const r=plant?plant.roll:-motion*.244*sin(PI*2*flight)
  // Rotate the toe or heel into contact and lift only the swinging boot.
  const height=.095*cos(r)-(r<0?.202:-.101)*sin(r)
  if(plant){
   foot.position.set(plant.x,height+plant.lift+plant.ground,plant.z)
   foot.rotation.set(0,plant.yaw,r,'YXZ')
   foot.userData.ground=plant.ground
  }else{
   foot.position.set(body.position.x*(.53+.27*crouch)+motion*length*step+s*(.021+.044*crouch)-.087*sill,
    height+.074*motion*sin(PI*flight)**2,s*(.103+.082*crouch+.035*sill))
   foot.rotation.set(0,-s*(.057+.167*crouch),r,'YXZ')
   foot.userData.ground=groundAt?.(foot.position.x,foot.position.z)??0
   foot.position.y+=foot.userData.ground
  }
  origin.copy(body.position);origin.z+=s*.102
  reach(hip,knee,origin,foot.position,.442,.429,1,0,s*(.09+stance*crouch+.54*sill))
 }
 function hold({s,hand,shoulder,elbow},x,y,z,rotation,handle,narrow=false){
  origin.set(0,.448,s*.192).applyQuaternion(body.quaternion).add(body.position)
  hand.position.set(x,y,z)
  hand.rotation.set(0,handle?-s*PI/2:0,rotation,'YXZ')
  end.set(x-.029,y+.017,z)
  // Keep the glove on its cuff when the unloaded arm swings back up.
  dir.subVectors(end,origin)
  if(dir.lengthSq()>.625**2){
   dir.multiplyScalar(.6249/dir.length()-1)
   hand.position.add(dir);end.add(dir)
  }
  const lower=T.MathUtils.smoothstep(.6-y,0,.3)
  reach(shoulder,elbow,origin,end,.316,.309,-.56,-1,s*(handle?.55:.98+(narrow?-1.35:1.6)*lower))
 }
 return {root,body,aim,limbs,stride,hold}
}
export function parcelPorter(parent){
 const {root,body,aim,limbs,stride,hold}=uniform(parent,false,true)
 root.name='Montage · Service'
 function pose(t,d,motion,plants,{bend=0,grips=[],held=0,sill=0,release=0,clasp=held,narrow=false}={}){
  const phase=d/1.065,wave=phase*PI*2
  // The release clock already eases the recovery. Applying the squat
  // curve a second time here would pop the torso up halfway through.
  const squat=T.MathUtils.smoothstep(bend,.18,1.14)*(1-release)
  bend*=1-release
  const load=held*(1-squat),bob=.019*motion*cos(wave*2)
  // The short accessory box sits much lower than a storage module.
  // Flex knees and hips before it touches down. At the van the toes
  // stay back from the sill while the chest leans over the threshold.
  const y=grips[0]?.y??1,low=Math.max(0,.307-y)*squat
  const pickup=release>0?0:Math.max(0,.84-y)*T.MathUtils.smoothstep(bend,.1,.29)*(1-squat)
  body.position.set(-.212*squat-.111*sill,.929-.451*squat-.43*low-.69*pickup-.008*load-bob,.017*motion*sin(wave))
  // Transfer the weight through the hips, never through an artificial
  // stretch of the planted shin on the last step or at the van sill.
  if(plants)for(const [i,p] of plants.entries()){
   const dx=p.x-body.position.x,dz=p.z-body.position.z-limbs[i].s*.102
   body.position.y=Math.min(body.position.y,.095+p.lift+p.ground+Math.sqrt(Math.max(0,.87**2-dx*dx-dz*dz)))
  }
  body.rotation.set(.014*motion*sin(wave),(.069-.045*held)*motion*cos(wave),-.043-.705*bend-1.11*low-.17*sill-1.23*pickup,'YXZ')
  aim(body,t,0,bend,wave,motion,true)
  // Keep the boots planted through release. The knees open for the
  // little cable box and stay inside the grips of wider battery cases.
  const clear=4*release*(1-release)*T.MathUtils.smoothstep(bend,.1,.4)
  for(const [i,limb] of limbs.entries()){
   const s=limb.s,grip=grips[i]
   stride(limb,phase,motion*(1-T.MathUtils.smoothstep(squat,.02,.4)),1.065,squat,sill,narrow?2.36:.154,plants?.[i])
   const swing=.163*motion*s*cos(wave)*(1-held)
   const relaxed=(1-held)*(.031+.074*held+(narrow?.116:0)*sill)*(1-clear)
   const loose=1-clasp
   limb.hand.children[0].morphTargetInfluences[0]=loose
   hold(limb,(grip?.x??.104)+swing+.17*clear,(grip?.y??.788)+.197*clear,
    (grip?.z??.215*s)+s*(relaxed+clear*(narrow?-.014:.138)),loose*(.12+.6*swing),false,narrow)
  }
 }
 return {root,pose}
}
function porter(parent,second){
 const {root,body,aim,limbs,stride,hold}=uniform(parent,second)
 return function walk(t,d,motion,x,y,steer,pump,groundAt){
  const length=1.18,phase=d/length+(second?.262:.034),wave=phase*PI*2
  const bob=-.021*motion*cos(2*wave)+.002*sin(t*1.73)-.028*pump
  const lean=.035+motion*.064+.009*motion*sin(wave)+.074*pump
  body.position.set(0,.927+bob,.016*motion*sin(wave))
  body.rotation.set(.018*motion*sin(wave),.026*motion*cos(wave)+.092*steer,-lean,'YXZ')
  aim(body,t,steer,pump,wave,motion)
  for(const limb of limbs){
   stride(limb,phase,motion,length,0,0,.594,null,groundAt)
   hold(limb,x,y,limb.s*.181,0,true)
  }
  return root
 }
}
export function palletJack(parent,length,second,ceiling=.112){
 const jack=group(parent),forks=group(jack),head=group(jack),wheel=group(jack)
 const shaft=group(jack,0,.263,0),grip=group(shaft,0,.862,0)
 const liftColor=second?0xd14f1b:0xec9814
 const offset=-length/2-.133,axle=offset-.027,roller=offset+length-.175
 forks.name='Gabelzinken';head.name='Hydraulikblock'
 jack.position.x=offset
 for(const s of sides){
  const z=s*.232,front=length-.139
  soft(forks,length*.5+.03,.073,z,length-.046,.05,.152,liftColor)
  box(forks,length*.5,.048,z,length-.242,.018,.142,iron)
  for(const i of [0,.072])rod(jack,V(front-i,.037,z-.059),V(front-i,.037,z+.059),.036,rubber)
  for(const side of sides)box(jack,front-.036,.066,z+side*.065,.149,.066,.009,iron)
  for(const j of [0,.083])rod(wheel,V(-.027,.088,s*.127),V(-.027,.088,s*.064),j?.048:.086,j?iron:rubber)
  soft(head,.008,.205,z*.74,.235,.266,.091,liftColor)
  rod(shaft,V(0,.667,0),V(0,.713,s*.151),.021,rubber)
  rod(shaft,V(0,.713,s*.151),V(0,.862,s*.223),.021,rubber)
 }
 soft(head,.029,.213,0,.187,.251,.384,liftColor)
 soft(head,.034,.33,0,.173,.109,.374,rubber)
 box(head,.034,.378,0,.147,.024,.308,iron)
 post(head,-.067,.229,0,.064,.221,iron)
 post(head,-.067,.298,0,.047,.154,alu)
 post(shaft,0,.365,0,.027,.69,rubber)
 post(shaft,0,.174,0,.034,.229,iron)
 rod(grip,V(0,0,-.235),V(0,0,.235),.018,rubber)
 soft(grip,0,-.048,0,.108,.146,.155,rubber)
 soft(grip,-.048,-.032,0,.038,.071,.112,0xad281a)
 pack(forks);pack(wheel);pack(head);pack(shaft)
 const walk=porter(jack,second)
 const contact=shade(jack,-.399,.007,0,1.56,1.1)
 return function pose(t,d,motion,lift,pump,steer,rig,truckX,height){
  // Both wheel sets share one rigid chassis. The operator steps off the
  // lift later, so sample each boot independently in that tilted frame.
  const forward=cos(rig.rotation.y),side=sin(rig.rotation.y),x=rig.position.x-truckX+parent.position.x*forward
  const rear=liftSurface(x+axle*forward-.15*side,height)
  const incline=at=>(liftSurface(x+at*forward-.3*side,height)-rear)/(at-axle)
  const slope=Math.max(incline(roller-.036),incline(roller+.036)),base=rear-axle*slope
  rig.rotation.z=Math.asin(slope)
  rig.position.y+=base
  const tilt=.075+.126*motion+.176*pump
  wheel.rotation.y=-steer
  shaft.rotation.z=tilt
  // Take up the free space in the fork pockets before moving the wood.
  const gap=ceiling-.098
  forks.position.y=lift*(.044+gap)
  const hand=.451+.045*motion
  const workerX=-hand-.862*sin(tilt)
  function groundAt(dx,dz){
   const at=offset+workerX+dx
   const heel=at-.104,toe=at+.206,start=x+(dz-.061)*side
   const sole=px=>liftSurface(start+px*forward,height)-base-px*slope
   // The edge can also support the middle of a boot straddling the lip.
   const edge=(liftEdge-start)/forward
   return heel<edge&&edge<toe?sole(edge):Math.max(sole(heel),sole(toe))
  }
  const worker=walk(t,d,motion,hand,.263+.862*cos(tilt),steer,pump,groundAt)
  worker.position.x=workerX
  contact.position.x=worker.position.x
  return Math.max(0,forks.position.y-gap)
 }
}
