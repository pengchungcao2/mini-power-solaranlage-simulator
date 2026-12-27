import {test} from 'node:test'
import assert from 'node:assert/strict'
import {HOUSE_TYPES,canMount,setHouse} from '../src/house-types.js'
import {PROJECTS,defaultPlan,devicesFor,device,supports,config,ready} from '../src/rules.js'
import {ensure,fitQuantity,panelLimit,widthLimit,allowsPanel,footprint} from '../src/layout.js'
import {shellMetrics,surfaces,insideFloors,defaultAnchor,machinePose,boundary,fenceAnchor,deckWidth,deckDepth,deviceAnchor,normalizeDevice} from '../src/surfaces.js'
import {makeAtelierUI} from '../src/atelier-ui.js'
import {findPlacement,placementIssue} from '../src/parcel.js'
import {stringRows,wiring} from '../src/wiring.js'
import {quote,pay} from '../src/purchase.js'
import {newOperation,liveMeter,reportIncident,toggleAppliance} from '../src/operation.js'
import {Vector3} from 'three'

const plan=(site,house,n,model='joly')=>{
 const p=setHouse({...defaultPlan(site),flow:1,count:n,model},house)
 fitQuantity(p);ensure(p)
 return p
}
test('Four homes share six active sites. The park and older houses remain save-compatible.',()=>{
 assert.deepEqual(HOUSE_TYPES.map(h=>h.id),['family','apartment','duplex','bungalow'])
 assert.deepEqual(PROJECTS.map(s=>s.id),['fence','balcony','wall','garden','flat','pitch'])
 for(const home of HOUSE_TYPES){
  const sites=PROJECTS.map(s=>s.id).filter(site=>canMount(home.id,site))
  assert.deepEqual(sites,home.id==='apartment'?['balcony']:home.id==='bungalow'?['flat']:PROJECTS.map(s=>s.id))
  assert.ok(!canMount(home.id,'park'))
 }
 assert.equal(defaultPlan('park').id,'park')
 const f=plan('fence','family',11,'flex')
 assert.ok(ready(f))
 const {x,z}=fenceAnchor(f)
 assert.ok(x-f.width/2>=boundary.start&&x+f.width/2<boundary.start+boundary.pitch*boundary.bays)
 assert.ok(z>=boundary.z&&z-boundary.z<.1)
})
test('A new apartment owns one balcony, with room for two 500 W modules or three flexible ones',()=>{
 for(const [model,limit,tilt] of [['joly',2,70],['joly',2,90],['flex',3,90]]){
  const p=setHouse({...defaultPlan('balcony'),count:7,width:14,model,tilt},'apartment')
  assert.ok(p.unitBalcony&&allowsPanel(p,model))
  assert.deepEqual([deckWidth(p),deckDepth(p),p.width,widthLimit(p)],[4.2,1.8,4.04,4.04])
  assert.deepEqual([panelLimit(p),p.count],[limit,limit])
  fitQuantity(p);ensure(p)
  assert.ok(ready(p))
  assert.equal(ready({...p,count:limit+1}),false)
  assert.equal(ready({...p,width:4.05}),false)
  assert.equal(allowsPanel(p,model==='flex'?'joly':'flex',true),false)
  const f=surfaces(p)
  assert.ok(f.balcony.width<=4.2&&f.balcony.height<=1.8)
  assert.ok(!f.floor0&&!f.floor1&&f.floor2)
 }
 const legacy={...defaultPlan('balcony'),houseType:'apartment',width:14,count:7}
 ensure(legacy)
 assert.equal(panelLimit(legacy),7)
 assert.ok(ready(legacy))
 assert.ok(deckWidth(legacy)>14)
 assert.ok(!allowsPanel(plan('balcony','family',1),'flex'))
})
test('5–40 panels fit enlarged arrays, use the matching inverter, and split into balanced groups',()=>{
 for(const site of ['garden','flat','pitch','wall'])for(let n=5;n<=40;n++){
  const p=plan(site,'family',n)
  assert.ok(ready(p),site+' '+n)
  const [inv,battery]=devicesFor(p),rows=stringRows(p)
  const kw=n<=20?10:n<=24?12:n<=30?15:20
  assert.equal(inv.id,'hit'+kw);assert.equal(inv.watts,kw*1000)
  assert.ok(supports(p,battery)&&!supports(p,device('hms4')))
  assert.equal(battery.kwh,10);assert.equal(battery.euro-inv.euro,1799)
  assert.equal(rows.length,Math.ceil(n/10))
  assert.equal(rows.reduce((sum,r)=>sum+r.size,0),n)
  assert.ok(rows.every(r=>r.size<=10&&Math.abs(r.size-rows[0].size)<=1))
 }
 assert.equal(devicesFor(plan('pitch','family',22,'ulica'))[0].watts,10000)
 assert.equal(devicesFor(plan('pitch','family',22))[0].watts,12000)
 assert.equal(ready(plan('pitch','family',41)),false)
})
test('Interior floors and the active apartment support a battery and valid cables',()=>{
 for(const [house,site,levels] of [['family','pitch',[0,1]],['duplex','garden',[0,1]],['apartment','balcony',[2]],['bungalow','flat',[0]]]){
  const p=plan(site,house,2),wx=shellMetrics(p),all=surfaces(p,wx),d=device('solix4')
  assert.deepEqual(insideFloors(p).map(f=>f.id),levels.map(i=>'floor'+i))
  for(const level of levels){
   const face=all['floor'+level],anchor=defaultAnchor(p,face,d)
   assert.ok(anchor.z<0&&anchor.y>=level*2.6)
   const pose=machinePose(face,anchor,d),g={plan:p,cables:[0,0]}
   const points=[new Vector3(1,2.1,1.3),new Vector3(-1,2.1,1.3)]
   const result=wiring(g,wx,points,new Vector3(.8,.9,.09),pose,anchor,d).optimize()
   assert.ok(result.after.complete&&result.after.total>0)
  }
 }
})
test('Indoor devices can be selected, nudged, accepted and restored with or without the planning flag',()=>{
 for(const [house,site,floor] of [['duplex','garden','floor1'],['apartment','balcony','floor2'],['bungalow','flat','floor0']]){
  for(const dev of ['hms','hms4','solix4']){
   const p=plan(site,house,2),d=device(dev)
   if(dev!=='hms4')delete p.flow
   const faces=surfaces(p),g={phase:'deviceXY',plan:p,dev,loc:null,cables:[0,0]}
   // Use real plan geometry and the workshop controls, without drawing a scene.
   const atelier={faces,get activeFace(){return faces[g.custom?.face]},
    chooseFace(id){g.custom=findPlacement(p,faces[id],d,defaultAnchor(p,faces[id],d),footprint,faces)},
    shiftDevice(u,v){g.custom=deviceAnchor(p,this.activeFace,d,u,v,g.custom.yaw)},
    fieldIssue(){return placementIssue(p,g.custom,d,footprint,faces)}}
   const ui=makeAtelierUI({current:()=>g,w:{atelier,follow(){}},checkpoint(){},
    phase:step=>g.phase=step,tell:message=>assert.fail(message)})
   ui.change({dataset:{ui:'face'},value:floor})
   const initial=g.custom
   assert.equal(initial.face,floor)
   assert.ok(ui.controls('dshift','3'))
   assert.ok(Math.abs(g.custom.x-initial.x-.1)<.001)
   assert.ok(ui.controls('useXY'))
   assert.deepEqual([g.phase,g.loc,g.custom.face],['wire',3,floor])
   const copy=JSON.parse(JSON.stringify(g.custom))
   assert.deepEqual(normalizeDevice(p,faces,copy,d),g.custom)
   const pose=machinePose(faces[floor],copy,d)
   const modules=[new Vector3(1,2.1,1.3),new Vector3(-1,2.1,1.3)]
   const {after}=wiring(g,shellMetrics(p),modules,new Vector3(.8,.9,.09),pose,copy,d).optimize()
   assert.ok(after.complete&&after.dc.every(m=>m>0)&&after.net>0)
   assert.ok(quote(p,dev,after))
  }
 }
})
test('Forty modules connect to four terminals. The budget limits a paid order.',()=>{
 const p=plan('pitch','family',40),wx=shellMetrics(p),d=device('hit20'),face=surfaces(p,wx).floor0
 const at=defaultAnchor(p,face,d),pose=machinePose(face,at,d)
 const g={plan:p,phase:'order',planning:true,dev:d.id,cables:Array(40).fill(0)}
 const points=p.layout.map(({u,v})=>{
  const rise=p.depth/2+.24+v
  return new Vector3(u,wx.dh+rise*Math.sin(wx.al)+.1,.5-rise*Math.cos(wx.al))
 })
 const info=wiring(g,wx,points,new Vector3(.8,.9,.09),pose,at,d).optimize()
 assert.equal(new Set(info.plan.cables).size,4)
 assert.equal(p.budget,50000)
 const offer=quote(p,d.id,info.after)
 assert.equal(offer.cuts.length,4)
 assert.equal(offer.items.find(item=>item.sku==='31002').qty,8)
 assert.ok(offer.items.reduce((s,x)=>s+(x.metres||0)*x.qty,0)>=info.after.pv)
 assert.equal(offer.items.find(item=>item.group===2).price,1899)
 assert.ok(offer.left>=0)
 g.offer={...offer,checked:true};assert.ok(pay(g))
 p.budget=200;g.offer={...quote(p,d.id,info.after),checked:true}
 assert.ok(g.offer.left<0);assert.equal(pay(g),false)
})
const c=()=>{
 const p=plan('pitch','family',4)
 return config({plan:p,dev:'solix4',built:p.layout})
}
test('A battery keeps its backup reserve while connected and makes it available on a power cut',()=>{
 const base={...c(),mode:'backup'},s=newOperation(base),meter=liveMeter(base,s)
 s.stored=.8*base.kwh
 meter.advance(30);assert.equal(s.stored,.8*base.kwh)
 s.fault='outage'
 assert.ok(meter.read().runtime>0)
 meter.advance(30);assert.ok(s.stored<.8*base.kwh)
})
test('Forward-only meter keeps energy balanced after reload, faults, load changes, hail and snow',()=>{
 const base=c(),start=newOperation(base),first=liveMeter(base,start)
 first.advance(44*1440)
 assert.equal(start.days+1,45);assert.equal(start.fault,'wifi');assert.ok(!start.paused)
 assert.ok(!reportIncident(start,'outage'))
 const s=JSON.parse(JSON.stringify(start)),meter=liveMeter(base,s)
 assert.ok(reportIncident(s,'wifi'))
 meter.advance(45*1440+18*60)
 assert.equal(s.days+1,90);assert.equal(s.fault,'outage')
 assert.ok(meter.read().runtime>0)
 const grid=s.grid
 toggleAppliance(s,'kettle')
 assert.equal(meter.read().runtime,0)
 meter.advance(359)
 assert.equal(s.grid,grid);assert.ok(s.shortfall>0)
 assert.ok(reportIncident(s,'outage'))
 toggleAppliance(s,'kettle')
 const until=(day,hr)=>meter.advance((day-1-s.days)*1440+hr*60-s.minute)
 until(149,15)
 assert.equal(s.notice.key,'hail');assert.equal(meter.read().factor,1)
 until(206,3)
 assert.equal(s.notice.key,'snow');assert.equal(meter.read().factor,.85)
 until(207,3);assert.ok(Math.abs(meter.read().factor-.925)<1e-8)
 until(208,3);assert.equal(s.notice,null);assert.equal(meter.read().factor,1)
 until(278,8);assert.equal(s.notice.key,'fog');assert.equal(meter.read().factor,.65)
 until(278,12);assert.equal(meter.read().factor,1)
 until(334,12);assert.equal(s.notice.key,'shade');assert.equal(meter.read().factor,.88)
 until(334,15);assert.equal(meter.read().factor,1)
 assert.deepEqual(s.events.map(e=>e.day),[43,90,119,149,206,242,278,334])
 assert.ok(reportIncident(s,'app')&&reportIncident(s,'api'))
 until(409,0);assert.equal(s.fault,'wifi')
 const eventGaps=s.events.slice(1).map((e,i)=>e.day-s.events[i].day)
 assert.ok(eventGaps.every(d=>d>=28&&d<=90))
 assert.ok(s.used>0&&s.stored>=0&&s.stored<=base.kwh)
 assert.ok(Math.abs(s.load-s.used-s.grid-s.shortfall)<1e-6)
 assert.ok(Math.abs(s.ac+newOperation(base).stored-s.used-s.feed-s.loss-s.stored)<1e-6)
})
