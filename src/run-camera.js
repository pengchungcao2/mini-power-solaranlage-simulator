import {Vector3} from 'three'

// Keep the interactive camera separate from the simulation and its save.
// The overview is the existing authored pose. The two other views fit the
// actual corners, including modules added later on another mounting surface.
export function runShot(mode,frames,house,view){
 const {width,height,fov,left,top,right,bottom}=view
 const points=[]
 for(const f of frames){
  for(const x of [-.5,.5])for(const y of [-.5,.5])points.push(f.at(x*f.w,y*f.h,.035))
 }
 if(!points.length)return null
 const topView=mode==='top'
 if(topView&&house){
  for(const x of [-.5,.5])for(const z of [-house.extent,0]){
   for(const y of [0,house.peak])points.push(new Vector3(x*house.w,y,z))
  }
 }
 const center=new Vector3()
 for(const p of points)center.add(p)
 center.divideScalar(points.length)
 const dir=topView?new Vector3(0,1,.145):new Vector3(.14,.25,.6)
 if(!topView)for(const f of frames)dir.addScaledVector(f.normal,1/frames.length)
 dir.normalize()
 const across=new Vector3(0,1,0).cross(dir).normalize(),up=dir.clone().cross(across)
 const focal=.5*height/Math.tan(fov*Math.PI/360)
 let reach=1.6
 for(const p of points){
  const delta=p.clone().sub(center)
  const dx=Math.abs(across.dot(delta))/(.43*Math.max(100,right-left))
  const dy=Math.abs(up.dot(delta))/(.42*Math.max(84,bottom-top))
  reach=Math.max(reach,dir.dot(delta)+focal*Math.max(dx,dy))
 }
 return [center.clone().addScaledVector(dir,reach),center,(left+right)/(2*width)-.5,.5-(top+bottom)/(2*height)]
}

export function runWindow(width,height,fov){
 const dock=document.querySelector('.dock.run')?.getBoundingClientRect()
 const bar=document.querySelector('.runCamera')?.getBoundingClientRect()
 const head=document.querySelector('#ui header')?.getBoundingClientRect()
 const stacked=width<690&&height>width
 const left=stacked?10:(dock?.right??width*.3)+10
 const top=stacked?(bar?.bottom??100)+8:(head?.bottom??58)+8
 const bottom=stacked?(dock?.top??height*.51)-10:(bar?.top??height-60)-8
 return {width,height,fov,left,top,right:width-10,bottom}
}

const presets=[['overview','Übersicht','House'],['panels','Modulansicht','PanelTop'],['top','Draufsicht','Map']]
export function runControls(w,B){
 const button=(key,title,icon,text='',active=null)=>{
  const attrs=active==null?'':' aria-pressed="'+active+'"'
  return B('monitor:camera-'+key,text,icon,'',false,title).replace('<button','<button data-camera="'+key+'"'+attrs)
 }
 return '<div class="runCamera" role="group" aria-label="Kamera der Anlage">'+
  presets.map(([id,label,icon])=>button(id,label,icon,label,(w.runView||'overview')===id)).join('')+
  button('pan','Verschieben statt Drehen','Move','',!!w.runPan)+
  button('out','Verkleinern','','−')+button('in','Vergrößern','','+')+
  B('recenter','','Focus','',false,'Ansicht zentrieren · F')+'</div>'
}
