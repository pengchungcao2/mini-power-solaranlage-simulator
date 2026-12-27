import {test} from 'node:test'
import assert from 'node:assert/strict'
import {acStation,needsMeter,readyForAC,restoreAC,specialist,wiredForAC} from '../src/ac-connection.js'

const game=(dev='hms')=>({
 plan:{id:'garden',count:2},dev,loc:0,phase:'check',readyAC:true,
 gridApprovedFor:dev,ac:false,checked:false,built:[{},{}],cables:[1,2]
})

test('AC waits for installed modules, complete DC connections and handover of this device',()=>{
 assert.equal(readyForAC(game(),true),true)
 for(const bad of [
  {loc:null},{cables:[1,null]},{cables:[1,3]},{built:[null,{}]},{readyAC:false},
  {planning:true},{checked:true},{result:{}},{loosePort:1},
  {assemblyDevice:true,bench:{phase:5}},{dev:'eco'},{phase:'meter'},
  {gridApprovedFor:null}
 ])assert.equal(readyForAC({...game(),...bad},true),false,JSON.stringify(bad))
 assert.equal(wiredForAC(game('hmsmix')),false)
 assert.equal(wiredForAC({...game('hmsduo'),cables:[1,5]}),true)
 assert.equal(wiredForAC({...game('solix4'),receipt:{model:'solix4',rig:{ports:8}},cables:[1,8]}),true)
})

test('old handover saves must dock, new saves resume automatic testing',()=>{
 const g=game()
 delete g.gridApprovedFor
 g.ac=true
 restoreAC(g,true)
 assert.ok(!g.ac&&readyForAC(g,true))
 g.ac=true
 restoreAC(g,true)
 assert.ok(g.ac&&readyForAC(g,true))
 g.dev='eco'
 restoreAC(g,true)
 assert.ok(!g.ac&&!g.gridApprovedFor&&g.phase==='wire')
})

test('an unfinished required meter exercise is not skipped by restoring a save',()=>{
 const g={...game('solix4'),receipt:{items:[{meter:true}]},smartPage:3,ac:true}
 assert.ok(needsMeter(g,true)&&!readyForAC(g,true))
 assert.equal(needsMeter(g,false),false)
 restoreAC(g,true)
 assert.equal(g.phase,'meter')
 assert.equal(g.ac,false)
 assert.doesNotMatch(acStation(g),/Smart Meter geprüft/)
 g.smartPage=4
 restoreAC(g,true)
 assert.ok(readyForAC(g,true))
 assert.match(acStation(g),/Smart Meter geprüft/)
})

test('specialist grid connection uses the sealed handover symbol, not a domestic plug',()=>{
 for(const g of [game('hit10'),game('huawei15b'),game('hmsduo'),{...game(),plan:{id:'park'}},
  {...game('eco5'),receipt:{rig:{count:2}}}]){
  assert.ok(specialist(g))
  assert.match(acStation(g),/data-ac="professional"/)
  assert.doesNotMatch(acStation(g),/data-ac-pins|Steckdose/)
 }
 assert.match(acStation(game()),/data-ac-pins/)
 assert.doesNotMatch(acStation(game()),/data-do=/)
})
