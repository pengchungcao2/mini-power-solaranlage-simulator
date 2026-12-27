import test from 'node:test'
import assert from 'node:assert/strict'
import {SITES,DEVICES,free,claimMilestones,buy,reward,parkUnlocked,defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {labPasses,labUnlocked,collection,hall} from '../src/lab-unlocks.js'
import catalog,{syncLabAccess,lockedStorage,passForModel} from '../src/lab-home-catalog.js'
import {normalize,newRig,defaultLab,workshopTrial,LockedModel} from '../src/lab-project.js'
import {matchBench,candidate} from '../src/lab-bench.js'
import {compare,runDay,residual} from '../src/lab-energy.js'
import {createLiveCompare} from '../src/lab-live-compare.js'
import {products,adopt,caseFor,evaluateProducts,screenShelf} from '../src/lab-products.js'
import {resolveRig} from '../src/lab-efficiency.js'
import {minuteBalance,nextStorage} from '../src/operation.js'
import {evidenceView,systems} from '../src/lab-view.js'

const inv=['ez1m','neo800mx','evt800b','sunm80g4']
const bat=['hp2000ultra','avocadoorbitm','conowcbe2000pro','conowlyra2500pro','indevolt3000pro']
const more=['solakonone','maxxicharge5v2','solmate3']
const historic=['sb2pro','sb2ac','sb1','hallhyper2000','pvhub1200','pvhub2000','msa2']
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' ≠ '+y)
const unlock=(p,id)=>{
 assert.ok(buy(p,id))
 assert.equal(buy(p,id),false)
 syncLabAccess(p)
}

