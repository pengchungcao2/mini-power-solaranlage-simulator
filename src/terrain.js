import {MathUtils} from 'three'

export const terrainSize=256
// The same low-frequency field shapes both the contours and the damp/dry
// patches of grass. Interpolate across random lattice points to avoid visible
// grid edges. Keep this deterministic for both offline and live builds.
export function fieldNoise(x,z){
 const u=Math.floor(x),w=Math.floor(z),a=x-u,b=z-w
 const m=a*a*(3-2*a),n=b*b*(3-2*b)
 const sample=(x,z)=>{
  let k=Math.imul(x,131677)+Math.imul(z,298757)+329219
  k=Math.imul(k^(k>>>13),139709)
  k=Math.imul(k^(k>>>15),377419823)
  return ((k^(k>>>16))>>>0)/2147483648-1
 }
 return (1-n)*((1-m)*sample(u,w)+m*sample(u+1,w))+n*((1-m)*sample(u,w+1)+m*sample(u+1,w+1))
}
export function terrainTintBytes(){
 const size=terrainSize,data=new Uint8Array(size*size*4)
 for(let i=0;i<size*size;i++){
  // Spend most of the same 256-square texture on the walkable lawn.
  // The fragment shader uses the inverse of this radial projection.
  const u=(i%size+.5)/size-.5,w=(Math.floor(i/size)+.5)/size-.5
  const r=Math.min(.51,Math.sqrt(u*u+w*w)),scale=58/(1-1.70*r)
  const x=u*scale,z=w*scale,d=r*scale
  const c=fieldNoise(x*.18+1.6,z*.18-3.1),h=fieldNoise(x*.028-1.42,z*.028+.52)
  const a=fieldNoise(x*.051+c*.24,z*.063+h*.23),b=fieldNoise(x*.106+h*.37,z*.106-c*.28)
  const patch=fieldNoise(.64*x+.33*z,.57*z-.27*x)
  const nap=fieldNoise(.55*x+.192*z+c*.23,.093*z-.039*x)
  const meadow=MathUtils.smoothstep(d+3.7*c+3.1*b,10,23)
  const slope=MathUtils.smoothstep(a+.15*h,-.13,.37)
  const dry=meadow*(.25+.71*slope)+(1-meadow)*(-.43+.31*patch)
  const blades=meadow*(.52*a+.31*c+.17*b)+(1-meadow)*(.52*nap+.48*patch)
  data.set([128+71*dry+27*a+18*b+11*c,128+68*h+33*c+22*b,
   128+61*b+57*c,128+121*blades],i*4)
 }
 return data
}
