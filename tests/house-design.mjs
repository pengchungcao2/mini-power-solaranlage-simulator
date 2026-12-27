import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan,config} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {setHouse,HOUSE_TYPES,houseSizeRange,houseSize} from '../src/house-types.js'
import {designIssue,houseDesignIssue,designEnergy,ensureHouseDesign,resetHouseDesign,editHouse,housePresets,GRID,turnInPlan} from '../src/house-design.js'
import {enterHome,addItem,relocate,removeItem,floorSize,roomsFor,roomOf,dividers,wallSegments,doorRect,
 doorways,placementIssue,makeItem,fits,watts,levelCount,maxDevices} from '../src/room-plan.js'
import {liveMeter,newOperation,resetOperation} from '../src/operation.js'
import {gameSlots,playable} from '../src/game-saves.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' ≠ '+y)
const family=()=>setHouse(defaultPlan('pitch'),'family')
function commit(d,level,op){
 const result=editHouse(d,level,op)
 assert.ok(result.ok,JSON.stringify(op)+' · '+result.reason)
 return result.id
}
function blocked(d,level,op,reason){
 const before=structuredClone(d)
 const result=editHouse(d,level,op)
 assert.ok(!result.ok,JSON.stringify(op))
 assert.match(result.reason,reason)
 assert.deepEqual(d,before)
}
test('A wardrobe turns onto the nearest legal grid point and cannot jump a wall',()=>{
 const d=resetHouseDesign(family(),'empty')
 const z=d.depth/2-35
 const id=commit(d,0,{kind:'item',type:'wardrobe',x:-155,z})
 const turn=delta=>({kind:'item',...turnInPlan(d,d.home[0],delta)})
 for(const delta of [1,-1]){
  const expected=turn(delta)
  assert.equal(expected.turn,delta===1?1:3)
  assert.equal(expected.z,d.depth/2-95)
  assert.equal(expected.x,-155)
 }
 commit(d,0,turn(-1))
 assert.equal(d.home[0].turn,3)
 commit(d,0,turn(1))
 commit(d,0,{kind:'item',id,z})
 commit(d,0,{kind:'wall',z1:z-70,z2:z-70,x1:-400,x2:100})
 blocked(d,0,turn(1),/Außerhalb|Trennwand/)
 assert.equal(designIssue(JSON.parse(JSON.stringify(d))),'')
})
function game(plan){
 plan.flow=1;plan.count=2;ensure(plan)
 plan.design={dev:'hms',cables:[2,1]}
 const g={assemblyVersion:3,plan,phase:'operation',dev:'hms',loc:0,
  built:plan.layout.map(({model})=>({model,shade:0})),cables:[2,1],ac:true,
  receipt:{model:'hms',cents:13900},result:{ok:true,grades:[]}}
 g.operation=newOperation(config(g))
 enterHome(g.operation,g.plan)
 return g
}
function makeSlots(){
 const raw=new Map()
 return gameSlots('custom',()=>({getItem:id=>raw.get(id)??null,setItem:(id,v)=>raw.set(id,v)}))
}

test('Four house types and four floor plans scale to the inside of the actual building',()=>{
 assert.equal(HOUSE_TYPES.length,4)
 assert.equal(housePresets.length,4)
 for(const h of HOUSE_TYPES)for(const preset of housePresets)for(const k of ['min','value','max']){
  const p=setHouse(defaultPlan(h.site),h.id),range=houseSizeRange(p)
  p.houseWidth=range.width[k];p.houseDepth=range.depth[k]
  const d=resetHouseDesign(p,preset.id),s={}
  const {width,depth}=houseSize(p)
  assert.equal(houseDesignIssue(p),'',h.id+' '+preset.id+' '+k)
  assert.deepEqual(floorSize(enterHome(s,p)),[Math.round(width*100)-40,Math.round(depth*100)-40])
  assert.equal(d.levels.length,['family','duplex'].includes(h.id)?2:1)
  assert.equal(d.levels.length,levelCount(p))
  assert.equal(s.home.filter(watts).length,preset.id==='empty'?0:6)
  assert.deepEqual(s.home,d.home)
  assert.notEqual(s.home,d.home)
  assert.equal(designEnergy(d),0)
  for(const [i,level] of d.levels.entries()){
   assert.equal(roomsFor(s.home,i).length,{empty:1,open:2,default:3,studio:4}[preset.id])
   assert.equal(level.rooms.reduce((sum,{bounds:[,,w,h]})=>sum+w*h,0),d.width*d.depth)
   assert.deepEqual(dividers(s.home,i),level.walls.flatMap(wallSegments))
   assert.deepEqual(doorways(s.home,i),level.walls.flatMap(w=>w.doors.map(a=>doorRect(w,a))))
  }
  for(const a of s.home){
   assert.ok(fits(s.home,a))
   assert.ok(roomOf(a))
   assert.ok(a.x%GRID===0&&a.z%GRID===0)
  }
 }
 const p=defaultPlan('pitch')
 assert.equal(designIssue(ensureHouseDesign(p)),'')
})

