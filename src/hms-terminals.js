// Case and outlet layout from Hoymiles HiFlow Pro, EU 2WB and 4WB:
// https://www.hoymiles.com/uploadfile/1/202510/bdf425f687.pdf
// https://www.hoymiles.com/uploadfile/1/202509/52b4e946cc.pdf
// Bends in the free tails are illustrative. In a pair the facing tails
// turn forward to clear the neighbouring case, without changing its size.
import {Vector3} from 'three'
const V=(...a)=>new Vector3(...a)
export const hmsIds={hms:'hms8002wb',hms4:'hms16004wb',hms2000:'hms20004wb'}
// WB variants share the mounting plate and lead layout within each chassis size.
export const hmsFamily={hms8002wb:'hms',hms10002wb:'hms',hms16004wb:'hms4',hms18004wb:'hms4',hms20004wb:'hms2000'}
export const pitch=.011
export function hmsLayout({id,ports,innerTail},w,h){
 const bh=h
 function tail(sign,row,ac=false){
  const inside=innerTail===sign,wide=id!=='hms'
  const y=bh*(ac?.801:wide?.142+.144*row:.227)-h/2
  const start=V(sign*w/2,y,0)
  const tip=V(sign*(w/2+(inside?.020:ac?.101:.081)),y+(ac?.001:wide?(row?.015:-.012):-.006),
   inside?.108:ac?.02:.026)
  const axis=inside?V(0,0,1):V(sign,0,ac?.27:.49).normalize()
  return {sign,start,tip,axis,inside}
 }
 return {dc:Array.from({length:ports},(_,i)=>tail(i%2?1:-1,i>>1)),ac:tail(1,0,true)}
}
export function mc4Frame(pose,index){
 const dir=pose.size?.mc4?.[index]
 if(!dir)return null
 return {axis:dir.clone().applyQuaternion(pose.q),up:pose.up}
}
