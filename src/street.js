import {BufferGeometry,Color,Float32BufferAttribute,MathUtils,MeshStandardMaterial} from 'three'

// The front walk ends on a half bond. Continue its joints to the street,
// widening only the cut stones at the edges until the full 3.60 m opening.
// Both the installer and the delivery van use the 14.5 mm paving datum.
const start=7.755,end=14.751
export const driveHalfWidth=z=>1.014+.786*MathUtils.smoothstep(z,start,9.91)
export const driveway=(()=>{
 const layers=Array.from({length:3},()=>({pos:[],uv:[],index:[]}))
 function quad(layer,...points){
  const {pos,uv,index}=layers[layer],k=pos.length/3
  for(const [x,y,z] of points){pos.push(x,y,z);uv.push(x*.26,z)}
  index.push(k,k+1,k+2,k,k+2,k+3)
 }
 function stone(layer,left,right,z0,z1){
  // Flat bed and four small chamfers. Hidden sides and bottoms are omitted.
  const outline=(d,y)=>[
   [left[0]+d,y,z0+d],[left[1]+d,y,z1-d],
   [right[1]-d,y,z1-d],[right[0]-d,y,z0+d]
  ]
  const top=outline(.006,.0145),rim=outline(.002,-.004)
  quad(layer,...top)
  for(let i=0;i<4;i++){
   const j=(i+1)%4
   quad(layer,top[i],rim[i],rim[j],top[j])
  }
 }
 const rows=23
 for(let row=0;row<rows;row++){
  const z0=start+row*(end-start)/rows,z1=start+(row+1)*(end-start)/rows
  const a=driveHalfWidth(z0),b=driveHalfWidth(z1)
  quad(2,[-a-.061,-.005,z0],[-b-.061,-.005,z1],[b+.061,-.005,z1],[a+.061,-.005,z0])
  stone(1,[-a-.061,-b-.061],[-a,-b],z0,z1)
  stone(1,[a,b],[a+.061,b+.061],z0,z1)
  let left=[-a,-b],col=0
  for(let j=-3;j<=4;j++){
   const x=(j-(row%2)*.5)*.507
   if(x< -a+.102)continue
   const edge=x>a-.102
   const right=edge?[a,b]:[x,x]
   stone((row+col++*3)%8===0?1:0,left,right,z0,z1)
   if(edge)break
   left=right
  }
 }
 return layers.map(({pos,uv,index})=>{
  const g=new BufferGeometry()
  g.setAttribute('position',new Float32BufferAttribute(pos,3))
  g.setAttribute('uv',new Float32BufferAttribute(uv,2))
  g.setIndex(index);g.computeVertexNormals()
  return g
 })
})()

// On a duplex the second entrance skirts the garden mounting pad, then
// joins the walk just before it widens. The paving is below the placement
// plane and above the turf, so it never lifts equipment or changes a save.
export function duplexWalk(doorX){
 const radius=.945,cx=doorX-radius,cz=5.96,join=1.082,step=.854
 const pos=[],uv=[],index=[],edges=[-.781,-.717,-.239,.239,.717,.781]
 function run(length,segments,point){
  const rows=Math.round(length/.49),pitch=length/rows
  for(let row=0;row<rows;row++)for(let col=0;col<edges.length-1;col++){
   for(let j=0;j<=segments;j++){
    const along=row*pitch+.004+(pitch-.008)*j/segments
    for(const d of [edges[col]+.003,edges[col+1]-.003]){
     const [x,z]=point(along,d)
     pos.push(x,-.001,z);uv.push(x,z)
    }
    if(j){
     const i=pos.length/3-2
     index.push(i-2,i,i-1,i-1,i,i+1)
    }
   }
  }
 }
 run(cz-step,1,(s,d)=>[doorX+d,step+s])
 run(radius*Math.PI/2,6,(s,d)=>[cx+(radius+d)*Math.cos(s/radius),cz+(radius+d)*Math.sin(s/radius)])
 run(cx-join,1,(s,d)=>[cx-s,cz+radius+d])
 const g=new BufferGeometry()
 g.setAttribute('position',new Float32BufferAttribute(pos,3))
 g.setAttribute('uv',new Float32BufferAttribute(uv,2))
 g.setIndex(index);g.computeVertexNormals();g.userData.transient=true
 function contains(x,z){
  if(x<join||z<step)return false
  const offset=z<cz?x-doorX:x<cx?z-cz-radius:Math.hypot(x-cx,z-cz)-radius
  return Math.abs(offset)<.83
 }
 return {geometry:g,contains}
}

// Keep the same strip at any street length. Use the existing aggregate scan
// at two scales, with granite setts along the kerb, road dirt and subtle wear
// along the wheel paths. No extra geometry or full-screen pass.
export function asphalt(map){
 const material=new MeshStandardMaterial({color:new Color(.37,.45,.56),map,roughness:.93})
 if(!map)return material
 material.customProgramCacheKey=()=> 'asphalt-kerb'
 material.onBeforeCompile=shader=>{
  shader.vertexShader='varying vec3 lanePos;\n'+shader.vertexShader.replace('#include <uv_vertex>',`
   #include <uv_vertex>
   mat4 laneFrame=modelMatrix;
   #ifdef USE_INSTANCING
    laneFrame*=instanceMatrix;
   #endif
   float halfRoad=length(laneFrame[2].xyz)*.5;
   lanePos=vec3(position.x*length(laneFrame[0].xyz),position.z*2.*halfRoad,halfRoad);
  `)
  shader.fragmentShader='varying vec3 lanePos;\n'+shader.fragmentShader.replace('#include <map_fragment>',`
   vec2 surface=lanePos.xy;
   float margin=lanePos.z-abs(surface.y);
   vec3 grains=texture2D(map,surface*.53).rgb;
   float patches=texture2D(map,vec2(surface.x*.049,surface.y*.17)).r;
   float wheels=abs(abs(abs(surface.y)-lanePos.z*.46)-.74);
   float wear=1.-smoothstep(.05,.4,wheels);
   vec3 tar=grains*(.78+.96*patches)*(1.-.153*wear);
   vec2 block=vec2(surface.x/.218,(margin-.031)/.15);
   vec2 edge=abs(fract(block)-.5);
   float seam=max(edge.x,edge.y);
   float pixel=max(.015,length(fwidth(block)));
   float grooves=smoothstep(.458-.39*pixel,.495+.39*pixel,seam)*(1.-smoothstep(.22,1.,pixel));
   vec3 granite=grains*vec3(2.07,1.94,1.77)*(1.-.61*grooves+.085*sin(floor(block.x)*7.91));
   float edgeFade=1.-smoothstep(.319,.343,margin);
   vec3 paving=mix(tar,granite,edgeFade);
   diffuseColor.rgb*=paving*(1.-.49*exp(-max(.0,margin)*13.)-.36*exp(-abs(margin-.33)*39.));
  `)
 }
 return material
}
