import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {applianceModel} from '../src/appliance-models.js'
import {applianceGroups,furniture,isOn,makeItem,watts} from '../src/room-plan.js'

const groups=Object.values(applianceGroups)
const added=groups.slice(6,9).flat()
test('Old Web and UE appliance numbers are stable, including legacy charging',()=>{
 const previous=[
  'fridge tv dish washer lamp oven pc fan dryer',
  'kettle microwave toaster coffee blender rice fryer freezer hob',
  'laptop monitor printer router phone tablet shredder nas desklight',
  'console stereo projector radio speaker aquarium sewing treadmill piano',
  'hairdryer shaver toothbrush iron vacuum robot instant boiler straightener',
  'aircon purifier humidifier dehumidifier heater heatpump wallbox ebike pump'
 ]
 assert.deepEqual(groups.slice(0,6).map(row=>row.join(' ')),previous)
 assert.deepEqual(furniture.wallbox,['Wallbox',11000,60,46,12.5,14])
 assert.equal(new Set(added).size,27)
 assert.deepEqual(Object.keys(furniture).slice(Object.keys(furniture).indexOf('pump')+1).slice(0,27),added)
})
test('All new models touch the floor, fit inside their placement footprint and have a live indicator',t=>{
 let pieces=0
 const models=new Set()
 for(const type of added){
  const [,,width,depth]=furniture[type]
  const parts=applianceModel(type,width,depth)
  let floor=Infinity
  for(const p of parts){
   pieces++
   assert.ok(p.every(Number.isFinite),type)
   const length=Math.hypot(p[4]-p[1],p[5]-p[2],p[6]-p[3])
   for(const axis of [1,2,3]){
    const a=p[axis],b=p[axis+3]
    // The projected radius of the two perpendicular end caps shrinks
    // along the direction of a tilted cylinder.
    const radius=p[0]===3?p[9]/2*Math.sqrt(Math.max(0,1-((b-a)/length)**2)):b/2
    const lo=(p[0]===3?Math.min(a,b):a)-radius
    const hi=(p[0]===3?Math.max(a,b):a)+radius
    if(axis===2)floor=Math.min(floor,lo)
    else assert.ok(Math.max(-lo,hi)<=(axis===1?width:depth)/2+1e-6,type)
   }
  }
  assert.ok(Math.abs(floor)<1e-6,type)
  assert.ok(parts.some(p=>p[8]),type)
  models.add(JSON.stringify(parts))
 }
 assert.equal(models.size,added.length)
 t.diagnostic(pieces+' model parts across '+models.size+' appliances')
})
test('Each documented example agrees with the actual daily schedule after a save, including midnight and 24 hours',()=>{
 const notes=readFileSync(new URL('../research/garage27/devices.md',import.meta.url),'utf8')
 const rows=notes.split(/\r?\n/).filter(line=>line.startsWith('| ')&&line.includes('](https://'))
 assert.equal(rows.length,added.length)
 const clock=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')
 for(const [index,type] of added.entries()){
  const [,name,wattsText,time,duration,wh]=rows[index].split('|').map(s=>s.trim())
  const a=JSON.parse(JSON.stringify(makeItem(type,0,0)))
  assert.equal(name,furniture[type][0])
  assert.equal(watts(a),Number(wattsText))
  assert.equal(clock(a.from)+'–'+clock(a.to||1440),time)
  assert.equal(isOn({active:[],minute:a.from},a),false)
  a.program=true
  let minutes=0
  for(let minute=0;minute<1440;minute++)minutes+=Number(isOn({minute},a))
  assert.equal(minutes,Number(duration),type)
  assert.ok(Math.abs(watts(a)*minutes/60-Number(wh.replace(',','.')))<.005,type)
 }
})
