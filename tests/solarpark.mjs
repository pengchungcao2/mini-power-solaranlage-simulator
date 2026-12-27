import test from 'node:test'
import assert from 'node:assert/strict'
import {BOOST,GOODS,PROJECTS,free,buy,parkPlan,parkUnlocked,ready,reward,advancePark,managePark,restorePark,parkWatts,parkPotential} from '../src/rules.js'
import {newFarm,operateFarm,farmCost,farmCapacity,maxGroups} from '../src/solar-park.js'
import {saveFile,readSaveFile} from '../src/game-transfer.js'
import {HOUSE_TYPES} from '../src/house-types.js'
import {ensure} from '../src/layout.js'
import {quote,pay} from '../src/purchase.js'
import {gameMode,gameSlots,playable,progressLabel} from '../src/game-saves.js'
import {simulate} from '../src/energy.js'
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8*Math.max(1,Math.abs(y)),x+' ≠ '+y)

function project(){
 const profile=free()
 profile.wallet=250
 assert.ok(buy(profile,'solarpark'))
 const plan=parkPlan(profile)
 ensure(plan)
 assert.equal(plan.count,4)
 assert.ok(ready(plan))
 const g={plan,assemblyVersion:3,phase:'layout',rows:1,built:Array(4).fill(null),cables:Array(4).fill(null)}
 return {profile,g}
}

function commission(profile,g){
 const dev='hms4',plan=g.plan
 const offer=quote(plan,dev,{complete:true,net:6,dc:[2,3,4,5]})
 assert.equal(offer.items.find(item=>item.sku==='55102').qty,4)
 offer.checked=true
 const receipt=pay({phase:'order',planning:true,plan,offer,dev})
 assert.ok(receipt?.cents>0)
 Object.assign(g,{phase:'check',dev,receipt,loc:0,ac:true,checked:true,miss:{safety:0,fix:0,wire:0},
  built:plan.layout.map(({model})=>({model,shade:0})),cables:[1,2,3,4]})
 g.result=reward(profile,g)
 assert.equal(g.result.score,100)
 g.phase='park'
}

test('only a dedicated purchase grants permanent access, independent of old storage and park data',()=>{
 assert.equal(HOUSE_TYPES.length,4)
 assert.equal(PROJECTS.length,6)
 assert.ok(!PROJECTS.some(x=>x.id==='park'))
 assert.deepEqual(GOODS.map(x=>x.id),[...BOOST.map(x=>x.id),'solarpark','labCollection','labHall'])
 const legacy={...free(),wallet:249,owned:['solix','solix4','eco','eco5','drive'],completed:7,
  park:{rows:8},records:{park:{score:98}},trophies:['Parkleitung','Sonnenfeld']}
 assert.equal(parkPlan(legacy),null)
 assert.equal(advancePark(legacy),false)
 assert.equal(buy(legacy,'solarpark'),false)
 assert.equal(legacy.wallet,249)
 legacy.wallet=550
 assert.ok(buy(legacy,'solarpark'))
 assert.equal(buy(legacy,'solarpark'),false)
 assert.equal(legacy.wallet,300)
 assert.equal(legacy.park.rows,8)
 assert.ok(parkUnlocked(JSON.parse(JSON.stringify(legacy))))
})

test('industrial operation uses the reference array without domestic AC clipping or repeat coin payouts',()=>{
 const {profile,g}=project()
 profile.completed=1
 assert.equal(advancePark(profile),false)
 commission(profile,g)
 assert.equal(profile.completed,1)
 assert.equal(profile.park.config.panels.length,4)
 assert.ok(profile.trophies.includes('Parkleitung'))
 const initial=profile.wallet,c=profile.park.config
 assert.equal(parkWatts(g),450)
 const domestic=simulate(c),reference=simulate({...c,watts:2000,kwh:0,demand:0})
 assert.ok(reference.year.pv>domestic.year.pv)
 for(let i=0;i<12;i++)near(parkPotential(c,i),reference.months[i].pv)
 assert.equal(g.farm.budget,1800000)
 assert.ok(managePark(profile,g,2,10))
 assert.ok(advancePark(profile,true))
 assert.ok(advancePark(profile,true))
 assert.equal(g.farm.groups,13)
 assert.equal(g.farm.budget,0)
 assert.equal(g.farm.month,0)
 assert.equal(managePark(profile,g,4),false)
 for(let i=0;i<24;i++)assert.ok(i%2?advancePark(profile):managePark(profile,g,1))
 assert.equal(g.farm.years,2)
 assert.equal(g.farm.month,0)
 near(g.farm.budget,g.farm.revenue)
 assert.equal(profile.wallet,initial)
 assert.equal(profile.trophies.filter(t=>t==='Sonnenfeld').length,1)
})

