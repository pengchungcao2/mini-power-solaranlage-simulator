import test from 'node:test'
import assert from 'node:assert/strict'
import {Box3,Group,Matrix4,Vector3} from 'three'
import {looseMC4} from '../src/delivery-mc4.js'

test('MC4-Evo 2 field set has separate KST4, KBT4 and two loose silver contacts',()=>{
 const pair=new Group()
 looseMC4(pair,1,.28,.21)
 const [foam,housings,contacts]=pair.children
 const envelopes=mesh=>{
  const p=mesh.geometry.attributes.position,parts=[new Box3(),new Box3()]
  for(let i=0;i<p.count;i++){
   // Look along the insert, cancelling its display tilt.
   const point=new Vector3().fromBufferAttribute(p,i).multiplyScalar(1000)
   parts[Number(point.x>0)].expandByPoint(point.applyAxisAngle(new Vector3(1,0,0),.14))
  }
  return parts
 }
 const [plug,socket]=envelopes(housings),[pin,sleeve]=envelopes(contacts)
 const near=(a,b)=>assert.ok(Math.abs(a-b)<.01,a+' vs '+b)
 near(plug.max.z-plug.min.z,71.4)
 near(socket.max.z-socket.min.z,67.1)
 for(const b of [plug,socket])near(b.max.y-b.min.y,18.8)
 for(const b of [pin,plug,socket,sleeve])near(b.min.y,envelopes(foam)[0].max.y)
 assert.ok(pin.max.x<plug.min.x&&plug.max.x<socket.min.x&&socket.max.x<sleeve.min.x)
 assert.ok(pin.max.z>sleeve.max.z&&contacts.material.metalness>housings.material.metalness)
})

test('All 1–24 pairs fit a single layer for narrow, wide and single-row wire cartons',()=>{
 for(const [w,d] of [[.86/3,.318],[.86/3,.208],[.86/4,.208]]){
  for(let n=1;n<=24;n++){
   const tray=new Group()
   looseMC4(tray,n,w,d)
   assert.equal(tray.children.length,3)
   const bounds=new Box3().setFromObject(tray)
   assert.ok(bounds.min.x>=-w/2&&bounds.max.x<=w/2&&bounds.min.z>=-d/2&&bounds.max.z<=d/2)
   assert.ok(Math.abs(bounds.min.y)<.00001&&bounds.max.y<.034)
   const occupied=[]
   for(const mesh of tray.children)assert.equal(mesh.count,n)
   const base=tray.children[0]
   for(let j=0;j<n;j++){
    const matrix=new Matrix4()
    base.getMatrixAt(j,matrix)
    const cell=base.geometry.boundingBox.clone().applyMatrix4(matrix)
    assert.ok(occupied.every(other=>!cell.intersectsBox(other)))
    occupied.push(cell)
   }
  }
 }
})
