// Case enclosures in metres [width, height, depth]. Handles, antennae, grips,
// sockets and feet can project beyond the casing. Illustrations are never a
// drilling or wiring template. Use the product manual for actual clearances.
import {maxCase,maxPack,maxTower} from './solarbank-max.js'
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'
import {hmsFamily} from './hms-terminals.js'
import {commercialHuawei} from './huawei-commercial.js'
import {hmsBody,hoymilesBracket} from './hms-body.js'
import {wallBottom,stringSocket as sunSocket} from './lab-inverter-cases.js'
import {nepBody} from './nep-bdm600x.js'
import {streamCase,streamACCase,streamExpansion,streamBody} from './stream5000.js'
import {solarbankTerminals,ultraTerminals,sideTerminals,sideOffset,hiBatterySize,hiBatterySockets} from './storage-terminals.js'
import {storageCases,advancedStorage,advancedMicros,envertechEar,abClassic,pvController} from './lab-advanced-models.js'
import {marstekCabinet} from './marstek-cabinets.js'
import {felicity} from './lab-felicity.js'
import {apxLayer,haierPack,hsModule,solaxHV} from './lab-battery-interfaces.js'
import {sungrowSBR,growattAXE,growattAura,hoymilesLB,industrialLuna,dataCollar,flowMix,flowRadio,flowUnderside} from './storage-faces.js'

const white=0xe7e9ea, coal=0x32353a, green=0x249d8d
// Solarbank 3 / 4 installation drawings give B x T x H, not B x H x T.
// In particular AE103 is 355 mm high. The German sales sheet reverses H/T.
// SolarFlow, HiBattery and HMS are ordered W x H x D in their spec tables.
// Values for less common reference casings are approximate family envelopes.
const cases={
 ...storageCases,
 sb1:[.42,.24,.232],sb2pro:[.46,.249,.254],sb2plus:[.46,.249,.254],sb2ac:[.46,.249,.254],
 sb3pro:[.46,.279,.254],sb4pro:[.46,.355,.305],...maxCase,
 bp1600:[.46,.2175,.233],bp2700:[.46,.2175,.233],bp5000:[.46,.3325,.254],
 sf2400acplus:[.326,.294,.251],sf2400pro:[.326,.294,.251],sf2400ac:[.410,.088,.3036],
 sf800plus:[.357,.242,.236],sf1600acplus:[.357,.269,.2363],sf800pro:[.3386,.358,.226],sf800pro2:[.355,.276,.2363],
 sf3000mixacplus:[.462,.82,.234],sf4000mixacplus:[.462,.82,.234],sf4000mixpro:[.462,.82,.234],
 ab1000:[.35,.1865,.2],ab2000:[.35,.298,.2],ab2000x:[.348,.292,.224],ab2000s:[.35,.298,.2],ab2000l:[.326,.214,.266],
 // AB housings exclude the projecting handles, added by expansion().
 ab3000x:[.410,.194,.32],ab3000l:[.326,.283,.257],sf800:[.274,.047,.231],hyper2000:storageCases.hallhyper2000,aio2400:[.427,.657,.15],
 hb4020x:[.52,.384,.199],hb4020ac:hiBatterySize,hb4020s:[.52,.275,.199],hb1920ac:[.46,.203,.24],
 stream5000:streamCase,streamac5000:streamACCase,stream5000ext:streamExpansion,
 streamultra:[.255,.458,.284],streamultrax:[.420,.46,.294],streamacpro:[.254,.458,.255],
 sxt500:[.536,.307,.379],sxt500pro:[.536,.307,.379],sxtb500:[.536,.242,.314],
 venusd:[.48,.145,.385],venusdext:[.48,.202,.32],venusa:[.40,.168,.285],venusaext:[.40,.108,.285],
 jupitercplus:[.48,.23,.32],jupitercplusext:[.48,.165,.32],venusc:[.45,.55,.2],venuse2:[.56,.69,.201],venuse3:[.48,.624,.153],
 jupiterc:[.265,.417,.228],jupitere:[.365,.538,.268],msa2:[.455,.457,.22],b2500d:[.175,.350,.309],aura5000:[.45,.53,.198],
 hbp80:[.767,.27,.26],hbp50:[.767,.27,.26],lb16dg3:[.41,.886,.236],lb15dg3:[.41,.886,.236],lb6dg3:[.41,.519,.236],
 hione8bg3:[.62,.36,.255],axe50l:[.65,.14,.35],apx50pb1:[.69,.295,.185],hv11550v2:[.474,.647,.193],tbat58v2:[.474,.708,.193],
 bosg25pro:[.44,.15,.57],bosg51pro:[.44,.133,.585],ths102:[.600,.225,.376],tbhs51:[.600,.168,.376],
 us2000c:[.442,.089,.41],us3000c:[.442,.132,.42],us5000c:[.442,.161,.42],seg51prob:[.44,.133,.54],
 sbr096:[.625,.545,.33],sef5proc:[.404,.547,.141],luxe48100lg04:[.44,.665,.175],
 // Felicitysolar EU catalogue 2026, PDF pp. 16–19 and model user guides,
 // Appendix I. Upright product W/H/D, not carton size or table order.
 fla48206wg1eu:[.450,.787,.249],flb48230wg1h:[.450,.683,.258],flb48100wg1h:[.450,.650,.174],
 fla48230eu:[.450,.783,.274],fla48280tg2eu:[.435,.880,.247],fla48460tg2eu:[.570,.980,.250],
 flb48314tg1h:[.450,.895,.235],fla48280eu:[.480,1.100,.300],flb48314tg1:[.450,.895,.235]
}
const series=key=>cases[key]||(/^pvhub/.test(key)?cases[key.slice(0,9)]:/^luna\d{3}/.test(key)?[1.15,2.1,1.8]:
 /^luna/.test(key)?(key.endsWith("1")?[.59,.36,.255]:[.67,.36,.15]):/^apx/.test(key)?[.69,.295,.185]:/^fl[a-b]/.test(key)?[.58,.88,.25]:[.5,.4,.21])
const extensionNames={bp2700:'BP2700',bp5000:'BP5000',bp1600:'BP1600',hb4020s:'HB-4020-S',
 stream5000ext:'STREAM 5000',ab3000l:'AB3000L',ab3000x:'AB3000X',ab2000l:'AB2000L',ab2000x:'AB2000X'}
const withHandles=key=>key==='luxe48100lg04'?.474:key==='bosg25pro'?.53:key==='ab3000x'?.4775:key==='ab3000l'?.394:key==='ab2000l'?.392:key==='ab2000x'?.388:key==='sf1600acplus'?.3925:series(key)[0]
export function batteryWidth(key,packs=[]){
 if(key==='tbat58v2'||key==='hv11550v2')return series(key)[0]*(1+packs.length)+.35*packs.length
 return Math.max(withHandles(key),...packs.map(withHandles))
}
export {series as batteryCase,expansion as expansionModel}

// Side power connection, back cooling ribs and small access screws.
function cooler(s,w,h,d){
 const z=-d/2
 s.box(0,h*.50,z+.026,w*.952,h*.99,.014,coal,.004)
 s.offset(0,.003,z,()=>s.fins(w*.82,h-.005,.024,Math.ceil(w*72),0x46484b))
 for(const x of twice){
  s.box(x*w*.44,h*.5,z+.013,w*.047,h*.977,.024,0x44464a,.003)
  for(const y of [.12,.87])s.pin(x*w*.44,h*y,z+.0005,.003,.004,metal)
 }
}
function side(s,w,h,d,pairs=0){
 s.jack(-w*.5,h*.65,-d*.219,-1,.014,'ac')
 for(const a of twice)for(let row=0;row<pairs;row++){
  // Keep the first lead datum and clear the side handle on the 800 Pro.
  const y=h*(.585+(pairs===4?-.105:.135)*row)
  s.jack(w*.5,y,d*(-.236+a*.076),1,.0085,'pv')
 }
}
// Front view: -X is left. Short panel sockets share the housing mesh.
// The first terminal per circuit is the schematic cable endpoint.
function socket(s,x,y,z,dir,port=null,r=.009,depth=.009){
 s.pin(x+dir*depth*.45,y,z,r,depth,ink,'x','body',10)
 s.pin(x+dir*depth,y,z,r*.62,.001,0x080a0c,'x','body',8)
 if(port)s.anchor(port,x+dir*depth,y,z)
}
function lid(s,x,y,z,dir){
 s.box(x+.004*dir,y,z,.012,.052,.054,coal,.004)
 s.pin(x+.010*dir,y,z,.022,.005,ink,'x')
 s.box(x+.013*dir,y+.021,z,.006,.007,.043,boot)
}
function solarbankSockets(s,w,h,d,four){
 const {ac,pv}=solarbankTerminals(four,w,h+.010,d)
 const x=w/2,z=ac[2],acY=ac[1]-.010
 const width=d*(four?.296:.245)
 for(const dir of twice){
  s.box(x*dir,h*.5,z,.004,h*.94,width,0x393d43,.002)
  // The return of the moulded grip has a thin raised shoulder and an
  // alignment triangle. The service strip is separate from the grip.
  const y=h*.84,dz=d*.127
  s.box(dir*(x+.001),y+.015,dz,.002,.003,d*.404,coal,.001)
  s.box(dir*(x+.0016),y+.015,dz,.001,.001,d*.323,metal)
  if(!four){
   const p=(u,v)=>[dir*(x+.001),h*.950+v,dz-dir*u]
   s.facet(p(-.006,.005),p(0,-.005),p(.006,.005),p(.006,.005),ink)
   const q=(u,v)=>[dir*(x+.0013),h*.950+v,dz-dir*u]
   s.facet(q(-.004,.0038),q(0,-.0028),q(.004,.0038),q(.004,.0038),0x6a6b6e)
  }
  for(const height of [.055,.946])for(const end of twice){
   s.pin(dir*(x+.0024),h*height,z+end*(width*.5-.006),.0025,.0013,metal,'x','body',8)
   s.pin(dir*(x+.0031),h*height,z+end*(width*.5-.006),.0011,.0004,ink,'x','body',6)
  }
 }
 for(let row=0;row<4;row++){
  const y=pv[row][1]-.010
  s.plate(-x-.0022,y,z,.048,.045,.009,0x272b30,-1,'body')
  for(const sign of twice)s.pvJack(pv[row][0],y+sign*.010,z+sign*.010,sign,true)
  s.label('PV '+(row+1),-x-.0027,y-.009,z+.012,.018,.009,'#d7dcdf',0,0,{yaw:-Math.PI/2,fit:true})
  s.anchor('pv'+row,pv[row][0],y,z)
  if(!row)s.anchor('pv',pv[row][0],y,z)
 }
 const groundZ=z-(four?.016:0)
 s.pin(-x-.003,h*.119,groundZ,.0075,.002,rim,'x','body',10)
 s.pin(-x-.005,h*.119,groundZ,.0046,.0026,metal,'x','body',6)
 s.pin(-x-.0065,h*.119,groundZ,.0023,.001,coal,'x','body',6)
 s.pin(x+.003,acY,z,.017,.005,0x55595e,'x','body',8)
 // The centre of the mains connector stays at the harness datum.
 for(const sign of [-1,0,1])s.pin(x+.01445,acY+(sign?-.003:.004),z+sign*.0048,.00145,.0003,metal,'x','body',8)
 if(four){
  s.pin(-x-.004,h*.118,z+.012,.010,.005,boot,'x')
  s.pin(-x-.007,h*.118,z+.012,.008,.002,0x52585c,'x')
  s.box(x+.004,h*.847,z,.010,.038,.038,ink,.004)
  socket(s,x,acY,z,1,'ac',.013,.014)
  dataCollar(s,x,h*.661,z,.012)
  lid(s,x,h*.478,z,1)
  s.pin(x+.002,h*.223,z,.026,.008,metal,'x')
  s.pin(x+.006,h*.223,z,.022,.001,coal,'x','body',20)
  for(let i=-3;i<=3;i++)s.box(x+.007,h*.223+i*.005,z,.0015,.002,.037-i*i*.0016,metal)
 }else{
  // E2700 Pro overview, page 6: fluted return, centre screw
  // between grid and backup, and the pull under the cover.
  for(let i=-6;i<=6;i++){
   const u=z+i*.004
   for(const [a,b] of [[.056,.272],[.496,.595],[.794,.944]])
    s.box(x+.0023,h*(a+b)*.5,u,.0008,h*(b-a),.001,0x53575e)
  }
  s.pin(x+.0028,h*.556,z,.003,.0015,metal,'x','body',8)
  s.pin(x+.0036,h*.556,z,.0014,.0005,ink,'x','body',6)
  socket(s,x,acY,z,1,'ac',.013,.014)
  lid(s,x,h*.385,z,1)
  s.box(x+.012,h*.385-.020,z,.004,.008,.024,0x555961,.002)
 }
}

// Flush touch markings and light diffuser on the single glass panel.
// The backlight follows the existing status material, including power-off.
function solarbankPanel(s,w,h,z,t,slope,four){
 const y=four?h*.881:t+h*.042
 const depth=v=>four?z-(v-t)*slope/(h-t):z+.00036
 const point=(u,v,bias=.0015)=>[u,v,depth(v)+bias]
 const strip=(a,b,v,l,c,finish='glass',bias=.0015)=>
  s.facet(point(a,v,bias),point(b,v,bias),point(b,v+l,bias),point(a,v+l,bias),c,finish)
 if(four){
  s.box(0,t,z,w*.73,.0015,.0009,0x9b9ea1)
  strip(-w*.496,w*.496,h-.003,.0027,[0x777a7b,0x91969b,0xd4d7da,0xe6e8ec],'body',.00015)
  const pitch=-Math.atan2(slope,h-t)
  s.display(0,y,depth(y)+.0019,w*.139,h*.085,pitch)
  for(const n of twice){
   // The centre meter sits between two tapered brackets on the black glass.
   const x=n*w*.089
   s.facet(point(x-.001,y-.011),point(x+.001,y-.011),
    point(x+.001+n*.004,y+.011),point(x-.001+n*.004,y+.011),0xc7c8c8,'glass')
   s.label(n<0?'PV':'AC',n*w*.206,y,depth(y)+.0018,.024,.016,'#d7e4ed',pitch,0,{fit:true})
   for(let j=0;j<3;j++){
    const u=n*w*(.145+j*.014)
    strip(u-.0018,u+.0018,y-.0006,.0012,0xa7adb3)
   }
  }
 }else{
  // The E2700 has a narrow recess and a bright return just below the glass.
  const u=w*.362
  strip(-u,u,t,h*.082,[0x070b0f,0x101217,0x191c1f,0x101419],'glass',0)
  strip(-u,u,t,h*.015,[0xa8a7a5,0x434447,0x8f8d8a,0xe1e0df],'body',.00042)
 }
 const end=w*(four?.289:.248),inner=end*.65,v=four?h*.811:y-.004
 const glow=0xe6faff,dim=0x223541
 strip(-end,-inner,v,.0027,[dim,glow,glow,dim],'led',.00184)
 strip(-inner,inner,v,.0027,glow,'led',.00184)
 strip(inner,end,v,.0027,[glow,dim,dim,glow],'led',.00184)
 // Power and pairing symbols, drawn as thin tracks on the tilted face.
 const x=w*(four?.319:.337),tone=0x7dacc5
 const arc=(a,r)=>point(-x+Math.sin(a)*r,y+Math.cos(a)*r)
 for(let i=0;i<16;i++){
  const a=.52+i*(Math.PI-.52)/8,b=a+(Math.PI-.52)/8
  s.facet(arc(a,.0033),arc(b,.0033),arc(b,.0044),arc(a,.0044),tone,'glass')
 }
 strip(-x-.00055,-x+.00055,y+.0003,.0049,tone)
 for(const n of twice){
  strip(x+n*.003-.0005,x+n*.003+.0005,y-.004,.008,tone)
  strip(x-.0035,x+.0035,y+n*.004-.0005,.001,tone)
 }
 strip(x+.004,x+.006,y+.005,.002,tone)
 if(!four)for(const side of twice){
  const u=x*side
  strip(u-.007,u+.007,y-.011,.0014,0x464b50,'glass',.0017)
  strip(u-.004,u+.004,y-.011,.0014,tone,'led',.00195)
 }
}

// Sloping metal facets on the long Solarbank, and the shorter, upper glass
// bezel on E5000 Pro. Labels and the display follow the sloping surfaces.
function anker(s,key,w,h,d){
 const four=key==='sb4pro',z=d/2
 const pro=four||key==='sb3pro'
 const slope=four?.019:.015,lip=z-slope,t=h*(four?.764:.53),a=four?.73:.724
 const tint=four?0x58595e:0x505054
 const base=four?[0x57595f,0x69696b,0xbdb9b5,0x88878b]:pro?[0x525253,0x484749,0x646263,0x777577]:[0x393a3b,0x333438,0x515257,0x666568]
 const top=four?[0x090d12,0x10151a,0x595c5e,0x15191c]:pro?[0x9a9798,0x908e90,0xd2d0cb,0xe3e1df]:[0x858489,0x848386,0xa0a1a1,0xc0c0bf]
 s.box(0,h/2,.014-slope/2,w,h,d-.028-slope,tint,.004)
 cooler(s,w,h,d)
 const band=h*.082
 s.bevel(w,h,lip-.0004,slope,a,t,t+band,[base,top,pro?[0x616163,0x76767a,0x97989a,0xb3b4b5]:0x6e7073],four)
 for(const n of twice){
  s.box(n*w*.418,h-.00015,0,w*.06,.001,d*.67,coal)
  for(let i=0;i<4;i++)s.box(n*w*(.397+i*.012),h+.0004,0,.001,.0005,d*.64,0x444749)
 }
 s.box(0,h+.0002,.006,w*.70,.0008,d*.736,pro?0x505155:0x898b8e)
 if(pro){
  s.box(0,h+.00065,.006,w*.687,.0003,d*.717,four?0x68696e:0x67696b)
  for(const n of twice)for(const e of twice){
   s.pin(n*w*.322,h+.0008,.006+e*d*.322,.0028,.0006,0x56595d,'y','body',8)
   s.pin(n*w*.322,h+.001,.006+e*d*.322,.0013,.0004,0x272a2e,'y','body',6)
  }
 }
 const angle=Math.atan2(slope,t)
 const face=(y)=>lip-.0004+y*slope/t+.0008
 const first=key==='sb1'
 const brand=h*(four?.655:first?.411:.84)
 const textTilt=four||first?angle:-Math.atan2(slope,h-t-band)
 const front=y=>four||first?face(y):lip+(h-y)*slope/(h-t-band)+.0005
 if(pro)solarbankPanel(s,w,h,z,t,slope,four)
 else{
  const y=t+h*.041
  s.box(0,y,z,w*.67,h*.064,.0018,boot,0,'glass')
  s.box(0,y,z+.0017,w*.438,.0024,.0008,0xf6ffff,0,'led')
  for(const dir of twice)s.pin(dir*w*.33,y,z+.0013,.003,.0018,0xbee9ff,'z','led')
 }
 const f=four?.146:.174
 s.label('ANKER',0,brand,front(brand),w*(pro?.185:f*2),w*(pro?.064:.055),'#fff',textTilt,0,{fit:pro})
 s.label('S O L I X',0,brand-w*.041,front(brand-w*.041),w*(pro?.183:f*1.6),w*.04,'#fff',textTilt,0,{fit:pro})
 const name=four?'SOLARBANK 4':'SOLARBANK '+key[2]
 const mark=h*(four?.068:pro?.102:.087)
 s.label(name,0,mark,face(mark),w*(pro?.134:.174),w*.022,'#f8f8f8',angle,0,{fit:pro})
 if(pro){
  const y=mark-.0095,edge=(u,v)=>[u,v,face(v)]
  s.facet(edge(-.014,y-.004),edge(.014,y-.004),edge(.014,y+.004),edge(-.014,y+.004),0xc0c0c2)
  s.label('P R O',0,y,face(y)+.00052,.024,.009,'#49494c',angle,0,{fit:true})
  s.grip(w,h,d,h*.84,ink,d*.127)
  solarbankSockets(s,w,h,d,four)
 }else{
  s.grip(w,h,d)
  side(s,w,h,d,2)
 }
}

