// Dimensions in metres, local to the pitched roof. +Z points towards the
// eaves and +Y is the roof normal. KSENG R059/RH-0067 manual §§3.21–3.24
// gives the sequence. The relief and tile motion are game approximations.
import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'

export const hookBase=-.011
export const hookSeconds=1.9
export const hookSeat=.636
export const hookIntro=hookSeconds+.45
// Approach a vertical obstruction from above, then seat the frame
// perpendicular to the roof so it clears the next row at tight spacing.
export function roofDescent(target,normal,height){
 const n=height*(1-T.MathUtils.smoothstep(height,.044,.097))
 return target.set(0,height-n,0).addScaledVector(normal,n)
}
export const hookLayer='Ziegeldach · Montagefläche'
export const roofHookPoints=mount=>mount.children[0]?.userData.roofHooks
// Look across the open pan. A tall chimney can stand between the lens
// and the work even when its footprint is entirely outside the module.
export function hookView(n,aim,props,distance=1.33){
 const across=(x,slope=.09)=>new T.Vector3(x,n.y-slope*n.z,n.z+slope*n.y).normalize()
 const preferred=across(.55)
 if(!aim||!props?.length)return preferred
 const fixtures=[]
 for(const {node} of props)if(node.visible&&['scenery-chimney','scenery-skylight'].includes(node.name))
  fixtures.push(new T.Box3().setFromObject(node))
 if(!fixtures.length)return preferred
 // Check the whole opening as well as the centre. Score the default,
 // mirrored and steeper views once, leaving manual orbit unrestricted.
 const samples=[aim]
 for(const x of [-.18,.18])for(const offset of [-.16,.16])
  samples.push(aim.clone().add(new T.Vector3(x,offset*n.z,-offset*n.y)))
 const ray=new T.Ray(),hit=new T.Vector3()
 let best=preferred,score=Infinity
 for(const dir of [preferred,across(-.55),across(.18),across(-.18),across(.35,-.65),across(-.35,-.65)]){
  ray.origin.copy(aim).addScaledVector(dir,typeof distance==='function'?distance(dir):distance)
  let blocked=0
  for(const sample of samples){
   ray.direction.subVectors(sample,ray.origin).normalize()
   if(fixtures.some(box=>box.containsPoint(ray.origin)||ray.intersectBox(box,hit)&&
      hit.distanceToSquared(ray.origin)<sample.distanceToSquared(ray.origin)))blocked+=sample===aim?5:1
  }
  if(!blocked)return dir
  if(blocked<score){best=dir;score=blocked}
 }
 return best
}
export const panProfile=[[-.151,.031],[-.141,.03],[-.13,.021],[-.115,.005],[-.095,.001],
 [-.066,0],[-.042,.002],[-.028,.01],[-.015,.026],[0,.032],[.015,.026],
 [.028,.01],[.042,.002],[.066,0],[.095,.001],[.115,.006],[.13,.022],[.141,.03],[.15,.029]]
const step=T.MathUtils.smoothstep
const underlay=-.016
// The stationary head lap starts beyond the 118 mm seal. Even at full
// rotation the crest of the next pan stays outside the 152 mm ridge cap.
const ridgeLap=.121,ridgeHinge=.225
// blockingProp() leaves 65 mm to a fixture. The rolled crest sweeps
// up to 44 mm uphill (11 mm slide plus rotation of the 42 mm crest).
const panOverhang=.018
const timber=mergeGeometries([
 new T.BoxGeometry(.42,hookBase-underlay,.108),
 new T.BoxGeometry(.102,hookBase-underlay,.222).translate(0,0,-.165)
])

// The save cursor counts only seated hooks with their covers back on.
// Poses also work backwards for cancellation and restored orders.
export function hookPose(t){
 const flip=Math.min(t,(.91-t)*.305/.24)
 return {
  lift:.074*step(flip,0,.123),
  turn:step(flip,.115,.305),
  visible:t>=.315,
  // Start above the raised pans, keeping the jaw inside the downslope
  // edge of a short module even at 45°. The final seating stroke is fixed.
  drop:.251*(1-step(t,.315,hookSeat))+.17*(1-step(t,.315,.446)),
  icon:t<.315?'ArrowUpFromLine':t<.67?'Wrench':'ChevronDown',
  verb:t<.315?'Dachziegel anheben':t<.67?'Dachhaken einsetzen':'Dachziegel zurücklegen'
 }
}
export function hookMotion(node,normal){
 const origin=node.position.clone(),covers=[]
 const motion={origin,covers,time:0,pose(t){
  motion.time=t
  const p=hookPose(t)
  node.visible=p.visible
  node.position.copy(origin).addScaledVector(normal,p.drop)
  for(const {hinge,whole,cut} of covers){
   hinge.position.y=p.lift
   hinge.position.z=hinge.userData.rest-.011*p.turn
   hinge.rotation.x=-.89*p.turn
   whole.visible=!p.visible
   cut.visible=p.visible
  }
 }}
 node.roofMotion=motion
 motion.pose(0)
 return motion
}

