// The interactive terminal plane is a separate installation accessory.
// Run with node --test tests/hoymiles-junction.mjs.
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {registerHooks} from 'node:module'
import {Raycaster,Vector3,Box3} from 'three'
import {device} from '../src/rules.js'

const hooks=registerHooks({load(url,c,next){
 if(/\.(css|jpg|webp|png|hdr)$/.test(url))return {shortCircuit:true,format:'module',source:"export default ''"}
 return next(url,c)
}})
const {equipment,unpackedEquipment}=await import('../src/equipment.js')
const {housing}=await import('../src/surfaces.js')
hooks.deregister()

const fixture='Installation · PV + AC'
const terminals=key=>[...Array.from({length:4},(_,j)=>key.port(j)),key.ac]
for(const id of ['hiX','hit10','hit12','hit15','hit20','hit10b','hit12b','hit15b','hit20b']){
 test(id+' connects the original targets to a separate harness',()=>{
  const d=device(id),shape=housing(d),group=equipment(null,d)
  const original=unpackedEquipment(null,device(id.replace(/b$/,'')))
  const rail=group.getObjectByName(fixture),body=group.children[0]
  assert(rail)
  assert(!original.getObjectByName(fixture))
  assert.deepEqual(body.userData.size,original.children[0].userData.size)
  group.updateMatrixWorld(true)
  const bounds=new Box3().setFromObject(rail)
  assert(bounds.min.y>=-shape.height/2-.00001,'harness enters the shelf')
  for(const p of terminals(shape)){
   const ray=new Raycaster(p.clone().add(new Vector3(0,0,.03)),new Vector3(0,0,-1))
   const hit=ray.intersectObject(group)[0]
   assert(hit&&hit.object.parent===rail&&hit.point.distanceTo(p)<.00001)
   const face=group.children.filter(c=>c!==rail)
   const cover=ray.intersectObjects(face)[0]
   assert(cover&&cover.point.z<=shape.front+.005,'plug grown out of the cover')
   // Between the detachable terminal and the housing there must be air.
   const probe=new Raycaster(new Vector3(p.x,p.y,shape.front+.006),new Vector3(0,0,1),0,.005)
   assert.equal(probe.intersectObject(rail).length,0)
  }
  // Check that the loose ends actually touch the manufacturer's sockets.
  const source=name=>new Vector3(...body.userData.ports[name]).add(body.position)
  const pv=source('pv'),anchors=[source('ac')]
  if(id==='hiX'){
   for(let j=0;j<4;j++)for(const p of [0,1])
    anchors.push(pv.clone().add(new Vector3(0,p*.022,j*.034+p*.008)))
  }else anchors.push(pv,pv.clone().add(new Vector3(0,0,-.061)))
  for(const target of anchors){
   const v=new Vector3()
   const connected=rail.children.some(mesh=>{
    const a=mesh.geometry.attributes.position
    for(let i=0;i<a.count;i++)if(v.fromBufferAttribute(a,i).distanceTo(target)<.008)return true
    return false
   })
   assert(connected,'no tail at '+target.toArray())
  }
 })
}
test('HiBattery AC keeps its wiring at the paired HMS',()=>{
 const kit=equipment(null,device('hiAC'))
 assert(!kit.getObjectByName(fixture))
 assert(kit.getObjectByName('HMS · MC4 + AC'))
})
