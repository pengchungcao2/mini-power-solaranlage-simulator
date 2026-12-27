// Same primitive format as appliance-models.js. Local coordinates in cm,
// facing +Z with the feet at Y=0. No load or switched indicator.
const oak=0xb88a5f,walnut=0x83573e,ash=0xd4b78e,linen=0xece3d6,white=0xf5f2eb,
 sage=0x79968c,teal=0x416967,slate=0x354956,steel=0xa9b8bf,iron=0x42474a,
 brass=0xb78d52,clay=0xc47a58,denim=0x71899a,stone=0xc1bbb1,basin=0xc8d7dc
export const showerGlass=0xa6cbd3
const sides=[-1,1]

export function decorModel(id,w,d){
 const parts=[]
 const shape=k=>(x,y,z,a,b,c,rgb)=>parts.push([k,x,y,z,a,b,c,rgb,0,0])
 const box=shape(0),round=shape(4),cyl=shape(1),oval=shape(2)
 const disk=(x,y,z,a,h,rgb)=>cyl(x,y,z,a,h,a,rgb)
 const rod=(x,y,z,u,v,t,r,rgb)=>parts.push([3,x,y,z,u,v,t,rgb,0,r])
 const legs=(width,depth,h,r,color=walnut)=>{
  for(const a of sides)for(const b of sides)box(a*width/2,h/2,b*depth/2,r,h,r,color)
 }
 const pull=(x,y,z,width)=>{
  for(const s of sides)box(x+s*(width/2-1.6),y,z+1,1.4,1.3,2,iron)
  round(x,y,z+2.6,width,1.6,1.4,iron)
 }
 const drawers=(x,low,top,z,width,n,color)=>{
  const h=(top-low)/n
  for(let i=0;i<n;i++){
   const y=low+h*(i+.5)
   box(x,y,z,width-.7,h-.75,2,color)
   pull(x,y+h*.18,z+1,Math.min(width*.52,22))
  }
 }
 const doors=(x,low,high,z,width,color)=>{
  const h=high-low
  for(const s of sides){
   box(x+s*width/4,low+h/2,z,width/2-.65,h-.7,2,color)
   round(x+s*4,high-14,z+2.15,1.6,17,2.4,brass)
  }
 }
 const cabinet=(h,base,material=oak)=>{
  box(0,base/2,-1,w-9,base,d-10,iron)
  box(0,(h+base-4)/2,-2.5,w-2,h-base-4,d-7,material)
  box(0,h-2,0,w,4,d,material===oak?ash:stone)
 }
 const tap=(x,y,z,h,reach)=>{
  disk(x,y+1,z,5,2,steel)
  disk(x,y+h/2,z,3,h,steel)
  rod(x,y+h-1.5,z,x,y+h-1.5,z+reach,3,steel)
  disk(x,y+h-3,z+reach,3.2,4,iron)
  rod(x,y+6,z,x+7,y+9,z,1.9,steel)
 }
 const bowl=(x,y,z,width,depth,edge,inside)=>{
  round(x,y+.4,z,width,1,depth,edge)
  round(x,y+1,z,width-3,.6,depth-3,inside)
  round(x,y+1.35,z,width-6,.25,depth-6,basin)
  disk(x,y+1.6,z-depth*.23,5.3,.26,steel)
  disk(x,y+1.8,z-depth*.23,3.1,.2,iron)
 }
 const books=(x,y,z)=>{
  for(let i=0;i<3;i++){
   const u=x+i*1.6,a=26-i
   box(u,y+i*2.7+1.35,z,a,2.7,18,[teal,clay,denim][i])
   box(u+.4,y+i*2.7+1.35,z+.48,a-1.2,1.65,17.4,linen)
  }
 }
 switch(id){
 case 'sink':
  cabinet(92,9,teal)
  doors(0,9,88,27,97,sage)
  bowl(-16,92,3,51,43,steel,slate)
  round(24,92.6,3,27,1.1,43,steel)
  for(let i=0;i<7;i++)round(13+i*3.6,93.4,3,1,.8,37,basin)
  tap(-16,92,-22,34,19)
  break
 case 'drawer':
  cabinet(92,9)
  drawers(0,9,68,27,50,2,sage)
  drawers(0,68,88,27,50,1,linen)
  break
 case 'counter':
  cabinet(92,9)
  doors(0,9,67,27,78,linen)
  drawers(0,67,88,27,78,1,linen)
  break
 case 'island':
  box(0,5,-8,153,10,57,iron)
  box(0,50,-8,167,80,66,teal)
  for(const s of sides){
   drawers(50*s,10,90,26,64,3,sage)
   box(s*82,50,-8,3,80,68,oak)
  }
  doors(0,10,90,26,35,linen)
  box(0,92.5,0,176,5,92,linen)
  for(let i=-10;i<=10;i++)box(i*7.7,50,-42,2,80,1.7,sage)
  break
 case 'diningChair':
  legs(39,45,42,4)
  box(0,42,0,47,5,51,walnut)
  round(0,47,2,49,6,50,sage)
  for(const x of [-20,20])box(x,66,-24.5,4,47,4,walnut)
  round(0,84,-24.5,50,14,5,oak)
  for(let i=-2;i<=2;i++)box(i*6,61,-24.5,2,36,2,oak)
  break
 case 'armchair':
  legs(71,73,13,5)
  round(0,24,0,86,26,88,teal)
  round(0,60,-34,86,62,24,teal)
  round(0,63,-22,60,44,17,sage)
  round(0,42,12.5,60,17,67,sage)
  for(const s of sides){
   round(s*37,46,5,16,36,78,teal)
   round(s*37,63,5,15,4,77,sage)
   for(const y of [59,73])oval(s*14,y,-13.5,2.6,2.6,1.2,teal)
  }
  round(-9,60,0,34,27,16,clay)
  break
 case 'rugTable':
  legs(95,51,40,4,iron)
  box(0,10,0,99,3,55,walnut)
  round(0,42,0,110,5,66,oak)
  books(-19,44.5,1)
  disk(28,45,-7,21,1,walnut)
  disk(28,49.2,-7,10,7.6,linen)
  disk(28,53-.16,-7,8,.28,walnut)
  break
 case 'tvBench':
  legs(135,31,13,4)
  box(0,14,0,151,4,42,walnut)
  box(0,60,0,152,4,44,oak)
  box(0,37,-20,148,42,2,walnut)
  for(const x of [-74,-28,28,74])box(x,37,0,2,42,41,walnut)
  box(0,37,0,54,2.7,41,oak)
  for(const s of sides){
   box(s*51,37,19,44,41,3,teal)
   for(let i=0;i<11;i++)box(s*(31+i*4),37,21,1.4,39,1,oak)
  }
  books(-8,16,5)
  break
 case 'sideboard':
  legs(130,35,15,4,iron)
  box(0,50,-2,143,72,41,walnut)
  for(const x of [-48,48]){
   box(x,50,19,46.6,70,2,oak)
   box(x-Math.sign(x)*17,57,21.5,1.8,19,3,brass)
  }
  drawers(0,14,86,19,47,3,linen)
  box(0,88,0,144,4,48,oak)
  break
 case 'coat':
  box(0,88,-18,86,176,4,oak)
  for(let x=-35;x<=35;x+=7)box(x,107,-15.5,4,137,1.8,ash)
  box(0,180,-5,88,4,30,walnut)
  box(0,17,-.5,87,34,37,walnut)
  round(0,37,0,88,7,40,sage)
  for(const s of sides)box(s*21,17,19,40,32,1,ash)
  for(const x of [-33,-11,11,33]){
   rod(x,150,-15,x,150,-5,2.4,iron)
   disk(x,153,-5,2.4,7,brass)
  }
  round(-11,106,-9,26,83,9,denim)
  round(-5,94,-3,8,66,4,linen)
  break
 case 'singleBed':
  legs(81,187,16,5)
  box(0,23,1.5,96,23,202,walnut)
  box(0,54,-99,96,88,7,oak)
  round(0,67,-94,87,47,7,sage)
  round(0,42,4,92,20,193,linen)
  round(0,58,-62,68,16,41,white)
  round(0,54,32,94,12,139,denim)
  round(0,60,-29,93,6,18,linen)
  round(0,61,72,94,5,38,teal)
  for(const z of [60,84])box(0,63.6,z,90,.32,1.5,ash)
  break
 case 'nightstand':
  legs(36,33,12,3.5)
  box(0,31,-2,47,38,40,walnut)
  drawers(0,12,50,18.6,46,2,oak)
  box(0,52,0,48,4,46,ash)
  break
 case 'dresser':
  cabinet(100,9)
  for(const s of sides)drawers(s*27.4,9,96,22,54,4,s===1?ash:oak)
  break
 case 'vanity':
  legs(79,44,12,4,iron)
  box(0,46,-2,91,70,50,teal)
  drawers(0,11,81,23.5,90,2,sage)
  box(0,83,0,92,4,56,linen)
  round(0,88,2,64,6,34,white)
  bowl(0,91,2,62,33,white,steel)
  tap(0,85,-20,24,16)
  box(0,100,-26,83,30,3,ash)
  round(0,151,-25.5,83,74,4,walnut)
  round(0,151,-23,77,68,1.4,0xa0bac6)
  box(0,116,-19,84,2,17,ash)
  break
 case 'shower':
  round(0,4,0,90,8,90,white)
  round(0,8,0,84,2,84,basin)
  disk(-26,9.3,-24,8,.6,steel)
  for(const s of sides){
   for(const q of sides)box(s*43,106,q*43,3.2,197,3.2,iron)
   box(s*43,203.5,0,3,3,88,iron)
   box(0,203.5,s*43,88,3,3,iron)
   box(s*43,105,0,.8,192,83,showerGlass)
   box(0,105,s*43,83,192,.8,showerGlass)
  }
  box(0,105,43,1.8,193,1.6,steel)
  round(-6,112,43,2.5,32,3.4,steel)
  disk(0,134,-39,3,127,steel)
  rod(0,196,-39,0,196,-6,3,steel)
  disk(0,192,-6,25,4,iron)
  rod(-14,96,-37,14,96,-37,5,steel)
  rod(0,130,-39,-9,147,-34,3,steel)
  oval(-10,147,-34,10,11,4,white)
  break
 case 'bath':
  round(0,26,0,170,52,78,white)
  round(0,52,0,172,7,80,white)
  round(0,55,0,153,3,64,basin)
  round(0,56.5,0,139,1.1,51,0xb5cdd5)
  for(const s of sides){
   round(s*80,54,0,11,6,75,white)
   round(0,54,s*36,166,6,8,white)
  }
  disk(57,57.3,0,6,.45,steel)
  disk(78,61,0,4,10,steel)
  rod(78,64,0,60,64,0,4,steel)
  for(const z of [-11,11])disk(78,59,z,5.8,4,iron)
  break
 case 'wc':
  cyl(0,13,0,32,26,45,white)
  round(0,43,-26,40,81,20,white)
  round(0,83,-26,42,4,20,linen)
  disk(0,85.5,-26,6,1,steel)
  oval(0,32,9,46,26,54,white)
  cyl(0,43,9,43,4,51,linen)
  cyl(0,45,9,31,1,39,basin)
  oval(0,45.4,9,21,1,30,0x829eaa)
  for(const x of [-12,12])box(x,46,-12,4,4,5,steel)
  break
 default:throw new Error('Unbekanntes Möbelstück '+id)
 }
 return parts
}
