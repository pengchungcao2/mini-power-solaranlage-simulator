// Equipment in metres. Recesses and protected terminals follow the manufacturer
// drawings. Their placement is illustrative, not a cable or drilling template.
import {twice,ink,boot,metal,rim} from './lab-hardware-geometry.js'
const white=0xe7e9ea,coal=0x32353a

// Haier Smart Cube installation guide ch. 9, steps 4–7. The 767 mm module
// precedes the lifting handles and the full system's 850 mm trim covers.
export function haierPack(s,w,h,d){
 const x=w/2,z=d/2,u=.279,v=.084
 s.box(0,(h+.004)/2,0,w-.032,h-.004,d,white,.006)
 for(const a of twice){
  s.box(a*(x-.017),h/2,0,.011,h-.004,d-.009,0xc7c9cc,.002)
  for(const b of twice){
   s.box(a*(x-.008),h/2,b*(z-.009),.016,h-.003,.014,white,.003)
   s.box(a*(x-.008),h/2+b*(h/2-.009),0,.016,.014,d-.013,white,.003)
   for(const y of [.045,.214])s.pin(a*(x-.007),y,b*.096,.006,.013,metal,'x','body',8)
  }
  for(const y of [.081,.133])s.box(a*(x-.009),y,0,.014,.006,d-.023,white)
  s.box(a*(x-.009),.072,0,.014,.127,.006,white)
  s.pin(a*(x-.007),.219,0,.015,.013,coal,'x','body',8)
  for(const j of [-3,-1,1,3])s.pin(j*.101,h,a*.119,.004,.001,metal,'y','body',8)
  for(const j of [-1,0,1])s.box(j*.194,.002,a*.056,.005,.004,.106,rim)
 }
 // Front right, with a matching recess underneath. The shroud height is
 // estimated from the elevation. No unsupported pin count is inferred.
 s.box(u,h+.003,v,.071,.006,.080,rim,.002)
 s.box(u,h+.010,v,.042,.014,.047,ink,.002)
 for(const a of twice){
  s.box(u+.028*a,h+.012,v,.004,.020,.071,white)
  s.box(u,h+.012,v+.034*a,.056,.020,.004,white)
 }
 s.box(u,.003,v,.075,.003,.083,rim)
 s.box(u,.001,v,.061,.001,.072,coal)
 s.anchor('dc',u,h+.022,v)
}

// SolaX T-BAT SYS-HV V2. Master and slave are adjacent, with side recesses.
export function solaxHV(s,key,w,H,d,pitch=0){
 const master=key==='tbat58v2',x=w/2,z=d/2,y=H-(master?.165:.115),edge=x-.11
 const sill=.011,lid=master?.036:.024
 s.box(0,sill/2,0,w-.028,sill,d-.02,rim,.003)
 // One uninterrupted fascia in front of two side cutouts.
 s.box(0,(H-lid+sill)/2,z-.05,w,H-lid-sill,.098,white,.005)
 s.box(0,(y-.052+sill)/2,-.048,w,y-.052-sill,d-.099,white,.006)
 s.box(0,(H-lid+y+.052)/2,-.048,w,H-lid-y-.052,d-.099,white,.005)
 s.box(0,H-lid,0,w-.003,.002,d-.003,metal)
 s.box(0,H-lid/2+.0005,0,w,lid-.001,d,white,.006)
 s.box(0,y,-.048,w-.22,.106,d-.099,white,.004)
 s.box(0,y-.139,-z+.001,.365,.071,.002,rim,.001)
 for(const a of twice)for(const b of twice)s.pin(a*.171,y-.139+b*.022,-z,.004,.0005,coal)
 for(const a of twice){
  s.box(a*edge,y,-.05,.006,.102,.091,coal,.002)
  for(const b of twice){
   s.pin(a*(edge+.012),y+.022,-.05+b*.021,.014,.019,boot,'x')
   s.pin(a*(edge+.022),y+.022,-.05+b*.021,.008,.003,b===1&&a<0?0xc04535:metal,'x')
  }
  s.pin(a*(edge+.012),y-.021,-.054,.018,.02,boot,'x')
  s.pin(a*(edge+.023),y-.021,-.054,.011,.003,metal,'x')
  if(a<0)s.pin(-edge-.006,y-.023,-.021,.006,.009,metal,'x','body',6)
  for(const b of twice)s.pin(a*(x-.001),y+b*.058,-.014,.003,.002,metal,'x','body',8)
 }
 if(master){
  s.plate(-.14,H-.093,z-.0007,.120,.029,.003,ink)
  for(let i=0;i<5;i++)s.pin(-.18+i*.019,H-.093,z-.0004,.0028,.0004,0xb7d55f,'z','led')
  s.anchor('dc',-edge-.023,y+.022,-.029)
  s.anchor('bat+',-edge-.023,y+.022,-.029)
  s.anchor('bat-',-edge-.023,y+.022,-.071)
  s.anchor('bms',-edge-.024,y-.021,-.054)
 }
 // The outgoing pair and RS485 II connect across the 350 mm gap.
 // The last module instead has the short return link of fig. 4.5.1.
 const outer=edge+.023
 if(pitch){
  for(const [dy,dz,r] of [[.022,-.029,.005],[.022,-.071,.005],[-.021,-.054,.003]]){
   s.lead([[outer,y+dy,dz],[x+.02,y+dy,dz],[pitch/2,y+dy-.045,dz],
    [pitch-x-.02,.532+dy,dz],[pitch-outer,.532+dy,dz]],r)
  }
 }else{
  s.lead([[outer,y+.022,-.029],[x-.025,y+.022,-.029],[x-.014,y+.022,-.05],
   [x-.025,y+.022,-.071],[outer,y+.022,-.071]],.005)
 }
 s.label('TRIPLE POWER',w*.40,.156,z-.0007,.176,.022,'#545863',0,Math.PI/2,{fit:true})
}

