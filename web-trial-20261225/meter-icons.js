// Front elevations for the 68 x 75 handover diagram. No terminal wiring
// or invented readings. A shared housing has the same icon in each kit.
export function meterIcon(key,on){
 const ink='#192126',black='#0c1115',coal='#364048',grey='#879295',white='#e5e9e9',paper='#fafafa'
 const light=on?'#63edc7':'#637078',blue='#169fdb',green='#368158'
 const rect=(x,y,w,h,c,r=0)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+c+'"/>'
 const dot=(x,y,r,c)=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+c+'"/>'
 const path=(d,c,w=1)=>'<path d="'+d+'" stroke="'+c+'" stroke-width="'+w+'" stroke-linecap="round" fill="none"/>'
 const repeat=(n,draw)=>Array.from({length:n},(_,i)=>draw(i)).join('')
 const screws=(x,y,n,pitch)=>repeat(n,i=>dot(x+pitch*i,y,2,ink)+path('M'+(x+pitch*i-1)+' '+y+'h2',grey))
 const jack=x=>rect(x-4,1,8,12,grey,1)+repeat(6,i=>rect(x-3+i*1.1,2,.66,4,'#e7c37a'))
 const word=(x,y,w,c)=>rect(x-w*.5,y,w,1.8,c,.5)
 const logo=(x,y)=>dot(x-2,y,2.1,white)+dot(x+2,y,2.1,white)+dot(x-2,y,1.3,ink)+dot(x+2,y,1.3,ink)+word(x,y+3,14,white)
 if(key==='shelly')return rect(23,1,22,73,white,11)+rect(24,15,20,45,paper,10)+
  rect(31,21,6,2,light,.75)+rect(31,52,6,2,on?'#ae5348':grey,.75)
 if(['pro','pro400','pro63','efpro','em50'].includes(key)){
  const em=key==='em50'
  return rect(26,0,16,75,white,1.5)+rect(27,1,14,7,green)+screws(31,4,2,6)+
   (em?rect(28,11,12,7,'#c7cece'):rect(27,10,14,7,green)+screws(31,13,2,6))+
   rect(26,20,16,35,paper,1.5)+repeat(em?5:4,i=>{
    const y=23+i*3.1+(i===3&&!em?3.1:0)
    return word(32,y-.9,6,coal)+dot(38,y,1,light)
   })+word(34,40,10,ink)+dot(34,48,2.6,grey)+dot(34,48,2,white)+
   rect(27,58,14,7,ink)+rect(33.3,58,1.4,7,white)+rect(27,67,14,7,em?'#286f9b':ink)+
   (em?screws(31,70,2,6):rect(33.3,67,1.4,7,white))
 }
 if(key==='ep1'){
  const facets=(x,y,w)=>repeat(4,i=>'<g transform="translate('+x+' '+(y+i*14)+')">'+
    '<path d="M0 0h'+w+'L'+w/2+' 7Z" fill="#55606b"/><path d="M0 14h'+w+'L'+w/2+' 7Z" fill="#404950"/></g>')
  return rect(4,8,60,61,ink,5)+rect(21,5,26,64,coal,3)+facets(6,10,15)+facets(23,8,22)+facets(47,10,15)
 }
 if(key==='tracker'||key==='ir'){
  const first=key==='tracker',x=first?12:7,y=first?5:10
  const shell=first?'<path d="'+(on?'M12 5h24a20 20 0 0 1 20 20v45H12Z':'M56 5H32a20 20 0 0 0-20 20v45h44Z')+'" fill="#244e99"/>':
   rect(x,y,68-2*x,75-2*y,ink,4)
  return shell+(on?word(34,first?23:29,18,grey)+(first?rect(17,31,34,8,'#e29d3c'):'')+
   word(34,first?34:44,24,white)+rect(27,first?67:62,14,3,black,1):
   dot(34,first?28:37,first?20:24,first?'#365da6':coal)+dot(29,first?28:37,3,black)+dot(39,first?28:37,3,black))
 }
 if(key==='wizard'||key==='efp1'){
  const eco=key==='efp1',c=eco?ink:white
  return jack(34)+rect(31,13,6,32,c)+dot(34,55,19,c)+
   (eco?rect(27,32,14,9,c,2)+word(34,35,10,white)+dot(34,55,13,black)+dot(34,55,12,coal)+
     dot(34,55,2.5,ink)+rect(33.3,45,1.4,4,light):path('M29 64a10.5 10.5 0 1 1 10 0',light,1.5))
 }
 if(key==='d0'||key==='p1')return rect(7,0,27,69,white,7)+rect(8,1,25,67,black,6)+
  dot(20.5,48,1.3,light)+logo(20.5,54)+path('M20.5 68v1q0 5 6 5h19q6 0 6-7V13',white,2)+
  (key==='p1'?jack(51.5):dot(51.5,18,10,white)+dot(49,18,1.7,ink)+dot(54,18,1.7,ink))
 if(key==='tibber')return rect(20.5,0,27,75,coal,13.5)+dot(34,13.5,11.4,ink)+dot(34,13.5,10,coal)+
  word(34,13,12,ink)+dot(34,24,1.2,light)
 if(['yds','dtsu71','dhsu'].includes(key)){
  const ly=key==='dtsu71',yds=key==='yds',accent=ly?'#225293':blue
  return rect(7,0,54,75,white,2)+(ly?repeat(11,i=>rect(10+i*4.5,2,3,71,'#c5cace',1)):
   screws(17,7,4,11.3)+rect(19,58,30,6,yds?green:grey)+screws(21.4,61,8,3.6)+
    repeat(4,i=>rect(20+i*7,67,6,4,yds?['#debb55',green,'#bd5054',grey][i]:white)))+
   rect(6,20,56,35,paper,1)+rect(8,22,52,2.4,accent)+rect(18,28,37,12,on?'#94b1a3':'#405245',1)+
   dot(22,47,1.2,light)+repeat(3,i=>yds?rect(28+i*10,44,7,5,accent,1):dot(31+i*10,46.6,3,accent)+(ly?dot(31+i*10,46.6,2,paper):''))
 }
 if(key==='hmeter'||key==='hit'){
  const hit=key==='hit'
  return rect(27,hit?12:0,14,hit?63:75,white,1)+(hit?rect(29,0,8,13,green):dot(32,14,2.5,grey))+
   rect(27,hit?28:19,14,hit?31:37,paper)+rect(28,hit?30:21,12,hit?2:4,'#32528b')+
   repeat(3,i=>rect(35,(hit?37:33)+i*(hit?6:3.5),3,1.8,light))+(hit?'':dot(32,49,2.7,grey))
 }
 if(key==='ct')return rect(19,0,30,75,white,2)+screws(24,7,4,6.6)+rect(20,19,28,37,ink,2)+
  logo(29,26)+dot(41,28,3,white)+repeat(3,i=>dot(26+i*8,43,1.4,light)+rect(24+i*8,68,4,3,coal))
 if(key==='dual')return rect(25,1,18,73,coal,1.5)+rect(26,20,16,35,black,2)+word(34,22,12,white)+
  dot(32,14,2.2,'#b89961')+repeat(3,i=>dot(30,30+i*5,1.2,light))+rect(31,46,6,4,grey,1)
 if(key==='anker'||key==='ef'){
  const first=key==='anker'
  return rect(20,0,28,75,coal,1)+rect(first?23:38,1,6,15,black,3)+screws(first?35:25,6,2,6)+
   rect(21,19,26,37,black,2)+(first?word(34,24,13,white)+word(34,27,10,grey)+
    repeat(3,i=>rect(25+i*4,44,2,2,light,.4))+dot(41,45,2.5,grey)+
    repeat(5,i=>path('M'+(21+i*4)+' 65l6 -6',grey,.75))+screws(25,70,4,6):
    rect(24,28,2,14,white)+repeat(3,i=>dot(40,28+i*5,1.1,light))+rect(39,44,2,4,grey)+screws(25,69,4,6))
 }
 if(key==='satellite')return rect(2,20,64,35,coal,8)+rect(5,23,58,12,black,6)+word(34,39,20,white)+
  repeat(3,i=>dot(11,26+i*3,1,light))+dot(59,29,3.5,grey)
 return ''
}
