// The plot editor works on a copy while the existing meter is paused.
// The live operation and its accumulated energy never have to be replaced.
import {assessment} from './rules.js'
import {footprint} from './layout.js'
import {firstConflict,heightRange,props,placementIssue} from './parcel.js'
import {surfaces} from './surfaces.js'
import {installedDevice,installedPose} from './retrofit-layout.js'
import {acSurvey} from './lab-spatial.js'
import {independentAC,acSite,sameACSite} from './retrofit-ac-layout.js'

export function beginScenery(g){
 const s=g.operation,p=g.plan
 if(g.phase!=='operation'||!s||s.phone||s.retrofitting||g.liveScenery||
    g.retrofit?.order||g.retrofitScreen||g.retrofitPlan)return false
 const d=installedDevice(g)
 const anchor=d&&g.loc!=null?installedPose(g,surfaces(p),d).anchor:null
 g.liveScenery={anchor,paused:s.paused,scenery:p.scenery??[],facade:p.facade,
  hadScenery:p.scenery!=null,enabled:p.liveScenery}
 const bay=independentAC(p.acStorage)&&acSurvey(g)?.(p.acStorage)
 if(bay)g.liveScenery.acAt=acSite(bay)
 s.paused=true
 p.scenery=g.liveScenery.scenery.map(c=>({...c}))
 p.liveScenery=true
 g.plotReturn='operation'
 g.objectIndex=firstConflict(p,footprint)?.i??Math.min(p.scenery.length-1,Math.max(0,g.objectIndex||0))
 g.plotHistory=[];g.plotView='street';g.orbitEdit=false
 return true
}

function validObject(c){
 const def=props[c?.kind]
 if(!def||![c.x,c.y,c.z,c.scale,c.yaw??0].every(Number.isFinite)||
    c.scale<(def.oldMin??def.range[0])||c.scale>def.range[1])return false
 if(c.kind==='zone')return ['roof','rearRoof','ground','wall','fence','rail'].includes(c.face)&&[c.w,c.d].every(n=>Number.isFinite(n)&&n>=.1)
 if(def.roof)return c.face==='roof'||c.face==='rearRoof'
 const range=heightRange(c)
 return c.face==='ground'&&c.y===0&&(c.height==null||c.height===range.value)
}

function rememberSurvey(g,previous){
 // A newly planted tree may change today's cable path. When an older
 // invoice is verified on load it must use the plot at purchase time.
 const r=g.retrofit
 if(!r?.history?.length)return
 const first=r.surveys?.at(-1)?.through??0
 if(!r.history.slice(first).some(o=>o.installedAt||o.kind==='panel'||o.kind==='swap'&&o.locationVersion===1))return
 ;(r.surveys??=[]).push({through:r.history.length,scenery:previous})
}

export function finishScenery(g,apply=true){
 const before=g.liveScenery,p=g.plan
 if(!before||g.phase!=='scenery'||g.plotReturn!=='operation'||!g.operation)return false
 if(apply){
  if(p.scenery.length>36||!p.scenery.every(validObject)||firstConflict(p,footprint))return false
  if(before.anchor&&placementIssue(p,before.anchor,installedDevice(g),footprint))return false
  if(independentAC(p.acStorage)){
   const bay=acSurvey(g)?.(p.acStorage)
   if(!bay||before.acAt&&!sameACSite(before.acAt,bay))return false
  }
  if(JSON.stringify(before.scenery)!==JSON.stringify(p.scenery))rememberSurvey(g,before.scenery)
  if(g.result&&g.miss){
   delete g.result.shadeLoss
   Object.assign(g.result,assessment(g))
  }
 }else{
  if(before.hadScenery)p.scenery=before.scenery
  else delete p.scenery
  if(before.facade==null)delete p.facade
  else p.facade=before.facade
  if(before.enabled==null)delete p.liveScenery
  else p.liveScenery=before.enabled
 }
 g.operation.paused=before.paused
 g.plotHistory=[];g.orbitEdit=false
 delete g.plotReturn
 delete g.liveScenery
 return true
}
