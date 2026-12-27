// NASA POWER daily normals, 2021–2025. The 365 records follow the site
// order in weather-sites.json. February 29 repeats February 28 only.
import sites from './weather-sites.json' with {type:'json'}
import normals from './weather-normal.json' with {type:'json'}

const start=[0,31,59,90,120,151,181,212,243,273,304,334,365]
const locations=new Map(sites.map(({id},index)=>[id,index]))
const monthly=normals.map(year=>start.slice(0,12).map((first,m)=>{
 let total=0
 for(let i=first;i<start[m+1];i++)total+=year[i][0]
 return total/(start[m+1]-first)
}))

// Negative slots identify an undated preview or a manual weather scenario.
export function weatherDay(month,date,weather='normal'){
 if(weather!=='normal'||!Number.isInteger(date)||date<1||date>31||!(month>=0&&month<12))return -1
 const i=start[month]+(month===1&&date===29?28:date)-1
 return i<start[month+1]?i:-1
}
export function weatherRecord(city,month,date,weather='normal'){
 const i=weatherDay(month,date,weather),index=locations.get(city)
 if(i<0||index==null)return null
 const [ghi,dhi,temp,precip]=normals[index][i],mean=monthly[index][month]
 // An indication of the daily conditions, not hourly precipitation or
 // measured snow cover. Never apply a second derating to recorded GHI.
 const kind=precip>=30?(temp<=0?'snow':'rain'):ghi<.7*mean?'cloudy':ghi>1.3*mean?'clear':'normal'
 return {ghi,dhi,temperature:temp/10,precipitation:precip/10,kind,doy:i+1}
}
export const weatherKind=(city,month,date,weather='normal')=>weatherRecord(city,month,date,weather)?.kind??weather

// Normalize the diffuse and horizontal direct components separately. The
// month supplies intraday shape only, never a second daily energy target.
const shapes=new WeakMap()
export function historicalProfile(row,climate,m,altitude){
 const month=climate.months[m]
 let shape=shapes.get(month)
 if(!shape){
  const q=Math.floor(month.days/4)/month.days,weight=[q,1-2*q,q]
  const beam=[],diffuse=[]
  for(let i=0;i<18;i++){
   let b=0,d=0
   month.profiles.forEach(([g,h],k)=>{
    b+=(g[i]-h[i])*weight[k]
    d+=h[i]*weight[k]
   })
   beam.push(Math.max(0,b))
   diffuse.push(Math.max(0,d))
  }
  const unit=(primary,backup)=>{
   let hours=primary.some(x=>x>0)?primary:backup
   if(!hours.some(x=>x>0)){
    hours=hours.map((_,i)=>Math.max(0,altitude(i+3.5)))
    if(!hours.some(x=>x>0)&&altitude(12)>0)hours[8]=hours[9]=1
   }
   const sum=hours.reduce((a,b)=>a+b,0)
   return hours.map(v=>sum?v/sum:0)
  }
  const range=climate.maximum[m]-climate.mean[m]
  shape={beam:unit(beam,diffuse),diffuse:unit(diffuse,beam),
   offset:beam.map((_,i)=>range*Math.cos((i+3.5-14)*Math.PI/12))}
  // At the transition out of polar night a zero monthly template can
  // require a new solar-altitude fallback on every date.
  if(beam.some(x=>x>0)||diffuse.some(x=>x>0))shapes.set(month,shape)
 }
 const dhi=shape.diffuse.map(v=>v*row.dhi)
 const ghi=shape.beam.map((v,i)=>dhi[i]+v*(row.ghi-row.dhi))
 return {profiles:[[ghi,dhi]],air:shape.offset.map(delta=>row.temperature+delta)}
}
