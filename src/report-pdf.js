// Small, self-contained PDF 1.4 writer for the browser and the offline build.
// Widths in thousandths of an em from ReportLab's WinAnsi Helvetica metrics.
const widths=[[278,278,355,556,556,889,667,191,333,333,389,584,278,333,278,278,556,556,556,556,556,556,556,556,556,556,278,278,584,584,584,556,1015,667,667,722,722,667,611,778,722,278,500,667,556,833,722,778,667,778,722,667,611,722,667,944,667,667,611,278,278,278,469,556,333,556,556,500,556,556,278,556,556,222,222,500,222,833,556,556,556,556,333,500,278,556,500,722,500,500,500,334,260,334,584,350,556,350,222,556,333,1000,556,556,333,1000,667,333,1000,350,611,350,350,222,222,333,333,350,556,1000,333,1000,500,333,944,350,500,667,278,333,556,556,556,556,260,556,333,737,370,556,584,333,737,333,400,584,333,333,333,556,537,278,333,333,365,556,834,834,834,611,667,667,667,667,667,667,1000,722,667,667,667,667,278,278,278,278,722,722,778,778,778,778,778,584,778,722,722,722,722,667,667,611,556,556,556,556,556,556,889,500,556,556,556,556,278,278,278,278,556,556,556,556,556,556,556,584,611,556,556,556,556,500,556,500],[278,333,474,556,556,889,722,238,333,333,389,584,278,333,278,278,556,556,556,556,556,556,556,556,556,556,333,333,584,584,584,611,975,722,722,722,722,667,611,778,722,278,556,722,611,833,722,778,667,778,722,667,611,722,667,944,667,667,611,333,278,333,584,556,333,556,611,556,611,556,333,611,611,278,278,556,278,889,611,611,611,611,389,556,333,611,556,778,556,556,500,389,280,389,584,350,556,350,278,556,500,1000,556,556,333,1000,667,333,1000,350,611,350,350,278,278,500,500,350,556,1000,333,1000,556,333,944,350,500,667,278,333,556,556,556,556,280,556,333,737,370,556,584,333,737,333,400,584,333,333,333,611,556,278,333,333,365,556,834,834,834,611,722,722,722,722,722,722,1000,722,667,667,667,667,278,278,278,278,722,722,778,778,778,778,778,584,778,722,722,722,722,667,667,611,556,556,556,556,556,556,889,556,556,556,556,556,278,278,278,278,611,611,611,611,611,611,611,584,611,611,611,611,611,556,611,556]]
const special={'€':128,'–':150,'—':151,'…':133,'’':146,'•':149,'„':132,'“':147,'”':148}
const plain=value=>String(value??'').normalize('NFC').replace(/→/g,'->').replace(/−|‑|‐/g,'-').replace(/\s+/g,' ').trim()
const code=c=>special[c]??(c.charCodeAt(0)>=32&&c.charCodeAt(0)<=255?c.charCodeAt(0):63)
const encode=s=>Array.from(s,c=>{
 const x=code(c)
 return x>126?'\\'+x.toString(8).padStart(3,'0'):/[\\()]/.test(c)?'\\'+c:c
}).join('')
const number=x=>String(Math.round(x*100)/100)
const color=hex=>[0,2,4].map(i=>number(parseInt(hex.slice(i,i+2),16)/255)).join(' ')
export const measure=(s,size,bold=false)=>Array.from(s).reduce((sum,c)=>sum+widths[+bold][code(c)-32],0)*size/1000
export function wrap(value,limit,size=10,bold=false){
 const result=[]
 let line=''
 for(let word of plain(value).split(' ')){
  if(measure(line?line+' '+word:word,size,bold)>limit&&line){result.push(line);line=''}
  while(measure(word,size,bold)>limit&&word.length>1){
   let n=1
   while(n<word.length&&measure(word.slice(0,n+1),size,bold)<=limit)n++
   result.push(word.slice(0,n));word=word.slice(n)
  }
  line+=(line?' ':'')+word
 }
 return [...result,line]
}
const W=595,H=842
export function pdfDocument(){
 const pages=[]
 let output
 function page(){output=[];pages.push(output)}
 function rect(x,y,w,h,fill){
  if(w>0&&h>0)output.push(color(fill)+' rg '+[x,H-y-h,w,h].map(number).join(' ')+' re f')
 }
 // Paths remain vector graphics at print resolution. Clip only the drawing,
 // never the dimension labels or descriptions outside the plotting area.
 function path(points,stroke,width=.75,fill=''){
  if(points.length<2)return
  const ops=points.map(([x,y],i)=>number(x)+' '+number(H-y)+(i?' l':' m')).join(' ')
  output.push('q 1 J 1 j '+color(stroke)+' RG '+number(width)+' w '+
   (fill?color(fill)+' rg ':'')+ops+(fill?' h B':' S')+' Q')
 }
 function clip(x,y,w,h,draw){
  output.push('q '+[x,H-y-h,w,h].map(number).join(' ')+' re W n')
  draw()
  output.push('Q')
 }
 // x and y are expressed in points from the upper left. y is a baseline.
 function text(x,y,value,size=10,bold=false,fill='122F41',align='left',max=Infinity){
  const s=plain(value),width=measure(s,size,bold)
  if(width>max)size*=max/width
  const dx=align==='right'?1:align==='center'?.5:0
  output.push('BT /'+(bold?'FB':'FR')+' '+number(size)+' Tf '+color(fill)+' rg '+
   number(x-dx*measure(s,size,bold))+' '+number(H-y)+' Td ('+encode(s)+') Tj ET')
 }
 function finish(title,comment=''){
  const refs=pages.map((_,i)=>6+i*2+' 0 R')
  const objects=['<< /Type /Catalog /Pages 2 0 R >>',
   '<< /Type /Pages /Count '+pages.length+' /Kids ['+refs.join(' ')+'] >>',
   ...['Helvetica','Helvetica-Bold'].map(name=>'<< /Type /Font /Subtype /Type1 /BaseFont /'+name+' /Encoding /WinAnsiEncoding >>'),
   '<< /Title ('+encode(title)+') /Author (Mini Power) /Creator (Mini Power Solaranlage Simulator 2027) >>']
  pages.forEach((commands,i)=>{
   const data=commands.join('\n')+'\n'
   objects.push('<< /Type /Page /Parent 2 0 R /MediaBox [0 0 '+W+' '+H+'] /Resources << /Font << /FR 3 0 R /FB 4 0 R >> >> /Contents '+(7+i*2)+' 0 R >>',
    '<< /Length '+data.length+' >>\nstream\n'+data+'endstream')
  })
  // Every non-ASCII byte above was escaped in octal, so offsets equal byte lengths.
  let doc='%PDF-1.4\n'
  const offsets=[]
  objects.forEach((obj,i)=>{
   offsets.push(doc.length)
   doc+=(i+1)+' 0 obj\n'+obj+'\nendobj\n'
  })
  // Keep the xref offset byte-exact and leave every indirect object in place.
  if(comment){
   if(!/^[\x20-\x7e]+$/.test(comment))throw Error('Expected one ASCII PDF comment')
   doc+='%'+comment+'\n'
  }
  const start=doc.length
  doc+='xref\n0 '+(objects.length+1)+'\n0000000000 65535 f \n'+
   offsets.map(offset=>String(offset).padStart(10,'0')+' 00000 n \n').join('')+
   'trailer\n<< /Size '+(objects.length+1)+' /Root 1 0 R /Info 5 0 R >>\nstartxref\n'+start+'\n%%EOF\n'
  return new TextEncoder().encode(doc)
 }
 return {page,rect,path,clip,text,finish,get count(){return pages.length},select(i){output=pages[i]}}
}
