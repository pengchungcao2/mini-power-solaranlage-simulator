import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {additions} from '../src/appliance-catalogue.js'
import {decor,decorGroups,decorHeight} from '../src/decor-catalogue.js'
import {applianceModel} from '../src/appliance-models.js'
import {furniture,enterHome,fits,isOn,size,toggle,watts} from '../src/room-plan.js'
import {editHouse,designEnergy,houseDesignIssue,resetHouseDesign} from '../src/house-design.js'
import {defaultPlan} from '../src/rules.js'

test('New furniture follows the 88 existing Web entries and uses the native names and footprints',()=>{
 const legacy='tv pc fan fridge washer kettle dish dryer lamp oven sofa bed wardrobe table book green side'.split(' ')
 const types=Object.keys(furniture)
 assert.deepEqual(types.slice(0,88),[...legacy,...Object.keys(additions)])
 assert.deepEqual(types.slice(88),Object.keys(decor))
 assert.equal(types.length,105)
 assert.equal(types.filter(type=>watts({type})).length,81)
 assert.deepEqual(Object.values(decorGroups).flat().sort(),types.filter(type=>!watts({type})).sort())
 assert.ok(watts({type:'console'}))
 assert.equal(watts({type:'tvBench'}),0)
 const source=readFileSync(new URL('../UE5/Source/Solarwerk/SolarDecorList.inl',import.meta.url),'utf8')
 const entries=[...source.matchAll(/SOLAR_DECOR\((\w+),\s*"([^"]+)",\s*(\d+),\s*(\d+),\s*(\d+)\)/g)]
 const fresh=entries.filter(([,type])=>type!=='green')
 assert.deepEqual(fresh.map(([,type])=>type),Object.keys(decor))
 for(const [,type,name,d,w,h] of fresh){
  assert.deepEqual(furniture[type],[name,0,+w,+d])
  assert.equal(decorHeight[type],+h)
 }
})

test('Each unpowered model stands on the floor and matches its full placement dimensions',t=>{
 let total=0
 for(const [type,[,,width,depth]] of Object.entries(decor)){
  const parts=applianceModel(type,width,depth)
  total+=parts.length
  const low=[Infinity,Infinity,Infinity],high=[-Infinity,-Infinity,-Infinity]
  for(const p of parts){
   assert.ok(p.every(Number.isFinite),type)
   assert.equal(p[8],0,type)
   const rod=p[0]===3
   const length=rod&&Math.hypot(p[4]-p[1],p[5]-p[2],p[6]-p[3])
   for(let axis=0;axis<3;axis++){
    const a=p[axis+1],b=p[axis+4]
    // A rod has two endpoints. Its cap radius projects onto each axis.
    const radius=rod?p[9]/2*Math.sqrt(Math.max(0,1-((b-a)/length)**2)):b/2
    low[axis]=Math.min(low[axis],(rod?Math.min(a,b):a)-radius)
    high[axis]=Math.max(high[axis],(rod?Math.max(a,b):a)+radius)
   }
  }
  assert.deepEqual(low,[-width/2,0,-depth/2],type)
  assert.deepEqual(high,[width/2,decorHeight[type],depth/2],type)
 }
 t.diagnostic(total+' pieces in '+Object.keys(decor).length+' furniture models')
})

test('New furniture survives a saved floor plan and never adds an appliance load',()=>{
 const p={...defaultPlan('garden'),houseType:'family'}
 assert.deepEqual(enterHome({},p).filter(a=>!a.level).map(a=>a.type),
  'tv pc fan fridge washer kettle sofa side table bed wardrobe green'.split(' '))
 const d=resetHouseDesign(p,'empty')
 for(const [i,type] of Object.keys(decor).entries()){
  const result=editHouse(d,i%2,{kind:'item',type,turn:i%4})
  assert.ok(result.ok,type+' '+result.reason)
 }
 const saved=JSON.parse(JSON.stringify(p)),s={}
 assert.equal(houseDesignIssue(saved),'')
 assert.equal(designEnergy(saved.houseDesign),0)
 enterHome(s,saved)
 assert.deepEqual(s.home.map(a=>a.type),Object.keys(decor))
 for(const a of s.home){
  assert.ok(fits(s.home,a),a.type)
  const [,,width,depth]=decor[a.type]
  assert.deepEqual(size(a),a.turn%2?[depth,width]:[width,depth])
  assert.equal(watts({...a,watts:1000}),0)
  toggle(s,a)
  assert.equal(isOn(s,a),false)
 }
 assert.deepEqual(s.active,[])
})
