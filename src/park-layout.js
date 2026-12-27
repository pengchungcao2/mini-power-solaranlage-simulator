// The four commissioning modules are a yield reference. Each production block
// has its own inverter and 600 modules, including the first block.
export const parkLimit=16
const visible=n=>Math.min(parkLimit,Math.max(0,Math.floor(n)||0))
export const parkUnits={
 inverter:{w:1.048,h:.732,d:.395,y:.81,model:'SUN2000-330KTL-H1'},
 cabinet:{w:1.15,h:2.1,d:1.8,y:.16,model:'LUNA2000-215-2S10'},
 container:{w:6.058,h:2.896,d:2.438,y:.16,model:'LUNA2000-2.0MWH-2H1'}
}

export function parkLayout(farm,module,tilt,view=0){
 const n=Math.max(1,visible(farm.groups)),c=visible(farm.cabinets),k=visible(farm.containers)
 const rows=10,cols=60,moduleWidth=module.h,moduleHeight=module.l
 const angle=tilt*Math.PI/180,centerY=.85+moduleHeight*Math.sin(angle)/2
 const step=moduleWidth+.024,pitch=Math.max(4.5,moduleHeight*1.98)
 const fieldWidth=cols*step-.024,fieldDepth=(rows-1)*pitch+moduleHeight*Math.cos(angle)
 const across=Math.ceil(Math.sqrt(n)),deep=Math.ceil(n/across)
 const fields=[],units=[]
 for(let i=0;i<n;i++){
  const row=Math.floor(i/across),colsHere=Math.min(n-row*across,across)
  fields.push({x:(i%across-(colsHere-1)/2)*(fieldWidth+6),z:-fieldDepth/2-row*(fieldDepth+6)})
 }
 const bands=Math.ceil(Math.max(c,k,n)/5)
 const firstZ=4.8+(bands-1)*6.5
 function add(kind,count,x){
  for(let i=0;i<count;i++){
   const col=Math.ceil(i%5/2)*(i%2?-1:1)
   units.push({kind,...parkUnits[kind],x:x+col*13.8,z:firstZ-Math.floor(i/5)*6.5,first:i===0})
  }
 }
 add('inverter',n,-2.62);add('cabinet',c,-.56);add('container',k,4.01)
 const right=across*(fieldWidth+6)/2+1.6,left=-right,front=firstZ+4.6,back=-deep*(fieldDepth+6)+1.4
 return {fields,units,left,right,front,back,width:right-left,depth:front-back,
  rows,cols,moduleWidth,moduleHeight,step,pitch,fieldWidth,fieldDepth,centerY,tilt,view,
  key:[n,c,k,moduleWidth,moduleHeight,tilt].join('/')}
}
