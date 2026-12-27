// World-space mesh checks for the installed garden (Node, no renderer).
// Keep the two-sided edge/triangle predicate from the original yard audit.
// A block box only prunes candidates. Crossing the box is never a hit.
import assert from 'node:assert/strict'
import {Box3, Matrix4, Ray, Triangle, Vector3} from 'three'

export function solid(root, jacketFaces=0) {
  const box=new Box3(), blocks=[], matrix=new Matrix4()
  root.updateWorldMatrix(true,true)
  root.traverseVisible(mesh=>{
    if (!mesh.isMesh || mesh.isLine2 || mesh.geometry.type==='PlaneGeometry') return
    const {index,attributes:{position}}=mesh.geometry
    const count=index?.count ?? position.count
    const morph=mesh.morphTargetInfluences?.some(Boolean)
    for (let k=0;k<(mesh.isInstancedMesh ? mesh.count : 1);k++) {
      if (mesh.isInstancedMesh) {
        mesh.getMatrixAt(k,matrix)
        matrix.premultiply(mesh.matrixWorld)
      } else matrix.copy(mesh.matrixWorld)
      const vertices=Array.from({length:position.count},(_,i)=>{
        const v=new Vector3()
        return (morph ? mesh.getVertexPosition(i,v) : v.fromBufferAttribute(position,i)).applyMatrix4(matrix)
      })
      const at=i=>vertices[index ? index.getX(i) : i]
      for (let start=0;start<count;start+=96) {
        const end=Math.min(start+96,count), bounds=new Box3()
        for (let i=start;i<end;i++) bounds.expandByPoint(at(i))
        box.union(bounds)
        blocks.push({bounds,start,end,at,jacketFaces})
      }
    }
  })
  assert.ok(!box.isEmpty() && [...box.min,...box.max].every(Number.isFinite),'Missing or invalid world geometry')
  return {box,blocks}
}

// Materialize triangles only in blocks close to a candidate. The same
// support or cable can be checked against dozens of different neighbours.
function faces(block) {
  if (block.faces) return block.faces
  const {start,end,at,jacketFaces}=block
  const faces=[]
  for (let i=start;i<end;i+=3) {
    const tri=new Triangle(at(i),at(i+1),at(i+2))
    faces.push({tri,box:new Box3().setFromPoints([tri.a,tri.b,tri.c]),jacket:i<jacketFaces*3})
  }
  block.faces=faces
  return faces
}

// With no visitor, stop on the first hit. A visitor can collect both a
// yard and a cabinet witness for a single pair. Copy the reused hit point.
export function contact(a,b,visit) {
  if (!a.box.intersectsBox(b.box)) return false
  const ray=new Ray(), hit=new Vector3()
  function edge(p,q,t,x,y) {
    ray.origin.copy(p)
    ray.direction.subVectors(q,p)
    return !!ray.intersectTriangle(t.a,t.b,t.c,false,hit) &&
      hit.distanceToSquared(p)<=ray.direction.lengthSq() && (!visit || visit(hit,x,y))
  }
  function cuts(p,t,x,y) {
    return edge(p.a,p.b,t,x,y) || edge(p.b,p.c,t,x,y) || edge(p.c,p.a,t,x,y)
  }
  for (const l of a.blocks) {
    if (!l.bounds.intersectsBox(b.box)) continue
    for (const r of b.blocks) {
      if (!l.bounds.intersectsBox(r.bounds)) continue
      for (const x of faces(l)) {
        if (!x.box.intersectsBox(r.bounds)) continue
        for (const y of faces(r)) {
          if (!x.box.intersectsBox(y.box)) continue
          if (cuts(x.tri,y.tri,x,y) || cuts(y.tri,x.tri,x,y)) return true
        }
      }
    }
  }
  return false
}
