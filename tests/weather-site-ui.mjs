import test from 'node:test'
import assert from 'node:assert/strict'
import {nearestSite,weatherSite,siteSelect,weatherSource} from '../src/weather-site-ui.js'
import {WEATHER_SITES} from '../src/energy.js'
import {defaultPlan} from '../src/rules.js'
import {ensure} from '../src/layout.js'
import {readSaveFile,saveFile} from '../src/game-transfer.js'
import {defaultLab,normalize} from '../src/lab-project.js'
import catalog from '../src/lab-home-catalog.js'

test('two preset groups with 27 distinct city IDs, ranked Europe and stable city matches',()=>{
 const html=siteSelect('hamburg','')
 assert.equal((html.match(/<optgroup/g)||[]).length,2)
 const groups=html.split('<optgroup').slice(1).map(block=>Array.from(block.matchAll(/value="([^"]+)"/g),x=>x[1]))
 assert.deepEqual(groups[0],WEATHER_SITES.slice(0,10).map(p=>p.id))
 assert.deepEqual(groups[1],WEATHER_SITES.slice(0,27).filter(p=>p.rank>0).sort((a,b)=>a.rank-b.rank).map(p=>p.id))
 assert.equal(groups[1].length,20)
 assert.equal(new Set(groups.flat()).size,27)
 assert.equal((html.match(/ selected/g)||[]).length,1)
 for(const site of WEATHER_SITES.slice(0,27)){
  assert.equal(nearestSite(site.lat,site.lon).site.id,site.id)
  assert.equal(nearestSite(site.lat,site.lon).km,0)
 }
 assert.equal(weatherSource({city:'berlin'}),'NASA POWER 2021–2025')
 assert.equal(weatherSource({city:'berlin'},false),'DWD 2005–2024')
 assert.equal(weatherSource({city:'paris'},false),'NASA POWER 2021–2025')
})

test('46 columns by 37 rows, with all grid centers and outer edges included',()=>{
 assert.equal(WEATHER_SITES.length,1738)
 for(let i=0;i<1702;i++){
  const id='eu'+String(i+1).padStart(4,'0')
  const lat=70.5-Math.floor(i/46),lon=-10.5+i%46
  const site=weatherSite(id)
  assert.equal(WEATHER_SITES[27+i].id,id)
  assert.equal(site.name,'EU '+id.slice(2))
  assert.ok(Math.abs(site.lat-lat)<1e-8&&Math.abs(site.lon-lon)<1e-8,id)
  const match=nearestSite(lat,lon)
  if(match.site.id!==id){
   assert.ok(match.km<=5&&!match.site.id.startsWith('eu'))
   assert.equal(nearestSite(lat+.1,lon).site.id,id)
  }
  assert.equal((siteSelect(id,'').match(/<option /g)||[]).length,31)
 }
 for(const [lat,lon,id] of [[71,-11,'eu0001'],[71,35,'eu0046'],[34,-11,'eu1657'],[34,35,'eu1702'],
  [70,-10,'eu0048'],[70.00001,-10.00001,'eu0001'],[70.00001,-10,'eu0002'],[70,-10.00001,'eu0047'],
  [35,34,'eu1702'],[35.00001,33.99999,'eu1655'],[52.5649,13.405,'berlin'],[52.5651,13.405,'eu0853']]){
  assert.equal(nearestSite(lat,lon)?.site.id,id)
 }
 for(const [lat,lon] of [[71.01,0],[33.99,0],[35,-11.01],[35,35.01],[NaN,0],[0,Infinity],[0,0]])assert.equal(nearestSite(lat,lon),null)
})

test('nine outer regions use inclusive bounds outside the main grid only',()=>{
 const regions=WEATHER_SITES.slice(1729)
 assert.deepEqual(regions.map(site=>site.id),['azores','madeira','canarias','guadeloupe','martinique','saintmartin','guyane','mayotte','reunion'])
 for(const {id,lat,lon,bounds:[south,north,west,east]} of regions){
  assert.equal(nearestSite(lat,lon)?.site.id,id)
  assert.equal(nearestSite(lat,lon).km,0)
  for(const a of [south,north])for(const b of [west,east]){
   const match=nearestSite(a,b)
   assert.equal(match?.site.id,id)
   assert.ok(match.km>0&&Number.isFinite(match.km))
  }
  for(const [a,b] of [[south-.0001,lon],[north+.0001,lon],[lat,west-.0001],[lat,east+.0001]]){
   assert.equal(nearestSite(a,b),null,id)
  }
  assert.ok(siteSelect(id,'').includes('<option data-grid selected value="'+id+'">'))
  assert.equal(weatherSource({city:id}),'NASA POWER 2021–2025')
 }
})

test('city, grid and outer region IDs survive game save and lab project import. Unsupported DWD years fall back to auto',async()=>{
 const plan=defaultPlan('garden')
 ensure(plan)
 const game={phase:'layout',plan}
 const lab=defaultLab(catalog)
 for(const [i,{id}] of WEATHER_SITES.entries()){
  plan.city=id
  const imported=await readSaveFile(saveFile('free',{game,saved:12345}),'free')
  assert.equal(imported.game?.plan.city,id)
  const p=normalize({...lab,city:id,weather:'dwd2022'},catalog)
  assert.equal(p.city,id)
  assert.equal(p.weather,i<3?'dwd2022':'normal')
 }
})