test('Changing door width or position preserves its number on the wall across a round trip',()=>{
 for(const [site,house] of [['balcony','apartment'],['flat','bungalow']]){
  const p=setHouse(defaultPlan(site),house),d=ensureHouseDesign(p)
  const before=structuredClone(d.levels[0].walls[0].doors)
  assert.equal(before.length,2)
  const id=before[0].id,offset=before[0].offset+5
  commit(d,0,{kind:'door',id,width:100})
  assert.deepEqual(d.levels[0].walls[0].doors,[{...before[0],width:100},before[1]])
  commit(d,0,{kind:'door',id,wall:d.levels[0].walls[0].id,offset})
  const restored=ensureHouseDesign(JSON.parse(JSON.stringify(p)))
  assert.deepEqual(restored.levels[0].walls[0].doors,[{id,width:100,offset},before[1]])
 }
})

test('A wall splits rooms and carries its doors, even in reverse. Invalid edits are atomic.',()=>{
 const p=family(),d=resetHouseDesign(p,'empty'),half=d.depth/2
 const wall=commit(d,0,{kind:'wall',x1:1,z1:half,x2:0,z2:-half})
 assert.equal(d.levels[0].rooms.length,2)
 const room=d.levels[0].rooms.find(q=>q.bounds[0]>0).id
 commit(d,0,{kind:'room',id:room,label:'Küche & Essen'})
 blocked(d,0,{kind:'room',id:room,label:'<svg>'},/Raumnamen/)
 const door=commit(d,0,{kind:'door',wall,offset:200,width:100})
 assert.deepEqual(doorways(d.home,0),[[0,half-200,10,100]])
 assert.deepEqual(dividers(d.home,0).map(r=>r[3]),[150,d.depth-250])
 blocked(d,0,{kind:'wall',x1:0,x2:180,z1:50,z2:80},/waagerecht/)
 blocked(d,0,{kind:'wall',x1:0,x2:0,z1:-120,z2:190},/überlappen/)
 blocked(d,0,{kind:'wall',x1:0,x2:300,z1:half-200,z2:half-200},/Türöffnung/)
 blocked(d,0,{kind:'wall',x1:30,x2:300,z1:half-200,z2:half-200},/Türöffnung/)
 blocked(d,0,{kind:'door',wall,offset:20,width:90},/Abstand/)
 blocked(d,0,{kind:'door',wall,offset:280,width:90},/Abstand/)
 blocked(d,0,{kind:'door',wall,offset:500,width:161},/Türbreite/)
 blocked(d,0,{kind:'door',wall,offset:500,width:69},/Türbreite/)
 blocked(d,0,{kind:'item',type:'lamp',x:0,z:half-200},/Türöffnung/)
 blocked(d,0,{kind:'item',type:'lamp',x:0,z:-100},/Trennwand/)
 const item=commit(d,0,{kind:'item',type:'lamp',room})
 assert.equal(roomOf(d.home[0]).label,'Küche & Essen')
 commit(d,0,{kind:'item',id:item,x:221,z:102})
 assert.equal(d.home[0].x,220);assert.equal(d.home[0].z,100)
 blocked(d,0,{kind:'item',type:'lamp',x:221,z:102},/im Weg/)
 blocked(d,0,{kind:'wall',x1:220,x2:220,z1:-half,z2:half},/Trennwand/)
 blocked(d,0,{kind:'item',id:item,x:d.width/2},/Außerhalb/)
 commit(d,0,{kind:'wall',id:wall,x1:50,x2:50})
 assert.equal(roomOf(d.home[0]).label,'Küche & Essen')
 assert.deepEqual(doorways(d.home,0),[[50,half-200,10,100]])
 commit(d,0,{kind:'door',id:door,offset:300,width:80})
 assert.deepEqual(doorways(d.home,0),[[50,half-300,10,80]])
 commit(d,0,{kind:'remove',id:door})
 assert.equal(dividers(d.home,0).length,1)
 commit(d,0,{kind:'remove',id:wall})
 assert.equal(d.levels[0].rooms.length,1)
 assert.deepEqual(dividers(d.home,0),[])
 assert.equal(d.levels[1].rooms.length,1)
})

