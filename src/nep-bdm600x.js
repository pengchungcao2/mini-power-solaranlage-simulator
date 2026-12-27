// EU package 82450: 227 × 132 × 50 mm. The lower cables are illustrative.
// https://miniminipower.com/products/nep-bdm-600x-flexibles-balkonkraftwerk?variant=55609555419483
// The same mating planes drive the tray, the installed unit and the lab.
import {Vector3} from 'three'
const tip=(x,y,z)=>new Vector3(x,y,z)
export const nepSize=[.227,.132,.05]
export function nepTerminals(){
 const port=i=>tip(i?.014:-.063,-.098,.068)
 return {port,ac:tip(.087,-.092,.062),mc4:[tip(0,0,1),tip(0,0,1)],acAxis:tip(0,0,1)}
}
export function nepBody(s){
 const alu=0xc8cdcf,edge=0x8a9599,gasket=0x3e4547,boot=0x1b2024
 const [w,h,d]=nepSize
 // Mounting plate, slot and separate gasket under the cast front cover.
 for(const side of [-1,1]){
  s.box(.062*side,.106,-.021,.021,.047,.006,gasket,.002)
  s.box(.062*side,.12,-.0179,.007,.013,.0007,0x14191c,.003)
 }
 s.box(0,.128,-.021,.146,.008,.006,gasket,.001)
 s.box(0,.053,-.007,w,.106,d-.014,edge,.006,'alloy')
 s.box(0,.053,.011,w-.003,.103,.003,gasket,.001)
 s.box(.043,.053,.017,.136,.102,.01,alu,.004,'alloy')
 s.box(-.068,.053,.013,.084,.099,.009,edge,.002,'alloy')
 s.offset(-.068,.006,.016,()=>s.fins(.081,.094,.009,17,alu))
 for(const x of [-.018,.104])for(const y of [.01,.096]){
  s.pin(x,y,.022,.003,.0015,gasket,'z','alloy',10)
  s.pin(x,y,.023,.0021,.001,edge,'z','alloy',6)
 }
 s.label('NEP',.044,.056,.0224,.061,.021,'#a62727')
 s.label('BDM-600X',.044,.038,.0224,.057,.008,'#3f505b')
 s.pin(.089,.017,.022,.002,.001,0xffffff,'z','led')
 const {ac,port}=nepTerminals()
 // Each input has two individual lower glands and a pair of free ends.
 function tail(end,offset,pole){
  const x=end.x+offset,y=h/2+end.y+pole*.011,z=end.z
  const r=pole?.0031:.0048
  s.pin(x,-.004,0,r+.0026,.013,boot,'y','body',8)
  s.pin(x,-.009,0,r+.001,.005,gasket,'y')
  s.lead([[x,-.01,0],[x,-.019,.005],[end.x,y,.017],[end.x,y,z-.025]],r)
  s.pin(end.x,y,z-.016,pole?.007:.011,.025,boot)
  s.pin(end.x,y,z-.021,pole?.008:.012,.008,gasket)
  if(pole)s.pin(end.x,y,z-.025,.0073,.003,pole>0?0xc44035:0x101419)
  s.pin(end.x,y,z-.003,pole?.0068:.009,.006,boot)
  s.pin(end.x,y,z,.004,.0002,0x040505)
 }
 for(let i=0;i<2;i++){
  const p=port(i)
  for(const pole of [-1,1])tail(p,pole*.009,pole)
  s.anchor('pv'+i,p.x,p.y+h/2,p.z)
  if(!i)s.anchor('pv',p.x,p.y+h/2,p.z)
 }
 tail(ac,0,0)
 s.anchor('ac',ac.x,ac.y+h/2,ac.z)
}
