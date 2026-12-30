// node UE5/Tools/ProductReferences.cjs <produkte directory> [--verify]
// Verify the original PNGs or the published JPGs listed in masse.csv.
// Read references from this checkout only. Never substitute reference numbers
// for the instance measurements written by the Unreal capture pass.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const root = path.resolve(__dirname, '../..');
const out = process.argv[2];
if (!out) throw Error('Expected the product capture directory');
const cache = new Map();
const ue = name => 'UE5/Source/Solarwerk/Solar' + name;
const web = name => 'src/' + name + '.js';
function lines(file) {
  if (!cache.has(file)) cache.set(file, fs.readFileSync(path.join(root, file), 'utf8').split(/\r?\n/));
  return cache.get(file);
}
function locate(file, anchor, count = 1) {
  const src = lines(file);
  const pos = src.findIndex(line => line.includes(anchor));
  assert(pos >= 0, 'Missing reference ' + file + ' / ' + anchor);
  const text = src.slice(pos, pos + count).map(s => s.trim().replace(/^\/\/\s*/, '')).join(' ');
  return {ref:file + ':' + (pos+1) + (count > 1 ? '-' + (pos+count) : ''), text};
}
const items = lines(ue('ProductList.inl')).filter(l => l.startsWith('{')).map(line => {
  const [type,id,variant,key,name] = JSON.parse('[' + line.slice(1,-2) + ']');
  return {type,id,variant,key,name};
});
assert.equal(new Set(items.map(x => x.key)).size,items.length);
const models = lines(ue('LabModels.h')).filter(l => /^\s*\{"/.test(l));
const base = web('lab-hardware-models'), advanced = web('lab-advanced-models');
const refs = new Map(), remarks = new Map(), notes = new Map();
function put(keys, values, evidence, file, anchor) {
  const src = locate(file, anchor).ref;
  for (const key of keys.split(' ')) refs.set(key,{values,evidence,src});
}
function note(keys, file, anchor, count=1) {
  const src=locate(file, anchor, count);
  for (const key of keys.split(' ')) {
    if(!remarks.has(key)) remarks.set(key,[]);
    remarks.get(key).push(src);
  }
}
function hint(keys,text) {
  for (const key of keys.split(' ')) notes.set(key,text);
}
const round=v=>Math.round(v*1000)/1000;
const whd=(arr, factor=1)=>[arr[0],arr[2],arr[1]].map(n=>round(Number(n)*factor));
// The comment may use W/H/D or W/D/H. Normalize to Width, Depth, Height.
function quoted(keys, file, anchor, factor, order='whd') {
  const text=locate(file,anchor).text;
  const m=text.match(/([\d.]+)\s*[×x]\s*([\d.]+)\s*[×x]\s*([\d.]+)\s*(?:mm|cm)/);
  assert(m,'Missing dimension triple ' + text);
  const v=m.slice(1).map(n=>round(Number(n)*factor));
  put(keys,order==='whd'?whd(v):v,'注释明列尺寸',file,anchor);
}
const data='代码中的外壳参考值';
for(const {type,id,key} of items) {
  if(type===4 && !['maxxiccuv2','maxxicharge5v2','hallhyper2000','pvhub1200','pvhub2000','ab1000','ab2000'].includes(key)){
    const row=models[id].trim();
    assert(row.startsWith('{"'+key+'",'),key+' trial ID changed');
    const stacked=['venusd','sf1600acplus'].includes(key);
    put(key,whd(row.split(',').slice(6,9).map(parseFloat),10),stacked?'组合件外廓估算':'试验台厂家资料表',ue('LabModels.h'),row);
    note(key,ue('LabModels.h'),'Dimensions from the manufacturers');
  }
  if(['sb3pro','sb4pro','bp1600','bp2700','bp5000','hb4020x','hb4020s','ab3000x','ab3000l',
      'ab1000','ab2000','streamultra','sxt500','sxt500pro','sxtb500','sf2400ac','sf2400acplus',
      'sf2400pro','sf800pro2','hallhyper2000','pvhub1200','pvhub2000','sbmax','sbmaxac'].includes(key)){
    const file=key.startsWith('sbmax')?web('solarbank-max'):['hallhyper2000','pvhub1200','pvhub2000'].includes(key)?advanced:base;
    const k=key+':[';
    const numbers=locate(file,k).text.split(k)[1].split(']')[0].split(',');
    put(key,whd(numbers,1000),data,file,k);
  }
}
for(const [key,file,name] of [
  ['stream5000','stream5000','streamCase'],['stream5000pack','stream5000','streamExpansion'],
  ['streamac5000','stream5000','streamACCase'],['hb4020ac','storage-terminals','hiBatterySize']]){
  const anchor=name+'=[';
  const arr = locate(web(file),anchor).text.split(anchor)[1].split(']')[0].split(',');
  put(key,whd(arr,1000),data,web(file),anchor);
}
const hit='hit10 hit12 hit15 hit20',map0='sun5map0 sun6map0 sun8map0 sun10map0 sun12map0';
quoted(hit,ue('HitG3.inl'),'Inverter envelope',1);
quoted('bdm600x',ue('Devices.inl'),'EU BDM-600X,',1);
quoted('streamac5000',ue('ACStorage.inl'),'STREAM AC 5000,',1,'wdh');
quoted('sun330ktlh1',ue('ParkArt.inl'),'104.8 ×',10);
quoted('luna215',ue('ParkArt.inl'),'LUNA2000-215-2S10,',10,'wdh');
quoted('luna2mwh',ue('ParkArt.inl'),'605.8 ×',10,'wdh');
quoted(map0,base,'Housing 490 x 460 x 130',1);
quoted('ab2000l',base,'AB2000L manual pp.',1);
put('hms800',[261,35.1,180],data,base,'[.261,.18,.0351]');
put('hms1600 hms2000',[331,40.6,218],data,base,'[.331,.218,.0406]');
put('sun15mb0',[546,228,460],data,base,'[.546,.46,.228]');
put('bp7000',[670,285,275],data,ue('MaxDimensions.h'),'width=67.,pitch=27.5');
put('lunae1',[590,255,360],data,base,'[.59,.36,.255]');
put('lunac1',[590,255,150],data,base,'width=.590');
put('maxxiccuv2',[350,350,113],'组合件分界推算',advanced,'joint=h-.113');
put('maxxicharge5v2',[362,404,380],'组合件分界推算',advanced,'joint=h-.113');
put('hit10kwh',[],'无具体产品型号',ue('Devices.inl'),'without a pack model');
for(const [key,h,w,d] of [['jolywood500',1960,1134,30],['aiko480',1762,1134,30],
    ['ulica450',1762,1134,30],['renepv250',1159,1009,2.5]]) {
  put(key,[w,d,h],'UE 组件几何参数',ue('Layout.h'),'double length() const');
  hint(key,'竖放。宽度取 SolarLayout.h 的 panelWidth，厚度取 SolarArt.cpp 的 Panel。');
}
note('hms800 hms1600 hms2000',web('hms-body'),'EU 2WB manual',4);
note('hms1600 hms2000',ue('Devices.inl'),'share a 218 mm case',2);
note('bdm600x',ue('Devices.inl'),'EU BDM-600X,',5);
note('sb3pro sb4pro',base,'Solarbank 3 / 4 installation',2);
note('sf800pro2',ue('Devices.inl'),'ZDA2503.',2);
note('sf800pro2',web('storage-terminals'),'published 392.7 mm');
note('hb4020ac',web('storage-terminals'),'HiBattery 4020 AC manual',3);
note('stream5000 stream5000pack streamac5000',web('stream5000'),'W x H x D, metres',3);
note('streamac5000',ue('ACStorage.inl'),'STREAM AC 5000,',2);
note('sxt500 sxt500pro sxtb500',base,'SunEnergyXT current manual',3);
note('sbmax sbmaxac bp7000',web('solarbank-max'),'Exterior dimensions',2);
note(hit,ue('HitG3.inl'),'Inverter envelope',3);
note('sun15mb0',ue('Devices.inl'),'SUN2000-15K-MB0 manual',2);
note(map0,base,'Housing 490 x 460 x 130',3);
note('bp1600',base,'A17C3 dimension drawing');
note('ab2000l',base,'AB2000L manual pp.',2);
note('ab2000l',ue('Layout.h'),'Installed rise in cm',2);
note('sf2400ac ab3000x',ue('ACStorage.inl'),'2400 AC controller is 88 mm',2);
note('hp2000ultra',advanced,'HomePower 2000 Ultra, EU manual');
note('avocadoorbitm',advanced,'Orbit-M, Fox ESS/Priwatt manual');
note('neo800mx',advanced,'Growatt NEO 800M-X EU, German');
note('sunm80g4',advanced,'Deye Q0 variant',3);
note('sunm60g4 sunm100g4 sb2plus sf800pro venusa venuse3 hb1920ac venusd sf1600acplus streammicro',ue('LabModels.h'),'See research/spec/lab-comparison-1011.md');
note('solakonone',advanced,'Solakon ONE WF2000M');
note('maxxicharge5v2 maxxiccuv2',advanced,'M-5.0 and CCU V2',3);
note('solmate3',advanced,'EET SolMate 3, 2026 manual',3);
note('sb2pro sb2ac',ue('LabModels.h'),'A17C1 / A17C2');
note('sb1',advanced,'E1600 user manual');
note('hallhyper2000',ue('LabCabinets.inl'),'Hyper 2000 §5.2',2);
note('pvhub2000',ue('LabCabinets.inl'),'Hub 2000 §5.2',2);
note('msa2',ue('LabCabinets.inl'),'MS-A2 manual',3);
note('lunae1 lunac1',base,'LUNA2000 S1: one',3);
note('hit10kwh',ue('Devices.inl'),'without a pack model');
note('sun330ktlh1',ue('ParkArt.inl'),'Huawei SUN2000-330KTL-H1',3);
note('luna215',ue('ParkArt.inl'),'LUNA2000-215-2S10,',3);
note('luna2mwh',ue('ParkArt.inl'),'LUNA2000-2.0MWH-2H1.',4);
hint('sf800pro2','裸壳 355 mm。注释注明含提手导轨的总宽为 392.7 mm。');
hint('ab2000l','手册总宽含提手。单包高 214 mm，嵌套后每层增加 201 mm。');
hint('hms800 hms1600 hms2000','标称壳体高度不含上挂耳，模型包围盒包括挂耳和原装引线。');
hint('maxxicharge5v2 maxxiccuv2','资料表中整套为 362 × 404 × 493 mm。单件尺寸按代码分界推算。');
hint('sxtb500','242 mm 仅为外壳高度，未计入接头及可选脚垫。');
hint('ab3000x ab3000l','参考宽度为外壳宽度。模型含提手。');
hint('bp1600','储能表保留编号。采用游戏现有通用扩容包画法。');
hint('hit10kwh','游戏中按容量表示，未指明手册型号。');
hint('luna2mwh','不含独立 PCS 架及混凝土基础。');
hint('sun330ktlh1','不含钢支架及安装基础。');
hint('luna215','按模型坐标解释为宽 × 深 × 高，原注释保留在后。');
hint('streamultra','此处沿用外壳资料表的轴序。实测包围盒使用 UE 本地坐标系。');
const rows=[['nr','key','modell','breite_mm','tiefe_mm','hoehe_mm','beleg','quelle','kommentar_quelle','kommentar','hinweis']];
for(const [ix,item] of items.entries()){
  const {key,name}=item, ref=refs.get(key), comments=remarks.get(key)||[];
  assert(ref,'No reference category for '+key);
  const values=ref.values;
  assert((values.length===3&&values.every(v=>Number.isFinite(v)&&v>0)) || key==='hit10kwh','Bad dimension '+key);
  rows.push([ix+1,key,name,...(values.length?values:['','','']),ref.evidence,ref.src,
    comments.map(c=>c.ref).join(' | '),comments.map(c=>c.text).join(' | '),notes.get(key)||'']);
}
const csv = rows.map(r=>r.map(v=>typeof v==='number'?v:'"'+v.replace(/"/g,'""')+'"').join(',')).join('\r\n');
fs.mkdirSync(out,{recursive:true});
fs.writeFileSync(path.join(out,'handbuch.csv'),'\ufeff'+csv+'\r\n');
console.log(items.length+' products, '+refs.size+' reference entries. The reference table is not an engine measurement.');
if(process.argv.includes('--verify')){
  const [header,...actual]=fs.readFileSync(path.join(out,'masse.csv'),'utf8').trim().split(/\r?\n/);
  const baseHeader='nr,key,modell,breite_mm,tiefe_mm,hoehe_mm,instanzen,mittag,abend';
  const withShell=header===baseHeader+',gehaeuse_breite_mm,gehaeuse_tiefe_mm,gehaeuse_hoehe_mm';
  assert(withShell || header===baseHeader,'Unexpected measurement columns');
  assert.equal(actual.length,items.length,'Incomplete dimension capture');
  const counts={png:0,jpg:0};
  for(const [i,row] of actual.entries()){
    const [nr,key,,w,d,h,parts,day,evening,...shell]=row.split(',');
    assert(+nr===i+1 && key===items[i].key && [w,d,h,parts].every(n=>+n>0),'Invalid row '+row);
    assert(shell.length===(withShell?3:0) && shell.every((v,k)=>+v>0 && +v<=+[w,d,h][k]),'Invalid shell '+key);
    for(const [image,hour] of [[day,'1300'],[evening,'1930']]){
      const stem=nr.padStart(2,'0')+'-'+key+'-'+hour;
      assert(image===stem+'.png' || image===stem+'.jpg','Unexpected image for '+stem+': '+image);
      const data=fs.readFileSync(path.join(out,image));
      const ext=path.extname(image).slice(1);
      const complete=data.length>45 && (ext==='png'
        ? data.toString('hex',0,8)==='89504e470d0a1a0a' && data.toString('ascii',data.length-8,data.length-4)==='IEND'
        : data.readUInt16BE(0)===0xffd8 && data[2]===0xff && data.readUInt16BE(data.length-2)===0xffd9);
      assert(complete,'Incomplete '+ext.toUpperCase()+' '+image);
      counts[ext]++;
    }
  }
  console.log('Verified '+actual.length+(withShell?' product and shell':' product')+' dimensions and '+(counts.png+counts.jpg)+' files ('+counts.png+' PNG, '+counts.jpg+' JPG).');
}
