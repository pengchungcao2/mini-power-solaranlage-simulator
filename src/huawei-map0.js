import catalog from './lab-catalog.json' with {type:'json'}

// Use the very same product, price and efficiency records as the bench.
// The "b" suffix means a single C1 tower with 1–3 LUNA2000-7-E1 modules.
// https://solar.huawei.com/de/products/sun2000-5-12k-map0/specs/
// https://solar.huawei.com/de/products/LUNA2000-7-14-21-S1/specs/
const discharge={5:5500,6:6600,8:8800,10:11000,12:12000}
const towers=[null,...[7,14,21].map(k=>catalog.batteries.find(b=>b.id==='luna'+k+'s1'))]
export const map0Devices=Object.keys(discharge).flatMap(kw=>{
 const inv=catalog.inverters.find(row=>row.id==='sun'+kw+'map0')
 const inverterId='huawei'+kw+'map0'
 return towers.map((battery,s1Modules)=>{
  const id=inverterId+['','b','b2','b3'][s1Modules]
  const short=inv.name.replace(/^Huawei /,''),store=battery?.name.replace(/^Huawei /,'')
  const height=(150+360*s1Modules)/1000
  return {id,inverterId,map0:true,s1Modules,labInverter:inv.id,labBattery:battery?.id??'',
   brand:inv.brand,short,name:inv.name+(battery?' + '+store:''),strings:true,ports:inv.mppt,mppt:inv.mppt,
   phaseCount:3,ac:inv.acOut,watts:inv.acOut,pvWatts:inv.pvMax,euroEfficiency:inv.euroEfficiency,kwh:battery?.usable??0,
   price:0,euro:inv.price+(battery?.price??0),sku:inv.sku,
   size:battery?[.59,(840+360*s1Modules)/1000,.255]:[.49,.46,.13],
   ...(battery?{batteryName:battery.name,batterySku:battery.sku,batteryEuro:battery.price,
    batterySize:[.59,height,.255],dcCharge:Math.min(12000,battery.dcCharge),
    dcDischarge:Math.min(discharge[kw],battery.dcDischarge)}:{})}
 })
})
const byId=new Map(map0Devices.map(d=>[d.id,d]))
export const map0Device=id=>byId.get(id)
export const map0Pair=(inv,bat='')=>map0Devices.find(d=>d.labInverter===inv&&d.labBattery===bat)

// Suggested size in the game and Huawei's recommended PV maximum are
// separate. Other compatible ratings stay selectable for comparisons.
export function map0Options(wp){
 const options=map0Devices.filter(d=>wp<=d.pvWatts)
 const preferred=options.find(d=>wp<=1.5*d.watts)?.watts??options.at(-1)?.watts
 return options.filter(d=>d.watts===preferred).concat(options.filter(d=>d.watts!==preferred))
}