test('A corner and a fully enclosed office leave the rest of the floor connected, including both sides of an L',()=>{
 const p=family(),d=resetHouseDesign(p,'empty'),{width,depth}=d
 const wall=(level,x1,z1,x2,z2)=>commit(d,level,{kind:'wall',x1,z1,x2,z2})
 wall(0,0,-depth/2,0,0)
 assert.equal(d.levels[0].rooms.length,1)
 const boundary=wall(0,0,0,width/2,0)
 assert.equal(d.levels[0].rooms.length,2)
 commit(d,0,{kind:'door',wall:boundary,offset:200,width:80})
 const outside=d.levels[0].rooms.find(r=>r.parts)
 assert.equal(outside.area,3*width*depth/4)
 commit(d,0,{kind:'room',id:outside.id,label:'Wohnküche'})
 for(const [x,z] of [[-140,-140],[140,140]])
  commit(d,0,{kind:'item',type:'lamp',x,z,on:true})
 assert.deepEqual(d.home.map(a=>roomOf(a).label),['Wohnküche','Wohnküche'])
 near(designEnergy(d,0,outside.id),2*12*24/1000)
 const walls=[wall(1,-150,-150,150,-150),wall(1,150,150,150,-150),wall(1,150,150,-150,150),wall(1,-150,-150,-150,150)]
 const office=d.levels[1].rooms.find(q=>!q.parts)
 assert.equal(d.levels[1].rooms.length,2)
 assert.equal(d.levels[1].rooms.find(q=>q.parts).area,width*depth-90000)
 commit(d,1,{kind:'room',id:office.id,label:'Büro'})
 commit(d,1,{kind:'item',type:'pc',room:office.id,watts:100,on:true})
 const s={level:1}
 enterHome(s,p)
 assert.equal(roomOf(s.home.at(-1)).label,'Büro')
 const router=addItem(s,'router',d.levels[1].rooms.find(q=>q.parts).id)
 assert.notEqual(roomOf(router).label,'Büro')
 near(designEnergy(d,1,office.id),2.4)
 p.houseDepth=11.11
 ensureHouseDesign(p)
 assert.equal(roomOf(d.home.at(-1)).label,'Büro')
 assert.equal(houseDesignIssue(p),'')
 assert.equal(designIssue(JSON.parse(JSON.stringify(d))),'')
 const damaged=structuredClone(d)
 damaged.levels[1].rooms.find(q=>q.parts).parts[1][2]+=10
 assert.match(designIssue(damaged),/Zimmerflächen/)
 commit(d,1,{kind:'remove',id:walls[1]})
 assert.equal(d.levels[1].rooms.length,1)
})

