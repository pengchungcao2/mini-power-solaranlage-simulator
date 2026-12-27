// Case enclosures in metres [width, height, depth]. Handles, antennae, grips,
// sockets and feet can project beyond the casing. Illustrations are never a
// drilling or wiring template. Use the product manual for actual clearances.
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'
import {hmsBody} from './hms-body.js'
import {nepBody} from './nep-bdm600x.js'
import {streamCase,streamExpansion,streamBody} from './stream5000.js'
import {solarbankTerminals,ultraTerminals,sideTerminals,sideOffset} from './storage-terminals.js'
import {storageCases,advancedStorage,advancedMicros,abClassic,pvController} from './lab-advanced-models.js'

const white=0xe7e9ea, coal=0x32353a, green=0x249d8d
// Solarbank 3 / 4 installation drawings give B x T x H, not B x H x T.
// In particular AE103 is 355 mm high. The German sales sheet reverses H/T.
// SolarFlow, HiBattery and HMS are ordered W x H x D in their spec tables.
// Values for less common reference casings are approximate family envelopes.
const cases={
 ...storageCases,
 sb1:[.42,.24,.232],sb2pro:[.46,.254,.249],sb2plus:[.46,.254,.249],sb2ac:[.46,.254,.249],
 sb3pro:[.46,.279,.254],sb4pro:[.46,.355,.305],sbmax:[.67,.356,.350],sbmaxac:[.67,.356,.325],
 bp1600:[.46,.18,.233],bp2700:[.46,.2175,.233],bp5000:[.46,.3325,.254],bp7000:[.67,.275,.285],
 sf2400acplus:[.326,.294,.251],sf2400pro:[.326,.294,.251],sf2400ac:[.410,.088,.3036],
 sf800plus:[.357,.242,.236],sf1600acplus:[.357,.269,.2363],sf800pro:[.3386,.358,.226],sf800pro2:[.355,.276,.2363],
 sf3000mixacplus:[.462,.82,.234],sf4000mixacplus:[.462,.82,.234],sf4000mixpro:[.462,.82,.234],
 ab1000:[.35,.1865,.2],ab2000:[.35,.298,.2],ab2000x:[.348,.292,.224],ab2000s:[.35,.298,.2],ab2000l:[.35,.214,.266],
 // AB housings exclude the projecting handles, added by expansion().
 ab3000x:[.410,.194,.32],ab3000l:[.326,.283,.257],sf800:[.274,.057,.231],hyper2000:[.35,.08,.2],aio2400:[.427,.657,.15],
 hb4020x:[.52,.384,.199],hb4020ac:[.52,.384,.199],hb4020s:[.52,.275,.199],hb1920ac:[.46,.203,.24],
 stream5000:streamCase,streamac5000:[.295,.489,.287],stream5000ext:streamExpansion,
 streamultra:[.255,.458,.284],streamultrax:[.420,.46,.294],streamacpro:[.254,.458,.255],
 sxt500:[.536,.307,.379],sxt500pro:[.536,.307,.379],sxtb500:[.536,.242,.314],
 venusd:[.48,.145,.385],venusdext:[.48,.202,.32],venusa:[.43,.225,.33],venusaext:[.43,.152,.33],
 jupitercplus:[.48,.23,.32],jupitercplusext:[.48,.165,.32],venusc:[.45,.55,.2],venuse2:[.56,.69,.20],venuse3:[.48,.57,.17],
 jupiterc:[.265,.417,.228],jupitere:[.365,.538,.268],msa2:[.455,.457,.22],b2500d:[.35,.46,.17],aura5000:[.45,.53,.198],
 hbp80:[.767,.27,.26],hbp50:[.767,.27,.26],lb16dg3:[.41,.886,.236],lb15dg3:[.41,.886,.236],lb6dg3:[.41,.519,.236],
 hione8bg3:[.62,.36,.255],axe50l:[.65,.14,.35],apx50pb1:[.69,.294,.185],hv11550v2:[.474,.647,.193],tbat58v2:[.474,.708,.193],
 bosg25pro:[.44,.15,.57],bosg51pro:[.44,.133,.585],ths102:[.55,.14,.34],tbhs51:[.55,.23,.34],
 us2000c:[.442,.089,.41],us3000c:[.442,.089,.42],us5000c:[.442,.161,.42],seg51prob:[.44,.133,.54],
 sbr096:[.625,.545,.33],sef5proc:[.404,.547,.141],luxe48100lg04:[.44,.665,.175],
 // Felicitysolar EU catalogue 2026, PDF pp. 16–19 and model user guides,
 // Appendix I. Upright product W/H/D, not carton size or table order.
 fla48206wg1eu:[.450,.787,.249],flb48230wg1h:[.450,.683,.258],flb48100wg1h:[.450,.650,.174],
 fla48230eu:[.450,.783,.274],fla48280tg2eu:[.435,.880,.247],fla48460tg2eu:[.570,.980,.250],
 flb48314tg1h:[.450,.895,.235],fla48280eu:[.480,1.100,.300],flb48314tg1:[.450,.895,.235]
}
const series=key=>cases[key]||(/^pvhub/.test(key)?[.36,.074,.246]:/^luna\d{3}/.test(key)?[1.15,2.1,1.8]:
 /^luna/.test(key)?(key.endsWith("1")?[.59,.36,.255]:[.67,.36,.15]):/^apx/.test(key)?[.69,.294,.185]:/^fl[a-b]/.test(key)?[.58,.88,.25]:[.5,.4,.21])
const extensionNames={bp2700:'BP2700',bp5000:'BP5000',bp7000:'BP7000',bp1600:'BP1600',hb4020s:'HB-4020-S',
 stream5000ext:'STREAM 5000',ab3000l:'AB3000L',ab3000x:'AB3000X',ab2000l:'AB2000L',ab2000x:'AB2000X'}
const withHandles=key=>key==='ab3000x'?.4775:key==='ab3000l'?.394:key==='ab2000l'?.392:series(key)[0]
export function batteryWidth(key,packs=[]){return Math.max(withHandles(key),...packs.map(withHandles))}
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
 if(four){
  s.pin(-x-.004,h*.118,z+.012,.010,.005,boot,'x')
  s.pin(-x-.007,h*.118,z+.012,.008,.002,0x52585c,'x')
  s.box(x+.004,h*.847,z,.010,.038,.038,ink,.004)
  socket(s,x,acY,z,1,'ac',.013,.014)
  socket(s,x,h*.661,z,1,null,.012)
  lid(s,x,h*.478,z,1)
  s.pin(x+.002,h*.223,z,.026,.008,metal,'x')
  s.pin(x+.006,h*.223,z,.022,.001,coal,'x','body',20)
  for(let i=-3;i<=3;i++)s.box(x+.007,h*.223+i*.005,z,.0015,.002,.037-i*i*.0016,metal)
 }else{
  socket(s,x,acY,z,1,'ac',.013,.014)
  lid(s,x,h*.385,z,1)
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
}

// Sloping metal facets on the long Solarbank, and the shorter, upper glass
// bezel on E5000 Pro. Labels and the display follow the sloping surfaces.
function anker(s,key,w,h,d){
 const four=key==='sb4pro',max=key.startsWith('sbmax'),z=d/2
 const pro=four||key==='sb3pro'
 const slope=four?.019:.015,lip=z-slope,t=h*(four?.764:.53),a=four?.73:.724
 const tint=four?0x58595e:max?0x55585a:0x505054
 const base=four?[0x57595f,0x69696b,0xbdb9b5,0x88878b]:pro?[0x525253,0x484749,0x646263,0x777577]:[0x393a3b,0x333438,0x515257,0x666568]
 const top=four?[0x090d12,0x10151a,0x595c5e,0x15191c]:pro?[0x9a9798,0x908e90,0xd2d0cb,0xe3e1df]:[0x858489,0x848386,0xa0a1a1,0xc0c0bf]
 s.box(0,h/2,.014-slope/2,w,h,d-.028-slope,tint,.004)
 cooler(s,w,h,d)
 s.bevel(w,h,lip-.0004,slope,a,t,t+h*.082,[base,top,pro?[0x616163,0x76767a,0x97989a,0xb3b4b5]:0x6e7073],four)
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
 const textTilt=four||first?angle:-Math.atan2(slope,h-t-h*.082)
 const front=y=>four||first?face(y):lip+(h-y)*slope/(h-t-h*.082)+.0005
 if(pro)solarbankPanel(s,w,h,z,t,slope,four)
 else{
  const y=t+h*.041
  s.box(0,y,z,w*.67,h*.064,.0018,boot,0,'glass')
  if(max)s.display(0,y+.004,z+.002,.065,.025)
  s.box(0,y-(max?.007:0),z+.0017,w*.438,.0024,.0008,0xf6ffff,0,'led')
  for(const dir of twice)s.pin(dir*w*.33,y,z+.0013,.003,.0018,0xbee9ff,'z','led')
 }
 const f=four?.146:.174
 s.label('ANKER',0,brand,front(brand),w*(pro?.185:f*2),w*(pro?.064:.055),'#fff',textTilt,0,{fit:pro})
 s.label('S O L I X',0,brand-w*.041,front(brand-w*.041),w*(pro?.183:f*1.6),w*.04,'#fff',textTilt,0,{fit:pro})
 const name=four?'SOLARBANK 4':max?(key.endsWith('ac')?'SOLARBANK MAX AC':'SOLARBANK MAX'):'SOLARBANK '+key[2]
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
  side(s,w,h,d,key==='sbmaxac'?0:2)
 }
}

