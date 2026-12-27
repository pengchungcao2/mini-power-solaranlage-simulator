import {test} from 'node:test'
import assert from 'node:assert/strict'
import {makeAtelierUI} from '../src/atelier-ui.js'
import {defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {nextLead,prepareBranch,routeLead,seatLead,resetIncompatibleInputs} from '../src/lead-installation.js'
import {gameSlots} from '../src/game-saves.js'

const button=(key,label)=>'<button data-do="'+key+'">'+label+'</button>'
function example(){
 const mppt=[3,1,4,2,3,1,4,2]
 const junctions=[4,3,2,1].map(port=>({port,panels:mppt.flatMap((p,i)=>p===port?i:[]),meters:10+port}))
 const state={mppt,junctions,dc:[1,2,3,4,1,2,3,4],pv:70,net:6,total:76,count:8,complete:true}
 const plan={...defaultPlan('pitch'),flow:1,width:12,depth:6,count:8}
 ensure(plan)
 const g={phase:'wirePlan',dev:'solix4',plan,planning:true,cables:[...mppt],assemblyVersion:3,built:Array(8).fill(null)}
 const w={atelier:{},proposal:{after:state,was:{count:0},plan:{cables:mppt},saved:null},loom:{lengths:()=>state}}
 return {g,state,w,ui:makeAtelierUI({w,B:button,go:button,H:(title,desc)=>title+' '+desc})}
}

test('Non-adjacent modules use the assigned input, one trunk per row and one focus control per group',()=>{
 const {g,state,ui,w}=example()
 g.lineFocus=5
 const html=ui.wiringCard(g)
 assert.equal(html.match(/data-mppt=/g).length,4)
 assert.match(html,/data-do="focusRun:1" aria-pressed="true"[^>]+M2 \+ M6/)
 assert.match(html,/MPPT 1<small>M2 \+ M6<\/small><\/span><\/span><span>4,00 m<\/span><b>11,00 m/)
 for(const {meters} of state.junctions)assert.equal(html.split(meters+',00 m</b>').length,2)
 assert.match(html,/76,00 m/)
 assert.match(html,/Y an den Modulen/)
 w.proposal.was={...state,total:78,net:8}
 w.proposal.saved=2
 g.priorView=true
 const old=ui.wiringCard(g)
 assert.match(old,/78,00 m/)
 assert.match(old,/2,00 m länger/)
 g.phase='wire';g.readyAC=true
 assert.match(ui.wiringCard(g),/Hauptweg/)
 delete state.junctions
 assert.doesNotMatch(ui.wiringCard(g),/Hauptweg|Y am Modul|bankIcon/)
 g.dev='hit20'
 assert.match(ui.wiringCard(g),/Strangplanung/)
})

test('A saved panel-side Y and its loose lead resume on the actual MPPT without filling gaps',()=>{
 const {g,state,ui}=example()
 const data=new Map(),slots=gameSlots('isolated',()=>({getItem:k=>data.get(k)??null,setItem:(k,v)=>data.set(k,v)}))
 const reload=(n,s)=>{
  assert.ok(slots.write('free',n,s,slots.read('free',n).raw))
  const {game}=slots.read('free',n)
  assert.equal(resetIncompatibleInputs(game),false)
  return game
 }
 g.phase='wire'
 let s=reload(9,g)
 s.plan.design={dev:s.dev,cables:[...s.cables]}
 s.cables.fill(null)
 s.assemblyDevice=true
 s.receipt={lengths:state,branchVersion:1,items:[{branch:2,qty:4}]}
 const show=()=>ui.branchCard(s,nextLead(s),'Y-Stecker 2→1 · Paar','')
 assert.match(show(),/Y an den Modulen/)
 assert.doesNotMatch(show(),/13,00 m/)
 assert.ok(prepareBranch(s,2))
 s=reload(10,s)
 assert.equal(show().split('13,00 m').length,2)
 assert.match(show(),/Zweige zusammen 2,00 m/)
 assert.ok(routeLead(s))
 s=reload(10,s)
 assert.match(show(),/data-do="spot:3"/)
 assert.ok(seatLead(s,3))
 assert.deepEqual(s.cables,[3,null,null,null,3,null,null,null])
 assert.deepEqual(nextLead(s).panels,[1,5])
 assert.deepEqual(slots.read('free',9).game.cables,state.mppt)
})
