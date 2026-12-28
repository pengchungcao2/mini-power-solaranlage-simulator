import * as T from 'three'
import {V,PI,min,max,sin,paint,rod,box,group,post,shade,pack,alu,rubber,iron,dark,wood} from './art.js'
import {panel,unpackedEquipment} from './equipment.js'
import {hardwareFinish} from './scene-grade.js'
import {mod,device} from './rules.js'
import {meterFor,receiptMeter,meterIdOf} from './smart-meter.js'
import {inspectionMeter,gen2Accessories} from './meter-model.js'
import {workshop} from './lab-hardware-geometry.js'
import {looseMC4} from './delivery-mc4.js'
import {housing} from './surfaces.js'
import {hmsIds} from './hms-terminals.js'
import {retrofitHub} from './retrofit-parts.js'
import {showBranch} from './pv-branches.js'
import {localizeText} from './languages.js'

const sides=[-1,1],palletTop=.132,pad=0xdedacc,edge=0x9d672f,belt=0x14694e
const inspectionTags=new WeakMap()
const loop=new T.TorusGeometry(1,.052,7,48),redWire=paint(0xb33321),inspectionGlass=new WeakMap()
function catchLight(part){
 for(const mesh of part.children){
  const original=mesh.material
  if(!original?.map)continue
  if(!inspectionGlass.has(original)){
   const finish=original.clone()
   finish.color.setScalar(2.62);finish.envMapIntensity=.89;finish.roughness=.235;hardwareFinish(finish)
   inspectionGlass.set(original,finish)
  }
  mesh.material=inspectionGlass.get(original)
 }
}
function blend(t,a=0,b=1){
 const v=min(1,max(0,(t-a)/(b-a)))
 return v*v*(3-2*v)
}
// The same label may stay on a carton across language changes. Refresh only
// its ink, including preloaded deliveries, until the texture is disposed.
function printLabel(print,w,h,draw){
 const material=print(w,h,draw),map=material?.map
 if(map?.image?.getContext&&globalThis.window?.addEventListener){
  const repaint=()=>{
   const c=map.image.getContext('2d')
   c.textAlign='start'
   draw(c,w,h)
   map.needsUpdate=true
  }
  window.addEventListener('mp-language-change',repaint)
  map.addEventListener('dispose',()=>window.removeEventListener('mp-language-change',repaint))
 }
 return material
}
function stamp(print,title,line){
 return printLabel(print,768,320,(c,w,h)=>{
  c.fillStyle='#f6f2e7';c.fillRect(0,0,w,h)
  c.fillStyle='#183933';c.fillRect(0,0,w,71)
  c.fillStyle='#f5ecd7';c.font='bold 39px Arial';c.fillText('MINI POWER',27,51)
  const heading=title.replace(/^(Montage|Speicher|Wechselrichter|Leitungen|PV-Module)/,s=>localizeText(s).toUpperCase())
  c.fillStyle='#1b2528';c.font='bold 64px Arial';c.fillText(heading,25,151,717)
  c.font='39px Arial';c.fillText(localizeText(line),26,209,700)
  for(let i=0;i<94;i++)c.fillRect(26+i*4,235,i%3+1,60)
  c.font='bold 79px Arial';c.fillText('↑↑',601,284)
 })
}
function pallet(l,w){
 const cargo=group(),planks=group(cargo)
 for(const i of [-1,0,1]){
  const z=i*(w/2-.078)
  box(planks,0,.009,z,l,.018,.148,wood)
  for(const j of [-1,0,1])box(planks,j*(l/2-.071),.065,z,.142,.094,.141,wood)
 }
 const n=Math.ceil(w/.157)
 for(let i=0;i<n;i++){
  const z=(w/n)*(i-(n-1)/2)
  box(planks,0,.122,z,l,.02,w/n-.013,wood)
  for(const s of sides)post(planks,s*(l/2-.047),.132,z,.004,.002,iron)
 }
 pack(planks)
 shade(cargo,0,.004,0,l*1.186,w*1.29,false,true)
 cargo.userData={length:l,width:w}
 return {cargo,length:l}
}
// A kit sits under the glass in transit, then beside its own module in
// the unpacking view. These are loose parts. The site uses the assembled
// mount with the saved tilt, ballast, shared clamps or fastening bands.
function packedSupport(parent,l,site,label,card,branch){
 const kit=group(parent),span=l-.188
 kit.name='Beipack · Montage'
 box(kit,0,.005,0,l-.145,.01,.358,card)
 if(site==='fence'){
  for(let i=0;i<12;i++){
   const z=(i-5.5)*.026
   box(kit,-span*.21,.025,z,span*.48,.023,.017,rubber)
   box(kit,-span*.38,.038,z,.032,.011,.019,iron)
  }
 }else{
  for(const s of sides){
   box(kit,0,.028,s*.135,span,.036,.041,alu)
   box(kit,0,.046,s*.135,span-.012,.002,.014,iron)
  }
  for(let i=0;i<4;i++){
   const x=span*(-.394+.118*i)
   if(['flat','garden','park'].includes(site))box(kit,x,.037,0,.094*span,.052,.177,0x67696b)
   else{
    box(kit,x,.027,0,.063,.029,.183,alu)
    box(kit,x,.049,-.077,.063,.024,.031,iron)
    if(site!=='wall')box(kit,x,.065,-.044,.063,.009,.094,alu)
   }
  }
 }
 if(branch){
  box(kit,span*.13,.023,0,.32,.025,.192,pad)
  box(kit,span*.13-.057,.037,0,.17,.092,.002,label).rotation.x=-PI/2
  showBranch(kit,branch,true,true).position.set(span*.13+.088,.0162,0)
 }else{
  box(kit,span*.13,.035,0,.32,.05,.192,card)
  box(kit,span*.13,.061,0,.287,.119,.002,label).rotation.x=-PI/2
 }
 for(const j of [0,1,2,3]){
  const coil=new T.Mesh(loop,rubber)
  coil.position.set(span*.373,.018+.013*j,0);coil.scale.setScalar(.091);coil.rotation.x=-PI/2
  kit.add(coil)
 }
 pack(kit)
 return kit
}
function panels(models,card,print,film,register,items,addOn=false){
 // Only the four 1.96 m Jolywood modules use the verified 2.10 × 1.20 ×
 // 0.30 m pack. The other protective envelopes adapt to their actual models.
 const l=max(...models.map(m=>m.l))+.14,w=max(...models.map(m=>m.h))+.066
 const item=pallet(l,w),{cargo}=item
 const cover=group(cargo),cap=group(cargo,l/2,0,0),wrap=group(cargo),straps=group(cargo)
 const qty=models.length
 // A foam seam is only a fraction of a pixel on a phone. A mipmapped
 // strip on each full-sized frame remains continuous at that distance.
 const rail=!addOn&&qty>1&&print(16,64,(ctx,w,h)=>{
  for(const [y,color] of [[0,'#77838d'],[10,'#53606c'],[17,'#374653'],[24,'#28323c'],[56,'#1c252e']]){
   ctx.fillStyle=color;ctx.fillRect(0,y,w,h-y)
  }
 })
 const insert=addOn?.085*Math.ceil(qty/2)+.016:0
 const divider=addOn&&box(cargo,0,palletTop+insert-.006,0,l-.128,.012,w-.058,pad)
 const kitLabel=addOn&&stamp(print,'Montage',addOn.mountName)
 let y=palletTop+.006+insert
 const cells=models.map((model,i)=>{
  const layer=addOn?cargo:group(cargo)
  const part=panel(layer,model,false,false,true),under=group(layer)
  const kit=addOn&&packedSupport(cargo,l,addOn.site,kitLabel,card,addOn.branches[i])
  part.name=model.model;part.rotation.x=-PI/2
  if(model.id!=='flex')catchLight(part)
  // The underside also carries a junction box and plug tails. Keep those
  // clear of the glass below when the individual layers fan out.
  const rest=y+model.th/2+(addOn?.041:0)
  y=rest+model.th/2+(addOn?0:.006)
  const row=items.find(it=>it.group===0&&it.label.startsWith(model.name))
  register(1,row,addOn?part:layer,'panel')
  if(!addOn){
   // Lower faces are occluded. Draw their full-size frame and foam sheet
   // instead of rendering a second set of cells and leads through the glass.
   layer.name=model.model
   part.name='Glas · '+model.model
   if(rail){
    box(under,0,.0029,0,model.l,model.th+.0058,model.h,rail)
    box(under,0,model.th/2+.0059,0,model.l-.001,.0002,model.h-.001,0x1d2630)
   }
   return {part,under,layer,model,index:items.indexOf(row)}
  }else{
   for(const s of sides)box(under,s*model.l*.33,.018,0,.084,.031,model.h-.048,pad)
   shade(under,0,.003,0,model.l*1.14,model.h*1.22,false,true)
  }
  return {part,under,rest,model,kit}
 })
 // Front-mounted flexible junction boxes protrude above the protective sheet.
 const top=y+.018+(models.some(m=>m.id==='flex')?.020:0),h=top-palletTop-.006
 cargo.userData.height=top
 const names=[...new Set(models.map(m=>m.name))]
 const label=stamp(print,addOn?qty+' × PV   /   '+models[0].wp+' Wp':'PV-Module   /   '+qty+' ×',
  addOn?qty+' × '+addOn.mountName:names.join('  ·  '))
 for(const s of sides){
  box(cover,0,palletTop+h/2,s*(w/2-.016),l-.008,h,.023,card)
  box(cover,s*(l/2-.034),palletTop+h/2,0,.06,h,w-.012,card)
  for(const k of sides){
   box(cover,s*(l/2-.119),palletTop+h/2,k*(w/2-.004),.231,h,.006,edge)
   box(cover,s*(l/2-.004),palletTop+h/2,k*(w/2-.09),.006,h,.177,edge)
  }
  box(straps,s*l*.304,top-.001,0,.028,.002,w,belt)
  for(const q of sides)box(straps,s*l*.304,top/2+.009,q*(w/2-.0015),.028,top-.018,.003,belt)
 }
 box(cap,-l/2,-.01,0,l-.012,.019,w-.012,card)
 for(const s of sides)box(cap,-l/2,.001,s*(w/2-.039),l-.027,.004,.052,edge)
 box(cap,-l/2,.002,0,.411,.17,.002,label).rotation.x=-PI/2
 const sleeve=box(wrap,0,palletTop+h/2-.007,0,l-.001,h+.023,w-.001,film)
 sleeve.castShadow=false
 pack(cover);pack(straps)
 // The add-on workbench has a separate bay for each mounting kit.
 // A normal shipment stays in its original long carton on the pallet.
 const cols=addOn?Math.ceil(Math.sqrt(qty)):1,rows=addOn?Math.ceil(qty/cols):1
 const cellW=l+.046,cellD=w+.473
 const spread=min(1,4.37/(cols*cellW),3.47/(rows*cellD))
 const table=addOn&&box(cargo,0,palletTop+.002,0,cols*cellW*spread,.008,rows*cellD*spread,0xb5b7b3)
 if(addOn)cargo.userData.openSize=[cols*cellW*spread,rows*cellD*spread]
 else{
  const tray=group(cargo)
  box(tray,0,palletTop+.003,0,l-.012,.006,w-.012,card)
  for(const s of sides){
   box(tray,s*(l/2-.032),palletTop+.016,0,.052,.025,w-.012,card)
   box(tray,0,palletTop+.013,s*(w/2-.013),l-.116,.021,.014,edge)
   if(qty>1)for(const k of sides){
    const rise=h-.033
    box(tray,s*(l/2-.119),palletTop+.006+rise/2,k*(w/2-.023),.108,rise,.013,card)
    box(tray,s*(l/2-.057),palletTop+.006+rise/2,k*(w/2-.077),.02,rise,.12,card)
   }
  }
  pack(tray)
 }
 return {...item,inspect(step,index=-1){
  const cut=blend(step,.025,.113),peel=blend(step,.08,.23),open=blend(step,.15,.47)
  straps.visible=cut<1;straps.scale.z=1-.992*cut;straps.position.z=-cut*w*.5
  wrap.visible=peel<1;wrap.scale.x=1-.99*peel;wrap.position.x=peel*l/2
  cover.visible=open<1;cover.scale.y=1-open*.94;cover.position.y=palletTop*open*.94
  cap.position.y=top-.006-(top-.027)*blend(open,.74,1)
  cap.rotation.z=-PI*open
  cap.visible=open<1
  if(!addOn){
   // Inspecting a mixed receipt brings that model to the top without
   // changing the saved order, package dimensions or number of layers.
   const face=(index>=0&&cells.find(c=>c.index===index))||cells[qty-1]
   let base=palletTop+.006
   for(const cell of cells){
    const show=cell===face
    cell.part.visible=show&&open>0
    cell.under.visible=!show
    if(show)continue
    cell.layer.position.y=base+cell.model.th/2
    base+=cell.model.th+.006
   }
   face.layer.position.y=base+face.model.th/2
   return
  }
  const unfurl=blend(step,.30,.59)
  table.visible=unfurl>0
  table.scale.set(l+(cols*cellW*spread-l)*unfurl,.008,w+(rows*cellD*spread-w)*unfurl)
  divider.visible=step<.45
  for(const [i,{part,under,rest,model,kit}] of cells.entries()){
    const r=Math.floor(i/cols),col=i%cols,last=min(cols,qty-r*cols)
    const x=(col-(last-1)/2)*cellW*spread,z=(r-(rows-1)/2)*cellD*spread
    // Keep the glass on separate levels until every face is clear of its
    // neighbours. Put down the kits, then lower the glass onto the pads.
    const offset=.06*i/max(1,qty-1)
    const v=blend(step,.396,.73),k=1-(1-spread)*v
    const front=(z-.21*spread)*v,base=palletTop+.011
    const top=base+(.034+model.th/2)*k
    const raised=rest+.21*blend(step,.323,.59)
    const down=blend(step,.735+offset,.922+offset)
    part.scale.setScalar(k);under.scale.setScalar(k)
    part.position.set(x*v,raised+(top-raised)*down,front)
    under.position.set(x*v,base,front);under.visible=step>.824
    const u=blend(step,.45,.69)
    const packedZ=qty%2&&i===qty-1?0:i%2?.223:-.223
    kit.scale.setScalar(1-(1-spread)*u)
    kit.position.set(x*u,base+.085*Math.floor(i/2)*(1-blend(step,.781,.823)),
      packedZ*(1-blend(step,.692,.78))+(z+w*.5*spread)*u)
  }
 }}
}
// A corrugated mailer with separate lid, tuck flap, side walls and a face
// that folds down, exposing the actual article in its fitted insert.
function carton(parent,card,label,x,z,l,w,h,topOnly=false){
 const frame=group(parent,x,palletTop,z),body=group(frame)
 const lid=group(frame,0,h,-w/2),front=group(frame,0,0,w/2)
 box(body,0,.008,0,l,.016,w,card)
 box(body,0,h/2,-w/2,l,h,.008,card)
 for(const s of sides)box(body,s*(l/2-.005),h/2,0,.009,h,w,card)
 box(front,0,h/2,0,l,h,.009,card)
 box(front,0,h*.84,.006,l,.011,.003,edge)
 box(lid,0,.004,w/2,l,.009,w,card)
 box(lid,0,-.013,w+.004,l,.042,.005,edge)
 box(lid,0,.009,w*.79,l,.002,.048,0xc99552)
 const size=min(l*.693,w*1.174,.428)
 box(lid,0,.012,w*.414,size,.416*size,.002,label).rotation.x=-PI/2
 box(front,0,h*.424,.006,min(.201,h*1.64),min(.084,h*.682),.002,label)
 shade(frame,0,.018,0,l,w,false,true)
 pack(body);pack(front);pack(lid)
 return {frame,l,w,h,open(t){
  const clear=blend(t,.46,.91)
  lid.rotation.x=-2.89*blend(t,.061,.705);lid.visible=clear<1
  lid.scale.z=1-.97*clear
  body.scale.y=1-(1-.035/h)*clear
  front.rotation.x=topOnly?0:1.591*blend(t,.285,.814)
  front.scale.y=1-(1-.035/h)*clear
 }}
}
function mountingBox(frame,items,register){
 const tray=group(frame),list=items.filter(i=>i.group===1)
 // Keep each receipt line in its own recess. Repeated parts get their own
 // space too, so no count is truncated or hidden under another layer.
 const columns=min(4,Math.ceil(list.length/2)||1),rows=Math.ceil(list.length/columns)
 const cellX=1.96/columns,cellZ=.404/max(rows,1)
 for(const [j,item] of list.entries()){
  const {label,qty}=item
  const g=group(tray,(j%columns-(min(columns,list.length-Math.floor(j/columns)*columns)-1)*.5)*cellX,
    .015,(Math.floor(j/columns)-(rows-1)*.5)*cellZ)
  const band=label==='Halteband',plate=label==='Ballastplatte'
  const rail=band||!!item.sku||/Schiene|schiene|arm|träger|Set|schätzung|profil/i.test(label)
  const screw=/schraube|befestigung|anker/i.test(label),hook=/haken/i.test(label)
  const ratio=rail?5.8:plate?1.54:screw?2.45:1
  const cols=max(1,min(qty,Math.round(Math.sqrt(qty*cellX/(cellZ*ratio)))))
  const nrows=Math.ceil(qty/cols),dx=(cellX-.013)/cols,dz=(cellZ-.013)/nrows
  const w=min(dx*.91,ratio*dz*.84),d=w/ratio,h=min(.022,d*.37)
  box(g,0,.001,0,cellX-.006,.007,cellZ-.006,j%2?0xbcbeb6:pad)
  for(let i=0;i<qty;i++){
   const x=(i%cols-(min(cols,qty-Math.floor(i/cols)*cols)-1)*.5)*dx,z=(Math.floor(i/cols)-(nrows-1)*.5)*dz
   const y=.005+h*.5
   if(plate)box(g,x,y,z,w,h,d,i%2?0x777571:0x696b69)
   else if(band){
    box(g,x,y,z,w,h*.51,d*.64,rubber)
    box(g,x+w*.4,y+h*.55,z,d*.92,h*1.1,d,dark)
    box(g,x+w*.4,y+h*1.1,z,d*.42,h*.15,d*.48,iron)
   }else if(rail){
    box(g,x,y,z,w,h,d,alu)
    box(g,x,y+h*.51,z,w*.98,h*.09,d*.47,dark)
    for(const s of sides)box(g,x,y+h*.63,z+s*d*.38,w,h*.27,d*.24,iron)
    if(label==='Teleskoparm')post(g,x+w*.34,y+h*.6,z,d*.16,h*.72,alu)
   }else if(screw){
    box(g,x,y,z,w*.84,h*.77,d*.41,iron)
    box(g,x+w*.34,y+.28*h,z,w*.22,h*1.4,d,alu)
    box(g,x-w*.39,y,z,w*.08,h*.79,d*.62,dark)
   }else{
    box(g,x,y,z,w,h,d,label==='Leitungsclipsatz'?rubber:iron)
    box(g,x-w*.35,y+h,z,w*.17,h*1.5,d,alu)
    if(label==='Mittelklemme')box(g,x+w*.35,y+h,z,w*.17,h*1.5,d,alu)
    if(hook){
     box(g,x-.06*w,y+h*1.88,z,w*.74,h*.28,d*.48,alu)
     box(g,x+.29*w,y+h*1.61,z,w*.15,h*.66,d*.48,alu)
    }
    post(g,x,y+h*.48,z,d*.125,h*.72,dark)
   }
  }
  pack(g)
  register(2,item,g,band?'band':plate?'plate':rail?'rail':screw?'screw':hook?'hook':'clamp')
 }
 return tray
}
function coil(parent,item,i,n,print,register){
 const ac=item.label.startsWith('AC')
 const connector=!item.branch&&(item.sku==='31002'||item.label.includes('MC4'))
 const g=group(parent),cols=n>6?4:3,row=Math.floor(i/cols),r=.068
 const x=(i%cols-(min(cols,n-cols*row)-1)*.5)*(.9/cols),z=n>cols?-.116+row*.226:0
 register(4,item,g,item.branch?'branch':connector?'plug':ac?'ac':'dc')
 const floor=(item.branch||connector) ? .016 : .023
 const pose=t=>{g.position.set(x,floor+.113*sin(PI*t),z);g.rotation.x=.222*sin(PI*t)}
 if(item.branch){
  const across=min(2,item.qty),rows=Math.ceil(item.qty/across)
  box(g,0,.004,0,.105*across,.008,.098*rows,pad)
  for(let j=0;j<item.qty;j++){
   const branch=showBranch(g,item.branch,true,true)
   branch.position.set((j%across-(across-1)*.5)*.105,.0142,(Math.floor(j/across)-(rows-1)*.5)*.098)
   branch.rotation.y=PI
  }
  return pose
 }
 if(connector){
  looseMC4(g,item.qty,.86/cols,n>cols ? .208 : .318)
  return pose
 }
 const turns=min(11,max(5,Math.round((item.metres||item.qty)*1.5))),height=.012*turns
 for(let j=0;j<turns;j++){
  for(let k=0;k<(ac?1:2);k++){
   const o=new T.Mesh(loop,k?redWire:rubber)
   o.position.y=.006+j*.012;o.rotation.x=PI/2;o.scale.setScalar(r+.012*k)
   o.castShadow=o.receiveShadow=true;g.add(o)
  }
 }
 for(const s of sides){
  box(g,0,height*.5,s*(r+.005),.025,height+.006,.032,0xe5dabc)
  const cap=s===1,xx=.086*s,y=.029
  if(!ac){
   // The NEUT reels are raw stock. The separate MC4 pairs are still loose.
   const jacket=s===1?redWire:rubber
   rod(g,V(s*(s===1?.08:.068),y,-.009),V(xx,y,.036),.0038,jacket)
   rod(g,V(xx,y,.036),V(xx,y,.071),.0038,jacket)
   rod(g,V(xx,y,.07095),V(xx,y,.0711),.0014,0xa36c45)
   continue
  }
  rod(g,V(xx,y,-.033),V(xx,y,.032),cap?.019:.009,rubber)
  for(let j=0;j<4;j++)rod(g,V(xx,y,-.027+j*.008),V(xx,y,-.024+j*.008),cap?.021:.011,dark)
  rod(g,V(xx,y,.012),V(xx,y,.018),cap?.021:.012,iron)
  if(cap){
   for(const k of sides)rod(g,V(xx+k*.009,y,.032),V(xx+k*.009,y,.052),.0027,alu)
  }else rod(g,V(xx,y,.024),V(xx,y,.047),.013,rubber)
 }
 const tag=printLabel(print,272,96,(ctx,w,h)=>{
  ctx.fillStyle=ac?'#efd196':'#eff0e9';ctx.fillRect(0,0,w,h);ctx.fillStyle='#212824';ctx.font='bold 48px Arial'
  ctx.fillText((ac?'AC':'DC')+'   '+localizeText(String(item.metres||item.qty).replace('.',',')+' m'),17,65,240)
 })
 box(g,0,height+.004,0,.162,.055,.003,tag).rotation.x=-PI/2
 pack(g)
 return pose
}
// Match the paid label, not a meter family or the number of input sockets.
// HIT G3 packing list p.20: one meter and three CTs. The second bank
// shown on the revised meter is an optional purchase (2026 manual p.43).
// https://www.shelly.com/products/shelly-pro-em-50
// https://b2b.shelly.com/products/shelly-pro-3em-3ct63
// https://eu.ecoflow.com/products/smart-meter-dual-ct
// https://shop.hoymiles.com/pages/hoymiles-three-phase-smart-meter-installation-guide
const threeClamps=new Set(['hit','hmeter','ct','anker','pro','shelly','pro400','ef','efpro','dtsu','yds','dtsu71','dhsu'])
const sensorTrays=new Map()
function meterAccessories(meter){
 const key=meterIdOf(meter.name)
 if(key==='gen2')return gen2Accessories()
 const bar=key==='pro63',dual=key==='dual',count=key==='em50'?2:3
 if(!bar&&!dual&&count!==2&&!threeClamps.has(key))return null
 if(sensorTrays.has(key))return sensorTrays.get(key).clone()
 // The loose parts share one fitted backing with the instrument. Keep
 // its measured size and assembly datum independent of the packing.
 const {x:w,y:h,z:d}=meter.userData.size
 const antenna=dual||['hmeter','anker','ef'].includes(key),coil=key==='dtsu'
 const bundled=dual||bar||['anker','ef','hit','hmeter'].includes(key)
 const terminals=dual?2:key==='hmeter'?1:0
 const side=.057,left=(dual?side:0)+(antenna?.025:coil?.036:0)+(terminals?.018:0)
 const width=w+.014+left+side,height=max(.114,h+.008),offset=(left-side)/2
 const s=workshop('CT · '+key),back=-d/2,z=back+.010
 const carbon=0x23282d,rim=0x4c5359,ivory=0xe7e6dc
 s.box(0,0,back-.003,width,height,.006,0xcac9c3,.0015)
 for(const sign of dual?sides:[1]){
  const x=offset+sign*(w/2+.028),tail=x+sign*.026,cable=back+.004
  if(bar){
   // A single moulding with three through-holes, not three split cores.
   for(const a of sides)s.box(x+a*.011,0,z,.009,.080,.020,carbon,.001)
   for(const y of [-.036,-.012,.012,.036])s.box(x,y,z,.014,.008,.020,carbon)
   s.box(x-.011,0,z+.0104,.006,.068,.0008,ivory)
  }else for(let i=0;i<count;i++){
   const y=(i-(count-1)/2)*.035
   for(const a of sides){
    s.box(x,y+a*.010,z,.032,.009,.020,carbon,.001)
    s.box(x+a*.011,y,z,.010,.012,.020,rim,.0007)
   }
   s.box(x-sign*.011,y,z+.0105,.006,.016,.001,ivory)
   s.box(x+sign*.016,y,z,.003,.008,.013,carbon)
   if(bundled)s.lead([[x+sign*.016,y,z],[x+sign*.021,y,z-.003],[tail-sign*.002,y*.55,cable],[tail,Math.sign(y)*.004,cable]],.0012,carbon)
   else{
    s.lead([[x+sign*.016,y,z],[tail,y+.007,cable],[tail+sign*.005,y,cable],[tail,y-.007,cable]],.0012,carbon)
    s.box(tail,y-.010,cable,.006,.007,.006,rim)
   }
  }
  if(!bundled)continue
  if(bar)s.lead([[x+.015,0,z],[x+.021,0,z],[tail,0,cable]],.0016,carbon)
  s.box(tail,0,cable,.007,.012,.008,carbon,.001)
  s.lead([[tail,0,cable],[tail+sign*.006,-.006,cable],[tail+sign*.006,-.020,cable],[tail,-.026,cable]],.0016,carbon)
  s.box(tail,-.032,back+.005,.011,.014,.010,dual&&sign<0?0xc36130:rim,.001)
  s.box(tail,-.032,back+.0105,.006,.005,.001,carbon)
 }
 if(antenna){
  const x=-width/2+.012
  s.pin(x,.003,z,.003,.080,carbon,'y')
  s.pin(x,-.034,z,.005,.017,rim,'y')
  s.pin(x,-.044,z,.008,.005,carbon,'y')
  s.box(x,.018,back+.005,.011,.005,.010,ivory)
  if(key!=='hmeter'){
   s.lead([[x,-.045,z],[x+.005,-.05,back+.004],[x+.010,-.041,back+.003],
    [x+.010,.023,back+.003],[x+.008,.032,back+.003]],.001,carbon)
   s.box(x+.008,.035,back+.004,.004,.007,.006,rim)
  }
 }
 // Separate plug-in blocks listed in the kit. The moulded sockets remain
 // on the instrument. No wiring or connection points are added.
 for(let i=0;i<terminals;i++){
  const x=-width/2+.033,y=(i-(terminals-1)/2)*.028
  const body=dual?(i?0x72828c:0xdc5d23):0x59666c
  s.box(x,y,back+.006,.014,.019,.012,body,.001)
  s.box(x,y,back+.012,.009,.014,.002,carbon)
  s.box(x-.005,y,back+.013,.003,.018,.002,body)
 }
 if(coil){
  const x=-width/2+.018
  for(const r of [.010,.013])s.lead(Array.from({length:17},(_,j)=>
   [x+r*Math.cos(j*PI/8),r*sin(j*PI/8),back+.002]),.0014,carbon)
  s.box(x,.011,back+.003,.005,.009,.006,ivory)
  s.lead([[x,-.013,back+.002],[x-.009,-.024,back+.003],[x,-.036,back+.003]],.0015,carbon)
  s.box(x,-.040,back+.005,.009,.010,.010,rim)
 }
 const tray=s.finish({ct:bar?1:dual?6:count,ctOpenings:dual?6:count,ctBundles:dual?2:1,antenna:+antenna,rs485Cable:+coil,terminals,offset},true)
 tray.position.y=-height/2
 sensorTrays.set(key,tray)
 return tray.clone()
}
function accessories(order,card,print,d,register){
 const site=order.plan.id,items=order.receipt?.items||[]
 const cableRows=items.filter(i=>i.group===3)
 const {cargo,length}=pallet(2.044,1.008)
 const rack=carton(cargo,card,stamp(print,'Montage',items.find(i=>i.group===1)?.label||site),0,-.266,2.018,.437,.223,true)
 const tray=mountingBox(rack.frame,items,register)
 const h=d.acOnly?.384:d.brand==='Huawei'&&d.kwh?(d.batterySize?.[1]??.87):housing(d).height,upright=d.kwh||d.strings
 const unit=carton(cargo,card,stamp(print,d.kwh?'Speicher':'Wechselrichter',d.short),.486,.229,.981,.501,upright?h+.064:.217)
 const pair=d.strings&&d.kwh&&d.id!=='sbmax',inverter=d.micros?device(d.micros[1]):d.acOnly?device('hms4'):pair?device(d.inverterId||d.id.slice(0,-1)):null
 const storage=d.micros?device(d.micros[0]):d.acOnly?{...d,id:'hiACbody',ports:1,acOnly:false,acBody:true,size:[.52,h,.199]}:
  pair&&d.brand==='Huawei'?{id:d.labBattery||'luna14s1',short:d.batteryName||'LUNA2000-14-S1',ports:1,kwh:d.kwh,size:d.batterySize||[.59,h,.255]}:
  pair?{...d,id:'hitPack',short:'Speicher',size:[.57,.55,.33]}:d
 const body=unpackedEquipment(unit.frame,storage)
 const ordered=items.filter(it=>it.group===2&&!it.meter&&!it.hub)
 register(3,d.micros?ordered[0]:ordered.at(-1),body,d.kwh?'battery':'device')
 const rig=order.receipt?.rig
 let bank
 if(rig){
  const heads=[body]
  for(let i=1;i<rig.count;i++){
   const head=unpackedEquipment(unit.frame,storage)
   register(3,ordered.at(-1),head,'battery')
   heads.push(head)
  }
  const link=group(unit.frame),hub=retrofitHub(rig.hub)
  const {width,height,depth}=hub.userData.size
  hub.position.y=-height*.5;link.add(hub)
  register(3,items.find(it=>it.hub===rig.hub),link,'device')
  // Like the HIT pair, show the full kit at a common scale in the
  // inspection tray. Leave the separate meter recess accessible.
  const step=.78/(heads.length+1),scale=(step-.019)/max(width,housing(d).width+.032)
  bank={heads,link,step,scale,hub:{size:[width,height,depth],ports:1,kwh:1}}
 }
 const p=group(unit.frame),micro=hmsIds[storage.id]
 box(p,0,.029,0,.966,.024,.469,micro?0x343b40:pad)
 for(const s of sides)box(p,s*.462,.052,0,.033,.065,.461,pad)
 const inv=inverter?unpackedEquipment(unit.frame,inverter):null
 if(inv)register(3,d.micros?ordered.at(-1):ordered[0],inv,'device')
 // The included meter occupies the small recess beside the power unit.
 // Keep its inspection target separate from the inverter and battery.
 const row=meterFor(d.id)&&items.find(it=>it.group===2&&it.meter)
 if(row){
  const meter=inspectionMeter(row.label||receiptMeter(order.receipt)||meterFor(d.id))
  const {x:w,y:h,z:depth}=meter.userData.size
  const extras=meterAccessories(meter),info=extras?.userData
  const offset=info?.offset??0,angle=.60,back=depth/2+.006
  // Keep the entire kit in the recess, clear of the foam rail and the
  // additional inverter, including legacy multi-bank orders.
  const gen2=meter.userData.id==='AE1X0',compact=rig||pair||d.acOnly||d.strings
  const scale=gen2?(rig?.54:1):extras?min(1,(compact?.100:.184)/info.size.x):1
  const rise=extras?info.size.y/2:h/2+.004
  const height=.041+scale*(Math.cos(angle)*rise+sin(angle)*back+(extras?.0001:0))
  // The AC kit carries a microinverter with long tails across this recess.
  const z=d.acOnly?.155:-.025
  const centre=gen2?(rig?.39:.345):extras&&!compact?.345:.391
  const cradle=group(unit.frame,centre,height,z)
  cradle.rotation.set(-angle,extras?0:-.066,0,'YXZ')
  shade(unit.frame,centre,.04165,z,scale*(extras?info.size.x+.031:.135),scale*.172)
  if(!extras)box(cradle,0,0,-back+.003,w+.014,h+.008,.006,0x585856)
  for(const sign of sides)box(cradle,offset+sign*(w/2+.004),0,-back+.013,.006,h+.008,.014,0x787975)
  box(cradle,offset,-h/2-.002,-back+.017,w+.012,.004,.022,0x787975)
  pack(cradle)
  meter.position.set(offset,-h/2,0)
  if(extras){
   cradle.scale.setScalar(scale)
   cradle.add(extras,meter)
   cradle.name=meter.name
   cradle.userData={...meter.userData,ct:info.ct,antenna:info.antenna,ctOpenings:info.ctOpenings??info.ct,
    ctBundles:info.ctBundles??1,rs485Cable:info.rs485Cable??0,terminals:info.terminals??0}
   register(3,row,cradle,'meter')
  }else{
   cradle.add(meter);register(3,row,meter,'meter')
  }
 }
 if(micro){
  // Dark formed insert with a padded toe and a stop behind each chassis.
  // Print the actual item and its unit price from this order only.
  const cradle=(model,row,x,k,node)=>{
   const {width:w,height:h}=housing(model)
   const width=w*k,a=h*k*.394
   for(const sign of sides){
    box(p,x+sign*width*.34,.068,-.025-a,.046,.054,.072,0x484f55)
    box(p,x+sign*width*.34,.056,-.024,.045,.028,h*k*.69,0x3c434b)
    box(p,x+sign*width*.34,.056,a-.006,.048,.03,.021,0x555d64)
   }
   const printTag=printLabel(print,512,144,c=>{
    c.fillStyle='#eeeae0';c.fillRect(0,0,512,144)
    c.fillStyle='#182844';c.font='bold 41px Arial';c.fillText('hoymiles',16,49)
    c.fillStyle='#009a68';c.fillRect(14,60,480,4)
    c.fillStyle='#20262b';c.font='bold 48px Arial';c.fillText(model.short,16,121,480)
    if(Number.isFinite(row?.price)){
     c.textAlign='right';c.font='bold 38px Arial'
     c.fillText(localizeText(row.price.toFixed(2).replace('.',',')+' €'),493,49,222)
    }
   })
   const tag=box(unit.frame,x,.045,model.id==='hms'?.116:.131,.16,.045,.002,printTag)
   tag.rotation.x=-PI/2
   inspectionTags.set(node,tag)
  }
  cradle(storage,ordered[0],inv?-.22:-.06,inv?.76:1,body)
  if(inv)cradle(inverter,ordered.at(-1),.22,.76,inv)
 }
 pack(p)
 const wires=carton(cargo,card,stamp(print,'Leitungen','DC   /   AC'),-.508,.229,.952,.501,.192)
 const kits=cableRows.flatMap(v=>Array(v.metres?v.qty:1).fill(v))
 const coils=kits.map((v,i)=>coil(wires.frame,v,i,kits.length,print,register))
 const flat=(mesh,model,x,scale,lift)=>{
  const {height,depth}=housing(model)
  const isHMS=!!hmsIds[model.id],nep=model.id==='bdm600x'
  const angle=(model.kwh||model.strings?0:-PI/2)*(1-lift)-(isHMS?1.02:nep?1.26:.89)*lift
  const k=inv||bank?scale:1+(scale-1)*lift
  mesh.rotation.x=angle;mesh.scale.setScalar(k)
  // The silver inspection plate lies against the insert. Show the cast
  // heatsink and product plate for the two-input model during unboxing.
  if(isHMS)mesh.rotation.y=(model.id==='hms'?PI:0)+(inv?0:.085*lift)
  // The NEP's four lower plugs swing with its case. Clear the insert with
  // the complete connector envelope rather than just the aluminium body.
  const below=nep?mesh.children[0].userData.size.y-height:0
  const y=k*(Math.cos(angle)*(height/2+below)-Math.sin(angle)*depth/2)
  mesh.position.set(x,.046+y+.111*sin(PI*lift)+(isHMS?.016:0),-.025)
 }
 return {cargo,length,cartons:[rack,unit,wires],inspect(s){
  const lift=blend(s,2.36,2.952),space=blend(s,1.08,1.62)
  // Keep the stock tray clear of the cabinet, including the tall HIT packs.
  unit.frame.position.z=wires.frame.position.z=.229+.164*space
  rack.open((s-1.153)/.824);unit.open((s-2.153)/.824);wires.open((s-3.153)/.824)
  tray.position.y=.04*blend(s,1.42,1.93)+.096*sin(PI*blend(s,1.38,1.96))
  if(bank){
   const {heads,link,step,scale,hub}=bank
   for(const [i,head] of heads.entries())flat(head,storage,-.445+step*(i+.5),scale,lift)
   flat(link,hub,-.445+step*(heads.length+.5),scale,lift)
  }else if(d.micros){
   flat(body,storage,-.22,.76,lift)
   flat(inv,inverter,.22,.76,lift)
  }else{
   const scale=pair?(d.brand==='Huawei'?min(.49,.441/(.78*h+.63*.255)):.62):d.acOnly?.74:d.strings&&d.id!=='sbmax'?.59:min(1,.441/(.78*h+.63*housing(storage).depth))
   flat(body,storage,inv?-.235:-.06,scale,lift)
   if(inv)flat(inv,inverter,.154,pair?.59:.88,lift)
  }
  for(const [i,show] of coils.entries())show(blend(s,3.376+.038*i,3.709+.038*i))
 }}
}
function packaging(print){
 const card=print(512,256,(c,w,h)=>{
  c.fillStyle='#c89761';c.fillRect(0,0,w,h)
  for(let i=0;i<512;i+=3){c.fillStyle=i%2?'#7b542614':'#fffad313';c.fillRect(i,0,1,h)}
  for(let i=1;i<11062;i++){
   c.fillStyle=i%2?'#78512926':'#fffadb28'
   c.fillRect((i*i*31+97*i)%w,(i*32713+Math.floor(i*.3234))%h,1.4,.74)
  }
 })
 const film=print(512,128,(c,w,h)=>{
  c.fillStyle='#d7e6ea39';c.fillRect(0,0,w,h)
  for(let i=0;i<64;i++){
   c.strokeStyle=i%5?'#ffffff26':'#ffffff81'
   c.beginPath();c.moveTo(0,(i*71)%h);c.lineTo(w,(i*71)%h+11*sin(i));c.stroke()
  }
 },{transparent:true,depthWrite:false,roughness:.19,metalness:.057})
 return {card,film}
}
export function panelPallet(order,site,print){
 const {card,film}=packaging(print)
 const models=(order.slots||[order]).map(s=>mod(s.model||order.model))
 const mountName=order.mountName||order.parts?.[1]?.name||'Montageset'
 const branches=(order.parts??[]).flatMap(item=>item.branch?Array(item.qty).fill(item.branch):[])
 return panels(models,card,print,film,()=>{},[],{site,mountName,branches})
}
export function freight(g,print){
 const plan=g.plan,models=(plan.layout?.length?plan.layout:Array.from({length:plan.count||1},()=>plan))
  .map(slot=>mod(slot.model||plan.model)||mod('joly'))
 const d=device(g.receipt?.model||g.plan.design?.dev||g.dev)||device(models.length>2?'hms4':'hms')
 const {card,film}=packaging(print)
 const items=g.receipt?.items||[],parts=[]
 function register(id,item,node,kind){parts.push({id,index:items.indexOf(item),node,kind})}
 const a=panels(models,card,print,film,register,items),b=accessories(g,card,print,d,register)
 // The vehicle and pallet transforms move independently of the lid animation.
 // Avoid resetting every latch, lid, strap and terminal while the boxes stay shut.
 let lastOpening,lastRow
 const inspect=s=>{
  if(s!==lastOpening||g.freightRow!==lastRow)a.inspect(s,g.freightRow)
  if(s!==lastOpening)b.inspect(s)
  lastOpening=s;lastRow=g.freightRow
 }
 // Measure the actual goods once in their settled transforms. Empty flaps,
 // departing trucks and temporary lifting paths never affect a detail shot.
 const shape=(node,x,y,z)=>new T.Box3(V(-x/2,0,-z/2),V(x/2,y,z/2)).applyMatrix4(node.matrixWorld)
 const boxes=[]
 function measure(){
  inspect(0)
  for(const load of [a,b])load.cargo.updateWorldMatrix(true,true)
  boxes[1]=shape(a.cargo,a.length,a.cargo.userData.height,a.cargo.userData.width)
  for(const [j,{frame,l,w,h}] of b.cartons.entries())boxes[j+2]=shape(frame,l,h,w)
  inspect(4)
  for(const load of [a,b])load.cargo.updateWorldMatrix(true,true)
  for(const p of parts){
   p.bounds=new T.Box3().setFromObject(p.node)
   const tag=inspectionTags.get(p.node)
   if(tag)p.bounds.expandByObject(tag)
  }
 }
 function tray(id,s){
  const area=boxes[id].clone()
  if(id>2)area.translate(V(.164*blend(s,1.08,1.62),0,0))
  return area
 }
 function parcel(id,s){
  const area=tray(id,s)
  const u=blend(s,id-.93,id-.05)
  if(u>0){
   const open=new T.Box3()
   for(const p of parts)if(p.id===id)open.union(p.bounds)
   if(!open.isEmpty()){
    area.min.lerp(open.min,u);area.max.lerp(open.max,u)
   }
  }
  return area
 }
 function bounds(s,id,index=-1){
  if(id===1)return parcel(1,s)
  const area=new T.Box3()
  if(id&&s>=id&&index>=0)for(const p of parts)if(p.id===id&&p.index===index)area.union(p.bounds)
  if(!area.isEmpty())return area
  if(id)return parcel(id,s)
  // A small inverter may only fill the middle of its tray. Keep the whole
  // tray in the overview, including the edge closest to the camera.
  for(let i=1;i<=4;i++)area.union(parcel(i,s)).union(tray(i,s))
  return area
 }
 return {loads:[a,b],inspect,measure,bounds,parts,parcel}
}
