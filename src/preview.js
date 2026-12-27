import {makeWorld} from './world.js'
import {defaultPlan} from './rules.js'
import {ensure} from './layout.js'
const w=makeWorld(document.getElementById('world'))
w.ready.then(()=>{
 window.at=(s='pitch',mode='home',point=null)=>{
  const plan=defaultPlan(s),list=ensure(plan),pick=0
  const built=list.map((a,i)=>mode==='summary'||mode==='wire'||mode==='route'||(mode==='fix'&&s==='pitch'&&i===1)?{model:a.model,shade:0}:null)
  const g={phase:mode,plan,edit:0,snap:true,pick,pickModel:plan.model,built,railReady:[],fixed:[],anchors:[],bolt:point,step:5,
    cables:Array(plan.count).fill(null),dev:'solix',loc:3,custom:{x:1.55,z:1.7},activeCable:mode==='route'?0:null,pendingPort:1,routeBends:[],routeX:1.5,dx:.04,dy:.07}
  w.setPhase(g,mode==='home'?'home':'play',true)
 }
 window.at();document.getElementById('loading').remove()
 function run(){w.draw(.016);requestAnimationFrame(run)}run()
})
