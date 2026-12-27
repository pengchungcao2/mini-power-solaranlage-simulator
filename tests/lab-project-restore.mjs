import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {defaultLab,fromGame,loadItem,normalize,version} from '../src/lab-project.js'
import {copyThree,projectFor,removeLoad} from '../src/lab-variation.js'

const restore=p=>normalize(JSON.parse(JSON.stringify(p)),catalog)
test('playback speeds survive a lab project round trip',()=>{
 for(const tempo of [600,3600,10800,36000,108000]){
  const raw=defaultLab(catalog)
  raw.cursor={day:12,step:55,tempo}
  assert.deepEqual(restore(raw).cursor,raw.cursor)
 }
})
const view=(p,i)=>projectFor(p,p.rigs[i])
const load=(index,w)=>({index,type:'tv',w})

test('filtering invalid home rows preserves the exact appliance for overrides and backup',()=>{
 const raw=defaultLab(catalog)
 raw.home=[null,{...loadItem('tv'),w:100},{...loadItem('tv'),w:700},
  {type:'sofa'},{type:['tv']},{type:'unknown'},loadItem('fridge')]
 raw.backup.loads=[0,1,1,3,4,5,6,'2',-1,70]
 raw.rigs[1].study={home:[load(1,44),load(0,55),load(4,66),load(6,123)]}
 raw.rigs[2].study={home:[load(2,88),{index:6,type:'fridge',mode:'off'}]}
 const before=structuredClone(raw)
 const p=normalize(raw,catalog)
 assert.deepEqual(raw,before)
 assert.deepEqual(p.backup.loads,[0,2])
 assert.deepEqual(p.rigs[1].study.home,[load(0,44)])
 assert.deepEqual([0,1,2].map(i=>view(p,i).home.map(a=>a.w)),[[100,700,65],[44,700,65],[100,88,65]])
 assert.equal(view(p,2).home[2].on,false)
 assert.deepEqual(restore(p),p)
 for(const i of [undefined,NaN,null,'0',.5,-1,3])removeLoad(p,i)
 assert.deepEqual(restore(before),p)
 removeLoad(p,0)
 assert.deepEqual(p.backup.loads,[1])
 assert.equal(p.rigs[1].study,undefined)
 assert.deepEqual(p.rigs[2].study.home,[load(0,88),{index:1,type:'fridge',mode:'off'}])
 assert.deepEqual(restore(p),p)
})

test('only valid fields survive repeated sparse edits, even past duplicate rows',()=>{
 const p=defaultLab(catalog)
 p.rigs[1].study={rate:999,weather:'clear',profile:'import',readings:[1],rigs:[],backup:{loads:[]},
  shadow:18,tilt:91,shift:7.8,panels:[
   ...Array(48).fill({index:0,wp:460}),{index:1,angle:24},{index:0,wp:430,shade:.1},
   {index:0,wp:-5,shade:.7,model:'foreign',surface:{yaw:20}},null,{index:2,wp:200}],
  home:[load(1,211),{index:1,type:'tv',mode:'on'},load(1,-1),{index:1,type:'fridge',mode:'off'}]}
 const q=restore(p)
 assert.deepEqual(q.rigs[1].study,{shadow:18,shift:8,panels:[{index:0,wp:430,shade:.7},{index:1,angle:24}],
  home:[{...load(1,211),mode:'on'}]})
 assert.deepEqual(restore(q),q)
 for(const source of [p,q]){
  const b=view(source,1)
  assert.equal(b.rate,p.rate)
  assert.equal(b.weather,p.weather)
  assert.equal(b.profile,p.profile)
  assert.equal(b.readings,undefined)
  assert.deepEqual(b.backup,p.backup)
  assert.equal(b.rigs.length,3)
  assert.equal(b.panels[0].surface,undefined)
  assert.equal(b.panels[0].model,'')
  assert.equal(b.home[1].manual,true)
  assert.equal(b.home[1].w,211)
 }
})

test('a legacy two-unit kit cannot switch its unit count on the second restore',()=>{
 const p=defaultLab(catalog),kit='54203626455387'
 for(const capacity of [-5,'0',null,undefined,4]){
  p.rigs[1]={...p.rigs[1],bat:'streamac5000',kit,capacity}
  const q=restore(p)
  assert.equal(q.rigs[1].group,capacity===4?undefined:kit)
  assert.deepEqual(restore(q),q)
 }
})