// SolarFlow 800 §6.2. The loose unit has its short leads folded closer
// to the case. Mounted, they hang into the gap above the AB battery.
function hub(s,w,h,d,mounted=false){
 const z=d/2,drop=mounted?.102:.050
 s.box(0,h*.5,0,w,h,d,0x6a6d74,.016)
 s.box(0,h*.578,z-.006,w-.012,h*.726,.018,0x54575c,.009)
 for(let j=-13;j<=13;j++)
  s.box(0,h*.578+j*.006,z+.004,w*.943,.002,.003,0x34363b)
 for(const n of twice){
  s.box(n*w*.24,h+.011,0,.018,.041,.013,metal,.002)
  s.box(n*w*.409,h+.013,0,.036,.034,.013,metal,.006)
  s.pin(n*w*.407,h+.018,.007,.0065,.002,ink)
  s.pin(n*w*.303,h+.008,.007,.005,.002,ink)
 }
 s.box(0,h+.029,0,w*.54,.011,.014,metal,.003)
 for(let i=0;i<2;i++){
  const u=-.082+.056*i
  s.box(u,-.004,.005,.024,.013,.017,ink,.003)
  for(const j of twice){
   const x=u+j*.012
   s.lead([[u+j*.004,-.009,.005],[u+j*.005,-drop*.31,.005],
    [x,-drop*.51,.005],[x,-drop+.019,.005]],.0026)
   s.pin(x,-drop+.011,.005,.007,.022,ink,'y')
   s.pin(x,-drop+.018,.005,.0077,.003,coal,'y')
   s.pin(x,-drop+.0007,.005,.004,.0015,boot,'y')
  }
  s.anchor('pv'+i,u,-drop,.005)
  if(!i)s.anchor('pv',u,-drop,.005)
 }
 s.pin(.014,-.006,0,.012,.014,ink,'y','body',8)
 s.pin(.086,-.007,0,.007,.018,ink,'y')
 s.pin(.086,-.023,0,.004,.031,boot,'y')
 s.pin(w/2+.006,h*.71,0,.010,.014,ink,'x')
 s.lead([[w/2+.009,h*.71,0],[w/2+.043,h*.71-.004,0],[w/2+.084,h*.71,0]],.004)
 s.jack(w/2+.082,h*.71,0,1,.013,'ac')
 s.label('ZENDURE',-.089,.025,z+.0004,.051,.011,'#3f4246',0,0,{fit:true})
 for(const n of [-1,0,1])s.pin(.084,.025+n*.009,z+.0004,.002,.001,0xffffff,'z','led')
 s.button(.111,.025,z+.0005,.010,0)
}

function zendure(s,key,w,h,d){
 const tall=key.includes('mix'),pro=key.endsWith('pro')||key.endsWith('pro2')
 const flow24=key==='sf2400acplus'||key==='sf2400pro'
 const z=d/2,x=w/2,head=key==='sf2400ac'
 const compact=key.startsWith("sf800")||key==="sf1600acplus"
 const band=tall?.105:head?h:compact?.081:h*.241
 const colour=tall?0x9ea6ad:0xaaafb6,baseH=h-band
 if(!head){
  s.box(0,baseH*.5,.014,w,baseH-.001,d-.028,colour,.006)
  s.box(0,baseH,.015,w-.004,.003,d-.034,ink)
 }
 s.box(0,h-band*.5,.014,w,band-.001,d-.028,0xb7bac0,.007)
 cooler(s,w,h,d)
 if(!head&&!compact)s.grip(w,h,d,tall?h*.493:h-band*.47,ink,flow24?d*.107:d*.041)
 const cy=h-band*.46
 if(compact){
  const span=key==='sf1600acplus'?(withHandles(key)-w)/2:key==='sf800pro2'?.01885:key==='sf800plus'?.018:.019
  for(const n of twice){
   s.box(n*(x+span-.003),baseH-.016,.006,.006,.019,d*.439,green,.002)
   for(const tip of twice)s.box(n*(x+span/2-.0005),baseH-.016,.006+tip*d*.189,span+.001,.019,.016,green,.002)
   s.box(n*x,baseH-.015,.006,.005,.021,d*.411,metal,.002)
   s.box(n*(x+.002),baseH-.015,-d*.385,.004,.034,.048,metal,.002)
   s.box(n*(x+.008),baseH-.015,-d*.48,.017,.034,.004,metal,.001)
   for(const a of twice)s.pin(n*(x+.009),baseH-.015+.008*a,-d*.48,.003,.005,ink)
  }
  s.box(0,baseH-.002,.009,w+.009,.008,d-.021,0xc0c3c6,.003)
  s.box(0,baseH*.5,z+.0002,w-.02,.0015,.0006,0x697280)
  flowUnderside(s,(key==='sf800pro'||key==='sf800plus'?-1:1)*w*.343,0)
 }
 s.plate(0,cy,z+.0005,w*.288,band*.416,band*.21,0x78797e,0,'body')
 s.plate(0,cy,z+.0009,w*.28,band*.398,band*.21,boot)
 for(let j=-2;j<=2;j++)s.box(j*.004,cy,z+.0013,.0027,.008,.00045,0xffffff,0,'led')
 for(const n of twice){
  s.pin(n*w*.091,cy,z+.0012,.0019,.00045,0xf8ffff,'z','led')
  for(let j=0;j<4;j++)s.box(n*(w*.464-.004*j),h+.0003,.012,.0009,.0006,d*.763,0x7d7e81)
 }
 s.pin(x*.655,cy,z,.010,.005,metal)
 s.pin(x*.655,cy,z+.0032,.007,.002,0xd1d2d3)
 if(!head&&!compact)s.pin(-w*(tall?.277:.351),h+.006,-d*.308,.0047,.026,ink,'y')
 s.label('ZENDURE',-w*.313,cy,z+.0007,w*.232,.021,'#4e545e')
 if(!head)s.label(key.replace(/^sf/,'SolarFlow ').replace('acplus',' AC+').replace('mix',' Mix').replace('pro2',' Pro 2').replace('pro',' Pro').replace('plus',' Plus').toUpperCase(),
   0,h*.108,z+.0007,w*.50,.016,'#f1f3f5')
 if(tall)return flowMix(s,key,w,h,d)
 if(key==='sf1600acplus'){
  // SolarFlow 1600 AC+ manual §4.1, items 6/7 on the left, 8 on the right.
  const y=h-.044
  s.plate(-x-.0005,y,-.029,.049,.048,.007,coal,-1,'body')
  s.pin(-x-.005,y,-.029,.019,.009,ink,'x','body',8)
  socket(s,-x,y,-.029,-1,'ac',.014,.017)
  lid(s,-x,y,.043,-1)
  for(const a of twice)s.pin(-x-.002,y-.021,.002+a*.006,.004,.005,metal,'x','body',6)
  s.box(x+.0025,y,.007,.006,.046,.09,coal,.003)
  s.offset(.005,0,0,()=>{
   dataCollar(s,x,y,.031,.011)
   flowRadio(s,x,y,-.012)
  })
  return
 }
 if(key==='sf800pro'||key==='sf800plus'){
  // SolarFlow 800 family manuals §6.2: Plus has two pairs on the left,
  // Pro has two four-socket banks on the right, with a central antenna.
  const side=pro?1:-1,y=h-.044
  s.jack(-side*x,y,pro?-.049:-.028,-side,.011,'ac')
  if(pro)lid(s,-x,y,.049,-1)
  flowRadio(s,x,y,pro?.012:.039)
  if(pro){
   socket(s,x,y,-.020,1,null,.007)
   for(const a of twice)s.box(x,y,.065*a,.005,.056,.055,coal,.004)
  }
  for(let i=0;i<(pro?4:2);i++){
   const v=pro?h-.03-(i%2)*.028:y,u=pro?(i<2?-.065:.065):.036-i*.072
   if(!i)s.anchor('pv',(x+.0085*2.85)*side,v,u)
   for(const a of twice)s.jack(x*side,v,u+.014*a,side,.0085,'pv')
   s.anchor('pv'+i,(x+.0085*2.85)*side,v,u)
  }
  return
 }
 if(flow24||key==='sf800pro2'){
  const {ac,pv}=pro?sideTerminals(key,w,h+.010,d):{ac:[-x-.018,h*.652+.010,-d*.286]}
  socket(s,-x,ac[1]-.010,ac[2],-1,'ac',.013,-x-ac[0])
  if(compact){
   // SolarFlow 800 Pro 2, Fig. 6.2. Two paired banks flank the
   // communication sockets on the right, with both AC ports on the left.
   lid(s,-x,ac[1]-.010,.061,-1)
   flowRadio(s,x,h-.044,.011)
   socket(s,x,h-.044,-.021,1,null,.007)
   for(const z of [-.059,.065])s.box(x,h-.044,z,.005,.056,.055,coal,.004)
  }else{
   lid(s,-x,h*.465,-d*.286,-1)
   const z=-d*.286
   s.box(-x,h*.244,z,.005,.034,.034,metal,.003)
   s.pin(-x-.005,h*.244,z,.011,.010,ink,'x','body',12)
   s.pin(-x-.011,h*.244,z,.008,.003,rim,'x')
   dataCollar(s,x,h*.335,z,.008)
   flowUnderside(s,.113,0)
   for(const a of twice){
    for(let i=0;i<20;i++)s.box(a*x,h*(.04+i*.047),-d*.418,.005,.004,.036,0x535b63)
    s.box(a*x,.026,-d*.406,.005,.019,.045,metal,.001)
    s.box(a*(x+.003),.026,-d*.494,.012,.019,.004,metal,.001)
    s.pin(a*(x+.006),.026,-d*.494,.003,.005,ink)
   }
  }
  if(pro)pv.forEach(([u,v,z],row)=>{
   const y=v-.010,[,gap]=sideOffset(key)
   for(const a of twice){
    const t=z+a*gap
    s.pin(x+.010,y,t,.008,.021,boot,'x')
    s.pvJack(u,y,t,a,'right')
   }
   s.anchor('pv'+row,u,y,z)
   if(!row)s.anchor('pv',u,y,z)
  })
  return
 }
 if(key==='sf2400ac'){
  s.box(0,h-.004,.001,w,.007,d-.002,0xbec1c8,.003)
  for(let i=-16;i<=16;i++)s.box(w*i*.028,h-.0001,0,.002,.0008,d-.017,0x8e949a)
  s.box(0,.004,.002,w-.002,.008,d-.005,ink,.003)
  s.pin(-x-.007,h*.48,.049,.019,.014,coal,'x','body',8)
  socket(s,-x,h*.48,.049,-1,'ac',.015,.0375)
  lid(s,-x,h*.48,-.043,-1)
  s.offset(0,.0022,0,()=>flowUnderside(s,-w*.343,0))
  return
 }
 side(s,w,h,d)
}
function hoymiles(s,key,w,h,d,pairedHMS){
 const ac=key==='hb4020ac',small=key==='hb1920ac',z=d/2
 const base=h*(small?.91:.713)
 s.box(0,h/2,-.01,w,h,d-.02,small?0x555961:ink,.012)
 s.box(0,base/2,z-.0151,w-.001,base,.03,small?0x72787d:ac?0xacb4b6:0x9dabb9,.004)
 s.box(0,(h+base)*.5,z-.015,w-.001,h-base,.03,0x34383d,.005,'glass')
 const y=h*(small?.657:.835)
 if(small)s.box(0,y,z+.001,.123,.036,.004,coal,0,'glass')
 s.display(0,y,z+.003,.063,.029)
 for(const n of twice){
  s.pin(w*.112*n,y,z+.003,.0027,.001,0xffffff,'z','led')
  for(let k=0;k<4;k++)s.box(n*w*(.061+.009*k),y,z+.003,.0017,.008-k*.001,.001,0x959b9e)
 }
 s.label('Hoymiles',0,h*.272,z+.0007,w*.31,.027)
 if(!small){
  s.pin(0,h*.395,z+.0006,.03,.001,0xd4dce1,'z','body',28)
  s.label('H',0,h*.395,z+.0016,.14,.057,'#8e98a4')
 }
 if(small){
  // HB-1920-AC-SV §2.1: side returns wrap around two recessed
  // handholds. The relief vent is down in the lower recess.
  for(const a of twice){
   s.box(a*.193,h-.002,.001,.031,.004,d-.029,ink,.002)
   s.box(a*.199,h*.5,z-.003,.031,h-.003,.008,0x535961,.003)
   for(const b of twice){
    s.plate(a*(w/2+.0005),h*(.5+b*.33),.018,.132,.047,.005,coal,a,'body')
    s.plate(a*(w/2+.001),h*(.5+b*.33),.018,.118,.035,.005,boot,a,'body')
   }
  }
  s.plate(w/2+.001,h*.519,-d*.381,.047,.116,.005,ink,1,'body')
  s.jack(w/2,h*.635,-d*.381,1,.012,'ac')
  socket(s,w/2,h*.394,-d*.381,1,null,.017,.024)
  s.pin(w/2+.007,h*.177,.018,.013,.013,metal,'x','body',12)
  s.pin(w/2+.014,h*.177,.018,.008,.003,coal,'x')
  s.box(0,h*.916,z+.001,.305,.004,.002,0xffffff,0,'led')
  s.offset(0,h*.06,-d/2-.011,()=>s.fins(w*.86,h*.88,.013,24,coal))
  return
 }
 const x=w/2
 for(const n of twice){
  for(let i=0;i<13;i++)s.box(n*x,h*.342,d*(.378-i*.062),.006,h*.631,.004,coal)
  s.box(n*x,h*.805,0,.006,.064,d*.866,0x44494f)
 }
 // X and AC §2.1. Only X has the staggered four-pair module.
 for(let i=-6;i<=6;i++)s.box(0,h-.0015,.014*i,w-.024,.003,.006,coal)
 for(const a of twice)for(const b of twice)s.pin(a*(x+.002),h*.942,b*.078,.004,.006,metal,'x','body',8)
 if(!ac)for(let i=0;i<4;i++){
  for(const n of twice)socket(s,-x,h*.805+n*.011,(i-1.5)*.034+n*.004,-1,'pv',.0085)
  s.anchor('pv'+i,-x-.009,h*.805,(i-1.5)*.034)
 }
 const {ac:grid,offGrid}=hiBatterySockets(w,h+.010)
 const row=grid[1]-.010
 if(ac&&pairedHMS){
  // The cover pivots upwards when the microinverter is plugged in.
  const [face,,front]=offGrid
  s.box(x+.004,row,front,.012,.052,.054,coal,.004)
  s.pin(x+.010,row,front,.022,.004,ink,'x')
  s.pin(face,row,front,.017,.001,boot,'x')
  s.pin(x+.012,row+.024,front,.003,.045,metal,'z')
  s.box(x+.032,row+.026,front,.046,.006,.048,boot,.002)
  s.anchor('offGrid',face,row,front)
 }else lid(s,x,row,offGrid[2],1)
 socket(s,x,row,grid[2],1,'ac',.013,grid[0]-x)
 for(let i=0;i<2;i++){
  const u=-.028-i*.031
  socket(s,x,h*.804,u,1,null,.010)
  s.box(x+.008,h*.829,u,.004,.009,.006,boot)
 }
 s.pin(x+.004,h*.623,0,.021,.008,metal,'x')
 s.pin(x+.009,h*.623,0,.016,.005,ink,'x')
 s.pin(x+.012,h*.623,0,.011,.002,coal,'x')
 s.box(-.188,.0002,0,.053,.001,.071,ink)
}
// EcoFlow EU STREAM Ultra / Ultra X / AC Pro, Overview → Appearance 1–6.
// The removable face sits forward of a separate strip on the right. Side
// apertures and edge radii are estimated from the elevations, in metres.
function streamShell(s,key,w,h,d){
 const x=w/2,z=d/2,wide=key==='streamultrax',coat=0x323336
 function outline(w,h,r,point){
  const loop=[]
  for(let i=0;i<4;i++)for(let j=0;j<=3;j++){
   const t=(i+j/3)*Math.PI/2
   loop.push(point((i===0||i===3?1:-1)*(w/2-r)+r*Math.cos(t),(i<2?1:-1)*(h/2-r)+r*Math.sin(t)))
  }
  return loop
 }
 function band(a,b,colour,side=1){
  for(let i=0;i<a.length;i++){
   const j=(i+1)%a.length
   if(side>0)s.facet(a[i],a[j],b[j],b[i],colour)
   else s.facet(a[j],a[i],b[i],b[j],colour)
  }
 }
 // Closed around the crown and base, open below each grip. The fingers
 // reach under an actual lip. No solid box or hidden side behind the hole.
 const outer=u=>outline(d-.014,h-.0006,.011,(a,b)=>[u,h/2-.0003+b,-.002-a])
 band(outer(.014-x),outer(x-.014),coat)
 const y=h*.846,t=z-.099,hood=t-.063
 for(const a of twice){
  const shoulder=outline(d-.022,h-.008,.009,(u,v)=>[a*(x-.004),h/2+v,-.002-u])
  const wall=outline(d-.042,h-.028,.006,(u,v)=>[a*x,h/2+v,-.002-u])
  const rim=outline(.114,.065,.016,(u,v)=>[a*x,y+v,t-u])
  const lip=outline(.109,.060,.014,(u,v)=>[a*(x-.003),y+v,t-u])
  const slot=outline(.104,.054,.012,(u,v)=>[a*(x-.025),y+v,t-u])
  band(outer(a*(x-.014)),shoulder,coat,a)
  band(shoulder,wall,coat,a)
  band(wall,rim,coat,a)
  band(rim,lip,0x17181a,a)
  band(lip,slot,0x242528,a)
  s.plate(a*(x-.025),y,t,.106,.056,.011,0x0b0c0e,a,'body')
  s.box(a*(x-.010),y+.024,t,.014,.017,.092,0x1d1d1f)
  s.box(a*(x-.0029),y+.016,t,.001,.0016,.091,0x46474a)
  // Sloping ends of the protective hood. Leave the sockets accessible.
  const end=(height,q)=>[a*(x+.0006),height,q]
  const side=[end(h*.77,hood),end(h*.84,-z+.024),end(h-.016,-z+.024),end(h-.016,hood)]
  if(a<0)side.reverse()
  s.facet(...side,0x46474a)
  s.box(a*(x-.0004),h/2,hood,.0016,h-.029,.002,boot)
  s.box(a*(x-.0005),h*.871,hood-.003,.0048,.188*h,.004,0x393a3e)
  if(!wide){
   s.plate(a*(x+.00025),h*.43,hood-.031,.055,.077,.004,0x242528,a,'body')
   s.plate(a*(x+.0005),h*.43,hood-.031,.052,.074,.003,0x303134,a,'body')
  }
 }
 s.box(0,h-.0012,(hood-z+.017)/2,w-.032,.0024,hood+z-.017,0x414245)
 s.box(0,h-.0005,hood+.002,w-.039,.001,.004,ink)
 // Dark reveal followed by the rolled perimeter and a satin silver panel.
 const mid=h*.494,wFace=w-(wide?.042:.036),hFace=.937*h
 const ring=(width,height,r,q)=>outline(width,height,r,(u,v)=>[u-.009,mid+v,z+q])
 const seam=ring(wFace+.003,hFace+.002,.022,-.010)
 const edge=ring(wFace,hFace,.021,.009)
 const panel=ring(wFace-.007,hFace-.005,.018,.01325)
 band(seam,edge,0x48494c)
 band(edge,panel,0xc6c7c9)
 const centre=[-.009,mid,z+.01325],shade=u=>u[0]<-.009?0x898b8e:0xc6c7c9
 for(let i=0;i<panel.length;i++){
  const p=panel[i],q=panel[(i+1)%panel.length]
  s.facet(p,q,centre,centre,[shade(p),shade(q),0xa9abae,0xa9abae])
 }
 const frame=q=>outline(w-.013,hFace+.006,.021,(u,v)=>[u,mid+v,z+q])
 band(frame(-.014),frame(-.0028),0x212224)
 s.plate(0,mid,z-.0028,w-.013,hFace+.006,.021,0x151619,0,'body')
 s.label('ECOFLOW',-x+(wide?.034:.026),h*.8,z+.0138,.063,.013,'#343539',0,-Math.PI/2,{fit:true})
 // Upper dark key, short model-coloured insert, then a long recessed light guide.
 const u=x-.019,trim=wide?0xc33823:key==='streamacpro'?0x26272a:0xc9a66c
 s.plate(u,mid,z-.0022,.013,hFace-.014,.006,0x090b0d)
 s.plate(u,h*.799,z-.001,.0074,.062,.0037,trim,0,'body')
 s.plate(u,h*.832,z,.0076,.031,.0038,0x17181b)
 s.plate(u,h*.832,z+.0005,.004,.028,.002,0x727377,0,'body')
 s.plate(u,h*.334,z-.001,.0068,h*.474,.0034,0x46474a)
 s.plate(u,h*.334,z-.0005,.0026,h*.447,.0013,0xffffff,0,'led')
}

