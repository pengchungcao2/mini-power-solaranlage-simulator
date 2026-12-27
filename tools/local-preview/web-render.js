// Inline-only adapter. No simulation input or game state is exposed to presets.
import {grade,originalFinish,toneFilter} from '../../src/scene-grade.js'
export const weatherNames=['跟随游戏','晴天','阴天','雨','雪','雾']
export const groups=['光照与阴影','色调与材质','天气表现','镜头与手感','界面']
const slider=(key,label,value,min,max,step=.05,unit='')=>({key,label,value,min,max,step,unit})
const color=(key,label,value)=>({key,label,value,type:'color'})
export const fields=[
 [
  slider('exposure','曝光',1.21,.6,2,.01),
  slider('keyLight','日光强度',grade.sun,0,2,.05,' ×'),
  slider('fill','天空补光',grade.sky,.15,3,.05,' ×'),
  slider('environment','环境反射',grade.sky,0,2,.05,' ×'),
  slider('sky','天空亮度',1,.25,2,.05,' ×'),
  slider('shadow','阴影深度',1,0,1,.05),
  slider('bias','阴影法线偏移',0,-4,8,.5,' mm')
 ],[
  slider('warmth','色温偏暖',0,-40,40,1),
  slider('saturation','画面饱和度',grade.saturation,20,160,1,' %'),
  slider('contrast','画面对比度',100,75,135,1,' %'),
  slider('hardware','设备表面粗糙度',grade.hardware,.1,2,.05,' ×'),
  slider('roughness','全景粗糙度偏移',0,-.5,.5,.01),
  slider('metalness','金属度偏移',0,-.5,.5,.01),
  slider('normal','法线纹理强度',1,0,2,.05,' ×'),
  slider('occlusion','环境遮蔽贴图',grade.ao,0,2,.05,' ×')
 ],[
  slider('wxMode','视觉天气',0,0,5,1),
  slider('fall','雨雪密度',1,.1,1,.05),
  slider('snow','积雪厚度',.8,.05,1,.05),
  slider('fallSpeed','雨雪速度（0 定格）',1,0,2,.1,' ×'),
  slider('fog','远景雾浓度',grade.fog,0,4,.05,' ×'),
  slider('fogStart','实验室雾起始距离',grade.fogStart,0,3,.05,' ×')
 ],[
  slider('lens','镜头倍率',1,.75,1.4,.01,' ×'),
  slider('turnX','水平旋转灵敏度',1,.25,2.5,.05,' ×'),
  slider('turnY','垂直旋转灵敏度',1,.25,2.5,.05,' ×'),
  slider('wheel','滚轮与双指缩放',1,.25,2,.05,' ×'),
  slider('follow','镜头跟随速度',1,.4,2,.05,' ×')
 ],[
  color('accent','主按钮与标题','#00a9ed'),
  color('gold','金额与提示','#ffcf52'),
  slider('corners','按钮圆角偏移',0,-4,8,1,' px'),
  slider('uiText','按钮文字大小',100,90,115,1,' %')
 ]
].flatMap((list,group)=>list.map(f=>({...f,group})))
export const tune=Object.fromEntries(fields.map(f=>[f.key,f.value]))
export const presets=[
 {name:'自然暖阳',values:{warmth:13,exposure:1.28,fill:1.15,shadow:.85,saturation:108}},
 {name:'冷调细节',values:{warmth:-14,contrast:107,saturation:88,normal:1.3,roughness:-.07}},
 {name:'雨后庭院',values:{wxMode:3,fall:.65,fog:1.4,roughness:-.12}},
 {name:'冬日飘雪',values:{wxMode:4,fall:.85,snow:.85,fill:1.4,fallSpeed:.7}}
]
export let revision=0
let raf=0,refreshSky=false
export function apply(values){
 if(['wxMode','fall','snow'].some(k=>values[k]!==tune[k]))refreshSky=true
 Object.assign(tune,values)
 if(!raf)raf=requestAnimationFrame(()=>{
  raf=0;revision++
  const root=document.documentElement.style
  root.setProperty('--mp-blue',tune.accent)
  root.setProperty('--gold',tune.gold)
  root.setProperty('--scene-tone',toneFilter(tune.saturation,tune.contrast))
  root.setProperty('--private-text',String(tune.uiText/100))
  root.setProperty('--private-radius',tune.corners+'px')
  dispatchEvent(new CustomEvent('mp-private-redraw',{detail:refreshSky}))
  refreshSky=false
 })
}

