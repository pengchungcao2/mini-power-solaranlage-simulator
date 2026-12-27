import {group,box,soft,rod,post,ball,mat,pack,V,wood,iron,dark,alu,PI,paint,shade} from './art.js'
import {enterHome,watts,isOn,titleFor,size,dividers,furniture,rooms,depth} from './room-plan.js'
import {applianceModel} from './appliance-models.js'
import {showerGlass} from './decor-models.js'
import {createElement as makeIcon,Fan,Tv,Monitor,LampFloor,Refrigerator,WashingMachine,Microwave,CupSoda,Wind,GlassWater,
 Sandwich,Coffee,Blend,CookingPot,Flame,Snowflake,CircleDot,Laptop,Printer,Router,Smartphone,Tablet,FileX2,HardDrive,LampDesk,
 Gamepad2,Speaker,Projector,AlarmClock,AudioLines,Fish,Scissors,Footprints,Piano,Brush,Shirt,Sparkles,Bot,ShowerHead,
 Cylinder,ChevronsDownUp,AirVent,Waves,Droplets,Droplet,Heater,ThermometerSun,CarFront,Bike,RotateCw,PlugZap,
 Sprout,CloudRain,SprayCan,Leaf,LampWallUp,Drill,Disc3,Gauge,Hammer,Box,Trash2,PenTool,BatteryCharging,
 BedSingle,Armchair,Ear,HeartPulse,Accessibility,Wheat,Egg,Grid2X2} from 'lucide'
const symbols={
 tv:Tv,fan:Fan,pc:Monitor,lamp:LampFloor,fridge:Refrigerator,washer:WashingMachine,oven:Microwave,kettle:CupSoda,dryer:Wind,dish:GlassWater,
 microwave:Microwave,toaster:Sandwich,coffee:Coffee,blender:Blend,rice:CookingPot,fryer:Flame,freezer:Snowflake,hob:CircleDot,
 laptop:Laptop,monitor:Monitor,printer:Printer,router:Router,phone:Smartphone,tablet:Tablet,shredder:FileX2,nas:HardDrive,desklight:LampDesk,
 console:Gamepad2,stereo:Speaker,projector:Projector,radio:AlarmClock,speaker:AudioLines,aquarium:Fish,sewing:Scissors,treadmill:Footprints,piano:Piano,
 hairdryer:Wind,shaver:Scissors,toothbrush:Brush,iron:Shirt,vacuum:Sparkles,robot:Bot,instant:ShowerHead,boiler:Cylinder,straightener:ChevronsDownUp,
 aircon:AirVent,purifier:Waves,humidifier:Droplets,dehumidifier:Droplet,heater:Heater,heatpump:ThermometerSun,wallbox:CarFront,ebike:Bike,pump:RotateCw,
 gardenpump:Sprout,rainpump:CloudRain,pondpump:Waves,poolpump:Droplets,pressurewash:SprayCan,mower:Leaf,hedge:Scissors,mowdock:Bot,floodlight:LampWallUp,
 drillpress:Drill,anglegrinder:Disc3,sander:CircleDot,jigsaw:Hammer,print3d:Box,shopvac:Trash2,compressor:Gauge,solder:PenTool,toolcharge:BatteryCharging,
 blanket:BedSingle,footwarm:Footprints,massage:Armchair,hearing:Ear,oxygen:HeartPulse,scooter:Accessibility,bread:Wheat,egg:Egg,waffle:Grid2X2
}