test('Changing dimensions keeps named rooms, scheduled devices, real item sizes and finishes',()=>{
 const p=family(),d=resetHouseDesign(p,'empty')
 d.finish={wall:'sage',floor:'slate',exterior:'sand',frame:'white',roof:'brown'}
 const finish=structuredClone(d.finish)
 commit(d,0,{kind:'wall',x1:0,x2:0,z1:-d.depth/2,z2:d.depth/2})
 const id=commit(d,0,{kind:'item',type:'dish',x:100,z:120,program:true,from:1200,to:10,watts:390})
 commit(d,0,{kind:'room',id:roomOf(d.home[0]).id,label:'Spülküche'})
 const daily=designEnergy(d)
 p.houseWidth=15.81;p.houseDepth=16.33
 assert.ok(houseDesignIssue(p))
 const next=ensureHouseDesign(p)
 assert.equal(houseDesignIssue(p),'')
 assert.equal(next.width,1541);assert.equal(next.depth,1593)
 assert.equal(next.home[0].id,id);assert.equal(next.home[0].watts,390)
 assert.equal(roomOf(next.home[0]).label,'Spülküche')
 assert.ok(next.home[0].x>100&&next.home[0].z>120)
 assert.equal(designEnergy(next),daily)
 assert.deepEqual(next.finish,finish)
 const wall=commit(d,1,{kind:'wall',x1:-100,x2:100,z1:200,z2:200})
 commit(d,1,{kind:'door',wall,width:160,offset:100})
 const preserved=structuredClone(d)
 p.houseWidth=8.8
 assert.deepEqual(ensureHouseDesign(p),preserved)
 assert.match(houseDesignIssue(p),/Maße/)
 p.houseWidth=15.81
 assert.equal(houseDesignIssue(p),'')
 setHouse(p,'bungalow')
 const fresh=ensureHouseDesign(p)
 assert.equal(fresh.levels.length,1)
 assert.equal(fresh.custom,false)
 assert.deepEqual(fresh.finish,finish)
 assert.equal(designIssue(fresh),'')
})

test('A smaller house never moves a bed across a wall just to force the layout to fit',()=>{
 const p=family()
 p.houseWidth=15
 const d=resetHouseDesign(p,'empty')
 commit(d,0,{kind:'wall',x1:500,x2:500,z1:-d.depth/2,z2:d.depth/2})
 const room=d.levels[0].rooms.find(q=>q.bounds[0]>500)
 commit(d,0,{kind:'item',type:'bed',room:room.id})
 const original=structuredClone(d)
 p.houseWidth=8.8
 assert.deepEqual(ensureHouseDesign(p),original)
 assert.match(houseDesignIssue(p),/Maße/)
 p.houseWidth=15
 assert.equal(houseDesignIssue(p),'')
 assert.equal(roomOf(d.home[0]).id,room.id)
})

test('Switches, duplicate appliances, overnight schedules and passive furniture transfer once to the live meter',()=>{
 const p=family(),d=resetHouseDesign(p,'empty')
 const lamp=commit(d,0,{kind:'item',type:'lamp',x:50,z:120,watts:8,on:true})
 const pc=commit(d,0,{kind:'item',type:'pc',x:-100,z:-100,program:true,from:1335,to:345,watts:240})
 const copy=commit(d,1,{kind:'copy',id:pc})
 commit(d,1,{kind:'item',id:copy,watts:100,from:0,to:0})
 commit(d,1,{kind:'item',type:'book',x:200,z:100})
 assert.notEqual(copy,pc)
 near(designEnergy(d,0),8*24/1000+7.5*.24)
 near(designEnergy(d,1),2.4)
 near(designEnergy(d),designEnergy(d,0)+designEnergy(d,1))
 const snapshot=structuredClone(d),g=game(p),s=g.operation,c=config(g)
 assert.deepEqual(s.active,[lamp])
 assert.equal(s.home.length,4)
 const base=newOperation(c),meter=liveMeter(c,s)
 liveMeter(c,base).advance(1440)
 meter.advance(1440)
 near(s.load-base.load,designEnergy(d))
 near(s.home.find(a=>a.id===pc).energy,7.5*.24)
 near(s.home.find(a=>a.id===copy).energy,2.4)
 near(s.home.find(a=>a.id===lamp).energy,.192)
 near(s.home.find(a=>a.type==='book').energy,0)
 s.fault='outage';meter.advance(30)
 assert.ok(s.shortfall>0);near(s.home.find(a=>a.id===copy).energy,2.4)
 const desk=s.home.find(a=>a.id===pc)
 desk.watts=77;desk.from=75
 assert.ok(relocate(s,desk,{x:151,z:-101}))
 removeItem(s,s.home.find(a=>a.id===lamp))
 const before=structuredClone(s)
 enterHome(s,p)
 assert.deepEqual(s,before)
 assert.deepEqual(d,snapshot)
 assert.ok(resetOperation(g,2029,7,1,720))
 assert.equal(desk.watts,77);assert.equal(desk.from,75);assert.equal(desk.x,151)
 assert.ok(s.home.every(a=>a.energy===0))
})

