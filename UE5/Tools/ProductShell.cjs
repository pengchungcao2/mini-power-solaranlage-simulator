// From a VS x64 developer prompt (or a POSIX shell with a C++20 compiler):
// node UE5/Tools/ProductShell.cjs path/to/masse.csv [--update] [--trace]
// --trace reports the six shell extremes as source lines in Y-/Y+/X-/X+/Z-/Z+ order.
// No game executable, image decoder or manufacturer reference table required.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {execFileSync}=require('node:child_process');
const {createHash}=require('node:crypto');
const assert=require('node:assert/strict');
const src=path.resolve(__dirname,'../Source/Solarwerk');
const csv=process.argv[2];
assert(csv && !csv.startsWith('--'),'Expected path to masse.csv');
const columns='gehaeuse_breite_mm,gehaeuse_tiefe_mm,gehaeuse_hoehe_mm';

// Positive selection of drawing statements in the production painters.
// Keep fixed skins, doors, bevels, panel laminate/frame and cooling ribs.
// Do not mark call sites for labels/LEDs, keys, ports, mating contacts,
// side handles, hangers, wiring, antennae, feet, junction boxes or racks.
// A scoped mark also applies to the nested blocks/corners of a rounded Case.
// Each number is a source line at the reviewed revision, never a dimension.
const shell={
  Art:'1742 1757 1764 1775-1788 1795', // panels, before junctions and pigtails
  Devices:[
    '168-192 199-200 208-217', // STREAM door, shoulder, console, heat sink
    '247-254 297-310 327-329 345-346 348-351 356 363-370 374', // expansion cases
    '815-817 824-829 879-882 887-889 914-917 928 962-964 971 979', // trial stores
    '1072-1079 1084-1087 1102-1103 1166-1168 1171 1218 1220 1223-1224', // E1/C1 and SUN
    '1276-1277 1322-1323 1390-1401 1406-1410 1419 1425 1434 1443', // HIT store, Ultra, SOLIX
    '1537 1551-1553 1560 1593-1603 1605-1606 1610-1613 1631-1632 1636 1640 1643',
    '1698 1701-1709 1788 1808-1810 1815-1820 1827-1828 1835-1836 1849-1853 1859' // NEP + HMS
  ].join(' '),
  MaxArt:'77-82 87-94 105 147 152 162 180-181', // separate feet and dock contacts
  HitG3:'7-19 35-37',
  SideStorage:'10-18 35 75-80 85',
  LabCabinets:[
    '48-49 51 57 83 87-90 115-116 126-127', // VENUS, SolarFlow incl. AB2000X, HiBattery 1920
    '140-141 144 152-160 183-191 200 243 248-249 281 301', // including both Maxxisun halves
    '309-322 333-339 367 389-392 407-409 443-444' // SB generation 1/2, AB packs, controller
  ].join(' '),
  TrialMicro:'9 30-31 42-45 48 85-93 97-104 117-119 122-123', // Deye has a separate external relay
  ACStorage:'48-50 55 64-68 78 86-89 100 109 122 131',
  ParkArt:'127 135-143 172-180 192-199 211-222 225 229-232 237-244 247'
};
const files=new Map();
// Catch statement drift within a painter, even if a line now draws a
// different Block and its outer bounds happen to be unchanged. Numeric
// dimensions and colours may change without reclassifying the part.
const reviewed={
  Art:'5465e164c0e67152', Devices:'93ea81c2271e4e06', MaxArt:'575ad3a9c6ee700b',
  HitG3:'a69f8e3d6df1874a', SideStorage:'20721799817964de', LabCabinets:'4bdb7d4598b58f58',
  TrialMicro:'e34b99183ef03fad', ACStorage:'97e5209316dfae01', ParkArt:'0b6b164b4067f870'
};
const call=/\b(?:Plate|Case|Cap|Shell|Block|Beam|Disk|Part|Box|PressedSheet)\(/g;
function read(name) {
  if(files.has(name))return files.get(name);
  const filename='Solar'+name+(name==='Art'?'.cpp':'.inl');
  const lines=fs.readFileSync(path.join(src,filename),'utf8').split(/\r?\n/);
  const landmarks=name==='Art'?[[38,'namespace solarpaint'],[52,'FVector P(solar::V A)'],
      [827,'void Box(double'],[1725,'void Panel(const solar::Build&']]:
    name==='Devices'?[[154,'static FVector StreamSocket'],[462,'void DeviceBody('],[651,'const double Span=Hybrid',-1],
      [769,'if(const auto* TrialModel='],[808,'#include "SolarLabCabinets.inl"'],[1031,'auto BottomFan='],
      [1223,'Cap(-9.45,0.,33.'],[1250,'Block(-3.78,0.,10.55'],[1427,'constexpr double StripWidth='],
      [1432,'Plane(Base,A,Y,StripWidth']]:[];
  const shifts=landmarks.map(([ref,anchor,delta=0])=>{
    const index=lines.findIndex(line=>line.trim().startsWith(anchor));
    assert(index>=0,'Missing anchor '+anchor);
    return [ref,index+1+delta-ref];
  });
  lines.atRef=n=>n+(shifts.findLast(([ref])=>n>=ref)?.[1]||0);
  const statements=[];
  for(const entry of (shell[name]||'').split(' ').filter(Boolean)){
    const [a,b=a]=entry.split('-').map(v=>lines.atRef(Number(v)));
    let found=0;
    for(let n=a;n<=b;n++){
      if(lines[n-1].trim().startsWith('//'))continue;
      if(lines[n-1].match(call))statements.push(lines[n-1].replace(/\s+/g,'').replace(/0x[0-9a-f]+|[.\d]+/gi,'#'));
      lines[n-1]=lines[n-1].replace(call,token=>{
        found++;
        return 'Scope{role,"'+filename+':'+n+'"},'+token;
      });
    }
    assert(found,'Review drawing sites in '+filename+':'+entry);
  }
  if(shell[name]){
    const signature=createHash('sha256').update(statements.join('\n')).digest('hex').slice(0,16);
    assert.equal(signature,reviewed[name],'Check housing selection in '+filename+' before refreshing its signature');
  }
  files.set(name,lines);
  return lines;
}
function part(name,a,b){
  const lines=read(name);
  return lines.slice(lines.atRef(a)-1,b===undefined?undefined:lines.atRef(b)).join('\n')+'\n';
}
function generate(){
  const original=part('ProductPainter',1);
  function extract(first,last){
    const from=original.indexOf(first),to=original.indexOf(last,from+1);
    assert(from!==-1 && to>from,'Portrait assembly changed: '+first);
    return original.slice(from,to);
  }
  // Omitted blocks require the interactive game, a commissioned stand,
  // optimizer, wired roof or harness. None occurs in the loose portrait.
  const body=[
    part('Art',38,52),'FQuat Tilt(double pitch){return FQuat(FVector::RightVector,-pitch*solar::rad);} }',
    'struct FSolarPainter: FSolarPainterBase {',
    'explicit FSolarPainter(ASolarSet& s):FSolarPainterBase{s}{}',
    'using FSolixPort=solar::routing::SolixPort;',
    part('Art',827,842),part('Art',1725,1850),'std::abort();',part('Art',1852,1876),
    'if(Routed)std::abort();',part('Art',1897,1909),
    part('Micro',4,122),part('Devices',3,21),part('Devices',154,450),
    part('MaxArt',6,15),part('MaxArt',65),part('ACStorage',3,147),
    part('Devices',462,651),'if(G)std::abort();',part('Devices',769,1922),
    part('ParkArt',117,262),'};',
    'bool replay(ASolarSet& Stage,int Source,int Id,int Variant,Extents& all,Extents& body){',
    extract('FSolarPainter Painter(Stage);','Painter.Flush();').replaceAll('MakeUnique<','std::make_unique<'),
    'for(const auto& item:Stage.pieces){ const auto C=item.center;',
    extract('if(Source>=5','TInlineComponentArray'),extract('bool Keep=false;','if(!Keep &&'),
    'if(!Keep)continue;} all.add(item); if(item.role)body.add(item); }return true;}'
  ].join('\n');
  return body.replace(/#include "Solar(\w+)\.inl"/g,(_,name)=>part(name,1));
}
function execute(){
  const out=fs.mkdtempSync(path.join(os.tmpdir(),'solar-shell-'));
  const cpp=path.join(__dirname,'ProductShell.cpp');
  const win=process.platform==='win32';
  const exe=path.join(out,win?'shell.exe':'shell');
  const flags=win?['/nologo','/std:c++20','/EHsc','/bigobj','/utf-8','/permissive-','/I'+src,'/I'+out,cpp,'/Fe:'+exe]:
    ['-std=c++20','-I'+src,'-I'+out,cpp,'-o',exe];
  try{
    fs.writeFileSync(path.join(out,'ProductCalls.inc'),generate());
    execFileSync(win?'cl.exe':(process.env.CXX||'c++'),flags,{cwd:out,stdio:'inherit'});
    return execFileSync(exe,[],{cwd:out,encoding:'utf8'}).trim().split(/\r?\n/);
  }finally{fs.rmSync(out,{force:true,recursive:true});}
}
const result=execute();
const raw=fs.readFileSync(csv,'utf8');
const lines=raw.trimEnd().split(/\r?\n/);
assert.equal(lines.length,result.length+1,'Expected a complete portrait table');
const header='nr,key,modell,breite_mm,tiefe_mm,hoehe_mm,instanzen,mittag,abend';
assert([header,header+','+columns].includes(lines[0]),'Check CSV schema');
lines[0]=header+','+columns;
let issues=0,all=0,included=0,maxDelta=0;
for(const [i,row] of result.entries()){
  const [key,count,w,d,h,n,bw,bd,bh,...edges]=row.split(',');
  const m=lines[i+1].split(',');
  const original=[+m[3],+m[4],+m[5]];
  const measured=[+w,+d,+h];
  const sizes=[+bw,+bd,+bh];
  assert(m.length===(raw.startsWith(header+',')?12:9) && m[1]===key && +m[0]===i+1,'Unexpected row: '+key);
  assert(+n>0 && +n<=+count && sizes.every((v,k)=>v>0 && v<=measured[k]+.0001),'Bad shell '+key);
  const delta=Math.max(...measured.map((v,k)=>Math.abs(v-original[k])));
  maxDelta=Math.max(maxDelta,delta);
  // The UE table is rounded to .01 mm. Allow the last half digit plus
  // 0.0001 mm for per-instance transform storage in the engine.
  if(+count!==+m[6] || !Number.isFinite(delta) || delta>.0051){
    console.error('UE mismatch',row,'expected',m.slice(3,7).join(','));
    issues++;
  }
  all+=+count;included+=+n;
  lines[i+1]=[...m.slice(0,9),...sizes.map(v=>v.toFixed(2))].join(',');
  if(process.argv.includes('--trace'))console.log(key,n+'/'+count,edges.join(' '));
}
assert.equal(issues,0,'Reconcile the full UE model before publishing shell measurements');
const updated=lines.join(raw.includes('\r\n')?'\r\n':'\n')+raw.slice(raw.trimEnd().length);
if(process.argv.includes('--update'))fs.writeFileSync(csv,updated);
else assert(updated===raw,'Shell columns stale or absent. Use --update to refresh.');
console.log(result.length+' products, '+all+' instances, '+included+' housing instances. Maximum UE delta '+maxDelta.toFixed(6)+' mm.');