test('the park has its own planning and management saves without replacing residential slots',async()=>{
 const {profile,g}=project()
 const files=new Map([['test.slot.career.1','original'],['test.slot.free.1','original']])
 const slots=gameSlots('test',()=>({getItem:k=>files.get(k)??null,setItem:(k,v)=>files.set(k,v)}))
 assert.equal(gameMode(g),'park')
 assert.equal(playable(g,'career'),false)
 assert.equal(playable(g,'free'),false)
 assert.ok(slots.write('park',1,g,null))
 assert.deepEqual(slots.read('park',1).game,g)
 commission(profile,g)
 assert.ok(slots.write('park',2,g,null))
 const slot=slots.read('park',2)
 assert.match(progressLabel(slot.game),/Solarpark.*1 Feld.*Jahr 1.*Monat 1/)
 assert.ok(managePark(profile,g,5))
 assert.ok(managePark(profile,g,1))
 assert.ok(slots.write('park',3,g,null))
 const backup=saveFile('park',slots.read('park',3))
 const restored=(await readSaveFile(backup,'park')).game
 const initialWallet=profile.wallet
 assert.equal(restorePark(free(),restored),false)
 assert.ok(restorePark(profile,restored))
 assert.deepEqual(restored.farm,g.farm)
 assert.ok(managePark(profile,restored,1))
 assert.ok(restorePark(profile,slot.game))
 assert.deepEqual(slot.game.farm,newFarm())
 assert.equal(profile.wallet,initialWallet)
 for(const change of [{budget:-1},{groups:1.2},{month:12},{health:0},{stored:1e6},{groups:maxGroups+1}]){
  const bad={...g,farm:{...g.farm,...change}}
  assert.equal(playable(bad,'park'),false)
  assert.equal(restorePark(profile,bad),false)
 }
 assert.equal(files.get('test.slot.career.1'),'original')
 assert.equal(files.get('test.slot.free.1'),'original')
})

test('old rows, calendar and paid sales migrate once, without re-crediting old income',()=>{
 const {profile,g}=project()
 const old={rows:8,next:29,income:800,reduced:3440,last:{kwh:123,credit:10}}
 profile.park={...old}
 commission(profile,g)
 const coins=profile.wallet
 delete g.farm;profile.park={...old}
 assert.ok(restorePark(profile,g))
 assert.equal(g.farm.groups,8)
 assert.equal(g.farm.years,2)
 assert.equal(g.farm.month,5)
 near(g.farm.sold,10000)
 assert.equal(g.farm.revenue,800)
 assert.equal(g.farm.budget,1800000)
 assert.ok(managePark(profile,g,1))
 const updated=structuredClone(g.farm)
 delete g.farm
 assert.ok(restorePark(profile,g))
 assert.deepEqual(g.farm,updated)
 assert.equal(profile.wallet,coins)
})

test('monthly dispatch matches the native reference and accounts for storage conversion losses',()=>{
 const f=newFarm(),step=(action,potential,batch=1)=>{
  const before=structuredClone(f)
  assert.ok(operateFarm(f,action,potential,500,batch))
  near(f.budget,1800000+f.revenue-f.spent)
  if(action!==1)return assert.equal(f.month,before.month)
  const charged=(f.stored-before.stored+f.lastDischarge/.95)/.95
  const conversion=charged*.05+f.lastDischarge*(1/.95-1)
  near(f.lastPV+before.stored,f.lastSold+f.lastLoss+conversion+f.stored)
 }
 step(1,120.5)
 near(f.generated,18075)
 near(f.sold,17390.96052631579)
 near(f.revenue,2341.0393421052636)
 step(1,221.25)
 near(f.lastLoss,2251.690207766321)
 step(2,0);step(4,0,10);step(5,0)
 assert.equal(farmCapacity(f),4397)
 assert.equal(farmCost(f,3),1100)
 step(3,0)
 assert.equal(f.health,1)
 step(1,310)
 assert.equal(f.spent,1001100)
 near(f.stored,3133.8421052631584)
 near(f.sold,132721.2999293637)
 near(f.lastDischarge,37200)
 near(f.lastLoss,338.1355553906905)
 near(f.budget,816905.316494349)
 step(1,0)
 assert.equal(f.lastPV,0)
 near(f.lastDischarge,3133.8421052631584*.95)
 near(f.stored,0)
})
test('bounded inverter and export, profitable storage, guards and long-run rollover',()=>{
 const bare=newFarm({cabinets:0}),buffered=newFarm()
 for(const farm of [bare,buffered])assert.ok(operateFarm(farm,1,1e6,600))
 near(bare.lastPV,31*8*300)
 near(bare.lastSold,31*8*150)
 assert.ok(buffered.lastRevenue>bare.lastRevenue)
 assert.ok(buffered.lastLoss<bare.lastLoss)
 const limit=newFarm({groups:maxGroups,cabinets:maxGroups,containers:maxGroups})
 const before=structuredClone(limit)
 for(const a of [2,4,5])assert.equal(farmCost(limit,a),Infinity)
 for(const [a,k,w,b] of [[2],[4],[5],[1,-1],[1,Infinity],[1,Number.MAX_VALUE],[1,0,0],[1,0,500,2],[6],[3]])assert.equal(operateFarm(limit,a,k,w,b),false)
 assert.deepEqual(limit,before)
 assert.ok(operateFarm(limit,1,20))
 const f=newFarm({budget:1e9})
 for(const b of [1,10,100,1000])for(const a of [2,4,5])assert.ok(operateFarm(f,a,0,500,b))
 for(let month=0;month<1200;month++)assert.ok(operateFarm(f,1,130))
 assert.equal(f.years,100)
 assert.equal(f.health,.55)
 assert.equal(f.groups,1112)
 assert.ok(f.generated>=f.sold)
 assert.ok(JSON.stringify(f).length<1024)
})
