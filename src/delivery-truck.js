import * as T from 'three'
import {V,PI,sin,cos,soft,ball,rod,box,mat,group,shade,pack,alu,rubber,iron,dark} from './art.js'
const sides=[-1,1],white=mat(0xe1e7e6,{roughness:.36,metalness:.18})
const windows=mat(0x263e4d,{roughness:.12,metalness:.37,envMapIntensity:1.55,transparent:true,opacity:.58,depthWrite:false})
const rim=new T.TorusGeometry(.17,.013,6,26)
const led=mat(0xfff5df,{emissive:0xffe6c6,emissiveIntensity:1.35}),red=0xc53121,orange=0xe8901c
export const warningLight=mat(0xffae29,{emissive:0xff740a,emissiveIntensity:2.4})
// Travel remaining. Match each shot's incoming speed, then taper both
// speed and acceleration to zero before a door or lift starts moving.
export function braking(u,speed){
 const t=Math.max(0,Math.min(1,u))
 // Integrate a smoothstep velocity ramp after a short cruise.
 const span=2*(1-1/speed)
 if(t<=1-span)return 1-speed*t
 const remaining=(1-t)/span
 return speed*span*remaining**3*(1-.5*remaining)
}
export function vehiclePlate(print,text){
 return print(512,108,(c,w,h)=>{
  c.fillStyle='#efefe7';c.fillRect(0,0,w,h)
  c.fillStyle='#27589c';c.fillRect(0,0,59,h)
  c.fillStyle='white';c.font='bold 32px Arial';c.fillText('D',17,81)
  c.fillStyle='#1f2c30';c.font='bold 77px Arial';c.fillText(text,75,81,435)
 })
}
function livery(c,w,h){
 c.fillStyle='#eef1ef';c.fillRect(0,0,w,h)
 c.fillStyle='#14433e';c.beginPath();c.moveTo(0,h);c.lineTo(0,h*.72);c.lineTo(w,h*.55);c.lineTo(w,h);c.fill()
 c.lineWidth=7;c.strokeStyle='#ed9b31';c.stroke()
 c.beginPath();c.arc(167,196,76,0,2*PI);c.fillStyle='#f6a82a';c.fill()
 c.lineWidth=8;c.strokeStyle='#f1f3eb'
 for(let i=0;i<4;i++){c.beginPath();c.moveTo(31,205+22*i);c.lineTo(318,157+22*i);c.stroke()}
 c.fillStyle='#173e39';c.font='bold 92px Arial';c.fillText('MINI POWER',286,223,w-345)
 c.fillStyle='#ecf1ec';c.font='bold 30px Arial';c.fillText('P H O T O V O L T A I K',69,h-65)
}
function roadWheel(parent,x,s,dual){
 const w=group(parent,x,.402,1.015*s)
 w.name='Rad'
 const disc=(r,z,d,m)=>rod(w,V(0,0,(z-d/2)*s),V(0,0,(z+d/2)*s),r,m)
 if(dual)disc(.401,-.26,.224,rubber)
 disc(.401,0,.202,rubber);disc(.382,0,.235,rubber);disc(.335,0,.244,0x15191e)
 for(let i=0;i<42;i++){
  const a=i*PI/21
  box(w,.394*sin(a),.394*cos(a),0,.044,.014,.184,0x21252a).rotation.z=-a
 }
 disc(.244,0,.25,iron);disc(.225,.122,.023,alu);disc(.202,.134,.015,iron)
 disc(.145,.141,.029,alu);disc(.086,.163,.034,iron)
 for(let i=0;i<8;i++){
  const a=i*PI/4
  for(const [r,h,m] of [[.186,.029,rubber],[.113,.013,dark]]){
   const z=r<.15?.156:.141
   rod(w,V(r*cos(a),r*sin(a),z*s),V(r*cos(a),r*sin(a),(z+.009)*s),h,m)
  }
 }
 pack(w)
 return w
}
function fairing(p){
 const shape=new T.Shape()
 shape.moveTo(-.737,2.741)
 shape.bezierCurveTo(-.651,3.126,.238,3.717,.866,3.722)
 shape.lineTo(1.021,3.715);shape.lineTo(1.021,2.741);shape.closePath()
 const geo=new T.ExtrudeGeometry(shape,{depth:2.021,bevelSegments:4,bevelThickness:.062,bevelSize:.034,curveSegments:18})
 geo.userData.transient=true
 const mesh=new T.Mesh(geo,white)
 mesh.castShadow=mesh.receiveShadow=true;mesh.position.z=-1.011;p.add(mesh)
}
export function cabSeat(c,s,occupied=true){
 const p=group(c,.046,1.655,.586*s)
 soft(p,.206,.332,0,.127,.739,.493,rubber)
 soft(p,.198,.613,0,.139,.312,.262,rubber)
 if(!occupied)return
 soft(p,.074,.148,0,.289,.498,.446,dark)
 soft(p,.03,.148,0,.254,.481,.42,s>0?0xed7819:0xb8c72e)
 ball(p,-.016,.516,0,.213,.294,.193,s>0?0xc19471:0x9e6748)
 ball(p,-.01,.611,0,.241,.15,.212,dark)
 ball(p,-.091,.592,0,.245,.023,.174,dark)
 soft(p,-.101,.531,0,.077,.051,.172,rubber)
 for(const j of sides){
  const z=j*.204
  rod(p,V(.04,.319,z),V(-.059,.126,z),.066,dark)
  rod(p,V(-.059,.126,z),V(-.378,.131,z*.72),.057,dark)
 }
 rod(p,V(-.085,.341,s*.149),V(-.115,-.041,-s*.145),.024,dark)
 if(s===1){
  const steering=new T.Mesh(rim,rubber)
  steering.position.set(-.37,.132,0)
  steering.quaternion.setFromUnitVectors(V(0,0,1),V(.85,-.526,0).normalize())
  p.add(steering)
  rod(p,V(-.37,.132,-.167),V(-.37,.132,.167),.017,rubber)
  rod(p,V(-.37,.132,0),V(-.596,.265,0),.029,dark)
  soft(p,-.365,.126,0,.053,.069,.113,rubber)
 }
}
function cab(frame,plate,lamps){
 // Cab-over chassis with a raked windscreen and an integrated roof deflector.
 const c=group(frame,-6.47,0,0)
 soft(c,.04,1.277,0,2.117,.761,2.221,white)
 soft(c,.835,2.012,0,.351,1.269,2.154,white)
 box(c,.694,2.081,0,.119,1.018,2.02,rubber)
 soft(c,-.631,1.654,0,.58,.164,2.022,dark)
 box(c,-.887,2.111,0,.022,1.063,2.149,windows).rotation.z=-.194
 for(const [x,y] of [[-.992,1.594],[-.788,2.624]])box(c,x,y,0,.068,.052,2.116,rubber)
 soft(c,.104,2.687,0,1.876,.162,2.232,white)
 fairing(c)
 soft(c,.022,.656,0,1.712,.619,1.665,dark)
 soft(c,-.791,.625,0,.559,.678,2.197,white)
 soft(c,-1.052,.411,0,.134,.217,2.244,rubber)
 soft(c,-1.058,1.058,0,.142,.962,1.286,dark)
 soft(c,-1.122,1.037,0,.032,.751,1.142,rubber)
 for(let j=0;j<7;j++)box(c,-1.144,.707+j*.105,0,.021,.022,1.101,j===6?alu:dark)
 soft(c,-1.157,1.247,0,.024,.047,.273,alu)
 box(c,-1.164,.697,0,.009,.139,.546,dark)
 box(c,-1.172,.697,0,.009,.112,.518,plate)
 for(const s of sides){
  const z=1.079*s
  cabSeat(c,s)
  box(c,-.113,2.114,z,1.522,.981,.017,windows)
  box(c,-.785,2.114,z,.162,1.018,.027,windows).rotation.z=-.171
  soft(c,.778,2.137,z,.392,1.081,.077,white)
  soft(c,-.063,2.136,z,.049,1.008,.046,rubber)
  rod(c,V(-.979,1.606,z),V(-.792,2.626,z),.055,white)
  box(c,.715,1.349,1.117*s,.012,.716,.013,iron)
  box(c,-.101,1.629,1.109*s,1.615,.033,.021,dark)
  box(c,-.135,1.047,1.113*s,1.682,.01,.015,iron)
  box(c,-.965,1.304,1.111*s,.01,.526,.014,iron)
  soft(c,.55,1.519,1.121*s,.182,.047,.03,rubber)
  for(const h of [1.804,2.423])rod(c,V(-.793,h,z),V(-.951,h-.028,1.314*s),.024,dark)
  soft(c,-.944,2.163,1.304*s,.181,.443,.166,rubber)
  soft(c,-.941,1.873,1.304*s,.177,.127,.148,dark)
  soft(c,-.844,2.161,1.305*s,.02,.401,.136,iron)
  soft(c,-1.077,.957,.873*s,.099,.272,.391,dark)
  soft(c,-1.131,1.024,.887*s,.027,.077,.359,led)
  soft(c,-1.131,.928,.871*s,.027,.063,.237,alu)
  soft(c,-1.105,.857,1.015*s,.038,.053,.106,orange)
  box(lamps,-7.598,.857,1.015*s,.01,.05,.101,warningLight)
  rod(c,V(-1.026,1.702,s*.073),V(-1.021,1.759,s*.795),.015,rubber)
  rod(c,V(-1.03,1.635,s*.84),V(-1.03,1.732,s*.447),.012,rubber)
  for(let j=0;j<2;j++){
   box(c,-.683,.398+j*.217,s*1.058,.465,.067,.201,dark)
   box(c,-.683,.431+j*.217,s*1.057,.425,.014,.196,iron)
  }
  for(let j=0;j<3;j++)soft(c,-.659+j*.568,2.758,s*1.088,.105,.044,.041,orange)
 }
}
// Poseable hydraulic tail lift. Both piston rods stay attached as the deck travels.
export const bed=.906,deck=.051,rampLength=3.045
const hinge=.057,lipLength=.51
export const liftEdge=hinge+rampLength
export function liftSurface(x,height){
 return height*(1-T.MathUtils.clamp((x-liftEdge)/lipLength,0,1))
}
// The shutter follows a quarter-circle track below the roof. Only the
// individual slats move, their height and the handle stay constant.
const shutterStock=new T.BoxGeometry()
function rollDoor(truck){
 const door=group(truck,-.011,bed,0),handle=group(door)
 door.name='Rolltor'
 const count=17,pitch=.171,radius=.215,bend=2.629,arc=radius*PI/2
 const slats=new T.InstancedMesh(shutterStock,white,count)
 const joints=new T.InstancedMesh(shutterStock,iron,count)
 for(const mesh of [slats,joints]){
  mesh.frustumCulled=false;mesh.castShadow=mesh.receiveShadow=true
  mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
  door.add(mesh)
 }
 box(handle,.029,0,0,.022,.071,.412,rubber)
 for(const s of sides)box(handle,.026,0,s*.216,.034,.083,.05,iron)
 const scratch=new T.Object3D()
 function track(o,distance){
  const angle=Math.max(0,Math.min(PI/2,(distance-bend)/radius))
  o.rotation.z=angle
  o.position.set(-radius*(1-cos(angle))-Math.max(0,distance-bend-arc),
   Math.min(bend,distance)+radius*sin(angle),0)
 }
 let last
 return amount=>{
  if(amount===last)return
  last=amount
  const rise=(bend+arc)*amount
  track(handle,rise+pitch*1.5)
  for(let i=0;i<count;i++){
   const base=rise+i*pitch
   track(scratch,base+.5*pitch);scratch.scale.set(.035,pitch-.003,2.284)
   scratch.updateMatrix();slats.setMatrixAt(i,scratch.matrix)
   track(scratch,base);scratch.scale.set(.04,.011,2.287)
   scratch.updateMatrix();joints.setMatrixAt(i,scratch.matrix)
  }
  slats.instanceMatrix.needsUpdate=joints.instanceMatrix.needsUpdate=true
 }
}
export function lorry(root,print){
 const truck=group(root),frame=group(truck),wheels=[],links=[],lamps=group(truck)
 truck.name='Kofferwagen'
 const decal=print(1024,546,livery),plate=vehiclePlate(print,'SW  ·  PV  48')
 const warning=print(512,64,(c,w,h)=>{
  c.fillStyle='#faf8f3';c.fillRect(0,0,w,h)
  c.lineWidth=37;c.strokeStyle='#bc3526'
  for(let x=-32;x<w+128;x+=74){c.beginPath();c.moveTo(x,0);c.lineTo(x-54,h);c.stroke()}
 })
 cab(frame,plate,lamps)
 const shutter=rollDoor(truck)
 box(frame,-3.583,.551,0,6.874,.222,1.253,dark)
 box(frame,-2.681,bed-.046,0,5.363,.074,2.506,iron)
 box(frame,-2.68,bed-.012,0,5.36,.024,2.463,0x656462)
 box(frame,.024,bed-.022,0,.061,.043,2.364,iron)
 box(frame,.031,3.717,0,.027,.331,2.335,white)
 box(frame,.047,3.572,0,.004,.038,2.339,iron)
 box(frame,-5.301,2.398,0,.105,3.021,2.467,white)
 box(frame,-2.671,3.902,0,5.334,.108,2.516,white)
 for(const s of sides){
  for(const x of [-6.341,-1.366]){
   wheels.push(roadWheel(truck,x,s,x>-2))
   shade(truck,x,.005,s*.988,1.522,.748)
   for(let j=-5;j<=5;j++){
    const a=j*.264
    box(frame,x+.452*sin(a),.405+.452*cos(a),s*.984,.134,.042,.403,rubber).rotation.z=-a
   }
   box(frame,x+.494,.321,s*.952,.043,.436,.372,dark)
  }
  soft(frame,-3.937,.469,.934*s,1.072,.491,.44,iron)
  for(const x of [-4.277,-3.607])box(frame,x,.469,.94*s,.061,.502,.45,dark)
  for(let j=0;j<2;j++)box(frame,-3.56,.305+j*.205,1.199*s,3.024,.097,.043,alu)
  box(frame,-2.662,2.396,s*1.218,5.313,2.989,.063,white)
  box(frame,-2.666,2.398,s*1.253,5.252,2.916,.011,decal)
  for(const x of [-5.284,-.055])box(frame,x,2.41,s*1.23,.093,3.055,.084,alu)
  for(const y of [.931,3.857])box(frame,-2.68,y,s*1.254,5.341,.081,.029,alu)
  for(const y of [1.355,2.16])box(frame,-2.682,y,s*1.179,5.259,.071,.032,iron)
  for(let j=0;j<6;j++)box(frame,-.151-j*.994,.813,s*1.26,.129,.054,.03,orange)
  for(const y of [.772,3.745])box(frame,.019,y,s*1.166,.046,.159,.092,red)
  box(frame,.01,2.432,s*1.184,.079,2.969,.096,alu)
  box(frame,-.087,.668,s*.902,.243,.183,.447,rubber)
  box(frame,.04,.668,s*.969,.027,.123,.22,red)
  box(frame,.046,.668,s*.796,.027,.123,.112,orange)
  box(lamps,.064,.668,s*.796,.01,.114,.103,warningLight)
  for(let i=0;i<2;i++){
   const a=V(-.92+i*.322,.308+i*.209,s*.812)
   const tube=rod(truck,a,V(.08,.84,a.z),.057,dark),shaft=rod(truck,a,V(.08,.84,a.z),.021,alu)
   links.push({a,tube,shaft})
  }
 }
 shade(truck,-3.773,.003,0,9.043,3.41,false,true)
 shade(truck,-3.773,.004,0,8.92,2.894)
 const lift=group(truck,hinge,bed,0)
 lift.name='Ladebordwand'
 box(lift,rampLength/2,-.019,0,rampLength,.038,2.49,alu)
 for(let i=0;i<34;i++)box(lift,.063+i*.088,-.001,0,.006,.003,2.481,iron)
 for(const s of sides){
  box(lift,rampLength/2,.006,1.182*s,rampLength,.008,.075,orange)
  box(lift,rampLength/2,-.019,1.25*s,rampLength,.062,.013,warning)
  box(lift,rampLength/2,-.042,.769*s,rampLength-.084,.016,.092,iron)
  box(lift,rampLength-.108,-.041,.996*s,.133,.009,.404,red)
 }
 for(const s of sides)box(lift,1.352,-.043,s*1.092,2.36,.01,.114,warning)
 box(lift,.356,-.044,0,.534,.123,.009,plate).rotation.set(0,PI/2,-PI/2,'ZYX')
 const shadow=shade(truck,1.541,.005,0,3.684,3.163,false,true)
 pack(frame);pack(lift);pack(lamps)
 // The thin sliding toe bridges the last 51 mm down to the road. Keep it
 // separate from the static batches so it can retract before folding.
 const profile=new T.Shape()
 profile.moveTo(0,0);profile.lineTo(lipLength,-deck);profile.lineTo(0,-.038);profile.closePath()
 const toe=new T.Mesh(new T.ExtrudeGeometry(profile,{depth:2.49,bevelEnabled:false}),alu)
 toe.geometry.userData.transient=true
 toe.position.set(rampLength,0,-1.245)
 toe.castShadow=toe.receiveShadow=true
 lift.add(toe)
 return function pose(x,opening,door,lower,seconds=0){
  truck.position.set(x,0,17.5)
  lamps.visible=seconds>1.45&&Math.floor(seconds*3)%2===0
  for(const w of wheels)w.rotation.z=-x/.402
  lift.rotation.z=(1-opening)*PI/2
  lift.position.y=bed-(bed-deck)*lower
  toe.scale.x=T.MathUtils.smoothstep(lower,.91,1)
  toe.visible=toe.scale.x>0
  shutter(door)
  const reach=cos(lift.rotation.z)
  shadow.scale.x=reach*3.65;shadow.position.x=hinge+reach*rampLength/2
  for(const {a,tube,shaft} of links){
   const end=V(.044,-.028,a.z).applyQuaternion(lift.quaternion).add(lift.position),v=end.clone().sub(a)
   const angle=Math.atan2(-v.x,v.y)
   for(const [part,k,r] of [[tube,0,.64],[shaft,.64,.36]]){
    part.position.copy(a).addScaledVector(v,k+r/2)
    part.scale.y=r*v.length();part.rotation.z=angle
   }
  }
 }
}