// Wall-mounted controller above the battery. The loop is a drawing aid,
// independent of the site's conductor length or electrical topology.
function hub(s,key,w,h,d){
 const z=d/2,compact=key==='sf800'
 const y=h*.5
 s.box(0,y,0,w,h,d,compact?rim:0x454950,.016)
 s.box(0,y,z-.006,w-.012,h*(compact?.726:.94),.018,compact?0x686b72:0x494c53,.009)
 for(let j=0;j<(compact?11:3);j++)
  s.box(0,y+h*(compact?(j-5)*.056:(j-1)*.208),z+.0035,w*.946,.002,.001,compact?0x53575b:0x31343a)
 if(compact){
  for(const n of twice)s.box(n*w*.301,h+.011,0,.026,.041,.013,rim,.002)
  s.box(0,h+.029,0,w*.684,.011,.014,rim,.003)
  for(const n of twice)for(const j of twice){
   const x=w*(n*.224+j*.067)
   s.pin(x,-.018,.005,.003,.035,boot,'y')
   s.pin(x,-.039,.005,.007,.022,ink,'y')
   s.anchor('pv',x,-.049,.005)
  }
  s.jack(w*.50,h*.624,0,1,.009,'ac')
 }else{
  s.label('ZENDURE',0,h*.497,z+.0045,w*.30,.024)
  for(let j=0;j<4;j++)s.jack(-w*.50,h*(.18+j*.214),0,-1,.006,'pv')
  for(const n of twice)s.jack(w*.50,h*(.716+n*.081),0,1,.006)
 }
 s.box(0,h*(compact?.072:.244),z+.004,.031,.003,.001,0xffffff,0,'led')
}

