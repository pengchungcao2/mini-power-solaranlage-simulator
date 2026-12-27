// Both the rendered game and the non-rendering campaign must go through the real meter UI.
const assert=require('node:assert/strict')
module.exports=function verifyKit(rows){
 const key=(r,k)=>r.keys.split(' ').includes(k)
 // A pointer click can also open a price breakdown. Require the actual meter
 // state transition on the following tick rather than counting clicks.
 const swaps=rows.filter((r,i)=>i+1<rows.length && r.meterLan!==rows[i+1].meterLan)
 assert.deepEqual(swaps.map(r=>[r.stage,r.meterLan]),[[0,0],[1,1]],'edit the meter in the plan and the quote')
 assert.ok(swaps.every(r=>key(r,'Z')||key(r,'LeftMouseButton')),'switch via keyboard or meter control')
 const pay=rows.findIndex((r,i)=>r.stage===1&&rows[i+1]?.stage===2&&(key(r,'Enter')||key(r,'LeftMouseButton')))
 assert.ok(pay>0 && rows[pay].meterLan===0 && swaps[1].frame<rows[pay].frame)
 const paid=rows.slice(pay+1)
 assert.ok(paid.every(r=>r.meterLan===0),'keep selected meter after payment')
 const setup=paid.filter(r=>r.step===18)
 assert.ok(setup.every(r=>r.stage===4&&r.box===4))
 const changed=setup.filter((r,i)=>i===0||r.smartPage!==setup[i-1].smartPage)
 assert.deepEqual(changed.map(r=>r.smartPage),[0,1,2,3,4],'all four meter tasks, in order')
 for(let j=0;j<4;j++){
  const n=setup.indexOf(changed[j+1])
  assert.ok(key(setup[n-1],j===3?'One':'E')||key(setup[n-1],'LeftMouseButton'))
 }
 assert.ok(paid.filter(r=>r.step>=19).every(r=>r.smartPage===4),'reading accepted before the system goes live')
 console.log('PASS meter in plan, quote, 4 actions and monitor',changed.map(r=>r.frame).join(' / '))
}
