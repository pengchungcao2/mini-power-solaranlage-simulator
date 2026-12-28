// Reuse the comparison models for expansion packs in the installation scene.
// Each returned group is bottom-centred. Copies borrow the cached buffers.
import {controllerMM} from './controller-spec.js'
import {dockCase,gatewayCase} from './controller-cases.js'
import {workshop,ink,boot,metal,rim,twice} from './lab-hardware-geometry.js'
import {batteryCase,batteryWidth,expansionModel} from './lab-hardware-models.js'

const cache=new Map()
const defaults={sbmax:'bp7000',solix:'bp2700',solix4:'bp5000',hiAC:'hb4020s',hiX:'hb4020s',zen:'ab2000l',eco5:'stream5000ext',
 sxt500:'sxtb500',sxt500pro:'sxtb500',sf2400pro:'ab3000l'}
export function packSpec(dev,packId){
 const def=defaults[dev.id||dev]
 const id=packId==='stream5000'?'stream5000ext':packId||def
 if(!Object.values(defaults).includes(id))throw Error('Missing expansion model for '+(dev.id||dev))
 const [,h,depth]=batteryCase(id)
 // The BP5000's top connector disappears inside the next battery.
 return {id,width:batteryWidth(id),height:id==='bp5000'?.310:id==='ab2000l'?.201:h,depth}
}
export function retrofitPack(dev,packId,uncovered=false){
 const {id,height,depth}=packSpec(dev,packId)
 // A shipment has just one exposed plug. Keep the installation pitch
 // separate from that projection, so the top assembly can slide over it.
 const exposed=uncovered&&['bp2700','bp5000','bp7000','ab2000l','ab3000l','sxtb500','hb4020s'].includes(id)
 const cacheKey=exposed?id+'-loose':id
 if(!cache.has(cacheKey)){
  const s=workshop('expansion')
  expansionModel(s,id,batteryCase(id)[0],height,depth,true,exposed)
  // The BP7000's valve projects only on the right. Keep the centreline
  // of the runners under the head, independently of that small projection.
  const unit=s.finish({id},id==='bp7000')
  const bounds=unit.userData.size
  if(!exposed)unit.scale.y=height/bounds.y
  unit.userData.size={width:bounds.x,height,depth:bounds.z}
  unit.name='Expansion · '+id
  cache.set(cacheKey,unit)
 }
 return cache.get(cacheKey).clone()
}

// Case envelopes in metres, W x H x D. AE100 data sheet, EcoFlow STREAM
// Gateway manual. Connectors are enlarged front-facing game controls.
export function retrofitHub(hub){
 if(cache.has(hub))return cache.get(hub).clone()
 const [w,h,d]=hub==='cable'?[.080,.036,.058]:controllerMM[hub].map(mm=>mm/1000)
 const z=d/2,dock=hub==='dock'
 const s=workshop(hub)
 if(hub==='cable'){
  // STREAM 0.55 m jumper. One moulded elbow; the opposite plug is mirrored
  // across the tray. Its strain relief and mating collar meet at 90 degrees.
  const y=h/2,x=.022
  s.pin(-.029,y,0,.011,.022,boot,'x')
  for(const offset of [-.035,-.028])s.pin(offset,y,0,.014,.004,ink,'x')
  s.box(.002,y,0,.055,.033,.032,0x303338,.008)
  for(const sign of twice)for(const dz of [-.007,0,.007])
   s.box(-.003,y+sign*.0164,dz,.028,.0016,.002,boot,.0006)
  s.pin(x,y,.005,.017,.041,boot,'z','body',20)
  s.pin(x,y,.026,.018,.018,ink,'z','body',24)
  s.pin(x,y,.035,.015,.008,boot,'z','body',16)
  s.pin(x,y,.039,.011,.002,0x080a0b,'z')
  for(const i of [-1,0,1])s.pin(x+i*.005,y+(i?-.003:.005),.04,.0013,.0006,metal)
  s.anchor('left',-w/2,y,0)
  s.anchor('right',x,y,.0403)
 }else{
  // The existing wall fixture projects a millimetre on either side.
  if(dock)dockCase(s,w+.002,h,d,true)
  else gatewayCase(s,w+.002,h,d,true)
  // The Dock has four device inputs. Keep its spare socket capped in
  // the three-head game. A Gateway has three. Neither shares a grid jack.
  const jacks=dock?['left','grid','right','third','fourth']:['left','grid','right','third']
  for(const [i,key] of jacks.entries()){
   const x=(i-(jacks.length-1)/2)*w*(dock?.181:.214),y=h*.246
   const grid=key==='grid',spare=key==='fourth'
   s.pin(x,y,z+.004,.026,.008,boot)
   s.pin(x,y,z+.017,.018,.023,ink)
   s.pin(x,y,z+.026,.019,.005,grid?0x27978b:metal)
   s.pin(x,y,z+.032,spare?.021:.014,.008,boot)
   if(!spare)s.pin(x,y,z+.035,.016,.001,rim)
   s.anchor(key,x,y,z+.036)
   s.label(grid?'GRID':'AC '+(i||1),x,h*.405,z+.001,.042,.011,'#262d32')
  }
 }
 const node=s.finish({id:hub}),{size,ports}=node.userData
 node.name=hub==='cable'?'STREAM · Parallel':dock?'SOLIX · Power Dock':'STREAM · Gateway'
 node.userData.size={width:size.x,height:size.y,depth:size.z}
 node.userData.ac=ports.grid||null
 node.userData.pv=hub==='cable'?[ports.left,ports.right]:[ports.left,ports.right,ports.third]
 cache.set(hub,node)
 return node.clone()
}