function eco(s,key,w,h,d){
 if(key.includes('5000'))return streamBody(s,key==='stream5000ext',key==='streamac5000')
 const wide=key==='streamultrax',z=d/2,x=w/2
 streamShell(s,key,w,h,d)
 s.box(0,h*.5,-z+.019,w*.967,h*.99,.03,ink)
 // Rear elevation in EcoFlow's STREAM Ultra, Ultra X and AC Pro manuals.
 // On the X the complete terminal bank stays on the narrow power section.
 const supportsPV=key!=='streamacpro',grid=wide?0:-.334*w,y=h*.923
 const centre=wide?.2*w:0,parallel=2*centre-grid,span=wide?.235:w*.93
 const low=h*(supportsPV?.306:.112)
 s.offset(centre,low,-z,()=>s.fins(span,h*.542-low,.012,19,coal))
 s.offset(centre,h*.559,-z,()=>s.fins(span,h*.276,.012,19,coal))
 if(wide){
  s.box(-.118,h*.482,-z+.004,.158,h*.766,.008,coal)
  s.offset(-.118,h*.118,-z-.001,()=>s.fins(.146,h*.718,.003,12,ink))
 }
 for(const sign of twice)for(const height of [.121,.346,.55,.748])
  s.pin(sign*(x-.014),h*height,-z,.006,.007,ink,'z','body',8)
 s.box(centre,y-.001,-z+.004,.212,.059,.011,coal)
 s.pin(grid,y,-z,.018,.016,coal,'z')
 s.pin(grid,y,-z-.009,.014,.005,boot,'z')
 s.anchor('ac',grid,y,-z-.012)
 s.pin(parallel,y,-z,.017,.016,boot,'z')
 s.pin(parallel,y,-z-.008,.012,.001,coal,'z','body',8)
 s.anchor('parallel',parallel,y,-z-.008)
 for(const n of twice){
  const u=centre+n*.031
  s.box(u,y,-z-.002,.059,.057,.006,0x51565a)
  for(const a of twice)for(const b of twice)s.pin(u+a*.024,y+b*.023,-z-.005,.0027,.002,boot,'z','body',8)
  s.pin(u,y,-z-.004,.026,.008,coal,'z','body',20)
  s.pin(u,y,-z-.008,.022,.002,boot,'z','body',20)
  s.pin(u,y+.023,-z-.007,.0045,.036,ink,'x','body',8)
  s.box(u,y-.02,-z-.009,.021,.009,.006,coal)
 }
 s.box(centre,y+.03,-z-.005,.034,.009,.007,boot,.003)
 s.box(centre,y+.03,-z-.009,.025,.003,.0015,metal)
 if(!supportsPV)return
 const {pv}=ultraTerminals(w,h+.010,d)
 const step=wide?.031:w*.128
 s.box(centre,h*.204,-z-.005,span+.007,.004,.014,ink)
 s.box(centre,h*.089,-z-.004,span+.007,.019,.016,coal)
 for(let row=0;row<4;row++){
  const [u,v,t]=wide?[centre+.0925-row*2*step,h*.253+.010,-z-.006]:pv[row]
  s.box(u,h*.064,-z,.033,.024,.009,ink)
  for(const sign of twice){
   const j=u+sign*step/2,tip=v-.010+(sign>0?.005:-.005)
   s.pin(j,h*.121,t,.003,h*.131,boot,'y','body',6)
   s.pin(j,tip-.034,t,.008,.068,coal,'y','body',8)
   s.pin(j,tip-.049,t,.009,.009,ink,'y','body',8)
   s.pin(j,tip-.004,t,.009,.008,boot,'y','body',8)
   s.pin(j,tip,t,.006,.001,0x101112,'y','body',8)
  }
  s.anchor('pv'+row,u,v-.010,t)
  if(!row)s.anchor('pv',u,v-.010,t)
 }
}

// Front-view plug heights are illustrative. Carve them out of the free
// module's H so a raised plug never changes a saved installation's pitch.
const exposedContact={
 bp2700:.0275,bp5000:.0125,
 ab1000:.002,ab2000:.002,ab2000s:.002,ab2000x:.013,ab3000x:.013,ab3000l:.013
}
function packContact(s,key,w,h,d,rise){
 if(key.startsWith('bp')){
  const z=-d*.35
  for(const sign of twice)s.box(sign*w*.413,h-.001,.01,.025,.002,d*.61,ink,.001)
  const x=-w*.278
  s.box(x,h+rise*.412,z,.066,rise*.94,.039,0x53565a,.003)
  s.box(x,h+rise*.9,z,.061,rise*.2,.033,boot,.001)
  return
 }
 const classic=rise<.005,x=key==='ab3000x'?-w*.343:w*.343
 s.box(x,h+rise*.25-.001,0,.048,rise*.7+.002,.048,classic?metal:ink,.002)
 s.pin(x,h+rise*.75-.0003,0,.019,rise*.5,boot,'y','body',16)
 s.pin(x,h+rise-.0003,0,.012,.0004,0x43484d,'y','body',8)
 for(const side of twice)s.pin(x+side*.005,h+rise-.0001,0,.003,.0002,boot,'y','body',8)
}
function expansion(s,key,w,h,d,stacked=false,exposed=!stacked){
 if(key==='bp7000')return maxPack(s,stacked,exposed)
 if(exposed&&Object.hasOwn(exposedContact,key)){
  const rise=exposedContact[key]
  if(!stacked)h-=rise
  packContact(s,key,w,h,d,rise)
 }
 if(exposed&&key.startsWith('bp')){
  // The top stamp and plug disappear under the next battery.
  const y=h+.00055
  for(const [text,depth,width,height] of [['ANKER',-.013,.117,.034],['S O L I X',.014,.115,.021]])
   s.label(text,0,y,depth,width,height,'#414347',-Math.PI/2,0,{fit:true})
 }
 if(exposed&&(key.startsWith('bp')||key.startsWith('ab'))){
  // Underside mating pad. Only the free module exposes its lower socket.
  const bp=key.startsWith('bp'),x=bp?-.127:key==='ab2000l'?.119:(key==='ab3000x'?-1:1)*w*.343
  const z=bp?-.35*d:0
  s.box(x,.0001,z,bp?.074:.052,.001,bp?.044:.052,coal)
  if(bp)s.box(x,-.0004,z,.062,.0006,.034,boot)
  else s.pin(x,-.0004,z,.019,.0006,boot,'y','body',16)
 }
 if(key==='bp1600'){
  // A17C3 dimension drawing: 217.5 mm including the contact and feet.
  // Only the case contributes to the pitch when the top plug is seated.
  const body=h,z=d/2
  s.box(0,body/2,.021,w,body-.001,d-.042,0x68696e,.004)
  s.box(0,body/2,-z+.025,w-.004,body-.01,.05,0x4a4b50,.007)
  s.grip(w,body,d,body*.819,ink,.028)
  for(const sign of twice){
   s.box(sign*.192,body-.0007,.021,.029,.002,d*.645,ink,.001)
   s.pin(sign*(w/2-.001),body/2,-.091,.011,.003,metal,'x')
  }
  if(exposed){
   s.box(-.127,body+.012,-.082,.066,.025,.039,0x565960,.003)
   s.box(-.127,body+.0255,-.082,.061,.004,.033,boot,.001)
  }
  s.label('ANKER SOLIX',0,body*.072,z+.0005,.067,.008,'#c6c7ca',0,0,{fit:true})
  return
 }
 if(key==='ab2000l'){
  // Zendure AB2000L manual pp. 5, 12. Overall 392 × 214 × 266 mm;
  // handle span, shell width and plug projection estimated from the elevation.
  const body=h,span=(withHandles(key)-w)/2
  s.box(0,(body-.016)/2,0,w,body-.016,d,0x9ca1aa,.009)
  s.box(0,body-.009,0,w+.022,.018,d,0x373a40,.004)
  for(const sign of twice){
   const x=sign*(w+span)/2
   for(const end of twice)s.box(x,body-.021,end*d*.187,span,.021,.019,green,.003)
   s.box(sign*(w/2+span-.004),body-.021,0,.008,.021,d*.411,green,.002)
   s.box(sign*(w/2-.012),body*.461,d/2,.017,body*.895,.002,0x666d77)
  }
  for(const y of [.253,.685])s.box(0,body*y,d/2,w-.011,.0015,.001,rim)
  if(exposed){
   s.box(0,body-.0004,0,w-.017,.001,d-.031,0x46494f,.0004)
   for(const sign of twice)for(const i of [-1,0,1])s.pin(i*w*.42,body,d*.466*sign,.003,.001,metal,'y','body',8)
   s.box(.119,body+.005,0,.045,.012,.045,ink,.004)
   s.pin(.119,body+.011,0,.017,.004,boot,'y')
  }
  s.label('∞',0,body*.551,d/2+.001,.05,.024,'#fff',0,0,{fit:true})
  s.label('ZENDURE',0,body*.413,d/2+.001,.083,.018,'#fff',0,0,{fit:true})
  s.label('AB2000L',0,body*.123,d/2+.001,.052,.010,'#e3e5e9',0,0,{fit:true})
  return
 }
 if(key==='hv11550v2')return solaxHV(s,key,w,h,d)
 if(key==='tbhs51')return hsModule(s,w,h,d,stacked)
 if(key==='apx50pb1')return apxLayer(s,w,h,d,false,stacked)
 if(key==='ab1000'||key==='ab2000'||key==='ab2000s')return abClassic(s,key,w,h,d)
 if(key==='stream5000ext')return eco(s,key,w,h-.002,d)
 if(key==='bosg51pro')return rack(s,key,w,h,d,true)
 const bp=key.startsWith('bp'),ab=key.startsWith('ab'),hb=key==='hb4020s'
 if(key==='luna5e0')return lunaS0Layer(s,w,h,d,false,!stacked)
 if(key==='luna5e1'||key==='luna7e1')return lunaS1Layer(s,stacked)
 const c=bp?0x6c7076:ab?0x9da2ac:hb?0x9daab1:0xe1e3e5
 if(key.startsWith('venus')||key==='jupitercplusext')return marstekCabinet(s,key,w,h,d,stacked)
 if(key==='sxtb500')return xtCabinet(s,key,w,h,d,exposed)
 if(key==='hione8bg3')return hiOnePack(s,w,h,d,exposed)
 if(key==='axe50l'){
  cabinet(s,key,{module:true},w,h-.001,d)
  return
 }
 if(hb){
  // Keep the black shell behind the silver fascia, even at long range.
  s.box(0,h*.5,-.01,w,h-.002,d-.02,ink,.006)
  s.box(0,h*.5,d/2-.011,w-.001,h-.002,.022,c,.004)
  s.box(0,h-.004,d/2,w-.012,.006,.001,coal)
  for(const n of twice){
   for(let j=0;j<13;j++)s.box(n*w*.5,h*.489,d*(.378-j*.062),.006,h*.897,.004,coal)
   for(const b of twice)s.pin(n*(w*.5+.002),h-.022,b*.053,.004,.006,metal,'x')
  }
  s.pin(w*.5+.005,h-.034,0,.019,.008,metal,'x')
  s.pin(w*.5+.011,h-.034,0,.012,.005,ink,'x')
  s.box(-.188,0,0,.053,.001,.071,ink)
  if(exposed){
   for(let j=-6;j<=6;j++)s.box(.034,h-.001,.014*j,w-.100,.002,.006,coal)
   // Upper coupler on the left under a protective cap, §3.2 step 3.
   s.box(-.188,h-.001,0,.055,.002,.083,metal,.001)
   s.box(-.188,h+.0003,0,.039,.001,.055,ink)
   for(const a of twice)s.pin(-.188,h+.0007,.013*a,.007,.0008,boot,'y','body',10)
  }
  s.label('Hoymiles',-w*.41,h*.081,d/2+.001,.096,.014,'#434a52')
  return
 }
 s.box(0,h*.5,0,w,h-.001,d,c,.008)
 s.box(0,h-.004,0,w-.003,.006,d+.001,bp||ab||hb?coal:metal,.001)
 if(ab){
  for(const n of twice){
   const modern=/[xl]$/.test(key)
   const span=(withHandles(key)-w)/2||.024
   for(const a of twice)s.box(n*(w+span)/2,h-.025,a*d*.222,span,.017,.021,modern?green:ink,.003)
   s.box(n*(w*.5+span-.005),h-.025,0,.010,.017,d*.479,modern?green:ink,.002)
   s.box(n*(w*.5+span-.001),h-.025,0,.002,.006,d*.37,boot)
  }
  s.box(0,h-.006,0,w+.0002,.011,d+.0005,coal,.003)
  if(key!=='ab3000l'){
   s.label('∞',0,h*.624,d/2+.001,.053,.025,'#fff',0,0,{fit:true})
   s.label('ZENDURE',0,h*.496,d/2+.001,.089,.018,'#fff',0,0,{fit:true})
   for(const y of [.264,.727])s.box(0,h*y,d/2,w-.012,.0015,.001,metal)
  }
 }else if(bp){
  s.grip(w,h,d,h*.78)
  s.label('ANKER SOLIX',0,.014,d/2+.001,.067,.009,'#d7d9de',0,0,{fit:true})
 }
 if(ab)s.label(extensionNames[key]||key.toUpperCase(),0,h*.105,d/2+.001,w*.224,.014)
}


// Battery rack with removable modules and a separate control unit.
function rackHandle(s,x,y,z,span){
 for(const a of twice)s.pin(x,y+a*span/2,z+.009,.004,.021,metal,'z','body',8)
 s.pin(x,y,z+.019,.004,span+.006,metal,'y','body',10)
}
function rackSocket(s,x,y,z,positive,red=0xe57f38){
 const tone=positive?red:0x303236
 s.box(x,y,z+.003,.027,.027,.006,tone,.002)
 for(const a of twice)for(const b of twice)s.box(x+a*.009,y+b*.009,z+.006,.003,.003,.001,boot)
 s.pin(x,y,z+.009,.009,.009,tone)
 s.pin(x,y,z+.014,.006,.003,boot)
 s.pin(x,y,z+.016,.003,.001,metal)
}
function rack(s,key,w,h,d,inRack=false){
 const dark=key.startsWith('us'),colour=dark?0x2d2e31:0xe9eaeb,z=d/2
 s.box(0,h/2,0,w,key==='bosg51pro'?h:h-.004,d,colour,.004)
 for(const sign of twice){
  const x=sign*(w/2-.012)
  s.box(x,h/2,z,.020,h-.004,.003,dark?ink:rim)
  rackHandle(s,x,h/2,z,h*(dark?.486:.735))
  for(const a of twice)s.pin(x,h*(.50+a*.4),z+.001,.0035,.003,dark?metal:ink,'z','body',8)
 }
 if(dark){
  // Pylontech US2000C/3000C front panels. US5000C uses only family
  // features visible on the US5000; its suffix-specific panel is unknown.
  const big=key==='us5000c',small=key==='us2000c'
  const y=h*(big?.311:small?.385:.442),by=h*(small?.258:big?.348:.445)
  for(const [j,x] of [.034,.070,.126,.162].entries()){
   rackSocket(s,x,y,z,j>=2)
   s.label(j<2?'-':'+',x,y+(big?.019:-.019),z+.001,.009,.008,'#fff')
  }
  for(const x of [-.126,-.097,-.068]){
   const y=h*(small?.654:.771)
   s.box(x,y,z+.002,.016,.024,.004,white)
   for(const a of twice)s.box(x,y+a*.005,z+.004,.010,.006,.001,0x697077)
  }
  s.box(-.154,h*.789,z+.002,.012,.010,.004,0xa12726)
  for(let i=0;i<4;i++)s.box(-.158+i*.0026,h*.789-.002,z+.004,.0012,.003,.001,white)
  s.box(-.154,h*(big?.346:.559),z+.002,.019,.013,.005,boot)
  s.pin(-.186,h*.5,z+.002,.005,.006,metal,'z','body',6)
  s.pin(-.126,by,z+.003,.004,.007,0xb33530)
  for(let i=0;i<8;i++)s.pin(-.115+i*.006,by,z+.001,.0016,.003,i===1?0x76282d:0x65b148,'z','body',8)
  s.box(0,h*.096,z+.0005,.382,.0013,.001,rim)
  if(!big){
   s.box(0,h*.939,z+.0005,.382,.0013,.001,rim)
   s.plate(.148,h*.884,z+.001,.083,.012,.001,white,0,'body')
   s.label(key.toUpperCase(),.051,h*.728,z+.001,.067,.015,'#eee')
  }
  s.label('PYLONTECH',.148,h*(big?.786:.884),z+.0017,.068,.011,big?'#fff':'#222')
  s.anchor('pv',.034,y,z+.016)
  return
 }
 if(key==='seg51prob'){
  // Deye §2.1, fig. 2-1. The red pair is inboard of the breaker.
  for(const a of twice){
   const y=h*.5+a*.020
   rackSocket(s,-.175,y,z,false)
   rackSocket(s,.109,y,z,true,0xc34036)
   s.label('-',-.151,y,z+.001,.009,.008,'#34383e')
   s.label('+',.086,y,z+.001,.009,.008,'#34383e')
  }
  s.box(.166,h*.865,z+.003,.022,.015,.006,ink,.001)
  s.box(.166,h*.5,z+.002,.056,.046,.006,metal,.002)
  for(const a of twice){
   s.box(.166+a*.013,h*.5,z+.007,.024,.042,.008,white)
   s.box(.166+a*.013,h*.414,z+.012,.021,.009,.011,0xd4ad2e)
   s.pin(.166,h*.123+a*.005,z+.002,.0025,.005,metal)
  }
  for(let n=0;n<5;n++)s.pin(.041+n*.008,h*.76,z+.001,.002,.003,0x659865,'z','body',8)
  for(const [j,tone] of [0x609e67,0xd4ad2e,0xb9443d].entries())s.pin(.041+j*.008,h*.831,z+.001,.002,.003,tone,'z','body',8)
  // Dry contact, IN/OUT pair, PCS and USB.
  for(const [j,x] of [-.024,-.001,.014,.034,.057].entries()){
   const tall=j>0&&j<4
   s.box(x,h*.135,z+.002,.014,tall?.015:.009,.004,coal)
   s.box(x,h*.135,z+.004,.010,tall?.010:.005,.002,boot)
  }
  s.label('Deye',-.092,h*.745,z+.001,.047,.015,'#324e77')
  s.label('SE-G5.1 Pro-B',-.073,h*.505,z+.001,.086,.010,'#4e535a')
  s.anchor('pv',-.175,h*.5+.020,z+.016)
  return
 }
 // BOS-G-Pack5.1, two inter-module ports on the right, no BMS screen.
 for(const sign of twice){
  const x=-.120+sign*.025
  rackSocket(s,x,h/2,z,sign>0)
  s.label(sign>0?'B+':'B-',x,h/2-.021,z+.001,.018,.009,'#4b6589')
  const y=h*(.50+.317*sign)
  s.box(.146,y,z+.002,.027,.014,.005,ink)
  // In and out have separate keyed openings rather than a single
  // featureless black stripe. See the BOS-G Pro component sheet, p.3.
  s.box(.146,y,z+.005,.017,.011,.002,metal,.001)
  s.box(.146,y,z+.006,.014,.008,.001,boot)
  s.box(.146,y-.004,z+.006,.006,.003,.001,boot)
  for(let i=0;i<8;i++)s.box(.14075+i*.0015,y+.002,z+.0066,.0007,.002,.0004,0xb6a073)
 }
 s.label('Deye',0,h*.284,z+.001,.048,.014,'#3e5b7c')
 s.label('Pro',.112,h*.167,z+.001,.021,.009,'#3e5b7c')
 s.pin(.146,h*.50,z+.001,.005,.002,coal)
 s.pin(.146,h*.50,z+.002,.003,.003,0xffffff,'z','led')
 if(!inRack)s.anchor('pv',-.145,h/2,z+.016)
}

