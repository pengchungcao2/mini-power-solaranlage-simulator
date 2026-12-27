// A secondary work area is a view onto the existing house. Never run the
// house wizard or enlarge a roof to accommodate a retrofit.
import {shellMetrics} from './surfaces.js'
import {MOUNTS} from './mounts.js'

export function retrofitSites(g){
 const p=g.plan,{flat,style,dh}=shellMetrics(p)
 if(p.id==='park'||style==='apartment')return [p.id]
 const ids=[p.id,flat?'flat':'pitch','garden','fence']
 if(p.id!=='balcony'&&dh>4.1)ids.push('wall')
 return [...new Set(ids)]
}

export function retrofitSurface(p,id=p.id){
 const layout=(p.layout||[]).filter(s=>(s.site??p.id)===id)
 const area={...p,layout,count:layout.length}
 if(id===p.id)return area
 const shell=shellMetrics(p),{bw,extent,run,al,dh,wallY}=shell
 const fields={
  pitch:[Math.min(15,bw-1),Math.min(12,(run-.40)/Math.cos(al)),al*180/Math.PI],
  flat:[Math.min(15,bw-1),Math.min(12,extent-2.6)],
  garden:[Math.min(12,bw),6],
  fence:[14,1.55],
  wall:[Math.min(15,bw-1),Math.min(5,dh-wallY-.38)]
 }
 if(!Object.hasOwn(fields,id))return null
 const [width,depth,tilt=MOUNTS[id].angle]=fields[id]
 const model=id==='fence'?'flex':layout[0]?.model||p.layout?.find(x=>x.model!=='flex')?.model||'joly'
 return {...area,id,width,depth,tilt,model,retrofitShell:shell,originalSite:p.id}
}
