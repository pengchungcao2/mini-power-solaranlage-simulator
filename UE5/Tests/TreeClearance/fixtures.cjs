'use strict'
const {rng}=require('./placements.cjs')
// All boxes have [x0,y0,z0,x1,y1,z1]. Types indicate model fidelity.
module.exports=function fixtures(pair,custom,garden=false){
  const boxes=[]
  const put=(type,box,tag,mode='solid',roof)=>boxes.push({type,box,tag,mode,roof})
  const rect=(type,x,y,w,d,z,h,tag,mode)=>put(type,[x-w/2,y-d/2,z,x+w/2,y+d/2,h],tag,mode)
  const zone=(type,box,tag)=>put(type,box,tag,'clearance')
  const abs=Math.abs,R=rng(6703),rear=[]
  function thicket(x,y,z,height,width,id) {
    const add=(a,b)=>a.map((v,i)=>v+b[i]),mul=(a,n)=>a.map(v=>v*n)
    const dot=(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0),unit=a=>mul(a,1/Math.hypot(...a))
    const cross=([x,y,z],[u,v,w])=>[y*w-z*v,z*u-x*w,x*v-y*u]
    const phase=R()*6.283185,base=[x,y,z]
    function fan(start,end,across,span,k){
      const axis=add(end,mul(start,-1)),Y=unit(axis),Z=unit(cross(across,Y)),X=cross(Y,Z)
      const center=mul(add(start,end),.5)
      const extent=center.map((_,j)=>.5*(Math.abs(X[j])*span+Math.abs(axis[j])))
      const box=[...add(center,mul(extent,-1)),...add(center,extent)]
      boxes.push({type:'hedgeCard',box,tag:id+'.'+k,mode:'plane',card:{center,X,Y,Z,span,len:Math.hypot(...axis)}})
    }
    for(let k=0;k<7;k++){
      const a=phase+k*2.39996,D=[Math.cos(a),Math.sin(a),0],spread=R(.07,.36)
      const hedge=width>70&&height>51,skirt=hedge&&[2,4,5].includes(k)
      const reach=width*(skirt?.31+.29*spread:spread)
      const top=R(.78,1.04)*(1.12-.93*spread+.095*Math.cos(a-phase)),tip=skirt?top*.61:top
      const span=width*R(.66,.98)*(skirt?.73:.97)
      fan(add(base,mul(D,reach*.31)),add(add(base,mul(D,reach)),[0,0,height*tip]),[-D[1],D[0],R(-.57,.57)],span,k)
      if(hedge&&k===1&&height>86) {
        const twig=add(add(base,mul(D,.72*reach)),[0,0,height*tip*.56])
        const bud=add(add(twig,mul(D,width*.12)),[-D[1]*width*.24,D[0]*width*.24,height*.22])
        fan(twig,bud,[-D[1],D[0],.75],width*.48,'twig')
      }
    }
  }
  function house(x,y,floors,pitch,id,main=false){
    const z=main&&!garden?(pair?614:330):284*floors,rise=Math.tan(Math.PI*pitch/180)
    const w=main&&!garden?625:375,d=main&&!garden?610:485,u=main&&!garden?640:411
    rect(main?'playerWall':'wall',x,y,w*2,d*2,0,z-12,id,main?'envelope':'solid')
    for(let side of [-1,1]){
      put(main?'playerRoof':'roof',[x-u-25,y-d-20,z-27,x+u+25,y+d+20,z+rise*u+1],id,'solid',
         {x,y,z,side,rise,u,d:d+20,n0:-5.05,n1:-3.25,l:.25})
      put(main?'playerBoard':'board',[x-u-25,y-d-19,z-27,x+u+25,y+d+19,z+rise*u+1],id,'solid',
         {x,y,z,side,rise,u,d:d+19,n0:-25.6,n1:-3.6,l:1})
    }
    rect(main?'playerEnvelope':'shellEnvelope',x,y,2*u+32,2*d+66,0,z+rise*u+26,id,'envelope')
  }
  for(let y of pair?[0,garden?978:1224]:[0])house(garden?1124:640,y,2,garden?35:30,'home:'+y,true)
  const plots=[[-2660,-3560,2,0],[-2475,-1720,1,1],[-2590,-58,2,3],[-2750,1690,1,2],[-2515,3750,2,1],
    [618,-3820,1,3],[352,-2065,2,0],[564,pair?2820:2090,1,2],...pair?[]:[[243,3880,2,1]]]
  for(let [x,y,n,style] of plots){
    if(custom&&[-2475,-2590,-2750,352,564].includes(x))continue
    house(x,y,n,style===1||x===564?38:n===1?41:29,'front:'+y)
    const s=x<0?1:-1,end=x<0?-1703:-759,start=x+s*375
    rect('walk',(end+start)/2,y+287,abs(end-start),148,-3.5,2.1,'front:'+y,'envelope')
    rect('entry',(end+start)/2,y+287,abs(end-start),148,2.1,212.1,'front:'+y,'clearance')
    if(style===1||style===3||style===2&&x>0){
      const a=end-s*20,pickets=style===2||(style===1&&s>0&&n===1)
      rect('gardenBase',a,y-148,22,604,-1.5,21.5,y)
      rect('gardenCap',a,y-148,24,606,20.1,23.9,y)
      for(let k=0;k<4;k++){
        const v=y-448+k*200,b=pickets?10:18
        rect('gardenFence',a,v,b,b,13,89,y);rect('gardenFence',a,v,b+2,b+2,88,92,y)
        if(k===3)continue
        for(let z of [37,71])rect('gardenFence',a,v+100,4.7,198,z-3.5,z+3.5,y)
        if(pickets)for(let i=0;i<12;i++)rect('gardenFence',a+s*4,v+12+i*16,3.6,9,26,82,y)
      }
    }
    for(let k=0;k<9+style;k++){
      const w=Math.cos(.94*k+y*.018),v=y+117-k*63+6*w,h=(style===1?124:83)*R(.76,1.14)*(.92+.21*w)
      const u=end-s*75+R(-17,17)
      rect('frontHedge',u,v,130,130,0,1.25*h,'front:'+y,'proxy')
      thicket(u,v,-2,h,103+12*w,'front:'+y+'.'+k)
    }
    if(style===0||style===2)for(let j=0;j<210;j++)R()
    if(style!==2)rect('mail',end-s*75,y+421,25,48,-1.5,123,y,'envelope')
  }
  if(custom){
    for(let [x,y,id] of [[-2475,-1720,0],[-2590,-58,2],[-2750,1690,3],[352,-2065,4],
                         [564,pair?2820:2090,6],[3070,0,7],[3070,-1810,8],[3070,1810,9]])
       house(x,y,id%3?2:1,id%6===1?38:id%3?29:41,'custom:'+id)
  }else rect('firewood',718,(pair?2820:2090)-527,209,71,0,126,'shed','envelope')
  for(let i=-2;i<=2;i++){
    if(custom&&abs(i)<=1)continue
    const y=i*1810+R(-122,122),x=R(2900,3245),n=i===1||i===-2?1:2
    rear.push({x,y,i})
    house(x,y,n,i%2?n===1?41:29:38,'rear:'+i)
    rect('walk',(2212+x-375)/2,y+287,x-375-2212,136,-2.7,1.3,'rear:'+i,'envelope')
    rect('entry',(2212+x-375)/2,y+287,x-375-2212,136,1.3,211.3,'rear:'+i,'clearance')
    if([-2,0,1].includes(i)){
      const edge=2244,end=i===1?182:148,len=i===0?424:598,start=y+end-len,h=i===-2?37:23
      rect('rearFence',edge,start+len*.5,21,len,-2,h,i)
      rect('rearFence',edge,start+len*.5,24,len+2,h,h+4,i)
      for(let j=0;j<4;j++){
        const at=start+j*len/3
        rect('rearFence',edge,at,8,8,h,96,i)
        rect('rearFence',edge,at,10,10,94.5,97.5,i)
        if(j<3)for(let z of [55,82])rect('rearFence',edge,at+len/6,5,len/3,z-3,z+3,i)
      }
      rect('mail',edge,y+409,29,53,-2,126,i,'envelope')
    }
    for(let k=0;k<15;k++){
      const a=Math.sin(.81*k+1.85*i),h=R(94,188)*(.88+.31*a)
      const u=2348+110*k,v=y-728+R(-27,27)+29*a
      rect('rearHedge',u,v,230,230,0,1.25*h,'rear:'+i,'proxy')
      thicket(u,v,-1,h,173+17*a,'rear:'+i+'.'+k)
    }
  }
  for(let y of [-3640,-1575,820,3100]){
    rect('lampPole',-1588,y,24,24,5,490,y,'envelope')
    rect('lampHead',-1525,y,140,42,475,535,y,'envelope')
    // Conservative interior of the 72 x 39 x 7.5 cylindrical housing.
    rect('lampCore',-1501,y,49,26,521.75,529.25,y,'inscribed')
    rect('lensCore',-1496,y,18,18,513.75,520.25,y,'inscribed')
    for(let s of [-1,1])rect('lampClip',-1517,y+s*12,17,3,528.05,531.55,y)
  }
  for(let side of [-1,1]){
    const edge=-1230+side*325
    for(let j=-3;j<=3;j++)rect('gully',edge-side*17.6,j*1105+181*side,32,54,-.12,.84,j*1105+181*side)
    const end=side>0&&pair?(garden?749:15)-53:1521
    rect('privacy',(-708+end)/2,789*side,end+708+14,21,-4,132,side,'envelope')
    rect('pedestrian',edge+side*78.2,0,132.8,8811,6,216,side,'clearance')
    rect('pedestrianCore',edge+side*78.2,0,120,8811,6,216,side,'clearance')
    rect('curbAbove',edge+side*5,0,13,8811,7.4,217.4,side,'clearance')
    rect('sidewalk',edge+side*73,0,146,8811,0,7.4,side,'envelope')
  }
  for(let y of [-1853,1240,3488])rect('cover',-1476,y,72,72,0,1.26,y,'envelope')
  rect('utility',-1678,945,46,112,5,116,945,'envelope')
  rect('bikeFence',-2494,614,834,10,-1,83,614,'envelope')
  zone('rearLane',[1888,-4565,0,2212,4565,385],'X=2050')
  rect('rearCurb',1893,0,10,9130,-2.4,.8,1893)
  zone('rearPath',[1888,-4565,0,2212,4565,211],'X=2050')
  zone('rearCar',[1920,-4565,0,2180,4565,195],'X=2050')
  zone('crossing',[-905,-742.2,0,-734,742.2,220],'ramp')
  zone('truck',[-1383,-1483,0,-1077,1109,385],'X=-1230')
  zone('stopped',[-1383,209,0,-1077,1109,385],'Y=376')
  zone('gate',[-1383,-339,0,-845,356,385],'gate')
  zone('pallet',[-1230,-284,0,-205,-60,220],'unload')
  zone('courier',[-205,-237,0,-89,-107,220],'jack')
  zone('courier',[-89,-221,0,4,-123,220],'jack')
  zone('tester',[-517,-29,0,-351,87,220],'tester')
  for(const x of [-1314,-1146,-1340,-1138])zone('alternate'+x,[x-153,-1483,0,x+153,1449,385],x)
  // Physical box sections translated across the possible default stop.
  for(let x of [-1230,-1314,-1146]){
    zone('mirror'+x,[x-143,-1458+663.5,210,x-133,376+680.5,270],x)
    zone('truckRoof'+x,[x-123,-1458-2,362.5,x+123,376+536,371.5],x)
    zone('truckBed'+x,[x-121.5,-1458,93.5,x+121.5,376+530,116.5],x)
    for(let axle of [140,605])zone('tire'+x,[x-113,-1458+axle,.5,x-79,376+axle,1],axle)
  }
  for(const y of garden?[-160,290,-295,22]:[10,-255,288]) {
    const x=garden?-281:-285
    zone('parking',[x-252,y-180,0,x+258,y+131,195],y)
  }
  zone('curbParking',[-1164,-620,0,-853,-110,195],-368)
  return {boxes,rear}
}
