// German numbers in the game data are still the source of truth. Only
// display readings with a recognizable unit, a currency, or a full date.
// Do not treat e.g. "Maxxicharge 5.0 V2" as a decimal or a group of digits.
const dated=/\b(0[1-9]|[12]\d|3[01])\.(0[1-9]|1[0-2])\.((?:19|20|21)\d{2})\b/g
const measured=/(^|[^\p{L}\d.,])(\d{1,3}(?:\.\d{3})+(?:,\d{1,6})?|\d+,\d{1,6}|\d+)(?![\d.,]\d)([ \u00a0\u202f]*€)?/gu
const units=/^\s*(?:(?:kWh|MWh|Wh|kWp|Wp|kW|MW|W|mA|Ah|V|A|kVA|VA|kg|ct|EUR|km|cm|mm|m|h|min|s|Hz|FPS)(?![\p{L}\d])|[%×°]|\/\s*\d)/u
export function readings(output,source,locale){
 if(locale==='de'||!/\d/.test(source)||source.includes('://')||source.includes('@'))return output
 const group=locale==='en'?',':locale==='fr'?'\u202f':['hu','pl','pt-PT','uk'].includes(locale)?'\u00a0':'.'
 let label=output
 if(group!=='.'){
  label=output.replace(measured,(whole,left,num,eur,start)=>{
   const after=output.slice(start+whole.length)
   // Avoid reinterpreting a number that the translator has already localized.
   if(!source.includes(num))return whole
   const prefix=left==='€'||left.trim()===''&&output.slice(0,start).endsWith('€')
   if(!eur&&!prefix&&!units.test(after)&&source.trim()!==num)return whole
   let value=num.replaceAll('.',group)
   if(locale==='en'){
    value=num.split(',').map((x,i)=>i?x:x.replaceAll('.',',')).join('.')
    if(eur)return left+'€'+value
   }
   return left+value+(eur?'\u00a0€':'')
  })
 }
 return label.replace(dated,(all,d,m,y)=>{
  if(!source.includes(all))return all
  if(locale==='hu')return y+'. '+m+'. '+d+'.'
  if(locale==='nl')return d+'-'+m+'-'+y
  if(['en','es','fr','it','pt-PT'].includes(locale))return d+'/'+m+'/'+y
  return all
 })
}
