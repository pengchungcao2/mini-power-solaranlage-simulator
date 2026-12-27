import test from 'node:test'
import assert from 'node:assert/strict'
import {languages,dictionary,languagePicker} from '../src/languages.js'

test('Language order and selector match the published locale list',()=>{
 assert.deepEqual(languages.map(x=>x[0]),['de','en','da','es','fr','hu','it','nl','pl','pt-PT','ro','uk'])
 const html=languagePicker()
 for(const [code,name] of languages)assert.ok(html.includes('lang="'+code+'" value="'+code+'"'+(code==='de'?' selected':'')+'>'+name+'</option>'))
})
test('Exact text precedes numbered templates, with whitespace and brands preserved',()=>{
 const d=dictionary([
  ['Neu {0}','New {0}'],['Neu 1','First'],['MINI POWER','Wrong'],
  ['{0} von {1} Modulen','Out of {1} modules, {0}'],['{0} und {0}','Repeated {0}'],
  ['Grafik · {0}','Graphics · {0}'],['Titel','Title','Titel da'],['Mini Power ↗','Wrong']
 ])
 assert.equal(d.translate('Neu 2'),'Neu 2')
 d.use('en')
 assert.equal(d.translate('Neu 1'),'First')
 assert.equal(d.translate(' \nNeu 2\t'),' \nNew 2\t')
 assert.equal(d.translate('Neu Anker SOLIX $&'),'New Anker SOLIX $&')
 assert.equal(d.translate('2 von 12 Modulen'),'Out of 12 modules, 2')
 assert.equal(d.translate('MINI POWER'),'MINI POWER')
 assert.equal(d.translate('Mini Power ↗'),'Mini Power ↗')
 assert.equal(d.translate('Titel · Anker SOLIX · 2,00 kWh'),'Title · Anker SOLIX · 2,00 kWh')
 assert.equal(d.translate('A und B'),'A und B')
 assert.equal(d.translate('A und A'),'Repeated A')
 assert.equal(d.translate('Grafik · 2D-Plan'),'Graphics · 2D-Plan')
 d.use('da')
 assert.equal(d.translate('Titel'),'Titel da')
 assert.equal(d.translate('Neu 2'),'Neu 2')
 d.use('bogus')
 assert.equal(d.translate('Titel'),'Titel')
})
test('Changing the active locale after thousands of live updates clears previous results',()=>{
 const d=dictionary([['Tag {0} von {1}','Day {0} of {1}','Dag {0} af {1}']])
 d.use('en')
 for(let i=1;i<=5000;i++)assert.equal(d.translate('Tag '+i+' von 5000'),'Day '+i+' of 5000')
 d.use('da')
 assert.equal(d.translate('Tag 5000 von 5000'),'Dag 5000 af 5000')
})

test('Live captions translate nested UI fragments, preserving models and numeric data',()=>{
 const d=dictionary([['Anlage {0}','System {0}'],['AC-Grenze {0} W ändern','Adjust {0} W AC limit'],
  ['{0} × Mittelklemme','{0} × middle clamp'],['{0} × Endklemme','{0} × end clamp'],
  ['Grafik · {0}','Graphics · {0}'],['Maximal','Maximum']])
 d.use('en')
 assert.equal(d.translate('Anlage B · AC-Grenze 800 W ändern'),'System B · Adjust 800 W AC limit')
 assert.equal(d.translate('2 × Mittelklemme · 4 × Endklemme'),'2 × middle clamp · 4 × end clamp')
 assert.equal(d.translate('Grafik · Maximal'),'Graphics · Maximum')
 assert.equal(d.translate('Anlage A / Hoymiles HMS-800-2WB | 2,35 kWh'),'System A / Hoymiles HMS-800-2WB | 2,35 kWh')
})
