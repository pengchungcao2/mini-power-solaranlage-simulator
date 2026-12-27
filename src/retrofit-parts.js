// Reuse the comparison models for expansion packs in the installation scene.
// Each returned group is bottom-centred. Copies borrow the cached buffers.
import {workshop,ink,boot,metal,rim,twice} from './lab-hardware-geometry.js'
import {batteryCase,batteryWidth,expansionModel} from './lab-hardware-models.js'

const cache=new Map()
const defaults={solix:'bp2700',solix4:'bp5000',hiAC:'hb4020s',hiX:'hb4020s',zen:'ab2000l',eco5:'stream5000ext',
 sxt500:'sxtb500',sxt500pro:'sxtb500',sf2400pro:'ab3000l'}
export function packSpec(dev,packId){
 const def=defaults[dev.id||dev]
 const id=packId==='stream5000'?'stream5000ext':packId||def
 if(!Object.values(defaults).includes(id))throw Error('Missing expansion model for '+(dev.id||dev))
 const [,h,depth]=batteryCase(id)
 // The BP5000's top connector disappears inside the next battery.
 return {id,width:batteryWidth(id),height:id==='bp5000'?.310:h,depth}
}
export function retrofitPack(dev,packId){
 const {id,height,depth}=packSpec(dev,packId)
 if(!cache.has(id)){
  const s=workshop('expansion')
  expansionModel(s,id,batteryCase(id)[0],height,depth)
  const unit=s.finish({id})
  const bounds=unit.userData.size
  unit.scale.y=height/bounds.y
  unit.userData.size={width:bounds.x,height,depth:bounds.z}
  unit.name='Expansion · '+id
  cache.set(id,unit)
 }
 return cache.get(id).clone()
}

// Case envelopes in metres, W x H x D. AE100 data sheet, EcoFlow STREAM
// Gateway manual. Connectors are enlarged front-facing game controls.
const housings={dock:[.429,.345,.1745],gateway:[.4189,.2537,.110],cable:[.080,.034,.034]}
export function retrofitHub(hub){
 if(cache.has(hub))return cache.get(hub).clone()
 const [w,h,d]=housings[hub],z=d/2,dock=hub==='dock'
 const s=workshop(hub)
 if(hub==='cable'){
  // Inline plug only. An Ultra pair does not get a third cabinet.
  s.pin(0,h/2,0,h/2,w,boot,'x')
  for(const sign of twice){
   s.pin(sign*.022,h/2,0,h*.53,.008,metal,'x')
   s.anchor(sign===1?'right':'left',sign*w/2,h/2,0)
  }
 }else{
  s.box(0,h/2,-.005,w,h,d-.010,dock?ink:0x494e4f,.014)
  s.box(0,h/2,z-.009,w-.006,h-.006,.018,dock?0xabb2b7:0xf0f0ef,.008)
  const screenW=dock?w-.006:w*.63
  s.box(0,h*.69,z+.002,screenW,h*.22,.009,ink,.004,'glass')
  s.label(dock?'SOLIX   /   POWER DOCK':'EcoFlow   /   STREAM Gateway',0,h*.72,z+.007,w*.465,.021)
  s.box(0,h*.632,z+.007,.067,.0028,.001,0xffffff,0,'led')
  for(const sign of twice){
   for(let j=0;j<9;j++)s.box(sign*w/2,h*(.35+j*.05),0,.002,.003,d*.67,boot)
   for(const y of [.08,.91])s.pin(sign*w*.445,h*y,z+.001,.004,.002,rim)
  }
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
