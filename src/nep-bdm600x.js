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
 // BDM-600X DE sheet p. 1: a solid plate with two open mounting slots.
 // Keep the 132 mm packing height and the lead exits on the same datum.
 s.box(0,.110,-.021,.132,.018,.006,boot)
 s.box(0,.1255,-.021,.073,.013,.006,boot)
 for(const side of [-1,1]){
  s.box(.0555*side,.1255,-.021,.021,.013,.006,boot)
  s.pin(.047*side,.112,-.018,.003,.001,edge)
  s.pin(.047*side,.112,-.0174,.0016,.0006,gasket)
 }
 s.box(0,.053,-.007,w,.106,d-.014,edge,.006,'alloy')
 s.box(0,.053,.011,w-.003,.103,.003,gasket,.001)
 s.box(.043,.053,.017,.136,.102,.01,alu,.004,'alloy')
 s.box(-.068,.053,.013,.084,.099,.009,edge,.002,'alloy')
 for(let k=0;k<17;k++){
  const x=-.068+(k-8)*.00475
  if(Math.abs(x+.085)<.012){
   for(const sign of [-1,1])s.box(x,.053+sign*.029,.0205,.0035,.036,.009,alu)
  }else s.box(x,.053,.0205,.0035,.094,.009,alu)
 }
 s.box(-.085,.053,.020,.019,.022,.006,alu)
 s.pin(-.085,.053,.0236,.0059,.0015,gasket)
 s.pin(-.085,.053,.0246,.0032,.0007,0xffffff,'z','led')
 for(const x of [-.018,.104])for(const y of [.01,.096]){
  s.pin(x,y,.022,.003,.0015,gasket,'z','alloy',10)
  s.pin(x,y,.023,.0021,.001,edge,'z','alloy',6)
 }
 s.label('NEP',.044,.056,.0224,.061,.021,'#a62727')
 s.label('BDM-600X',.044,.038,.0224,.057,.008,'#3f505b')
 const {ac,port}=nepTerminals()
 // BDM-600X DE sheet p. 1. The four short PV connectors are on
 // the right. Dress their leads back to the existing game targets.
 function coupler(end,pole){
  const y=h/2+end.y+pole*.011,z=end.z
  s.pin(end.x,y,z-.016,pole?.007:.011,.025,boot)
  s.pin(end.x,y,z-.021,pole?.008:.012,.008,gasket)
  if(pole)s.pin(end.x,y,z-.025,.0073,.003,pole>0?0xc44035:0x101419)
  s.pin(end.x,y,z-.003,pole?.0068:.009,.006,boot)
  s.pin(end.x,y,z,.004,.0002,0x040505)
 }
 for(let i=0;i<2;i++){
  const p=port(i)
  for(const pole of [-1,1]){
   const x=.047+.038*i-pole*.009,y=h/2+p.y+pole*.011,z=i?.019:0
   s.pin(x,-.006,0,.0063,.015,boot,'y','body',8)
   s.pin(x,-.013,0,.0056,.003,gasket,'y')
   s.pin(x,-.015,0,.0048,.002,pole>0?0xc44035:boot,'y')
   s.lead([[x,-.015,0],[x-.003,y,z],[p.x+.016,y,z],[p.x,y,z+.006],[p.x,y,p.z-.025]],.0031)
   coupler(p,pole)
  }
  s.anchor('pv'+i,p.x,p.y+h/2,p.z)
  if(!i)s.anchor('pv',p.x,p.y+h/2,p.z)
 }
 // Two AC daisy-chain tails and the short antenna on the left. The
 // unused end stays capped and does not become an extra click target.
 for(const x of [-.103,-.084]){
  s.pin(x,-.013,-.005,.0085,.031,boot,'y','body',10)
  s.pin(x,-.027,-.005,.0064,.005,gasket,'y')
 }
 s.pin(-.057,-.019,-.016,.0073,.041,boot,'y')
 s.pin(-.057,-.04,-.016,.0058,.004,gasket,'y')
 // Turn toward the front before reaching the right edge. Allow for the
 // swept jacket and the spline bulge within the 227 mm packing width.
 s.lead([[-.103,-.028,-.005],[-.103,-.06,-.005],[-.077,-.078,-.007],[.055,-.078,-.007],
  [.102,-.053,-.011],[.103,-.035,.028],[ac.x,h/2+ac.y,.027],[ac.x,h/2+ac.y,ac.z-.025]],.0048)
 coupler(ac,0)
 const spare=tip(-.035,-.126,.044)
 s.lead([[-.084,-.028,-.005],[-.081,-.051,-.005],[-.062,-.06,-.005],
  [spare.x,-.06,.002],[spare.x,-.06,spare.z-.025]],.0048)
 coupler(spare,0)
 s.pin(spare.x,-.06,spare.z+.002,.0104,.004,gasket)
 s.anchor('ac',ac.x,ac.y+h/2,ac.z)
}