// Distinct single-colour, vented and two-tone appliance families.
// Unknown models keep a simple neutral case with the catalogue name.
// SunEnergyXT current manual PDF pp. 13–15, 20, 29. The dimension line
// on p. 20 spans the B500 case alone. Its docking block and optional feet
// sit outside the 242 mm case. Projections are estimated from that view.
function xtCabinet(s,key,w,h,d,loose=false){
 const pack=key==='sxtb500',x=w/2,z=d/2,depth=series('sxtb500')[2],mid=(d-depth)/2
 const plugX=-.142,plugZ=mid-.081
 // Leave an actual pocket in the bottom skin, aligned to the pack below.
 const seat=.050
 s.box(0,(h+seat)/2,mid-.004,w,h-seat,depth-.008,white,.004)
 const left=plugX-.067,right=plugX+.067,low=plugZ-.039,high=plugZ+.039
 const band=(l,r,b,t)=>s.box((l+r)/2,seat/2,(b+t)/2,r-l,seat+.0001,t-b,white,.001)
 band(-x,left,mid-depth/2,mid+depth/2-.008)
 band(right,x,mid-depth/2,mid+depth/2-.008)
 band(left,right,mid-depth/2,low)
 band(left,right,high,mid+depth/2-.008)
 s.box(plugX,seat-.002,plugZ,.130,.006,.075,coal,.002)
 s.box(plugX,seat-.005,plugZ,.091,.005,.033,boot,.002)
 s.box(0,h/2,z-.005,w-.002,h-.002,.010,pack?0xf0f0ef:0x303033,.002,'glass')
 s.grip(w,h,depth,h*.786,ink,mid)
 for(let i=-1.5;i<2;i++)s.box(i*.036,h*.695,z+.0009,.032,.003,.001,0x9bcfff,0,'led')
 const signals=pack?['POWER','COM','MODE','STATE']:['PV','GRID','BACKUP','WI-FI','BLE','STATE']
 for(const [i,name] of signals.entries()){
  const u=(i-(signals.length-1)/2)*(pack?.028:.027)
  s.pin(u,h*.695-.023,z+.001,.0028,.0015,0x77bbef)
  s.label(name,u,h*.695-.037,z+.001,.022,.006,pack?'#44464a':'#c7c9ce',0,0,{fit:true})
 }
 s.label('Sun',-.008,.052,z+.001,.043,.017,pack?'#32353a':'#fff',0,0,{fit:true})
 s.label('Energy XT',0,.035,z+.001,.095,.020,pack?'#32353a':'#fff',0,0,{fit:true})
 for(const sign of twice)for(const y of [.022,h-.023])
  s.pin(sign*(x+.0007),y,mid-depth/2+.011,.0024,.0016,metal,'x')
 if(pack){
  s.pin(-w*.418,h-.041,-z-.0002,.011,.002,metal)
  if(loose){
   s.box(0,h-.001,0,w-.017,.003,d-.010,metal,.001)
   s.box(0,h+.001,0,w-.108,.003,d-.029,0xa9adb1,.001)
   s.box(plugX,h+.019,plugZ,.121,.040,.060,0x92989d,.003)
   s.box(plugX,h+.038,plugZ,.112,.004,.051,coal,.001)
   s.box(plugX,h+.040,plugZ,.093,.003,.036,boot,.001)
  }
  return
 }
 s.label(key==='sxt500pro'?'500 PRO':'500',0,.015,z+.001,.048,.009,'#f1bd54',0,0,{fit:true})
 s.pin(x+.001,h-.054,z-.041,.014,.003,metal,'x')
 s.pin(x+.003,h-.054,z-.041,.011,.002,white,'x')
 s.pin(x+.004,h-.054,z-.041,.005,.001,0xffffff,'x','led')
 const {ac,pv}=sideTerminals(key,w,h+.010,d),[dy,dz]=sideOffset(key)
 const rear=d-depth
 s.box(0,h*.5,-z+rear-.005,w-.007,h-.007,.014,0xbcc0c5,.003)
 s.offset(0,.005,-z,()=>s.fins(w-.118,h-.010,rear-.008,36,0xc0c3c6))
 for(const sign of twice){
  s.box(sign*(x-.027),h*.5,ac[2],.054,h-.011,rear-.002,0xb3b4b8,.005)
 }
 pv.forEach(([u,v,t],row)=>{
  const y=v-.010
  for(const sign of twice)s.pvJack(u,y+sign*dy,t+sign*dz,sign,true)
  s.label('PV '+(row+1),-x-.0006,y,t+.051,.026,.010,'#51555a',0,0,{yaw:-Math.PI/2,fit:true})
  s.anchor('pv'+row,u,y,t)
  if(!row)s.anchor('pv',u,y,t)
 })
 const t=ac[2],y=ac[1]-.010
 s.pin(-x-.002,.025,t-.009,.010,.006,ink,'x')
 socket(s,x,h-.054,t,1,null,.014)
 socket(s,x,h-.094,t,1,null,.006)
 lid(s,x,h*.49,t,1)
 s.box(x+.006,y,t,.014,.032,.046,ink,.003)
 s.plate(ac[0]+.0001,y,t,.034,.023,.003,boot,1,'body')
 for(const a of [-1,0,1])s.pin(x+.0131,y,t+a*.009,.0024,.0002,metal,'x')
 s.pin(x+.002,.024,t-.019,.005,.005,metal,'x','body',6)
 s.anchor('ac',ac[0],y,t)
}
// HiOne-8B-G3. Stacked batteries have a covered interface and a ribbed
// service side. The two lifting handles are temporary installation aids.
function hiOnePack(s,w,h,d,exposed){
 const top=h-(exposed?.014:0),x=w/2,z=d/2
 s.box(0,top*.5,0,w-.032,top-.004,d-.020,0x353639,.007)
 for(const a of twice){
  s.box(0,top*.5,a*(z-.005),w,top-.001,.010,a>0?0x424245:0x363639,.002)
  s.box(a*(x-.013),top*.5,0,.007,top-.012,d-.018,0x28282a,.002)
  for(let i=-6;i<=6;i++)
   s.box(a*(x-.0065),top*.5,i*.016,.013,top-.025,.005,0x393a3b)
  for(const end of twice)for(const y of [.073,.361,.660,.918])
   s.pin(a*(x-.002),y*top,end*.111,.004,.004,metal,'x','body',8)
  if(exposed){
   s.box(a*.255,top-.003,.001,.057,.018,.193,0x54565a,.003)
   for(const t of twice)s.pin(a*.255,top+.006,t*.068,.008,.003,boot,'y')
  }
 }
 if(exposed){
  s.box(0,top-.003,0,.422,.010,.203,0x494a4d,.003)
  for(const v of twice){
   s.box(v*.104,top+.002,0,.183,.003,.111,0x333438,.001)
   s.box(0,top+.004,v*.074,.411,.006,.009,0x616268,.001)
  }
  s.box(.163,top+.005,-.051,.081,.013,.047,ink,.003)
  s.box(.163,top+.011,-.051,.066,.006,.031,0x65686c,.001)
  for(const v of twice)s.pin(.163+v*.019,top+.014,-.051,.008,.0003,boot,'y')
 }
 s.box(.163,0,-.051,.082,.0006,.046,coal)
}
function cabinet(s,key,spec,w,h,d){
 if(/^venus|^jupiter/.test(key))return marstekCabinet(s,key,w,h,d)
 if(key.startsWith('sxt'))return xtCabinet(s,key,w,h,d)
 if(/^fl[ab]48/.test(key)||key==='luxe48100lg04')return felicity(s,key,w,h,d)
 if(key==='hbp50'||key==='hbp80')return haierPack(s,w,h,d)
 if(key==='hione8bg3'){
  hiOnePack(s,w,h,d,true)
  if(!spec.module)s.anchor('dc',w/2,h*.44,-d*.4)
  return
 }
 const z=d/2,brand=spec.brand||key.toUpperCase()
 const growing=key==='aura5000'
 const wall=/^axe|^luna/.test(key)
 const grill=key==='aio2400'||key==='b2500d',isAio=key==='aio2400'
 const grey=growing||grill||key==='msa2'
 const tint=grey?0xa2a6ac:0xe9eaed
 const handle=key==='msa2'||key==='axe50l'
 const radius=key==='b2500d'?.027:.013
 s.box(0,h/2,-.005,w,h,d-.010,grey?0x6a6d72:0xd9dce0,radius)
 s.box(0,h/2,z-.009,w-.002,h-.002,.018,tint,radius)
 if(handle)s.grip(w,h,d,h*.80)
 if(grill){
  const upper=h*.84,ribs=isAio?48:27,pitch=w*(isAio?.917:.79)/ribs
  const gy=isAio?upper*.51:h*.5
  s.box(0,gy,z,w*(isAio?.94:.85),upper*.966,.008,coal,.007)
  for(let i=0;i<ribs;i++)s.box((i-(ribs-1)/2)*pitch,gy,z+.004,pitch*.68,upper*.955,.01,isAio?0x60666e:0x48494a)
  if(isAio){
   // AIO 2400 §5.2. The diffuser crosses the seam below the two keys.
   s.label('ZENDURE',-w*.322,h*.921,z+.0008,w*.226,.021,'#373d42',0,0,{fit:true})
   s.label('SuperCharged',-w*.322,h*.896,z+.0008,.068,.010,'#373d42',0,0,{fit:true})
   s.label('AIO 2400',w*.339,h*.857,z+.0008,.067,.010,'#373d42',0,0,{fit:true})
   for(const j of twice){
    const u=w*(.342+j*.041)
    s.pin(u,h*.921,z+.001,.012,.003,0x646e75)
    s.button(u,h*.921,z+.0028,.009,0)
   }
   s.box(0,upper,z+.003,w*.96,.004,.006,coal,.001)
   s.box(0,upper,z+.0065,w*.927,.002,.001,0xffffff,0,'led')
  }else{
   s.plate(0,h*.642,z+.010,.009,h*.223,.004,coal)
   for(const y of [.722,.693,.654])s.pin(0,h*y,z+.0105,.0018,.001,0xbec5ce,'z','led')
   for(let j=0;j<5;j++)s.box(0,h*(.552+j*.017),z+.011,.0045,.004,.001,0x55ead0,0,'led')
   s.box(0,h*.276,z+.0095,.061,.013,.002,0x919599)
   s.label('MARSTEK',0,h*.276,z+.011,w*.315,.011,'#3f4245',0,0,{fit:true})
  }
  // The AIO 2400 feeds a separate microinverter. The B2500-D uses the
  // opposite order, outputs above inputs. Neither has a mains socket.
  const rear=-z-.011
  if(isAio){
   s.box(0,h*.589,-z,.374,.035,.025,0x53595d,.004)
   s.box(0,h*.589,-z,.23,.106,.019,0x51555a,.004)
   s.box(0,h*.442,-z,.174,.074,.015,0x51555a,.004)
   for(const side of twice){
    s.box(side*.113,h*.814,-z,.019,.221,.019,metal,.003)
    s.box(side*.113,h*.814,-z-.010,.008,.150,.002,coal,.001)
    for(const end of twice)s.pin(side*.113,h*.814+end*.092,-z-.011,.004,.003,rim)
    s.pin(side*.041,h*.442,-z-.008,.011,.003,boot)
    s.box(side*(w*.5-.013),h*.5,-z-.002,.009,h-.019,.005,metal)
    for(let i=-5;i<=5;i++)
     s.pin(side*(w*.5-.013),h*.5+i*.059,-z-.005,.003,.003,coal)
    s.box(side*.181,h*.442,-z-.003,.031,.028,.016,metal,.002)
   }
   s.box(0,h*.976,-z,.254,.019,.019,metal,.003)
   s.box(0,h*.943,-z-.003,.245,.019,.019,metal,.003)
   s.box(0,h*.781,-z-.003,.147,.014,.014,metal,.003)
   s.box(0,h*.473,-z-.003,.255,.027,.018,metal,.003)
   for(const x of [-.110,-.042,.042,.110])s.pin(x,h*.473,-z-.013,.004,.003,coal)
   s.pin(0,h*.732,-z-.005,.012,.009,metal)
   s.pin(0,h*.732,-z-.010,.005,.003,coal)
   s.pin(.102,h*.563,-z-.012,.006,.047,ink,'y')
   for(const a of twice)for(const b of twice){
    const u=a*.161+b*.013
    for(const end of twice){
     const y=h*.589+end*.031
     s.pin(u,y,-z-.014,.009,.038,boot,'y')
     s.pin(u,y+end*.008,-z-.014,.010,.006,b===1?0x974837:metal,'y')
     s.pin(u,y+end*.015,-z-.014,.007,.008,ink,'y')
    }
   }
  }else{
   s.offset(0,h*.191,-z-.004,()=>s.fins(w*.727,h*.605,.006,19,0x34363b))
   for(const y of [.11,.89]){
    s.box(0,h*y,-z,w*.658,.046,.004,ink,.002)
    for(const a of twice)for(const b of twice)s.pvJack(a*.029+b*.013,h*y,rear-.002,b,false)
   }
   // B2500 manual p. 2. Two covered expansion ports on the left,
   // a single power button on the right, and separate rear I/O rows.
   for(const side of twice){
    s.box(side*w*.5,h*.5,-d*.298,.002,h-.048,.003,coal)
    for(const y of [.065,.50,.935])s.pin(side*w*.401,y*h,-z-.0005,.004,.003,metal)
   }
   s.pin(w/2+.001,h*.34,-d*.384,.008,.003,rim,'x')
   s.pin(w/2+.003,h*.34,-d*.384,.006,.003,ink,'x')
   s.pin(w/2+.0045,h*.34,-d*.384,.004,.001,metal,'x')
   for(const y of [.203,.797]){
    s.plate(-w/2-.0005,h*y,-d*.384,.035,.057,.006,coal,-1,'body')
    s.plate(-w/2-.001,h*y,-d*.384,.031,.053,.005,0x66696f,-1,'body')
    for(const side of twice)s.box(-w/2-.001,h*y,-d*.384+side*.019,.003,.009,.005,ink,.001)
   }
  }
  for(const i of [0,1]){
   const u=(i?1:-1)*(isAio?.161:.029)
   for(const name of ['pv','dc']){
    const y=isAio?h*.589+(name==='pv'?.05:-.05):h*(name==='pv'?.11:.89)
    s.anchor(name+i,u,y,isAio?-z-.014:rear-.002)
    if(!i)s.anchor(name,u,y,isAio?-z-.014:rear-.002)
   }
  }
  return
 }else if(wall){
  if(key==='axe50l')s.label('Growatt',-w*.396,h*.804,z+.0008,w*.115,.013,'#7a7a7a')
 }else if(growing){
  return growattAura(s,w,h,d)
 }else if(key==='msa2'){
  const y=h*.67,x=0
  s.plate(x,y,z+.001,w*.145,h*.35,.006,coal)
  s.display(x,y,z+.0019,w*.113,.022)
  s.box(x,y-h*.11,z+.002,w*.073,.002,.001,0xffffff,0,'led')
  s.label(brand,0,h*.112,z+.001,w*.277,.017)
 }else if(key==='sef5proc'){
  const y=h*.708,r=w*.132
  s.pin(0,y,z+.001,r,.002,0x1a1b1f,'z','glass',48)
  s.label('Deye',0,y+r*.48,z+.0026,r*.92,r*.29,'#c7c9c9')
  s.plate(0,y-r*.075,z+.0025,r*.661,r*.465,.006,0x43575b)
  s.box(0,y-r*.073,z+.003,w*.057,.005,.0015,0xffffff,0,'led')
  {
   // SE-F5 Pro-C manual p. 14, looking down from the front.
   for(const n of twice)for(const z of twice){
    const x=.116+n*.043
    s.pin(x,h+.004,.014*z,.013,.010,coal,'y','body',8)
    s.pin(x,h+.014,.014*z,.009,.013,n<0?0xb33e30:boot,'y')
   }
   s.box(-.111,h+.001,-.051,.095,.006,.035,coal,.002)
   for(const x of [-.126,-.103,-.084]){
    s.box(x,h+.005,-.051,.017,.004,.014,metal,.001)
    s.box(x,h+.007,-.051,.013,.002,.010,ink,.001)
   }
   s.box(.116,h+.007,0,.042,.016,.037,ink,.003)
   for(const n of twice)s.box(.116+n*.010,h+.015,0,.015,.002,.013,metal,.001)
   // Battery switch, logger interface, state of charge and status.
   s.pin(-.148,h+.006,-.051,.004,.004,boot,'y','body',10)
   s.box(-.116,h+.002,0,.057,.006,.025,metal,.002)
   for(const a of twice){
    s.pin(-.116+a*.023,h+.005,0,.002,.002,ink,'y','body',6)
    s.plate(a*(w*.5+.0004),h*.894,-.001,.088,.026,.004,coal,a,'body')
    s.box(a*w*.411,h*.934,-d*.5,.034,.051,.009,metal,.002)
    s.pin(a*(w*.5+.001),h*.117,d*.363,.004,.003,metal,'x','body',6)
   }
   s.box(-.116,h+.005,0,.036,.003,.008,ink,.001)
   for(let i=0;i<5;i++)s.pin(-.135+i*.008,h+.001,.036,.002,.003,0x5ca475,'y','body',8)
   for(let i=0;i<3;i++)s.pin(-.117+i*.008,h+.001,.052,.002,.003,[0x5ca475,0xd3ad41,0xb33e30][i],'y','body',8)
  }
 }else{
  s.plate(0,h*.756,z+.001,w*.2,Math.min(.045,h*.20),.005,ink)
  s.box(0,h*.756,z+.003,w*.099,.003,.0015,0xffffff,0,'led')
  s.label(brand,0,h*.297,z+.001,w*.38,.027,'#6d7176')
 }
 if(!spec.module&&!growing){
  s.anchor('ac',w/2,h*.67,-d*.4)
  s.anchor('pv',w/2,h*.44,-d*.4)
 }
}

