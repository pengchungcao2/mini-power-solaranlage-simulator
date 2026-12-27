// Approved presentation values. The irradiance and electricity models do
// not import this module. Inputs here are ungraded scene values.
export const grade=Object.freeze({
 sun:.90,sky:1.10,fog:1.15,fogStart:1.30,ao:1.05,hardware:1.10,saturation:106
})

// The lab has linear fog with a start and end. The main scene's exponential
// fog has a density only. Never reinterpret its far clipping plane as fog.
export function gradeLinearFog(fog){
 const span=fog.far-fog.near
 fog.near*=grade.fogStart
 fog.far=fog.near+span/grade.fog
}

// Mark only materials created for equipment. Shared house paints and windows
// must not inherit the device finish when equipment is cloned or swapped.
const rawFinish=new WeakMap()
export function hardwareFinish(material){
 if(material.isMeshStandardMaterial&&material.roughness>0&&!rawFinish.has(material)){
  rawFinish.set(material,material.roughness)
  material.roughness=Math.min(1,Math.max(.02,material.roughness*grade.hardware))
 }
 return material
}
export const originalFinish=material=>rawFinish.get(material)

export function toneFilter(saturation=grade.saturation,contrast=100){
 return [contrast===100?'':'contrast('+contrast+'%)',saturation===100?'':'saturate('+saturation+'%)'].filter(Boolean).join(' ')||'none'
}
export function gradeCanvas(canvas,enabled=true){
 canvas.style.filter=enabled?'var(--scene-tone, '+toneFilter()+')':'none'
}

// Canvas encoding omits CSS filters. Apply the same grade once, after all
// high-quality reflection and contact passes, without touching the 3D buffer.
export function saveFrame(canvas,resolve){
 const filter=getComputedStyle(canvas).filter
 if(filter&&filter!=='none'){
  const output=document.createElement('canvas')
  output.width=canvas.width;output.height=canvas.height
  const ctx=output.getContext('2d')
  if(ctx&&'filter' in ctx){
   ctx.filter=filter;ctx.drawImage(canvas,0,0)
   output.toBlob(resolve,'image/png')
   return
  }
 }
 canvas.toBlob(resolve,'image/png')
}
