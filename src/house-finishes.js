// The editor chips, WebGL cutaway and low-power view use the same palette.
export const floorFinishes=[
 {id:'oak',name:'Eiche',color:'#bf9368'},
 {id:'ash',name:'Esche',color:'#ddc7a6'},
 {id:'walnut',name:'Nussbaum',color:'#875a43'},
 {id:'stone',name:'Kalkstein',color:'#c6c1b7'},
 {id:'slate',name:'Schiefer',color:'#616e74'}
]
export const wallFinishes=[
 {id:'ivory',name:'Elfenbein',color:'#efe9dc'},
 {id:'sage',name:'Salbei',color:'#a9bfab'},
 {id:'mist',name:'Nebelblau',color:'#a6bac7'},
 {id:'sand',name:'Sand',color:'#d9be98'},
 {id:'clay',name:'Terrakotta',color:'#c38770'}
]
export function interiorFinish(plan){
 const finish=plan.houseDesign?.finish
 return {
  floor:floorFinishes.find(a=>a.id===finish?.floor)??floorFinishes[0],
  wall:wallFinishes.find(a=>a.id===finish?.wall)??wallFinishes[0]
 }
}
