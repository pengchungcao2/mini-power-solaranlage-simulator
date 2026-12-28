import catalog from './lab-catalog.json' with {type:'json'}
import tests from './lab-evidence.json' with {type:'json'}

// Use one documented AC round trip per installed model. The independent
// lab retains its load curves and the full set of measurements.
function storage(id,source,watts){
 const product=catalog.batteries.find(b=>b.id===id)
 const measured=tests.find(t=>t.id===id&&t.metric==='ac'&&t.source===source&&t.watts===watts)
 const cycle=measured.value/100
 return {id,name:product.name,wh:Math.round(product.nominal*1000),watts:product.acOut,
  charge:product.acIn,price:product.price,cents:Math.round(product.price*100),sku:product.sku,
  cycle,eta:Math.sqrt(cycle),source,url:measured.url,testWatts:watts}
}

export const acRetrofits={
 streamac5000:storage('streamac5000','COMPUTER BILD',null),
 sf2400ac:storage('sf2400ac','Energienerds',800),
 sf2400acplus:storage('sf2400acplus','Techtest.org',800),
 // A17E2 factory settings. The 3500 W rating requires a separate circuit
 // and an explicit unlock. Only the live comparison can simulate that.
 // https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank-max-a17e2
 sbmaxac:{...storage('sbmaxac','Energienerds',800),charge:3000,watts:800}
}
const bp=catalog.batteries.find(b=>b.id==='bp7000')
const stacks=Array.from({length:6},(_,packs)=>{
 const base=acRetrofits.sbmaxac
 if(!packs)return base
 const cents=base.cents+packs*Math.round(bp.price*100)
 return {...base,packs,cents,price:cents/100,wh:base.wh+packs*Math.round(bp.nominal*1000),
  name:base.name+' + '+packs+' × BP7000'}
})
export function acStorage(id,packs=0){
 if(id==='sbmaxac'&&Number.isInteger(packs))return stacks[packs]??null
 return packs===0&&Object.hasOwn(acRetrofits,id)?acRetrofits[id]:null
}
