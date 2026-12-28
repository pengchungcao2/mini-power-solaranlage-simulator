import {group,box,rod,post,V,iron,alu,dark} from './art.js'
import {maxBraceGeometry} from './max-stand.js'

// AE111 and A17E2, installation §5. Each angle sits on a battery deck
// and turns up at the back. The open steel frame on a freestanding site
// is a game illustration, not Anker hardware or an installation approval.
// Positions in metres, relative to the centre of the bottom case.
export function maxRestraint(parent,mount){
 const {supported,anchors,type,depth,wallGap,floor}=mount
 if(!supported||!anchors.length||type==='wall'&&wallGap==null)return null
 const frame=group(parent),independent=wallGap==null
 frame.name='Solarbank Max · Kippsicherung'
 // Both battery fronts line up with the head. Leave the two handles,
 // the right pressure valve and the wider head's rear heat sink clear.
 const {rear,face,span,top,upright}=maxBraceGeometry(mount)
 const sides=[-1,1]
 if(independent){
  for(const sign of sides){
   const x=sign*span
   if(floor===0){
    // The AC bay already has a solid plinth.
    box(frame,x,.004,upright,.102,.008,.088,iron)
    for(const s of sides){
     post(frame,x+s*.036,.009,upright,.008,.002,alu)
     post(frame,x+s*.036,.012,upright,.005,.004,dark)
    }
   }else{
    // Extend the two levelling runners. A new foot would obstruct the
    // PV cable chase below the stand, especially on a sloping roof.
    const end=upright-.012
    box(frame,x,-.0045,(end-depth/2)/2,.072,.009,-depth/2-end,iron)
   }
   const foot=floor===0?.008:0
   box(frame,x,(top+foot)/2,upright,.046,top-foot,.024,iron)
   box(frame,x,top+.0015,upright,.047,.003,.025,dark)
   // Short diagonal knee between the rear post and its foot plate.
   rod(frame,V(x,foot,upright+.037),V(x,foot+.066,face),.006,alu)
  }
  for(const y of [.042,...anchors.map(h=>h+.044)])
   box(frame,0,y,upright,span*2-.046,.029,.017,iron)
 }
 for(const y of anchors)for(const sign of sides){
  const x=sign*span,end=rear+.105
  const plate=group(frame,x,y,face)
  plate.name='BP7000 · Winkel'
  // The tongue fits between the deck and the feet above. Only the
  // expansion battery is restrained. The head has no side fittings here.
  box(plate,0,.0011,(end-face)/2,.044,.003,end-face,alu)
  box(plate,0,.037,.0015,.044,.069,.003,alu)
  box(plate,0,.0027,(end-face)/2,.006,.0003,end-face-.033,dark)
  post(plate,0,.0036,end-face-.017,.006,.002,iron)
  for(const h of [.027,.054])box(plate,0,h,.0032,.023,.005,.0004,dark)
  rod(plate,V(0,.054,.003),V(0,.054,.0055),.008,iron)
  rod(plate,V(0,.054,.0055),V(0,.054,.010),.005,alu)
 }
 return frame
}