test('Manual saves keep PV wiring, finishes and independent device counters. Damaged layouts cannot overwrite them.',()=>{
 const p=family(),d=resetHouseDesign(p,'studio')
 d.finish.wall='sage';d.finish.roof='slate'
 commit(d,0,{kind:'room',id:'office',label:'Büro 1'})
 commit(d,0,{kind:'item',id:'pc',watts:177,on:true})
 const g=game(p),slots=makeSlots(),s=g.operation
 const pending={...g,phase:'layout',dev:null,built:[null,null],cables:[null,null],result:null,operation:null}
 assert.ok(slots.write('free',1,pending,null))
 assert.deepEqual(slots.read('free',1).game.plan,p)
 liveMeter(config(g),s).advance(720)
 const router=addItem(s,'router','office')
 assert.equal(roomOf(router).label,'Büro 1')
 router.program=true
 const pc=s.home.find(a=>a.id==='pc')
 pc.watts=123
 liveMeter(config(g),s).advance(180)
 assert.ok(slots.write('free',2,g,null))
 const stored=slots.read('free',2),copy=stored.game
 assert.equal(roomOf(copy.operation.home.find(a=>a.id===router.id)).label,'Büro 1')
 assert.deepEqual(copy.plan.design,{dev:'hms',cables:[2,1]})
 assert.deepEqual(copy.plan.houseDesign.finish,d.finish)
 assert.equal(copy.plan.houseDesign.home.find(a=>a.id==='pc').watts,177)
 near(copy.operation.home.find(a=>a.id==='pc').energy,12*.177+3*.123)
 enterHome(copy.operation,copy.plan)
 assert.deepEqual(copy,g)
 liveMeter(config(g),s).advance(1440)
 liveMeter(config(copy),copy.operation).advance(1440)
 assert.deepEqual(copy,g)
 for(const corrupt of [
  x=>x.plan.houseDesign=false,
  x=>x.plan.houseDesign.home[0].x=0.1,
  x=>x.plan.houseDesign.levels[0].walls[0].doors[0].offset=0,
  x=>x.plan.houseDesign.levels[0].rooms[0].bounds[1]+=5,
  x=>x.plan.houseDesign.levels[0].rooms[0].label='<b>Test</b>',
  x=>x.plan.houseDesign.finish.wall=null,
  x=>x.operation.home[0].level=2,
  x=>x.operation.home[0].energy=-1,
  x=>x.operation.home[0].watts=22001,
  x=>x.operation.home[0].from=1440,
  x=>x.operation.home=null,
  x=>x.operation.active.push('absent')
 ]){
  const changed=structuredClone(g)
  corrupt(changed)
  assert.equal(playable(changed,'free'),false)
  assert.equal(slots.write('free',2,changed,stored.raw),false)
 }
 assert.equal(slots.read('free',2).raw,stored.raw)
})

test('Unusable placements, invalid loads and overflow are rejected without changing valid contents',()=>{
 const d=resetHouseDesign(family(),'empty')
 commit(d,0,{kind:'wall',x1:-d.width/2+40,x2:-d.width/2+40,z1:-d.depth/2,z2:d.depth/2})
 const tiny=d.levels[0].rooms.find(q=>q.bounds[2]===40)
 blocked(d,0,{kind:'item',room:tiny.id,type:'table'},/Zimmer/)
 blocked(d,0,{kind:'item',type:'green',on:true},/Geräteschalter/)
 blocked(d,0,{kind:'item',type:'sofa',watts:12},/keinen Strom/)
 blocked(d,0,{kind:'item',type:'pc',from:1440},/Schaltzeiten/)
 blocked(d,0,{kind:'item',type:'pc',watts:0},/Leistung/)
 for(let i=0;i<maxDevices;i++)commit(d,0,{kind:'item',type:'router'})
 blocked(d,1,{kind:'copy',id:d.home[0].id},/Maximal/)
 blocked(d,0,{kind:'item',type:'lamp'},/Maximal/)
 const home=enterHome({}, {houseDesign:d})
 const test=makeItem('lamp',-d.width/2+40,0)
 assert.equal(placementIssue(home,test),'Trennwand im Weg')
})
