import test from 'node:test'
import assert from 'node:assert/strict'
import catalog from '../src/lab-catalog.json' with {type:'json'}
import {normalize,defaultLab,loadItem} from '../src/lab-project.js'
import {compare} from '../src/lab-energy.js'
import {projectFor,copyThree,removeLoad} from '../src/lab-variation.js'
import {playback} from '../src/lab-playback.js'
import {candidate,freshBench} from '../src/lab-bench.js'
const near=(a,b)=>assert.ok(Math.abs(a-b)<1e-7,a+' != '+b)
test('Drei identische Abbilder, danach nur B und ein einzelnes Modul ändern',()=>{
 const p=freshBench()
 p.rigs=copyThree(p.rigs)
 const before=compare(p,catalog)
 p.rigs[1].study={azimuth:54,reserve:65,panels:[{index:1,shade:.89}],home:[{index:1,type:'tv',mode:'on',w:200}]}
 const q=normalize(JSON.parse(JSON.stringify(p)),catalog)
 const {runs}=compare(q,catalog)
 for(const i of [0,2])assert.deepEqual(before.runs[1].year,runs[i].year)
 assert.ok(runs[1].year.load>runs[0].year.load)
 assert.ok(runs[1].field[1]<runs[0].field[1])
 assert.equal(q.panels[1].shade,0)
 const c=candidate(q,1,'hb4020ac')
 assert.deepEqual(c.study,q.rigs[1].study)
 c.study.home[0].w=17
 assert.equal(projectFor(q,q.rigs[1]).home[1].w,200)
 removeLoad(q,0)
 assert.equal(q.rigs[1].study.home[0].index,0)
 assert.equal(projectFor(q,q.rigs[1]).home[0].type,'tv')
 assert.equal(projectFor(q,q.rigs[1]).home[0].w,200)
})
test('Eingaben aus dem Spiel bleiben isoliert, auch bei unbekannten Feldern',()=>{
 const p=defaultLab(catalog)
 p.rigs[1].study={weather:'clear',rate:12,home:[{index:1,type:'pc',mode:'on'}],panels:[{index:30,wp:1},{index:0,shade:95}],tilt:97}
 const q=normalize({...p,rigs:undefined,origin:'UE5'},catalog)
 assert.equal(q.rigs[1].route,'ac')
 assert.equal(normalize(p,catalog).rigs[1].study,undefined)
})
test('Jahresgrenze, 105120 Schritte je Variante, DWD, Zähler und Stromausfall',()=>{
 const p=normalize({...freshBench(),weather:'dwd2024',incident:'outage',profile:'ops2016',standby:4,tariff:.08},catalog)
 p.rigs[1].study={tilt:75,shadow:32,night:50}
 p.rigs[2].study={azimuth:-90,panels:[{index:0,wp:340,shade:.2}]}
 const {runs}=compare(p,catalog)
 for(const [i,r] of runs.entries()){
  const screen=playback(p,i,r),e=r.year
  let prev=0
  for(let day=0;day<365;day++){
   for(let j=0;j<288;j++){
    const f=screen.at(day,j)
    near(f.perPanel.reduce((s,n)=>s+n,0),f.trace.available)
    near(f.euros-prev,f.savedPerHour/12)
    prev=f.euros
    near(f.sun.x**2+f.sun.y**2+f.sun.z**2,1)
    if(day===318&&j>=216&&j<264){near(f.savedPerHour,0);near(f.trace.grid,0)}
   }
  }
  const last=screen.at(364,287)
  near(last.euros,e.euros);near(last.used,r.self);near(last.pv,e.solar-e.derate)
  near(last.grid,e.grid);near(last.bill,e.grid*p.rate-e.feed*p.tariff)
  near(last.feed,e.feed);near(last.load,e.load)
  near(screen.at(0,0).euros,screen.at(0,0).savedPerHour/12)
 }
})