test('isolated A/B/C snapshots retain D and undo restores every original slot',()=>{
 const raw=defaultLab(catalog)
 raw.rigs.push({...raw.rigs[2],price:209})
 raw.rigs[0].study={home:[load(1,277)],panels:[{index:0,wp:485}]}
 raw.rigs[2].study={night:150}
 raw.rigs[3].study={home:[load(1,39)]}
 raw.readings=Array(35040).fill(42)
 const original=restore(raw),p=structuredClone(original)
 const history=structuredClone(p.rigs)
 p.rigs=copyThree(history)
 p.rigs[1].study.home[0].w=33
 p.rigs[2].study.panels[0].wp=400
 assert.deepEqual([0,1,2,3].map(i=>[view(p,i).home[1].w,view(p,i).panels[0].wp]),[[277,485],[33,485],[277,400],[39,500]])
 assert.deepEqual(p.rigs[3],history[3])
 const snapshot=view(p,1),beforeD=view(p,3)
 snapshot.home[0].w=88
 snapshot.panels[1].wp=200
 snapshot.rigs[3].study.home[0].w=400
 snapshot.backup.loads.length=0
 snapshot.readings[0]=0
 assert.deepEqual(view(p,3),beforeD)
 assert.equal(p.rigs[3].study.home[0].w,39)
 p.home[1].on=false
 p.rate=.44
 for(const i of [0,1,2,3]){
  assert.equal(view(p,i).home[1].on,false)
  assert.equal(view(p,i).rate,.44)
 }
 p.rigs=history
 assert.deepEqual(history,original.rigs)
 assert.deepEqual(restore(p),{...original,rate:.44,home:p.home})
 const unchanged=view(p,1)
 unchanged.home[1].w=888
 assert.equal(p.home[1].w,original.home[1].w)
})

test('legacy UE surface angles and incomplete Web saves restore without altering the game',()=>{
 const raw={version,origin:'UE5',dev:'hit12b',site:'pitch',tilt:33,azimuth:-10,
  panels:[{model:'joly',wp:500,angle:7,surface:{x:1,y:3,z:-2,w:1,h:2,yaw:7}}],
  objects:[{x:0,y:0,z:0,w:'4',h:3,d:4},{x:0,y:0,z:1,w:2,h:4,d:2,tree:true}]}
 const p=restore(raw)
 assert.deepEqual([p.rigs[0].inv,p.rigs[0].bat,p.rigs[0].capacity],['hit12lg3s','custom',10])
 assert.equal(p.scenery.length,1)
 p.rigs[1].study={tilt:66,panels:[{index:0,angle:-25}]}
 const b=view(p,1)
 assert.equal(b.panels[0].surface.yaw,-25)
 assert.equal(b.spatialBase.tilt,33)
 assert.equal(b.spatialBase.panels[0].surface.yaw,7)
 assert.equal(JSON.stringify(b).includes('spatialBase'),false)
 b.panels[0].surface.yaw=90
 b.spatialBase.panels[0].surface.yaw=60
 assert.equal(view(p,0).panels[0].surface.yaw,7)
 assert.deepEqual(restore(p),p)
 const game={dev:'hms',operation:{active:{},home:[null,{type:'unknown'},{type:'tv',id:2,program:true}]},
  receipt:{cuts:[2,null],items:[null,{meter:true,label:'Gen 2'}]}}
 const old=structuredClone(game)
 const web=fromGame(game,{panels:[{wp:500,model:'joly'}]},catalog)
 assert.deepEqual(game,old)
 // The historical line remains on the receipt. A standalone microinverter
 // has no active smart meter to transfer to the live system.
 assert.equal(game.receipt.items[1].label,'Gen 2')
 assert.deepEqual([web.home.length,web.home[0].on,web.meter,web.metres,web.panels[0].model],[1,true,'',10,'joly'])
 assert.deepEqual(restore(web),web)
 assert.throws(()=>normalize({...p,panels:Array(1)},catalog))
 assert.throws(()=>normalize({...p,rigs:Array(1)},catalog))
})
