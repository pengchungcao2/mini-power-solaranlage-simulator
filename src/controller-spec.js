// Only these shop variants have surveyed enclosures. In particular both
// AE100 entries share a housing, not a quotation or a saved comparison.
const ids={
 controller51685926240603:'venusdinv',
 controller54309420728667:'lunac1',controller40918844637236:'lunac0',
 controller53800229568859:'bosgpdu2',controller54212918444379:'hibox63t',
 controller49528121557339:'smartguardt0',controller48689769546075:'smartguards0',
 controller48899076391259:'ace1500',controller48732604432731:'pvhub2000',
 controller54212311482715:'powerhub3p',controller54212311417179:'powerhub1p',
 controller51382020342107:'dock',controller51300489593179:'dock',
 controller54203626488155:'gateway'
}
export function controllerFor(item){
 const id=item?.controller?.id
 return id==='controller'+item?.id&&Object.hasOwn(ids,id)?ids[id]:null
}
// Width, height, depth (mm). AE100 specification table p.28. Its mounting
// drawing p.12 shows 334 mm instead of 345 mm. Keep the larger envelope.
// The individual connectors, lettering and fastener positions are visual
// approximations, never a wiring template or an equipment configuration.
export const controllerMM={
 venusdinv:[480,135,385],
 lunac1:[590,150,255],lunac0:[670,240,150],
 // Housing dimensions, excluding projecting rack handles, latches and brackets.
 bosgpdu2:[440,150,570],hibox63t:[535,490,153],
 smartguardt0:[490,600,170],smartguards0:[355,485,150],
 ace1500:[326,108,200],pvhub2000:[363,246,64],
 powerhub1p:[520,400,173.5],powerhub3p:[520,400,173.5],
 dock:[429,345,174.5],gateway:[418.9,253.7,110]
}
