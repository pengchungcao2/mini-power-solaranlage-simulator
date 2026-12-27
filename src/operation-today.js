// Only completed, actually metered minutes. A legacy save first opened at
// noon has no per-hour history for the morning, so leave that interval blank.
const counters=['ac','load','used','feed','grid']
function start(s){
 return {day:s.days,from:s.minute,opening:counters.map(k=>s[k]),hours:Array(24).fill(0)}
}
function delta(s,d){
 const result={}
 for(let i=0;i<counters.length;i++)result[counters[i]]=s[counters[i]]-d.opening[i]
 return result
}
export function trackToday(s){
 const current=s.solarDay
 if(current&&(current.day!==s.days||!Number.isInteger(current.from)||current.from<0||current.from>s.minute||
   current.hours?.length!==24||current.opening?.length!==counters.length||
   !Array.isArray(current.hours)||!Array.isArray(current.opening)||
   !current.hours.every(x=>Number.isFinite(x)&&x>=0)||!current.opening.every((x,i)=>Number.isFinite(x)&&x<=s[counters[i]])))delete s.solarDay
 return (pvKwh)=>{
  if(s.solarDay?.day!==s.days)s.solarDay=start(s)
  s.solarDay.hours[Math.floor(s.minute/60)]+=pvKwh
 }
}
export function readToday(s){
 const d=s.solarDay?.day===s.days?s.solarDay:start(s)
 return {day:s.days,month:s.month,date:s.date,from:d.from,measured:s.minute>d.from,hours:d.hours,...delta(s,d)}
}
// Ring slots hold absolute day numbers so an absent day is never filled
// with an entry left over from an older month.
export function archiveToday(s){
 const d=s.solarDay
 if(!d||d.day!==s.days)return
 if(!Array.isArray(s.solarHistory)||s.solarHistory.length>30)s.solarHistory=[]
 s.solarHistory[s.days%30]={day:s.days,month:s.month,date:s.date,from:d.from,...delta(s,d)}
 delete s.solarDay
}
export function readPeriod(s,days){
 const today=readToday(s)
 const history=Array.from({length:days},(_,i)=>{
  const day=s.days-days+1+i
  if(day<0)return null
  if(day===s.days)return today.measured?today:null
  const row=s.solarHistory?.[day%30]
  return row?.day===day&&counters.every(key=>Number.isFinite(row[key])&&row[key]>=0)?row:null
 })
 const valid=history.filter(Boolean)
 const sums={history,measured:valid.length>0,days:valid.length,partial:valid.some(row=>row.from>0)}
 for(const key of counters)sums[key]=valid.reduce((sum,row)=>sum+row[key],0)
 return sums
}

// Compare equal, completed intervals only. Neither a partial commissioning
// day nor a gap imported from a previous save counts as zero generation.
export function yieldChange(s,days=1,end=s.days-1){
 if(![1,7].includes(days)||end>=s.days||end<2*days-1)return null
 let current=0,previous=0
 for(let i=0;i<2*days;i++){
  const day=end-i,entry=s.solarHistory?.[day%30]
  if(entry?.day!==day||entry.from!==0||!Number.isFinite(entry.ac)||entry.ac<0)return null
  if(i<days)current+=entry.ac
  else previous+=entry.ac
 }
 return {current,previous,difference:current-previous}
}
