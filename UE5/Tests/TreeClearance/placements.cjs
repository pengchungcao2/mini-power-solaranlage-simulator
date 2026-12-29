'use strict'
// Centimetres. UE FRandomStream::GetFraction uses bits 9..31.
const F=Math.fround
function rng(seed) {
  return (a=0,b=1)=>F(F(a)+F(F(F(b)-F(a))*(((seed=(Math.imul(seed,196314165)+907633515)>>>0)>>>9)/8388608)))
}
function placements(pair,kind,grass=true) {
  const R=rng(88417),trees=[],add=(id,x,y,h,bed=0)=>trees.push({id,x,y,h,bed})
  if(kind===1){
    const far=[-3496,-2391,-1286,-181,924,2029,3134,-3640,-1575,820,3100,-1853,1240,3488]
    const near=[-3134,-2029,-924,181,1286,2391,3496]
    const shift=(y,list)=>list.reduce((u,a)=>Math.abs(u-a)<240?a+(u<a?-240:240):u,y)
    let id=8100
    for(let at=-4275;at<=4275;at+=950){
      let y=shift(at+R(-45,45),far)
      if(!(y>-1950 && y< -250)){
        const h=R(1380,1620);add(id,-1490+R(-8,8),y,h,-1)
      }
      id++
      y=shift(at+475+R(-45,45),near)
      if((y< -1500||y>(pair?2600:1500)) && y<4500){
        const h=R(1340,1580);add(id,-970+R(-8,8),y,h,1)
      }
      id++
    }
    for(let at=-3900;at<=3900;at+=975){
      const y=at+R(-60,60)
      ++id
      if(Math.abs(y)<(pair?2700:1700)||Math.abs(y-887)<420)continue
      const h=R(1250,1480);add(id,1812+R(-15,15),y,h)
    }
  }else{
    const taken=[[-3201,720],[-3351,-2680],[3649,-972],[3536,2667],[4208,-1184],[4112,1383]]
    const drawGrass=n=>{if(grass)for(let k=0;k<6*n;k++)R()}
    let id=8300
    if(!pair)for(let [x,y] of [[-360,-1190],[330,-1240],[210,1210],[760,1290]]){
      add(++id*3,x,y,R(440,520));drawGrass(4)
    }
    for(let X of [-3980,-3560,3820])for(let at=-4180;at<=4180;at+=880){
      const y=at+(X===-3560?440:0)+R(-60,60),x=X+R(-55,55)
      id++
      if(Math.abs(y)>4300 || taken.some(([a,b])=>Math.hypot(x-a,y-b)<=560)
       || X===-3980 && Math.abs((Math.abs(y)+855)%1710-855)<330
       || pair&&X>0&&Math.abs(y)>2600) continue
      add(id*3,x,y,R(450,560));drawGrass(5)
    }
  }
  return trees
}
function bedParts(t){
  if(!t.bed)return []
  const s=t.bed,x=-1230+s*260,y=t.y,parts=[]
  const add=(x,y,w,d,z,h)=>parts.push([x-w/2,y-d/2,z-h/2,x+w/2,y+d/2,z+h/2])
  add(x,y,130,200,1.3,5)
  for(let i=0;i<7;i++)add(x-s*69,y-90+i*30,9,29.4,3.4,9)
  for(let end of [-1,1])for(let i=0;i<4;i++)add(x-s*48+s*i*32,y+end*104,31.4,9,3.4,9)
  return parts
}
module.exports={rng,placements,bedParts}
if(require.main===module) for(let pair of [false,true])for(let kind of [1,2]){
  let trees=placements(pair,kind)
  console.log({pair,kind,n:trees.length})
  console.log(trees.map(t=>[t.id, t.x.toFixed(2),t.y.toFixed(2),t.h.toFixed(2),t.bed].join(' ')).join('\n'))
}
