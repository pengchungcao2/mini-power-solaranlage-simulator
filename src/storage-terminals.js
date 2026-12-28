import {maxTerminals,maxPVSpread} from './solarbank-max.js'

// HiBattery 4020 AC manual §§2.1, 4.1–4.2 (illustrated positions).
// The off-grid inlet accepts the microinverter. The MS cable has its own
// on-grid port. Keep the two socket faces distinct on the installed kit.
export const hiBatterySize=[.520,.384,.199]
export function hiBatterySockets(width,height){
 const x=width/2,y=.010+(height-.010)*.804
 return {ac:[x+.015,y,.006],offGrid:[x+.012,y,.057]}
}

// Visual socket centres in metres, relative to the bottom centre of the
// case. The Web game and comparison models share a pair per MPPT.
export function solarbankTerminals(four,w,h,d){
 const top=.010,body=h-top,z=d*(four?-.31:-.36)
 const ac=[w/2+.014,top+body*(four?.847:.692),z]
 const pv=Array.from({length:4},(_,row)=>[
  -w/2-.012,top+body*(four?.725-row*.147:.804-row*.192),z
 ])
 return {ac,pv}
}

export function ultraTerminals(w,h,d){
 const top=.010,body=h-top,y=top+body*.923
 const ac=[-w*.334,y,-d/2-.012],parallel=[w*.334,y,-d/2-.008]
 const pv=Array.from({length:4},(_,i)=>[w*(.386-i*.256),top+body*.253,-d/2-.006])
 return {ac,pv,parallel}
}

// Front view. SunEnergyXT 500 manual (pp. 7, 23), SolarFlow 2400 Pro
// manual (pp. 7, 11). The offsets follow the illustrations, not CAD data.
export function sideTerminals(id,w,h,d){
 if(id==='sbmax'||id==='sbmaxac')return maxTerminals(id)
 if(id==='sxt500'||id==='sxt500pro'){
  const z=-d/2+.033
  const pv=Array.from({length:4},(_,i)=>[-w/2-.012,h-.045-i*.059,z])
  return {pv,ac:[w/2+.013,.071,z]}
 }
 if(id==='sf2400pro'){
  const pv=Array.from({length:4},(_,i)=>[w/2+.031,.010+(h-.010)*(.868-.116*i),-d*.273])
  return {pv,ac:[-w/2-.018,.010+(h-.010)*.652,-d*.286]}
 }
 if(id==='zen'||id==='sf800pro2'){
  // The published 392.7 mm width includes both carrying rails.
  const x=.355/2
  const pv=Array.from({length:4},(_,i)=>[x+.031,h-.030-(i%2)*.027,i<2?-.059:.065])
  return {pv,ac:[-x-.018,h-.044,-.049]}
 }
 return solarbankTerminals(id==='solix4'||id==='sb4pro',w,h,d)
}

// Half the distance between the two sockets, in case-local Y and Z.
export const rightPV=id=>['sf2400pro','zen','sf800pro2'].includes(id)
export const sideOffset=id=>id==='sbmax'?[0,maxPVSpread]:id==='sxt500'||id==='sxt500pro'?[.014,-.009]:rightPV(id)?[0,.014]:[.010,.010]
export function sidePair(id,up,facing){
 const [y,z]=sideOffset(id)
 if(y===z)return {up:up.clone().add(facing).normalize(),pitch:Math.SQRT2*.01}
 return {up:up.clone().multiplyScalar(y).addScaledVector(facing,z).normalize(),pitch:Math.hypot(y,z)}
}
