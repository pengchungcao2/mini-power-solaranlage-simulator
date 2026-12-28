// Coordinates are in metres. Only the anchor (x, y, z) and the face ID go in
// the save game. All tool, housing and cable coordinates share these frames.
import {Vector3,Matrix4,Quaternion,MathUtils} from 'three'
import {houseType,houseRange,houseSize,houseRoof} from './house-types.js'
import {resetHouseDesign} from './house-design.js'
import {streamCase,streamTerminals} from './stream5000.js'
import {maxCase} from './solarbank-max.js'
import {sideTerminals,ultraTerminals,hiBatterySize,hiBatterySockets} from './storage-terminals.js'
import {hmsLayout,hmsIds} from './hms-terminals.js'
import {nepTerminals} from './nep-bdm600x.js'
const V=(...v)=>new Vector3(...v),rad=MathUtils.degToRad,deg=MathUtils.radToDeg
const {abs,cos,sin,tan,max,min,ceil}=Math, clamp=MathUtils.clamp
export const mm=n=>Math.round(n*1000)/1000
// The front boundary consists of two runs separated by the 3.60 m drive.
// The positive-X run carries the flexible panels on its street side.
export const boundary={z:12,start:1.86,bays:11,pitch:1.31}
export const fenceAnchor=p=>({x:max(5.15,2.04+p.width*.5),z:boundary.z+.081})
export function shellMetrics(p){
 if(p.retrofitShell)return p.retrofitShell
 const h=houseType(p),roof=houseRoof(p),flat=roof.roof==='flat'
 const {width:bw,depth:extent}=houseSize(p)
 const w=bw+.83,dh=houseRange(p).value,al=rad(roof.pitch),run=(extent+1)*.5
 const flatY=mm(dh+.31),peak=flat?dh+.625:dh+run*tan(al)
 const floorRise=(dh-.04)/h.floors,level=h.id==='apartment'?2:min(1,h.floors-1)
 const deckY=mm(.24+level*floorRise)
 const wallY=h.id==='apartment'&&p.id==='wall'?mm(max(2.54,min(deckY,dh-p.depth-.38))):2.54
 return {bw,w,dh,al,run,peak,extent,flat,flatY,wallY,deckY,floorRise,level,style:h.id,floors:h.floors}
}
// All façades use a local right axis as viewed from outdoors. Drawn
// openings, physical clearance and wiring obstacles come from one schedule.
export function openings(p,wx=shellMetrics(p)){
 const {bw,dh,extent,peak,deckY,flat,style}=wx,wall=p.id==='wall'
 if(style!=='family')return urbanOpenings(p,wx)
 const views={wall:[],back:[],left:[],right:[]}
 for(const i of [-1,0,1])for(let row=0;row<2;row++){
  const x=i*bw*.307,patio=!row&&i!==1
  views.back.push({x,y:row?deckY+1.2:patio?1.414:1.58,w:patio?2.23:i===0?1.34:1.47,h:patio?2.15:1.54,
   pane:(i+2+row*2)%5,blinds:row&&i===1?12:2,modern:flat,patio})
  if((wall&&row)||(i===0&&!row))continue
  if(p.id==='balcony'&&i===0&&row){
   views.wall.push({x:0,y:deckY+1.12,w:2.5,h:2.3,pane:4,patio:true})
   continue
  }
  // On narrower custom houses reserve a masonry pier beside the door for
  // each equipment preset, including the full-height hybrid enclosure.
  const custom=!row&&Number.isFinite(p.houseWidth)
  const frontX=custom?i*max(abs(x),2.85):x
  views.wall.push({x:frontX,y:row?deckY+1.2:wall?1.45:1.58,w:i===0?1.45:1.37,h:1.52,modern:flat,pane:row?i+1:i===1?3:2,
   shutter:!flat&&i!==0&&!(p.id==='balcony'&&row)&&(!custom||abs(frontX)>3.54),transom:!flat&&!row,blinds:i===0?7:i<0?2:11,
   flowers:!!(row&&i!==0&&!flat&&(p.id!=='balcony'||abs(abs(x)-deck(p)/2)>.78))})
 }
 for(const s of [-1,1]){
  const side=s<0?views.left:views.right
  const bays=Number.isFinite(p.houseDepth)&&extent>12?Math.ceil(extent/4.5):2
  for(let y=1.47;y<dh-1;y+=p.houseType?wx.floorRise-.01:2.75)for(let i=0;i<bays;i++){
   const j=i*2-bays+1
   const x=bays===2?j*min(3.21,extent*.245):j*extent*.45/bays,narrow=j*s>0&&y>2
   side.push({x,y,w:narrow?.92:1.265,h:narrow?1.19:1.48,pane:y>2?j+1:j+3,modern:flat,blinds:y<2&&j===1?9:narrow?5:1})
  }
  if(!flat&&peak-dh>1.41)side.push({x:0,y:dh+.588,w:.74,h:.705,pane:3})
 }
 return views
}
// Every bay, its reveal, projecting trim, the cable detour and the equipment
// exclusion zone are generated from this same list. Coordinates face out.
function urbanOpenings(p,wx){
 const {bw,extent,style,wallY,deckY,flat,peak,dh,level,floorRise,floors}=wx
 const views={wall:[],back:[],left:[],right:[]}
 const unit=style==='apartment',single=style==='bungalow',pair=style==='duplex'
 const narrow=style==='townhouse',villa=style==='villa',balcony=p.id==='balcony'
 const modern=!narrow,front=views.wall
 const bays=unit||pair?[-2,-1,0,1,2]:[-1,0,1]
 const pitch=bw/(bays.length+.14)
 const sideBays=extent>12?4:single||pair||villa?2:3
 const add=(target,a)=>{
  const {x,y,w,h,trim}=a
  const margin=trim?.15:.07
  if(target===front){
   // Never draw an opening, reveal or railing through the wall array.
   if(p.id==='wall'&&abs(x)<(w+p.width)/2+margin&&y+h/2+margin>wallY&&y-h/2-margin<wallY+p.depth)return
   if(balcony&&abs(x)<(w+deck(p))/2+.14){
    if(abs(y-deckY+.14)<h/2+.24&&!a.patio)return
    // At the landing, keep the side handrail clear of projecting guards.
    if(abs(abs(x)-deck(p)/2)<w/2+.14&&y>deckY&&y-h/2<deckY+1.32){
     a.guard=false
     if(a.full){a.h=1.32;a.y=deckY+1.38;a.full=false}
    }
   }
  }
  target.push(a)
 }
 for(let row=0;row<floors;row++){
  const base=mm(.24+row*floorRise),landing=balcony&&row===level
  for(const i of bays){
   const x=i*pitch,lit=unit&&row===level&&abs(i)<2
   const shade=(row*3+i+5)%5,blinds=[2,10,5,0,1][shade]
   const common={x,modern,pane:lit?4:shade,blinds,transom:narrow}
   const patio=!row&&(single||i!==1),wide=single||villa
   const backW=patio?min(pitch-.54,wide?2.97:2.1):i===0?1.08:wide?2.27:1.54
   add(views.back,{...common,y:base+(patio?1.174:1.33),w:backW,h:patio?2.15:1.49,
    patio,blinds:patio?1:blinds,trim:narrow})
   if(!row&&!i)continue // Main entrance has its own hardware and opening.
   if(landing&&!i){
    add(front,{x:0,y:deckY+1.12,w:narrow?2.15:2.5,h:2.3,pane:4,modern,patio:true})
    continue
   }
   if(pair&&!row&&i===2){
    add(front,{x,y:1.332,h:2.19,w:1.27,modern,entry:true,patio:true,pane:2,trim:true})
    continue
   }
   const full=row>0&&(villa||(unit&&i!==0)||(narrow&&i===0))
   let w=single?2.57:villa?2.18:unit?i===0?1.32:1.81:narrow?1.31:1.54
   if(!row&&abs(i)===1&&Number.isFinite(p.houseWidth)){
    const trim=pair||villa||single?.115:0
    const inner=2.14+trim,outer=(unit||pair?2*pitch-1:bw/2-.28)-trim
    w=min(w,outer-inner)
    common.x=i*clamp(pitch,inner+w/2,outer-w/2)
   }
   const h=full?2.06:single?1.54:narrow?1.7:1.4
   const y=base+(full?1.127:narrow?1.21:1.295)
   add(front,{...common,w,h,y,full,guard:full,lit,trim:narrow||pair||villa||single||lit,
    transom:narrow||pair&&!row,blinds:lit?2:blinds})
  }
  for(const side of [views.left,views.right]){
   for(let j=0;j<sideBays;j++){
    const x=extent*((j+.5)/sideBays-.5)*.903
    const stair=narrow||unit&&j===1
    add(side,{x,y:base+(stair?1.41:1.28),w:stair?.76:villa?1.87:1.23,h:stair?1.12:1.44,
     modern,blinds:stair?0:(j+row*2)%7,pane:(row+j+Number(side===views.left))%5,transom:narrow})
   }
  }
 }
 if(!flat&&peak-dh>1.41)for(const side of [views.left,views.right])
  side.push({x:0,y:dh+.57,w:.75,h:.72,pane:3,modern})
 return views
}
export function wallObstacles(p,wx=shellMetrics(p)){
 const {extent}=wx,res=openings(p,wx)
 for(const [id,view] of Object.entries(res)){
  const s=id==='left'?-1:id==='right'?1:0
  for(const a of view){
   a.x=s?-extent/2-s*a.x:id==='back'?-a.x:a.x
   if(a.shutter)a.w=a.w*1.94+.14
   if(a.flowers){a.h+=.23;a.y-=.115}
   if(a.trim||a.guard){a.w+=.23;a.h+=.21}
   a.kind=a.patio?'door':'window'
  }
 }
 return res
}
const X=V(1,0,0),Y=V(0,1,0),Z=V(0,0,1),north=V(0,0,-1),west=V(-1,0,0)
const basis=(u,v,n)=>new Quaternion().setFromRotationMatrix(new Matrix4().makeBasis(u,v,n))
export const onRoof=id=>id==='roof'||id==='rearRoof'
export const atGround=id=>id==='ground'||id==='yardBack'||id==='yardLeft'||id==='yardRight'
export const indoors=id=>/^floor[0-9]+$/.test(id)
export const wireFace=id=>atGround(id)?'ground':id
export const deckWidth=p=>p.unitBalcony&&p.id==='balcony'?4.2:max(4.62,p.width+.18)
export const deckDepth=p=>p.unitBalcony&&p.id==='balcony'?1.8:1.86
const deck=p=>p.id==='balcony'?deckWidth(p):0
export function frame(id,label,origin,right,up,width,height,tilt=0){
 const normal=right.clone().cross(up),q=basis(right,up,normal)
 return {id,label,origin,right,up,normal,q,width,height,tilt}
}
export const pointOn=(f,u,v,lift=0)=>f.origin.clone().addScaledVector(f.right,u).addScaledVector(f.up,v).addScaledVector(f.normal,lift)
export function uv(f,c){
 const d=V().copy(c).sub(f.origin)
 return [f.right.dot(d),f.up.dot(d)]
}
// Placement, the room editor and both renderers share the same plan.
// Older sites without a design can preview a furnished floor without
// changing their save, installed equipment or running household.
const previews=new WeakMap()
export function interiorPlan(p){
 if(p.houseDesign)return p.houseDesign
 const old=previews.get(p),{width,depth}=houseSize(p)
 if(old&&old.houseType===houseType(p).id&&old.width===Math.round(width*100)-40&&old.depth===Math.round(depth*100)-40)return old
 const design=resetHouseDesign({...p})
 previews.set(p,design)
 return design
}
// Anchors are stored in world metres. Changing the visible extent must
// never translate an existing installation. Apartment plan 0 is on 2. OG.
export function insideFloors(p,wx=shellMetrics(p)){
 if(p.id==='park')return []
 const {style,level,floors,floorRise,bw,extent}=wx
 const levels=style==='apartment'?[level]:Array.from({length:Math.min(floors,2)},(_,i)=>i)
 const w=(Math.round(bw*100)-40)/100,h=(Math.round(extent*100)-40)/100
 return levels.map((i,index)=>({
  ...frame('floor'+i,'Innen · '+(i?i+'. OG':'Erdgeschoss'),
   V(0,mm(.24+i*floorRise),-extent/2),X,north,w,h),
  level:index
 }))
}
export function surfaces(p,wx=shellMetrics(p)){
 const {bw,w,dh,al,run,peak,extent,flat,flatY,deckY}=wx||shellMetrics(p)
 const yardW=max(13.6,bw+4.4,p.width+.8),depth=max(11.9,p.id==='garden'?p.depth+3:0)
 const out={},add=f=>out[f.id]=f
 if(p.id==='park'){
  add(frame('ground','Gelände',V(0,0,2),X,north,max(16,p.width+4),p.depth+10))
  return out
 }
 add(frame('ground','Garten',V(0,0,depth/2),X,north,yardW,depth))
 for(const f of insideFloors(p,wx))add(f)
 if(flat){
  add(frame('roof','Flachdach',V(0,flatY,-extent/2),X,north,w-.33,extent+.46))
 }else{
  const c=cos(al),s=sin(al),y=peak-.5*run*tan(al)
  add(frame('roof','Dach · vorn',V(0,y,.5-run*.5),X,V(0,s,-c),w-.14,run/c-.19,deg(al)))
  add(frame('rearRoof','Dach · hinten',V(0,y,.5-run*1.5),west,V(0,s,c),w-.14,run/c-.19,-deg(al)))
 }
 add(frame('wall',p.id==='balcony'?'Balkon · Hauswand':'Hauswand',V(0,dh/2,0),X,Y,bw-.18,dh-.04))
 if(p.id==='balcony'){
  const depth=deckDepth(p)
  // The wall preset may stand on the balcony or below it in the garden.
  out.wall.deck={y:mm(deckY+.004),width:deck(p)}
  add(frame('balcony','Balkon · Boden',V(0,mm(deckY+.006),mm((depth-.06)/2)),X,north,deck(p)-.08,mm(depth-.10)))
  add(frame('railIn','Brüstung · innen',V(0,mm(deckY+.612),mm(depth-.07)),west,Y,deck(p)-.07,1.16))
  add(frame('rail','Brüstung · außen',V(0,mm(deckY+.612),mm(depth+.029)),X,Y,deck(p)-.07,1.16))
 }
 add(frame('right','Seitenwand rechts',V(bw/2,dh/2,-extent/2),north,Y,extent-.14,dh-.04))
 add(frame('left','Seitenwand links',V(-bw/2,dh/2,-extent/2),Z,Y,extent-.14,dh-.04))
 add(frame('back','Rückwand',V(0,dh/2,-extent),west,Y,bw-.18,dh-.04))
 if(p.id==='fence'){
  const {start,pitch,bays,z}=boundary,w=pitch*bays
  add(frame('fence','Zaun · außen',V(start+w/2,.82,z+.066),X,Y,w-.28,1.2))
 }
 add(frame('yardLeft','Boden · links',V(-bw/2-2.25,0,-extent/2),Z,X,extent,4.48))
 add(frame('yardRight','Boden · rechts',V(bw/2+2.25,0,-extent/2),north,west,extent,4.48))
 add(frame('yardBack','Boden · hinten',V(0,0,-extent-3.1),west,Z,yardW,6.17))
 return out
}
export function floorY(p,x,z){
 if(p.id==='park'||p.id==='garden'){
  const z0=p.id==='park'?2:1.75+p.depth*.5
  if(abs(x)<ceil(p.width/1.71)*.856+.425&&abs(z-z0)<ceil(p.depth/1.335)*.668+.33)return .044
 }
 if(p.id==='park'||z<0)return 0
 if(abs(x)<1.07&&z<7.8)return z<.5?.24:z<.82?.178:z<1.135?.116:.027
 if(z<.92&&abs(x)<shellMetrics(p).bw/2)return .032
 return 0
}
export function fitPoint(p,f,requestedU,requestedV,padX=0,padY=0){
 const limit=(v,d,pad)=>clamp(mm(v),-max(0,d/2-pad),max(0,d/2-pad))
 const loc=pointOn(f,limit(requestedU,f.width,padX),limit(requestedV,f.height,padY))
 if(atGround(f.id))loc.y=floorY(p,loc.x,loc.z)
 return {x:mm(loc.x),y:mm(loc.y),z:mm(loc.z),face:f.id}
}
export function rayHit(ray,f){
 const d=ray.direction.dot(f.normal)
 if(d>=-1e-5)return null
 const t=f.origin.clone().sub(ray.origin).dot(f.normal)/d
 if(t<=0)return null
 const pos=ray.at(t,V()),[u,v]=uv(f,pos)
 return {t,u,v,pos,f,inside:abs(u)<=f.width/2&&abs(v)<=f.height/2}
}