// LUNA2000 S0 figs. 2-7/8 and S1 figs. 2-6/7. Bare control modules
// show their service bays. Mounted towers have their ribbed covers on.
function lunaServices(s,w,h,d,s1){
 const x=w/2
 const dot=(side,y,z,r,c,n=12)=>{
  s.pin(side*(x+.001),y,z,r,.003,c,'x','body',n)
  s.pin(side*(x+.0025),y,z,r*.56,.001,ink,'x')
 }
 for(const a of twice){
  s.plate(a*(x+.0001),h*.51,0,d-.019,h-.019,.009,0xb7bdc2,a,'body')
  s.plate(a*(x+.0003),h*.51,0,d-.026,h-.026,.006,0xd4d8db,a,'body')
  for(const b of twice)for(const e of twice)
   dot(a,h*.51+b*(h*.5-.021),e*(d*.5-.021),.003,metal,6)
 }
 if(s1){
  for(const a of twice)for(const b of twice)dot(-1,.084+b*.022,-.042+a*.023,.011,coal)
  dot(-1,.080,.045,.026,metal,8)
  dot(-1,.081,-.104,.006,metal,6)
  s.box(x+.002,.080,.047,.005,.073,.073,white,.002)
  s.box(x+.004,.080,.047,.004,.046,.048,metal,.001)
  dot(1,.08,-.013,.008,ink)
  dot(1,.084,-.070,.029,white)
  s.box(x+.005,.084,-.070,.007,.045,.011,coal,.002)
  s.box(.247,0,0,.052,.001,.087,metal)
  s.box(.247,-.0005,0,.034,.0005,.064,ink)
 }else{
  dot(-1,.211,0,.009,ink)
  for(const a of twice){
   dot(-1,.164,a*.023,.010,coal)
   dot(-1,.058,a*.023,.010,coal)
   dot(1,.055,a*.022,.010,coal)
  }
  dot(-1,.112,.012,.021,metal,8)
  dot(1,.121,-.018,.021,metal,8)
  dot(1,.190,.034,.024,white)
  s.box(x+.004,.190,.034,.006,.010,.042,coal,.002)
  s.box(x+.003,.106,.022,.006,.078,.031,rim,.002)
 }
}
function lunaS0Layer(s,w,h,d,head=false,loose=false){
 s.box(0,h/2,0,w,h,d,0xc0c6ca,.009)
 s.box(0,h/2,d/2-.006,w-.067,h-.002,.014,0xf2f3f4,.004)
 for(const side of twice){
  s.box(side*(w/2-.022),h/2,d/2,.016,h-.003,.001,0xd4d8dc)
  if(loose)continue
  for(const level of head?[.257]:[.185,.815])for(let n=-5;n<=5;n++)
   s.box(side*w/2,h*level+n*.009,0,.001,.0035,d*.73,metal)
  for(const level of head?[.67]:[.46])s.pin(side*(w/2+.0002),h*level,-.012,.003,.001,metal,'x')
  if(head)s.pin(side*(w/2+.0004),h*.5,-d*.34,.009,.001,coal,'x')
 }
 if(head&&loose)lunaServices(s,w,h,d,false)
 if(!head&&loose){
  for(const a of twice){
   s.box(a*.285,h-.001,-.034,.036,.003,.031,rim,.001)
   for(const v of [.111,.225])s.pin(-w/2-.002,v,a*.019,.009,.004,coal,'x')
  }
  s.pin(-w/2-.002,.069,-.024,.018,.006,metal,'x','body',8)
  for(let n=-4;n<=4;n++)s.box(w/2+.0005,.157,n*.010,.002,.232,.004,metal)
 }
 if(head){
  s.plate(0,h*.51,d*.5+.0024,.175,.064,.03,ink)
  huaweiBadge(s,0,h*.51,d*.5+.003,1.58)
  s.box(0,h*.51-.023,d*.5+.003,.034,.003,.001,0xffffff,0,'led')
  for(const side of twice)s.pin(side*.052,h*.51,d*.5+.003,.004,.0015,metal)
  if(!loose)s.anchor('pv',w/2,h*.5,-d*.34)
 }
}
// There is no power-module display on a loose 5-E1 or 7-E1.
function lunaS1Layer(s,stacked){
 const top=stacked?.358:.344
 s.box(0,top/2,0,.590,top,.255,0xe1e2e4,.014)
 for(const a of twice){
  s.plate(a*.2953,top/2,0,.222,top-.026,.006,metal,a,'body')
  for(let n=-10;n<=10;n++)s.box(a*.2958,top/2,n*.010,.001,top-.028,.004,0xc9cdd0)
  s.pin(a*.296,top*.881,.084,.003,.0012,coal,'x','body',8)
  if(!stacked){
   s.box(a*.256,top+.004,0,.065,.01,.217,rim,.003)
   for(const k of twice){
    s.pin(a*.256,top+.009,k*.084,.005,.003,metal,'y','body',8)
    s.pin(a*.296,top*.757,k*.046,.010,.002,coal,'x')
   }
   if(a>0){
    s.box(.256,top+.010,0,.035,.009,.092,coal,.004)
    s.box(.256,top+.015,0,.025,.002,.072,ink,.001)
    s.box(.256,.0001,0,.042,.001,.088,metal)
    s.box(.256,-.0004,0,.029,.0004,.068,ink)
   }
  }
 }
 if(stacked)s.box(0,.359,0,.578,.002,.243,metal)
}
// LUNA2000 S1: one 150 mm power module on 1–3 360 mm storage modules.
// The front light is on the power module only, not repeated on every pack.
// https://solar.huawei.com/en/products/LUNA2000-7-14-21-S1/specs.html
function lunaS1(s,count,installed=false){
 const z=.1275,width=.590
 for(let i=0;i<count;i++)s.offset(0,i*.36,0,()=>lunaS1Layer(s,true))
 const joint=count*.36
 s.box(0,joint+.075,0,width,.150,2*z,0xedeef0,.019)
 s.plate(0,joint+.064,z+.0004,.139,.046,.023,0xb4b8bc,0,'body')
 s.plate(0,joint+.064,z+.0008,.136,.043,.021,0xe6e7ea,0,'body')
 huaweiBadge(s,0,joint+.065,z+.0014,1.39,true)
 for(const a of twice)s.pin(a*.046,joint+.064,z+.0012,.004,.001,rim)
 s.plate(0,joint+.046,z+.0013,.032,.003,.001,0xffffff,0,'led')
 if(!count)return lunaServices(s,width,.150,.255,true)
 for(const a of twice){
  if(installed&&a<0){
   // LUNA2000-S1 §2.2 and figs. 5-4, 5-9. With the left service
   // panel open the upper row is BAT+, the lower BAT–. The second
   // column stays free on a single tower.
   s.plate(-.2953,joint+.084,-.042,.091,.088,.005,metal,-1,'body')
   for(const z of [-.065,-.019])for(const sign of twice){
    const y=joint+.084+sign*.022
    s.pin(-.2955,y,z,.011,.004,coal,'x')
    s.pin(-.297,y,z,.007,.001,sign>0?0x9d4033:ink,'x')
    if(z===-.065){
     s.anchor(sign>0?'bat+':'bat-',-.2975,y,z)
     if(sign>0)s.anchor('pv',-.2975,y,z)
    }
   }
  }else{
   for(let k=-10;k<=10;k++)s.box(a*.2955,joint+.070,k*.010,.001,.110,.004,0xc5c9cc)
   s.pin(a*.2955,joint+.103,-.042,.012,.004,coal,'x')
  }
 }
 if(!installed)s.anchor('pv',.298,joint+.103,-.042)
}
export function lunaController(s,s1){
 if(s1)return lunaS1(s,0)
 return lunaS0Layer(s,.670,.240,.150,true,true)
}
// The standard Deye rack has reserved bays. Never stretch five battery
// blocks to fill the frame. A longer stack gets enough frame height.
function bosCabinet(s,count){
 const pitch=.144, height=Math.max(1.629,.257+count*pitch)
 for(const x of twice)for(const z of twice)
  s.box(x*.252,height/2,z*.288,.026,height,.026,coal,.002)
 for(const y of [.019,height-.019])s.box(0,y,0,.528,.038,.600,ink,.002)
 for(let y=.053;y<height-.205;y+=pitch)for(const x of twice)
  s.box(x*.225,y,0,.028,.008,.596,metal,.001)
 for(let i=0;i<count;i++)s.offset(0,.058+i*pitch,-.014,()=>rack(s,'bosg51pro',.440,.133,.585,true))
 const y=height-.124
 bosController(s,y)
 s.anchor('pv',.102,y+.030,.285+.016)
}
// The standalone control box has the same handles and face, without
// the rack's cable target. The data sheet lists W × D × H.
// https://deye.com/wp-content/uploads/2026/04/deye-bos-g-pro-series_brochure-20260414v1.0.pdf#page=3
export function bosController(s,y=.075){
 const z=.285
 s.box(0,y,0,.44,.150,.570,white,.005)
 // BOS-G-PDU-2, manufacturer brochure p. 3. HV and alarm above the
 // white Start switch, with USB under it and BCOM below the P pair.
 for(const a of twice)rackHandle(s,a*.19,y,z,.097)
 s.box(-.125,y+.031,z+.002,.106,.075,.005,ink,.003)
 s.box(-.125,y+.031,z+.005,.086,.051,.003,0x263444,0,'glass')
 s.box(-.017,y+.016,z+.004,.043,.081,.009,metal,.002)
 for(let i=-1;i<=1;i++)s.box(-.017,y+.016+i*.024,z+.009,.039,.023,.004,white)
 s.box(-.009,y+.016,z+.014,.008,.069,.009,0x448aa5)
 for(const [i,tone] of [0xe3cc5b,0xca3528,white].entries())
  s.pin(.062,y+.049-i*.032,z+.006,.008,.012,tone,'z','body',12)
 s.box(.062,y-.044,z+.002,.019,.012,.005,coal)
 s.box(.062,y-.044,z+.005,.013,.005,.002,boot)
 s.box(.150,y-.022,z+.003,.029,.016,.007,ink,.001)
 for(const sign of twice){
  const pos=sign>0,battery=-.125+sign*.025,port=.125+sign*.023
  rackSocket(s,battery,y-.029,z,pos)
  rackSocket(s,port,y+.030,z,pos)
  s.label(pos?'B+':'B-',battery,y-.052,z+.001,.018,.009,'#4b6589')
  s.label(pos?'P+':'P-',port,y+.006,z+.001,.018,.009,'#4b6589')
 }
 s.label('Pro',.116,y-.041,z+.001,.031,.011,'#3e5b7c')
}
function solaxHead(s,w,h,d){
 // TBMS-S51-8, TSYS-HS51 manual figures 2-2, 2-6 and 2-10. Socket
 // spacing is schematic. Keep the existing BAT+ lead and casing datum.
 const z=d/2,side=w/2,centre=.092
 s.box(0,h*.5,0,w,h-.001,d,white,.009)
 s.box(0,h-.032,0,w+.0005,.0018,d+.0005,metal)
 // One status light above four charge windows. Only the status light
 // follows the workshop's operating colour, never a fixed charge reading.
 s.pin(0,centre,z,.040,.002,metal,'z','body',32)
 s.pin(0,centre,z+.0015,.038,.002,ink,'z','glass',32)
 const arc=(a,r)=>[r*Math.cos(a),centre+r*Math.sin(a),z+.003]
 for(let i=0;i<5;i++){
  const angle=Math.PI*(.5-i*.4)
  for(let j=-2;j<2;j++){
   const a=angle+j*.16,b=a+.16
   s.facet(arc(a,.022),arc(a,.0245),arc(b,.0245),arc(b,.022),i?0x677072:0xffffff,i?'body':'led')
  }
  s.label(i?i*25+'%':'status',.030*Math.cos(angle),centre+.030*Math.sin(angle),z+.0029,.015,.005,'#d7dcdf',0,angle-Math.PI/2,{fit:true})
 }
 // Rear view: staggered BAT terminals on oval flanges, A/B on square
 // flanges, two communication sockets and the sealed heater connection.
 s.box(0,.121,-z,.347,.135,.0016,metal)
 s.box(0,.121,-z-.0006,.341,.129,.0014,white)
 const print=(text,x,y,width)=>s.label(text,x,y,-z-.0018,width,.008,'#32353a',0,0,{yaw:Math.PI,fit:true})
 for(const [x,y,name] of [[.119,.154,'BAT+'],[.136,.110,'BAT-'],[-.106,.154,'A'],[-.13,.110,'B']]){
  if(x>0){
   s.plate(x,y,-z-.002,.044,.027,.013,coal,2,'body')
   for(const a of twice)s.pin(x+a*.015,y,-z-.002,.002,.0016,metal,'z','body',6)
  }else{
   s.box(x,y,-z-.0018,.035,.035,.0018,metal)
   for(const a of twice)for(const b of twice)s.pin(x+a*.013,y+b*.013,-z-.0026,.0016,.001,coal,'z','body',6)
  }
  s.pin(x,y,-z-.0025,.011,.003,boot)
  s.pin(x,y,-z-.0038,.007,.0016,rim)
  s.pin(x,y,-z-.0047,.004,.0006,ink)
  print(name,x>0?x-.021:x+.025,y-.018,x>0?.019:.005)
 }
 s.plate(0,.150,-z-.0016,.135,.038,.019,rim,2,'body')
 for(const [x,name] of [[.043,'BMS'],[0,'COM B'],[-.043,'HEAT']]){
  s.pin(x,.150,-z-.002,.013,.002,coal,'z','body',6)
  s.pin(x,.150,-z-.003,.010,.0016,metal)
  if(name==='HEAT')s.pin(x,.150,-z-.0037,.008,.0016,boot,'z','body',8)
  else{
   s.box(x,.150,-z-.004,.013,.010,.001,boot)
   s.box(x,.153,-z-.0045,.010,.001,.0005,rim)
  }
  print(name,x,.115,.024)
 }
 s.pin(.139,.063,-z-.002,.006,.003,metal)
 s.pin(.139,.063,-z-.0035,.0035,.002,coal,'z','body',6)
 print('GND',.120,.065,.016)
 // Right-hand service hatch closed, with its hinge, two catches and
 // a separate power button. The DIP switch and breaker sit behind it.
 s.plate(side+.0003,.104,-.001,.187,.151,.009,rim,1,'body')
 s.plate(side+.0007,.104,-.001,.183,.147,.008,white,1,'body')
 s.box(side+.001,.118,-.018,.002,.110,.124,coal)
 s.box(side+.002,.118,-.018,.002,.101,.117,0xc3c8cc)
 s.box(side+.003,.171,-.018,.0018,.006,.094,metal)
 for(const a of twice)s.box(side+.003,.069,-.018+a*.040,.0018,.007,.012,ink)
 s.pin(side+.0017,.111,.067,.015,.0034,metal,'x')
 s.pin(side+.0035,.111,.067,.011,.001,coal,'x')
 s.label('POWER',side+.0012,.134,.067,.033,.008,'#32353a',0,0,{yaw:Math.PI/2,fit:true})
 s.anchor('dc',.119,.154,-z-.005)
}
function tower(s,key,w,h,d){
 if(key==='sbr096')return sungrowSBR(s,w,h,d)
 const n={luna5s0:1,luna10s0:2,luna15s0:3,luna7s1:1,luna14s1:2,luna21s1:3,apx5p:1,apx10p:2,apx15p:3}[key]
 const layer=key.startsWith('apx')?.295:h+.01
 const high=key.endsWith('s0')?.23:key.endsWith('s1')?.14:.295
 if(key.endsWith('s0')){
  for(let j=0;j<n;j++)s.offset(0,j*layer,0,()=>lunaS0Layer(s,w,layer,d))
  return s.offset(0,n*layer,0,()=>lunaS0Layer(s,w,high,d,true))
 }
 for(let j=0;j<n;j++)s.offset(0,j*layer,0,()=>key.startsWith('apx')?
  apxLayer(s,w,layer,d,false,true,j===n-1):expansion(s,'rack',w,layer,d,true))
 s.offset(0,n*layer,0,()=>{
  if(key.startsWith('apx'))return apxLayer(s,w,high,d,true,true)
  s.box(0,high/2,0,w,high-.001,d,white,.01)
  s.plate(0,high*.50,d*.5+.001,w*.27,.045,.023,key.endsWith('s1')?metal:ink)
  s.box(0,high*.50,d*.5+.003,.038,.003,.001,0xffffff,0,'led')
  s.anchor('pv',w/2,high*.5,-d*.34)
 })
}
// Low swivel casters on the floor cabinets, within the published height.
// The axle positions and bracket sizes are schematic (photos 70–74).
const rolling=new Set(['fla48280tg2eu','fla48460tg2eu','flb48314tg1h','fla48280eu','flb48314tg1'])
const baseHeight=key=>key.includes('mix')?.071:rolling.has(key)?.060:key==='jupitere'?.038:/^(venusc|venuse[23]|hbp[58]0)$/.test(key)?0:.010
function casters(s,w,d,h){
 for(const a of twice)for(const b of twice){
  const x=w*.368*a,z=d*.331*b
  s.box(x,-.004,z,.060,.008,.052,coal,.002)
  s.box(x,-.018,z,.030,.025,.018,metal,.002)
  s.pin(x,-h+.023,z,.023,.025,boot,'x','body',16)
  s.pin(x,-h+.023,z,.009,.027,metal,'x')
 }
}
const externalPack=key=>['venusaext','venusdext','jupitercplusext'].includes(key)
function unit(s,key,spec){
 const [w,H,d]=series(key),h=key==='ths102'||key==='sf2400ac'||/^apx\d+p$/.test(key)?H:H-baseHeight(key)
 if(key==='sxtb500')return xtCabinet(s,key,w,H,d,true)
 if(key==='hb4020s')return expansion(s,key,w,h,d)
 if(key==='ths102')return solaxHead(s,w,h,d)
 if(Object.hasOwn(exposedContact,key))return expansion(s,key,w,h,d)
 if(key==='bp1600'||key==='ab2000l'||externalPack(key))
  return expansion(s,key,w,key==='bp1600'?.180:key==='ab2000l'?.191:h-.015,d)
 if(Object.hasOwn(advancedStorage,key))return advancedStorage[key](s,w,h,d)
 if(key==='hyper2000')return advancedStorage.hallhyper2000(s,w,H,d)
 if(key==='sf800')return hub(s,w,d,H)
 if(key.startsWith('pvhub'))return pvController(s,key.slice(0,9),w,H,d,0)
 if(/^sb[1-4]/.test(key))anker(s,key,w,h,d)
 else if(/^sf|^pvhub|^hyper/.test(key))zendure(s,key,w,h,d)
 else if(/^hb\d/.test(key))hoymiles(s,key,w,h,d,spec?.pairedHMS)
 else if(key.startsWith('stream'))eco(s,key,w,h,d)
 else if(/^us\d|^seg|^bosg/.test(key))rack(s,key,w,h,d)
 else if(/^luna\d+s[01]$|^apx\d+p$|^sbr096$/.test(key))tower(s,key,w,h,d)
 else cabinet(s,key,spec,w,h,d)
}
export function batteryModel(s,{key,packs,spec}){
 if(Object.hasOwn(maxCase,key))return maxTower(s,key,packs)
 if(/^lb\d/.test(key))return hoymilesLB(s,...series(key))
 if(/^luna(107|161|215)/.test(key))return industrialLuna(s,...series(key))
 if(key==='bosg51pro'&&!packs.length)return rack(s,key,...series(key))
 if(/^luna(5e0|5e1|7e1)$/.test(key)&&!packs.length)return expansion(s,key,...series(key))
 const [w,,d]=series(key)
 if(key==='axe50l'&&packs.every(p=>p===key))return growattAXE(s,w,series(key)[1],d,packs.length+1)
 // The loose SolarFlow 800 is a wall bracket unit. Feet belong to its pack.
 if((key==='sf800'||key==='sf2400ac')&&!packs.length)return unit(s,key,spec)
 if(/^luna(7|14|21)s1$/.test(key)&&packs.every(id=>id==='luna7e1'||id==='luna5e1'))
  return lunaS1(s,parseInt(key.slice(4),10)/7+packs.length,spec?.installed)
 if(key.startsWith('pvhub')||key.endsWith('hyper2000')){
  const top=key.endsWith('hyper2000')
  let base=0
  for(const [i,pack] of packs.entries()){
   const [pw,total,pd]=series(pack),feet=i?0:.010,ph=pack==='ab2000l'?.201:total
   if(feet)s.offset(0,feet,0,()=>s.feet(pw,pd,feet))
   s.offset(0,base+feet,0,()=>expansion(s,pack,pw,ph-feet,pd,true))
   base+=ph
  }
  const h=series(key)[1]
  if(top)s.offset(0,base,0,()=>advancedStorage.hallhyper2000(s,w,h,d,packs.length>0))
  else s.offset(0,base+(packs.length?.050:0),0,()=>pvController(s,key.slice(0,9),w,h,d,packs.length))
  return
 }
 // T-BAT H 5.8 V2 and HV11550 V2 stand alongside one another, not in
 // a vertical tower (SolaX T-BAT SYS-HV manual, pp. 10–11 and 16–19).
 if((key==='tbat58v2'||key==='hv11550v2')&&packs.every(p=>p==='hv11550v2')){
  const pitch=w+.35
  for(const [i,id] of [key,...packs].entries())s.offset((i-.5*packs.length)*pitch,0,0,()=>{
   solaxHV(s,id,w,series(id)[1],d,i<packs.length?pitch:0)
  })
  return
 }
 if(key==='tbhs51'||key==='apx50pb1')return expansion(s,key,...series(key))
 if(key==='bosg25pro')return bosCabinet(s,packs.length)
 const foot=key==='ths102'?.060:/^apx\d+p$/.test(key)?.070:baseHeight(key)
 const stream=key==='stream5000'
 // The deeper AB packs sit flush with the front of the head. As in
 // towerSpec(), retain the centre of the complete stack as the datum.
 const level=key==='sf2400pro'||key==='sf800pro2'
 const advance=level?(Math.max(d,...packs.map(k=>series(k)[2]))-d)/2:0
 if(key==='venusd'||key==='venusdext'){
  const depth=series('venusdext')[2]
  for(const a of twice)for(const b of twice)s.pin(a*.209,foot/2,(d-depth)*.5+b*.126,.014,foot,boot,'y')
 }else if(key==='sb4pro'||key.startsWith('sxt')){
  // Front faces align. Use the shallowest compatible pack for both
  // foot rows so the deeper head cannot overhang the rear supports.
  const depth=series(key==='sb4pro'?'bp2700':'sxtb500')[2]
  s.offset(0,foot,(d-depth)*.5,()=>s.feet(w,depth,foot))
 }else if(/^apx\d+p$/.test(key)){
  // Growatt APX stand and four adjustable feet, total 70 mm.
  s.offset(0,.018,0,()=>s.feet(w,d,.018))
  s.box(0,.044,0,w,.052,d,white,.004)
 }else if(/^luna\d+s0$/.test(key)){
  // S0 feet have a broad shoulder and leave an opening in the middle.
  for(const a of twice){
   s.box(a*.283,.005,0,.102,.010,d-.012,metal,.002)
   for(let j=0;j<4;j++)s.box(a*(.218+j*.003),.008-j*.001,.0005,.010,.004+j*.002,d-.014,rim)
  }
 }else if(key==='ths102'){
  // TSYS-HS51 includes a full-width plinth below the modules.
  s.box(0,foot*.5,0,w-.003,foot,d-.004,coal,.007)
  s.box(0,foot*.62,d*.5-.003,w-.009,foot*.71,.006,white,.003)
 }else if(rolling.has(key))s.offset(0,foot,advance,()=>casters(s,w,d,foot))
 else if(foot&&key!=='jupitere'&&!key.includes('mix')&&!stream)s.offset(0,foot,advance,()=>s.feet(w,d,foot))
 let y=stream?0:foot
 for(const pack of packs){
  const [pw,full,pd]=series(pack)
  // The BP5000's upper plug is inside the next unit when stacked.
  // The first AB3000X includes the floor feet in its 194 mm. The
  // separate 2400 AC controller is 88 mm, also when displayed alone.
  const ph=pack==='bp5000'?.310:pack==='bp1600'?.180:pack==='ab2000l'?.201:externalPack(pack)?full-.015:
   key==='sf2400ac'&&pack==='ab3000x'&&y===foot?full-foot:full
  const frontAligned=pack==='venusdext'||pack==='stream5000ext'||pack==='sxtb500'||level||/^bp(1600|2700|5000)$/.test(pack)
  s.offset(0,y,frontAligned?advance+(d-pd)/2:0,()=>{
   expansion(s,pack,pw,ph,pd,true)
  })
  y+=ph
 }
 if(stream){
  y+=foot
  s.offset(0,y,0,()=>s.feet(w,.245,foot))
 }
 if(key==='sf800'&&packs.length){
  const z=-series(packs[packs.length-1])[2]*.254
  const depth=series(key)[1]
  s.lead([[.014,y+.112,z],[.014,y+.071,z+.002],[.11,y+.042,z],[.142,y+.022,z],[.142,y+.002,z]])
  s.pin(.142,y+.008,z,.010,.018,ink,'y')
  for(const n of twice)s.box(n*w*.348,y+.119+d*.5,z-depth*.51,.023,d*.82,.018,rim,.003)
  y+=.119
  s.offset(0,y,z,()=>hub(s,w,d,depth,true))
 }else s.offset(0,y,advance,()=>unit(s,key,spec))
}

