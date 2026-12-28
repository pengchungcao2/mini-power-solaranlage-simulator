import * as T from 'three'
// One opaque, mip-filtered sheet for all service-bay prints and louvers.
// The blades would be sub-pixel geometry on a phone. Keep a substantial
// frame in the model and let the corrugation blend to a midtone at range.
function serviceSheet(own,batch,tile){
 const regions={}
 const map=tile(own,512,256,c=>{
  const fill=(ink,x,y,w,h)=>{c.fillStyle=ink;c.fillRect(x,y,w,h)}
  const vent=(id,x,w,slats)=>{
   regions[id]=[x+4,4,w-8,248]
   fill('#849095',x,0,w,256)
   fill('#525e65',x+8,8,w-16,240)
   const pitch=236/slats
   for(let j=0;j<slats;j++){
    const y=10+j*pitch
    fill('#35434b',x+11,y,w-22,pitch*.45)
    fill('#6d797e',x+11,y+pitch*.45,w-22,pitch*.54)
    fill('#a0aaac',x+11,y+pitch*.45,w-22,1.3)
   }
   for(let a=x+39;a<x+w-12;a+=37)fill('#404d5680',a,10,2,236)
   fill('#35414a',x+8,8,w-16,3)
   fill('#c0c9cd',x+7,248,w-14,2)
  }
  vent('vent',0,160,29)
  vent('side',160,124,21)
  fill('#e7ebed',284,0,228,256)
  const print=(s,x,y,px,ink)=>{
   c.font='bold '+px+'px Arial, sans-serif'
   c.fillStyle=ink
   c.fillText(s,x,y,190)
  }
  regions.brand=[291,7,213,62]
  print('HUAWEI',301,55,47,'#25323c')
  fill('#bc3c37',301,60,185,3)
  regions.plate=[292,82,211,70]
  fill('#677378',295,85,205,64)
  fill('#d7dcde',298,88,199,58)
  print('LUNA2000',308,117,30,'#34414a')
  for(let i=0;i<4;i++)fill('#80898b',309+46*i,125,37,9)
  regions.warning=[289,159,96,96]
  c.beginPath();c.moveTo(337,163);c.lineTo(382,247);c.lineTo(292,247);c.closePath()
  c.fillStyle='#ffbe30';c.fill()
  c.lineWidth=5;c.strokeStyle='#293038';c.stroke()
  print('ϟ',322,235,54,'#293038')
 })
 map.wrapS=map.wrapT=T.ClampToEdgeWrapping
 const positions=[],uv=[],indices=[]
 function decal(name,x,y,z,w,h,side=0){
  const [u,v,a,b]=regions[name],start=positions.length/3
  for(const [i,j] of [[0,0],[1,0],[1,1],[0,1]]){
   const dx=(i-.5)*w
   positions.push(x+(side?0:dx),y+(.5-j)*h,z-side*dx)
   uv.push((u+i*a)/512,1-(v+j*b)/256)
  }
  indices.push(start,start+2,start+1,start,start+3,start+2)
 }
 function finish(){
  const geo=own(new T.BufferGeometry())
  geo.setAttribute('position',new T.Float32BufferAttribute(positions,3))
  geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
  geo.setIndex(indices)
  geo.computeVertexNormals()
  return batch('Huawei · service markings',geo,own(new T.MeshStandardMaterial({map,roughness:.65,metalness:.1})),[[0,0,0]])
 }
 return {decal,finish}
}
// Industrial plant scenery, in metres. Only the leading service bay needs
// high frequency detail. Additional bays share the equipment silhouettes.
export function parkEquipment(p,batch,cube,metal,own,tile,shadow){
 const gray=0x9ca5a8,white=0xe7ebed,steel=0x596268,vent=0x35404a,dark=0x202830
 const body=[],details=[],slabs=[],seals=[],lights=[],bolts=[],markers=[]
 const sheet=serviceSheet(own,batch,tile)
 const center=new T.Vector3(0,1.3,p.units[0].z)
 for(const {kind,x,y,z,w,h,d,first} of p.units){
  const front=d/2,container=kind==='container',inv=kind==='inverter'
  const plinth=inv?.75:d+.32
  slabs.push([x,.08,z,w+.36,.16,plinth,0,0,0x939596])
  shadow(x,z,w+.36,plinth,.026)
  if(!inv)shadow(x,z,w,d,.164)
  const piece=(a,b,c,width,height,depth,color=white,near=false)=>{
   if(!near||first)(near?details:body).push([x+a,y+b,z+c,width,height,depth,0,0,color])
  }
  const cover=(a,b,width,height,color,near=false)=>piece(a,b,front-.016,width,height,.028,color,near)
  const trim=(a,b,width,height,color)=>piece(a,b,front+.001,width,height,.006,color,true)
  const label=(name,a,b,width,height)=>{
   if(first)sheet.decal(name,x+a,y+b,z+front+.005,width,height)
  }
  const grille=(a,b,width,height)=>{
   piece(a,b,front-.009,width,height,.023,steel)
   label('vent',a,b,width-.006,height-.006)
  }
  if(inv){
   for(const side of [-1,1]){
    piece(side*.38,-.16,-.122,.053,1.02,.067,steel)
    piece(side*.38,-.63,-.122,.212,.04,.32,gray)
    piece(side*.38,.015,0,.048,.03,.17,steel)
   }
   piece(0,.27,-.178,1.04,.081,.036,gray)
   piece(-.015,.376,-.032,1.018,.712,d-.068,gray)
   piece(-.015,.376,front-.052,1.018,.712,.094)
   piece(.5,.4,-.062,.048,.481,.21,steel)
   piece(-.015,.378,front-.003,.096,.07,.006,dark)
   for(const sign of [-1,1])seals.push([x-.015+sign*.048,y+.378,z+front-.003,.035,.035,.006,Math.PI/2])
   for(const b of [.044,h-.026])for(let j=-2;j<=2;j++)bolts.push([x-.015+j*.196,y+b,z+front-.004,.01,.01,.008,Math.PI/2])
   for(const a of [-.5,.47])for(const b of [.175,.573])bolts.push([x+a,y+b,z+front-.004,.01,.01,.008,Math.PI/2])
   if(first){
    label('brand',-.226,.575,.412,.12)
    label('warning',.38,.164,.083,.083)
    for(let i=0;i<3;i++)lights.push([x-.037+i*.022,y+.389,z+front+.001,.009,.012,.003])
    sheet.decal('side',x+.526,y+.414,z-.064,.198,.46,1)
    for(let i=0;i<12;i++)piece(-.43+i*.048,.013,-.012,.025,.026,.067,vent,true)
   }
  }else if(!container){
   // 215-2S10 manual figures 2-2/3. One pressure relief panel, two
   // recessed fork pockets per side and a separate filter at the inlet.
   piece(0,1.126,-.019,w-.012,h-.164,d-.038)
   piece(0,.121,0,w,.078,d,gray)
   for(const a of [-.719,.719])piece(0,.041,a,w,.082,.362,gray)
   piece(0,.041,0,w,.082,.198,gray)
   piece(0,h-.006,0,.812,.008,1.355,gray,true)
   piece(0,h-.001,0,.79,.002,1.335,white,true)
   piece(0,1.135,front-.022,w-.018,1.91,.039)
   grille(.035,1.125,.64,.491);grille(.035,.589,.64,.558)
   grille(-.416,.644,.124,.672);grille(-.416,1.331,.124,.091)
   cover(-.416,1.125,.084,.192,dark)
   trim(-.416,1.106,.029,.035,0xb03d26);trim(-.416,1.185,.018,.018,gray)
   cover(.47,1.119,.042,.183,dark)
   piece(.47,1.119,front+.011,.023,.146,.024,steel,true)
   cover(0,1.963,.636,.047,dark)
   if(first){
    for(let i=0;i<10;i++)lights.push([x+(i-4.5)*.029,y+1.963,z+front-.001,.024,.009,.004])
    lights.push([x+.296,y+1.963,z+front-.001,.016,.016,.004])
    trim(-.296,1.963,.016,.016,steel)
   }
   for(const side of [-1,1]){
    piece(side*(w*.5-.004),1.147,.819,.008,1.866,.012,gray,true)
   }
  }else{
   piece(0,h/2,-.01,w-.061,h-.082,d-.082,gray)
   for(const side of [-1,1]){
    for(const a of [-w/2+.065,w/2-.065])piece(a,h/2,side*(front-.066),.13,h,.132)
    for(const b of [.082,h-.081])piece(0,b,side*(front-.082),w-.018,.158,.164,white)
    piece(side*(w/2-.026),2.151,0,.052,1.02,d-.55,vent)
    if(first)sheet.decal('side',x+side*(w/2+.003),y+2.151,z,d-.55,1.02,side)
    for(const a of [-.527,.527])piece(side*(w/2-.018),.865,a,.036,1.312,1.028)
    piece(side*(w/2-.012),.855,0,.024,.044,.39,steel)
   }
   for(let j=0;j<29;j++)piece(-2.87+j*.205,h-.021,0,.065,.037,d-.19,white,true)
   grille(-2.44,2.139,.865,.999)
   label('brand',-1.52,2.302,.573,.167)
   label('plate',-1.52,2.13,.37,.123)
   for(const a of [-.72,.88,2.48])label('warning',a,1.43,.144,.144)
   for(let j=0;j<10;j++)cover(-2.438,.236+j*.133,.966,.113,white)
   for(let j=0;j<6;j++){
    const a=-1.52+j*.8
    piece(a,1.445,front-.036,.783,2.543,.051)
    trim(a,.662,.771,.014,gray)
    const side=j%2===0?-1:1
    trim(a+side*.315,1.445,.019,2.475,gray)
    cover(a-side*.078,.902,.223,.026,steel)
    trim(a-side*.093,.927,.039,.096,steel)
    for(let k=0;k<4;k++)trim(a+side*.363,.323+k*.739,.034,.071,steel)
    if(j===4){grille(a,1.97,.46,.85);grille(a,1.254,.41,.275)}
   }
  }
  if(first&&!inv){
   for(const s of [-1,1]){
    const a=x+s*(w/2+.26),b=z+front+.35
    markers.push([a,.394,b,.052,.77,.052,0,0,0xf2ab27])
    shadow(a,b,.12,.12,.026)
    for(const height of [.33,.59])markers.push([a,height,b,.054,.106,.054,0,0,dark])
   }
  }
 }
 const paint=own(new T.MeshStandardMaterial({roughness:.48,metalness:.18}))
 const cast=batch('Huawei · enclosures',cube,paint,body)
 cast.castShadow=true
 const plinths=batch('Concrete pads',cube,own(new T.MeshStandardMaterial({})),slabs)
 plinths.receiveShadow=true
 const round=own(new T.CylinderGeometry(1,1,1,10))
 const close=[
  sheet.finish(),
  batch('Huawei · louvers and latches',cube,paint,details),
  batch('Indicator lenses',round,own(new T.MeshStandardMaterial({color:dark})),seals),
  batch('Captive screws',round,metal,bolts),
  batch('Status strips',cube,own(new T.MeshBasicMaterial({color:0x5dec9c})),lights),
  batch('Safety posts',round,paint,markers)
 ].filter(Boolean)
 return eye=>{
  const visible=eye.distanceToSquared(center)<48**2
  for(const mesh of close)mesh.visible=visible
 }
}
