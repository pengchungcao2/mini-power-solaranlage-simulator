import test from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Box3,Raycaster,Vector3} from 'three'
import {maxCase,maxPitch,maxTerminals,maxFeet} from '../src/solarbank-max.js'
import {makeLabHardware} from '../src/lab-hardware.js'
import {solarbankMax} from '../src/solarbank-max-spec.js'
import {retrofitPack} from '../src/retrofit-parts.js'
import {sideOffset} from '../src/storage-terminals.js'
import {housing} from '../src/surfaces.js'
const hooks=registerHooks({load(url,ctx,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,ctx)
}})
const {equipment,unpackedEquipment}=await import('../src/equipment.js')
const {retrofitTower}=await import('../src/retrofit-hardware.js')
const {acCabinet}=await import('../src/retrofit-ac-scene.js')
hooks.deregister()

const near=(a,b)=>assert.ok(Math.abs(a-b)<.00001,a+' / '+b)
function hit(root,[x,y,z],sign){
 const ray=new Raycaster(new Vector3(x+sign*.09,y,z),new Vector3(-sign,0,0))
 const result=ray.intersectObject(root,true)[0]
 assert.ok(result)
 return result.point.x
}
function supports(root,front,layers){
 // Probe both facing surfaces at the centre and the four corners inside
 // the small fillet. The feet and runners are batched into the same mesh.
 const offsets=[[0,0],[-.019,-.014],[-.019,.014],[.019,-.014],[.019,.014]]
 for(let layer=1;layer<=layers;layer++){
  const y=layer*maxPitch
  for(const side of [-1,1])for(const inset of maxFeet.fromFront){
   for(const [dx,dz] of offsets)for(const dir of [-1,1]){
    const origin=new Vector3(side*maxFeet.side+dx,y-dir*.0002,front-inset+dz)
    const ray=new Raycaster(origin,new Vector3(0,dir,0),0,.0004)
    const face=ray.intersectObject(root,true).find(h=>h.face.normal.y*dir<-.99)
    assert.ok(face,JSON.stringify({layer,side,inset,dx,dz,dir}))
    near(face.point.y,y)
   }
  }
 }
}
for(const id of ['sbmax','sbmaxac'])test(id+' head contacts stay at their real mating faces through five BP7000',()=>{
 const dc=id==='sbmax'
 assert.deepEqual(maxCase[id],[.67,.356,dc?.35:.325])
 assert.equal(maxPitch,.275)
 for(let n=0;n<=5;n++){
  const model=makeLabHardware({b:{id},units:{[id]:1,bp7000:n}})
  try{
   const {battery}=model,{ports}=battery.userData,{ac,pv}=maxTerminals(id,n)
   const box=new Box3().setFromObject(battery)
   near(box.min.y,0)
   near(box.max.y,.356+.275*n)
   near(box.min.z,-maxCase[id][2]/2)
   supports(battery,maxCase[id][2]/2,n)
   // The glass buttons sit slightly proud of the front panel.
   assert.ok(box.max.z>=maxCase[id][2]/2&&box.max.z<maxCase[id][2]/2+.002)
   ports.ac.forEach((a,i)=>near(a,ac[i]))
   near(hit(battery,ac,1),ac[0])
   assert.equal(Object.keys(ports).filter(k=>/^pv\d+$/.test(k)).length,dc?3:0)
   assert.equal(pv.length,dc?3:0)
   if(!dc)assert.ok(hit(battery,[-.347,ac[1],ac[2]],-1)>-.34)
   for(const [i,pair] of pv.entries()){
    ports['pv'+i].forEach((a,j)=>near(a,pair[j]))
    const [dy,dz]=sideOffset(id)
    for(const k of [-1,1])near(hit(battery,[pair[0],pair[1]+k*dy,pair[2]+k*dz],-1),pair[0])
   }
  }finally{model.dispose()}
 }
})
test('unpacked and installed AE111 use the same three paired sockets and grid contact',()=>{
 assert.deepEqual(solarbankMax.size,maxCase.sbmax)
 const shape=housing(solarbankMax)
 assert.ok(shape.sidePorts&&!shape.pvRight)
 for(const make of [unpackedEquipment,equipment]){
  const body=make(null,solarbankMax)
  body.updateMatrixWorld(true)
  near(hit(body,shape.ac.toArray(),1),shape.ac.x)
  for(let i=0;i<3;i++){
   const p=shape.port(i),[dy,dz]=sideOffset('sbmax')
   for(const k of [-1,1])near(hit(body,[p.x,p.y+dy*k,p.z+dz*k],-1),p.x)
  }
 }
})

test('BP7000 ships with one raised contact that nests without changing installed pitch',()=>{
 const loose=retrofitPack('sbmax','bp7000',true),installed=retrofitPack('sbmax','bp7000')
 const looseBox=new Box3().setFromObject(loose),installedBox=new Box3().setFromObject(installed)
 near(installedBox.max.y,maxPitch)
 near(looseBox.max.y-installedBox.max.y,.026)
 near(loose.userData.size.height,maxPitch)
 assert.deepEqual(loose.userData.ports,{})
})

test('Installed DC and AC towers bear on the BP7000 runners through all five levels',()=>{
 for(const [id,body] of [['sbmax',retrofitTower('sbmax',5)],['sbmaxac',acCabinet('sbmaxac',5)]]){
  body.updateMatrixWorld(true)
  supports(body,maxCase[id][2]/2,5)
 }
})
