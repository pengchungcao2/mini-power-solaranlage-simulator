// Standalone artwork for the game's Steam store and library. No game screenshots are modified.
const { createCanvas, GlobalFonts } = require('@napi-rs/canvas')
const { readFileSync, mkdirSync, writeFileSync }=require('node:fs')
const { join }=require('node:path')
const root=process.argv[2]
if(!root) throw new Error('Supply the output folder')
mkdirSync(root,{recursive:true})
GlobalFonts.register(readFileSync(join(__dirname,'../../UE5/Content/Solarwerk/Fonts/BarlowCondensed-BoldItalic.ttf')),'Display')
const sizes={Header:[920,430],Small:[462,174],Main:[1232,706],Vertical:[748,896],'Library-Capsule':[600,900],'Library-Header':[920,430],'Library-Hero':[3840,1240],'Library-Logo':[1280,538]}
for (const [name,[W,H]] of Object.entries(sizes)) {
 const canvas=createCanvas(W,H),g=canvas.getContext('2d')
 const tall=W<H,hero=name==='Library-Hero',tiny=name==='Small',logo=name==='Library-Logo'
 let seed=903
 const rand=()=>((seed=seed*16807%2147483647)/2147483647)
 function grad(x,y,u,v,...colors){const f=g.createLinearGradient(x,y,u,v);colors.forEach((c,i)=>f.addColorStop(i/(colors.length-1),c));return f}
 function path(c,a,width=0){
  g.beginPath()
  a.forEach(([x,y],i)=>i?g.lineTo(x,y):g.moveTo(x,y))
  if(width){g.strokeStyle=c;g.lineWidth=width;g.stroke()}else{g.fillStyle=c;g.closePath();g.fill()}
 }
 function box(c,x,y,w,h){g.fillStyle=c;g.fillRect(x,y,w,h)}
 function disc(c,x,y,r){g.fillStyle=c;g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.fill()}
 // Set letters to their true ink box for consistent small capsule spacing.
 function title(x,y,w){
  g.save();g.translate(x,y);g.scale(w/1000,w/1000);g.font='italic 700 225px Display'
  function ink(str,x,y,width,height,fill){
   const b=g.measureText(str)
   g.save();g.translate(x,y)
   g.scale(width/(b.actualBoundingBoxLeft+b.actualBoundingBoxRight),height/(b.actualBoundingBoxAscent+b.actualBoundingBoxDescent))
   g.fillStyle=fill;g.fillText(str,b.actualBoundingBoxLeft,b.actualBoundingBoxAscent);g.restore()
  }
  g.shadowColor='#031527cc';g.shadowBlur=.018*w;g.shadowOffsetY=.008*w
  ink('SOLARANLAGE',24,10,961,187,'#fff')
  ink('SIMULATOR',6,216,736,187,'#fff')
  path('#34d4ff',[[791,221],[980,221],[949,398],[760,398]])
  g.shadowColor='transparent'
  ink('2027',785,252,174,113,'#09233d')
  g.restore()
 }
 if(logo)title(18,9,W-36)
 else{
  // Regional alpine skyline and three distinct layers of forest.
  const k=tall?W/810:H/680
  g.save();g.scale(k,k)
  const w=W/k,h=H/k,sy=tall?h*.508:h*.28,sx=tall?w*.72:w*.725
  box(grad(0,0,0,sy+215,'#042446','#076caa','#60c8e8','#f8eff0'),0,0,w,h)
  const bloom=g.createRadialGradient(sx,sy,7,sx,sy,316)
  bloom.addColorStop(0,'#fffae5');bloom.addColorStop(.24,'#ffe689bd');bloom.addColorStop(.58,'#ffd68845');bloom.addColorStop(1,'#ffd68800')
  disc(bloom,sx,sy,316)
  for(const r of [160,182,251]){
   g.beginPath();g.arc(sx,sy,r,0,Math.PI*2);g.strokeStyle='#fff9ce48';g.lineWidth=1.6;g.stroke()
  }
  disc('#fffdeb',sx,sy,66)
  for(let i=0;i<16;i++){
   const x=rand()*w,y=sy+rand()*67-93,l=20+rand()*143
   path('#f7f6d73a',[[x,y],[x+l,y-5],[x+l*1.3,y],[x+.25*l,y+2]])
  }
  const ridge=sy+128
  for(let x=-110;x<w+150;x+=85+rand()*138){
   const y=ridge-117*rand()-10
   path('#68a8c8',[[x-241,ridge+80],[x-59,y+37],[x,y],[x+169,ridge+78]])
   path('#d7edf0',[[x-66,y+44],[x,y],[x+52,y+Math.max(28,(ridge+78-y)*.31)],[x+3,y+22],[x-8,y+30],[x-13,y+20]])
  }
  function pine(x,y,f,c){
   path(c,[[x,y-f],[x-f*.13,y-f*.61],[x-f*.08,y-f*.62],[x-f*.19,y-f*.36],[x-f*.1,y-f*.39],[x-f*.22,y],[x+f*.23,y],[x+f*.1,y-f*.38],[x+f*.19,y-f*.36],[x+f*.08,y-f*.62],[x+f*.13,y-f*.61]])
  }
  for(let j=0;j<3;j++){
   const c=['#408aaa','#246d83','#16495b'][j]
   let lines=[]
   for(let x=-12;x<w+16;x+=5){
    const y=ridge+15+j*41-48*Math.sin((x+j*80)/163)-21*Math.cos(x/62)
    lines.push([x,y])
    pine(x,y+5,Math.abs(rand()*12*(j+1))+11,c)
   }
   path(c,[...lines,[w,h],[0,h]])
  }
  for(let t=0;t<27;t++)pine(w*rand(),h+45,h-sy-295+Math.abs(rand()*115),'#0a3846')
  // Project the roof, glazing, metal rails and cell wiring from one plane.
  g.save()
  const scale=tall?1.18:hero?1.13:tiny?1.14:1
  g.translate(tall?w*.16:hero?w*.558:w*.54,tall?sy+172:sy+101)
  g.scale(scale,scale)
  const pt=(a,b)=>[a*795-b*199+a*b*65,-147*a+282*b+a*b*48]
  function quad(c,x,y,l,t){path(c,[pt(x,y),pt(x+l,y),pt(x+l,y+t),pt(x,y+t)])}
  path('#407897',[[0,0],[-486,356],[-486,980],[-199,980],[-199,282]])
  path(grad(0,253,26,470,'#724332','#eca75c','#ffe2ac'),[[-199,282],[661,183],[661,1090],[-199,1090]])
  for(let q=0;q<7;q++){
   const x=-130+q*111,y=341-13*q
   path('#72372b',[[x-7,y],[x+78,y-11],[x+78,y+170],[x-7,y+180]])
   path('#013652',[[x,y+6],[x+70,y-2],[x+70,y+151],[x,y+159]])
   path('#3e95b4',[[x,y+6],[x+70,y-2],[x,y+71]])
   box('#f0d7b6',x+33,y+2,5,158)
  }
  path('#1e4155',[[0,-2],[-530,329],[-199,302]])
  path('#eb9855',[[0,-7],[-512,307],[-524,339],[4,12]])
  quad('#61372e',0,0,1.14,1.08)
  quad(grad(0,0,170,290,'#ffd171','#c75730','#9f3c27'),0,0,1.14,1)
  for(let j=0;j<12;j++) for(let i=0;i<64;i++){
   quad(['#ed874d','#b84627','#d65529','#e67233'][Math.floor(rand()*4)],i/56,j/12,.0172,.081)
   quad('#fa985486',i/56,j/12,.005,.081)
  }
  for(const y of [.12,.465,.52,.86])quad('#122239',.046,y,1,.047)
  for(let j=0;j<2;j++)for(let i=0;i<5;i++){
   const a=.063+i*.218,b=.059+j*.443
   quad('#05213c',a-.005,b+.025,.222,.452)
   quad('#c1e3ef',a,b,.215,.435)
   quad(grad(...pt(a,b+.42),...pt(a+.09,b),'#061b36','#0a4376','#0b2949'),a+.0025,b+.006,.21,.422)
   for(let p=1;p<12;p++)path('#6abff185',[pt(a+.003+p*.0174,b+.006),pt(a+.003+p*.0174,b+.427)],p===6?2:.78)
   for(let p=1;p<6;p++)path('#80caff9f',[pt(a+.003,b+.006+p*.0702),pt(a+.213,b+.006+p*.0702)],1.06)
   path('#abecff55',[pt(a+.003,b+.006),pt(a+.21,b+.006)],1.7)
  }
  path(grad(115,120,225,230,'#b8e4ff00','#a9d8ff3b'),[pt(.063,.06),pt(.22,.06),pt(.5,.94),pt(.34,.94)])
  path('#91daff24',[pt(.26,.06),pt(.3,.06),pt(.58,.94),pt(.54,.94)])
  quad('#ffb961',0,0,1.14,.017)
  quad('#ffaf60',0,.991,1.14,.017)
  quad('#122e42',-.003,1.035,1.145,.044)
  const [rx,ry]=pt(.182,.06)
  const glint=g.createRadialGradient(rx,ry,1,rx,ry,74)
  glint.addColorStop(0,'#fffce7');glint.addColorStop(.25,'#ffc980a0');glint.addColorStop(1,'#ffca9000')
  disc(glint,rx,ry,74)
  path('#ffffe9',[[rx-72,ry+12],[rx-5,ry-3],[rx+6,ry-44],[rx+4,ry-3],[rx+75,ry-13],[rx+4,ry+3],[rx-6,ry+39],[rx-4,ry+3]])
  g.restore()
  if(!hero&&!tall)box(grad(0,0,w*.71,0,'#001c35','#052949ec','#06416f90','#071b3200'),0,0,w,h)
  if(tall)box(grad(0,0,0,h*.5,'#001c35ee','#052949aa','#071b3200'),0,0,w,h)
  g.restore()
  if(tall)title(W*.057,H*.071,W*.885)
  else if(!hero){
   const width=tiny?W*.62:W*.56
   title(W*.039,(H-.414*width)/2,width)
  }
 }
 writeFileSync(join(root,name+'.png'),canvas.toBuffer('image/png'))
}