// World units are metres, plan coordinates centimetres. No scene rebuild when
// the simulated household crosses a timer boundary.
const ivory=0xeee9dd,oak=0xab7b53,cloth=0x557c7b
const awake=mat(0x66ccce,{emissive:0x276d80}),led=mat(0x6eedb2,{emissive:0x52c983})
const glass=mat(0x253643,{roughness:.19,metalness:.29}),warm=mat(0xffe6b6,{emissive:0xd6812a})
const cyl=(p,x,y,z,r,h,m)=>rod(p,V(x,y,z),V(x,y,z+h),r,m)
const legs=(t,h,w,d)=>{for(const a of [-1,1])for(const b of [-1,1])box(t,a*w/2,h/2,b*d/2,.055,h,.055,iron)}
function monitor(t,x,y,z,w,signal){
 const h=w*.56
 soft(t,x,y+h/2,z,w,h,.064,0x1d2b35)
 box(t,x,y-.074,z,.071,.15,.046,iron)
 box(t,x,y-.143,z,.33,.021,.153,dark)
 signal(()=>box(t,x,y+h/2,z+.034,w-.04,h-.04,.006,glass),awake)
 signal(()=>box(t,x+w*.38,y+.014,z+.038,.032,.009,.009,iron),led)
}
const glow=new Map()
const showerPane=mat(showerGlass,{roughness:.16,metalness:.1,transparent:true,opacity:.2,depthWrite:false})
showerPane.userData.noShadow=true
function newAppliance(t,type,signal){
 const [,,width,depth]=furniture[type]
 let height=0
 for(const [form,x,y,z,w,h,d,paintOff,paintOn,diameter] of applianceModel(type,width,depth)){
  const place=()=>{
   if(form===3)return rod(t,V(x/100,y/100,z/100),V(w/100,h/100,d/100),diameter/200,paintOff)
   if(form===1){
    const disc=post(t,x/100,y/100,z/100,w/200,h/100,paintOff)
    disc.scale.z=d/100
    return disc
   }
   const draw=form===4?soft:form===2?ball:box
   return draw(t,x/100,y/100,z/100,w/100,h/100,d/100,type==='shower'&&paintOff===showerGlass?showerPane:paintOff)
  }
  height=Math.max(height,form===3?Math.max(y,h)+diameter*.5:y+h*.5)
  if(paintOn){
   if(!glow.has(paintOn))glow.set(paintOn,mat(paintOn,{emissive:paintOn,emissiveIntensity:.48}))
   signal(place,glow.get(paintOn))
  }else place()
 }
 return height/100+.09
}
function decorate(t,a,signal){
 switch(a.type){
 case 'tv':
  legs(t,.1,1.66,.35)
  soft(t,0,.276,0,1.90,.37,.49,oak)
  for(let i=-1;i<=1;i++)box(t,i*.615,.274,.251,.60,.325,.025,ivory)
  monitor(t,0,.62,0,1.42,signal)
  return 1.53
 case 'pc':
  box(t,0,.746,-.33,1.55,.071,.76,oak)
  for(const x of [-.7,.7])for(const z of [-.63,-.03])box(t,x,.37,z,.046,.74,.046,iron)
  monitor(t,.08,.936,-.48,.71,signal)
  box(t,.06,.795,-.181,.49,.032,.17,dark)
  for(let j=0;j<3;j++)box(t,.06,.815,-.135-j*.043,.45,.004,.024,0x596068)
  soft(t,-.53,.39,-.43,.24,.655,.42,iron)
  soft(t,0,.49,.33,.58,.13,.53,cloth)
  soft(t,0,.75,.573,.59,.56,.11,cloth)
  post(t,0,.24,.33,.059,.48,alu);post(t,0,.04,.33,.265,.06,iron)
  return 1.44
 case 'fan': {
  post(t,0,.067,0,.25,.089,dark);post(t,0,.59,0,.03,1.03,alu)
  cyl(t,0,1.09,-.09,.328,.13,dark)
  for(let i=0;i<5;i++){
   const blade=group(t,0,1.09,.057)
   blade.rotation.z=i*PI*2/5
   soft(blade,0,.161,0,.159,.229,.02,alu)
  }
  for(let j=0;j<12;j++){
   const a=j*PI/6
   rod(t,V(0,1.09,.118),V(.328*Math.cos(a),1.09+.328*Math.sin(a),.069),.006,iron)
  }
  signal(()=>cyl(t,0,1.09,.072,.077,.072,iron),led)
  return 1.5
 }
 case 'fridge':
  soft(t,0,.96,-.064,.88,1.9,.82,0xbfc6bf)
  for(const [y,h] of [[.33,.59],[1.27,1.24]]){
   soft(t,0,y,.371,.83,h,.083,ivory)
   box(t,-.29,y,.435,.036,.35,.052,iron)
  }
  signal(()=>box(t,.125,1.46,.415,.27,.112,.017,dark),awake)
  return 2.05
 case 'washer':case 'dryer':case 'dish':case 'oven':{
  const face=a.type==='oven'?0x39464c:ivory
  soft(t,0,.45,-.04,.724,.884,.7,face)
  box(t,0,.913,-.019,.739,.04,.754,wood)
  if(a.type==='washer'||a.type==='dryer'){
   cyl(t,0,.408,.31,.267,.036,alu)
   cyl(t,0,.408,.346,.219,.032,glass)
   ball(t,0,.408,.356,.328,.328,.07,a.type==='dryer'?0x87664a:0x536d78)
   cyl(t,-.195,.786,.32,.052,.026,alu)
  }else{
   if(a.type==='oven')signal(()=>box(t,0,.379,.319,.605,.431,.027,glass),warm)
   else box(t,0,.375,.315,.68,.641,.045,0xbdc7bc)
   box(t,0,.7,.365,.54,.035,.038,iron)
  }
  signal(()=>box(t,.112,.79,.315,.22,.068,.035,iron),led)
  return 1.10
 }
 case 'kettle':
  soft(t,0,.46,0,.83,.9,.712,0x78918c)
  box(t,0,.46,.36,.78,.825,.025,ivory)
  box(t,0,.79,.385,.31,.04,.019,iron)
  box(t,0,.93,0,.89,.071,.76,wood)
  post(t,0,.997,0,.17,.072,dark)
  post(t,0,1.181,0,.135,.326,alu)
  post(t,0,1.353,0,.145,.041,dark)
  soft(t,.18,1.194,0,.103,.219,.057,iron)
  signal(()=>box(t,0,1.177,.135,.028,.21,.01,glass),led)
  return 1.51
 case 'lamp':
  post(t,0,.03,0,.19,.05,iron);post(t,0,.78,0,.017,1.52,0xbd9045)
  signal(()=>post(t,0,1.48,0,.235,.32,0xcfc2a1),warm)
  return 1.78
 case 'sofa':
  legs(t,.104,1.76,.81)
  soft(t,0,.247,0,2.05,.39,.86,cloth)
  soft(t,0,.63,.345,2.07,.72,.24,cloth)
  for(const side of [-1,1]){
   soft(t,side*.93,.53,0,.23,.42,.89,cloth)
   soft(t,side*.41,.48,-.113,.79,.18,.61,0x749d95)
   soft(t,side*.6,.78,.093,.39,.38,.16,side<0?0xc77740:0xf2deb1).rotation.z=side*.12
  }
  break
 case 'bed':
  soft(t,0,.23,0,1.66,.4,2.11,oak);soft(t,0,.446,0,1.61,.327,2.01,ivory)
  soft(t,0,.59,-1,1.66,.81,.083,cloth)
  for(const i of [-.38,.38])soft(t,i,.64,-.665,.65,.16,.431,0xf5eddb)
  soft(t,0,.62,.316,1.64,.173,1.45,0x8597a5);box(t,0,.71,.737,1.66,.03,.398,0x345064)
  break
 case 'wardrobe':
  box(t,0,.05,0,1.69,.1,.56,0x67554a)
  box(t,0,1.092,-.041,1.785,2.016,.541,oak)
  box(t,0,2.11,-.019,1.798,.046,.591,wood)
  for(let i=-1;i<=1;i++){
   const x=i*.584
   box(t,x,1.092,.249,.573,1.965,.053,i===0?0xc2d0ce:ivory)
   box(t,x+(i===1?-.22:.22),1.081,.293,.021,.328,.04,0x6e4933)
   box(t,x,1.978,.278,.542,.012,.008,0xccb597)
  }
  break
 case 'table':
  legs(t,.71,1.21,.56);soft(t,0,.74,0,1.42,.09,.75,wood)
  for(const x of [-.39,.39])for(const z of [-.5,.5]){
   const seat=group(t,x,0,z)
   legs(seat,.421,.31,.31);soft(seat,0,.46,0,.435,.095,.43,cloth)
   soft(seat,0,.68,Math.sign(z)*.195,.424,.467,.064,cloth)
   post(t,x,.8,z*.48,.139,.02,ivory)
  }
  break
 case 'book':
  for(const x of [-.492,.492])box(t,x,.908,0,.042,1.81,.36,wood)
  for(let j=0;j<6;j++){
   box(t,0,.05+j*.348,0,1.02,.04,.36,oak)
   if(j===5)continue
   for(let b=0;b<8+j%3;b++){
    const h=.2+(b*j+3*b+j)%6*.016
    box(t,-.417+b*.082,.074+h/2+j*.348,0,.074,h,.21,[0x445661,ivory,0xd78e50,0x914737][(b+j)%4])
   }
  }
  break
 case 'green':
  post(t,0,.18,0,.17,.34,0xbc8065);post(t,0,.346,0,.177,.04,0x624b3a)
  for(let i=0;i<12;i++){
   const leaf=group(t);leaf.rotation.y=i*2.39
   const h=.55+(i%5)*.084
   rod(leaf,V(0,.348,0),V(.111,h,0),.006,0x41733f)
   ball(leaf,.121,h,0,.113,.242,.043,[0x337352,0x49864f,0x56834b][i%3]).rotation.z=-.566
  }
  break
 case 'side':
  legs(t,.43,.65,.47);soft(t,0,.45,0,.80,.04,.62,oak)
  box(t,.1,.49,0,.3,.04,.26,cloth)
  post(t,-.21,.48,-.07,.09,.02,dark);post(t,-.21,.54,-.07,.056,.10,ivory)
  break
 default:return newAppliance(t,a.type,signal)
 }
 return 0
}

