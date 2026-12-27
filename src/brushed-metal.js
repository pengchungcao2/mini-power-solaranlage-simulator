// Brushing follows the part in model space, including UV-less merged hardware.
// Fade fine variations outside close-ups so distant rails stay free of moiré.
export function brushedMetal(material){
 material.customProgramCacheKey=()=> 'brushed-alloy-v1'
 material.onBeforeCompile=shader=>{
  const varying='varying float vBrushRow;\n'
  shader.vertexShader=varying+shader.vertexShader.replace('#include <begin_vertex>',`
   #include <begin_vertex>
   vBrushRow=dot(position,vec3(3.2,316.,301.));
  `)
  shader.fragmentShader=varying+shader.fragmentShader.replace('#include <roughnessmap_fragment>',`
   #include <roughnessmap_fragment>
   vec2 rows=fract((floor(vBrushRow)+vec2(0.,1.))*.1031);
   rows*=rows+33.33;
   rows=fract(2.*rows*rows);
   float brushed=mix(rows.x,rows.y,smoothstep(0.,1.,fract(vBrushRow)));
   roughnessFactor+=.11*(brushed-.5)*(1.-smoothstep(.15,1.25,fwidth(vBrushRow)));
  `)
 }
 return material
}
