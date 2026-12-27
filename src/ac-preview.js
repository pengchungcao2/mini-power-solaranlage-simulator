import {surfaces,shellMetrics,indoors} from './surfaces.js'
import {storeyRuns} from './location.js'
import {outletWorld,outletName} from './ac-outlet.js'
import {installedDevice,installedPose} from './retrofit-layout.js'
import {wiring} from './wiring.js'
import {placementIssue} from './parcel.js'
import {footprint} from './layout.js'

import {acOrderMetres as chargedMetres} from './purchase.js'
export {chargedMetres}
const de=(n,dec=2)=>n.toLocaleString('de-DE',{minimumFractionDigits:dec,maximumFractionDigits:dec})
export function routePrice(v){
 return Number.isFinite(v)?de(v)+' m · '+de(chargedMetres(v))+' €':'Kein Leitungsweg'
}
export function acPreview(p,proposal=p.design){
 if(!proposal||!proposal.dev||proposal.loc==null)return null
 const g={...proposal,plan:p},d=installedDevice(g)
 if(!d)return null
 const wx=shellMetrics(p),faces=surfaces(p,wx),{anchor,pose}=installedPose(g,faces,d)
 const outlet=outletWorld(p,wx)
 const route=wiring(g,wx,[],outlet.point,pose,anchor,d).run('ac')
 const issue=placementIssue(p,anchor,d,footprint,faces)
 return {route,from:d.short,level:outlet.level,where:outletName(p),issue:issue||(!route.available?'Kein Leitungsweg. Anschluss versetzen.':'')}
}
export function acTrace(p,preview,level){
 if(!preview?.route?.available||preview.level!==level)return ''
 const wx=shellMetrics(p)
 // A floor socket may be supplied from a different storey. Projecting
 // both floors into this view puts the other storey's inverter here.
 const {face}=outletWorld(p,wx)
 const runs=indoors(face)?storeyRuns(preview.route,surfaces(p,wx)[face],wx.floorRise):[preview.route]
 if(!runs[0]?.pts.length)return ''
 const project=pt=>[pt.x*100,(pt.z+wx.extent/2)*100]
 const span=p.houseDesign.width/2+26,run=p.houseDesign.depth/2+26
 const first=runs[0].pts[0],[x,z]=project(first)
 const path=runs.map(({pts})=>'M'+pts.map(project).map(([a,b])=>a.toFixed(2)+' '+b.toFixed(2)).join('L')).join('')
 const origin=first===preview.route.pts[0]?'<circle cx="'+x+'" cy="'+z+'" r="13" fill="#07365b" stroke="white" stroke-width="4"/>':''
 return '<g pointer-events="none"><clipPath id="hd-ac-crop"><rect x="'+(-span)+'" y="'+(-run)+'" width="'+(2*span)+'" height="'+(2*run)+'"/></clipPath>'+
  '<g clip-path="url(#hd-ac-crop)"><path d="'+path+'" stroke="#fff" stroke-width="8" fill="none"/>'+
  '<path d="'+path+'" stroke="#006d63" stroke-dasharray="14 5" stroke-width="4" fill="none"/>'+
  origin+'</g></g>'
}