test('Workshop milestones pay exactly once on legacy profiles and on commissioning',()=>{
 const legacy=free()
 legacy.studio={}
 for(const {id} of SITES){
  legacy.records[id]={win:true,score:100}
  if(id!=='park')legacy.studio[id]=10
 }
 assert.equal(claimMilestones(legacy),20000)
 assert.equal(claimMilestones(JSON.parse(JSON.stringify(legacy))),0)
 assert.equal(legacy.wallet,20000)
 const profile=free(),plan=defaultPlan('garden',true)
 ensure(plan)
 const g={plan,dev:'hms',built:plan.layout.map(({model})=>({model,shade:0})),loc:0,
  miss:{safety:0,fix:1,wire:0},receipt:{},cables:[1,2]}
 for(const flag of ['demo','trial'])assert.equal(reward(profile,{...g,[flag]:true}).credit,0)
 assert.equal(reward(undefined,g).credit,0)
 assert.deepEqual(profile,free())
 const first=reward(profile,g)
 assert.equal(first.milestone,1000)
 assert.equal(profile.wallet,1000+Math.floor(first.euro))
 assert.equal(reward(profile,g).credit,0)
 g.miss.fix=0
 assert.equal(reward(profile,g).credit,1000)
 assert.equal(reward(profile,g).credit,0)
 assert.equal(profile.records.garden.credit,Math.floor(first.euro))
 g.plan.career=false
 assert.equal(reward(profile,g).milestone,1000)
 assert.equal(reward(profile,g).credit,0)
 assert.equal(profile.wallet,3000+2*Math.floor(first.euro))
})
test('Each pass is independent, persists on reload and stays separate from sales, projects and installed rigs',t=>{
 t.after(()=>syncLabAccess(free()))
 const original={inverters:catalog.inverters,batteries:catalog.batteries}
 const initial=defaultLab(catalog)
 const profile={...free(),owned:['solix','solarpark'],wallet:9999}
 for(const {id,price} of labPasses){
  assert.equal(price,10000)
  assert.equal(buy(profile,id),false)
  assert.equal(labUnlocked(profile,id),false)
  assert.equal(workshopTrial(catalog,id),undefined)
 }
 assert.equal(profile.wallet,9999)
 assert.equal(candidate(initial,0,bat[0]),initial.rigs[0])
 assert.equal(matchBench('Jackery').length,0)
 assert.equal(matchBench('CONOW').length,0)
 const live=createLiveCompare(initial,catalog)
 for(const id of [...inv,...bat,...more,...historic]){
  assert.equal(live.change(0,inv.includes(id)?'inv':'bat',id),false)
  assert.ok(!DEVICES.some(d=>d.id===id))
 }
 profile.wallet=20000
 unlock(profile,'labBatteries')
 assert.equal(profile.wallet,10000)
 assert.notEqual(catalog.inverters,original.inverters)
 assert.ok(labUnlocked(profile,'labInverters'))
 assert.equal(buy(profile,'labInverters'),false)
 assert.equal(buy(profile,'labCollection'),false)
 assert.equal(workshopTrial(catalog,'labHall'),undefined)
 assert.equal(matchBench('Jackery')[0].id,bat[0])
 assert.deepEqual(matchBench('CONOW').map(x=>x.id).sort(),bat.slice(2,4))
 assert.equal(matchBench('Indevolt')[0].id,bat[4])
 const saved=workshopTrial(catalog,'labBatteries')
 const locked={...saved,owned:['labHall'],rigs:[newRig('hms8002wb','hallhyper2000')]}
 assert.throws(()=>normalize(locked,catalog),LockedModel)
 unlock(profile,'labHall')
 assert.equal(profile.wallet,0)
 assert.ok(parkUnlocked(profile))
 syncLabAccess(JSON.parse(JSON.stringify(profile)))
 assert.deepEqual(normalize(saved,catalog),saved)
 for(const lab of ['batteries','inverters']){
  const rows=catalog[lab]
  assert.equal(new Set(rows.map(m=>m.id)).size,rows.length)
  assert.deepEqual(rows.slice(-original[lab].length),original[lab])
 }
 for(const item of products().values())assert.ok(!inv.includes(item.m.inv)&&![...bat,...more,'hallhyper2000'].includes(item.m.bat))
 const options=systems({p:saved,index:0})
 for(const id of [...bat,...more,...historic])assert.ok(options.includes(id))
 syncLabAccess(free())
 assert.throws(()=>normalize(saved,catalog),LockedModel)
 assert.equal(matchBench('Jackery').length,0)
 assert.equal(matchBench('CONOW').length,0)
})
test('The three measured EU efficiencies and one manufacturer value enter the running calculation before one PV adjustment',t=>{
 t.after(()=>syncLabAccess(free()))
 unlock({...free(),wallet:10000},'labInverters')
 const p=workshopTrial(catalog,'labInverters'),result=compare(p,catalog)
 assert.deepEqual(p.rigs.map(r=>r.inv),inv)
 const daily=[['8,14','7,58','7,692'],['8,20','6,04','7,749'],['7,64','5,74','7,220']]
 const gross=new Float64Array(288),zero=new Float64Array(288)
 gross[0]=400;gross[1]=1000
 for(const [index,{rig,year}] of result.runs.entries()){
  const eta=[.923,.924,.914,.96][index]
  near(rig.direct.at(400),eta)
  assert.equal(rig.direct.measured,index<3)
  near(residual(year),0)
  const {data}=runDay(p,rig,{gross,wire:zero,load:zero,m:0,date:1},0,true)
  near(data[0].pvAC,400*eta*.945)
  near(data[1].pvAC,rig.ac*.945)
  const html=evidenceView({p,result,index})
  if(index<3)for(const text of daily[index])assert.ok(html.includes(text+' kWh'),text)
  else assert.match(html,/Kein vergleichbarer Tagesertrag/)
 }
 const game={operation:{year:2027,month:5,date:21,minute:0,stored:0}}
 for(const installed of [false,true]){
  const live=installed?createLiveCompare({...p,origin:'Spiel'},catalog,game):createLiveCompare(p,catalog,null,true)
  for(let i=0;i<3;i++)assert.ok(live.change(i,'inv',inv[i]))
  live.jump(1)
  const [a,b,c]=live.lanes.map(l=>l.kWh)
  assert.ok(b>a&&a>c&&c>0)
  assert.ok(live.change(2,'inv','sunm80g4'))
  assert.ok(live.lanes[2].kWh>b)
 }
})
test('One collection covers all five storage pairs, preserving the PV reference and all nine capacities',t=>{
 t.after(()=>syncLabAccess(free()))
 // A pre-CONOW profile with a zero balance should already have access.
 const profile={...free(),owned:['labBatteries']}
 syncLabAccess(profile)
 assert.equal(buy(profile,'labBatteries'),false)
 assert.equal(profile.wallet,0)
 const p=workshopTrial(catalog,'labBatteries')
 const {pairs,kind}=collection
 assert.match(kind,/CONOW/)
 assert.deepEqual(pairs.flatMap(x=>x.models),[...bat,'streamacpro',...more,bat[0]])
 assert.deepEqual(p.rigs.map(r=>r.bat),['',...bat.slice(0,2)])
 const live=createLiveCompare(p,catalog,null,true)
 live.finish()
 const reference=live.lanes[0].kWh
 for(const [j,{models}] of pairs.entries()){
  if(j===2)assert.ok(live.change(1,'bat',''))
  for(const [i,id] of models.entries())assert.ok(live.change(i+1,'bat',id))
  assert.equal(live.lanes[0].kWh,reference)
  const saved=normalize({...p,rigs:live.editorRigs()},catalog)
  assert.deepEqual(saved.rigs.map(r=>r.bat),['',...models])
  const result=compare(saved,catalog)
  const [pv,...results]=result.runs
  assert.deepEqual(results.map(r=>r.rig.cap),[[2.048,2.11],[2.048,2.56],[2.01,1.92],[2.11,5.2224],[2.56,2.048]][j])
  if(j===2){
   assert.equal(live.lanes[1].acMax,1000)
   assert.equal(live.lanes[1].acWatts,800)
   assert.equal(results[0].rig.cycle.measured,false)
   const html=evidenceView({p:saved,result,index:1})
   assert.ok(html.includes(results[0].rig.b.testSource))
   assert.match(html,/COMPUTER BILD · Speichertest/)
  }
  for(const r of results){
   assert.ok(r.year.out>0&&r.year.grid<pv.year.grid)
   if(['streamacpro','solmate3'].includes(r.rig.b.id))assert.equal(r.rig.route,'ac')
   else{assert.ok(r.rig.integrated);assert.equal(r.rig.direct.measured,false)}
   near(r.year.solar,pv.year.solar)
   near(residual(r.year),0)
  }
  assert.notEqual(results[0].year.out,results[1].year.out)
 }
 assert.ok(live.change(1,'bat',bat[0]))
 assert.ok(live.change(2,'bat',bat[3]))
 assert.deepEqual(live.editorRigs().map(r=>r.bat),['',bat[0],bat[3]])
 for(const id of [...bat.slice(2),...more]){
  const saved={...p,owned:['labBatteries'],rigs:[p.rigs[0],newRig('hms8002wb',id)]}
  syncLabAccess({owned:['labHall']})
  assert.throws(()=>normalize(saved,catalog),LockedModel)
  syncLabAccess(profile)
  assert.equal(normalize(saved,catalog).rigs[1].bat,id)
 }
})

