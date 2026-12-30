'use strict'
// From the repository root: node UE5/Tests/TreeClearance/check.cjs [results.json]
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),os=require('node:os')
const {placements,rng,bedParts}=require('./placements.cjs')
const fixtures=require('./fixtures.cjs')
const root=path.resolve(__dirname,'../../..')
const output=process.argv[2]?path.resolve(process.argv[2]):
  path.join(fs.mkdtempSync(path.join(os.tmpdir(),'solar-tree-clearance-')),'results.json')
const src=f=>fs.readFileSync(path.join(root,'UE5',f))
const meshes=JSON.parse(src('SourceArt/Models/tree.json')).meshes
const nature=src('Source/Solarwerk/SolarNature.inl').toString().replaceAll('\r\n','\n')
if(!nature.includes('LimeBed(-1490.')||!nature.includes('X=Lane-285.'))throw Error('Requires the placement rules of the second pass')
const gitHash=b=>crypto.createHash('sha1').update('blob '+b.length+'\0').update(b).digest('hex')
const inputs={tree:gitHash(Buffer.from(src('SourceArt/Models/tree.json').toString().replaceAll('\r\n','\n'))),nature:gitHash(Buffer.from(nature))}
console.log(inputs)
if(inputs.nature!=='c9480178037b4d31d4b579d6e2e8c149998a7eec'||inputs.tree!=='2ae69b7562befe7503d9a29ef44152db3e0b702d') console.warn('Input has changed. Check placement and fixture extraction manually.')
const round=x=>Math.round(x*100)/100
const gap=(a,b)=>Math.max(a[0]-b[3],a[1]-b[4],a[2]-b[5],b[0]-a[3],b[1]-a[4],b[2]-a[5])
const gap2=(a,b)=>Math.max(a[0]-b[3],a[1]-b[4],b[0]-a[3],b[1]-a[4])
const bounds=v=>v.reduce((a,p)=>{for(let i=0;i<3;i++){a[i]=Math.min(a[i],p[i]);a[i+3]=Math.max(a[i+3],p[i])}return a},[1e9,1e9,1e9,-1e9,-1e9,-1e9])
function triangleHit(a,b,c,box){
  for(let i=0;i<3;i++)if(Math.max(a[i],b[i],c[i])<box[i]||Math.min(a[i],b[i],c[i])>box[i+3])return false
  let poly=[a,b,c]
  for(let d=0;d<6;d++){
    const axis=d%3,s=d<3?1:-1
    let out=[],p=poly.at(-1),start=(p[axis]-box[d])*s
    for(let q of poly){
      const end=(q[axis]-box[d])*s
      if((start<0)!=(end<0))out.push(p.map((x,j)=>x+(q[j]-x)*start/(start-end)))
      if(end>=0)out.push(q)
      p=q;start=end
    }
    if(!out.length)return false
    poly=out
  }
  return poly
}
function layer(t,kind,part){
  let {x,y,h,id}=t
  const R=rng(id),p=R()*6.283185,c=Math.cos(p),s=Math.sin(p)
  let sy=R(kind===1?.94:.92,kind===1?1.06:1.08)*h/600,sx=R(kind===1?.94:.92,kind===1?1.06:1.08)*h/600
  const m=meshes.find(a=>a.id===(kind===1?106:108)+part)
  const v=m.vertices.map(([a,b,z])=>[x+a*sx*c-b*sy*s,y+a*sx*s+b*sy*c,z*h/600-1])
  return {v,tri:m.triangles,box:bounds(v)}
}
function intersect(m,b) {
  let {box,roof}=b,pts=m.v
  if(b.card){
    const {center,X,Y,Z,span,len}=b.card
    const project=p=>[X,Y,Z].map(a=>a.reduce((s,v,i)=>s+v*(p[i]-center[i]),0))
    box=[-span/2,-len/2,0,span/2,len/2,0]
    pts=m.v.map(project)
    if(gap(bounds(pts),box)>0)return
  }
  if(roof){
    const {x,y,z,side,rise,u,d,n0,n1,l}=roof,c=Math.hypot(1,rise)
    box=[-l,-d,n0,u*c+l,d,n1]
    pts=m.v.map(([a,b,h])=>[(u-side*(a-x)+(h-z)*rise)/c,b-y,(h-z-(u-side*(a-x))*rise)/c])
    if(gap(bounds(pts),box)>0)return
  }
  let count=0,point,limits=[1e9,1e9,1e9,-1e9,-1e9,-1e9]
  for(let i=0;i<m.tri.length;i++){
    const f=m.tri[i],p=triangleHit(pts[f[0]],pts[f[1]],pts[f[2]],box)
    if(p){
      point??=p[0];count++
      for(let q of p)for(let j=0;j<3;j++){
        limits[j]=Math.min(limits[j],q[j]);limits[j+3]=Math.max(limits[j+3],q[j])
      }
    }
  }
  if(count)return {count,witness:point.map(round),limits:limits.map(round),space:roof?'roofUVN':b.card?'hedgeXYZ':'worldXYZ'}
}
// Recorded local camera positions in cm, pitch, yaw and horizontal FOV in degrees.
// Single house from umwelt, paired house from Lindenallee-Doppelhaus (SolarDuplex).
const cameras=[
  ['01-menu',-865,401,1076.98,-19.881,-36.198,63],
  ['02-equipment',-1335,-920,1002.08,-20.657,17.530,72],
  ['04-score',-1513,-1187,747,-10.758,31.744,56],
  ['05-morning',-539.8,0,937.71,-26.783,0,72]
]
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const sub=(a,b)=>a.map((v,i)=>v-b[i])
const cross=([x,y,z],[u,v,w])=>[y*w-z*v,z*u-x*w,x*v-y*u]
const corners=b=>Array.from({length:8},(_,k)=>[0,1,2].map(j=>b[j+((k>>j)&1)*3]))
// All lines of sight to the target box, including off-screen points. No
// assumption about a centered projection, HUD masks or camera cropping.
function makeVolume(eye,box,shape=corners(box)){
  const p=[eye,...shape],planes=[]
  for(let i=0;i<p.length-2;i++)for(let j=i+1;j<p.length-1;j++)for(let k=j+1;k<p.length;k++){
    let n=cross(sub(p[j],p[i]),sub(p[k],p[i])),length=Math.hypot(...n)
    if(length<1e-8)continue
    n=n.map(v=>v/length)
    let d=-dot(n,p[i])
    const side=p.map(q=>dot(n,q)+d)
    if(Math.min(...side)<-1e-7){
      if(Math.max(...side)>1e-7)continue
      n=n.map(v=>-v);d=-d
    }
    if(!planes.some(h=>dot(n,h.n)>1-1e-10&&Math.abs(d-h.d)<1e-6))planes.push({n,d})
  }
  if(planes.length<4)throw Error('Degenerate sight volume')
  return {planes,box:bounds(p)}
}
function clipSight(m,volume){
  if(gap(m.box,volume.box)>0)return
  const c=corners(m.box)
  if(volume.planes.some(({n,d})=>c.every(p=>dot(p,n)+d< -1e-6)))return
  let count=0,points=[]
  for(const tri of m.tri){
    let poly=[m.v[tri[0]],m.v[tri[1]],m.v[tri[2]]]
    for(let {n,d} of volume.planes){
      let out=[],a=poly.at(-1),u=dot(a,n)+d+1e-6
      for(let b of poly){
        const v=dot(b,n)+d+1e-6
        if((u<0)!=(v<0))out.push(a.map((x,j)=>x+(b[j]-x)*u/(u-v)))
        if(v>=0)out.push(b)
        a=b;u=v
      }
      poly=out
      if(!poly.length)break
    }
    if(poly.length){count++;points.push(...poly)}
  }
  if(count)return {count,limits:bounds(points).map(round)}
}
// Exercise the volume clipper with a crossing triangle whose vertices are
// all outside the cone, and another triangle behind the camera.
{
  const volume=makeVolume([0,0,0],[10,-1,-1,12,1,1])
  const probe=x=>{
    const v=[[x,-2,-2],[x,2,-2],[x,0,3]]
    return clipSight({v,tri:[[0,1,2]],box:bounds(v)},volume)
  }
  if(probe(5)?.count!==1||probe(-5)||probe(15))throw Error('Sight volume self-test failed')
}
function sightTests(pair,kind){
  const tests=[]
  for(let frame of cameras){
    const [view,x,y,z,pitch,yaw,hfov]=frame,eye=[x,y,z+(pair&&view==='05-morning'?284:0)]
    // The menu calls dwelling(0). The single score and continuous presets
    // use photo::arrange's original homeStyle=-1 with the lower eaves.
    const eave=pair||view.startsWith('01')||view.startsWith('02')?614:330
    const add=(name,box,shape)=>tests.push({pair,kind,view,eye,pitch,yaw,hfov,name,box,
      volume:makeVolume(eye,box,shape),hits:[]})
    // The four panels span roughly x=209..379 and y=-231..231.
    add('array',[180,-245,eave+100,405,245,eave+270])
    for(let center of pair?[0,1224]:[0]){
      const suffix=center?'Twin':''
      add('wall'+suffix,[15,center-610,0,1265,center+610,eave-12])
      const shape=[center-630,center+630].flatMap(y=>
        [[0,y,eave-26],[1280,y,eave-26],[1280,y,eave+6],[640,y,eave+376],[0,y,eave+6]])
      add('gable'+suffix,bounds(shape),shape)
    }
  }
  return tests
}
const all=[],sight=[]
for(let pair of [false,true])for(let kind of [1,2]){
  const trees=placements(pair,kind)
  const views=sightTests(pair,kind)
  const cases=(pair?[0,1,2,3]:[0,1]).map(i=>{
    const custom=!!(i%2),garden=i>=2
    const name=[pair?'duplex':'single',garden?'garden':'tile',kind===1?'lime':'apple',custom?'05':'04'].join('_')
    return {name,pair,kind,custom,garden,trees,...fixtures(pair,custom,garden),hits:[],near:{}}
  })
  for(let t of trees){
    const parts=bedParts(t)
    for(let test of cases){
      for(let f of test.boxes){
        const key='bed/'+f.type
        for(let i=0;i<parts.length;i++){
          const a=parts[i],b=f.box,g=gap2(a,b)
          if(!test.near[key]||g<test.near[key].gap)test.near[key]={gap:round(g),tree:t.id,target:f.tag}
          if(gap(a,b)<-1e-6){
            const overlap=[0,1,2].map(j=>round(Math.min(a[j+3],b[j+3])-Math.max(a[j],b[j])))
            test.hits.push({key,seed:t.id,target:f.tag,mode:f.mode,part:i,overlap})
          }
        }
      }
    }
    for(let part of [0,1]){
      const m=layer(t,kind,part),cache=new Map()
      t[part?'crown':'wood']=m.box.map(round)
      for(let view of views){
        const hit=clipSight(m,view.volume)
        if(hit)view.hits.push({seed:t.id,part:part?'crown':'wood',...hit})
      }
      for(let test of cases)for(let f of test.boxes){
        const key=(part?'crown':'wood')+'/'+f.type,g=gap(m.box,f.box)
        if(!test.near[key]||g<test.near[key].gap)test.near[key]={gap:round(g),tree:t.id,target:f.tag}
        if(g>0)continue
        const hash=JSON.stringify(f)
        if(!cache.has(hash))cache.set(hash,intersect(m,f))
        const hit=cache.get(hash)
        if(hit)test.hits.push({key,seed:t.id,target:f.tag,mode:f.mode,box:f.box.map(round),...hit})
      }
    }
  }
  for(let {volume,...view} of views)sight.push(view)
  for(let test of cases){
    const {boxes,...report}=test
    all.push(report)
    const g={}
    for(let h of test.hits){const k=h.key+'#'+h.seed;g[k]=(g[k]||0)+(h.count||1)}
    console.log(test.name,trees.length,Object.entries(g).map(([k,v])=>k+':'+v).join(' '))
  }
}
fs.mkdirSync(path.dirname(output),{recursive:true})
fs.writeFileSync(output,JSON.stringify({inputs,all,sight},null,2))
console.log('Sight volumes:',sight.length,'with hits:',sight.filter(v=>v.hits.length).length)
console.log('Output:',output)