const kinds=['auto','clear','cloudy','rain','snow','fog']
export function visualSky(view){
 if(!tune.wxMode)return view
 const kind=kinds[tune.wxMode]
 return {kind,fall:kind==='snow'||kind==='rain'?tune.fall:0,cover:kind==='snow'?tune.snow:0,mist:kind==='fog'?.85:0,event:true}
}
export const labWeather=mode=>tune.wxMode===0?mode:tune.wxMode===5?'cloudy':kinds[tune.wxMode]

// Apply temporary multipliers to the actual sky and material values for this
// frame. Restore them even if a WebGL frame fails or a shader does not compile.
export function renderPreview(renderer,scene,camera,lab=false){
 const undo=[]
 const change=(object,key,value)=>{
  if(object[key]===value)return
  undo.push([object,key,object[key]])
  object[key]=value
 }
 try{
  change(renderer,'toneMappingExposure',lab?1.1*(tune.exposure/1.21):tune.exposure)
  // The actual scene is already at the approved grade. Only apply the
  // ratio from that baseline so reset and A/B do not multiply it twice.
  change(scene,'environmentIntensity',scene.environmentIntensity*(tune.environment/grade.sky))
  change(scene,'backgroundIntensity',scene.backgroundIntensity*tune.sky)
  const fog=scene.fog
  if(fog?.isFogExp2)change(fog,'density',fog.density*(tune.fog/grade.fog))
  if(fog?.isFog&&(tune.fog!==grade.fog||tune.fogStart!==grade.fogStart||tune.wxMode===5)){
   const span=fog.far-fog.near
   change(fog,'near',fog.near*(tune.fogStart/grade.fogStart))
   change(fog,'far',fog.near+span/Math.max(.01,tune.fog/grade.fog*(tune.wxMode===5?4:1)))
  }
  if(lab&&scene.background?.isColor)for(const channel of ['r','g','b'])change(scene.background,channel,scene.background[channel]*tune.sky)
  for(const light of scene.children){
   if(light.isHemisphereLight||light.isDirectionalLight){
    const direct=light.isDirectionalLight&&(!lab||light===scene.children.find(x=>x.isDirectionalLight))
    change(light,'intensity',light.intensity*(direct?tune.keyLight/grade.sun:tune.fill/grade.sky))
    if(tune.warmth){
     change(light.color,'r',light.color.r*(1+tune.warmth*.01))
     change(light.color,'b',light.color.b*(1-tune.warmth*.01))
    }
    if(direct){
     change(light.shadow,'intensity',tune.shadow)
     change(light.shadow,'normalBias',light.shadow.normalBias+tune.bias*.001)
    }
   }
   const ambient=light.material?.uniforms?.ambient
   if(ambient&&typeof ambient.value==='number')change(ambient,'value',Math.min(1,ambient.value*tune.sky))
  }
  if(tune.roughness||tune.hardware!==grade.hardware||tune.metalness||tune.normal!==1||tune.occlusion!==grade.ao){
   const seen=new Set()
   const alter=m=>{
    if(!m?.isMeshStandardMaterial||seen.has(m))return
    seen.add(m)
    const raw=originalFinish(m)
    if(tune.roughness||raw!=null&&tune.hardware!==grade.hardware){
     const base=raw==null?m.roughness:raw*tune.hardware
     change(m,'roughness',Math.min(1,Math.max(.02,base+tune.roughness)))
    }
    if(tune.metalness)change(m,'metalness',Math.min(1,Math.max(0,m.metalness+tune.metalness)))
    if(m.normalMap&&tune.normal!==1)for(const axis of ['x','y'])change(m.normalScale,axis,m.normalScale[axis]*tune.normal)
    if(m.aoMap)change(m,'aoMapIntensity',m.aoMapIntensity*(tune.occlusion/grade.ao))
   }
   scene.traverseVisible(node=>{
    if(Array.isArray(node.material))node.material.forEach(alter)
    else alter(node.material)
   })
  }
  renderer.render(scene,camera)
 }finally{
  for(let i=undo.length-1;i>=0;i--){
   const [obj,k,old]=undo[i];obj[k]=old
  }
 }
}