export function animateHooks(motions,t,all){
 for(const [i,motion] of motions.entries()){
  const u=!i||all?t:0
  if(motion.time!==u)motion.pose(u)
 }
}

// Draw closed, rolled pans. The end of the pan, including its downturned
// lip, is set back just around the upright. The next course covers the roof
// under the projecting arm, so there is no hole beneath the rail.
function clay(){
 const pos=[],uv=[],colors=[],profile=[],index=[]
 function pan(cell,hinge,cut){
  const {left,right,top,bottom,across,color,matrix,anchor}=cell
  const cx=matrix.elements[12],sx=across/.30
  const [u,v]=[matrix.elements[12],matrix.elements[14]]
  const du=(.93*u+.22*Math.sin(v*42))/.88,dv=(-.95*v+.22*Math.sin(u*42))/.89
  const notch=cut&&anchor
  const xs=panProfile.map(([x])=>cx+x*sx).filter(x=>x>left&&x<right)
  if(notch)for(const edge of [anchor.x-.021,anchor.x+.021]){
   if(edge>left&&edge<right&&!xs.some(x=>Math.abs(x-edge)<1e-8))xs.push(edge)
  }
  xs.push(left,right)
  xs.sort((a,b)=>a-b)
  function vertex(x,z,y,light){
   const f=(x-cx)/sx
   const j=panProfile.findIndex(([a])=>a>=f)
   const [x0,h0]=panProfile[j-1],[x1,h1]=panProfile[j]
   const h=T.MathUtils.lerp(h0,h1,(f-x0)/(x1-x0))
   const s=(z-top)/(bottom-top)
   // Tuck the upper lip beneath the ridge skirt, above the timber deck.
   const height=cell.ridge&&z===top?underlay+.006:h+.010+.017*s
   pos.push(x,height+y,z-hinge)
   profile.push(h,s*.331)
   uv.push(f+du,-s*.331-.087+y+dv)
   const tone=light*(.80+.28*s)
   colors.push(color.r*tone,color.g*tone,color.b*tone)
   return pos.length/3-1
  }
  function quad(a,b,c,d){index.push(a,b,d,b,c,d)}
  // Each run is a thin shell with its own rolled nose and underside.
  for(let i=1;i<xs.length;){
   const x0=xs[i-1]
   const inside=x=>notch&&Math.abs(x-anchor.x)<.021
   const narrow=inside((x0+xs[i])/2)
   const end=narrow?anchor.z-.064:bottom
   // Keep the 4 mm ceramic underside above the highest head lap of the
   // next unmodified course, including its kiln and placement variations.
   const row=[[top,0],[end-.002,0],[end,-.010],[end,-.014],[end-.004,-.004],[top,-.004]]
   let j=i
   while(j+1<xs.length&&inside((xs[j]+xs[j+1])/2)===narrow)j++
   for(const [k,[z,y]] of row.entries()){
    const [z2,y2]=row[(k+1)%row.length],light=[1,.72,.48,.53,.69,.66][k]
    for(let n=i-1;n<=j;n++){
     const a=vertex(xs[n],z,y,light)
     vertex(xs[n],z2,y2,light)
     if(n>=i)quad(a-2,a-1,a+1,a)
    }
   }
   for(const x of [x0,xs[j]]){
    const p=row.map(([z,y])=>vertex(x,z,y,.67))
    for(const ids of [[0,1,4,5],[1,2,3,4]]){
     if(x===x0)ids.reverse()
     quad(...ids.map(k=>p[k]))
    }
   }
   i=j+1
  }
 }
 function mesh(material,name){
  const g=new T.BufferGeometry()
  for(const [key,values,n] of [['position',pos,3],['uv',uv,2],['color',colors,3],['clayProfile',profile,2]])
   g.setAttribute(key,new T.Float32BufferAttribute(values,n))
  g.setIndex(index);g.computeVertexNormals()
  const m=new T.Mesh(g,material)
  m.castShadow=m.receiveShadow=true;m.name=name
  return m
 }
 return {pan,mesh}
}

