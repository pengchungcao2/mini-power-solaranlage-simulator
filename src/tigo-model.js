// TS4-A-O 725 W, Tigo 002-00216-00 and 002-00218-00 rev. 1.3.
// The clipped housing, four glands and mated input leads are in the
// manufacturer's landscape panel space. The harness rotates with the panel.
import * as T from 'three'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
import {V,group,box,rod,mat} from './art.js'
import {matedMC4} from './mc4.js'

export const tigoModel='Tigo TS4-A-O 725 W'
const centre=.30,resin=0x23252a,lip=0x40434a,rib=0x32353b
const steel=mat(0xb9c0c6,{metalness:.63,roughness:.36})
const black=mat(0x171b1f),positive=mat(0x31343a)
// Seen from the serial-sticker side, the moulding reads − + / − + / − +.
// The 725 W drawing shows leads in only the first two pairs.
const inputX=sign=>centre+.038-sign*.0095
const outputX=sign=>centre-sign*.0095
let badge
function label(){
 if(badge)return badge
 if(typeof document==='undefined')return mat(0xffdf2c)
 const canvas=document.createElement('canvas')
 canvas.width=512;canvas.height=344
 const c=canvas.getContext('2d')
 c.fillStyle='#27282c';c.fillRect(0,0,512,344)
 c.fillStyle='#b9bdbe';c.font='italic bold 128px Arial';c.fillText('Tigo',8,103,450)
 c.fillStyle='#ffdc23';c.fillRect(0,134,512,128)
 c.fillStyle='#14191b';c.font='bold 86px Arial';c.fillText('TS4-A-O',44,226,425)
 c.fillStyle='#fafafa';c.fillRect(0,262,512,82)
 c.fillStyle='#111';c.font='bold 52px Arial';c.fillText('725 W',34,321,193)
 for(let i=0;i<32;i++)c.fillRect(248+i*7,275,2+i%4,53)
 const map=new T.CanvasTexture(canvas)
 map.colorSpace=T.SRGBColorSpace;map.anisotropy=4
 badge=mat(0xffffff,{map,roughness:.65})
 badge.userData.printedCase=true
 return badge
}

function housing(bake){
 const g=group()
 const shell=(w,h,d,z,r,color)=>{
  const m=new T.Mesh(new RoundedBoxGeometry(w,h,d,2,r),mat(color))
  m.position.set(0,-.056,z);g.add(m)
 }
 shell(.1384,.103,.015,-.0202,.006,resin)
 shell(.137,.101,.0036,-.0275,.0016,lip)
 shell(.131,.098,.005,-.0317,.0024,resin)
 // Two spring clips return over the 2 mm rear flange. Their inner
 // faces touch the flange on both sides, clear of the laminate.
 for(const x of [-.039,.039]){
  box(g,x,-.0115,-.020,.030,.020,.015,resin)
  box(g,x,.011,-.0157,.028,.026,.0014,steel)
  box(g,x,.011,-.01235,.028,.026,.0013,steel)
  box(g,x,-.00075,-.014,.028,.0015,.002,steel)
  for(const s of [-1,1])box(g,x+s*.010,.015,-.0168,.002,.013,.0008,lip)
  for(let n=-2;n<=2;n++)box(g,x+n*.0052,-.003,-.0278,.003,.004,.001,lip)
 }
 // Diagonal moulded grip above the two identification plates.
 for(let i=-5;i<23;i++){
  const x=i*.0056,lo=Math.max(0,-x),hi=Math.min(.042,.117-x)
  if(hi-lo<.001)continue
  const mid=(lo+hi)/2
  box(g,-.0585+x+mid,-.014-mid,-.0344,.0016,Math.SQRT2*(hi-lo),.0004,rib).rotation.z=Math.PI/4
 }
 const mark=new T.Mesh(new T.PlaneGeometry(.046,.0309),label())
 mark.rotation.y=Math.PI;mark.position.set(.033,-.081,-.0344);g.add(mark)
 box(g,-.026,-.081,-.0343,.055,.028,.0002,rib)
 for(let i=0;i<6;i++)box(g,-.024,-.071-i*.0036,-.0345,.047-(i%3)*.005,.00065,.0002,lip)
 box(g,0,-.108,-.023,.116,.005,.016,resin)
 for(const s of [-1,1])for(const x of [inputX(s)-centre,outputX(s)-centre,-.038-s*.0095]){
  const active=x>-.019
  if(active)rod(g,V(x,-.1105,-.023),V(x,-.1157,-.023),.0062,rib)
  else box(g,x,-.111,-.023,.014,.001,.012,lip)
  const ink=active?s>0?0xcd4531:0x9caaba:lip
  box(g,x,-.108,-.0313,.006,.0011,.0006,ink)
  if(s>0)box(g,x,-.108,-.0313,.0011,.004,.0006,ink)
 }
 return bake(g)
}

function cord(parent,points,material,name){
 const path=new T.CatmullRomCurve3(points)
 const wire=new T.Mesh(new T.TubeGeometry(path,Math.max(14,points.length*6),.00335,8,false),material)
 wire.name=name
 wire.castShadow=wire.receiveShadow=true
 parent.add(wire)
}