test('A standalone STREAM AC Pro needs the pass, while earlier projects, Ultra kits and AC 5000 stay available',t=>{
 t.after(()=>syncLabAccess(free()))
 const id='streamacpro',p=defaultLab(catalog),live=createLiveCompare(p,catalog)
 const archived=normalize({...p,rigs:[newRig('hms8002wb',id)]},catalog)
 assert.equal(candidate(p,0,id),p.rigs[0])
 assert.ok(live.options(0,'bat').find(x=>x.id===id).disabled)
 assert.equal(live.change(0,'bat',id),false)
 assert.match(systems({p,index:0}),/value="streamacpro" disabled>.*Werkstatt → Weitere Speicher und Mikrowechselrichter/)
 assert.equal(live.change(0,'bat','streamac5000'),true)
 assert.equal(createLiveCompare(archived,catalog).lanes[0].capacity,1.92)
 assert.match(systems({p:archived,index:0}),/value="streamacpro" selected/)
 const kit=[...products().values()].find(x=>x.m.units?.streamacpro)
 assert.ok(kit)
 const rig={...newRig('hms8002wb',kit.m.bat),group:kit.id}
 const [run]=compare(normalize({...p,rigs:[rig]},catalog),catalog).runs
 assert.ok(run.rig.aux&&run.year)
 unlock({...free(),wallet:10000},'labBatteries')
 assert.equal(live.change(0,'bat',id),true)
 assert.equal(candidate(p,0,id).bat,id)
 assert.equal(live.lanes[0].capacity,1.92)
})
test('Either legacy receipt grants the entire ordinary collection without charging, never the Hall',t=>{
 t.after(()=>syncLabAccess(null))
 for(const owned of [['labBatteries'],['labInverters'],['labInverters','labBatteries'],['labCollection']]){
  const profile={...free(),owned,wallet:20000},original=structuredClone(profile)
  syncLabAccess(profile)
  for(const id of ['labCollection','labBatteries','labInverters']){
   assert.ok(labUnlocked(profile,id))
   assert.equal(buy(profile,id),false)
  }
  assert.deepEqual(profile,original)
  assert.equal(labUnlocked(profile,'labHall'),false)
  assert.ok(historic.every(id=>lockedStorage(id)))
  const live=createLiveCompare(workshopTrial(catalog,'labCollection'),catalog,null,true)
  for(const {models,inv} of [...collection.inverters,...collection.pairs]){
   for(const [j,id] of models.entries()){
    assert.ok(live.change(1+j,inv?'inv':'bat',id,true))
    assert.equal(live.lanes[1+j].rig.bat,inv?'':id)
    assert.equal(live.lanes[1+j].rig.inv,inv?id:'hms8002wb')
   }
  }
 }
})
test('Archived units remain readable and complete retail kits still work. New units require a Hall receipt',async t=>{
 t.after(()=>syncLabAccess(null))
 const p=defaultLab(catalog),live=createLiveCompare(p,catalog)
 for(const id of historic){
  assert.equal(passForModel(id),hall)
  assert.equal(candidate(p,0,id),p.rigs[0])
  assert.equal(live.change(0,'bat',id,true),false)
  const restore=()=>normalize({...p,rigs:[newRig('hms8002wb',id)]},catalog)
  if(id==='hallhyper2000')assert.throws(restore,LockedModel)
  else{
   assert.ok(live.options(0,'bat').find(o=>o.id===id).disabled)
   const restored=restore()
   assert.equal(restored.rigs[0].bat,id)
   assert.ok(createLiveCompare(restored,catalog).lanes[0].capacity>0)
  }
 }
 for(const id of ['bp1600','ab1000','ab2000']){
  const r=candidate(p,0,id)
  assert.ok(r.host&&!lockedStorage(r.host))
 }
 const single=[],kits=[]
 for(const item of products().values()){
  const {m,bat}=item
  if(!historic.includes(m.bat))continue
  if(!m.count&&!m.multi&&!m.inv&&m.kwh<=bat.nominal){
   single.push(item)
   assert.equal(adopt(item,p),undefined)
   assert.equal(caseFor(item,p),null)
  }else{
   kits.push(item)
   assert.equal(adopt(item,p).rigs[0].bat,m.bat)
  }
 }
 assert.equal(single.length,18)
 assert.equal(kits.length,248)
 for(const item of evaluateProducts({...p,picks:single.map(x=>x.id)}))assert.match(item.why,/Ruhmeshalle/)
 for(const row of await screenShelf(p,single,()=>{},()=>true))assert.equal(row.state,'info')
 unlock({...free(),wallet:10000},'labHall')
 for(const x of single)assert.equal(adopt(x,p).rigs[0].bat,x.m.bat)
})
test('The seven Hall models retain AC, DC with a microinverter and integrated PV paths, capacities and energy balances',t=>{
 t.after(()=>syncLabAccess(null))
 const profile={...free(),wallet:10000}
 unlock(profile,'labHall')
 assert.equal(profile.wallet,0)
 assert.equal(workshopTrial(catalog,'labCollection'),undefined)
 assert.deepEqual([...new Set(hall.pairs.flatMap(x=>x.models))],historic)
 const p=workshopTrial(catalog,'labHall'),live=createLiveCompare(p,catalog,null,true)
 live.finish()
 const before=live.lanes[0].kWh
 for(const pair of hall.pairs){
  for(const [j,id] of pair.models.entries()){
   assert.ok(live.change(1+j,'bat',id,true))
   const v=live.lanes[1+j].run.rig
   assert.equal(v.b.id,id)
   near(v.cap,[1.6,1.6,1.6,1.92,.96,1.92,2.24][historic.indexOf(id)])
   assert.equal(v.route,id==='msa2'?'ac':'dc')
   assert.equal(v.integrated,['sb2pro','sb2ac','hallhyper2000'].includes(id))
   assert.ok(live.lanes[1+j].kWh>0)
   if(v.b.coupling==='dc'){
    const string=catalog.inverters.find(x=>x.kind==='string')
    assert.match(resolveRig(p,newRig(string.id,id),catalog).errors.join(' '),/Mikrowechselrichter/)
   }
  }
  near(live.lanes[0].kWh,before)
  const saved=normalize({...p,rigs:live.editorRigs()},catalog)
  assert.deepEqual(saved.rigs.map(r=>r.bat),['',...pair.models])
  for(const r of compare(saved,catalog).runs){
   near(residual(r.year),0)
   if(r.rig.has)assert.ok(r.year.out>0)
  }
 }
})
test('Measured battery efficiencies apply only on their tested route. PV adjustment occurs once, discharge is unscaled',t=>{
 t.after(()=>syncLabAccess(null))
 syncLabAccess({owned:['labHall','labCollection']})
 const p=workshopTrial(catalog,'labCollection')
 const rig=(bat,route,inv='hms8002wb')=>resolveRig(p,{...newRig(inv,bat),route},catalog)
 near(rig('solakonone','dc').cycle.at(150),.76)
 near(rig('solakonone','dc').cycle.at(475),(.76+.897)/2)
 near(rig('solakonone','dc').cycle.at(800),.897)
 const cycle=rig('solakonone','dc').cycle
 for(const w of [150,475,800]){
  const c={kwh:2.11,watts:800,reserve:0}
  const flow=minuteBalance(c,cycle),charge=flow(w,0,0,0)
  const stored=nextStorage(c.kwh,0,charge)
  const discharge=flow(0,0,w,stored)
  near(discharge.discharge,w*cycle.at(w))
  near(nextStorage(c.kwh,stored,discharge),0)
 }
 near(rig('solakonone','ac').cycle.at(800),.81)
 near(rig('hallhyper2000','ac').cycle.at(400),.7923)
 near(rig('msa2','ac').cycle.at(250),.8891)
 near(rig('maxxicharge5v2','dc').cycle.at(800),.852)
 assert.equal(rig('hallhyper2000','dc').cycle.measured,false)
 assert.equal(rig('maxxicharge5v2','ac').cycle.measured,false)
 assert.equal(rig('solmate3','ac').cycle.measured,false)
 assert.ok(rig('solmate3','dc').errors.length)
 assert.ok(rig('maxxicharge5v2','dc').voltage.caution)
 const html=systems({p:{...p,rigs:[newRig('hms8002wb','solmate3')]},index:0})
 assert.match(html,/Beyond Pixels · Speichertest/)
 assert.doesNotMatch(html,/COMPUTER BILD · Speichertest/)
 const high={...p,limit:3000}
 assert.equal(resolveRig(high,newRig('hms16004wb','solmate3'),catalog).ac,800)
 for(const id of [...more,...historic]){
  const v=rig(id,'auto')
  const gross=new Float64Array(288),wire=new Float64Array(288),load=new Float64Array(288)
  gross[0]=400;load[0]=500;load[1]=100
  const {data}=runDay(p,v,{gross,wire,load,m:0,date:1},.2,true)
  near(data[0].pvAC,400*v.direct.at(data[0].pvAC/.945)*.945)
  near(data[1].out,100)
 }
})
