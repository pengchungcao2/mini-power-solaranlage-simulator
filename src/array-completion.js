import {ballast,pendingRoofHooks,preparation} from './construction.js'
import {hookIntro,hookSeconds,roofDescent} from './roof-hooks.js'
import {MathUtils} from 'three'

// The first complete mount is the tutorial, regardless of which slot
// was chosen. Only mechanical work is included in this shortcut.
const phases=new Set(['slot','model','rack','install','lift','align','fix','wallAnchor','brace','balconyBase'])
export function canFinishArray(g){
 return !!g&&!g.demo&&!g.trial&&!g.planning&&phases.has(g.phase)&&
  g.built?.length===g.plan?.count&&g.built.some(Boolean)&&g.built.some(panel=>!panel)
}

export function finishArray(g){
 if(!canFinishArray(g))return false
 const {plan,built}=g
 for(const [i,slot] of plan.layout.entries()){
  if(!built[i])built[i]={model:slot.model,shade:0}
 }
 if(plan.id==='pitch')g.railReady=Array(plan.count).fill(true)
 Object.assign(g,{pick:null,pickModel:null,prep:null,legacyBack:false,fixed:[],bolt:null,
  fitting:null,tool:null,dx:0,dy:0})
 delete g.hookStage
 return true
}

// Build the shot on a copy. Until the last panel lands, saving or leaving
// the page must keep the original parts and the current manual step.
export function arrayPreview(g){
 if(!canFinishArray(g))return null
 const preview={...g,built:g.built.slice()}
 finishArray(preview)
 const active=g.phase==='install'&&g.prep?preparation(g):null
 const pendingHooks=pendingRoofHooks(g,active)
 const pendingPanels=g.built.map((panel,i)=>{
  if(panel)return null
  const frame=g.plan.id==='pitch'?!g.railReady?.[i]:
   ballast(g.plan)&&!(g.pick===i&&['lift','align','fix'].includes(g.phase))
  return {frame,fixed:frame?active?.done[i]:undefined}
 })
 return {...preview,phase:'arrayShot',dev:null,loc:null,pendingHooks,pendingPanels}
}

export const arraySeconds=preview=>(preview.pendingHooks?hookIntro:0)+1

// Keep rail spans together. Stagger panels over the same second even for
// large arrays, after the last tile has closed and the camera has pulled out.
export function animateArray(arrivals,elapsed,hooks,reduced){
 const t=elapsed-(hooks?hookIntro:0)
 const rails=arrivals.some(f=>f.pending.frame)
 const first=rails?.38:0
 const {smoothstep}=MathUtils
 for(const [i,{normal,pending:{motion,frame,panel}}] of arrivals.entries()){
  motion?.pose(Math.min(1,elapsed/hookSeconds))
  if(frame){
   frame.visible=t>=(reduced?.35:0)
   roofDescent(frame.position,normal,reduced?0:.32*(1-smoothstep(t,0,.35)))
  }
  const delay=arrivals.length===1?0:.42*i/(arrivals.length-1)
  const start=first+(1-first)*delay,end=first+(1-first)*(delay+(arrivals.length===1?1:.58))
  panel.visible=t>=(reduced?end:start)
  panel.position.copy(normal).multiplyScalar(reduced?0:.48*(1-smoothstep(t,start,end)))
 }
}

export function arrayShortcut(g){
 if(!canFinishArray(g))return ''
 const count=g.built.filter(panel=>!panel).length
 const action=count===1?'Letztes Modul montieren':count+' übrige Module montieren'
 return '<button type="button" class="bt finish-array" data-do="finishArray" aria-keyshortcuts="X" aria-label="'+
  action+'" title="'+action+' (X)"><kbd>X</kbd>Rest montieren</button>'
}
