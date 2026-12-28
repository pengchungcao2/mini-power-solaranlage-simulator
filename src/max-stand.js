import {rackBays} from './device-shelter.js'
import {maxPitch,maxCase} from './solarbank-max.js'
import {maxPlacement} from './solarbank-max-spec.js'

// Only an in-memory replay of an already paid project can opt into the
// old placement search. No plan, URL or save field can set this flag.
export const oldMaxSurvey=Symbol('oldMaxSurvey')
export const maxShelfPacks=3
export const maxWallLimit='Wandsockel für höchstens 3 BP7000. Für 4 oder 5 Akkus Bodenaufstellung wählen.'
export function maxMountIssue(mount){
 if(mount.supported)return ''
 if(mount.id==='sbmaxac')return maxPlacement
 return mount.maxPacks===maxShelfPacks?maxWallLimit:'Für Solarbank Max eine tragende Wand oder einen Bodenplatz wählen.'
}

// Lab coordinates describe the bottom centre, even for an installed
// tower. Use the same balcony board surface as surfaces() in the game.
export function maxStudyPose(spatial,packs,id='sbmax'){
 const {face,x,y,z}=spatial.battery||spatial.device
 const [width,head,depth]=maxCase[id],height=head+packs*maxPitch
 const f={id:face},vertical=['wall','left','right','back','rail','railIn','fence'].includes(face)
 if(face==='wall'&&spatial.site==='balcony')
  f.deck={width:spatial.house.deckWidth??4.88,y:spatial.house.deckY+.004}
 return {size:{width,height,depth},f,center:{x,y:y+height/2,z},vertical,base:.039}
}

// AE111 §§5.2–5.4 and A17E2 §5. A wall behind a floor-standing
// cabinet is a restraint, not the weight-bearing wall-mounted base.
// Anchors are measured from the lowest case, highest first.
export function maxMount(m,packs=m.rig?.first.packCount??0,id='sbmax'){
 const {width,depth}=m.size,stand=maxStand(m)
 const wall=m.vertical&&['wall','left','right','back'].includes(m.f.id)
 const maxPacks=stand?5:wall&&id==='sbmax'?maxShelfPacks:0
 const supported=maxPacks>0&&Number.isInteger(packs)&&packs>=0&&packs<=maxPacks
 const anchors=packs>0?[packs*maxPitch]:[]
 if(packs>=4)anchors.push(3*maxPitch)
 return {id,packs,type:stand?'floor':'wall',maxPacks,supported,anchors,width,depth,stand,
  wallGap:wall?.031:null,floor:stand?stand.floor+stand.plinth-stand.top:null,angle:stand?.angle||0}
}

// Shared by the projected drawing and the 3D assembly. The head and
// the shallower BP7000s share the same front plane.
export function maxBraceGeometry({depth,wallGap,type,anchors}){
 const face=-depth/2-(wallGap??.031)
 return {rear:depth/2-maxCase.bp7000[2],face,span:type==='wall'?.210:.238,
  top:anchors.length?anchors[0]+.082:0,upright:face-.012}
}

const soilLevel=f=>f.id==='wall'?.029:0
const footReach=(gap,margin=0)=>gap>=.024-margin&&gap<=.7+margin
// A four- or five-pack cabinet needs floor support. Skip wall rows
// beyond leg reach before sorting the placement grid. Allow for mm
// rounding and check the exact deck width on the final candidate.
export function possibleMaxFloor(f,bottom){
 return footReach(bottom-soilLevel(f),.001)||!!f.deck&&footReach(bottom-f.deck.y,.001)
}

// Visual levelling frame, not a quoted accessory. Derive the legs from the
// saved appliance pose, never the other way round. y is equipment-local.
export function maxStand(m){
 const {size:{height,width},center,f}=m
 const top=-height/2,angle=Math.abs(f.tilt||0)*Math.PI/180
 let floor=top-m.base+(m.tileLift||0),plinth=0
 if(m.vertical){
  // The two front presets are over the planting bed in art.js. On a
  // balcony use the surface of the deck boards above the slab instead.
  const deck=f.deck,above=deck&&Math.abs(center.x)+width/2<=deck.width/2&&center.y+top>=deck.y
  floor=(above?deck.y:soilLevel(f))-center.y
  const gap=top-floor
  // Restored rail and high wall mounts have no floor within reach. Use
  // the existing carrier there instead of running legs through windows.
  if(f.id.startsWith('rail')||f.id==='fence'||!footReach(gap))return null
  if(!above&&f.id==='wall'&&gap>.11)plinth=.048
 }
 // Keep the cable chase clear at the four points used by floorLead().
 const [bay]=rackBays(m),feet=[]
 for(const side of [-1,1])for(const end of [-1,1]){
  const z=end*bay.d*.345
  feet.push({x:side*bay.rail,z,y:floor+plinth-z*Math.tan(angle)})
 }
 return {top,floor,angle,plinth,feet}
}
