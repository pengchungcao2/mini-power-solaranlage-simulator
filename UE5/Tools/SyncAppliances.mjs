// node UE5/Tools/SyncAppliances.mjs [--check]
// Reuse the Web models in UE without parsing JSON or loading files in game.
import {readFileSync,writeFileSync} from 'node:fs'
import assert from 'node:assert/strict'
import {applianceGroups,furniture,makeItem,maxWatts} from '../../src/room-plan.js'
import {applianceModel} from '../../src/appliance-models.js'

const groups=Object.values(applianceGroups),all=groups.flat()
// These IDs are permanent. Two sources changing in the same order must
// never silently renumber an existing device or a previously exported load.
const legacy=[
 'fridge tv dish washer lamp oven pc fan dryer',
 'kettle microwave toaster coffee blender rice fryer freezer hob',
 'laptop monitor printer router phone tablet shredder nas desklight',
 'console stereo projector radio speaker aquarium sewing treadmill piano',
 'hairdryer shaver toothbrush iron vacuum robot instant boiler straightener',
 'aircon purifier humidifier dehumidifier heater heatpump wallbox ebike pump'
].join(' ').split(' ')
assert.deepEqual(all.slice(0,legacy.length),legacy)
assert.deepEqual(all.slice(9),['kettle',...Object.keys(furniture).slice(Object.keys(furniture).indexOf('side')+1).filter(id=>furniture[id][1])])
assert.ok(groups.length<=10&&groups.every(group=>group.length===9))
assert.equal(new Set(all).size,all.length)
const banner='// Generated from src/appliance-{catalogue,models}.js by UE5/Tools/SyncAppliances.mjs.\n'
let table=banner+'#ifdef SOLAR_APPLIANCE_GROUP\n',shapes=banner,parts=[],offsets=[0]
for(const name of Object.keys(applianceGroups))table+='SOLAR_APPLIANCE_GROUP('+JSON.stringify(name)+')\n'
table+='#else\n'
const colours=n=>'0x'+n.toString(16).padStart(6,'0')
const line=p=>p.map((n,i)=>i===7||i===8?colours(n):Math.round(n*1000)/1000).join(',')

// Bound every primitive, including each end disk of a slanted cylinder.
function envelope(p,axis){
 const lo=p[axis],hi=p[axis+3]
 if(p[0]!==3)return [lo-hi/2,lo+hi/2]
 const length=Math.hypot(p[4]-p[1],p[5]-p[2],p[6]-p[3])
 const r=p[9]*.5*Math.sqrt(Math.max(0,1-((hi-lo)/length)**2))
 return [Math.min(lo,hi)-r,Math.max(lo,hi)+r]
}
// UE draws rounded Web cabinets (4) as boxes, including their buried
// faces. Shared planes on those boxes crawl in the orbit camera. Seat
// the backing in 1 mm steps below later trim. Never grow a footprint
// or move a contact face that only touches its neighbour from outside.
function seatTrim(model){
 const boxes=model.filter(p=>p[0]===0||p[0]===4)
 for(let i=boxes.length-2;i>=0;i--){
  const body=boxes[i]
  const overlaps=trim=>[1,2,3].every(a=>Math.abs(body[a]-trim[a])<(body[a+3]+trim[a+3])*.5-.001)
  const trims=boxes.slice(i+1).filter(t=>(t[7]!==body[7]||t[8]!==body[8])&&overlaps(t))
  for(const a of [1,2,3])for(const side of [-1,1]){
   const plane=p=>p[a]+side*p[a+3]*.5
   while(trims.some(t=>Math.abs(plane(body)-plane(t))<=.001&&overlaps(t))){
    assert.ok(body[a+3]>.03,'Cannot recess thin appliance face')
    const inset=Math.min(.1,body[a+3]*.1)
    body[a]-=side*inset*.5
    body[a+3]-=inset
   }
  }
 }
}
for(const id of all.slice(9)){
 assert.match(id,/^[a-zA-Z_][a-zA-Z0-9_]*$/)
 const [name,watts,width,depth]=furniture[id]
 const {from,to}=makeItem(id)
 assert.ok(watts>0&&watts<=maxWatts&&Number.isInteger(watts))
 const model=applianceModel(id,width,depth)
 seatTrim(model)
 assert.ok(model.some(p=>p[8]),'Missing live indicator for '+id)
 let height=0
 for(const p of model){
  assert.ok(p.length===10&&[0,1,2,3,4].includes(p[0]),'Unsupported shape for '+id)
  assert.ok(p[0]===3?p[9]>0:p.slice(4,7).every(n=>n>0),'Empty geometry for '+id)
  const [l,r]=envelope(p,1),[b,t]=envelope(p,2),[back,front]=envelope(p,3)
  assert.ok(p.every(Number.isFinite)&&l>=-width/2&&r<=width/2&&b>=-1e-6&&back>=-depth/2&&front<=depth/2,
   id+' outside its footprint '+JSON.stringify({p,l,r,b,t,back,front}))
  height=Math.max(height,Math.ceil(t))
 }
 table+='SOLAR_APPLIANCE('+[id,JSON.stringify(name),watts,Math.floor(from/60),Math.floor(to/60),from%60,to%60,width,depth,height].join(',')+')\n'
 parts.push('    // '+id+'\n'+model.map(p=>'    {'+line(p)+'},').join('\n'))
 offsets.push(offsets.at(-1)+model.length)
}
table+='#endif\n'
shapes+='struct RoomPart { int form; double x,y,z,w,h,d; int colour,lit; double diameter; };\n'
shapes+='static constexpr RoomPart Pieces[]={\n'+parts.join('\n')+'\n};\n'
shapes+='static constexpr int Bounds[]={'+offsets.join(',')+'};\n'
for(const [name,data] of [['SolarAppliances.inl',table],['SolarApplianceParts.inl',shapes]]){
 const path=new URL('../Source/Solarwerk/'+name,import.meta.url)
 if(process.argv.includes('--check'))assert.ok(readFileSync(path,'utf8').replaceAll('\r\n','\n')===data,'Stale '+name)
 else writeFileSync(path,data)
}
console.log(all.length+' appliances, '+offsets.at(-1)+' parts checked across '+parts.length+' shared models')
