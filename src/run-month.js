import {operationMonthDays,operationYear} from './operation.js'

// Keep the target in game time. Saving, a frame drop or an interruption for
// service must not restart a full month or skip the household's energy use.
const timestamp=s=>s.days*1440+s.minute
export function startMonth(s){
 if(s.monthRun||s.retrofitting||s.view!=='outside')return false
 const month=(s.month+1)%12,year=operationYear(s)+(month===0?1:0)
 const date=Math.min(s.date,operationMonthDays(s,month,year))
 const start=timestamp(s),days=operationMonthDays(s)-s.date+date
 s.monthRun={start,end:start+days*1440,month,date,paused:!!s.paused}
 s.paused=false
 return true
}
export function stopMonth(s){
 if(!s.monthRun)return
 s.paused=s.monthRun.paused
 delete s.monthRun
}
export function runMonthFrame(s,meter){
 const run=s.monthRun
 if(!run||s.retrofitting)return
 // At most a day per frame, yielding sooner on a slow device.
 const now=timestamp(s),until=Math.min(run.end,now+1440),budget=performance.now()+7
 s.paused=false
 while(timestamp(s)<until&&!s.paused){
  meter.advance(Math.min(180,until-timestamp(s)))
  if(performance.now()>=budget)break
 }
 if(timestamp(s)>=run.end)stopMonth(s)
}