export function tigoHarness(a,portrait,flange,terminals,bake){
 const kit=group(),edge=a.h/2-flange,y=edge-.1157
 kit.name=tigoModel
 const body=housing(bake)
 body.name='TS4 · 139.7 × 138.4 × 22.9 mm'
 body.position.set(centre,edge,0)
 kit.add(body)
 for(const {sign,start,plug,outlet} of terminals){
  const pole=sign>0?'+':'−',jacket=sign>0?positive:black
  const x=inputX(sign),joint=V(x,y-.10,-.009)
  const connection=matedMC4(sign)
  connection.rotation.x=-Math.PI/2;connection.position.copy(joint);kit.add(connection)
  const feed=sign>0?[V(0,.456,0),V(.034,.482,0),V(.092,.469,0),V(.126,.398,0),
   V(.128,.25,0),V(.178,.174,0),V(.261,.164,0),V(.319,.218,-.004)]:
   [V(0,-.458,0),V(.048,-.485,0),V(.176,-.470,0),V(.315,-.376,0),V(.346,-.204,0),V(.346,.13,-.004)]
  cord(kit,[start,...feed,V(x,y-.164,-.009),V(x,joint.y-.035,-.009)],jacket,'PV '+pole)
  cord(kit,[V(x,y,-.023),V(x,y-.016,-.023),V(x,y-.049,-.009),
   V(x,joint.y+.035,-.009)],jacket,'TS4 IN '+pole)
  // The string rendering continues at the existing two sleeves, including
  // when the glass and optimizer are turned by 90 degrees on a pitched roof.
  const u=outputX(sign),dx=sign*.010
  const sweep=portrait?[V(.293+dx,.223,-.011),V(.245+dx,.081,-.011),V(.123+dx,.016,-.011),
   V(.060+dx,-.073,-.011),V(-.025,-.087-dx,-.011),V(-.086,-.05-dx,-.011)]:
   [V(.262+dx,.263,-.011),V(.131+dx,.16,-.011),V(.051+dx,.073,-.011),V(.05+dx,-.064,-.011)]
  // Carry the two output poles over one another in separate depth planes
  // to meet the opposite left/right order of the existing string sleeves.
  const depth=-.011+sign*.006
  cord(kit,[V(u,y,-.023),V(u,y-.016,-.023),V(u,.36,depth),V(centre+dx,.302,depth),...sweep,
   plug.clone().lerp(outlet,-.38),plug],jacket,'TS4 OUT '+pole)
 }
 if(portrait)kit.rotation.z=Math.PI/2
 return kit
}

// Imported Windows surveys start 50 mm behind the module centre.
// Bridge the two deployed sleeves to that existing bundled route. The
// sleeves stay in installation space even when the frame is upright.
let imported
export function importedTigoLead(panel){
 if(!imported){
  imported=group()
  for(const s of [-1,1]){
   const x=.05+s*.0075
   cord(imported,[V(x,-.20,-.032),V(x,-.224,-.0393),V(x,-.242,-.058),
    V(x,-.236,-.078),V(x,-.192,-.084),V(.025+s*.006,-.116,-.081),
    V(s*.0042,-.04,-.067),V(s*.0042,0,-.05)],s>0?positive:black,'TS4 · UE '+(s>0?'+':'−'))
  }
 }
 panel.add(imported.clone())
}

// Inspect the most recent fitted module from behind. A roof or façade
// would otherwise sit between the viewer and the optimizer. Only the
// inspection scene changes orientation. The installed array stays intact.
export function optimizerDetail(g,frames){
 if(g.phase!=='operation'||g.operation?.view!=='modules')return
 const index=g.retrofit?.history?.findLast(o=>o.kind==='tigo')?.indices?.[0]
 const f=frames.find(f=>f.optimized&&f.optimized.userData.panelIndex===index)
  ??frames.find(f=>f.optimized)
 if(!f)return
 const scene=new T.Scene(),module=f.optimized.clone()
 scene.background=new T.Color(0x243945)
 module.position.set(0,0,0)
 module.rotation.set(Math.PI/2,0,Math.PI-(f.optimized.userData.portrait?Math.PI/2:0))
 const key=new T.DirectionalLight(0xfff2e3,2.4)
 key.position.set(-1.3,1.9,-1.7)
 scene.add(module,key,new T.HemisphereLight(0xf1f6ff,0xd5ccbc,1.6))
 const aim=V(-.18,.012,-.29),direction=V(.076,1,.28)
 return {scene,aim,direction}
}

// Keep the housing and both coupled inputs clear of the order list.
// The list shares a side on desktop and can take 72% of a phone screen.
export function optimizerCamera(detail,w,h,fov,card,header=64){
 const stacked=card?card.width>w*.68:w<690
 const left=stacked?8:(card?.right??w*.36)+12,right=w-8
 const top=header+8,bottom=stacked?(card?.top??h*.28)-8:h-20
 const compact=bottom-top<h*.43
 const aim=compact?V(-.27,.015,-.415):detail.aim
 const focal=h/(2*Math.tan(fov*Math.PI/360))
 const d=Math.max((compact?.40:.59)/Math.max(90,right-left),
  (compact?.35:.69)/Math.max(75,bottom-top))*focal+.085
 return [aim.clone().addScaledVector(detail.direction.clone().normalize(),d),aim,
  (left+right)/(2*w)-.5,.5-(top+bottom)/(2*h)]
}
