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
 sf2400acplus:storage('sf2400acplus','Techtest.org',800)
}
export const acStorage=id=>Object.hasOwn(acRetrofits,id)?acRetrofits[id]:null
