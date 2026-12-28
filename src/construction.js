import {mountPoints} from './mounts.js'
import {mounting,runMembers} from './assembly.js'

export const ballast=p=>['flat','garden','park'].includes(p.id)
const phases={
 hooks:['Dachhaken setzen','Ziegel anheben, Dachhaken einsetzen und Ziegel wieder auflegen.','Dachhaken einsetzen'],
 rails:['Schienen auflegen','Die Pfeile zeigen, wo das Profil auf den Haken aufliegt.','Profil auflegen'],
 joints:['Profile befestigen','Verbinde die Schienen mit den Haken. An einem Profilstoß kommt ein Schienenverbinder hinzu.','Verbindung sichern'],
 leads:['Leitungen führen','Lege das Leitungspaar mit den Clips unter die Schiene. Der Anschluss am Gerät folgt nach der Montage.','Leitungen einclipsen'],
 stands:['Träger aufstellen','Die Pfeile zeigen die beiden Auflagepunkte. Senke den Träger gerade auf die Markierungen ab.','Träger absetzen'],
 stones:['Ballast auflegen','Setze die Platten auf die Auflagen der Träger. Die Verteilung ist ein Spielbeispiel, keine Lastberechnung.','Platte auflegen']
}
// Keep just a cursor in the save. The full sequence and the individual meshes
// derive from the same plan, including seams and hooks shared across modules.
export function preparation(g){
 const p=g.plan,slots=p.id==='pitch'?runMembers(p,g.pick):[g.pick]
 const tasks=slots.flatMap(i=>mountPoints(...mounting(p,i).args).map(q=>({...q,i})))
 // A rail length spans up to two modules. The adjoining meshes meet
 // without a splice inside that length and travel as one rigid piece.
 const bars=tasks.filter(q=>q.kind==='rails')
 const spans=bars.filter(q=>slots.indexOf(q.i)%2===0).map(q=>({
  ...q,mate:bars.find(b=>b.row===q.row&&slots.indexOf(b.i)===slots.indexOf(q.i)+1)
 }))
 const all=Object.keys(phases).flatMap(k=>k==='rails'?spans:tasks.filter(q=>q.kind===k))
 const step=g.prep.step,q=all[step]
 const done=Object.fromEntries(slots.map(i=>[i,{}]))
 for(const v of all.slice(0,step)){
  done[v.i][v.kind]=v.index+1
  if(v.mate)done[v.mate.i][v.kind]=v.mate.index+1
 }
 const group=all.filter(v=>v.kind===q.kind)
 const [title,desc,action]=phases[q.kind]
 const index=group.indexOf(q)
 return {slots,done,q,title,desc,verb:q.splice?'Profilstoß verbinden':action,
         step,total:all.length,index,count:group.length,remainingHooks:q.kind==='hooks'?group.slice(index):null}
}

// Keep the already mounted hooks fixed during the skippable "Rest montieren"
// shot. This transient list never becomes part of a save.
export function pendingRoofHooks(g){
 if(g.plan.id!=='pitch')return null
 const active=g.phase==='install'&&g.prep?preparation(g):null
 const pending={}
 for(const [i,panel] of g.built.entries()){
  if(panel||g.railReady?.[i])continue
  const done=active?.done[i]
  if(done&&active.q.kind!=='hooks')continue
  const n=done?.hooks??0
  if(!n||active.remainingHooks.some(q=>q.i===i))pending[i]=n
 }
 return Object.keys(pending).length?pending:null
}
