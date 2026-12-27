import test from 'node:test'
import assert from 'node:assert/strict'
import {defaultPlan} from '../src/rules.js'
import {ensure,position,attachNearest,problems,addPanel,footprint,totals,gap,rowGap,regular} from '../src/layout.js'
const near=(x,y)=>assert.ok(Math.abs(x-y)<1e-7,x+' != '+y)
test('Free placement joins a rotated row or column on either side, with free fine movement and no reordering',()=>{
 for(const id of ['garden','flat'])for(let yaw=0;yaw<360;yaw+=15){
  const p={...defaultPlan(id),count:2,width:11,depth:10}
  const [a,b]=ensure(p)
  Object.assign(a,{u:.062,v:.1,yaw})
  b.yaw=yaw
  const d=footprint(p,a),x=d.w+gap(p),y=d.v+rowGap(p)
  for(const sign of [-1,1])for(const [du,dv] of [[x*d.c,x*d.s],[-y*d.s,y*d.c]]){
   const u=a.u+sign*du,v=a.v+sign*dv
   assert.equal(position(p,1,u+.09,v-.08,true).bad.size,0)
   near(b.u,u);near(b.v,v)
   position(p,1,u+.09,v-.08,false)
   assert.ok(Math.hypot(b.u-u,b.v-v)>.1)
   assert.ok(attachNearest(p,1,true));near(b.u,u);near(b.v,v)
  }
  assert.ok(addPanel(p,a.model,0));assert.equal(p.layout[2].yaw,yaw);assert.equal(problems(p).bad.size,0)
 }
})
test('Special mounting hardware and compatible rails keep their seams, others stay independent',()=>{
 for(const [id,tilt,expected] of [['balcony',90,.12],['balcony',60,.02],['fence',90,.04],['wall',75,.02],['pitch',30,.022]]){
  const p={...defaultPlan(id),count:2,width:9,depth:6,tilt}
  const [a,b]=ensure(p),du=b.u-a.u
  near(du-footprint(p,a).w,expected)
  position(p,1,b.u+.124,.02);near(b.u-a.u,du);near(a.v,b.v)
  position(p,1,b.u+.27,.04);near(b.u-a.u,du+.27)
  assert.ok(attachNearest(p,1,true));near(b.u-a.u,du)
  if(id==='pitch')assert.equal(totals(p).mid,2)
 }
})
test('40-panel field stays straight, the short row is flush, a missing slot can be closed from either side',()=>{
 const p={...defaultPlan('pitch'),model:'joly',width:13,depth:10,count:40}
 p.layout=regular(p,11)
 const a=p.layout[33],b=p.layout[0]
 near(a.u,b.u)
 near((b.v-a.v)/3-footprint(p,b).v,.022)
 assert.equal(totals(p).mid,72)
 for(let i=0;i<40;i++){
  const {u,v}=p.layout[i]
  position(p,i,u+.071,v+.04)
  near(p.layout[i].u,u);near(p.layout[i].v,v)
  assert.equal(problems(p).bad.size,0)
 }
})
test('A blocked nearest spot may never overlap another panel or leave the active face',()=>{
 const p={...defaultPlan('balcony'),count:3,tilt:60,width:8}
 const [a,b,c]=ensure(p),held={...b}
 position(p,2,b.u+.003,b.v+.003)
 assert.deepEqual(b,held)
 assert.ok(problems(p).bad.size)
 assert.ok(attachNearest(p,2,true))
 assert.equal(problems(p).bad.size,0)
 near(Math.min(Math.abs(a.u-c.u),Math.abs(b.u-c.u)),footprint(p,a).w+.02)
})

test('The first module in a fifth row snaps diagonally without adding a middle clamp',()=>{
 const p={...defaultPlan('pitch'),model:'ulica',width:12.15,depth:12,count:40}
 p.layout=regular(p,10)
 const a=p.layout[39],col=a.u,v=a.v,step=footprint(p,a).v+rowGap(p)
 const mid=totals(p).mid
 assert.equal(position(p,39,col-.02,v-step+.09,true).bad.size,0)
 near(a.u,col);near(a.v,v-step)
 assert.equal(totals(p).mid,mid-2)
 assert.equal(position(p,39,col,v-.07,true).bad.size,0)
 near(a.u,col);near(a.v,v)
 assert.equal(totals(p).mid,mid)
})
