// Three keeps per-object GPU buffers alive through disposal listeners, even
// after WebGLRenderer.dispose(). Release them while their context is lost.
// The vertex and instance arrays remain available to the software renderer.
export function releaseBuffers(scene){
 const geometries=new Set()
 scene.traverse(object=>{
  if(object.isInstancedMesh)object.dispose()
  if(object.geometry?.isBufferGeometry)geometries.add(object.geometry)
 })
 for(const geometry of geometries)geometry.dispose()
}