// Housing envelopes in metres. The installed models and the physical
// cable routes use the same local fittings, independent of the touch HUD.
const envelope={hms:[.261,.180,.0351],hms4:[.331,.218,.0406],
 hms2000:[.331,.218,.0406],hmsmix:[.671,.218,.0406],hmsduo:[.741,.218,.0406],
 solix:[.460,.279,.254],sbmax:maxCase.sbmax,zen:[.3927,.276,.2363]}
export function housing(d){
 const [width,height,depth]=d.size||envelope[d.id],battery=d.kwh>0
 if(d.id==='bdm600x'){
  const connections=nepTerminals(),tip=connections.port(0)
  return {width,height,depth,front:depth/2,plug:tip.z,portY:tip.y,battery,...connections}
 }
 if(hmsIds[d.id]){
  const {dc,ac}=hmsLayout(d,width,height)
  return {width,height,depth,front:depth/2,plug:dc[0].tip.z,portY:dc[0].tip.y,battery,
   port:i=>dc[i].tip.clone(),ac:ac.tip,mc4:dc.map(t=>t.axis),acAxis:ac.axis}
 }
 if(d.micros){
  const front=depth/2,ports=[],units=[],mc4=[]
  for(const [j,id] of d.micros.entries()){
   const count=id==='hms'?2:4,innerTail=j?-1:1,body=housing({id,ports:count,innerTail})
   const at=V((j?1:-1)*(width-body.width)/2,-height/2,(depth-body.depth)/2)
   const shift=at.clone().add(V(0,body.height/2,0))
   units.push({at,offset:ports.length,innerTail})
   mc4.push(...body.mc4)
   for(let i=0;i<count;i++)ports.push(body.port(i).add(shift))
  }
  const plug=front+.055
  return {width,height,depth,front,plug,portY:ports[0].y,port:i=>ports[i].clone(),battery,units,
   mc4,ac:V(0,.067,.153)}
 }
 if(d.brand==='Huawei'){
  const front=depth/2,plug=front+.036,portY=height/2-.46-.035
  const faceWidth=d.map0?.490:.546
  const port=i=>V(faceWidth*(-.32+.46*(i+.5)/d.ports)-.012,portY,plug)
  return {width,height,depth,front,plug,portY,port,ac:V(faceWidth*.301,portY-.023,plug),battery,bottomPorts:true}
 }
 if(['solix','solix4','sbmax','eco','sxt500','sxt500pro','sf2400pro','zen'].includes(d.id)){
  const shape=d.rig?.first.d.size||envelope[d.id]||d.size
  const rear=d.id==='eco'
  const {ac,pv,parallel}=rear?ultraTerminals(...shape):sideTerminals(d.id,...shape)
  const centre=a=>V(a[0],a[1]-shape[1]/2,a[2])
  const port=i=>centre(pv[i]||pv[0])
  return {width,height,depth,front:depth/2,plug:pv[0][2],portY:-height*.30,port,ac:centre(ac),
   parallel:parallel&&centre(parallel),battery,sidePorts:!rear,rearPorts:rear,pvRight:!rear&&pv[0][0]>0}
 }
 if(d.id==='eco5'){
  const {ac,pv}=streamTerminals()
  const centre=a=>V(a[0],a[1]-streamCase[1]/2,a[2])
  const port=i=>centre(pv[i]||pv[0])
  return {width,height,depth,front:depth/2,plug:-depth/2,portY:port(0).y,port,ac:centre(ac),battery,rearPorts:true}
 }
 if(d.acOnly){
  const inv=housing({id:'hms4',ports:4,kwh:0}),dy=height*.314,dz=depth*.5-inv.front
  const at=v=>V(v.x,v.y+dy,v.z+dz)
  // The invoice and the player still survey from the upper HMS lead.
  // The two lower socket faces move with the head when packs are added.
  const head=d.rig?.first,base=head?head.at.clone().add(head.center):V()
  base.y-=(head?.d.size[1]??height)/2
  const {ac,offGrid}=hiBatterySockets(...hiBatterySize)
  const hiAC={grid:V(...ac).add(base),offGrid:V(...offGrid).add(base),
   lift:head?.packCount?head.packCount*head.pack.height:0}
  return {width,height,depth,front:depth/2,plug:inv.plug+dz,portY:inv.portY+dy,port:i=>at(inv.port(i)),ac:at(inv.ac),
   mc4:inv.mc4,acAxis:inv.acAxis,battery,hiAC}
 }
 const spacing=(width-.072)/Math.max(1,d.ports-1),portY=-height*.273
 const front=depth/2,plug=front+(battery?.064:.055)
 const port=index=>V((index-(d.ports-1)*.5)*spacing,portY,plug)
 return {width,height,depth,front,plug,portY,port,ac:V(0,height*.008,plug),battery}
}
export const isWall=f=>f.normal.y<.001
export const canTurn=f=>f.normal.y>.999
// Profiled pans rise up to 64 mm above the structural pitch (roofing.js).
// The pads sit on the crests and a level battery stands vertically above it.
export const tileSeat=.066
export function machinePose(f,anchor,d,oldRoof=false){
 const size=housing(d),{depth,height,battery}=size
 if(d.id==='sbmax')size.maxStand=true
 if(d.id==='bdm600x')size.openStand='NEP'
 if(size.bottomPorts&&!battery)size.openStand=d.map0?'MAP0':'MB0'
 const yaw=canTurn(f)?rad(anchor.yaw||0):0
 const vertical=isWall(f),slope=!!f.tilt
 const back=vertical||slope&&!battery
 // Storage stays upright. Wall versions sit on a carrier, and the sloped
 // mock-up has a level plinth. This is a game, not a mounting approval.
 const n=f.normal
 const facing=back?n.clone():slope?V(0,0,Math.sign(f.tilt)):f.up.clone().negate().applyAxisAngle(Y,yaw)
 const up=back?f.up.clone():Y.clone()
 const right=up.clone().cross(facing)
 const q=basis(right,up,facing),at=V().copy(anchor)
 const tileLift=slope&&battery&&!oldRoof?tileSeat/cos(rad(f.tilt)):0
 const bracket=vertical&&battery,base=slope&&battery?tileLift+.043+tan(abs(rad(f.tilt)))*(depth/2+.033):battery?.039:.094
 const center=at.clone().addScaledVector(back?n:Y,back?depth/2+(size.rearPorts?.10:bracket?.031:slope?.094:.046):height/2+base)
 const local=a=>a.applyQuaternion(q).add(center)
 return {size,f,q,at,center,facing,right,up,vertical,slope,base,back,bracket,tileLift,
  port:i=>local(size.port(i)),ac:local(size.ac.clone()),local}
}
export function equipmentFootprint(f,d,yaw=0){
 const {width,height,depth,battery}=housing(d)
 const h=(isWall(f)||f.tilt&&!battery)?height+.07:(depth+.12)/cos(rad(f.tilt))
 const w=width+.06,c=abs(cos(rad(yaw))),s=abs(sin(rad(yaw)))
 return {w,h,u:(w*c+h*s)*.5+.02,v:(h*c+w*s)*.5+.02}
}
export function deviceAnchor(p,f,d,u,v,yaw=0){
 yaw=canTurn(f)?yaw:0
 const r=equipmentFootprint(f,d,yaw)
 const c={...fitPoint(p,f,u,v,r.u,r.v),yaw}
 if(indoors(f.id))c.level=f.level
 return c
}
// Older paid orders used a small utility bay with no room plan. Recreate
// its exact clamp, including the old narrow edge for an enlarged bank.
// The null plan level only belongs to this restored pose. A fresh placement
// always receives the actual plan level and is checked against the rooms.
export function legacyFloorAnchor(p,f,c,d){
 const {bw,extent}=shellMetrics(p)
 const width=min(4.5,bw*.45-.1),height=min(3.65,extent-.84)
 const origin=V(mm(bw/2-.24-width/2),f.origin.y,mm(-.32-height/2))
 const bay={...f,width,height,origin,level:null}
 return normalizeDevice(p,{[f.id]:bay},c,d)
}
export function defaultAnchor(p,f,d){
 const u=f.id==='ground'?1.75:f.id==='roof'?-f.width*.395:f.id==='balcony'?f.width*.32:f.id==='wall'?1.65:f.id==='rail'?f.width*.38:0
 const v=f.id==='ground'?f.origin.z-(p.id==='park'?p.depth/2+3.45:p.id==='garden'?1.29:1.7)
   :f.id==='wall'?(p.id==='balcony'?shellMetrics(p).deckY+.76:.76)-f.origin.y:f.id==='roof'?f.height*.25:0
 return deviceAnchor(p,f,d,u,v)
}
export function normalizeDevice(p,faces,c,d){
 const f=faces[c?.face]||faces.ground
 if(!Number.isFinite(c?.x)||!Number.isFinite(c?.z))return defaultAnchor(p,f,d)
 const [u,v]=uv(f,{...c,y:c.y??0})
 return deviceAnchor(p,f,d,u,v,Number(c.yaw)||0)
}
export const presetLabels=p=>p.id==='park'?['Am Übergabepunkt','Boden links','Boden rechts']:['Überdacht','An der Wand','Direkte Sonne']
export function fixedAnchor(p,faces,index,d){
 const f=index===2||p.id==='park'?faces.ground:faces.wall
 if(p.id==='park'){
  const z=max(4.75,2+p.depth*.5+.52)
  return deviceAnchor(p,f,d,[.25,-2.14,2.52][index],f.origin.z-z)
 }
 const [x,y,z]=[[1.63,.428,3.72],[-1.71,.448,4.4],[4.12,.62,3.62]][index||0]
 if(f.id==='wall'&&(p.houseType||d.size)){
  // Tall combination units cannot sit under the low shutter sill. Keep
  // presets on the same side of the door, moving to a free masonry pier.
  const {u,v}=equipmentFootprint(f,d),wx=shellMetrics(p)
  const low=p.id==='balcony'&&wx.deckY<1,base=low?wx.deckY:0
  const windows=wallObstacles(p,wx).wall
  const floor=p.id==='wall'?.91:1
  const available=(a,b)=>abs(a)+u<wx.bw/2-.23&&abs(a)>.88+u&&
   (a<0?abs(a+1.05)>.27+u||b+v<.945*floor-.038:abs(a-1.11)>.165+u||b+v<.87)&&
   !(low&&abs(abs(a)-deck(p)/2)<u+.09)&&
   !windows.some(w=>abs(a-w.x)<w.w/2+u+.04&&abs(b-w.y)<w.h/2+v+.04)
  const h=base+max(y,v+(low?.052:.037))
  if(available(x,h))return deviceAnchor(p,f,d,x,h-f.origin.y)
  for(let b=base+max(.42,v+(low?.052:.021));b+v<2.34;b+=.17)
   for(let a=.91+u;a+u<wx.bw/2-.23;a+=.08){
    const side=Math.sign(x)*a
    if(available(side,b))return deviceAnchor(p,f,d,side,b-f.origin.y)
   }
 }
 return deviceAnchor(p,f,d,x,f.id==='wall'?y-f.origin.y:f.origin.z-z)
}