// The actual rack geometry supplies the anchors, even when a saved layout
// spans several surfaces. Reuse the source roof's material, kiln colours and
// pitch. Only the courses immediately adjoining a hook leave the static batch.
export function roofWorkshop(residence,stage,wood){
 const batch=residence.getObjectByName(hookLayer)
 if(!batch)return
 const {cols,rows,delta,across}=batch.userData.courses
 const work=new T.Group(),cells=new Map()
 work.name='Dachhaken · Eindeckung'
 batch.add(work)
 let ready=false,installed,paint
 function restore(){
  for(const [i,cell] of cells){
   batch.setMatrixAt(i,cell.matrix)
   if(cell.anchor?.motion)cell.anchor.motion.covers.length=0
  }
  if(cells.size)batch.instanceMatrix.needsUpdate=true
  cells.clear()
  work.traverse(m=>{
   if(m.isInstancedMesh)m.dispose()
   else if(m.isMesh)m.geometry.dispose()
  })
  work.clear()
 }
 function scan(){
  if(ready)return
  ready=true
  batch.updateWorldMatrix(true,false)
  const inv=batch.matrixWorld.clone().invert(),anchors=[]
  stage.traverse(mesh=>{
   if(!mesh.userData.roofHooks)return
   const node=mesh.parent
   node.updateWorldMatrix(true,false)
   const motion=node.roofMotion
   const m=node.matrix.clone()
   if(motion)m.setPosition(motion.origin)
   m.premultiply(node.parent.matrixWorld).premultiply(inv)
   for(const [i,point] of mesh.userData.roofHooks.entries()){
    const {x,y,z}=new T.Vector3(...point).applyMatrix4(m)
    const margin=mesh.userData.roofMargins?.[i]??Infinity
    if(Math.abs(y)<.001)anchors.push({x,z,motion,margin})
   }
  })
  // Once the last tile closes, later rail/driver/wiring steps normally
  // share exactly the same roof. Keep its GPU buffers across stage rebuilds.
  const moving=anchors.some(a=>a.motion)
  if(!moving&&paint===batch.material&&installed?.length===anchors.length&&
     anchors.every(({x,z,margin},i)=>x===installed[i].x&&z===installed[i].z&&margin===installed[i].margin))return
  restore()
  installed=moving?null:anchors
  paint=batch.material
  if(!anchors.length)return
  const batten=new T.InstancedMesh(timber,wood,anchors.length)
  batten.name='Dachhaken · Holzauflagen'
  batten.castShadow=batten.receiveShadow=true
  work.add(batten)
  const hidden=new T.Matrix4().makeScale(.0001,.0001,.0001).setPosition(0,-.045,1)
  const edge=.0365*delta/.331
  function cell(row,col){
   const i=row*cols+col
   if(cells.has(i))return cells.get(i)
   const matrix=new T.Matrix4(),color=new T.Color()
   batch.getMatrixAt(i,matrix);batch.getColorAt(i,color)
   batch.setMatrixAt(i,hidden)
   const left=across*(col-cols/2),top=row*delta+edge
   const c={matrix,color,across,left:left+.0016,right:left+across-.0016,
    ridge:row===0,top:row===0?ridgeLap:top+.001,bottom:top+delta-.001}
   cells.set(i,c)
   return c
  }
  for(const [i,anchor] of anchors.entries()){
   const {x,z}=anchor
   batten.setMatrixAt(i,new T.Matrix4().makeTranslation(x,(hookBase+underlay)/2,z-.077))
   // Fit the joint to the hook instead of shifting the hook off the rail.
   // If the foot straddles a side joint, both pans lift together.
   const seam=z-.0425
   // Keep the first course seated under the cap, even for the highest
   // valid panel position. Only the course over the flange can lift.
   const row=T.MathUtils.clamp(Math.round((seam-edge)/delta),2,rows-1)
   const first=Math.max(0,Math.floor((x-.074)/across+cols/2))
   const last=Math.min(cols-1,Math.floor((x+.074)/across+cols/2))
   for(let c=first;c<=last;c++){
    const upper=cell(row-1,c)
    upper.bottom=seam-.001;upper.anchor=anchor
    // Let the stationary overlaps absorb the offset, with a shorter
    // working tile if a full one would sweep into the ridge or skylight.
    upper.top=Math.max(ridgeHinge,seam-delta+.001,z-anchor.margin-panOverhang)
    cell(row-2,c).bottom=upper.top-.002
    cell(row,c).top=seam+.001
   }
  }
  batch.instanceMatrix.needsUpdate=true
  const fixed=clay()
  for(const cell of cells.values()){
   // A shared rail can start 212 mm from the outer hook of the next row.
   // Leave the outer roll seated under the old module. Split at the crest
   // or at a trough to stay between the 71 mm half-flange and the rail.
   if(cell.anchor){
    const centre=cell.matrix.elements[12],x=cell.anchor.x,trough=.066*across/.30
    const gap=Math.abs(x-centre)
    const split=centre+Math.sign(x-centre)*trough*(gap<.079?-1:gap>.205?1:0)
    if(x-cell.left>.205){
     fixed.pan({...cell,right:split-.001},0,false)
     cell.left=split+.001
    }else if(cell.right-x>.205){
     fixed.pan({...cell,left:split+.001},0,false)
     cell.right=split-.001
    }
   }
   const motion=cell.anchor?.motion
   if(!motion){fixed.pan(cell,0,true);continue}
   const hinge=new T.Group(),a=clay(),b=clay()
   hinge.userData.rest=cell.top
   a.pan(cell,cell.top,false);b.pan(cell,cell.top,true)
   const whole=a.mesh(batch.material,'Ziegel · ganz'),cut=b.mesh(batch.material,'Ziegel · Aussparung')
   hinge.add(whole,cut);work.add(hinge)
   motion.covers.push({hinge,whole,cut})
  }
  work.add(fixed.mesh(batch.material,'Ziegel · eingedeckt'))
  for(const {motion} of anchors)if(motion)motion.pose(motion.time)
 }
 return {scan,invalidate(){ready=false},rebuild(){ready=false;scan()},dispose(){restore();work.removeFromParent()}}
}