function zendure(s,key,w,h,d){
 const tall=key.includes('mix'),pro=key.endsWith('pro')||key.endsWith('pro2')
 const flow24=key==='sf2400acplus'||key==='sf2400pro'
 const mix4=key==='sf4000mixacplus'||key==='sf4000mixpro'
 const z=d/2,x=w/2,head=key==='hyper2000'||key==='sf800'||key.startsWith('pvhub')||key==='sf2400ac'
 const compact=key.startsWith("sf800")||key==="sf1600acplus"
 const band=tall?.105:head?h:compact?.081:h*.241
 const colour=tall?0x9ea6ad:0xaaafb6,baseH=h-band
 if(!head){
  s.box(0,baseH*.5,.014,w,baseH-.001,d-.028,colour,.006)
  s.box(0,baseH,.015,w-.004,.003,d-.034,ink)
 }
 s.box(0,h-band*.5,.014,w,band-.001,d-.028,0xb7bac0,.007)
 cooler(s,w,h,d)
 if(key!=='sf2400ac'&&key!=='sf800pro2')s.grip(w,h,d,mix4?h*.493:h-band*.47,ink,flow24?d*.107:d*.041)
 const cy=h-band*.46
 if(compact&&!head){
  for(const n of twice)s.box(n*(x+.009),baseH-.023,.006,.02,.014,d*.29,green,.002)
  s.box(0,baseH*.5,z+.0002,w-.02,.0015,.0006,0x697280)
 }
 const hyper=key==='hyper2000'
 if(hyper){
  s.plate(0,h-.008,z+.0005,w-.019,.004,.0015,coal)
  s.plate(0,.009,z+.0008,w*.64,.017,.008,coal)
  s.plate(0,.006,z+.0012,w*.596,.009,.004,0xffffff,0,'led')
 }else{
  s.plate(0,cy,z+.0005,w*.288,band*.416,band*.21,0x78797e,0,'body')
  s.plate(0,cy,z+.0009,w*.28,band*.398,band*.21,boot)
  for(let j=-2;j<=2;j++)s.box(j*.004,cy,z+.0013,.0027,.008,.00045,0xffffff,0,'led')
 }
 for(const n of twice){
  if(!hyper)s.pin(n*w*.091,cy,z+.0012,.0019,.00045,0xf8ffff,'z','led')
  for(let j=0;j<4;j++)s.box(n*(w*.464-.004*j),h+.0003,.012,.0009,.0006,d*.763,0x7d7e81)
 }
 s.pin(x*.655,cy,z,.010,.005,metal)
 s.pin(x*.655,cy,z+.0032,.007,.002,0xd1d2d3)
 if(key!=='sf2400ac'&&key!=='sf800pro2')s.pin(-w*.351,h+.006,-d*.308,.0047,.026,ink,'y')
 s.label('ZENDURE',-w*.313,cy,z+.0007,w*.232,hyper?.015:.021,hyper?'#edeff1':'#4e545e')
 if(!head)s.label(key.replace(/^sf/,'SolarFlow ').replace('acplus',' AC+').replace('mix',' Mix').replace('pro2',' Pro 2').replace('pro',' Pro').replace('plus',' Plus').toUpperCase(),
   0,h*.108,z+.0007,w*.50,.016,'#f1f3f5')
 if(tall){
  for(const n of twice)for(const j of twice)s.pin(n*w*.355,-.018,j*d*.34,.025,.02,ink,'x')
  if(mix4){
   // Left battery and DC bay. Right grid, PV-in AC and covered outlet.
   for(const n of twice){
    s.box(n*x,h*.733,.023,.004,h*.349,.107,0x55595d,.002)
    for(let i=0;i<5;i++)s.box(n*x,h*.733,-.043-i*.009,.005,h*.324,.004,coal)
   }
   if(pro){
    for(const a of twice)for(const b of twice)
     socket(s,-x,h*.731+a*.032,.035+b*.012,-1,'pv',.008)
    socket(s,-x,h*.858,.035,-1,null,.015)
   }
   socket(s,-x,h*(pro?.602:.65),-.003,-1,null,.016)
   socket(s,-x,h*(pro?.602:.792),.040,-1,null,.015)
   for(const a of twice)socket(s,x,.789*h,.015+a*.024,1,null)
   socket(s,x,h*.696,.041,1,'ac',.014,.016)
   socket(s,x,h*.696,-.004,1,null,.014,.016)
   lid(s,x,h*.602,.017,1)
   return
  }
  for(let j=0;j<3;j++)s.jack(x,h*(.57+j*.091),-.016,1,.014,j===1?'ac':null)
 }
 if(flow24||key==='sf800pro2'){
  const {ac,pv}=pro?sideTerminals(key,w,h+.010,d):{ac:[-x-.018,h*.652+.010,-d*.286]}
  socket(s,-x,ac[1]-.010,ac[2],-1,'ac',.013,-x-ac[0])
  if(compact){
   // SolarFlow 800 Pro 2, Fig. 6.2. Two paired banks flank the
   // communication sockets on the right, with both AC ports on the left.
   lid(s,-x,ac[1]-.010,.061,-1)
   s.box(x+.001,h-.044,.001,.005,.051,.041,coal,.004)
   socket(s,x,h-.044,.012,1,null,.007)
  }else{
   lid(s,-x,h*.465,-d*.286,-1)
   socket(s,-x,h*.244,-d*.286,-1,null,.010)
   socket(s,x,h*.335,-d*.286,1,null,.009)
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
  socket(s,-x,h*.48,.049,-1,'ac',.015,.038)
  lid(s,-x,h*.48,-.043,-1)
  return
 }
 const hasPV=pro||compact&&key!=='sf1600acplus'||key==='sf800'||key==='hyper2000'||key.startsWith('pvhub')
 side(s,w,h,d,key==='sf800pro'?4:hasPV?2:0)
}
function hoymiles(s,key,w,h,d){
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
  s.grip(w,h,d,h*.786)
  side(s,w,h,d)
  s.offset(0,h*.06,-d/2-.011,()=>s.fins(w*.86,h*.88,.013,24,coal))
  return
 }
 const x=w/2
 for(const n of twice){
  for(let i=0;i<13;i++)s.box(n*x,h*.342,d*(.378-i*.062),.006,h*.631,.004,coal)
  s.box(n*x,h*.805,0,.006,.064,d*.866,0x44494f)
 }
 if(!ac)for(let i=0;i<4;i++)for(const n of twice)
  socket(s,-x,h*.805+n*.011,(i-1.5)*.034+n*.004,-1,'pv',.0085)
 lid(s,x,h*.804,.057,1)
 socket(s,x,h*.804,.006,1,'ac',.013,.015)
 for(let i=0;i<2;i++)socket(s,x,h*.804,-.028-i*.031,1,null,.010)
 s.pin(x+.003,h*.623,0,.016,.005,metal,'x')
}
function eco(s,key,w,h,d){
 if(key==='stream5000'||key==='stream5000ext')return streamBody(s,key==='stream5000ext')
 const is5=key.includes('5000'),ext=key==='stream5000ext',wide=key==='streamultrax',z=d/2,x=w/2
 const recess=is5&&!ext?.023:.007
 s.box(0,h*.5,-.002,w,h,d-2*recess,0x272b30,.017)
 if(is5)s.box(0,h*.5,.008-recess/2,w-.015,h-.012,d-.020-recess,0x3e4146,.017)
 if(is5){
  const front=ext?h:h*.856
  s.box(0,front/2,z-.017,w-.008,front,.037,0x92969a,.004)
  s.facet([-x+.008,.005,z+.002],[x-.008,.005,z+.002],[x-.008,front-.004,z+.002],[-x+.008,front-.004,z+.002],
   [0x8c8d90,0x888a8d,0xb5b7ba,0xbfc0c3])
  if(!ext){
   const tilt=.019
   s.facet([-x+.006,front,z+.002],[x-.006,front,z+.002],[x-.006,h,z-tilt],[-x+.006,h,z-tilt],[0x3e4146,0x31343a,0x616469,0x717379],'glass')
   for(const n of twice){
    const l=n*(x-.006)
    const a=[l,front,z+.002],b=[l,h,z-tilt],c=[l,h-.003,z-.042],e=[l,front,z-.042]
    s.facet(...(n===1?[a,b,c,e]:[e,c,b,a]),coal)
   }
   const pitch=-Math.atan2(tilt+.002,h-front)
   s.label('ECOFLOW',-w*.28,h*.928,z-.0075,.092,.017,'#f7f8f8',pitch)
   s.display(w*.223,h*.928,z-.0075,.057,.027,pitch)
   s.pin(w*.364,h*.928,z-.007,.006,.003,0xffffff,'z','led')
  }
 }else{
  s.box(0,h/2,z-.006,w-.011,h-.018,.022,0x16191b,.01)
  s.box(-.008,h/2,z+.002,w-.033,h-.025,.022,0x6a6d70,.011)
  s.facet([-x+.016,.023,z+.01325],[x-.032,.023,z+.01325],[x-.032,h-.022,z+.01325],[-x+.016,h-.022,z+.01325],
   [0x56595d,0x85878a,0xcacccd,0x797c81])
  s.label('ECOFLOW',-x+.026,h*.796,z+.0138,.09,.014,'#34393e',0,-Math.PI/2)
  s.box(x-.016,h*.788,z+.006,.006,.031,.003,wide?0xbd5d33:0xc2a575)
  s.box(x-.016,h*.346,z+.006,.0025,h*.448,.002,0xffffff,0,'led')
 }
 s.grip(w,h,d,is5?h*.937:h*.867,ink,.092*d)
 s.box(0,h*.5,-z+.017,w*.967,h*.99,.03,ink)
 if(ext)return
 // Viewed from behind the grid socket is on the left on the 5000,
 // on the right on the Ultra. PV leads rise from the bottom edge.
 const supportsPV=!key.includes('ac'),grid=wide?0:(is5?.342:-.334)*w,y=h*.923
 const centre=wide?.2*w:0
 const low=h*(supportsPV?.335:.047)
 s.offset(0,low,-z,()=>s.fins(w*.93,h*.838-low,.012,19,coal))
 s.pin(grid,y,-z,.018,.016,coal,'z')
 s.pin(grid,y,-z-.009,.014,.005,boot,'z')
 s.anchor('ac',grid,y,-z-.012)
 if(is5){
  s.box(x-.005,h*.727,-z+.026,.015,.066,.048,ink,.004)
 }else{
  for(const n of twice)s.pin(centre+n*.031,y,-z,.027,.014,coal,'z')
  s.pin(2*centre-grid,y,-z,.017,.016,boot,'z')
 }
 if(key==='streamultra'){
  const {parallel,pv}=ultraTerminals(w,h+.010,d)
  s.anchor('parallel',parallel[0],parallel[1]-.010,parallel[2])
  pv.forEach(([u,v,z],i)=>s.anchor('pv'+i,u,v-.010,z))
 }
 if(supportsPV)for(let k=0;k<8;k++){
  const u=wide?centre+(.108-k*.031):w*((is5?.396:.45)-k*(is5?.089:.128))
  s.pin(u,h*.12,-z-.004,.003,h*.153,boot,'y','body',6)
  s.pin(u,h*.221,-z-.006,.008,.062,coal,'y','body',8)
  s.pin(u,h*.249,-z-.006,.009,.009,ink,'y','body',8)
  s.anchor('pv',u,h*.253,-z-.006)
 }
}

function expansion(s,key,w,h,d){
 if(key==='ab1000'||key==='ab2000'||key==='ab2000s')return abClassic(s,key,w,h,d)
 if(key==='stream5000ext')return eco(s,key,w,h-.002,d)
 const bp=key.startsWith('bp'),ab=key.startsWith('ab'),hb=key==='hb4020s'
 const c=bp?0x6c7076:ab?0x9da2ac:hb?0x9daab1:0xe1e3e5
 if(key==='hione8bg3'||key.startsWith('venus')||key==='jupitercplusext'||key==='sxtb500'||key==='axe50l'){
  cabinet(s,key,{module:true},w,h-.001,d)
  return
 }
 if(hb){
  // Keep the black shell behind the silver fascia, even at long range.
  s.box(0,h*.5,-.01,w,h-.002,d-.02,ink,.006)
  s.box(0,h*.5,d/2-.011,w-.001,h-.002,.022,c,.004)
  s.box(0,h-.004,d/2,w-.012,.006,.001,coal)
  for(const n of twice)for(let j=0;j<13;j++)
   s.box(n*w*.5,h*.489,d*(.378-j*.062),.006,h*.897,.004,coal)
  s.label('Hoymiles',-w*.41,h*.081,d/2+.001,.096,.014,'#434a52')
  return
 }
 s.box(0,h*.5,0,w,h-.001,d,c,.008)
 s.box(0,h-.004,0,w-.003,.006,d+.001,bp||ab||hb?coal:metal,.001)
 if(ab){
  for(const n of twice){
   const modern=/[xl]$/.test(key)
   const span=(withHandles(key)-w)/2||.024
   s.box(n*(w+span)/2,h-.025,0,span,.015,d*.55,modern?green:ink,.003)
   s.box(n*(w*.5+span-.001),h-.025,0,.002,.006,d*.37,boot)
  }
  if(key!=='ab3000l'){
   s.label('ZENDURE',0,h*.514,d/2+.001,w*.376,.028,'#fff')
   for(const y of [.264,.727])s.box(0,h*y,d/2,w-.012,.0015,.001,metal)
  }
 }else if(bp)s.grip(w,h,d,h*.78)
 if(bp||ab)s.label(extensionNames[key]||key.toUpperCase(),0,h*.105,d/2+.001,w*.224,.014)
}


