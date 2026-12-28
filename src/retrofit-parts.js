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
 return {id,width:batteryWidth(id),height:id==='bp5000'?.310:id==='ab2000l'?.201:h,depth}
}
export function retrofitPack(dev,packId){
 const {id,height,depth}=packSpec(dev,packId)
 if(!cache.has(id)){
  const s=workshop('expansion')
  expansionModel(s,id,batteryCase(id)[0],height,depth,true)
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
const housings={dock:[.429,.345,.1745],gateway:[.4189,.2537,.110],cable:[.080,.036,.058]}

// AE100. Keep the raised selector and the recessed blue and red side
// covers inside the old envelope so a loaded wall installation still fits.
function dockCase(s,w,h,d){
 const top=h-.023,z=d/2,lower=top*.345
 s.box(0,top/2,-.006,w-.036,top,d-.012,ink,.006)
 s.box(0,lower/2,z-.008,w-.005,lower,.016,0x151619,.004,'glass')
 s.box(0,(top+lower)/2,z-.008,w-.005,top-lower-.002,.016,0x818285,.003)
 for(const sign of twice){
  const x=sign*(w/2-.009),c=sign>0?0x903935:0x264f89
  s.box(x,top*.24,-.006,.020,top*.48,d-.012,ink,.002)
  s.box(x,top*.977,-.006,.020,top*.046,d-.012,ink,.002)
  for(const end of twice)s.box(x,top*.717,end*(z-.019)-.006,.020,top*.476,.026,ink,.002)
  s.pin(sign*(w/2-.017),top*.713,0,.063,.003,boot,'x','body',24)
  s.pin(sign*(w/2-.010),top*.713,0,.05,.012,c,'x','body',24)
  s.pin(sign*(w/2-.004),top*.713,0,.042,.002,c,'x','body',20)
  s.box(sign*(w/2-.008),top*.866,0,.013,.017,.068,c,.002)
  s.box(sign*(w/2-.006),top*.556,0,.010,.025,.024,c,.003)
 }
 s.pin(w*.359,top+.011,-.023,.036,.024,boot,'y','body',24)
 s.pin(w*.359,top+.022,-.023,.031,.002,0x313236,'y','body',24)
 s.label('ANKER',0,top*.738,z+.0008,.104,.031,'#f5f5f5',0,0,{fit:true})
 s.label('S O L I X',0,top*.655,z+.0008,.101,.02,'#f5f5f5',0,0,{fit:true})
 for(let i=0;i<6;i++)s.plate((i-2.5)*.052,.023,z+.001,.021,.003,.001,0x37b8fc,0,'led')
 s.pin(0,.044,z+.001,.006,.003,0x414347)
}

// STREAM Gateway. Short underside glands and side button are decorative.
// The front controls retain their original centre and hit area.
function gatewayCase(s,w,h,d){
 const base=.035,z=d/2,y=(h+base)/2
 s.box(0,y,-.008,w-.030,h-base,d-.016,0x3e4043,.004)
 s.box(0,y,z-.010,w-.018,h-base-.001,.020,0xa7a8aa,.004)
 s.box(0,base+.005,z-.001,w-.021,.011,.003,0x4c4e50,.001)
 for(const sign of twice)s.box(sign*(w/2-.008),y,z-.018,.018,h-base,.012,ink,.002)
 s.pin(w/2-.008,y,-.015,.017,.016,boot,'x','body',20)
 s.pin(w/2-.001,y,-.015,.015,.003,0x818285,'x','body',20)
 s.label('ECOFLOW',-w*.342,h*.484,z+.0007,.074,.013,'#545659',0,0,{fit:true})
 for(const x of [.073,.131]){
  s.pin(x,.032,-.004,.026,.008,ink,'y','body',8)
  s.pin(x,.021,-.004,.019,.016,boot,'y')
  s.pin(x,.012,-.004,.022,.015,ink,'y','body',8)
  s.pin(x,.003,-.004,.017,.006,boot,'y')
 }
}
export function retrofitHub(hub){
 if(cache.has(hub))return cache.get(hub).clone()
 const [w,h,d]=housings[hub],z=d/2,dock=hub==='dock'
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
  if(dock)dockCase(s,w,h,d)
  else gatewayCase(s,w,h,d)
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
