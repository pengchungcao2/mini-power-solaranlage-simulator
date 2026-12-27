import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {dictionary,languages} from '../src/languages.js'
import {readings} from '../src/locale-readings.js'
import lexicon from '../src/lexicon.json' with {type:'json'}
import conclusions from '../src/lab-conclusions.json' with {type:'json'}
import catalogue from '../src/lab-catalog.json' with {type:'json'}
import extensions from '../src/lab-advanced.json' with {type:'json'}

test('The web game and the native client share the storefront language columns and the same captions',()=>{
 const codes=['de','en','da','es','fr','hu','it','nl','pl','pt-PT','ro','uk']
 const native=readFileSync(new URL('../UE5/Source/Solarwerk/SolarLexicon.inl',import.meta.url),'utf8').trimEnd().split(/\r?\n/)
 const columns=readFileSync(new URL('../UE5/Source/Solarwerk/SolarLanguage.h',import.meta.url),'utf8').match(/codes\[\]=\{([^}]+)\}/)[1]
 assert.deepEqual(codes,languages.map(r=>r[0]))
 assert.deepEqual(codes,JSON.parse('['+columns+']'))
 assert.equal(lexicon.length,native.length)
 const keys=new Set()
 const slots=s=>(s.match(/\{\d+\}/g)||[]).sort().join()
 for(const [i,row] of lexicon.entries()){
  const source=row[0],key=source.trim().replace(/\s+/gu,' ')
  assert(!keys.has(key),key)
  keys.add(key)
  assert.equal(row.length,codes.length,source)
  assert.deepEqual(JSON.parse('['+native[i].slice(1,-2)+']'),row)
  for(const s of row){
   assert(s.trim()&&!s.includes('\ufffd')&&!s.includes('\0'),source)
   assert.equal(slots(s),slots(source),source)
  }
 }
 for(const s of ['Einstellungen','Wechselrichter','Spielstände','Freies Spiel','Batterieladung','Sprache','Angebot anfragen','Herausforderung'])assert(keys.has(s),s)
})

test('All language selections leave catalog names intact and reserve free text and product placeholders',()=>{
 const d=dictionary(lexicon)
 const products=new Set(['Huawei SUN2000-12K-MAP0 + LUNA2000-21-S1','NEP BDM-600X','RENEPV 250 W','Tigo TS4-A-O 725 W','Mini Power'])
 for(const section of [catalogue,extensions]){
  for(const group of Object.values(section))if(Array.isArray(group))for(const item of group){
   if(item.name&&item.brand)products.add(item.name)
  }
 }
 assert(products.size>25)
 for(const [code] of languages){
  d.use(code)
  for(const name of products)assert.equal(readings(d.translate(name),name,code),name,code+' '+name)
  const complex='Growatt APX 5.0P-B1 · Einzelmodul'
  assert.equal(d.translate('Wechselrichter · '+complex+' · 800 W'),d.translate('Wechselrichter')+' · '+complex+' · 800 W')
  if(code!=='de')assert.notEqual(d.translate('Einstellungen'),'Einstellungen',code)
 }
})

test('Readings localize decimal places, currency and dates without touching original precision or model codes',()=>{
 const display=(s,l)=>readings(s,s,l)
 assert.equal(display('1.974,86 €','en'),'€1,974.86')
 assert.equal(display('€2,79','en'),'€2.79')
 assert.equal(display('1.974,86 €','fr'),'1\u202f974,86\u00a0€')
 assert.equal(display('2,50 / 3,00 kWh','en'),'2.50 / 3.00 kWh')
 assert.equal(display('24.12.2028 · 16:30','hu'),'2028. 12. 24. · 16:30')
 assert.equal(display('24.12.2028','en'),'24/12/2028')
 assert.equal(display('24.12.2028','nl'),'24-12-2028')
 assert.equal(display('1.000 Wp','de'),'1.000 Wp')
 assert.equal(display('Maxxicharge 5.0 V2','en'),'Maxxicharge 5.0 V2')
 assert.equal(readings('1,000 coins','1.000 Münzen','en'),'1,000 coins')
})

test('Every caption including compound annual comparisons renders with all live fields present',()=>{
 const rows=[...lexicon,...conclusions],d=dictionary(rows)
 const probe=s=>s.replace(/\{(\d+)\}/g,(_,i)=>'4'+i+'6')
 for(const [i,[code]] of languages.entries()){
  d.use(code)
  for(const row of rows){
   assert.equal(row.length,languages.length)
   const source=probe(row[0])
   assert.equal(d.translate(source),probe(row[i]),code+' '+source)
  }
 }
})