// SolaX TSYS-HS51 user manual figures 2-2 to 2-7. The loose module
// includes its plug, only 168 mm is visible when seated.
export function hsModule(s,w,h,d,stacked){
 const height=stacked?h:.193
 const floor=stacked?.0005:.003
 s.box(0,(height+floor)/2,0,w,height-floor,d,white,.009)
 s.box(0,height-.032,0,w+.0003,.0018,d+.0003,metal)
 for(const a of twice)for(const z of twice)for(const y of [.021,height-.045])
  s.pin(a*(w*.5-.00035),y,z*(d*.5-.038),.003,.0011,metal,'x','body',6)
 if(stacked)return
 for(const a of twice){
  s.box(a*.229,height+.002,0,.091,.005,.121,rim,.003)
  s.box(a*.229,height+.005,0,.073,.003,.099,coal,.001)
  s.box(a*.244,height+.009,0,.015,.009,.093,metal,.003)
  for(const b of twice)s.box(a*.244,height+.006,b*.048,.015,.012,.007,metal,.002)
 }
 // Ribbed underside. Leave the receiving socket clear of the grid.
 for(let i=0;i<11;i++){
  const short=i===1||i===2
  s.box((i-5)*.058,.0015,short?.071:0,.003,.003,short?.219:.361,rim)
 }
 for(let i=0;i<7;i++){
  const short=i===1||i===2
  s.box(short?.058:0,.0015,(i-3)*.06,short?.464:.584,.003,.003,rim)
 }
 // Complementary plan/underside views. Four large and six small contacts.
 const x=-.239,z=-.112
 s.box(x,.215,z,.077,.046,.112,coal,.006)
 s.box(x,.239,z,.059,.002,.091,ink,.001)
 s.box(x,.002,z,.082,.002,.116,ink,.001)
 for(const a of twice){
  const y=a>0?.2409:.0005,depth=a>0?.0018:.001
  for(const dx of twice)for(const dz of [0,.015])s.pin(x+dx*.0075,y,z+dz,.006,depth,metal,'y')
  for(const dx of [-1,0,1])for(const dz of [0,1])s.pin(x+.008*dx+.002*dz,y,z-.012-.006*dz,.0025,depth,rim,'y')
 }
}

