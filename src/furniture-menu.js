// Both the opening plan and the working household expose the same choices.
// "Möbel" is a filter, not an extra group of duplicated inventory entries.
import {furniture,applianceGroups} from './room-plan.js'
import {decorGroups} from './decor-catalogue.js'

const decorTypes=Object.values(decorGroups).flat()
const devices=Object.values(applianceGroups).flat()
const groups={...decorGroups,...applianceGroups}
export const menuGroups={Möbel:decorTypes,...groups}

export function groupOptions(current,all=false){
 const one=(key,title=key)=>'<option value="'+key+'"'+(key===current?' selected':'')+'>'+title+'</option>'
 return (all?one('','Alle · '+devices.length+' Geräte + '+decorTypes.length+' Möbel'):'')+
  '<optgroup label="Einrichtung">'+one('Möbel','Möbel ('+decorTypes.length+')')+Object.keys(decorGroups).map(k=>one(k)).join('')+'</optgroup>'+
  '<optgroup label="Geräte">'+Object.keys(applianceGroups).map(k=>one(k)).join('')+'</optgroup>'
}
const simple=t=>t.toLocaleLowerCase('de-DE').replace(/([aou])e/g,'$1').normalize('NFD').replace(/\p{M}/gu,'').replaceAll('ß','ss')
const aliases={wc:'Toilette',vanity:'Waschbecken',sofa:'Couch',tvBench:'Fernsehschrank',bed:'Doppelbett',green:'Pflanze'}
export function choices(group,query=''){
 const terms=simple(query.trim()).split(/\s+/)
 if(!terms[0])return group==='Möbel'?Object.entries(decorGroups):group?[[group,groups[group]]]:Object.entries(groups)
 return Object.entries(groups).map(([label,ids])=>[label,ids.filter(id=>{
  const haystack=simple(furniture[id][0]+' '+label+' '+(aliases[id]||''))
  return terms.every(t=>haystack.includes(t))
 })]).filter(([,ids])=>ids.length)
}
