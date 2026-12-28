import test from 'node:test'
import assert from 'node:assert/strict'
import {diagramPanels} from '../web-trial-20261225/plan-frames.js'

test('Camera changes reuse the panel transforms, edits and new mounting surfaces invalidate them',()=>{
 const rail={},plan={id:'pitch',model:'joly',width:8,depth:5,tilt:30,count:8,
  layout:Array.from({length:8},(_,i)=>({u:i,v:0,model:'joly'}))}
 let calls=0
 function slot(i,model,extra,displayed,frameOnly){
  calls++
  assert.equal(frameOnly,true)
  assert.equal(displayed.count,displayed.layout.length)
  const {u,v,yaw,site}=displayed.layout[i]
  return {w:1,h:2,at:()=>[u,v,yaw,site,model]}
 }
 const panels=(extra)=>diagramPanels(rail,plan,slot,extra)
 const original=panels()
 for(let i=0;i<60;i++)assert.equal(panels(),original)
 assert.equal(calls,plan.count)
 for(const change of [{u:2.5},{v:.6},{yaw:90},{site:'garden'},{model:'ulica'}]){
  const before=panels()
  Object.assign(plan.layout[1],change)
  assert.notDeepEqual(panels()[1].at(),before[1].at())
 }
 const draft=[{site:'garden',u:1,v:2,model:'aiko'}]
 const preview=panels(draft)
 assert.equal(preview.length,9)
 assert.equal(panels(draft),preview)
 assert.equal(plan.layout.length,8)
 draft[0].u=3
 assert.equal(panels(draft)[8].at()[0],3)
 assert.equal(panels().length,8)
 const old=panels()
 plan.tilt+=5
 assert.notEqual(panels(),old)
 assert.notEqual(diagramPanels({},plan,slot),panels())
})