export function roomOrigin(p,r,s){
 const z=p.houseDesign?-r.wx.extent/2:-depth/200-.36
 return V(0,p.houseType==='apartment'?r.wx.deckY:.24+(s.level||0)*(r.wx.floorRise||2.8),z)
}
function interior(t,home,level){
 // Keep the kitchen tiles visible. Both dry rooms get a separate floor
 // finish and a flat inset rug that leaves their entire floor usable.
 for(const {id,bounds:[cx,cz,w,d]} of rooms[level]){
  const left=(cx-w/2)/100,right=(cx+w/2)/100,back=(cz-d/2)/100
  const lounge=id==='living'
  if(id!=='dining'){
   const colors=lounge?[0xb68b63,0xbd966b,0xb38a5f,0xbb9062,0xb98c61]:[0xd7b18b,0xdbbb98,0xe1c19d]
   const count=Math.ceil(d/25),dz=d/count/100
   for(let j=0;j<count;j++){
    const z=back+dz*(j+.5)
    let x=left
    for(let i=0;x<right-.001;i++){
     const len=Math.min(right-x,i?1.68:.48+(j*13%9)*.148)
     box(t,x+len*.5,.003,z,Math.max(.002,len-.003),.004,dz-.003,colors[(i*3+j*2+Math.floor(j/3))%colors.length])
     x+=len
    }
   }
   const x=lounge?(level?2.45:-2.16):(level?-2.72:2.62)
   const z=lounge?(level?.22:.41):(level?-1.5:2.2)
   const rw=lounge?3.24:2.63,rd=lounge?2.54:2.84
   box(t,x,.009,z,rw,.008,rd,lounge?0xd4b990:0x9caea9)
   box(t,x,.015,z,rw-.18,.005,rd-.18,lounge?0xe3ccaa:0xc9d2c8)
   for(const a of [-1,1])box(t,x,.019,z+a*(rd/2-.17),rw-.27,.003,.026,lounge?0xa58060:0x6b8988)
  }
  if(back>=0)continue
  const rear=back+.034,center=cx/100+(lounge?(level?1.39:-.12):(level?1.06:.45))
  for(const x of [center-.47,center+.47]){
   box(t,x,1.19,rear,.925,.99,.062,0xf5f2e7)
   box(t,x,1.19,rear+.035,.824,.89,.013,0x83aebc)
   box(t,x,1.19,rear+.045,.03,.89,.023,0xd5d4cb)
  }
  box(t,center,.661,rear,2,.07,.224,0x9c8c75)
 }
 for(const [x,z,w,d] of dividers(home,level)){
  // Cutaway at sill height, including return trim, to leave the devices visible.
  const h=z<0?1.3:d<w?.85:.78
  box(t,x/100,h/2,z/100,w/100,h,d/100,0xeee9df)
  box(t,x/100,h+.012,z/100,w/100+.009,.025,d/100+.009,0x987b60)
  box(t,x/100,.054,z/100,w/100+.026,.103,d/100+.026,0xd3cabb)
 }
 if(!level){
  // Flush wall prints. They do not occupy buildable floor space.
  const picture=(x,w,h,tone)=>{
   const z=-depth/200
   box(t,x,1.31,z+.027,w,.9*h,.044,0x875b40)
   box(t,x,1.31,z+.055,w-.056,.9*h-.057,.019,0xf5ebd4)
   box(t,x,1.31,z+.07,w*.73,h*.64,.012,tone)
   box(t,x,1.23,z+.079,w*.73,h*.22,.009,0x456964)
  }
  picture(-.24,.42,.71,0xdeac6e)
  picture(-.79,.43,.71,0x92b5b4)
 }
}
export function furnish(parent,origin,state,pin,plan){
 const home=enterHome(state,plan)
 const t=group(parent,...origin.toArray()),signals=[],delayed=[]
 if(!plan.houseDesign)interior(t,home,state.level)
 const tight=home.filter(a=>watts(a)&&a.level===state.level).length>6||globalThis.innerWidth<350||globalThis.innerHeight<480
 const diagram=!plan.houseDesign&&globalThis.document?.body?.dataset.renderer==='canvas2d'
 const amber=0xeaa15d
 for(const a of home){
  if(a.level!==state.level)continue
  const obj=group(t,a.x/100,0,a.z/100)
  obj.rotation.y=-PI/2*a.turn
  obj.userData.furnishing=a.id
  if(plan.houseDesign&&wood&&globalThis.document?.body?.dataset.renderer!=='canvas2d'){
   const [w,d]=size(a)
   shade(t,a.x/100,.006,a.z/100,w*.012,d*.012,false,true)
  }
  const lights=[]
  const h=decorate(obj,a,(make,color)=>delayed.push(()=>{const o=make();lights.push([o,o.material,paint(color)])}))
  const selected=state.editor==='move'&&a.id===state.focus||state.editor==='preview'&&a.id===state.selected
  if(selected){
   const [w,d]=size(a)
   for(const i of [-1,1]){
    const edge=plan.houseDesign?.068:.026
    box(t,a.x/100,.034,(a.z+d*i/2)/100,w/100,.016,edge,amber)
    box(t,(a.x+w*i/2)/100,.034,a.z/100,edge,.016,d/100,amber)
   }
  }
  if(!watts(a))continue
  const b=!pin||state.editor==='move'?null:pin(home.indexOf(a)+1,origin.clone().add(V(a.x/100,diagram?.11:h,a.z/100)),titleFor(a,home),isOn(state,a))
  if(b&&(tight||titleFor(a,home).length>14)){
   const icon=makeIcon(symbols[a.type]||PlugZap)
   icon.setAttribute('aria-hidden','true')
   b.replaceChildren(icon);b.classList.add('dotOnly')
  }
  signals.push({a,b,lights})
 }
 pack(t)
 delayed.forEach(fn=>fn())
 let before=-1
 return ratio=>{
  // A changed watt setting need not toggle the switch. Per-device state
  // avoids bitmask collisions between dense rooms and partial supply levels.
  const supply=Math.round(ratio*100000)
  let changed=false
  for(const entry of signals){
   const {a,b,lights}=entry
   const enabled=isOn(state,a)
   if(supply===before&&entry.enabled===enabled&&entry.watts===watts(a))continue
   entry.enabled=enabled;entry.watts=watts(a);changed=true
   for(const [o,off,on] of lights)o.material=enabled&&ratio>.001?on:off
   if(b){
    b.classList.toggle('good',enabled)
    b.classList.toggle('partSupply',enabled&&ratio<.999)
    b.setAttribute('aria-pressed',String(enabled))
    const power=enabled?Math.round(watts(a)*ratio)+' W':'Aus'
    b.title=titleFor(a,home)+' · '+power
    b.setAttribute('aria-label',b.title)
    b.dataset.power=power
   }
  }
  before=supply
  return changed
 }
}