// Battery rack with removable modules and a separate control unit.
function rack(s,key,w,h,d){
 const dark=key.startsWith('us'),colour=dark?0x2d2e31:0xe9eaeb
 s.box(0,h/2,0,w,h-.004,d,colour,.004)
 for(const sign of twice){
  const x=sign*(w/2-.012)
  s.box(x,h/2,d/2+.011,.014,h*.73,.016,dark?boot:metal,.003)
  s.pin(x,h*.87,d/2+.02,.003,.003,rim)
  const tx=(sign+1)*w*.045-w*.293
  s.pin(tx,h/2,d/2,.017,.007,sign<0?boot:0xe48839)
  s.pin(tx,h/2,d/2+.004,.008,.003,boot)
  s.box(w*.318,h*(.50+.225*sign),d/2,.024,.014,.005,ink)
 }
 s.label(dark?'PYLONTECH':'Deye',0,h*.45,d/2+.0008,w*.242,.024,dark?'#fff':'#3e5b7c')
 s.pin(.077,h*.55,d/2+.002,.003,.003,0xffffff,'z','led')
 s.anchor('pv',-w*.293,h/2,d/2+.006)
}

// Distinct single-colour, vented and two-tone appliance families.
// Unknown models keep a simple neutral case with the catalogue name.
// SunEnergyXT 500 / B500. The head's extra 65 mm are the rear heat
// sink and two side connection bays. The front skins line up on a stack.
function xtCabinet(s,key,w,h,d){
 const pack=key==='sxtb500',x=w/2,z=d/2,depth=series('sxtb500')[2],mid=(d-depth)/2
 s.box(0,h/2,mid-.004,w,h,depth-.008,white,.004)
 s.box(0,h/2,z-.005,w-.002,h-.002,.010,pack?0xf0f0ef:0x303033,.002,'glass')
 s.grip(w,h,depth,h*.786,ink,mid)
 for(let i=-1.5;i<2;i++){
  s.box(i*.034,h*.695,z+.0009,.03,.002,.001,0x9bcfff,0,'led')
  s.pin(i*.034,h*.63,z+.001,.002,.0015,pack?metal:0x80b9e8)
 }
 s.label('SunEnergyXT',0,h*.155,z+.001,.118,.023,pack?'#51555a':'#eee')
 if(!pack)s.label(key==='sxt500pro'?'500 PRO':'500',0,h*.079,z+.001,.057,.012,'#f1bd54',0,0,{fit:true})
 if(pack)return
 const {ac,pv}=sideTerminals(key,w,h+.010,d),[dy,dz]=sideOffset(key)
 const rear=d-depth
 s.box(0,h*.5,-z+rear-.005,w-.007,h-.007,.014,0xbcc0c5,.003)
 s.offset(0,.005,-z,()=>s.fins(w-.118,h-.010,rear-.008,36,0xc0c3c6))
 for(const sign of twice){
  s.box(sign*(x-.027),h*.5,ac[2],.054,h-.011,rear-.002,0xb3b4b8,.005)
  for(const yy of [.026,h-.025])s.pin(sign*(x+.0007),yy,-z+rear+.009,.0024,.0016,metal,'x')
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
 s.anchor('ac',ac[0],y,t)
}
function cabinet(s,key,spec,w,h,d){
 if(key.startsWith('sxt'))return xtCabinet(s,key,w,h,d)
 // The Felicity depth includes the indicator lens at 3.75 mm proud.
 const felicity=key.startsWith('fla48')||key.startsWith('flb48')
 const z=d/2-(felicity?.00375:0),brand=spec.brand||key.toUpperCase()
 const tall=key.startsWith('luna')&&h>1
 const marstek=/^venus|^jupiter/.test(key)
 const dark=marstek||key==='hione8bg3',growing=key==='aura5000'
 const wall=/^hbp|^lb\d|^axe|^luna/.test(key)
 const grill=key==='aio2400'||key==='b2500d',isAio=key==='aio2400'
 const grey=growing||grill||key==='msa2'||marstek
 const colour=grey?0xa2a6ac:dark?0x303133:0xe9eaed
 const tint=dark?key==='jupitercplus'?0x56575b:0x202126:colour
 const handle=marstek||key==='msa2'||key==='axe50l'
 const radius=key==='b2500d'?.027:.013
 s.box(0,h/2,-.005,w,h,d-.010,grey?0x6a6d72:dark?0x343539:0xd9dce0,radius)
 s.box(0,h/2,z-.009,w-.002,h-.002,.018,tint,radius)
 if(handle)s.grip(w,h,d,h*.80)
 if(tall){
  s.box(-w*.124,h*.383,z+.012,w*.55,h*.463,.012,ink)
  for(let i=0;i<36;i++)s.box(-w*.124,h*(.169+i*.0123),z+.019,w*.548,.009,.006,metal)
  s.box(w*.41,h*.55,z+.016,.025,h*.142,.035,ink,.005)
  s.box(0,h*.93,z+.012,w*.64,.034,.008,0xffffff,0,'led')
 }else if(grill){
  const upper=h*(isAio?.84:.968),pitch=w*.917/30
  s.box(0,upper*.51,z,w*.94,upper*.966,.008,coal,.007)
  for(let i=0;i<30;i++)s.box((i-14.5)*pitch,upper*.51,z+.004,pitch*.68,upper*.955,.01,isAio?rim:0x48494a)
  if(isAio){
   s.label('ZENDURE',-w*.25,h*.921,z+.0008,w*.41,.032)
   for(const j of twice)s.pin(w*(.342+j*.041),h*.921,z+.001,.009,.003,0x646e75)
   s.box(0,upper-.013,z+.010,w*.89,.009,.001,0xffffff,0,'led')
  }else{
   s.box(0,h*.61,z+.011,.005,h*.314,.004,0xffffff,0,'led')
   s.label('MARSTEK',0,h*.223,z+.011,w*.45,.022)
  }
 }else if(key==='hione8bg3'||key.startsWith('hbp')){
  for(const n of twice)for(let i=0;i<12;i++)
   s.box(n*w*.5,h*.50,(i-5.5)*d*.074,.009,h*.96,.005,wall?0xcbcdd1:0x292a2c)
 }else if(wall){
  if(key.startsWith('lb')){
   s.pin(0,h*.863,z+.001,.019,.002,0xbabdc0,'z','body',28)
   s.pin(0,h*.863,z+.002,.017,.002,white,'z','body',28)
   s.label('H',0,h*.863,z+.004,.061,.03,'#a1a5ab')
  }else if(key==='axe50l')s.label('Growatt',-w*.396,h*.804,z+.0008,w*.115,.013,'#7a7a7a')
 }else if(growing){
  s.plate(0,h*.874,z+.001,w*.885,h*.106,.018,coal)
  s.label('Growatt',0,h*.874,z+.002,.156,.024)
  s.box(0,h*.839,z+.002,.101,.003,.001,0xffffff,0,'led')
 }else if(key==='jupitercplusext'){
  s.label('MARSTEK',0,h*.178,z+.001,w*.205,.016)
 }else if(key==='msa2'||key.startsWith('jupiter')){
  const greyDisplay=key==='msa2',y=h*(greyDisplay?.67:.57),x=key==='jupitere'?-w*.34:0
  s.plate(x,y,z+.001,w*.145,h*.35,.006,coal)
  s.display(x,y,z+.0019,w*.113,.022)
  s.box(x,y-h*.11,z+.002,w*.073,.002,.001,0xffffff,0,'led')
  s.label(brand,0,h*.112,z+.001,w*.277,.017)
 }else if(felicity||key==='sef5proc'||key==='luxe48100lg04'){
  // Catalogue photos 66–75 and 79. Recesses and trim are illustrative.
  const deye=key==='sef5proc',corner=key.startsWith('flb'),plain=key==='fla48280eu'||key==='luxe48100lg04'
  if(corner){
   s.facet([w*.258,h*.995,z+.0004],[w*.491,h*.875,z+.0004],[w*.491,h*.995,z+.0004],[w*.258,h*.995,z+.0004],0xa0a5aa)
   s.plate(-w*.383,h*.842,z+.0008,w*.041,h*.153,.011,coal)
   s.box(-w*.383,h*.846,z+.003,w*.009,h*.077,.0015,0xffffff,0,'led')
   const face=key==='flb48100wg1h'?1:-1
   s.plate(face*(w/2+.0001),h*.84,0,d*.52,.110,.008,coal,face,'body')
   s.plate(face*(w/2+.0001),h*.633,0,d*.46,.038,.006,0x64686b,face,'body')
  }else if(plain){
   s.plate(0,h*.895,z+.0008,w*.77,.004,.001,0xbec1c4,0,'body')
   s.box(w*.36,h*.897,z+.003,w*.041,.003,.0015,0xffffff,0,'led')
  }else{
   const y=h*(deye?.708:.771),r=w*(deye?.132:.152)
   s.pin(0,y,z+.001,r,.002,0x1a1b1f,'z','glass',48)
   if(key==='fla48460tg2eu'){
    s.facet([-r*.945,y-r*.31,z+.0019],[0,y-r*1.94,z+.0019],[r*.945,y-r*.31,z+.0019],[0,y,z+.0019],0x1a1b1f)
    s.pin(0,y-r*1.58,z+.001,.026,.002,0x1a1b1f,'z','glass',28)
   }
   s.label(deye?'Deye':'Felicity',0,y+r*.48,z+.0026,r*.92,r*.29,'#c7c9c9')
   s.plate(0,y-r*.075,z+.0025,r*.661,r*.465,.006,0x43575b)
   s.box(0,y-r*.073,z+.003,w*.057,.005,.0015,0xffffff,0,'led')
  }
  if(felicity&&!corner){
   const twin=key==='fla48460tg2eu'||key==='fla48280eu'
   for(const y of twin?[.261,.704]:[.613])
    s.plate(-w/2-.0001,y*h,0,twin?.036:.096,twin?.107:.035,.006,0x686b70,-1,'body')
  }
  if(!deye)s.label('Felicity',w*(corner?.217:-.306),h*(corner?.919:.937),z+.001,w*.207,h*.034,'#b06933')
 }else if(key.startsWith('venus')&&key.endsWith('ext')){
  s.label('MARSTEK',0,h*.178,z+.001,w*.205,.016)
 }else if(marstek){
  const y=h*(key==='venusa'?.85:key==='venusd'?.70:.86)
  s.box(0,y,z+.001,w*.192,.002,.001,0xffffff,0,'led')
  for(const n of twice)for(let i=0;i<3;i++)
   s.pin(n*w*(.119+i*.028),y,z+.001,.002,.002,0xe9e9ea)
  if(key!=='venusd')s.box(0,y-h*.109,z+.001,w*.99,.0018,.001,metal)
  s.label('MARSTEK',0,h*(key==='venusa'?.231:.096),z+.001,w*.205,.016)
 }else{
  s.plate(0,h*.756,z+.001,w*.2,Math.min(.045,h*.20),.005,ink)
  s.box(0,h*.756,z+.003,w*.099,.003,.0015,0xffffff,0,'led')
  s.label(brand,0,h*.297,z+.001,w*.38,.027,'#6d7176')
  if(key.startsWith('fl'))s.box(0,h*.616,z+.001,.05,.004,.002,key.startsWith('fla')?0xdb6625:metal)
 }
 if(!spec.module){
  s.anchor('ac',w/2,h*.67,-d*.4)
  s.anchor('pv',w/2,h*.44,-d*.4)
 }
}

// LUNA2000 S1: one 150 mm power module on 1–3 360 mm storage modules.
// The front light is on the power module only, not repeated on every pack.
// https://solar.huawei.com/en/products/LUNA2000-7-14-21-S1/specs.html
function lunaS1(s,count){
 const z=.1275,width=.590
 for(let i=0;i<count;i++){
  const y=i*.360
  s.box(0,y+.179,0,width,.358,2*z,0xe1e2e4,.014)
  s.box(0,y+.359,0,width-.012,.002,2*z-.012,metal)
  for(const a of twice){
   s.plate(a*.2953,y+.181,-.032,.128,.213,.008,0xb7bdc2,a,'body')
   for(let j=0;j<6;j++)s.box(a*.2958,y+.121+.024*j,-.032,.001,.004,.101,0x93999f)
  }
 }
 const joint=count*.36
 s.box(0,joint+.075,0,width,.150,2*z,0xedeef0,.019)
 s.plate(0,joint+.064,z+.0004,.182,.066,.032,0xb4b8bc,0,'body')
 s.plate(0,joint+.064,z+.0008,.179,.063,.031,0xe6e7ea,0,'body')
 s.label('HUAWEI',0,joint+.067,z+.0014,.045,.011,'#5e636b')
 s.plate(0,joint+.049,z+.0013,.032,.003,.001,0xffffff,0,'led')
 for(const a of twice)s.pin(a*.2955,joint+.103,-.042,.012,.004,coal,'x')
 s.anchor('pv',.298,joint+.103,-.042)
}
function tower(s,key,w,h,d){
 const n={luna5s0:1,luna10s0:2,luna15s0:3,luna7s1:1,luna14s1:2,luna21s1:3,apx5p:1,apx10p:2,apx15p:3,sbr096:3}[key]
 const layer=key==='sbr096'?.13:h+.01
 const high=key.endsWith('s0')?.23:key.endsWith('s1')?.14:key==='sbr096'?.145:.124
 for(let j=0;j<n;j++)s.offset(0,j*layer,0,()=>expansion(s,'rack',w,layer,d))
 s.offset(0,n*layer,0,()=>{
  s.box(0,high/2,0,w,high-.001,d,white,.01)
  if(key.startsWith('apx'))s.pin(0,high*.5,d*.5+.001,.025,.003,ink,'z','glass',24)
  else s.plate(0,high*.50,d*.5+.001,w*.27,.045,.023,key.endsWith('s1')?metal:ink)
  s.box(0,high*.50,d*.5+.003,.038,.003,.001,0xffffff,0,'led')
  s.anchor('pv',w/2,high*.5,-d*.34)
 })
}
// Low swivel casters on the floor cabinets, within the published height.
// The axle positions and bracket sizes are schematic (photos 70–74).
const rolling=new Set(['fla48280tg2eu','fla48460tg2eu','flb48314tg1h','fla48280eu','flb48314tg1'])
const baseHeight=key=>key.includes('mix')?.043:rolling.has(key)?.060:.010
function casters(s,w,d,h){
 for(const a of twice)for(const b of twice){
  const x=w*.368*a,z=d*.331*b
  s.box(x,-.004,z,.060,.008,.052,coal,.002)
  s.box(x,-.018,z,.030,.025,.018,metal,.002)
  s.pin(x,-h+.023,z,.023,.025,boot,'x','body',16)
  s.pin(x,-h+.023,z,.009,.027,metal,'x')
 }
}
function unit(s,key,spec){
 const [w,H,d]=series(key),h=H-baseHeight(key)
 if(Object.hasOwn(advancedStorage,key))return advancedStorage[key](s,w,h,d)
 if(key==='sf800'||key.startsWith('pvhub'))return hub(s,key,w,d,H)
 if(/^sb[1-4]|^sbmax/.test(key))anker(s,key,w,h,d)
 else if(/^sf|^pvhub|^hyper/.test(key))zendure(s,key,w,h,d)
 else if(/^hb\d/.test(key))hoymiles(s,key,w,h,d)
 else if(key.startsWith('stream'))eco(s,key,w,h,d)
 else if(/^us\d|^seg|^bosg/.test(key))rack(s,key,w,h,d)
 else if(/^luna\d+s[01]$|^apx\d+p$|^sbr096$/.test(key))tower(s,key,w,h,d)
 else cabinet(s,key,spec,w,h,d)
}
export function batteryModel(s,{key,packs,spec}){
 const [w,,d]=series(key)
 if(/^luna(7|14|21)s1$/.test(key)&&packs.every(id=>id==='luna7e1'||id==='luna5e1'))
  return lunaS1(s,parseInt(key.slice(4),10)/7+packs.length)
 if(key==='pvhub1200'||key==='pvhub2000'||key==='hallhyper2000'){
  const top=key==='hallhyper2000'
  let base=0
  for(const [i,pack] of packs.entries()){
   const [pw,ph,pd]=series(pack),feet=i?0:.010
   if(feet)s.offset(0,feet,0,()=>s.feet(pw,pd,feet))
   s.offset(0,base+feet,0,()=>expansion(s,pack,pw,ph-feet,pd))
   base+=ph
  }
  const h=series(key)[1]
  if(top)s.offset(0,base,0,()=>advancedStorage[key](s,w,h,d))
  else s.offset(0,base+(packs.length?.050:0),0,()=>pvController(s,key,w,h,d,packs.length))
  return
 }
 // T-BAT H 5.8 V2 and HV11550 V2 stand alongside one another, not in
 // a vertical tower (SolaX T-BAT SYS-HV manual, pp. 10–11 and 16–19).
 if(key==='tbat58v2'&&packs.length&&packs.every(p=>p==='hv11550v2')){
  const pitch=w+.35
  for(const [i,id] of [key,...packs].entries())s.offset((i-.5*packs.length)*pitch,0,0,()=>{
   s.box(0,.016,0,w,.032,d,boot,.004)
   if(i)s.offset(0,.032,0,()=>expansion(s,id,w,series(id)[1],d))
   else s.offset(0,.032,0,()=>cabinet(s,id,spec,w,series(id)[1],d))
  })
  return
 }
 const rackMount=key==='bosg25pro'
 const foot=baseHeight(key)
 const stream=key==='stream5000'
 // The deeper AB packs sit flush with the front of the head. As in
 // towerSpec(), retain the centre of the complete stack as the datum.
 const level=key==='sf2400pro'||key==='sf800pro2'
 const advance=level?(Math.max(d,...packs.map(k=>series(k)[2]))-d)/2:0
 if(key.startsWith('sxt')){
  const depth=series('sxtb500')[2]
  s.offset(0,foot,(d-depth)*.5,()=>s.feet(w,depth,foot))
 }else if(rolling.has(key))s.offset(0,foot,advance,()=>casters(s,w,d,foot))
 else if(!key.includes('mix')&&!stream)s.offset(0,foot,advance,()=>s.feet(w,d,foot))
 let y=stream?0:foot
 for(const pack of packs){
  const [pw,full,pd]=series(pack)
  // The BP5000's upper plug is inside the next unit when stacked.
  const ph=pack==='bp5000'?.310:full
  const frontAligned=pack==='stream5000ext'||pack==='sxtb500'||level||/^bp(2700|5000)$/.test(pack)
  s.offset(0,y,frontAligned?advance+(d-pd)/2:0,()=>{
   if(rackMount)rack(s,pack,pw,ph,pd)
   else expansion(s,pack,pw,ph,pd)
  })
  y+=ph
 }
 if(stream){
  y+=foot
  s.offset(0,y,0,()=>s.feet(w,.245,foot))
 }
 if(rackMount)for(const n of twice)for(const r of twice)
  s.box(n*(w*.5+.009),(y+.15)/2,r*d*.48,.017,y+.15,.018,metal)
 if((key==='sf800'||key.startsWith('pvhub'))&&packs.length){
  const z=-series(packs[packs.length-1])[2]*.254
  const depth=series(key)[1]
  s.lead([[0,y+.119,z],[0,y+.071,z+.002],[.11,y+.042,z],[.142,y+.022,z],[.142,y+.002,z]])
  s.pin(.142,y+.008,z,.010,.018,ink,'y')
  for(const n of twice)s.box(n*w*.348,y+.119+d*.5,z-depth*.51,.023,d*.82,.018,rim,.003)
  y+=.119
  s.offset(0,y,z,()=>unit(s,key,spec))
 }else s.offset(0,y,advance,()=>unit(s,key,spec))
}

// Physical PV input pairs from model datasheets. A tracker can accept
// multiple strings. These counts only drive the drawing, never dispatch.
const inputPairs={
 sun12mb0:4,sun15mb0:4,sun17mb0:4,sun20mb0:4,sun25mb0:4,sun17m5:4,
 sun30mc0:8,sun40mc0:8,sun50mc0:8,sun36m3:8,
 sun100m2:20,sun115m2spd2:20,sun115m2spd12:20,
 sun2000x150mg0:21,sun5000x150mg0:12,sun330h1:28,
 hmt16004t:4,hmt18004t:4,hmt20004t:4,hmt22506t:6,hm1500:4
}
// Microinverter chassis. The connection stubs illustrate lead location.
function micro(s,{id,mppt,brand,omitLeads,inspection}){
 if(id==='bdm600x')return nepBody(s)
 if(Object.hasOwn(advancedMicros,id))return advancedMicros[id](s,omitLeads)
 const big=/4[wt]|6t|8t|1600|1800|2000|1500|4000|5000/.test(id)
 const slim=!!mppt&&mppt===1,hf=id==='hf800wb',hms=id.startsWith('hms')
 const eco=id==='stream800'
 const six=id==='hmt22506t',mit=id.startsWith('mit')
 const fixture=hf?[.213,.1825,.0365]:
  six?[.33,.25,.037]:id.startsWith('hmt')?[.326,.222,.0406]:mit?[.395,.308,.06]:
  id==='hm1500'?[.28,.176,.033]:id==='evt2000se'?[.30,.1995,.041]:
  slim?[.182,.164,.03]:big?[.331,.218,.0406]:[.261,.18,.0351]
 const pale=hf||eco||(hms&&!big&&id.endsWith('wb'))
 const wb=['hms8002wb','hms16004wb','hms20004wb'].includes(id)
 // HM-600 manual p.21, EVT1000-B sheet p.2 (catalogue URLs), A5143
 // manual p.5 https://www.top-photovoltaik.at/wp-content/uploads/2024/02/Anker-SOLIX-MI80-Mikrowechselrichter-Bedienungsanleitung.pdf
 // Total depth includes the rear rail and raised front lens (6.5 mm each).
 const measured={hm600:[.250,.170,.028],evt1000b:[.264,.194,.0355],mi80:[.263,.218,.0365]}[id]
 const [w,h,d]=measured||fixture
 const z=(d-(measured?.013:0))/2,bh=h*.796
 if(wb)hmsBody(s,id,w,h,d,inspection)
 else{
  const colour=pale?0xb7bdc2:0x242629
  s.box(0,bh/2,0,w,bh,2*z,colour,.007)
  s.box(0,bh/2,-z+.002,w-.008,bh-.009,.017,ink,.005)
  if(id==='hm600'&&!omitLeads)for(const side of twice){
   // Strain relief fills the gap to the original harness datum.
   for(const a of twice)s.pin(side*.128,fixture[1]*.796*.146+a*.0055,0,.0036,.007,ink,'x')
   if(side<0)s.pin(side*.128,fixture[1]*.796*.813,0,.006,.007,ink,'x')
  }
  // Slots and open handle in the folded mounting plate.
  // Catalogue pictures 169–171. Separate silver rail, twin ears and
  // tapered MI80 bridge, retaining the existing lead envelope.
  const hm=id==='hm600',evt=id==='evt1000b',mi=id==='mi80'
  const bar=eco||hf||hm||evt?0xb0b6bc:ink
  if(hm)s.box(0,h*.876,-z,w*.958,h*.155,.006,bar,.001)
  else if(mi){
   s.box(0,h*.955,-z,w*.563,h*.09,.006,bar,.001)
   s.box(0,h*.815,-z,w*.665,h*.06,.006,bar,.001)
  }else if(!evt)s.box(0,h-.006,-z,w*.50,.012,.006,bar,.002)
  for(const n of twice){
   if(evt){
    const tx=n*w*.224
    s.box(tx,h*.884,-z,w*.298,h*.232,.006,bar,.002)
    s.pin(tx-n*w*.058,h*.913,-z+.0034,.009,.001,0x73797e)
    s.pin(tx-n*w*.058,h*.913,-z+.004,.005,.001,0xcacdd0)
    s.box(tx+n*w*.101,h*.955,-z+.0031,.006,h*.09,.0005,metal)
   }else if(mi){
    s.box(n*w*.274,h*.877,-z,w*.095,h*.116,.006,bar,.002)
    const shoulder=[[.238,.786],[.388,.786],[.276,1],[.238,1]]
    if(n===-1)shoulder.reverse()
    s.facet(...shoulder.map(([x,y])=>[n*x*w,y*h,-z+.0033]),0x343638)
    s.plate(n*w*.144,h*.956,-z+.0035,w*.067,.005,.002,0x060708)
    s.box(n*w*.417,bh*.465,0,w*.166,bh*.527,z*2+.001,0x36393b,.01)
   }else if(hm){
    const tx=n*w*.355
    s.plate(tx,h*.89,-z+.0036,.013,.024,.006,0x72787d)
    s.box(tx,h*.938,-z+.0032,.007,.012,.0006,0x72787d)
   }else{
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
    if(eco)s.box((h0-.5)*w*.936,bh/2,front,.003,bh*.95,.007,metal)
    else s.box(0,(.046+h0*.908)*bh,front,w*.925,.0027,.0065,0x34363a)
   }
  }
  if(hm||evt||mi){
   const y=bh*(evt?.265:mi?.456:.248)
   if(hm){
    for(let n=0;n<3;n++)s.box(0,bh-.006-n*.004,z+.001,w*.925,.0017,.002,0x35373a)
    s.box(0,h-.005,-z,w*.945,.01,.006,bar,.001)
   }
   s.plate(0,bh*.5,z+.001,w*(mi?.742:.923),bh*.865,.006,mi?0x36383a:0x28282a,0,'body')
   const plate=evt?.667:mi?.53:.334
   s.plate(0,y,z+.0014,w*plate,bh*.262,.002,evt?0x101112:0x28292b,0,'body')
   s.label(hm?'Hoymiles':evt?'Envertech':'ANKER SOLIX',0,y+.006,z+.002,w*plate*.591,.011,hm?'#939494':'#e4e6e8',0,0,{fit:true})
   s.label(hm?'HM-600':evt?'EVT1000-B':'MI80',0,y-.006,z+.002,w*plate*.357,.009,'#a3a6a8',0,0,{fit:true})
   s.pin(0,bh*.695,z+.003,.004,.006,0x131519)
  }else if(!pale||eco)ribs(22,z+.002)
  if(pale&&!eco)ribs(19,-z-.004)
  if(hf){
   s.box(0,bh*.48,z+.001,w*.91,bh*.871,.016,0xaab0b5,.006)
   for(const n of twice)s.box(n*w*.463,bh*.49,z+.002,.008,bh*.75,.013,metal,.003)
  }
  if(pale){
   if(eco)s.box(0,bh*.356,z+.007,w*.494,.031,.003,0x6a6d70)
   s.label(brand||'HMS',0,bh*(eco?.356:.413),z+(eco||hf?.0098:.001),w*.48,.021,eco?'#ddd':'#606469')
  }
  s.box(0,bh*.695,z+(hf?.0098:.006),w*.103,.0029,.001,0xffffff,0,'led')
 }
 if(omitLeads)return
 const x=fixture[0]/2,leadHeight=fixture[1]*.796
 const pairs=inputPairs[id],ports=pairs??Math.max(1,Math.min(8,mppt||2))
 for(let i=0;i<ports;i++){
  const n=six||hf?-1:ports===1?1:i%2?1:-1
  // Each collar measures 14.04 mm across. Stagger the pairs without
  // intersecting the adjacent collars, including all six on the 6T.
  const row=six||hf?i:Math.floor(i/2)
  const y=leadHeight*.146+row*(pairs?.031:leadHeight*(hf?.23:.143))
  for(const sign of twice){
   const b=y+sign*(pairs?.0075:.0055)
   const len=.027+.011*Math.floor(i/2)+.005*sign
   s.pin(n*(x+len/2),b,0,.0028,len+.002,boot,'x','body',8)
   s.jack(n*(x+len),b,0,n,.0052,'pv')
  }
 }
 const dir=wb||hms&&!big||six||hf||mit?1:-1
 s.pin(dir*(x+.021),leadHeight*.813,0,.005,.046,boot,'x')
 s.jack(dir*(x+.043),leadHeight*.813,0,dir,.0095,'ac')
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
 if(brand==='Fronius')return id.startsWith('gen')?[.474,.53,.165]:id.endsWith('plus')?[.574,.865,.279]:[.54,.73,.278]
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
function huaweiBadge(s,x,y,z,scale=1){
 const r=.009*scale
 for(const sign of twice)for(let k=0;k<4;k++){
  const ray=(t,a)=>[x+sign*t*r*Math.sin(a),y+t*r*Math.cos(a),z]
  const a=.19+k*.36
  const corners=[ray(.08,a-.105),ray(.84,a-.16),ray(1,a),ray(.82,a+.16)]
  if(sign===1)corners.reverse()
  s.facet(...corners,0xe4e5e6)
 }
 s.label('HUAWEI',x,y-r*.46,z+.00015,2.4*r,.59*r,'#eeefef',0,0,{fit:true})
}
// Product faces match the catalogue plates in lab-photos.json, 136–158.
// The face and its controls stay inside the existing cover envelope. No
// change to the terminal plane, rear fins or the mounting height.
function inverterFace(s,i,w,h,front){
 const {brand,id}=i
 const text=(name,x,y,width,height,color='#25292c')=>
  s.label(name,x*w,y*h,front+.0029,width*w,height*h,color,0,0,{fit:true})
 const trim=(x,y,W,H,r,c,z=.001,f='glass')=>
  s.plate(x*w,y*h,front+z,W*w,H*h,r,c,0,f)
 const light=(x,y,W=.032,H=.005)=>s.box(x*w,y*h,front+.0028,W*w,H*h,.001,0xffffff,0,'led')
 const dot=(x,y,r,c)=>s.pin(x*w,y*h,front+.0027,r,.0012,c,'z','body',16)
 if(brand==='SolaX'){
  const ultra=id.startsWith('x3ult')
  text('SOLAX',0,.695,.197,.061)
  text('P O W E R',0,.652,.127,.016,'#484b49')
  trim(0,.27,ultra?.307:.228,ultra?.205:.253,.008,0x292b2d)
  trim(-.011,.303,.108,.056,.003,0x87964e,.0016)
  for(let n=0;n<3;n++)dot(.057,.318-.017*n,.0021,n?0x788786:0x84b249)
  for(let n=0;n<4;n++)dot((n-1.5)*.045,.217,.006,0x626568)
  light(-.01,.256,.024,.0025)
 }else if(brand==='SMA'){
  // Sunny Tripower Smart Energy has a circular inset and an SMA stripe.
  for(const [r,c,t] of [[.252,0xdfdfe1,.0005],[.207,0xd4d8dc,.001],[.152,0x36393f,.0016]])
   s.pin(0,h*.53,front+t,w*r,.0004,c,'z','body',48)
  trim(0,.573,.119,.012,0,0xb22832,.002)
  trim(0,.528,.119,.04,0,0x28517a,.002)
  text('SMA',0,.529,.099,.034,'#f7f8ff')
  for(const n of [-1,0,1])dot(n*.032,.46,.0038,0xb9c0c6)
  light(0,.485,.027,.004)
 }else if(brand==='Solinteg'){
  const wide=id.startsWith('mht50')
  trim(-.336,.838,.195,.065,.006,ink)
  text('Solinteg',-.336,.837,.162,.042,'#ededec')
  trim(0,.515,wide?.084:.143,wide?.394:.574,.011,0x161b1f)
  trim(0,.571,.029,wide?.215:.303,.004,0x1e454f,.0016)
  light(0,.57,.009,wide?.195:.282)
  for(const n of [-1,0,1])dot(n*.027,.354,.003,0x838991)
  if(wide)for(const n of twice)for(const j of [-1,0,1])
   dot(n*.468,.5+j*.427,.0045,metal)
 }else if(brand==='Sungrow'){
  trim(0,.696,.111,.088,.003,0x151b21)
  for(const n of [-1,0,1])dot(n*.024,.696,.0027,0xa9afb5)
  light(0,.675,.029,.003)
  text('SUNGROW',0,.187,.153,.026,'#8f959a')
  for(const n of twice)for(const j of twice)dot(n*.455,.50+.448*j,.005,metal)
 }else if(brand==='GoodWe'){
  text('GoodWe',0,.706,.137,.03,'#a1a5a9')
  for(let j=0;j<4;j++){
   const x=(j-1.5)*.078
   trim(x,.253,.023,.052,.005,0xc3c7c9,.001,'body')
   light(x,.254,.005,.023)
  }
 }else if(brand==='FelicityESS'){
  const isTrex=id.startsWith('trex')
  text('FelicityESS',-.313,.9,.248,.041,'#bc6b30')
  trim(0,isTrex?.554:.605,.464,.121,.046,0x1b1c20)
  const y=isTrex?.554:.605
  trim(0,y,.145,.071,.003,isTrex?0x91a59a:0x315e8b,.0016)
  for(const n of twice)dot(n*.125,y,.008,0x64666a)
  light(0,y-.045,.044,.002)
  trim(0,.347,.987,.005,0,0x9ea3a7,.001,'body')
 }else if(brand==='RCT Power'){
  trim(0,.408,.44,.183,.008,0xb3b6b9,.001,'body')
  trim(-.058,.416,.148,.072,.002,0x373d40,.0016)
  text('RCT',.104,.438,.09,.028,'#313536')
  text('POWER',.103,.409,.088,.015,'#9b3b3d')
  light(-.061,.36,.038,.004)
  for(const n of twice)for(const j of twice)dot(n*.451,.5+j*.455,.0045,metal)
 }else if(brand==='Deye'){
  trim(0,.494,.346,.212,.004,0x222529)
  trim(0,.512,.167,.083,.002,0xabb9b8,.0016)
  for(const n of [-1.5,-.5,.5,1.5])dot(n*.045,.586,.0037,0x9ea3a6)
  for(const n of [-1,0,1])dot(n*.067,.428,.005,0x7d8489)
  light(0,.462,.056,.004)
  trim(0,.255,.95,.003,0,metal,.001,'body')
 }else if(brand==='Haier'){
  text('Haier',-.317,.738,.117,.053,'#94989e')
  trim(.239,.613,.134,.076,.008,0x2d3034)
  light(.239,.612,.029,.005)
  for(const n of twice)for(let k=0;k<9;k++)
   s.plate(n*(w*.5-.0007),h*.51,front-.033+(k-4)*.005,.006,h*.78,.002,0x989ea4,n,'body')
 }else{
  trim(0,.50,.31,.162,.006,coal)
  text(brand,0,.817,.28,.05,'#53575c')
  light(0,.48)
 }
}
// SUN2000-5/6/8/10/12K-MAP0. Housing 490 x 460 x 130 mm including
// the mounting bracket. The lower plugs project below the main cover.
// https://solar.huawei.com/en/products/sun2000-5-12k-map0/specs/
function mapInverter(s,i){
 const [w,h,d]=invBody(i),z=d/2
 s.offset(0,.058,0,()=>{
  s.box(0,h/2,-.009,w-.013,h-.012,d-.042,0x9ca0a3,.035)
  s.box(0,h/2,z-.033,w,h,.066,0xe9ebed,.033)
  s.plate(0,h/2,z+.0004,w-.019,h-.019,.034,0xf2f2f2,0,'body')
  s.plate(0,h/2,z+.0009,.145,.057,.028,0x303236)
  huaweiBadge(s,0,h/2-.002,z+.0015,1.55)
  s.plate(0,h/2-.022,z+.0015,.028,.0027,.001,0xffffff,0,'led')
  for(const k of twice){
   s.box(k*.143,h/2,-z+.006,.031,h-.030,.012,metal,.003,'alloy')
   for(const v of [.047,h-.047])s.pin(k*.143,v,-z-.0004,.005,.002,boot,'z','body',8)
  }
  s.offset(0,.034,-z+.003,()=>s.fins(.39,.385,.026,31,0x55595e))
  for(let n=0;n<2;n++){
   const x=w*(-.32+.46*(n+.5)/2)
   for(const k of twice){
    const u=x+.012*k
    s.pin(u,-.008,.018,.011,.016,coal,'y','body',6)
    s.pin(u,-.021,.018,.008,.019,boot,'y')
    s.pin(u,-.032,.018,.007,.006,k>0?0x9a4935:metal,'y')
   }
   s.anchor('pv'+n,x-.012,-.035,.018)
   if(!n)s.anchor('pv',x-.012,-.035,.018)
  }
  for(const [x,length] of [[.078,.032],[w*.301,.058]]){
   s.box(x,-.004,.018,.058,.021,.061,coal,.004)
   s.pin(x,-length/2,.018,.021,length,ink,'y','body',8)
   s.pin(x,.006-length,.018,.017,.012,boot,'y')
  }
  s.anchor('ac',w*.301,-.058,.018)
 })
}
export function inverterModel(s,i){
 if(/^sun(5|6|8|10|12)map0$/.test(i.id))return mapInverter(s,{...i,brand:'Huawei'})
 const head={sf2400acinv:'sf2400ac',hyper2000inv:'hyper2000',sf800inv:'sf800',venusdinv:'venusd'}[i.id]
 if(head)return unit(s,head,i)
 if(i.kind==='micro')return micro(s,i)
 const brand=i.brand||'',huawei=brand==='Huawei',solax=brand==='SolaX'
 const hit=i.id.startsWith('hit'),one=i.id.startsWith('hione'),fro=brand==='Fronius'
 const [w,h,d]=invBody(i),z=d/2
 const screws=solax||huawei&&w>=.64
 if(one){
  s.box(0,h/2,0,w,h,d,coal,.006)
  s.box(0,h*.685,z,w,h*.63,.009,ink,.002,'glass')
  s.box(0,h*.31,z+.005,w*.74,.003,.001,0xffffff,0,'led')
  s.label('Hoymiles',0,h*.579,z+.005,w*.296,.021)
  for(const n of twice)for(let j=0;j<12;j++)s.box(n*w*.50,h*.5,(j-5.5)*d*.073,.009,h*.96,.004,0x44464a)
  s.anchor('pv',w/2,h*.67,-d*.43)
  s.anchor('ac',w/2,h*.48,-d*.43)
  return
 }
 s.offset(0,.058,0,()=>{
  const front=z+.005
  const soft=huawei||hit
  s.box(0,h/2,-.024,w-.01,h-.01,d-.048,0xc3c7cc,soft?.054:.02)
  s.box(0,h*(hit?.692:.5),z-.045,w,hit?h*.621:h,.10,white,soft?.048:.018)
  if(hit){
   s.box(0,h*.194,z-.048,w*.989,h*.383,.10,0xb7babe,.042)
   s.box(0,h*.384,z-.029,w*.902,.042,.063,0xcacdd0)
   s.box(0,h*.405,z-.029,w*.902,.037,.063,white)
   s.pin(0,h*.795,front,.035,.002,0xbfc4c9,'z','body',28)
   s.pin(0,h*.795,front+.001,.032,.002,white,'z','body',28)
   s.label('H',0,h*.795,front+.0023,.081,.05,'#83868b')
   s.plate(0,h*.622,front+.0009,.121,.068,.011,0xbac0c3,0,'body')
   s.plate(.008,h*.625,front+.0017,.057,.024,.004,coal)
   for(let j=0;j<4;j++)s.pin(-.044,h*(.600+j*.014),front+.002,.003,.0017,0xa6cfff,'z','led')
  }else if(huawei){
   const b=Math.min(.149,w*.263),y=h*.499
   s.plate(0,y,front+.001,b,.055,.028,0x26282a)
   huaweiBadge(s,0,y-.001,front+.002,1.37)
   s.box(0,y-.014,front+.002,.028,.0025,.001,0xffffff,0,'led')
  }else if(fro){
   const gen=i.id.startsWith('gen')
   if(gen){
    s.pin(0,h*.69,front+.003,.063,.009,coal,'z','body',36)
    s.pin(0,h*.69,front+.009,.05,.003,ink,'z','glass',28)
    for(let n=0;n<11;n++)s.box(0,h*.69+(n-5)*.008,front+.011,.081,.002,.001,coal)
   }
   s.plate(0,h*.222,front+.001,w*.829,h*.166,.015,0x333941)
   s.plate(0,h*(gen?.222:.732),front+.002,.123,.032,.016,0xb7282b,0,'body')
   s.label('FRONIUS',0,h*(gen?.222:.732),front+.003,.116,.017)
   s.pin(0,h*.331,front+.002,.004,.002,0xffffff,'z','led')
  }else{
   inverterFace(s,i,w,h,front)
  }
  if(screws)for(const n of twice)for(const j of [-1,0,1])s.pin(n*w*.459,h*(.50+j*.437),front+.001,.006,.003,metal)
  s.offset(0,h*.063,-z-.019,()=>s.fins(w*.826,h*.874,.022,30,coal))
  // These five lab variants previously used a generic cover. Keep the
  // existing harness datum independent of the corrected enclosure width.
  const rail=/^(trex10klp3g01|ivgm(15|20)klp3g1|gw(15|20)ketag20)$/.test(i.id)?.476:w
  const n=inputPairs[i.id]??Math.max(Math.min(i.mppt||2,6),1)
  // Split dense connector fields into banks below the case, away from
  // the AC gland. The precise socket locations are schematic.
  const banks=n===21?3:n>8?2:1,cols=n/banks
  for(let j=0;j<n;j++)for(const p of twice){
   const u=(j%cols+.5)/cols
   const x=rail*(n>=8?-.39+.59*u:-.32+.46*u)+p*.012
   const depth=.018+(Math.floor(j/cols)-(banks-1)/2)*.048
   s.pin(x,-.013,depth,.009,.043,boot,'y')
   s.pin(x,-.029,depth,.007,.013,ink,'y')
   s.anchor('pv',x,-.035,depth)
  }
  s.pin(rail*.301,-.023,.018,.021,.063,ink,'y')
  s.pin(rail*.301,-.046,.018,.016,.024,boot,'y')
  s.anchor('ac',rail*.301,-.058,.018)
 })
}
