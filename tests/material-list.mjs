import {test} from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan} from '../src/rules.js'
import {fitQuantity,ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {retrofitAction,currentUpgradeQuote} from '../src/retrofit-ui.js'
import {tigoAction} from '../src/tigo-ui.js'
import {meterFor} from '../src/smart-meter.js'
import {homeQuote,supplierLinks,materialActions,materialList,productLinks,quoteActions,installedActions} from '../src/material-list.js'

function fixture(dev='hms',cables=[2,1]){
 const plan={...defaultPlan('garden'),count:cables.length,budget:15000}
 fitQuantity(plan);ensure(plan)
 const offer=quote(plan,dev,{complete:true,net:6,pv:cables.length*3,dc:cables.map(()=>3)})
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 const g={phase:'operation',plan,receipt,dev,ac:true,checked:true,tracks:[],bends:[],loc:1,
  built:plan.layout.map(x=>({model:x.model,shade:0})),cables,operation:{stored:0},
  playerName:'PRIVATE-SLOT',email:'private@example.test'}
 retrofitAction(g,'retrofit:open')
 return g
}
function read(g,q){
 const before=structuredClone(g),pdf=Buffer.from(materialList(g,q)).toString('ascii')
 assert.deepEqual(g,before)
 assert.ok(pdf.startsWith('%PDF-1.4'))
 const offset=Number(pdf.match(/startxref\n(\d+)\n%%EOF/)[1])
 assert.equal(pdf.indexOf('xref\n'),offset)
 const refs=pdf.slice(offset).matchAll(/^(\d+) 00000 n /gm)
 let i=0
 for(const [,n] of refs)assert.ok(pdf.startsWith(++i+' 0 obj',Number(n)))
 assert.ok(i>=7)
 const comments=[...pdf.matchAll(/^%MPQUOTE1:([a-zA-Z0-9+/=]+)$/gm)]
 assert.equal(comments.length,1)
 const message=Buffer.from(comments[0][1],'base64').toString('utf8')
 assert.ok(message.length>40&&message.length<=12000)
 assert.doesNotMatch(pdf+message,/PRIVATE-SLOT|private@example.test|undefined|NaN|�/)
 assert.match(message,/Spielpreise/)
 const amount=((q||g.offer).cents/100).toLocaleString('de-DE',{minimumFractionDigits:2})
 assert.ok(message.includes('Aktuelle Auswahl · Spielpreis · '+amount+' €'))
 return message
}

test('Outbound links are static, with no price, email body or referring page',()=>{
 assert.deepEqual([...homeQuote.matchAll(/href="([^"]+)"/g)].map(m=>m[1]),
  ['https://miniminipower.com/pages/angebotsanfrage#solarwerk'])
 assert.deepEqual([...supplierLinks.matchAll(/href="([^"]+)"/g)].map(m=>m[1]),
  ['https://miniminipower.com/','https://miniminipower.com/pages/angebotsanfrage#solarwerk'])
 assert.deepEqual([...materialActions.matchAll(/href="([^"]+)"/g)].map(m=>m[1]),
  ['https://miniminipower.com/pages/angebotsanfrage#solarwerk','mailto:info@miniminipower.com'])
 assert.equal((supplierLinks+materialActions).match(/rel="noopener noreferrer" referrerpolicy="no-referrer"/g).length,3)
 assert.match(materialActions,/selbst anhängen/)
})
test('Pre-purchase PDF includes all invoice lines, with no automatic checkout',()=>{
 const g=fixture('solix')
 g.phase='order';g.offer=g.receipt;g.offer.checked=false;delete g.receipt
 const message=read(g)
 for(const x of g.offer.items)assert.ok(message.includes(x.label))
 assert.match(message,/Erstausstattung/)
 assert.match(message,/Stäubli/)
 assert.doesNotMatch(message,/Bisherige Käufe/)
 g.offer.cents++
 assert.throws(()=>materialList(g),/Materialsumme/)
})
for(const [kind,dev,actions] of [
 ['swap','hms',['offer:swap-solix','meter:pro']],
 ['ac','hms',['offer:sf2400ac','meter:d0']],
 ['pack','solix',['offer:pack-bp2700','packs:bp2700:2']],
 ['parallel','solix4',['offer:parallel-solix']],
 ['panel','solix4',['qty:3','plan','site:pitch','estimate']],
 ['tigo','hit10',[]]
])test('Reviewed '+kind+' lists only its own total before previous purchases',()=>{
 const g=fixture(dev,kind==='tigo'?[1,1,1,1,1,1]:[2,1])
 for(const action of actions)retrofitAction(g,'retrofit:'+action)
 if(kind==='tigo'){
  retrofitAction(g,'retrofit:close')
  g.operation.view='modules'
  for(const action of ['pick-2','pick-4','review'])tigoAction(g,'tigo:'+action)
 }
 const q=currentUpgradeQuote(g)
 assert.equal(q?.kind,kind)
 const message=read(g,q)
 const [current,previous]=message.split('Bisherige Käufe · Erstausstattung')
 assert.match(current,/Aktuelle Auswahl · Erweiterung/)
 assert.match(previous,/Bereits im Spiel verrechnet/)
 if(q.meterId)assert.ok(current.includes(meterFor(q.acStorage||q.dev,q.meterId,q.hub)))
 if(kind==='swap')assert.match(current,/Rücknahme/)
 if(kind==='tigo')assert.match(current,/2 × Tigo/)
 if(kind==='pack')assert.match(current,/2 × /)
 if(kind==='panel')assert.match(current,/3 × Jolywood/)
})

test('A commissioned system exports its purchase history without suggesting an outstanding order',()=>{
 const g=fixture('solix')
 assert.match(installedActions(g),/data-do="installedList"/)
 assert.match(installedActions({...g,phase:'summary'}),/angebotsanfrage#solarwerk/)
 const live=installedActions({...g,phase:'operation'})
 assert.doesNotMatch(live,/href=/)
 assert.match(live,/data-do="installedList"/)
 assert.equal(installedActions({...g,trial:true}),'')
 assert.equal(installedActions({...g,receipt:null}),'')
 for(const action of ['offer:pack-bp2700','packs:bp2700:2'])retrofitAction(g,'retrofit:'+action)
 const q=currentUpgradeQuote(g)
 assert.equal(q.kind,'pack')
 g.retrofit={history:[q]}
 const before=structuredClone(g)
 const pdf=Buffer.from(materialList(g,null,true)).toString('ascii')
 const content=Buffer.from(pdf.match(/^%MPQUOTE1:([a-zA-Z0-9+/=]+)$/m)[1],'base64').toString('utf8')
 assert.deepEqual(g,before)
 assert.match(content,/Bestand · /)
 assert.match(content,/Bisherige Käufe · Erstausstattung/)
 assert.match(content,/Bisherige Käufe · Erweiterung 1/)
 assert.match(content,/2 × [^\n]*BP2700/)
 assert.doesNotMatch(content,/Aktuelle Auswahl|PRIVATE-SLOT|private@example.test/)
})
test('Website buttons pick the reviewed item only. Unknown models never become clickable URLs',()=>{
 const g=fixture('solix')
 const buttons=productLinks(g,{kind:'pack',pack:'bp2700'})
 assert.match(buttons,/bp2700/i)
 assert.doesNotMatch(buttons,/E2700 Pro/)
 assert.equal(productLinks(g,{kind:'tigo'}),'')
 assert.equal(productLinks(g,{kind:'swap',dev:'https://example.test/'}),'')
 assert.equal(productLinks(g,{kind:'pack',pack:'__proto__'}),'')
 assert.match(quoteActions(g,{kind:'tigo'}),/angebotsanfrage#solarwerk/)
 assert.match(productLinks({dev:'bdm600x'}),/bdm-600x/)
 const set=productLinks({dev:'huawei10map0b2'})
 assert.match(set,/SUN2000-10K-MAP0/)
 assert.match(set,/LUNA2000-14-S1/)
 assert.equal((set.match(/rel="noopener noreferrer" referrerpolicy="no-referrer"/g)||[]).length,2)
})
