// Metres from the plot datum to the eaves. These are presets for the game,
// not limits from a building code. A site may change the required roof.
const models=[
 {id:'family',name:'Einfamilienhaus',desc:'Zwei Etagen mit Fensterläden und Satteldach.',floors:2,
  height:5.56,min:5.45,max:7.2,site:'pitch',finish:'putz',width:9.9,depth:7.7,pitch:31},
 {id:'bungalow',name:'Bungalow',desc:'Ebenerdig mit breiten Fenstern und niedriger Brüstung.',floors:1,
  height:3.15,min:2.86,max:4.2,site:'flat',finish:'holz',width:11.8,depth:8.4,pitch:0},
 {id:'duplex',name:'Doppelhaus',desc:'Zwei Haushälften mit eigenen Eingängen.',floors:2,
  height:5.95,min:5.5,max:7.3,site:'garden',finish:'klinker',width:14.8,depth:9.2,pitch:34},
 {id:'townhouse',name:'Stadthaus',desc:'Schmale Fassade über drei Etagen.',floors:3,
  height:8.7,min:8.1,max:10.4,site:'wall',finish:'klinker',width:8.2,depth:10.4,pitch:39},
 {id:'apartment',name:'Etagenwohnung',desc:'Eine Wohnung im 2. OG eines Viergeschossers.',floors:4,
  height:11.6,min:10.8,max:14,site:'balcony',finish:'putz',width:15.6,depth:10.2,pitch:0},
 {id:'villa',name:'Stadtvilla',desc:'Zwei Etagen mit bodentiefen Fenstern und breiter Attika.',floors:2,
  height:6.42,min:5.6,max:7.6,site:'flat',finish:'putz',width:11.2,depth:10.8,pitch:0},
]
// Older buildings can still be drawn for saved games. The picker only
// offers the four active homes, with the same site rules in both modes.
const catalogue=new Map(models.map(h=>[h.id,h]))
export const HOUSE_TYPES=['family','apartment','duplex','bungalow'].map(id=>catalogue.get(id))
export const houseType=p=>catalogue.get(p.houseType)||HOUSE_TYPES[0]
export const canMount=(key,id)=>key==='apartment'?id==='balcony':key==='bungalow'?id==='flat':
 ['family','duplex'].includes(key)&&['fence','wall','balcony','garden','pitch','flat'].includes(id)
export const houseAt=id=>({balcony:'apartment',flat:'bungalow',garden:'duplex'}[id]||'family')
const cm=x=>Math.round(x*100)/100
const clamp=(v,lo,hi)=>Math.max(lo,Math.min(hi,v))
// Roof jobs define the mounting plane. Keep the optional roof preference
// for a later return to a garden, fence, balcony or wall project.
export function houseRoof(p){
 const h=houseType(p),mounted=p.id==='pitch'||p.id==='flat'
 const editable=!mounted&&p.id!=='park'&&(h.id==='family'||h.id==='duplex')
 const flat=p.id==='flat'||!mounted&&(editable&&p.houseRoof==='flat'||!h.pitch)
 const pitch=flat?0:p.id==='pitch'&&Number.isFinite(p.tilt)?p.tilt:
  editable&&Number.isFinite(p.housePitch)?clamp(p.housePitch,15,45):h.pitch
 return {roof:flat?'flat':'pitch',pitch,editable}
}
// Metres between exterior walls. The existing installation field stays
// independent, including its access margins and the strip behind a flat roof.
// The room model needs 6.8 x 5.1 m plus walls. Wider styles have five bays.
const minWidth={family:8.8,bungalow:9,duplex:12.6,apartment:12.8,townhouse:8,villa:9}
function dimensionsOf(p){
 const h=houseType(p)
 const field=['pitch','flat','wall','balcony'].includes(p.id)&&Number.isFinite(p.width)?p.width+1:0
 const depth=Number.isFinite(p.depth)?p.depth:0
 const roof=p.id==='flat'?depth+2.6:p.id==='pitch'?2*(depth*Math.cos(houseRoof(p).pitch*Math.PI/180)+.35)-1:0
 return {width:Math.max(minWidth[h.id],field),depth:Math.max(6,roof)}
}
export function houseSizeRange(p){
 const h=houseType(p),required=dimensionsOf(p)
 function field(key,input,limit){
  const min=Math.ceil(required[key]*100-1e-8)/100,max=Math.max(min,limit)
  const value=cm(clamp(Number.isFinite(input)?input:h[key],min,max))
  return {min,max,step:.01,value}
 }
 return {width:field('width',p.houseWidth,17),depth:field('depth',p.houseDepth,24)}
}
export function houseSize(p){
 const h=houseType(p),required=dimensionsOf(p)
 // Old saves had no explicit dimensions. Preserve the exact projection
 // of the sloping work area instead of rounding its depth to centimetres.
 const manual=Number.isFinite(p.houseWidth)||Number.isFinite(p.houseDepth)
 const ranges=manual?houseSizeRange(p):null
 return {width:Number.isFinite(p.houseWidth)?ranges.width.value:Math.max(h.width,required.width),
  depth:Number.isFinite(p.houseDepth)?ranges.depth.value:Math.max(h.depth,required.depth)}
}
export function setHouseSize(p,key,value){
 if(!Number.isFinite(value)||!['width','depth'].includes(key))return p
 const {min,max}=houseSizeRange(p)[key]
 p[key==='width'?'houseWidth':'houseDepth']=cm(clamp(value,min,max))
 return p
}
export function houseRange(p){
 const h=houseType(p)
 // Keep the entire user-defined wall field above the entrance and below
 // the eaves, including when restoring a large wall from an older save.
 const min=cm(Math.max(h.min,p.id==='wall'?2.54+(Number(p.depth)||0)+.38:0))
 const max=Math.max(h.max,min>h.max?cm(min+1.2):min)
 const original=Number.isFinite(p.houseHeight)?p.houseHeight:h.height
 return {min,max,step:.01,value:cm(Math.min(max,Math.max(min,original)))}
}
// A 4.20 m rail leaves 8 cm at each end. The vertical 500 W pair
// needs the remaining 4.04 m for two 1.96 m frames and a 12 cm gap.
export const apartmentFieldWidth=4.04
export function setHouse(p,key){
 const h=catalogue.get(key)||HOUSE_TYPES[0]
 if(p.houseType!==h.id){
  delete p.houseWidth;delete p.houseDepth;delete p.houseRoof;delete p.housePitch
 }
 p.houseType=h.id
 // One apartment has access only to its own 4.20 m balcony. Mark new
 // plans explicitly to preserve the geometry of paid, older projects.
 if(h.id==='apartment'&&p.id==='balcony'){
  p.unitBalcony=true
  if(p.model==='flex')p.tilt=90
  p.width=Math.min(p.width,apartmentFieldWidth)
  p.count=Math.min(p.count,p.model==='flex'?3:2)
 }else{
  delete p.unitBalcony
  if(p.model==='flex'&&p.id!=='fence'){
   p.model='joly'
   delete p.layout
  }
 }
 p.houseHeight=h.height
 p.houseHeight=houseRange(p).value
 p.facade=h.finish
 return p
}
