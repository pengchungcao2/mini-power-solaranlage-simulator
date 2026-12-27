import test from 'node:test'
import assert from 'node:assert/strict'
import {evMinimum,evMaximum,evModes,normalizeEV,makeEV} from '../src/ev-charge.js'

const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-8,x+' != '+y)
const car=ev=>makeEV({enabled:true,...ev})

test('Old plans remain disabled. Input bounds do not silently raise a low power limit.',()=>{
 assert.equal(makeEV(),null)
 assert.equal(makeEV({enabled:'true'}),null)
 const clean=normalizeEV({initial:115,target:-4,capacity:NaN,leave:451,back:1439,mode:'unknown',limit:22000})
 assert.deepEqual([clean.initial,clean.target,clean.capacity,clean.leave,clean.back,clean.mode,clean.limit],
  [100,0,60,450,1435,'reserve',3680])
 assert.deepEqual(normalizeEV(clean),clean)
 assert.equal(normalizeEV({phases:3}).limit,11000)
 for(const [phases,min,max] of [[1,1380,3680],[3,4140,22000]]){
  assert.equal(evMinimum(phases),min)
  assert.equal(evMaximum(phases),max)
  assert.equal(car({phases,limit:min-1,mode:'fixed'}).step(0,0,0,11000).w,0)
  const solar=car({phases,limit:max,mode:'solar'})
  for(const w of [0,800,min-1])assert.equal(solar.step(0,0,0,w).w,0)
  const r=solar.step(0,0,0,min)
  near(r.pv,min);near(r.gain,min*.9/12000);near(r.grid,0)
  near(solar.step(0,0,0,50000).w,max)
 }
})

test('An early finish uses only concurrent PV. A vehicle above target is never discharged to the home.',()=>{
 const unit=car({mode:'fixed',capacity:10,initial:49,target:50,eff:100,limit:2400})
 const run=()=>unit.step(0,0,unit.initial,800)
 const r=run()
 assert.deepEqual(r,run())
 near(r.power,2400);near(r.fraction,.5)
 near(r.w,1200);near(r.pv,400);near(r.grid,800)
 near(r.gain,.1);near(r.soc,5)
 const full=unit.step(0,1,7,800)
 near(full.soc,7);near(full.w,0)
})

test('Overnight commute belongs to the departure date, including Friday into Saturday',()=>{
 const unit=car({mode:'fixed',days:5,leave:1320,back:360,km:50,consumption:18})
 const shift=unit.step(4,264,5,500)
 assert.equal(shift.away,true)
 assert.equal(shift.departure,true)
 near(shift.drive,5);near(shift.unmet,4);near(shift.miss,43)
 near(shift.soc,0);near(shift.w,0)
 assert.equal(unit.step(5,71,0,0).away,true)
 assert.equal(unit.step(5,72,0,0).w,3680)
 assert.equal(unit.step(5,264,0,0).away,false)
 assert.equal(unit.step(0,0,0,0).away,false)
 const allDay=car({days:1,leave:540,back:540})
 assert.equal(allDay.step(1,107,0,0).away,true)
 assert.equal(allDay.step(1,108,0,0).away,false)
})

test('Top-up starts as late as possible. A cut can prevent the target but creates no free energy.',()=>{
 const unit=car({mode:'reserve',capacity:10,initial:46,target:50,eff:100,limit:2400,leave:15,back:480})
 near(unit.step(0,0,unit.initial,800).w,0)
 near(unit.step(0,0,unit.initial,1600).pv,1600)
 const r=unit.step(0,1,unit.initial,800)
 near(r.w,2400);near(r.pv,800);near(r.grid,1600)
 const last=unit.step(0,2,r.soc,0)
 near(last.soc,5);near(unit.step(0,3,last.soc,0).miss,0)
 const cut=unit.step(0,2,r.soc,10000,true)
 near(cut.w,0);near(cut.soc,r.soc)
 near(unit.step(0,3,cut.soc,0).miss,.2)
 const weekend=car({mode:'reserve',days:5,leave:5,back:480})
 near(weekend.step(5,287,47.5,0).w,0)
 assert.ok(weekend.step(6,287,47.5,0).grid>0)
})

test('Low-price window includes 22:00 and excludes 06:00, even when PV is available',()=>{
 const unit=car({mode:'cheap'})
 for(const [i,on] of [[263,false],[264,true],[287,true],[0,true],[71,true],[72,false]]){
  const r=unit.step(6,i,0,1600)
  assert.equal(r.cheap,on)
  near(r.w,on?3680:0)
  near(r.grid,on?2080:0)
 }
 assert.equal(car({mode:'cheap',cheapFrom:0,cheapTo:0}).step(5,144,0,0).cheap,true)
})

test('Yearly vehicle ledger closes across modes and outage, including underpowered commutes',()=>{
 for(const mode of evModes){
  const unit=car({mode,phases:3,limit:11000,leave:420,back:980})
  let soc=unit.initial,wall=0,pv=0,grid=0,drive=0,loss=0,unmet=0,n=0
  for(let d=0;d<365;d++)for(let t=0;t<288;t++){
   const available=t>=90&&t<190?5500:0
   const cut=d===318&&t>=216&&t<264
   const r=unit.step(d,t,soc,available,cut)
   if(cut||r.away)assert.equal(r.w,0)
   assert.ok(r.soc>=0&&r.soc<=60&&r.pv<=available&&r.grid>=0)
   soc=r.soc;wall+=r.w/12000;pv+=r.pv/12000;grid+=r.grid/12000
   drive+=r.drive;loss+=r.loss;unmet+=r.unmet;n+=Number(r.departure)
  }
  assert.equal(n,261)
  near(wall,pv+grid);near(unit.initial+wall,soc+drive+loss)
  near(drive+unmet,261*7.2)
  const expected={fixed:[0,2108,0,48],solar:[2093+1/3,0,6,40.8],
   reserve:[416,1684,0,40.8],cheap:[0,2108,0,48]}
  ;[pv,grid,unmet,soc].forEach((value,i)=>near(value,expected[mode][i]))
 }
})