// APX-P2 quick guide §5.1 and §5.2. The controller sockets point out,
// the module links face up/down. Leave the loose pack's trim off as in
// the packing list. On installed units the side grilles sit over the bays.
export function apxLayer(s,w,h,d,head,stacked,underHead=false){
 const x=w/2,z=d/2,edge=x-.034,y=h/2
 s.box(0,y,-.007,w-.068,h-.0004,d-.014,white,.005)
 const face=head?z-.001:z-.00025
 s.box(0,y,face-.0065,w,h-.0004,.013,white,.005)
 for(const a of twice){
  s.box(a*(x-.032),y,face,.002,h-.012,.0006,metal)
  s.box(a*(x-.017),y,-z+.006,.034,h-.001,.012,white,.003)
  for(const b of twice){
   s.box(a*(x-.017),y+b*(y-.005),-.001,.034,.009,d-.018,white,.002)
   for(const c of twice)s.pin(a*(edge+.002),y+b*(y-.019),c*.068,.004,.004,metal,'x','body',8)
  }
 }
 // USB under an elongated screwed cap on the right, with an inset gasket.
 const usb=head?.127:.052
 s.plate(edge+.001,usb,-.041,.033,.059,.009,ink,1)
 s.box(edge+.005,usb,-.041,.009,.046,.026,rim,.003)
 for(const a of twice)s.pin(edge+.007,usb+a*.026,-.041,.0025,.004,metal,'x','body',8)
 if(head){
  s.pin(0,y,z-.001,.030,.0008,ink,'z','glass',36)
  s.pin(0,y,z-.0005,.021,.0003,0x569b40,'z','led',32)
  s.pin(0,y,z-.0002,.019,.0004,ink,'z','glass',32)
  s.display(0,y,z+.0001,.024,.011)
  const output=(dy,dz,tone)=>{
   s.pin(edge+.005,dy,dz,.012,.01,metal,'x','body',8)
   s.pin(edge+.013,dy,dz,.009,.011,tone,'x')
   s.pin(edge+.019,dy,dz,.006,.002,boot,'x')
  }
  s.pin(edge+.004,.25,0,.011,.008,metal,'x')
  for(const a of [-1,0,1])output(.206,.004+a*.038,a>0?0xc77731:coal)
  for(const a of twice){
   output(.133+a*.025,.020,boot)
   output(.06,.005+a*.019,a>0?0xc77731:coal)
  }
  s.anchor('dc',edge+.020,.206,.042)
  s.anchor('bat+',edge+.020,.206,.042)
  s.anchor('bat-',edge+.020,.206,-.034)
  s.anchor('inv',edge+.020,.158,.020)
  s.box(-edge-.006,.149,0,.012,.068,.084,metal,.003)
  s.pin(-edge-.009,.246,0,.017,.018,boot,'x')
 }else{
  s.box(edge+.012,y,.015,.025,.10,.093,rim,.003)
  s.box(edge+.026,y,.015,.003,.082,.074,metal,.001)
  s.box(-edge-.004,y,0,.008,.214,.123,coal,.003)
  for(let i=-6;i<=6;i++)s.box(-edge-.015,y,i*.009,.019,.184,.004,metal)
  for(const a of twice)for(const dz of [.046,.015,-.016]){
   s.pin(edge+.013,y+a*.058,dz,.011,.016,coal,'y','body',8)
   s.pin(edge+.013,y+a*.072,dz,.008,.014,dz===.015?0xc77731:boot,'y')
   if(stacked&&a>0){
    const colour=dz===.015?0xd78130:boot,r=dz===.046?.0035:.0045
    // At the top, Link-in connects to BMU, B+/B- to Module+/Module-.
    // Other layers carry all three links straight through to the next tier.
    if(underHead){
     const [uy,uz]=dz===.046?[.108,.020]:dz===.015?[.06,.024]:[.06,-.014]
     s.lead([[edge+.013,y+.078,dz],[edge+.013,h-.008,dz],
      [edge+.024,h+uy-.022,dz],[edge+.024,h+uy,uz],[edge+.019,h+uy,uz]],r,colour)
    }else s.box(edge+.013,h,dz,2*r,h-.156,2*r,colour)
   }
  }
 }
 if(stacked)for(const a of twice){
  // Open lattice instead of an opaque side plate. The head leaves Start
  // accessible and the slim rear margin accommodates the PCS cable.
  const top=head?.224:h-.012,cy=(top+.012)*.5
  for(let i=-5;i<=5;i++)s.box(a*(x-.003),cy,.013*i,.004,top-.012,.004,rim)
  for(let i=0;i<18;i++)s.box(a*(x-.002),.012+(top-.012)*i/17,0,.004,.004,.144,white)
 }
}
