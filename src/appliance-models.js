// Shared by the two room renderers. Coordinates are centimetres: x across
// the front, y up, z towards the viewer. The tabletop and the item above it
// move together. The final colour, when present, is lit by supplied power.
import {decor} from './decor-catalogue.js'
import {decorModel} from './decor-models.js'
const white=0xeee9dd, steel=0xafbdc4, iron=0x59666c, black=0x18272a,
 glass=0x1a324b, oak=0xb58a60, walnut=0x845d43, clay=0xba6446, sage=0x789688,
 blue=0x405e72, teal=0x26767b, red=0x993c36, brass=0xc49555, leaf=0x405e56,
 led=0x38ecbd, hot=0xff7048, lit=0xffdb79, screen=0x61b8cf
const sides=[-1,1]

export function applianceModel(type,width,depth){
 if(Object.hasOwn(decor,type))return decorModel(type,width,depth)
 const parts=[]
 let base=0
 const shape=kind=>(x,y,z,w,h,d,rgb,on=0)=>parts.push([kind,x,base+y,z,w,h,d,rgb,on,0])
 const box=shape(0),soft=shape(4),ball=shape(2),cylinder=shape(1)
 const disk=(x,y,z,d,h,rgb,on)=>cylinder(x,y,z,d,h,d,rgb,on)
 const rod=(x,y,z,u,v,t,diam,rgb,on=0)=>parts.push([3,x,base+y,z,u,base+v,t,rgb,on,diam])
 const front=(x,y,z,d,thick,rgb,on)=>rod(x,y,z-thick/2,x,y,z+thick/2,d,rgb,on)
 const light=(x,y,z,w=4,h=1.5,color=led)=>box(x,y,z,w,h,.7,iron,color)
 const stand=(height,style='desk')=>{
  const w=width-3,d=depth-3
  if(style==='round'){
   disk(0,2,0,d-3,4,iron)
   disk(0,height/2,0,5,height-4,brass)
   disk(0,height-1.5,0,Math.min(w,d),3,oak)
  }else{
   const solid=style==='cabinet',low=solid?7:height-3
   for(const a of sides)for(const b of sides)
    box((w/2-4)*a,low/2,(d/2-4)*b,4,low,4,iron)
   if(solid){
    box(0,(height+4)/2,0,w-3,height-10,d-3,walnut)
    for(const a of sides){
     box(a*(w-3)/4,(height+4)/2,d/2-1,w/2-2,height-12,1.5,sage)
     box(a*3,height-11,d/2,1.4,9,1.7,brass)
    }
   }else box(0,height-6,1-d/2,w-5,8,2,iron)
   box(0,height-1.5,0,w,3,d,oak)
  }
  base=height
 }
 const grill=(x,y,z,w,n,spacing=2)=>{
  for(let i=0;i<n;++i)box(x,y+i*spacing,z,w,spacing*.46,.7,black)
 }
 const wheels=(x,z)=>{
  for(const a of sides)for(const b of sides)front(a*x,3,b*z,6,3,black)
 }
 const cup=(x,y,z)=>{
  disk(x,y+4,z,8,8,white)
  disk(x,y+8.1,z,6.8,.3,walnut)
  rod(x+4,y+2,z,x+7,y+3,z,1.4,white)
  rod(x+7,y+3,z,x+7,y+6,z,1.4,white)
  rod(x+7,y+6,z,x+4,y+7,z,1.4,white)
 }
 const handle=(x,y,z,w,h,diam,paint=black)=>{
  for(const s of sides)rod(x+w*s/2,y,z,x+w*s/2,y+h,z,diam,paint)
  rod(x-w/2,y+h,z,x+w/2,y+h,z,diam,paint)
 }
 const tyres=(x,z,r,thick)=>{
  for(const s of sides){
   rod((x-thick)*s,r,z,x*s,r,z,r*2,black)
   rod(x*s,r,z,(x+.6)*s,r,z,r,steel)
  }
 }
 const hose=(xy,diam=2,paint=black)=>{
  for(let i=1;i<xy.length;i++)rod(...xy[i-1],...xy[i],diam,paint)
 }
 switch(type){
 case 'kettle': // Existing Web model has the same counter footprint.
  stand(90,'cabinet')
  disk(0,2,0,29,4,black)
  cylinder(0,18,0,23,29,22,steel)
  disk(0,33,0,23,2,black)
  disk(0,35,0,8,2,iron)
  rod(9,8,0,17,11,0,4,black)
  rod(17,11,0,17,28,0,4,black)
  rod(17,28,0,9,29,0,4,black)
  rod(-8,24,0,-15,32,0,7,steel)
  light(0,17,11,3,19)
  cup(-25,0,20)
  break
 case 'microwave':
  stand(87,'cabinet')
  soft(0,15,0,53,30,39,steel)
  box(-5,15,19.5,40,26,1,black)
  box(-6,15,20.2,32,20,.6,glass,lit)
  box(12,15,21,2.1,22,3,steel)
  box(20,15,19.6,9,27,.7,black)
  light(20,25,20,7,3)
  for(const y of [8,17])front(20,y,21,6,3,steel)
  for(let i=0;i<6;i++)box(9+i*2,30,-5,1,.4,16,iron)
  break
 case 'toaster':
  stand(86)
  soft(0,9,0,30,18,19,clay)
  box(0,17,0,30,2,19,steel)
  for(const s of sides){
   box(0,18,s*4,24,1,5,black)
   soft(0,18.5,s*4,19,8,2.4,oak,lit)
  }
  box(16,12,0,5,2,4,black)
  front(9,6,10,5,2,steel)
  light(-9,6,9.5)
  break
 case 'coffee':
  stand(87,'cabinet')
  soft(0,15,-6,25,30,19,black)
  soft(0,27,6,26,12,14,teal)
  box(0,2,6,26,4,20,steel)
  for(let i=-4;i<=4;i++)box(i*2.5,4,10,1,.4,9,iron)
  disk(0,19,9,6,6,steel)
  cylinder(0,34,-5,18,3,16,iron)
  light(0,27,13,9,3)
  for(const s of sides)front(s*9,27,13,3,2,steel)
  cup(0,4,9)
  break
 case 'blender':
  stand(82)
  disk(0,7,0,20,14,teal)
  front(0,6,10,6,2,iron,led)
  disk(0,15,0,17,3,black)
  cylinder(0,27,0,17,23,16,steel)
  cylinder(0,23,0,17.4,11,16.4,clay)
  for(let i=0;i<4;i++)box(-2,20+i*4,8,5,.8,.6,white)
  disk(0,39,0,20,2,black)
  disk(0,41,0,7,3,iron)
  for(const y of [21,34])rod(6,y,0,13,y,0,2.3,iron)
  rod(13,21,0,13,34,0,2.3,iron)
  break
 case 'rice':
  stand(82)
  cylinder(0,12,0,31,23,29,white)
  cylinder(0,24,0,33,3,31,steel)
  ball(0,25,0,31,7,29,white)
  soft(0,30,0,14,3,4,black)
  for(const s of sides)box(s*17,17,0,5,3,10,black)
  box(0,12,14,15,10,3,iron)
  light(0,14,16,8,2)
  box(0,9,16,5,3,3,white)
  break
 case 'fryer':
  stand(84,'cabinet')
  soft(0,18,-2,32,36,32,black)
  soft(0,12,14,31,21,3,iron)
  box(0,14,17,4,5,6,steel)
  soft(0,10,20,5,17,4,black)
  light(0,29,14,11,4,lit)
  for(const s of sides)front(11*s,29,15,4,2,steel)
  for(let i=-3;i<=3;i++)box(i*3,36,-4,1,.5,13,iron)
  break
 case 'freezer':
  wheels(40,24)
  soft(0,42,0,95,76,61,white)
  box(0,80,0,95,2,61,iron)
  soft(0,84,0,96,7,62,white)
  box(0,84,31,36,4,3,steel)
  grill(-34,10,30.7,15,5)
  box(31,13,31,21,9,1.2,iron)
  front(36,13,32,6,1.5,white)
  light(26,13,32)
  break
 case 'hob':
  stand(86,'cabinet')
  soft(0,2.5,0,41,5,43,iron)
  box(0,5,0,41,1,43,black)
  disk(0,5.6,-3,32,.5,iron,hot)
  disk(0,6,-3,29,.5,black)
  disk(0,13,-3,25,14,steel)
  for(const s of sides)box(s*14,16,-3,7,2,5,black)
  disk(0,20,-3,27,1.5,iron)
  disk(0,22,-3,6,3,black)
  box(0,5.7,17,8,.6,3,iron,hot)
  for(const s of sides)disk(10*s,5.7,17,3,.6,steel)
  break
 case 'laptop':
  stand(74)
  soft(0,1,1,39,2,27,steel)
  box(0,2,0,34,.5,13,black)
  for(let k=0;k<4;k++)box(0,2.3,-4+k*3,32,.3,1.7,iron)
  box(0,2.1,10,12,.3,6,iron)
  soft(0,14,-12,39,25,1.7,black)
  box(0,14,-11,36,22,.5,glass,screen)
  light(0,25.8,-11,1,.5)
  cup(-25,0,-10)
  break
 case 'monitor':
  stand(74)
  soft(0,1,0,28,2,19,iron)
  box(0,10,-6,6,20,4,iron)
  soft(0,29,-4,61,36,5,black)
  box(0,29,-1,59,33,1.3,glass,screen)
  light(25,12.2,-1.2,3,.8)
  break
 case 'printer':
  stand(73,'cabinet')
  soft(0,11,-4,46,22,30,white)
  box(0,8,11,38,7,1.5,black)
  box(0,6,16,30,1,11,iron)
  box(0,6.8,15,21,.5,12,white)
  light(11,17,11,16,4,screen)
  box(0,22,-4,46,2,30,iron)
  soft(0,24,-4,46,3,30,white)
  box(0,25,-5,30,1.5,20,steel)
  break
 case 'router':
  stand(61)
  soft(0,3,0,30,6,17,white)
  for(const s of sides)rod(12*s,4,-7,15*s,25,-10,1.8,black)
  for(let i=-3;i<=3;i++)box(i*3,6,0,1,.5,10,iron)
  for(let i=-2;i<=2;i++)light(i*5,3,8.5,2)
  break
 case 'phone':
 case 'tablet':{
  const mobile=type==='phone',w=mobile?8:26,h=mobile?16:18
  stand(mobile?58:71)
  soft(0,1,0,w+3,2,10,iron)
  rod(0,1,-2,0,h*.65,-2,3,steel)
  soft(0,h/2+2,1,w,h,1.5,black)
  box(0,h/2+2,2,w-1,h-2,.6,glass,screen)
  if(mobile){
   box(0,10,2.5,4,7,.4,iron,led)
   box(0,14,2.5,2,1,.4,iron)
   rod(4,1,0,11,1,4,.65,black)
   soft(11,2,5,4,4,6,white)
  }else{
   box(-6,11,2.5,10,12,.5,iron,white)
   for(let i=0;i<3;i++)box(6,7+4*i,2.5,9,2,.5,iron,led)
   rod(-10,.6,9,8,.6,9,1.2,white)
  }
  break
 }
 case 'shredder':
  wheels(14,10)
  soft(0,25,0,37,42,28,iron)
  box(0,24,14,20,28,1,glass)
  for(let i=0;i<7;i++)box(-8+i*2.6,18+i%2,14.7,1.4,11+i%3,.6,steel)
  soft(0,48,0,39,10,30,black)
  box(0,53,0,29,.8,4,iron)
  box(0,61,0,21,16,.6,white)
  light(12,48,15)
  break
 case 'nas':
  stand(59)
  soft(0,11,0,24,22,27,black)
  for(const s of sides){
   box(5*s,11,13.8,8.5,19,1,iron)
   box(5*s,11,14.5,4,12,1.3,black)
   light(5*s,18,14.6)
  }
  for(let i=0;i<5;i++)box(-6+i*3,22,-3,1,.4,15,iron)
  break
 case 'desklight':
  stand(73)
  disk(-8,1,0,17,2,teal)
  for(const s of sides)rod(-8,2,s*1.6,-13,23,s*1.6,1.3,brass)
  rod(-13,23,0,10,39,0,2.8,teal)
  front(-13,23,0,5,5,iron)
  disk(10,36,0,8,7,teal)
  disk(10,31,0,15,4,teal)
  ball(10,29,0,12,5,12,white,lit)
  break
 case 'console':
  stand(54)
  disk(-12,1,0,20,2,black)
  soft(-12,20,-2,10,37,23,black)
  for(const s of sides)soft(-12+5*s,20,-2,2,37,25,white)
  light(-9,21,9.5,1,30,screen)
  soft(12,5,3,17,5,9,white)
  for(const s of sides){
   rod(12+5*s,5,4,12+8*s,2,11,4,white)
   disk(12+4*s,8,2,3,1.5,black)
  }
  break
 case 'stereo':
  stand(59,'cabinet')
  for(const s of sides){
   const x=s*31
   soft(x,17,0,21,34,25,walnut)
   box(x,17,13,19,32,1,black)
   for(const [y,d] of [[11,15],[26,8]]){
    front(x,y,14,d,2,iron)
    front(x,y,15,d*.48,2,black)
   }
  }
  box(0,10,0,36,20,25,iron)
  box(0,10,13,36,19,1,steel)
  box(0,15,13.7,30,2,1,black)
  front(11,7,15,8,3,black)
  light(-5,7,14,15,5,lit)
  break
 case 'projector':
  stand(75)
  for(const s of sides)box(s*13,1,0,4,2,16,black)
  soft(0,8,0,39,13,29,white)
  front(-9,8,15,12,3,iron)
  front(-9,8,17,9,3,glass,lit)
  grill(10,5,14.7,14,5,1.7)
  disk(7,15,0,6,1,iron)
  break
 case 'radio':
  stand(51,'cabinet')
  soft(0,7,0,29,14,14,walnut)
  box(0,7,7,27,12,1,black)
  front(-8,7,8,9,1,iron)
  front(-8,7,8.5,5,1,black)
  box(5,7,8,14,7,1,glass)
  for(const x of [0,3,7,10])light(x,7,8.8,1.3,4,hot)
  for(const x of [-9,9])disk(x,15,0,5,2,steel)
  break
 case 'speaker':
  stand(64,'round')
  disk(0,1.5,0,14,3,iron)
  ball(0,9,0,19,18,19,blue)
  disk(0,16,0,13,1.5,iron,screen)
  disk(0,17,0,10,1.5,black)
  box(2,18,0,3,.6,.7,white)
  box(2,18,0,.7,.6,3,white)
  box(-2,18,0,3,.6,.7,white)
  break
 case 'aquarium':
  stand(71,'cabinet')
  box(0,2,0,79,4,38,black)
  box(0,24,0,77,40,36,blue,teal)
  box(0,46,0,79,4,38,black)
  box(0,43,18.3,74,1.5,1,iron,lit)
  box(0,6,18,76,5,2,oak)
  for(const s of sides){
   box(38*s,24,18,2,40,2,iron)
   for(let i=-1;i<=1;i++)rod(28*s,7,19,(28+6*i)*s,25-i*i*8,19,2,leaf)
   ball(22*s,9,19,14,7,2,iron)
   ball(s*9,26+s*6,19,12,6,2,s<0?clay:brass)
   ball(17*s,26+s*6,19,5,8,2,s<0?clay:brass)
   front(5*s,27+s*6,20,1.5,.7,black)
  }
  break
 case 'sewing':
  stand(72)
  soft(0,3,0,47,6,23,white)
  soft(14,18,0,16,28,21,white)
  soft(-1,28,0,46,12,20,white)
  soft(-17,23,0,13,17,18,steel)
  rod(-17,6,0,-17,16,0,1,black)
  box(-17,6.6,0,5,1,8,iron)
  box(-14,6.5,7,24,.6,11,teal)
  front(14,16,11,9,3,steel)
  light(3,28,10,10,3,screen)
  disk(3,38,0,5,8,clay)
  break
 case 'treadmill':
  soft(0,8,0,69,15,148,iron)
  box(0,16,0,52,2,138,black)
  for(const s of sides){
   box(s*31,17,0,7,3,136,steel)
   rod(s*31,11,-52,s*31,106,-41,7,iron)
   rod(s*31,96,-45,s*31,91,3,5,black)
  }
  soft(0,24,-57,59,15,29,black)
  rod(-31,104,-41,31,104,-41,7,iron)
  soft(0,108,-41,49,26,10,black)
  box(0,110,-35,31,13,2,glass,screen)
  front(0,99,-35,5,3,red)
  break
 case 'piano':
  for(const s of sides)box(s*63,36,0,5,72,37,walnut)
  box(0,30,-15,125,34,3,walnut)
  box(0,7,0,125,6,12,walnut)
  for(let i=-1;i<=1;i++)box(i*5,4,8,3,3,12,brass)
  soft(0,73,0,134,10,40,black)
  box(0,79,8,123,3,20,white)
  for(let i=0;i<35;i++)if(i%7!==2&&i%7!==6)box(-58+i*3.4,81,4,1.8,2,12,black)
  box(0,89,-12,50,24,1,iron)
  box(0,90,-11,42,19,.6,white)
  box(-44,78,-10,11,1,5,glass,screen)
  break
 case 'hairdryer':
  stand(83)
  disk(0,1,0,21,2,steel)
  rod(0,2,0,2,22,0,7,black)
  rod(-9,24,0,10,24,0,13,clay)
  rod(10,24,0,13,24,0,13,iron)
  rod(-17,24,0,-9,24,0,8,black)
  light(1,13,3.5,2,5,hot)
  rod(1,2,0,13,1,7,1.2,black)
  rod(13,1,7,17,1,1,1.2,black)
  break
 case 'shaver':
  stand(79,'round')
  cylinder(0,2,0,13,4,10,black)
  ball(0,11,0,7,18,6,blue)
  rod(-4,19,0,4,19,0,6,steel)
  for(const x of [-2,2])front(x,19,2.5,3.7,1,iron)
  light(0,10,2.9,1.4,4)
  break
 case 'toothbrush':
  stand(80)
  disk(-4,1.5,0,8,3,steel)
  disk(-4,10,0,3.4,15,white)
  disk(-4,21,0,1.4,8,white)
  front(-4,25,1,2.1,2,teal)
  light(-4,10,1.7,1.3,4)
  disk(6,5,0,8,10,teal)
  disk(6,10,0,6.5,.5,black)
  break
 case 'iron':
  for(const s of sides){
   rod(-37,1,s*11,33,81,s*11,3,steel)
   rod(37,1,s*11,-33,81,s*11,3,steel)
  }
  for(const s of sides)rod(37*s,2,-17,37*s,2,17,4,black)
  cylinder(0,83,0,108,5,38,sage)
  // The tapered nose, soleplate and raised handle face along the board.
  cylinder(21,86,0,30,1,15,steel)
  ball(22,90,0,27,9,14,white)
  soft(28,92,0,14,10,14,teal)
  rod(14,92,0,20,99,0,3,teal)
  rod(20,99,0,31,99,0,3,teal)
  rod(31,99,0,31,93,0,3,teal)
  light(28,93,7,4,2,hot)
  box(-20,87,0,32,3,22,white)
  box(-20,90,0,30,3,22,blue)
  break
 case 'vacuum':
  front(-10,11,-15,21,5,black)
  front(-10,11,9,21,5,black)
  soft(-10,16,-3,31,25,26,teal)
  ball(-7,26,-4,25,14,23,steel)
  light(-10,20,10,7,3)
  soft(12,3,19,30,6,12,iron)
  rod(12,5,19,17,87,2,4,steel)
  rod(17,87,2,19,94,-6,5,black)
  rod(19,94,-6,8,70,-12,5,iron)
  rod(8,70,-12,7,32,-12,5,iron)
  rod(7,32,-12,1,22,-7,5,iron)
  break
 case 'robot':
  soft(0,13,-21,25,26,12,black)
  box(0,1,-17,29,2,19,iron)
  disk(0,5,6,36,10,black)
  disk(0,10,6,35,3,white)
  disk(0,13,1,10,4,teal)
  disk(0,12,15,4,1,iron,led)
  box(0,6,24,7,3,1,glass)
  break
 case 'instant':
  // A small washstand carries the appliance and its two short pipes.
  stand(76,'cabinet')
  box(0,37,-17,53,75,4,sage)
  soft(0,49,-8,26,43,15,white)
  front(0,38,-.3,9,2,iron)
  light(0,55,-.4,12,6,screen)
  for(const s of sides)rod(s*6,28,-9,s*6,0,-9,2,s<0?clay:steel)
  cylinder(0,4,7,41,9,21,white)
  cylinder(0,8.5,7,35,1,16,steel)
  rod(0,0,-5,0,19,-5,2.5,steel)
  rod(0,19,-5,0,19,5,2.5,steel)
  break
 case 'boiler':
  for(const s of sides)box(s*13,8,0,5,16,19,iron)
  cylinder(0,70,0,47,110,45,white)
  ball(0,125,0,47,19,45,white)
  ball(0,15,0,47,17,45,steel)
  front(0,87,22,14,3,iron)
  front(0,87,24,11,1,white)
  rod(0,87,25,3,90,25,1.2,red)
  light(0,37,22.7,9,4,hot)
  for(const s of sides)rod(s*7,1,0,s*7,12,0,3,s<0?clay:blue)
  break
 case 'straightener':
  stand(75)
  box(0,.5,0,35,1,16,sage)
  rod(-13,3,0,13,3,0,4,black)
  rod(-13,3,0,13,10,0,4,black)
  rod(-1,5,0,12,5,0,2,brass,hot)
  rod(0,5,0,12,8,0,2,brass,hot)
  front(-12,3,0,5,5,clay)
  rod(-12,3,0,-17,1,10,1,black)
  rod(-17,1,10,11,1,13,1,black)
  break
 case 'aircon':
  wheels(16,12)
  soft(0,42,3,44,77,36,white)
  box(0,65,21,37,21,1,iron)
  grill(0,57,22,34,6,3)
  light(0,43,21,12,4,screen)
  rod(0,53,-9,0,53,-19,14,steel)
  disk(0,74,-19,14,45,steel)
  for(let i=0;i<8;i++)disk(0,56+i*5,-19,15,1,iron)
  break
 case 'purifier':
  disk(0,2,0,29,4,black)
  disk(0,34,0,33,62,white)
  for(let i=0;i<8;i++)disk(0,9+i*3,0,33.4,1,iron)
  disk(0,65,0,30,1,black)
  for(let i=-3;i<=3;i++)box(i*3,66,0,1.4,1,23-i*i,steel)
  front(0,47,16.5,8,1,iron,led)
  break
 case 'humidifier':
  disk(0,7,0,30,14,white)
  cylinder(0,25,0,28,24,27,blue)
  ball(0,36,0,28,13,27,steel)
  disk(0,43,0,10,4,white)
  disk(0,45,0,5,.7,black)
  front(0,7,15,8,2,iron,led)
  box(0,25,13.4,3,17,.6,steel)
  break
 case 'dehumidifier':
  wheels(14,11)
  soft(0,32,0,39,56,31,white)
  box(0,17,15.6,35,23,1.4,steel)
  box(0,16,16.5,3,14,1,blue)
  grill(0,36,15.7,30,6)
  light(0,53,15.7,11,3,screen)
  for(const s of sides)rod(11*s,60,-2,11*s,66,-2,2,iron)
  rod(-11,66,-2,11,66,-2,2,iron)
  break
 case 'heater':
  for(const s of sides)box(s*11,2,0,5,4,23,black)
  soft(0,21,0,34,35,21,clay)
  front(0,20,11,28,2,black)
  front(0,20,12,22,1,iron,hot)
  for(let i=-3;i<=3;i++){
   const span=Math.sqrt(169-i*i*9)
   rod(i*3,20-span,13,i*3,20+span,13,1.2,black)
  }
  for(const s of sides)disk(s*8,40,0,6,3,iron)
  break
 case 'heatpump':
  // Indoor hydronic unit, with insulated pipes and an inset controller.
  box(0,5,0,56,10,54,iron)
  soft(0,87,0,61,160,58,white)
  box(0,85,29,59,2,.8,iron)
  box(0,132,29,44,26,2,black)
  box(-5,132,30,26,16,1,glass,screen)
  front(14,132,31,8,3,steel)
  for(const s of sides){
   rod(s*14,163,-11,s*14,187,-11,6,iron)
   rod(s*14,187,-11,s*14,187,-28,6,steel)
   disk(s*14,176,-11,8,5,s<0?clay:blue)
  }
  break
 case 'wallbox':
  box(0,3,-4,45,6,31,iron)
  box(0,62,-8,14,122,10,steel)
  soft(0,107,0,36,44,22,white)
  soft(0,107,11,29,35,3,black)
  light(0,115,13,18,3)
  front(0,99,13,12,4,iron)
  front(0,99,16,9,3,black)
  // A continuous coiled cable with the plug in its holster.
  rod(0,99,16,17,73,11,2.4,black)
  for(let i=0;i<18;i++){
   const a=i*Math.PI/9,b=(i+1)*Math.PI/9
   rod(18*Math.cos(a),57+18*Math.sin(a),11,18*Math.cos(b),57+18*Math.sin(b),11,2.4,black)
  }
  rod(17,73,11,18,57,11,2.4,black)
  rod(18,57,11,7,88,5,2.4,black)
  break
 case 'ebike':
  // A removable battery with the matching charging brick, indoors.
  stand(70)
  soft(-6,6,-5,40,12,12,black)
  box(-6,12,-5,32,1,8,iron)
  for(const x of [-23,11])box(x,6,-5,3,13,13,steel)
  for(let i=0;i<4;i++)light(-16+i*3,7,1,1.6,3)
  soft(11,3,11,21,6,11,iron)
  grill(11,2,16.5,14,3,1)
  rod(13,5,-4,24,4,0,1.5,black)
  rod(24,4,0,20,3,10,1.5,black)
  break
 case 'pump':
  box(0,2,0,42,4,31,iron)
  for(const s of sides){
   rod(s*12,4,-6,s*12,28,-6,5,steel)
   rod(s*12,28,-6,0,28,-6,5,steel)
   disk(s*12,13,-6,8,4,brass)
  }
  front(0,28,0,21,19,red)
  front(0,28,10,17,5,black)
  light(0,30,13,10,4,led)
  front(0,24,13,3,2,steel)
  break
 case 'gardenpump':
  soft(0,2,0,45,4,24,iron)
  rod(-20,14,0,3,14,0,20,teal)
  rod(3,14,0,18,14,0,22,steel)
  rod(18,14,0,25,14,0,7,brass)
  for(let i=-16;i<0;i+=4)rod(i,14,0,i+1,14,0,21,blue)
  disk(10,26,0,7,7,brass)
  handle(-8,23,0,17,7,3)
  light(-9,14,10.6,6,3)
  break
 case 'rainpump':
  disk(0,3,0,23,6,black)
  disk(0,16,0,21,21,teal)
  disk(0,27,0,21,4,blue)
  handle(3,28,0,11,7,3)
  hose([[-6,28,0],[-6,68,0],[-14,68,0],[-14,62,0]],3,steel)
  disk(-14,62,0,4,4,brass)
  for(const y of [2,5])disk(0,y,0,23.5,1,iron)
  light(0,21,10.5,5,2)
  break
 case 'pondpump':
  soft(-2,3,0,29,6,23,iron)
  ball(-2,10,0,31,18,26,black)
  for(let i=-4;i<=4;i++)rod(i*3-2,10,0,i*3-.8,10,0,Math.sqrt(100-i*i*4)*2,iron)
  rod(10,10,0,19,10,0,9,black)
  for(const x of [14,17])rod(x,10,0,x+1,10,0,10,teal)
  light(-2,19.5,2,8,2)
  break
 case 'poolpump':
  soft(0,2,0,68,4,40,black)
  disk(-13,21,0,35,34,blue)
  for(const y of [6,36])disk(-13,y,0,36,3,black)
  disk(-13,41,0,25,6,iron)
  disk(-13,46,0,15,7,black)
  box(-10,50,0,24,3,4,steel)
  front(-13,41,13,7,3,white)
  rod(-13,41,15,-11,42.5,15,1,red)
  front(20,15,0,21,32,iron)
  front(20,15,16,17,4,teal)
  hose([[-6,46,0],[12,46,0],[20,38,0],[20,25,0]],5,black)
  light(20,15,18,7,3)
  break
 case 'pressurewash':
  tyres(16,-9,8,5)
  soft(0,6,7,22,12,12,black)
  soft(0,30,0,25,46,22,brass)
  handle(0,52,-5,18,26,3)
  box(0,34,11,21,28,2,black)
  front(0,37,13,11,3,iron)
  light(0,37,14.4,2,7)
  rod(16,12,1,16,65,1,3,iron)
  soft(16,66,2,6,14,7,black)
  hose([[0,19,12],[0,9,16],[11,7,16],[16,18,15],[16,60,5]],1.8)
  break
 case 'mower':
  tyres(24,-6,9,5);tyres(24,36,8,5)
  soft(0,11,16,39,14,54,teal)
  soft(0,20,-21,34,27,27,iron)
  soft(0,24,17,29,17,28,blue)
  for(let i=-3;i<=3;i++)box(i*3,32.4,17,1.5,.7,18,black)
  for(const s of sides)rod(s*17,14,-4,s*17,92,-51,2.5,steel)
  rod(-18,92,-51,18,92,-51,4,black)
  soft(0,92,-51,11,6,5,clay)
  light(0,92,-48)
  break
 case 'hedge':
  stand(78)
  soft(-21,7,0,33,14,15,teal)
  handle(-34,4,0,23,11,4)
  for(const s of sides)rod(-11,9,s*5,-11,20,s*8,3,black)
  rod(-11,20,-8,-11,20,8,3,black)
  box(-3,9,0,3,16,24,iron)
  box(22,4,0,53,2,4,steel)
  for(let i=0;i<13;i++)box(1+i*3.8,4,0,1.7,1.3,9,iron)
  light(-21,8,7.5)
  break
 case 'mowdock':
  soft(0,1,0,54,2,74,black)
  soft(0,14,-30,42,25,11,iron)
  for(const s of sides){
   rod(s*14,12,-7,s*22,12,-7,20,black)
   rod(s*22,12,-7,s*23,12,-7,10,brass)
  }
  soft(0,11,6,39,14,50,teal)
  soft(0,18,5,33,9,36,blue)
  soft(0,23,2,15,3,9,red)
  box(0,20,-24,24,4,1,black)
  light(0,20,-23,18,1.8)
  break
 case 'floodlight':
  disk(0,2,0,28,4,iron)
  disk(0,54,0,5,104,black)
  soft(0,108,0,26,17,7,black)
  box(0,108,4,23,14,1,steel,lit)
  for(const s of sides)box(s*4,108,4.7,.6,14,1,iron)
  ball(0,96,1,9,8,8,white)
  break
 case 'drillpress':
  stand(76)
  soft(0,2,0,33,4,43,iron)
  disk(0,34,-13,6,62,steel)
  soft(0,55,-1,22,18,37,teal)
  box(0,55,18,19,15,2,black)
  light(-3,56,19,9,6,screen)
  front(6,56,20,5,3,red)
  disk(0,42,10,7,10,iron)
  disk(0,30,10,1.3,14,steel)
  box(0,6,10,28,4,13,oak)
  rod(11,54,0,16,54,0,4,steel)
  for(const z of [-1,1]){
   rod(16,54,0,16,54+z*13,z*6,2,steel)
   ball(16,54+z*13,z*6,5,5,5,black)
  }
  break
 case 'anglegrinder':
  stand(79)
  disk(13,1,0,13,2,iron)
  disk(13,3,0,5,4,black)
  soft(13,8,0,11,9,10,steel)
  rod(-14,7,0,9,7,0,9,teal)
  rod(-22,7,0,-13,7,0,7,black)
  rod(13,8,2,13,8,17,4,black)
  box(-4,11.5,0,9,1,3,clay)
  hose([[-21,7,0],[-24,4,0],[-20,1,-7],[-7,1,-7]])
  light(-6,7,4.5)
  break
 case 'sander':
  stand(79)
  disk(6,1,0,15,2,oak)
  disk(6,3,0,14,3,black)
  disk(6,10,0,12,12,teal)
  soft(4,17,0,16,6,13,iron)
  soft(-8,8,0,17,8,8,blue)
  grill(-9,6,4,11,3,1.6)
  light(6,12,6)
  break
 case 'jigsaw':
  stand(79)
  soft(0,1,0,26,2,11,steel)
  soft(-3,9,0,23,11,9,teal)
  handle(-3,14,0,16,7,4)
  soft(-6,17,0,6,3,3,clay)
  box(9,7,0,1,10,1,iron)
  grill(-9,7,4.5,6,3,1.6)
  light(3,10,4.5)
  break
 case 'print3d':
  stand(72)
  soft(0,3,0,45,6,47,black)
  for(const s of sides){
   box(s*20,24,0,4,42,6,iron)
   rod(s*17.5,6,2,s*17.5,43,2,1.6,steel)
   box(s*12,7,0,3,3,38,steel)
  }
  box(0,44,0,44,4,6,black)
  box(0,9,4,29,2,27,brass)
  box(0,28,3,37,4,4,steel)
  soft(4,27,6,10,11,8,clay)
  front(4,28,10,7,1,black)
  disk(4,20,6,2,4,brass)
  disk(4,14,6,9,8,teal)
  box(3,50,-2,3,13,3,iron)
  front(3,57,0,16,6,teal)
  front(3,57,4,18,1,black)
  front(3,57,5,5,2,steel)
  hose([[10,57,2],[13,50,5],[6,41,6],[4,32,6]],.7,teal)
  box(0,5,24,20,8,4,iron)
  light(-2,5,26,12,5,screen);front(7,5,26,3,2,brass)
  break
 case 'shopvac':
  wheels(14,11)
  disk(0,7,0,37,4,black)
  disk(0,24,0,32,31,steel)
  disk(0,41,0,35,6,black)
  disk(0,49,0,32,11,brass)
  handle(0,54,0,17,5,3)
  front(0,32,16,9,4,black)
  hose([[0,32,17],[0,21,23],[9,9,21],[20,10,11],[21,23,-4],[21,78,-4]],5)
  rod(21,78,-4,21,78,6,5,black)
  rod(21,3,6,21,78,6,4,steel)
  box(21,2,6,8,4,30,black)
  light(0,49,16,7,4)
  break
 case 'compressor':
  box(-17,9,0,6,7,8,iron)
  front(-17,7,0,4,28,steel)
  for(const s of sides)front(-17,7,s*14,14,5,black)
  box(18,6,0,6,12,17,iron)
  rod(-19,22,0,19,22,0,27,red)
  for(const s of sides)ball(19*s,22,0,15,27,27,red)
  soft(-7,42,0,30,17,19,black)
  grill(-10,38,9.5,17,5,2)
  light(3,44,9.5)
  disk(14,38,0,5,11,brass)
  front(14,43,4,9,7,steel)
  front(14,43,8,8,1,white)
  rod(14,43,9,16,45,9,.8,red)
  for(const s of sides)rod(19,31,s*7,29,46,s*7,3,iron)
  rod(29,46,-7,29,46,7,4,black)
  break
 case 'solder':
  stand(79)
  soft(-9,7,-4,20,14,19,blue)
  box(-9,7,6,18,12,1,black)
  light(-11,9,6.6,11,5,screen)
  front(-3,5,7,4,2,steel)
  box(12,1,-2,13,2,20,iron)
  box(12,2,-7,10,1,7,brass)
  rod(12,2,0,12,10,3,6,steel)
  rod(12,8,3,12,21,10,3.8,teal)
  hose([[12,21,10],[21,16,10],[22,3,12],[13,1,15],[-11,1,14],[-11,4,7]],1.2)
  break
 case 'toolcharge':
  stand(78)
  soft(0,3,0,24,6,18,black)
  soft(0,8,-2,16,7,12,teal)
  box(0,12,-2,12,3,8,iron)
  box(0,8,4.3,6,3,1,clay)
  for(const s of sides)grill(s*8,2,9,6,3,1)
  light(0,3,9,5,2)
  break
 case 'blanket':
 case 'massage': {
  const warm=type==='blanket'
  for(const s of sides)for(const z of [-20,20])box(s*23,17,z,5,34,5,walnut)
  soft(0,37,0,57,13,53,sage)
  soft(0,67,-22,56,62,11,sage)
  if(warm){
   soft(-4,45,5,43,4,43,clay)
   soft(-4,28,27,43,37,3,clay)
   soft(-4,68,-15,43,47,4,clay)
   for(let i=-1;i<=1;i++){
    box(i*14-4,28,28.5,2,34,.5,oak)
    box(i*14-4,47,5,2,.5,41,oak)
    box(i*14-4,68,-13,2,44,.5,oak)
   }
  }else{
   soft(0,46,5,46,6,42,blue)
   soft(0,72,-13,45,57,9,blue)
   soft(0,93,-9,34,14,9,iron)
   for(const s of sides)for(const y of [62,78])ball(9*s,y,-9,12,12,7,iron)
  }
  hose([[19,44,13],[25,42,21],[29,34,18],[27,27,10]],1.3)
  soft(26,45,12,6,4,14,white)
  box(26,47,14,3,.6,3,iron,warm?hot:led)
  break
 }
 case 'footwarm':
  soft(0,4,0,33,8,33,walnut)
  soft(0,12,0,31,16,30,oak)
  soft(0,19,-5,32,8,20,white)
  cylinder(0,23,-5,25,1,13,walnut)
  soft(0,11,15,12,9,2,white)
  light(0,11,16,6,2,hot)
  break
 case 'hearing':
  stand(65,'round')
  soft(0,3,0,16,6,10,white)
  soft(0,9,-4,16,10,2,steel)
  soft(0,6,0,14,1,8,iron)
  for(const s of sides){
   ball(4*s,7,0,3,3,6,s>0?clay:blue)
   hose([[4*s,7,-2],[2*s,10,-1],[2*s,9,2]],.6,white)
   light(4*s,3,5,2,1.2)
  }
  hose([[8,3,0],[12,2,-2],[12,1,-7],[6,1,-12]],1.2)
  break
 case 'oxygen':
  wheels(14,11)
  soft(0,12,0,38,12,31,iron)
  soft(0,36,0,37,48,30,blue)
  soft(0,58,0,36,14,29,white)
  handle(0,65,0,22,6,3,iron)
  grill(-6,21,15,17,10,2.4)
  box(-4,55,15,19,8,2,black)
  light(-6,55,16,10,3)
  disk(10,44,15,5,27,steel)
  disk(10,51,15,5.2,3,teal)
  front(10,29,16,6,4,black)
  break
 case 'scooter':
  tyres(26,-34,11,8);tyres(24,34,10,7)
  soft(0,14,0,40,9,86,iron)
  soft(0,22,-24,42,15,42,red)
  disk(0,35,-22,10,16,steel)
  soft(0,49,-22,44,13,42,black)
  soft(0,70,-40,44,44,10,black)
  for(const s of sides){
   rod(23*s,47,-29,23*s,65,-29,4,steel)
   soft(23*s,67,-19,7,5,29,iron)
  }
  soft(0,24,34,35,17,24,red)
  rod(0,30,35,0,86,20,8,iron)
  rod(-24,86,20,24,86,20,4,black)
  soft(0,86,20,20,9,12,red)
  box(0,66,40,30,22,19,black)
  for(const s of sides)grill(7*s,58,49.5,12,7,2.5)
  soft(0,4,-54,19,8,12,blue)
  box(0,8,-54,7,1,2,iron,led)
  hose([[0,6,-49],[9,9,-47],[12,19,-44]],2)
  break
 case 'bread':
  stand(86,'cabinet')
  soft(0,14,0,39,28,29,white)
  soft(0,29,0,40,5,30,black)
  soft(-6,32,0,24,3,22,iron)
  box(-6,34,0,16,1,12,glass)
  box(13,31.5,-4,8,.7,7,iron,screen)
  for(const s of sides)disk(13+2*s,32,5,3,1,white)
  grill(0,5,14.5,27,3,1.5)
  break
 case 'egg':
  stand(86)
  disk(0,3,0,23,6,white)
  disk(0,7,0,23,2,steel)
  disk(0,11,0,21,7,blue)
  ball(0,14,0,21,7,21,steel)
  disk(0,18,0,6,3,black)
  for(const s of sides)box(s*12,7,0,8,2,7,iron)
  front(0,3,11.5,4,1,black,hot)
  break
 case 'waffle':
  stand(86)
  disk(0,3,0,27,6,black)
  disk(0,6,0,24,1,iron)
  for(let i=-4;i<=4;i++){
   const span=2*Math.sqrt(121-i*i*6.25)
   box(2.5*i,7,0,1.2,1.7,span,steel)
   box(0,7,2.5*i,span,1.7,1.2,steel)
  }
  front(0,17,-12,26,5,black)
  front(0,17,-9.5,24,1,iron)
  handle(0,27,-12,14,8,3)
  light(0,3,13.4,6,2,hot)
  break
 default:throw new Error('Missing appliance model: '+type)
 }
 return parts
}