// Physical PV input pairs from model datasheets. A tracker can accept
// multiple strings. These counts only drive the drawing, never dispatch.
const inputPairs={
 verto15:4,verto30:8,verto25plus:6,verto30plus:6,
 sun10lp3:4,sun12lp3:4,sun15lp3:4,sun20lp3:4,sh10tv11:3,
 ivgm15klp3g1:4,ivgm20klp3g1:4,mht10k40:4,mht12k40:4,mht15k40:4,mht50k100:8,
 x3ult15afci:4,x3ult20:4,x3ult20afci:4,x3ult25:6,x3ult30:6,x3ult30afci:6,
 x3hyb8g4:3,x3hyb10g4:3,x3hyb12g4:3,x3hyb15g4:3,x3hyb8g4v43:3,x3hyb10g4v43:3,x3hyb12g4v43:3,
 gen245sc:3,gen245plussc:3,gen246plussc:3,gen248plussc:3,
 sun12mb0:4,sun15mb0:4,sun17mb0:4,sun20mb0:4,sun25mb0:4,sun17m5:4,
 sun30mc0:8,sun40mc0:8,sun50mc0:8,sun36m3:8,
 sun100m2:20,sun115m2spd2:20,sun115m2spd12:20,
 sun2000x150mg0:21,sun5000x150mg0:12,sun330h1:28,
 hmt16004t:4,hmt18004t:4,hmt20004t:4,hmt22506t:6,hm1500:4
}
// HF-800-WB §3.2. The sheet's height footnote conflicts with the
// dimensioned elevation: 137.5 mm casting, 182.5 mm over the hanger.
// Use the drawing for the outline and nominal 36.5 mm depth from the table.
// https://w3oss.hoymiles.com/uploadfile/1/202609/f5f09ad5ac.pdf#page=11
function hiFlow800(s,omitLeads){
 const w=.213,h=.1375,d=.0365,x=w/2,z=d/2
 s.box(0,h/2,0,w,h,.023,0xa0a7ac,.010)
 const outline=(a,b,t,r)=>[
  [-a+r,b,t],[a-r,b,t],[a,b+r,t],[a,h-b-r,t],[a-r,h-b,t],[-a+r,h-b,t],[-a,h-b-r,t],[-a,b+r,t]
 ]
 const edge=outline(x,0,.006,.012),face=outline(x-.010,.010,z,.005)
 for(let i=0;i<8;i++){
  const j=(i+1)%8
  s.facet(edge[i],edge[j],face[j],face[i],0xb8bec1,'alloy')
  s.facet(face[i],face[j],[0,h/2,z],[0,h/2,z],0xc1c6c8,'alloy')
 }
 hoymilesBracket(s,h,d,.164,.045,.125,.09,true)
 // Back fins stop around the six fixing bosses and two centre recesses.
 for(let j=-13;j<=13;j++){
  const y=h/2+.0044*j,gap=Math.max(0,Math.abs(j)-4)
  if(gap)for(const side of twice){
   const inner=.028+gap*.0015
   s.box(side*(.094+inner)/2,y,-.0145,.094-inner,.002,.0075,0x646b71)
  }else s.box(0,y,-.0145,.188,.002,.0075,0x646b71)
 }
 for(const side of twice)for(const pos of [-.094,0,.094])
  s.pin(pos,h/2+side*.061,-.013,.005,.006,metal,'z','alloy',6)
 s.label('Hoymiles',0,h*.433,z+.0002,.052,.014,'#50575a',0,0,{fit:true})
 s.plate(0,h*.785,z+.0001,.034,.004,.002,coal,0,'body')
 s.plate(0,h*.785,z+.0003,.030,.002,.001,white,0,'led')
 s.box(x+.008,.060,0,.018,.065,.028,coal,.004)
 for(let j=-2;j<=2;j++)s.box(x+.005,.060+j*.010,.014,.013,.003,.003,ink,.001)
 if(omitLeads)return
 // The PV pair and keyed Flex-S3 socket mount directly to the walls.
 for(const sign of twice){
  const y=.084+sign*.012
  s.pin(-x-.004,y,0,.010,.009,coal,'x','body',8)
  s.pin(-x-.017,y,0,.007,.020,boot,'x')
  s.pin(-x-.028,y,0,.008,.007,ink,'x')
  s.pin(-x-.0335,y,0,sign>0?.006:.005,.005,coal,'x')
  s.pin(-x-.036,y,0,.0036,.0005,boot,'x')
  s.box(-x-.017,y+.007,0,.017,.002,.004,metal)
  s.anchor('pv',-x-.036,y,0)
 }
 s.box(x+.009,.099,0,.021,.029,.026,ink,.004)
 s.pin(x+.019,.099,0,.011,.002,boot,'x')
 for(const [dy,t] of [[.004,0],[-.0035,.004],[-.0035,-.004]])
  s.pin(x+.020,.099+dy,t,.002,.0008,metal,'x')
 s.anchor('ac',x+.020,.099,0)
}
// EF-PS-800, manual / Appearance. 252 × 180 × 35 mm casting below
// the strap. The ribs stop at the badge. Only the left lead is AC.
// https://manuals.ecoflow.com/eu/product/stream-microinverter?lang=en_US
function streamMicro(s,omit){
 const alu=0xbfc4c7
 hoymilesBracket(s,.180,.035,.20,.042,.148,.10,true)
 s.box(0,.09,-.003,.252,.18,.029,alu,.011,'alloy')
 for(let j=-11;j<=11;j++){
  const x=j*.009
  if(Math.abs(x)<.066){
   s.box(x,.131,.014,.003,.092,.007,alu,0,'alloy')
   s.box(x,.024,.014,.003,.042,.007,alu,0,'alloy')
  }else s.box(x,.09,.014,.003,.174,.007,alu,0,'alloy')
 }
 s.box(0,.065,.014,.129,.031,.006,0x64686c,.003)
 s.label('ECOFLOW',0,.065,.0172,.068,.009,'#d7d9de',0,0,{fit:true})
 s.pin(-.098,.004,.013,.0035,.006,white,'z','led')
 if(omit)return
 s.pin(.145,.14,0,.006,.040,boot,'x')
 s.pin(-.136,.14,0,.012,.022,coal,'x','body',8)
 s.pin(-.177,.14,0,.004,.066,boot,'x')
 s.jack(-.207,.14,0,-1,.0095,'ac')
 for(const p of twice)for(const n of twice){
  const x=.035*p+.0175*n
  s.pin(x,-.006,0,.009,.014,coal,'y','body',8)
  s.pin(x,-.021,0,p===n?.008:.0044,.027,boot,'y')
  if(n===p)s.pin(x,-.032,0,.0093,.006,ink,'y')
  s.pin(x,-.0346,0,.0036,.001,0x090b0e,'y')
  if(n<0){s.anchor(p<0?'pv0':'pv1',x,-.035,0);s.anchor('pv',x,-.035,0)}
 }
}
// Microinverter chassis. The connection stubs illustrate lead location.
function micro(s,{id,mppt,omitLeads,inspection}){
 if(id==='bdm600x')return nepBody(s)
 if(id==='stream800')return streamMicro(s,omitLeads)
 if(id==='hf800wb')return hiFlow800(s,omitLeads)
 if(Object.hasOwn(advancedMicros,id))return advancedMicros[id](s,omitLeads)
 const big=/4[wt]|6t|8t|1600|1800|2000|1500|4000|5000/.test(id)
 const slim=!!mppt&&mppt===1,hms=id.startsWith('hms')
 const six=id==='hmt22506t',mit=id.startsWith('mit'),hmt=id.startsWith('hmt')
 const fixture=six?[.33,.25,.037]:hmt?[.326,.222,.0406]:mit?[.3955,.2615,.06]:
  id==='hm1500'?[.28,.176,.033]:id==='evt2000se'?[.30,.1995,.041]:
  slim?[.182,.164,.03]:big?[.331,.218,.0406]:[.261,.18,.0351]
 const pale=hms&&slim
 const wb=Object.hasOwn(hmsFamily,id)
 // HM-600 manual p.21 and EVT1000-B sheet p.2 (catalogue URLs).
 // Total depth includes the rear rail and raised front lens (6.5 mm each).
 const measured={hm600:[.250,.170,.028],evt1000b:[.264,.194,.0355]}[id]
 // On the HMS/HMT drawings the folded mounting ears sit above the rated case.
 const folded=hms&&!wb||mit||hmt||id==='hm1500'
 const tall=folded||id==='hm600'
 const size=hms&&slim?[.164,.182,.030]:fixture
 const [w,bodyHeight,d]=measured||size
 const h=tall?bodyHeight+(mit?.0468:id==='hm600'?.052:six?.038:hmt?.050:hms&&!slim&&!big?.045:.043):bodyHeight
 const se=id==='evt2000se'
 const z=(d-(measured||se?.013:tall?.010:0))/2,bh=tall?bodyHeight:id==='evt1000b'?.163:h*.796
 if(wb)hmsBody(s,id,w,h,d,inspection)
 else{
  const colour=pale?0xb7bdc2:0x242629
  s.box(0,bh/2,0,w,bh,2*z,colour,.007)
  s.box(0,bh/2,-z+(folded?.004:.002),w-.008,bh-.009,folded?.014:.017,ink,.005)
  if(id==='hm600'&&!omitLeads)for(const side of twice){
   // Strain relief fills the gap to the original harness datum.
   for(const a of twice)s.pin(side*.128,bh*.32+a*.0055,0,.0036,.007,ink,'x')
   if(side<0)s.pin(side*.128,bh*.813,0,.006,.007,ink,'x')
  }
  // Slots and open handle in the folded mounting plate.
  const hm=id==='hm600',evt=id==='evt1000b'
  const bar=hm||evt?0xb0b6bc:ink
  if(folded){
   const hanger=mit?[.264,.206,.130]:hmt||hms&&big?[.2168,.1465,.102]:
    slim?[.108,0,0]:id==='hm1500'?[.196,.136,.092]:[.20996,.152,.096]
   hoymilesBracket(s,bh,d,hanger[0],h-bh,hanger[1],hanger[2])
  }else if(hm)s.box(0,(h+bh-.001)/2,-z,w*.958,h-bh+.001,.006,bar,.001)
  else if(se)hoymilesBracket(s,bh,d,.222,h-bh,.164,.094)
  else if(!evt)s.box(0,h-.006,-z,w*.50,.012,.006,bar,.002)
  for(const n of twice){
   if(evt){
    envertechEar(s,n*.061,bh,-z)
   }else if(hm){
    const tx=n*w*.355
    s.plate(tx,h*.89,-z+.0036,.013,.024,.006,0x72787d)
    s.box(tx,h*.938,-z+.0032,.007,.012,.0006,0x72787d)
   }else if(!folded&&!se){
    s.box(w*.21*n,h*.878,-z,w*.047,h*.198,.006,bar,.001)
    s.box(w*.333*n,h*.888,-z,w*.062,h*.216,.006,bar,.001)
    s.box(w*.27*n,bh+.006,-z,w*.088,.018,.006,bar)
   }
   for(let j=0;j<4;j++){
    const sx=n*(w/2-.008),sy=bh*(.064+j*.29)
    s.pin(sx,sy,z,.0026,.002,pale?metal:rim,'z','body',8)
   }
  }
  const ribs=(n,front)=>{
   for(let j=0;j<n;j++){
    const h0=(j+.5)/n
    if(mit){
     // MIT-8T §3.2: an unbroken fin field on the reverse, a stepped
     // interruption and label land on the visible casting.
     const x=(h0-.5)*w*.88
     const top=x>=0?bh*.68:bh*.952-Math.sqrt(Math.max(0,.033**2-(x+.034)**2))*2.65
     const low=bh*(h0<.19?.38:h0>.74?.48:.12)
     s.box(x,(top+low)/2,front,.003,top-low,.006,0x35373a)
     if(low>bh*.22)s.box(x,(low+bh*.04)/2,front-.0008,.003,low-bh*.04,.005,0x47494c)
     s.box(x,bh/2,-z-.003,.003,bh*.956,.004,0x303235)
    }else if(hms&&big||hmt&&!six){
     const wide=hms,cut=h0>(wide?.35:.38)&&h0<.85
     const island=wide?.405:.207,span=cut?.47-island:.94
     const y=(.045+h0*.91)*bh
     if(cut)for(const k of twice)s.box(k*(.47+island)*w/2,y,front,w*span,.0028,.006,0x414448)
     else s.box(0,y,front,w*span,.0028,.006,0x414448)
    }else s.box(0,(.046+h0*.908)*bh,front,w*.925,.0027,.0065,0x34363a)
   }
  }
  if(hm||evt){
   const y=bh*(evt?.265:.248)
   if(hm){
    for(let n=0;n<3;n++)s.box(0,bh-.006-n*.004,z+.001,w*.925,.0017,.002,0x35373a)
    s.box(0,h-.005,-z,w*.945,.01,.006,bar,.001)
   }
   s.plate(0,bh*.5,z+.001,w*.923,bh*.865,.006,0x28282a,0,'body')
   const plate=evt?.667:.334
   s.plate(0,y,z+.0014,w*plate,bh*.262,.002,evt?0x101112:0x28292b,0,'body')
   s.label(hm?'Hoymiles':'Envertech',0,y+.006,z+.002,w*plate*.591,.011,hm?'#939494':'#e4e6e8',0,0,{fit:true})
   s.label(hm?'HM-600':'EVT1000-B',0,y-.006,z+.002,w*plate*.357,.009,'#a3a6a8',0,0,{fit:true})
   s.pin(0,bh*(evt?.565:.695),z+.003,.004,.006,0x131519)
  }else if(se){
   // EVT2000SE p. 1. Concentric returns around the offset nameplate.
   for(let j=0;j<9;j++){
    const r=.014+j*.007,yy=bh*.5,xx=-j*.0065
    for(const n of twice)s.box((xx+.141)/2,yy+n*r,z+.002,.141-xx,.003,.006,0x414347)
    const point=(k,t,dep)=>[xx-t*Math.sin(k*Math.PI/14),yy+t*Math.cos(k*Math.PI/14),z+dep]
    for(let k=0;k<14;k++){
     const a=point(k,r+.0015,.005),b=point(k+1,r+.0015,.005)
     const c=point(k+1,r-.0015,.005),e=point(k,r-.0015,.005)
     s.facet(a,b,c,e,0x414347)
     s.facet(a,point(k,r+.0015,0),point(k+1,r+.0015,0),b,coal)
     s.facet(e,c,point(k+1,r-.0015,0),point(k,r-.0015,0),0x2d3034)
    }
   }
   s.plate(.065,bh*.5,z+.001,.147,.021,.010,ink)
   s.label('ENVERTECH',.042,bh*.5,z+.0014,.073,.009,'#ffffff')
   s.box(.114,bh*.5,z+.0015,.049,.004,.001,0xb51f20)
   s.pin(.13,.009,z+.004,.004,.005,white,'z','led')
  }else if(hms&&slim){
   ribs(19,-z-.0017)
   s.label('Hoymiles',0,bh*.48,z+.0008,.071,.016,'#55575b')
  }else if(!pale){
   ribs(mit?44:22,z+.002)
   if(hms&&big||hmt&&!six){
    s.plate(0,bh*.602,z+.0004,w*(hms?.804:.406),bh*.417,.004,0x272b30,0,'body')
    if(hms)for(const n of twice)s.pin(n*w*.337,bh*.742,z+.001,.009,.002,ink)
   }
  }
  if(folded){
   const side=slim||mit||hms&&big?-1:1,sy=slim?.245:hms?.504:six?.89:.54
   const sx=slim?0:w*(mit?.39:hms?.296:-.31)
   s.pin(sx,bh*sy,side*(z+.003),.006,.005,ink)
   s.pin(sx,bh*sy,side*(z+.0056),.003,.0004,white,'z','led')
  }else if(evt)s.pin(0,bh*.565,z+.006,.0028,.001,white,'z','led')
  else if(!se)s.box(0,bh*.695,z+.006,w*.103,.0029,.001,0xffffff,0,'led')
 }
 if(omitLeads)return
 const x=w/2,leadHeight=tall||id==='evt1000b'?bh:fixture[1]*.796
 if(id==='evt1000b'||folded||id==='hm600'){
  const side=hms&&!slim||six||id==='hm1500'||id==='hm600'?-1:1
  const level=slim?.361:mit?.604:hms&&big||six?.865:hms||hmt?.548:id==='hm600'?.565:id==='hm1500'?.657:.751
  s.pin(side*(x+.002),bh*level,0,.007,.006,coal,'x')
  s.pin(side*(x+.017),bh*level,0,.0055,.030,boot,'x')
  s.pin(side*(x+.033),bh*level,0,.0048,.004,ink,'x')
 }
 if(id==='hm600'||id==='hm1500'){
  s.pin(x+.026,leadHeight*.813,0,.0045,.056,boot,'x')
  s.jack(x+.054,leadHeight*.813,0,1,.010)
 }else if(se){
  s.pin(.112,-.004,0,.006,.010,coal,'y')
  s.pin(.112,-.049,0,.0036,.083,boot,'y')
 }
 const pairs=inputPairs[id],ports=mit||id==='evt2000se'?4:pairs??Math.max(1,Math.min(8,mppt||2))
 for(let i=0;i<ports;i++){
  if(se){
   for(const p of twice){
    const u=(i-1.5)*.053+p*.011
    s.pin(u,-.018,0,.0036,.038,boot,'y')
    s.pin(u,-.049,0,.009,.032,ink,'y')
    s.pin(u,-.063,0,.006,.013,p>0?0xab463b:metal,'y')
    s.anchor('pv',u,-.069,0)
   }
   continue
  }
  const n=six?-1:ports===1?1:i%2?1:-1
  // Each collar measures 14.04 mm across. Stagger the pairs without
  // intersecting the adjacent collars, including all six on the 6T.
  const row=six?i:Math.floor(i/2)
  const y=leadHeight*(id==='evt1000b'?.565:id==='hm600'?.32:hms&&!big&&!slim?.227:hmt&&!six?.24:.146)+row*.031
  for(const sign of twice){
   const b=y+sign*(id==='evt1000b'?.011:.0075)
   const len=(mit?.083:folded?.052:.027)+.011*Math.floor(i/2)+.005*sign
   if(folded)s.pin(n*(x+.003),b,0,.006,.009,coal,'x','body',8)
   s.pin(n*(x+len/2),b,0,.0028,len+.002,boot,'x','body',8)
   s.jack(n*(x+len),b,0,n,.0052,'pv')
  }
 }
 const dir=wb||hms&&(slim||big)||six||mit||id.startsWith('evt')?1:-1
 const y=leadHeight*(id==='evt1000b'?.20:folded?.851:.813)
 const reach=mit?.128:folded||id==='hm600'?.095:.043
 s.pin(dir*(x+reach/2),y,0,.005,reach+.002,boot,'x')
 if(folded)s.pin(dir*(x+.006),y,0,.009,.015,ink,'x','body',8)
 s.jack(dir*(x+reach),y,0,dir,.0095,'ac')
}
// Enclosure dimensions omit protruding leads and retaining plates.
// Approximate examples stay within the same product family.
function invBody({id,brand}){
 // B × H × T. Cached manufacturer tables: research/labor27/allinv/localcache/
 // trex10klp3g01.png and ivgm15klp3g1.png (printed H first).
 // https://de.goodwe.com/Ftp/Downloads/Datasheet/DE/GW_ESA-5-30kW_Datasheet_EMEA-DE.pdf p.2
 if(id==='trex10klp3g01')return [.475,.655,.266]
 if(/^ivgm(15|20)klp3g1$/.test(id))return [.450,.750,.268]
 if(/^gw(15|20)ketag20$/.test(id))return [.800,.340,.270]
 if(brand==='Huawei'){
  if(id.endsWith('h1'))return [1.048,.732,.395]
  if(id.endsWith('mg0'))return [1,.71,.395]
  if(id.includes('m2'))return [1.035,.70,.365]
  if(/(mc0|m3)$/.test(id))return [.64,.53,.27]
  if(/(mb0|m5)$/.test(id))return [.546,.46,.228]
  if(id.endsWith('map0'))return [.49,.46,.13]
  if(/(lb0|lc0)$/.test(id))return [.425,.3765,.15]
  return id.endsWith('l1')?[.365,.365,.156]:[.525,.47,.1465]
 }
 if(brand==='Hoymiles')return id.startsWith('hione')?[.62,.36,.255]:[.539,.696,.232]
 if(brand==='Deye')return /15|20/.test(id)?[.456,.75,.2685]:[.386,.66,.25]
 if(brand==='Fronius'){
  if(id.startsWith('gen'))return /^gen24[68]plus/.test(id)?[.529,.595,.180]:[.474,.530,.165]
  return id==='verto30'||id.endsWith('plus')?[.574,.865,.279]:[.540,.730,.278]
 }
 if(brand==='SolaX')return id.startsWith('x3ult')?[.696,.526,.24]:id.endsWith('p')?[.56,.503,.21]:[.503,.503,.199]
 if(brand==='Sungrow')return [.62,.48,.195]
 if(brand==='SMA')return [.467,.555,.239]
 if(brand==='RCT Power')return [.585,.57,.2]
 if(brand==='Solinteg')return id.startsWith('mht50')?[.8,.62,.3]:[.534,.418,.21]
 if(brand==='Haier')return [.7,.30,.26]
 return [.476,.546,.212]
}
// The front window is not a two-line LCD. The small fan emblem above
// the silk screen catches the light on the black glass (lab-photos 115–135).
export function huaweiBadge(s,x,y,z,scale=1,dark=false){
 const r=.009*scale
 for(const sign of twice)for(let k=0;k<4;k++){
  const ray=(t,a)=>[x+sign*t*r*Math.sin(a),y+t*r*Math.cos(a),z]
  const a=.19+k*.36
  const corners=[ray(.08,a-.105),ray(.84,a-.16),ray(1,a),ray(.82,a+.16)]
  if(sign===1)corners.reverse()
  s.facet(...corners,dark?0x5e636b:0xe4e5e6)
 }
 s.label('HUAWEI',x,y-r*.46,z+.00015,2.4*r,.59*r,dark?'#5e636b':'#eeefef',0,0,{fit:true})
}
// Product faces match the catalogue plates in lab-photos.json, 136–158.
function inverterFace(s,i,w,h,front){
 const {brand,id}=i
 const text=(name,x,y,width,height,color='#25292c')=>
  s.label(name,x*w,y*h,front+.0029,width*w,height*h,color,0,0,{fit:true})
 const trim=(x,y,W,H,r,c,z=.001,f='glass')=>
  s.plate(x*w,y*h,front+z,W*w,H*h,r,c,0,f)
 const light=(x,y,W=.032,H=.005)=>s.box(x*w,y*h,front+.0028,W*w,H*h,.001,0xffffff,0,'led')
 const dot=(x,y,r,c,off=0)=>s.pin(x*w,y*h,front+.0027+off,r,.0012,c,'z','body',r>.007?12:8)
 if(brand==='SolaX'){
  const ultra=id.startsWith('x3ult')
  text('SOLAX',0,.757,.235,.061)
  text('POWER',.041,.712,.129,.024,'#484b49')
  trim(0,.29,ultra?.315:.264,ultra?.21:.253,.008,0x232326)
  trim(0,ultra?.29:.352,ultra?.119:.139,.056,.003,0x87964e,.0016)
  for(let n=0;n<3;n++)dot(ultra?.119:.092,ultra?.336-.046*n:.365-.02*n,.0021,n?0x788786:0x84b249)
  if(ultra){
   for(const n of twice)dot(-.115,.29+.044*n,.007,0x626568)
   for(const n of twice)for(const j of [-1,0,1]){
    dot(j*.452,.5+.439*n,.010,metal)
    dot(j*.452,.5+.439*n,.004,coal,.0002)
   }
   for(const n of twice){dot(n*.452,.5,.010,metal);dot(n*.452,.5,.004,coal,.0002)}
  }else for(let n=0;n<4;n++)dot((n-1.5)*.048,.221,.006,0x626568)
  light(ultra?.119:0,ultra?.255:.297,.021,.0025)
 }else if(brand==='SMA'){
  // Sunny Tripower Hybrid X, STPHxx-60. Blue block over red stripe.
  for(const [r,c,t] of [[.272,0xdfdfe1,.0005],[.217,0xd4d8dc,.001],[.155,0x36393f,.0016]])
   s.pin(0,h*.53,front+t,w*r,.0004,c,'z','body',48)
  trim(0,.533,.119,.019,.002,0xb22832,.0021)
  trim(0,.561,.119,.037,.002,0x28517a,.0022)
  text('SMA',0,.562,.098,.032,'#f7f8ff')
  text('SUNNY TRIPOWER HYBRID',-.287,.091,.276,.014,'#8e9296')
  for(const n of [-1,0,1])dot(n*.047,.463,.004,n===-1?0x8db554:0x606468)
 }else if(brand==='Solinteg'){
  const wide=id.startsWith('mht50')
  trim(-.336,.838,.195,.065,.006,ink)
  text('Solinteg',-.336,.837,.162,.042,'#ededec')
  const span=wide?.428:.586
  trim(0,.5,wide?.084:.143,span,.011,0x161b1f)
  trim(0,.5+span*.15,.021,span*.475,.004,0x1e454f,.0016)
  light(0,.5+span*.15,.005,span*.44)
  for(const n of twice)dot(n*(wide?.019:.029),.5-span*.175,.003,0x838991)
  trim(0,.5-span*.306,wide?.061:.096,span*.113,.002,0x353d40,.0016)
  dot(0,.5-span*.42,.004,metal)
  if(wide)for(const n of twice){
   for(const j of [-1,-.333,.333,1])dot(j*.452,.5+n*.45,.006,metal)
   dot(n*.452,.5,.006,metal)
  }
 }else if(brand==='Sungrow'){
  trim(0,.696,.121,.106,.003,0x151b21)
  for(const n of [-1,0,1])dot(n*.024,.696,.0027,0xa9afb5)
  light(0,.675,.029,.003)
  text('SUNGROW',0,.187,.153,.026,'#8f959a')
  for(const n of twice)for(const j of twice)dot(n*.38,.50+.427*j,.007,metal)
 }else if(brand==='FelicityESS'){
  const isTrex=id.startsWith('trex')
  text(isTrex?'FelicityESS':'Felicitysolar',-.256,.91,.306,.042,'#bc6b30')
  const y=isTrex?.501:.605
  trim(0,y,.464,.126,.046,0x1b1c20)
  trim(0,y,.145,.071,.003,isTrex?0x91a59a:0x315e8b,.0016)
  for(const n of [-1.5,-.5,.5,1.5])dot(-.145,y+n*.016,.0039,0x8cbe74)
  for(const n of twice){
   dot(.145,y+n*.019,.006,metal)
   dot(.145+n*.030,y,.006,metal)
  }
  trim(0,isTrex?.271:.38,.987,.004,0,0x9ea3a7,.001,'body')
  if(isTrex){
   for(const n of twice)for(const j of [.047,.221,.575,.944])dot(n*.452,j,.006,metal)
   for(const j of [.047,.944])dot(0,j,.006,metal)
  }
 }else if(brand==='RCT Power'){
  trim(0,.37,.354,.198,.011,0xb3b6b9,.001,'body')
  trim(-.051,.377,.135,.071,.002,0x373d40,.0016)
  text('RCT',.083,.388,.092,.032,'#313536')
  text('POWER',.083,.359,.088,.015,'#9b3b3d')
  for(const j of [-1,0,1])dot(-.051+j*.024,.322,.003,coal)
  for(const n of twice)for(const j of twice)dot(n*.451,.5+j*.455,.0045,metal)
 }else if(brand==='Deye'){
  const large=/15|20/.test(id),y=large?.617:.523,a=large?.312:.364,b=a*w/h
  trim(0,y,a,b,.006,0x222529)
  trim(0,y+.056*b,a*.601,b*.401,.002,0xabb9b8,.0016)
  for(const n of [-1.5,-.5,.5,1.5])dot(n*.041,y+.347*b,.0032,n>0?0x798351:0x999494)
  for(const n of twice){
   dot(n*.059,y-.317*b,.005,0x586371)
   dot(0,y-(.317+n*.085)*b,.005,0x586371)
  }
  trim(0,large?.389:.277,.988,.003,0,metal,.001,'body')
 }else{
  trim(0,.50,.31,.162,.006,coal)
  text(brand,0,.817,.28,.05,'#53575c')
  light(0,.48)
 }
}
// Bottom views in the manufacturer drawings look towards +Y, with the
// front cover along the top edge. Keep polarity columns aligned in X.
function undersideLegend(s,text,x,y,z,width){
 s.label(text,x,y,z,width,.010,'#242b32',Math.PI/2,0,{fit:true})
}
function undersideFan(s,x,z,r){
 s.pin(x,-.001,z,r,.006,boot,'y','body',28)
 s.pin(x,-.004,z,r*.26,.004,metal,'y')
 for(let j=0;j<7;j++){
  const at=(a,k)=>[x+r*k*Math.cos(a+j*2*Math.PI/7),-.0045,z+r*k*Math.sin(a+j*2*Math.PI/7)]
  s.facet(at(0,.19),at(.23,.94),at(.78,.89),at(.57,.19),0x58616b)
 }
 for(let j=-4;j<=4;j++){
  const length=2*r*Math.sqrt(1-(j*.21)**2)
  s.box(x+r*j*.21,-.007,z,.002,.002,length,metal)
 }
 for(const side of twice)s.box(x,-.008,z+r*side*.4,r*1.83,.002,.002,metal)
}
// HIT-(5–20)L-G3 and G3S §4.1. Both have the same ten glands. The PV
// entries each carry multiple wires, independent of the MPPT count.
// https://www.hoymiles.com/uploadfile/1/202506/ec8b1b6a09.pdf#page=10
// https://w3oss.hoymiles.com/uploadfile/1/202608/aa06b51275.pdf#page=10
function hitG3(s,lcd=false){
 const w=.539,h=.678,d=.232,z=d/2+(lcd?.0015:-.0018),split=h*.38
 s.offset(0,.018,0,()=>{
  s.box(0,h/2,-.024,w-.042,h-.014,d-.088,0xb9bec1,.03)
  s.offset(0,.034,-d/2,()=>s.fins(.436,h-.075,.057,31,0x646a71))
  s.box(0,(h+split)/2,z-.057,w,h-split,.106,0xedeff0,.048)
  s.box(0,split/2,z-.058,w-.006,split,.104,0xc0c4c6,.042)
  // Shallow seam between the removable wiring cover and upper shell.
  s.box(0,split,z-.041,w-.016,.084,.063,0xa3a9ad,.016)
  s.box(0,split+.028,z-.033,w-.046,.055,.057,0xedeff0,.008)
  s.box(0,split-.027,z-.035,w-.046,.052,.056,0xc0c4c6,.008)
  // The inset reveal follows the slight taper of the two covers.
  for(const sign of twice){
   for(const [top,edges] of [
    [true,[[0,.911],[.103,.904],[.169,.89],[.18,.88],[.19,.856],[.2,.69],[.204,.50],[.204,.38]]],
    [false,[[0,.09],[.10,.096],[.17,.113],[.182,.126],[.189,.15],[.204,.38]]]
   ]){
    const point=([x,t],k)=>[sign*x*k,h*(.38+(t-.38)*k),z-(top?.0038:.0058)]
    for(let n=1;n<edges.length;n++){
     const a=edges[n-1],b=edges[n]
     const strip=[point(a,1),point(a,.992),point(b,.992),point(b,1)]
     if((sign===1)!==top)strip.reverse()
     s.facet(...strip,top?0xb5babe:0x92999f)
    }
   }
  }
  const y=h*.585
  if(lcd){
   hoymilesMedallion(s,h*.735,z-.0038)
   s.plate(0,y,z-.0036,.119,.086,.005,0xa8afb4,0,'body')
   s.plate(0,y,z-.0028,.115,.082,.004,0xc9cdcf,0,'body')
   s.plate(0,y,z-.002,.079,.049,.002,boot)
   s.plate(0,y,z-.0015,.074,.044,.001,0x26343e)
  }else{
   s.label('Hoymiles',0,h*.847,z-.0036,.084,.024,'#34393e',0,0,{fit:true})
   for(const [r,dz,c] of [[.055,-.003,metal],[.051,-.002,white],[.045,-.001,coal],[.043,0,0xd3d9dd]])
    s.pin(0,y,z+dz,r,.0012,c,'z','body',40)
   for(const [x,v] of [[0,.026],[-.024,.002],[.024,.002],[-.015,-.023],[.015,-.023]]){
    s.plate(x,y+v,z+.0008,.0103,.0103,.002,ink,0,'body')
    s.plate(x,y+v,z+.0015,.0078,.0078,.0015,0xc0efff,0,'led')
   }
  }
  s.pin(-.256,split-.036,.018,.0185,.019,coal,'x')
  s.box(-.267,split-.036,.018,.005,.012,.035,boot,.002)
  for(const dy of [-.01,.01])s.pin(.26,split-.049+dy,.012,.0052,.015,metal,'x','alloy',6)
  for(const side of twice){
   s.plate(side*.249,h*.535,-.024,.066,.136,.003,0xcdd1d3,side,'body')
   for(let j=0;j<5;j++)s.plate(side*.2494,h*.58-.011*j,-.024,.052,.002,0,metal,side,'body')
  }
  s.box(0,.009,.01,.388,.022,.125,0xc7cccf,.005)
  for(const x of [-.098,-.068])s.pin(x,-.004,-.027,.008,.009,metal,'y','body',6)
  s.box(0,.011,-.078,.28,.024,.07,0x878e95,.004)
  for(let j=-1;j<=1;j++)undersideFan(s,j*.097,-.078,.031)
  for(const [title,x,t,multi] of [
   ['PV1',-.159,.043,true],['BAT−',-.098,.043],['BAT+',-.036,.043],
   ['COM1',.035,.043,true],['COM2',.105,.043,true],['DTS',.165,.043],
   ['PV2',-.159,-.018,true],['GEN',0,-.018],['EPS',.070,-.018],['GRID',.145,-.018]
  ]){
   const r=title==='DTS'?.014:.023
   s.pin(x,-.005,t,r,.012,ink,'y','body',8)
   s.pin(x,-.012,t,r*.85,.010,metal,'y','body',12)
   s.pin(x,-.016,t,r*.69,multi?.0035:.004,coal,'y','body',12)
   if(multi)for(let j=0;j<6;j++){
    const a=j*Math.PI/3
    s.pin(x+.01*Math.sin(a),-.0179,t+.01*Math.cos(a),.0033,.0002,boot,'y','body',6)
   }
   undersideLegend(s,title,x,-.0025,t-.026,.006*title.length)
   if(title.startsWith('PV'))s.anchor(title.toLowerCase(),x,-.018,t)
   if(title==='BAT−'||title==='BAT+')s.anchor(title==='BAT+'?'bat+':'bat-',x,-.018,t)
   if(title==='PV1'||title==='GRID')s.anchor(title==='PV1'?'pv':'ac',x,-.018,t)
  }
 })
}
function hoymilesMedallion(s,y,z){
 s.pin(0,y,z+.0003,.026,.0006,0x51585e,'z','body',32)
 s.pin(0,y,z+.0008,.024,.0006,0xc6cbce,'z','alloy',32)
 s.label('H',0,y,z+.0013,.034,.032,'#4b5257',0,0,{fit:true})
}
// HiOne-T §4.1 figs 4-1/4-2 and §8.3. Show the inverter without the
// decorative side covers. The PV strings share one left-hand cable entry.
// https://w3oss.hoymiles.com/uploadfile/1/202610/aba1d00ccc.pdf#page=14
function hiOneHead(s,w,h,d){
 const z=d/2-.0015,x=w/2,split=.143
 s.box(0,h/2,-.004,w-.054,h,d-.009,0x55585d,.004)
 s.box(0,(h+split)/2,z-.005,w,h-split,.01,ink,.003,'glass')
 s.box(0,split/2,z-.005,w,split-.001,.01,0x696b6e,.003)
 hoymilesMedallion(s,.069,z)
 for(const k of [-1,0,1]){
  s.label(k?'–.–':'–%',k*.103,.298,z+.0006,.052,.024,'#e1ebef',0,0,{fit:true})
  s.pin(k*.046,.255,z+.0005,.0085,.001,metal)
  s.pin(k*.046,.255,z+.0012,.0067,.001,ink)
  s.pin(k*.046,.255,z+.0018,.0032,.0004,white,'z','led')
 }
 // Side service recesses. From the left the AC, PV and data glands
 // run rear to front. The separate right opening is for parallel packs.
 const seat=x-.025
 for(const side of twice){
  s.box(side*(seat+.001),h/2,0,.005,h-.008,d-.018,0x373a3f,.002)
  s.box(side*(seat+.004),.063,.004,.006,.118,.218,0x787e81,.002)
  s.box(side*(seat+.006),.243,0,.009,.223,.207,0x707476,.003)
  for(let j=0;j<5;j++)s.box(side*(seat+.014),.249,-.096+j*.022,.012,.193,.003,0x44464a)
 }
 function entry(side,t,port,holes){
  const y=.058
  for(const [off,r,l,c,n] of [[.010,.025,.009,ink,8],[.016,.022,.008,metal,16],[.021,.019,.004,coal,16]])
   s.pin(side*(seat+off),y,t,r,l,c,'x','body',n)
  if(holes)for(let j=0;j<holes;j++){
   const a=2*Math.PI*j/(holes-1),r=j?.012:0
   s.pin(side*(seat+.0234),y+r*Math.cos(a),t+r*Math.sin(a),.0033,.001,boot,'x','body',8)
  }
  if(port)s.anchor(port,side*(seat+(holes?.0239:.023)),y,t)
 }
 entry(-1,-.063,'ac',0)
 entry(-1,.001,'pv',8)
 entry(-1,.066,null,8)
 entry(1,-.042,null,0)
 for(const [y,t,r] of [[.312,.077,.009],[.291,.018,.015],[.242,.062,.007],[.184,.062,.024]])
  s.pin(-seat-.014,y,t,r,.014,ink,'x','body',16)
 s.box(-seat-.022,.184,.062,.004,.032,.011,metal,.001)
 s.pin(-seat-.012,.096,-.093,.006,.012,metal,'x','alloy',6)
}
// MAP0 fig. 2-8 and MB0 fig. 2-11: estimated column pitches match the
// Windows cases. The installed harness fans out to the saved game targets.
// LC0 EDOC1100325442 fig. 2-7: only the 10K has a fan.
function huaweiBottom(s,w,family,id){
 const mb=family==='mb0',map=family==='map0',lc=family==='lc0',lb=family==='lb0',l1=family==='l1'
 const pairs=mb?4:lc?3:2,ac=w*.301
 const mark=(text,x,z,width=.022)=>undersideLegend(s,text,x,-.0034,z,width)
 const pair=(x,title,bat=false)=>{
  for(const z of [.018,-.020]){
   sunSocket(s,x,z,z>0,bat)
   if(map||mb)s.anchor(title+(z>0?'+':'-'),x,-.035,z)
  }
  mark(title,x,-.001)
 }
 const start=mb?-.136:map?-.1571:-w*.346
 const pitch=mb?.0345:map?.031:w*.248/(lc||lb?3:2)
 const bat=start+pitch*(lb?3:pairs)
 const fe=mb?-.176:map?-.0261:-w*.007
 const com=mb?.0735:map?.0447:l1?w*.172:w*.091
 s.box(0,.002,.001,w*.857,.010,.075,0xc8cccf,.003)
 // The isolator is on the left wall, with a projecting hand lever.
 const lever=-w/2,y=mb?.105:.084,t=map?-.028:mb?.008:-.039
 s.pin(lever+.012,y,t,.020,.019,coal,'x','body',16)
 s.pin(lever+.004,y,t,.015,.006,ink,'x','body',16)
 s.box(lever+.002,y,t,.004,.034,.010,boot,.001)
 s.box(lever+.001,y+.009,t,.002,.008,.002,metal)
 for(const dy of [-.01,.01])s.pin(-lever-.009,y+dy,t,.004,.016,metal,'x','alloy',6)
 if(!mb){
  const valve=map?-.1967:-w*.404
  s.pin(valve,-.006,-.015,.011,.012,coal,'y')
  s.pin(valve,-.011,-.015,.008,.006,metal,'y')
  for(const k of [-1,0,1])s.box(valve+k*.004,-.014,-.015,.0015,.001,.010,boot)
 }
 for(let j=0;j<pairs;j++){
  const x=start+j*pitch
  pair(x,'PV'+(j+1))
  s.anchor('pv'+j,x,-.035,.018)
  if(!j)s.anchor('pv',x,-.035,.018)
 }
 if(lb)for(const t of [.018,-.020])s.pin(start+2*pitch,-.004,t,.01,.006,metal,'y')
 pair(bat,mb?'BAT1':'BAT',true)
 if(mb){
  pair(bat+pitch,'BAT2',true)
  s.box(0,.004,-.07,.21,.012,.085,metal,.003)
  undersideFan(s,0,-.07,.039)
  for(const k of twice)for(let j=0;j<10;j++)s.box(k*(.048+j*.0055),-.002,-.07,.0025,.002,.066,coal)
 }
 if(id==='sun10lc0'){
  s.box(.133,.004,-.038,.059,.012,.056,metal,.003)
  undersideFan(s,.133,-.038,.025)
 }
 s.pin(fe,-.010,-.006,.014,.021,ink,'y','body',8)
 s.pin(fe,-.021,-.006,.010,.007,metal,'y')
 s.pin(fe,-.024,-.006,.0075,.002,boot,'y')
 mark('4G/FE',fe,.022,.026)
 if(l1||lc||lb){
  const ant=l1?w*.076:w*.185
  s.pin(ant,-.013,-.006,.0095,.03,coal,'y')
  s.pin(ant,-.033,-.006,.006,.02,boot,'y')
  mark('ANT',ant,.022)
 }
 const comW=map?.066:mb?.036:.026
 s.box(com,-.011,.003,comW,.024,.044,coal,.003)
 s.box(com,-.023,.003,comW-.005,.006,.037,ink,.002)
 s.box(com,-.026,.003,.005,.002,.02,metal)
 s.label('COM',com,-.0274,.016,.018,.009,'#edf1f3',Math.PI/2,0,{fit:true})
 mark('AC',ac,-.021,.014)
 s.box(ac,-.004,.012,.051,.021,.05,coal,.004)
 s.pin(ac,-.029,.018,.021,.054,ink,'y','body',8)
 s.pin(ac,-.052,.018,.016,.012,boot,'y')
 s.anchor('ac',ac,-.058,.018)
}
// Huawei EDOC1100369103 / EDOC1100369104, EDOC1100284360 and EDOC1100248746.
// MG0 divides the inputs 9+12, H1 has two 14-string fields, M2 uses 8+6+6.
// The catalogue's 12-string example leaves nine of the 21 pairs capped.
function highPowerBottom(s,id){
 const fitted=id==='sun5000x150mg0'&&new Set([1,3,4,6,8,9,10,13,16,18,19,21])
 const h1=id.endsWith('h1'),m2=id.includes('m2'),pitch=h1?.031:.034
 const banks=m2?[
  [-.344,.092,[1,2,3,4]],[-.344,.012,[5,6,7,8]],
  [-.094,.092,[9,10,11]],[-.094,.012,[12,13,14]],
  [.119,.092,[15,16,17]],[.119,.012,[18,19,20]]
 ]:h1?[
  [-.243,.092,[1,2,3,4,5,6,7]],[-.243,.012,[8,9,10,11,12,13,14]],
  [.056,.092,[15,16,17,18,19,20,21]],[.056,.012,[22,23,24,25,26,27,28]]
 ]:[
  [-.223,.092,[1,2,3,4,5]],[-.223,.012,[6,7,8,9]],
  [.056,.092,[10,11,12,16,17,18]],[.056,.012,[13,14,15,19,20,21]]
 ]
 for(const [x0,t,indices] of banks){
  s.box(x0+(indices.length-1)*pitch/2,.002,t,indices.length*pitch,.01,.078,rim,.002)
  for(const [j,id] of indices.entries()){
   const x=x0+j*pitch
   for(const sign of twice){
    const z=t+sign*.019
    if(!fitted||fitted.has(id)){
     sunSocket(s,x,z,sign>0)
     s.anchor('pv',x,-.035,z)
    }else{
     s.pin(x,-.008,z,.010,.018,boot,'y')
     s.pin(x,-.019,z,.012,.011,coal,'y','body',8)
     s.pin(x,-.025,z,.0095,.004,metal,'y')
    }
   }
   undersideLegend(s,'PV'+id,x,-.0035,t,.021)
  }
 }
 for(const x of (m2?[-.178,.035,.248]:[-.325,.325])){
  const u=m2?.09:.016,vertical=!m2&&!h1&&x>0
  s.pin(x,-.01,u,.027,.026,coal,'y','body',16)
  s.box(x,-.025,u,vertical?.014:.074,.024,vertical?.074:.014,ink,.004)
  if(m2)s.pin(x+.014,-.008,.051,.0075,.018,metal,'y')
 }
 if(h1){
  // SUN2000-330KTL-H1 fig. 2-7: auxiliary switch above DC1.
  s.pin(-.325,-.011,.108,.022,.023,coal,'y','body',16)
  s.box(-.325,-.024,.108,.012,.017,.05,ink,.002)
 }
 const control=m2?.318:-.006
 s.box(control+.005,.002,.088,.058,.01,.084,rim,.002)
 for(const k of twice){
  const u=k>0?.11:.069
  s.pin(control,-.012,u,.014,.025,ink,'y')
  s.pin(control,-.025,u,.0095,.005,metal,'y')
  undersideLegend(s,(k>0)!==h1?'USB':'COM',control+.024,-.0035,u,.016)
 }
 if(m2)s.pin(.255,-.003,.009,.023,.012,metal,'y')
 s.box(0,.01,-.106,.71,.023,.126,metal,.004)
 for(let i=-34;i<=34;i++)s.box(i*.0096,-.002,-.106,.006,.003,.109,coal)
 s.box(.439,.004,.018,.077,.022,.261,metal,.005)
 // H1 has two AC entries and a smaller tracker supply opening. MG0's
 // five cable entries belong to its own termination plate.
 if(h1)s.pin(.439,-.009,.122,.0095,.021,metal,'y')
 for(const k of (m2?[0]:h1?[0,1]:[-2,-1,0,1,2]))s.pin(.439,-.012,.018+k*.052,k?.018:.021,.031,ink,'y')
 s.pin(.439,-.041,.018,.016,.034,boot,'y')
 s.anchor('ac',.439,-.058,.018)
}
// Huawei M5 fig. 2-4, MC0 figs. 2-5 and 2-6, M3 fig. 2-4. On M5 the
// switch is on the left wall. The wider units use an underside lever.
function commercialBottom(s,w,small){
 const ac=small?.134:.174,count=small?4:8
 const start=small?-.134:-.135,pitch=small?.030:.028
 const centre=start+pitch*(count-1)/2
 s.box(centre,.003,.029,count*pitch+.009,.012,.075,rim,.003)
 for(let j=0;j<count;j++){
  const x=start+j*pitch
  for(const z of [.050,.008]){
   sunSocket(s,x,z,z>.029)
   s.anchor('pv'+j,x,-.035,z)
   s.anchor('pv',x,-.035,z)
  }
  undersideLegend(s,'PV'+(j+1),x,-.0034,.029,.019)
 }
 const com=small?.066:-.181,dongle=small?-.174:-.181
 if(small){
  s.pin(-w/2+.011,.094,.047,.021,.022,coal,'x','body',16)
  s.box(-w/2+.003,.094,.047,.006,.010,.041,boot,.002)
 }else{
  s.pin(-.24,-.01,.045,.0215,.025,coal,'y')
  s.box(-.24,-.026,.045,.056,.017,.014,ink,.003)
  for(let j=0;j<3;j++)s.pin(.026+j*.018,-.003,.082,.006,.009,metal,'y')
 }
 s.pin(dongle,-.018,small?.029:.061,.014,.047,ink,'y')
 s.pin(dongle,-.042,small?.029:.061,.010,.003,metal,'y')
 s.box(com,-.012,.018,small?.025:.043,.027,small?.047:.033,coal,.003)
 s.box(com,-.026,.018,small?.013:.030,.003,small?.032:.015,boot)
 s.label('COM',com,-.028,.018,.020,.009,'#e1e4e6',Math.PI/2,0,{fit:true})
 const span=small?.086:.167,depth=small?.057:.097
 s.box(ac,-.021,.027,span,.055,depth,coal,.007)
 s.box(ac,-.047,.027,span-.005,.005,depth-.005,ink,.002)
 for(const n of twice)for(const p of twice)s.pin(ac+n*(span/2-.009),-.05,.027+p*(depth/2-.009),.003,.003,metal,'y','body',6)
 s.pin(ac,-.037,.027,.021,.039,ink,'y')
 s.pin(ac,-.052,.027,.016,.012,boot,'y')
 s.anchor('ac',ac,-.058,.027)
}
// SUN2000-5/6/8/10/12K-MAP0. Housing 490 x 460 x 130 mm including
// the mounting bracket. The lower plugs project below the main cover.
// https://solar.huawei.com/en/products/sun2000-5-12k-map0/specs/
function mapInverter(s,i){
 // Reserve the front lens and the heads on the mounting strap.
 const [w,h,d]=invBody(i),z=d/2-.0015
 s.offset(0,.058,0,()=>{
  s.box(0,h/2,-.009,w-.031,h-.012,d-.042,0x9ca0a3,.035)
  s.box(0,h/2,z-.033,w,h,.066,0xe9ebed,.033)
  s.plate(0,h/2,z+.0004,w-.019,h-.019,.034,0xf2f2f2,0,'body')
  s.plate(0,h/2,z+.0009,.145,.057,.028,0x303236)
  huaweiBadge(s,0,h/2-.002,z+.0015,1.55)
  for(const k of [-1,0,1])s.plate(k*.011,h/2-.022,z+.0015,.008,.0027,.001,0xffffff,0,'led')
  s.box(0,h/2,-z+.006,.099,.272,.012,metal,.003,'alloy')
  for(const k of twice){
   s.box(0,h/2+k*.134,-z+.005,.126,.020,.010,metal,.002,'alloy')
   for(const x of [-.039,.039])s.pin(x,h/2+k*.134,-z-.0004,.0042,.002,boot,'z','body',8)
  }
  s.offset(0,.034,-z+.003,()=>s.fins(.39,.385,.026,31,0x55595e))
  huaweiBottom(s,w,'map0')
 })
}
// ESA 5–30 kW user manual pp. 55–57 and Smart Cube 3PH Home §6.3.
// The loose controllers expose opposite sides. Their plug fields fit
// behind the front trim, with no row of terminals under the stack.
function sideHybrid(s,i,w,h,d){
 const esa=i.brand==='GoodWe',side=esa?1:-1,z=d/2
 const x=side*(w/2-.043),at=n=>x+side*n
 const strip=(y,u,width,height,c,r=.002,off=.001)=>s.plate(at(off),y,u,width,height,r,c,side,'body')
 const disc=(y,u,r,length,c,off=0,n=12)=>s.pin(at(off+length/2),y,u,r,length,c,'x','body',n)
 const legend=(text,y,u,width)=>s.label(text,at(.0024),y,u,width,.008,'#32383a',0,0,{yaw:side*Math.PI/2,fit:true})
 const port=(y,u,r)=>{
  disc(y,u,r,.006,coal)
  disc(y,u,r*.75,.003,boot,.006)
  disc(y,u,r*.52,.001,0x090c10,.009)
 }
 const fan=(y,u,r)=>{
  s.box(x-side*.013,y,u,.027,2*r+.010,2*r+.010,0x737b81,.003)
  strip(y,u,2*r+.008,2*r+.008,0x51585f,.004)
  disc(y,u,r,.003,ink,0,28)
  for(let k=0;k<7;k++){
   const point=(a,t)=>[at(.0033),y+t*r*Math.cos(a+k*.898),u+side*t*r*Math.sin(a+k*.898)]
   s.facet(point(0,.15),point(.29,.92),point(.88,.81),point(.55,.21),0x6a7074)
  }
  disc(y,u,r*.24,.004,0x43484d)
  for(let k=-4;k<=4;k++){
   const len=2*r*Math.sqrt(1-(k*.21)**2)
   s.box(at(.005),y+k*r*.21,u,.002,.0016,len,metal)
  }
  for(const n of twice)s.box(at(.006),y,u+n*r*.43,.002,r*1.89,.0018,metal)
 }
 const ac=(y,u,role)=>{
  strip(y,u,.064,.067,coal,.004)
  s.box(at(.008),y,u,.016,.056,.055,0x42484e,.003)
  for(const a of twice)for(const b of twice)disc(y+a*.014,u+b*.014,.007,.002,ink,.016)
  disc(y,u,.007,.002,ink,.016)
  s.anchor(role,at(.018),y,u)
 }
 // Rear cooling section and joint return under the wraparound face.
 s.box(-side*.019,h/2,.006,w-.048,h-.009,d-.036,0xc2c8ce,.009)
 s.offset(-side*.019,.009,-z,()=>s.fins(w-.081,h-.018,.016,35,0x6c7379))
 const face=z-.0007
 s.box(0,h/2,face-.015,w,h,.030,white,.014)
 for(let k=0;k<13;k++)
  s.box(-side*(w*.5-.003),h*.5,-z+.014+k*.017,.006,h-.036,.003,0x71777c)
 if(esa){
  // 15/20K use one fan. The drawing also covers 25/30K with three.
  for(const [r,u,c] of [[.066,.0001,0xc9cdcf],[.064,.0002,white],[.054,.0003,0x51555a],[.050,.0004,white]])
   s.pin(0,h*.5,face+u,r,.0001,c,'z','body',52)
  s.box(-.264,h*.93,-z+.0025,.107,.026,.005,white)
  s.label('GoodWe',-.264,h*.93,-z-.00006,.095,.019,'#494f54',0,0,{yaw:Math.PI,fit:true})
  s.box(-w/2+.033,.0032,.038,.045,.005,.083,coal,.002)
  s.box(-w/2+.033,.001,.038,.023,.002,.043,boot)
  fan(.175,-.082,.044)
  port(.296,.064,.017)
  port(.291,-.008,.029)
  port(.229,.078,.011)
  legend('STS',.211,.078,.023)
  ac(.057,.060,'backup')
  ac(.057,-.014,'ac')
  legend('BACK-UP',.097,.060,.045)
  legend('GRID',.097,-.014,.034)
 }else{
  s.label('Haier',-.232,.26,face+.0004,.095,.028,'#858d97',0,0,{fit:true})
  s.plate(.183,.167,face+.0003,.17,.026,.008,ink)
  for(const j of [-1,0,1])s.pin(.184+.013*j,.167,face+.0005,.0021,.0003,j?metal:0xffffff,'z',j?'body':'led')
  for(const y of [.233,.148])fan(y,-.087,.036)
  for(const y of [.219,.185])port(y,.08,.013)
  port(.254,.08,.009)
  port(.254,.027,.009)
  port(.233,-.016,.015)
  port(.182,-.016,.008)
  port(.054,-.070,.018)
  legend('COM',.026,-.070,.034)
  legend('4G',.254,-.016,.022)
  legend('ANT',.273,.027,.023)
  ac(.054,.002,'ac')
  legend('AC',.055,.052,.023)
 }
 const sy=esa?.217:.20,su=esa?.027:.029
 disc(sy,su,.020,.008,coal)
 s.box(at(.015),sy,su,.020,esa?.009:.043,esa?.043:.009,ink,.003)
 legend('DC SWITCH',sy+.029,su,.045)
 for(let k=0;k<i.mppt;k++)for(const p of twice){
  const y=(esa?.148:.127)+p*.018,u=esa?.078-k*.032:-.016+k*.032
  disc(y,u,.011,.007,coal,0,6)
  disc(y,u,.009,.023,boot,.007)
  disc(y,u,.008,.003,p>0?0x9b4838:metal,.030)
  disc(y,u,.007,.005,ink,.033)
  disc(y,u,.005,.0005,0x080a0c,.038)
  if(p>0){
   s.anchor('pv'+k,at(.0385),y,u)
   s.anchor('pv',at(.0385),y,u)
   legend('PV'+(k+1),y+.015,u,.022)
  }
 }
}
export function inverterModel(s,i){
 if(/^sun(5|6|8|10|12)map0$/.test(i.id))return mapInverter(s,{...i,brand:'Huawei'})
 if(/^hit(10|12|15|20)b?$/.test(i.id))return hitG3(s)
 if(/^hit(5|6|8|10|12|15|17|20)lg3s$/.test(i.id))return hitG3(s,true)
 const head={sf2400acinv:'sf2400ac',hyper2000inv:'hyper2000',sf800inv:'sf800',venusdinv:'venusd'}[i.id]
 if(head)return unit(s,head,i)
 if(i.kind==='micro')return micro(s,i)
 const brand=i.brand||'',huawei=brand==='Huawei'
 const one=i.id.startsWith('hione'),fro=brand==='Fronius'
 // The specified depth includes the rear fins and the front cover.
 const [w,h,envelope]=invBody(i),d=envelope-.024,z=d/2
 if(one)return hiOneHead(s,w,h,envelope)
 if(brand==='Haier'||brand==='GoodWe')return sideHybrid(s,i,w,h,envelope)
 s.offset(0,.058,0,()=>{
  if(huawei&&/(m5|mc0|m3|m2(?:spd1?2)?|mg0|h1)$/.test(i.id)){
   commercialHuawei(s,i.id,w,h,envelope,huaweiBadge,undersideFan)
   if(w>=1)return highPowerBottom(s,i.id)
   return commercialBottom(s,w,i.id.endsWith('m5'))
  }
  const front=z+.005
  const residential=huawei&&i.id.match(/(mb0|l1|m1|lb0|lc0)$/)
  const dark=brand==='Deye'||brand==='Solinteg'||brand==='SolaX'&&i.id.endsWith('p')
  const lid=huawei?.1:Math.min(d*.45,.09)
  s.box(0,h/2,-.024,w-(residential?.033:.01),h-.01,d-.048,dark?coal:0xc3c7cc,huawei?.054:.02)
  s.box(0,h*.5,front-lid/2,w,h,lid,white,huawei?.048:fro?.032:.019)
  if(huawei){
   const b=Math.min(.149,w*.263),y=h*.499
   s.plate(0,y,front+.001,b,.055,.028,0x26282a)
   huaweiBadge(s,0,y-.001,front+.002,1.37)
   if(residential)for(const k of [-1,0,1])s.box(k*.011,y-.017,front+.002,.008,.0025,.001,0xffffff,0,'led')
   else s.box(0,y-.014,front+.002,.028,.0025,.001,0xffffff,0,'led')
  }else if(fro){
   const gen=i.id.startsWith('gen')
   const y=gen?.206:.228,band=gen?.153:.228,span=gen?.786:.763
   s.plate(0,h*.536,front+.0004,w*.849,h*.84,.034,0xd4d7da,0,'body')
   if(gen){
    const r=w*.137,cy=h*.602
    s.pin(0,cy,front+.001,r,.002,ink,'z','body',44)
    for(let k=-9;k<=9;k++){
     const len=2*r*Math.sqrt(1-(k*.10)**2)
     s.box(0,cy+k*r*.1,front+.003,len,.0019,.001,0x495057)
     s.box(k*r*.1,cy,front+.0036,.0019,len,.001,0x394147)
    }
    const x=-w*.34,sy=h*.418
    s.pin(x,sy,front+.003,.028,.007,metal,'z','body',24)
    s.pin(x,sy,front+.008,.024,.007,boot,'z','body',24)
    s.box(x,sy,front+.016,.046,.009,.012,coal,.004)
   }else{
    s.box(0,h*.422,front+.001,w*.93,.006,.003,0x94999f)
    for(let k=-20;k<=20;k++)s.box(k*.018*w,h*.41,front+.0018,.004,.023,.003,0x969da4)
    for(const n of twice)s.pin(n*.378*w,h*.434,front+.003,.009,.008,coal)
    s.pin(0,h*.039,front+.002,.008,.004,metal)
   }
   for(const n of twice)s.pin(n*w*(gen?.332:.382),h*.039,front+.002,.008,.004,coal)
   s.plate(0,h*y,front+.001,w*span,h*band,.015,0x30363f)
   s.plate(0,h*(gen?y:.732),front+.002,.123,.032,.016,0xb7282b,0,'body')
   s.label('Fronius',0,h*(gen?y:.732),front+.003,.096,.018)
   s.label(gen?'GEN24':i.id.endsWith('plus')?'Verto Plus':'Verto',w*.284,h*(y-band*.318),front+.003,.067,.014)
   const latch=h*(y+band/2)
   s.box(0,latch,front+.002,.083,.01,.003,0xb4b6bb,.001)
   s.pin(0,latch,front+.004,.011,.005,coal)
   s.pin(0,latch,front+.0067,.004,.001,0xffffff,'z','led')
  }else{
   inverterFace(s,i,w,h,front)
  }
  s.offset(0,h*.063,-z-.019,()=>s.fins(w*.826,h*.874,.022,30,coal))
  if(residential)return huaweiBottom(s,w,residential[1],i.id)
  const n=inputPairs[i.id]??Math.max(Math.min(i.mppt||2,6),1)
  wallBottom(s,i,w,h,d,n,undersideFan)
 })
}
