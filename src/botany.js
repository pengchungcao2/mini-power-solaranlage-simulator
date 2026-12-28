import * as T from 'three'
import {fieldNoise,terrainTintBytes,terrainSize} from './terrain.js'
import leaves from '../public/bau-leaf-color.jpg'
import cutout from '../public/bau-leaf-alpha.jpg'
import bark from '../public/bau-bark.jpg'

// Direct scans of individual leaves and fir tips, arranged in two fans per species.
// See research/architecture.md for the source maps. No camera-facing billboards.
const {sin,cos,PI,max,min,abs}=Math
const v=(x=0,y=0,z=0)=>new T.Vector3(x,y,z),up=v(0,1,0)
const horiz=(a,d,y=0)=>v(cos(a)*d,y,sin(a)*d)
const materials=[],woody=[],cache=new Map()
export function foliageLight(darkness){
 for(const m of materials)m.emissiveIntensity=1-.78*darkness
}
export function arboretum(load){
 if(materials.length)return materials.slice(0,3)
 const map=load(leaves,[1,1]),alphaMap=load(cutout,[1,1],true)
 map.anisotropy=alphaMap.anisotropy=2
 for(const [index,rgb] of [0xb2c3a9,0xe6d9ac,0xe8edcb,0x8cabb7,0xaec0c8].entries()){
  // The same scan contains solid beech leaves and much finer fir needles.
  // Averaging a patch of needles at street distance leaves little coverage.
  // Use different cutoffs in the colour pass and the matching depth pass.
  const m=new T.MeshLambertMaterial({color:rgb,map,alphaMap,alphaTest:index<3?.34:.192,
   side:T.DoubleSide,vertexColors:true,emissive:0x737d78})
  // These normals follow the crown envelope. Inverting them on a back face
  // would reveal a dark triangular card on an otherwise sunlit branch.
  m.onBeforeCompile=shader=>{
   shader.fragmentShader=shader.fragmentShader.replace('#include <normal_fragment_begin>',
    '#include <normal_fragment_begin>\nnormal *= faceDirection;')
    .replace('#include <color_fragment>',
     '#include <color_fragment>\ntotalEmissiveRadiance *= diffuseColor.rgb;')
    .replace('#include <lights_fragment_end>',`
     #include <lights_fragment_end>
     // Warm light transmitted through the thinner, outer leaves. Limit the
     // effect to the backlit rim and use the actual sun colour and strength.
     #if NUM_DIR_LIGHTS > 0
      vec3 sunVector=directionalLights[0].direction;
      float scatter=max(0.,dot(-normalize(vViewPosition),sunVector));
      float rim=1.-abs(dot(normal,normalize(vViewPosition)));
      float thin=smoothstep(.64,1.36,vColor.g);
      float glow=(.016+.096*scatter*scatter)*(.24+.76*rim)*thin;
      reflectedLight.directDiffuse+=directionalLights[0].color*diffuseColor.rgb*vec3(1.47,1.06,.51)*glow;
     #endif
    `)
  }
  materials.push(m)
 }
 const trunk=load(bark,[1,1])
 for(const shade of [0xf8f2e8,0xe1d7bc])woody.push(new T.MeshStandardMaterial({
  color:shade,roughness:.96,map:trunk,bumpMap:trunk,bumpScale:.006,vertexColors:true
 }))
 return materials.slice(0,3)
}
function buffer(){
 const pos=[],uv=[],normal=[],color=[],idx=[]
 function add(p,n,u,w,c){
  pos.push(...p.toArray());normal.push(...n.toArray());uv.push(u,w);color.push(...c)
 }
 function geo(){
  const g=new T.BufferGeometry()
  for(const [name,arr,size] of [['position',pos,3],['uv',uv,2],['normal',normal,3],['color',color,3]])
   g.setAttribute(name,new T.Float32BufferAttribute(arr,size))
  g.setIndex(idx)
  return g
 }
 return {add,geo,idx,pos}
}
// Two joined panels flex and twist around the stem. Mirrored scans still
// point away from the stem. Keep a two-pixel gutter between atlas quadrants.
function spray(buf,p,tip,width,roll,light,pine,alt,curve,phase=0,shoot=false,far=false){
 const dir=tip.clone().sub(p),length=dir.length()
 dir.normalize()
 const out=shoot?v(p.x+.21*sin(phase),.62*(p.y-4.38),p.z+.23*cos(phase)).normalize():null
 const open=shoot&&abs(dir.dot(out))<.998
 if(open){
  dir.addScaledVector(out,-(.39+.195*sin(phase*1.72))*dir.dot(out)).normalize()
  tip=p.clone().addScaledVector(dir,length)
 }
 const side=dir.clone().cross(open?out:abs(dir.y)>.96?v(1):up).normalize()
 side.applyAxisAngle(dir,open?(roll-PI*.5)*.64:roll)
 const sideNormal=dir.clone().cross(side)
 const crown=tip.clone().multiplyScalar(.45)
 crown.y=pine?.47+.045*tip.y:phase?.31+.23*(tip.y-4.1):.56
 const skew=sin(phase*1.23),bend=(phase?.56:.64)*cos(phase*2.83),mirror=sin(phase*1.92)<0
 const gold=.123*sin(phase*.89),u=.5*Number(!!alt)
 // Bow both the midrib and the lateral shoots on the main canopy.
 // Short secondary twigs use a single bend to keep the silhouette light.
 const curved=phase&&!pine&&!far&&width>.35&&(!shoot||cos(phase*1.49)>-.27)
 const folded=curved||phase&&cos(phase*1.49)>(far?.18:shoot?.27:pine?.55:-.18)
 const rows=curved?3:folded||shoot?2:3,cols=folded?3:2
 for(let row=0;row<rows;row++){
  const t=row/(rows-1),mid=p.clone().lerp(tip,t).addScaledVector(sideNormal,t===.5?(curved?.122*width+.052*length:curve):0)
  const axis=side.clone().applyAxisAngle(dir,bend*(t-.5))
  const w=(pine?0:.5)+.002+.496*t
  const span=width*(t===0?.74:t===.5?1.09:(curved?.77:.93)+skew*.083)
  for(let col=0;col<cols;col++){
   const f=col/(cols-1),k=f-.5,m=mid.clone().addScaledVector(axis,k*span).addScaledVector(dir,.137*k*skew*t)
   if(folded&&k){
    m.addScaledVector(sideNormal,-span*(.079+t*.094+curve*.19))
    m.addScaledVector(dir,-.116*span*t)
   }
   const n=crown.clone().addScaledVector(axis,k*.77).addScaledVector(dir,.31*t)
   if(phase)n.addScaledVector(up,.17*cos(phase*1.7))
   n.normalize()
   const amount=light*(.54+.71*t+k*bend*.30+(shoot?.14*sin(phase+2*k):0))
   buf.add(m,n,u+.002+(mirror?1-f:f)*.496,w,[amount*(1+gold),amount,amount*(.97-gold)])
   if(row&&col){
    const i=buf.pos.length/3-1,q=i-cols
    buf.idx.push(q-1,q,i-1,i-1,q,i)
   }
  }
 }
 return tip
}
export const hedgeSpray=(()=>{
 const b=buffer()
 for(let i=0;i<5;i++){
  const a=i*PI*.4,r=.31+.135*(i%2)
  spray(b,horiz(a,-r*.28,-.38),horiz(a,r*.69,.39-.045*(i%3)),.78,.44*cos(i*3),.92,false,i%2,.075)
 }
 return b.geo()
})()
// Open tapered branch sections share a texture in metric coordinates.
function branch(buf,p,end,r0,r1,sides=6){
 const d=end.clone().sub(p).normalize(),s=d.clone().cross(abs(d.y)>.94?v(1):up).normalize()
 for(let i=0;i<=sides;i++){
  const a=PI*2*i/sides,n=s.clone().applyAxisAngle(d,a)
  for(const [base,r] of [[p,r0],[end,r1]]){
   const b=.59+.59*min(1,base.y*.87)+.055*cos(3*a)
   const point=base.clone().addScaledVector(n,r*(1+.035*sin(a*4.4)))
   buf.add(point,n,i/sides,base.y*.52,[b,b,b])
  }
  const j=buf.pos.length/3-2
  if(i)buf.idx.push(j-2,j,j-1,j-1,j,j+1)
 }
}
// The last pair of leaves on each twig has thickness across the midrib
// and a drooping point. At low angles this breaks up the edge of the scans.
// All tips on the same mature tree share a single indexed mesh.
const leafTipPaint=new T.MeshLambertMaterial({
 side:T.DoubleSide,vertexColors:true,emissive:0x0c1004
})
function tips(b,root,end,phase,light){
 const stem=end.clone().sub(root),direction=stem.clone().normalize()
 const normal=direction.clone().cross(abs(direction.y)>.93?v(1):up).normalize()
 const axis=normal.clone().applyAxisAngle(direction,.73*cos(phase))
 const fold=axis.clone().cross(direction).normalize()
 for(let j=0;j<2;j++){
  const side=j?(sin(phase)>0?1:-1):0,h=sin(phase*4.77+j*2.39),length=.102+.023*h
  const p=root.clone().addScaledVector(stem,side?.74:1)
  const towards=direction.clone().addScaledVector(axis,side*1.35).addScaledVector(up,.31*cos(j+phase)).normalize()
  const across=towards.clone().cross(fold).normalize().applyAxisAngle(towards,h*.67)
  const shine=fold.clone().addScaledVector(up,.86).addScaledVector(across,.41*side).normalize()
  const index=b.pos.length/3,brightness=light*(.95+.19*cos(2.27*phase-j))
  for(const [a,d,c] of [[0,0,.62],[.32,.32,.87],[.43,0,1.08],[.32,-.32,.96],[.72,-.21,.93],[1,0,1.2],[.72,.21,1.12]]){
   const q=p.clone().addScaledVector(towards,a*length).addScaledVector(across,d*length)
   q.y+=length*(.074*sin(a*PI)-.235*a*a-.17*abs(d))
   const lum=c*brightness
   b.add(q,shine.clone().addScaledVector(across,d*.93).normalize(),a,d+.5,
    [lum*(.057+.009*h),lum*(.107+.02*h),lum*(.008+.004*h)])
  }
  for(const i of [0,1,2,2,3,0,2,1,6,6,5,2,2,5,4,4,3,2])b.idx.push(index+i)
 }
}
function grow(pine,variation,far){
 let seed=12747+87533*variation+(pine?313:0)
 const r=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
 const bark=buffer(),leaf=buffer(),fringe=buffer(),centres=[]
 const stem=y=>v((pine?.008:.039)*y*sin(.95*y+variation),y,(pine?.008:.036)*y*cos(.83*y-variation))
 const top=pine?8.82:7.45
 // One continuous collar sinks through the turf. The buttresses flatten
 // into the soil before the bark reaches the ground. Keep the same seed
 // consumption as the old root sections so the crowns do not move.
 const sides=12,flutes=Array.from({length:16},r)
 const rings=[-.052,.021,.113,...[.037,.124,.24,.34,.473,.618,.756,.862,.944,1].map(f=>top*f)]
 for(const [row,y] of rings.entries()){
  const p=stem(y),axis=stem(y+.01).sub(stem(y-.01)).normalize()
  const d=(pine?.127:.158)*(1-.93*y/top)
  const flare=max(0,1-y/.29)**3,base=.52+.66*min(1,y*.93)
  for(let i=0;i<=sides;i++){
   const k=i%sides,a=PI*2*(i+.33*flutes[12])/sides
   const lobe=flutes[k]*(k%2?.23:.87)+.28
   const n=horiz(a,1),point=p.clone().addScaledVector(n,d*(1+flare*lobe+.029*cos(a*3+flutes[13])))
   n.y=flare*lobe*1.45-n.dot(axis)/axis.y
   const light=base*(1+.068*cos(3*a+flutes[14])+.04*sin(a+flutes[15]))
   bark.add(point,n.normalize(),i/sides,y*.52,[light,light,light])
   centres.push(p.x,p.z)
   if(i&&row){
    const j=bark.pos.length/3-1,q=j-sides-1
    bark.idx.push(q-1,j-1,j,q-1,j,q)
   }
  }
 }
 let index=0
 const fan=(base,end,width,roll,tint,curve=.11,shoot=false)=>{
  const i=index++
  const phase=i*2.39996+variation*17.27+.71
  return spray(leaf,base,end,width,roll,tint,pine,cos(phase)>0,curve,phase,shoot,far)
 }
 if(pine){
  for(let j=0;j<19;j++){
   const f=j/19,y=1.16+f*7.39+(r()-.5)*.17
   const count=9-Math.floor(f*3.1)
   for(let i=0;i<count;i++){
    const a=PI*2*i/count+j*2.47+.38*r()
    const length=(.24+1.79*(1-f)**(.73+variation*.18))*(.77+.39*r()),b=stem(y+.36*r())
    const joint=b.clone().add(horiz(a,length*.62,-.56+r()*.44+f*.48))
    const end=joint.clone().add(horiz(a+.32*r()-.15,length*.38,.078+r()*.24))
    if(!far)branch(bark,b,joint,.029-.018*f,.009,5)
    const light=(.84+.55*f)*(.79+r()*.55)
    if(far){
     // Every whorl keeps a bowed, drooping arm and an upright fan. Their
     // shared base connects at the trunk even when viewed from above.
     fan(b,end,length*1.31,.35-.75*r(),light,-.17*length)
     const crest=end.clone().add(horiz(a,-length*.12,.17+.18*length))
     fan(b,crest,length*1.16,1.19+.65*r(),light*1.13,.084*length)
     continue
    }
    fan(b,end,length*.92,.29-.61*r(),light,-.22)
    fan(b,end,length*.79,1.15+.68*r(),light*.94,.123)
    fan(b,stem(y+.79).add(horiz(a,length*.62)),length*.87,1.75*r(),light*.92,.086)
    for(const k of [-1,1]){
     const m=b.clone().lerp(joint,.46)
     const tip=m.clone().add(horiz(a+k*(.38+r()*.69),length*.71,-.66+r()*.73+.27*f))
     fan(m,tip,length*.59,.78*k,light,-.16)
    }
   }
  }
  for(let i=0;i<5;i++)fan(stem(7.6),horiz(i*2.39,.14,9),.48,i*.6,1.15,.023)
 }else{
  // Divide the 54 terminal boughs unevenly. Longer lateral branches occupy
  // the upper middle of the crown. Each tip has two curved inner fans and
  // smaller, twisted shoots with a folded leaf pair at the outer tips.
  const forks=[3,2,4,3,4,2,3,2,4,3,4,4,2,3,2,3,4,2]
  for(let i=0;i<18;i++){
   const f=(i+.5)/18,a=i*2.39+r()*.67,b=stem(1.62+f*4.13+r()*.46)
   const crownY=2.94+f*4.41+.47*(r()-.5)
   const radius=(.48+1.53*sin((f**(.77+variation*.23))*PI)**(.35+variation*.12))*
    (1+.125*cos(a+variation)+.089*sin(3.1*a+variation))
   const reach=radius*(.54+.19*r()),rise=(crownY-b.y)*(.63+.21*r())
   const arc=b.clone().add(horiz(a,reach*.43,rise*(.42+.26*r())))
   const fork=b.clone().add(horiz(a+.44*r()-.22,reach,rise))
   branch(bark,b,arc,.076-.044*f,.05-.028*f,far?4:6)
   branch(bark,arc,fork,.051-.026*f,.018,far?3:6)
   const count=forks[(i+variation*5)%forks.length]
   for(let k=0;k<count;k++){
    const dir=a+.58*(k-(count-1)*.5)+.46*(r()-.5)
    const origin=arc.clone().lerp(fork,k===1?1:.27+.65*r())
    const h=crownY+.63*(r()-.5)
    const tip=stem(h).add(horiz(dir,radius*(.74+.32*r())))
    if(!far)branch(bark,origin,tip,.023,.006,4)
    const spread=.81+.35*r(),sun=.74+.52*f+.26*r()
    if(far){
     // A complete fork per terminal bough instead of every third spray.
     // Overlap two shaded inner branches and spread the lit tips in three
     // dimensions. The whole crown still fits one indexed draw.
     const node=origin.clone().lerp(tip,.63)
     const reach=spread*(.59+.27*r()),height=.22+.26*f
     fan(origin,tip,1.19*spread,PI*r(),sun*.78,.09)
     fan(origin,tip.clone().add(horiz(dir+.64,.18,height)),.97*spread,PI*r(),sun*.97,.06,true)
     for(const side of [-1,1]){
      const end=node.clone().add(horiz(dir+side*(.66+.48*r()),reach,height+.76*(r()-.44)))
      fan(node,end,spread*(.72+.35*r()),PI*r(),sun*(1.02+.32*r()),.07,true)
     }
     continue
    }
    fan(origin.clone().lerp(tip,.36),tip,.86*spread,PI*r(),sun*.71)
    fan(arc.clone().lerp(fork,.4),fork.clone().add(horiz(dir+.91,.48,.51)),.94*spread,PI*r(),sun*.82)
    for(let n=0;n<9;n++){
     const phi=dir+n*2.39+.72*r(),length=(.35+.35*r())*spread
     const root=origin.clone().lerp(tip,.68+.31*r())
     const point=root.clone().add(horiz(phi,length,.24+f*.20-.59*r()+.23*sin(n*1.9)))
     const scale=.95+.108*sin(n*3.77+dir)
     const outer=fan(root,point,(.465+.29*r())*spread*scale,PI*r(),sun*(.86+.53*r()),0,true)
     // Short twigs at a second angle break up the repeating, planar edges.
     if(!far&&n%4===0){
      const node=root.clone().lerp(outer,.68)
      branch(bark,root,outer,.008,.003,3)
      tips(fringe,node,outer,phi+dir*.94,sun)
      const bud=node.clone().add(horiz(phi+1.79,length*.36,.16*cos(phi)))
      spray(leaf,node,bud,.26*spread,.88*cos(n+phi),sun*1.21,false,n%2,0,phi*2.39,true)
     }
    }
   }
  }
 }
 const leaves=leaf.geo(),wood=bark.geo()
 leaves.computeBoundingBox()
 const {min:lo,max:hi}=leaves.boundingBox
 const extent=pine?1.9:2.5
 const sx=extent/max(abs(lo.x),abs(hi.x)),sy=(pine?9:8)/hi.y,sz=extent/max(abs(lo.z),abs(hi.z))
 const edge=fringe.pos.length?fringe.geo():null
 for(const geo of [leaves,wood,edge])if(geo)geo.scale(sx,sy,sz)
 for(let i=0;i<centres.length;i+=2){centres[i]*=sx;centres[i+1]*=sz}
 return [leaves,wood,edge,centres]
}
export function plant(t,pine,variation,far=false){
 const key=variation%3+(pine?3:0)+(far?6:0)
 if(!cache.has(key))cache.set(key,grow(pine,variation%3,far))
 const [leaves,wood,edge,centres]=cache.get(key)
 if(edge){
  const tips=new T.Mesh(edge,leafTipPaint);tips.receiveShadow=true;t.add(tips)
 }
 const crown=new T.Mesh(leaves,materials[pine?3+variation%2:variation%3]),stem=new T.Mesh(wood,woody[+!!pine])
 for(const o of [crown,stem]){o.castShadow=o.receiveShadow=true;t.add(o)}
 // Only an individually resized tree needs its own buffer. Leave the
 // shared village geometry untouched and reuse the copy during a drag.
 let last=1
 return scale=>{
  if(scale===last)return
  last=scale
  if(stem.geometry===wood){
   stem.geometry=wood.clone()
   stem.geometry.userData.transient=true
  }
  const pos=stem.geometry.attributes.position,base=wood.attributes.position
  for(let j=0;j<centres.length;j+=2){
   const x=centres[j],z=centres[j+1],i=j/2
   pos.setX(i,x+(base.getX(i)-x)/scale)
   pos.setZ(i,z+(base.getZ(i)-z)/scale)
  }
  pos.needsUpdate=true
  stem.geometry.boundingSphere=null
  stem.geometry.boundingBox=null
 }
}
function terrainTint(){
 const data=terrainTintBytes()
 const t=new T.DataTexture(data,terrainSize,terrainSize)
 t.generateMipmaps=true;t.magFilter=T.LinearFilter
 t.minFilter=T.LinearMipmapLinearFilter;t.needsUpdate=true
 return t
}
// Overlapping spurs fall behind the arable slopes. They share one draw,
// but their silhouettes and shadows are independent. Treat each ridge as
// more distant than the last to retain the depth cue even in wide views.
function hinterland(parent,noise){
 const out=buffer(),count=427
 const ridges=[[162,10.2,[.15,.18,.073]],[183,16.3,[.123,.163,.099]],[203,25.8,[.116,.153,.137]]]
 for(const [j,[end,crest,tint]] of ridges.entries()){
  const phase=2.57*j
  for(const [i,t] of [0,.21,.45,.69,.89,1].entries())for(let k=0;k<count;k++){
   const a=k*2*PI/count,x=end*cos(a),z=end*sin(a)
   const broad=fieldNoise(x*.018+8.8*j,z*.018)
   const shoulder=fieldNoise(x*.042-j*3.71,z*.042+.14*t)
   const hollow=fieldNoise(x*.087+.46*t,z*.094+j*3.41)
   const detail=fieldNoise(x*.192-j*4.92,z*.194+2.17*t)
   const sway=sin((5+j)*a+phase)+.58*cos(11*a-phase)+.35*sin(16*a+phase)
   const r=end-(1-t)*(j===2?39:45)+3.1*broad+1.2*shoulder
   const high=crest+(j===2?3.2:3.4)*sway+
    broad*(j===2?4.6:5.1)+2.92*shoulder+1.69*hollow+1.06*detail
   const y=-8+(high+8)*t*(1.42-.42*t)+.47*detail+.12*sin(a*79+j)
   const tone=.91+.28*shoulder+.27*hollow+.22*detail+.17*t
   // Distinct near pasture and distant, cooler ridge. Retain the game's
   // directional lighting and time-dependent fog colour at every distance.
   out.add(horiz(a,r,y),up,.5+x*r/end*.00182,.5+z*r/end*.00182,tint.map(c=>c*tone))
   if(i){
    const q=out.pos.length/3-1,p=q-count,prev=k?-1:count-1
    out.idx.push(p+prev,p,q+prev,q+prev,p,q)
   }
  }
 }
 const geo=out.geo();geo.computeVertexNormals()
 const mat=new T.MeshLambertMaterial({vertexColors:true,map:noise})
 mat.onBeforeCompile=shader=>{
  shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',`
   vec2 xy=vMapUv+.006*vec2(sin(23.*vMapUv.y),cos(31.*vMapUv.x));
   vec3 drift=texture2D(map,xy).gba*2.-1.;
   float catchLight=smoothstep(-.38,.38,drift.x+.76*drift.y);
   diffuseColor.rgb*=mix(vec3(.79,.87,.94),vec3(1.18,1.14,1.02),catchLight);
   diffuseColor.rgb*=1.+.31*drift.z+.091*drift.y;
  `).replace('#include <fog_fragment>',`
   #ifdef USE_FOG
    float range=length(vViewPosition);
    float depth=1.-exp(-pow(max(fogDensity,.0108)*range*.49,2.));
    float haze=mix(.421,.826,smoothstep(135.,204.,range));
    // Let the ridge recede into precipitation beyond the nearer fields.
    haze=mix(haze,.992,smoothstep(.017,.036,fogDensity));
    gl_FragColor.rgb=mix(gl_FragColor.rgb,fogColor,haze*depth);
   #endif
  `)
 }
 const hills=new T.Mesh(geo,mat)
 hills.raycast=()=>{}
 parent.add(hills)
 return hills
}
export function rollingFields(parent,lawn){
 const out=buffer(),slices=248,noise=terrainTint()
 const hills=hinterland(parent,noise)
 const rings=[0,9,18,29,39,42,45,49,53,57,61,65,69,73,77,81,85,89,93,97,101,105,109,113,117,121,125,129,133,137,141]
 for(const [j,d] of rings.entries())for(let i=0;i<=slices;i++){
  const a=2*PI*i/slices,x=d*cos(a),z=d*sin(a)
  const k=T.MathUtils.smoothstep(d,42,90),distant=T.MathUtils.smoothstep(d,75,134)
  const rim=T.MathUtils.smoothstep(d,107,141)
  const roll=fieldNoise(x*.021,z*.021)*3.36+fieldNoise(x*.046,z*.046)*1.38+fieldNoise(x*.087,z*.087)*.39
  const y=-.012+k*(2.14+roll*1.24)+distant*(3.54+roll*.78)+rim*(1.58-.52*roll+2.16*sin(5*a+.42))
  const tint=1-k*.14-distant*.16-rim*.157
  out.add(v(x,y,z),up,x*.0088,z*.0088,[tint,tint,tint])
  if(i&&j){
   const p=out.pos.length/3-1,q=p-slices-1
   out.idx.push(q-1,q,p-1,p-1,q,p)
  }
 }
 const geom=out.geo();geom.computeVertexNormals()
 lawn.vertexColors=true
 lawn.onBeforeCompile=shader=>{
  shader.uniforms.landscapeNoise={value:noise}
  shader.fragmentShader='uniform sampler2D landscapeNoise;\n'+shader.fragmentShader.replace('#include <map_fragment>',`
   vec2 worldXZ = vMapUv / .4488;
   // At eye level the last few metres of the lot are often less than a
   // pixel high. Reduce patch contrast only on this grazing-angle strip.
   vec2 footprint=fwidth(worldXZ);
   float grazing=smoothstep(.108,.85,length(footprint))*smoothstep(8.,26.,vViewPosition.z);
   float radius=length(worldXZ);
   vec4 n=texture2D(landscapeNoise,.5+worldXZ/(58.+1.70*radius))*2.-1.;
   n*=1.-vec4(.89,.82,.99,1.)*grazing;
   float field=smoothstep(11.,33.,radius+5.*n.g);
   vec2 warped = vMapUv + n.rb*.54 + n.bg*.37;
   vec3 base=texture2D(map,warped,1.6*grazing).rgb;
   vec3 alternate=texture2D(map,mat2(.384,.452,-.452,.384)*warped+n.gg*.38,1.6*grazing).rgb;
   float mixWeight=clamp(.42 + .48*n.b + .21*n.r,.14,.83);
   vec3 mixed=mix(base,alternate,mixWeight);
   // The green channel in the real grass scan carries clumps of short and
   // long blades. It breaks up the edges of the larger, drier patches.
   float blade=clamp((base.g-alternate.g)*2.,-.32,.32);
   float dry=smoothstep(-.59,.66,n.r+.22*n.g+.32*n.a+blade);
   vec3 grass=mix(vec3(.64,1.015,1.23),vec3(1.53,1.07,.88),dry);
   float shade=.93+.14*field+(.19*n.g+.105*n.b+.247*n.a)*(.98+.14*field);
   // Strands of cut grass catch grazing light in subtly different directions.
   vec2 local=worldXZ+vec2(.045*n.b,.045*n.r);
   float yard=(1.-smoothstep(8.,14.,radius))*(1.-grazing);
   float clumps=texture2D(map,warped*1.94+n.gr*.21,1.3*grazing-.31).g;
   float strip=sin(4.24*local.x+.18*sin(.71*local.y)+n.a*.35);
   float nap=.033*strip+.74*clamp((clumps-mixed.g),-.29,.29);
   shade*=1.+nap*yard;
   diffuseColor.rgb *= mixed * shade * mix(vec3(1.),grass,.92+.058*field);
   // The meadow remains level for placement. Irregular margins separate it
   // from strips of young and mature crops following the long slopes.
   float pixel=length(footprint);
   vec2 land=mat2(.91,-.415,.415,.91)*worldXZ;
   land+=vec2(2.8*sin(land.y*.059)+1.62*cos(land.x*.107),5.*sin(land.x*.042)+1.8*sin(land.y*.097));
   land+=.72*n.gb;
   float span=(land.y+23.)/46.;
   float row=floor(span);
   float spacing=19.2+6.6*cos(row*2.7+.61);
   vec2 area=vec2(land.x/spacing+.77*row+.099*(fract(span)-.5),span);
   vec2 plotID=floor(area);
   float crop=fract(52.982*fract(dot(plotID,vec2(.0731,.2737))+.37));
   vec2 edge=min(fract(area),1.-fract(area))*vec2(spacing,43.);
   float aa=clamp(pixel*.29,.16,2.7);
   float margin=min(edge.x,edge.y);
   float border=smoothstep(.04,1.2*aa+.52+.37*n.b,margin);
   float detail=1.-smoothstep(.38,1.8,pixel);
   float rows=sin(land.x*2.91+land.y*.042)*detail;
   vec3 crops=mix(vec3(.45,.84,.83),vec3(1.14,1.21,.87),smoothstep(.09,.49,crop));
   crops=mix(crops,vec3(2.1,1.12,.77),smoothstep(.53,.87,crop));
   crops*=.97+.057*rows+.088*sin(land.x*.54+land.y*.021);
   vec3 sward=mix(vec3(.82,.89,.76),crops,border);
   // Reserve the two central strips as continuous grass. Let the meadow
   // turn to grain at an actual headland instead of fading in a circle.
   float side=max(abs(area.x)-1.,abs(area.y-.5)*2.-1.)*23.;
   float farm=.71*smoothstep(-.24-aa,.64+aa,side);
   farm*=1.-.91*smoothstep(92.,142.,radius);
   // Grass verges and narrow tramlines. Fade details near grazing angles
   // before the mark would be smaller than a pixel.
   float verge=1.-smoothstep(.17,.61+aa,margin);
   float ruts=abs(abs(fract(.094*land.x+.1*plotID.y)-.5)-.108);
   float pair=(1.-smoothstep(.007,.023+aa*.037,ruts))*(1.-smoothstep(.14,1.04,pixel));
   sward*=mix(vec3(1.),vec3(.54,.78,.62),verge*(1.-smoothstep(.61,2.1,aa)));
   sward*=1.-.145*pair*border;
   diffuseColor.rgb*=mix(vec3(1.),sward,farm*(1.-.38*smoothstep(1.3,7.8,pixel)));
  `).replace('#include <fog_fragment>',`
   #ifdef USE_FOG
    float range=length(vViewPosition);
    float haze=1.-exp(-pow(max(fogDensity,.0096)*range*.474,2.));
    float bank=smoothstep(.017,.036,fogDensity)*smoothstep(15.,70.,range);
    gl_FragColor.rgb=mix(gl_FragColor.rgb,fogColor,haze*mix(.59,.955,bank));
   #endif
  `)
 }
 const ground=new T.Mesh(geom,lawn);ground.receiveShadow=true;parent.add(ground)
 ground.name='rollingFields'
 // The level centre normally ends at 42 m. Move the decorative hills
 // outside the editable square, retaining the grass texture's metre scale.
 ground.userData.expand=wide=>{
  const scale=wide?4:1
  if(ground.scale.x===scale)return
  const ratio=scale/ground.scale.x
  ground.scale.set(scale,1,scale)
  hills.scale.set(scale,1,scale)
  lawn.map?.repeat.multiplyScalar(ratio)
  lawn.aoMap?.repeat.multiplyScalar(ratio)
 }
}
