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

export function arrayShortcut(g){
 if(!canFinishArray(g))return ''
 const count=g.built.filter(panel=>!panel).length
 const action=count===1?'Letztes Modul montieren':count+' übrige Module montieren'
 return '<button type="button" class="bt finish-array" data-do="finishArray" aria-keyshortcuts="X" aria-label="'+
  action+'" title="'+action+' (X)"><kbd>X</kbd>Rest montieren</button>'
}
