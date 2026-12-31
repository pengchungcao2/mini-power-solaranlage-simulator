"""Build the standalone Mini Power battery evidence report. Python 3.10+ standard library."""
from collections import Counter
import csv
from datetime import datetime
from decimal import Decimal, InvalidOperation
from html import escape
import json
from pathlib import Path
import re
import sys
from urllib.parse import urlsplit

HERE = Path(__file__).resolve().parent
DEFAULT = HERE.parents[1] / 'research' / 'spec' / 'storage-power-filled.csv'
TARGET = Path(sys.argv[2]) if len(sys.argv)>2 else Path.cwd() / 'storage-power-report.html'
FIELDS = 'id brand model group nominal_wh reserve_pct reserve_basis floor acIn acOut dcIn dcOut sim_in_w sim_out_w in_basis out_basis note urls'.split()
NUMBERS = 'nominal_wh reserve_pct floor acIn acOut dcIn dcOut sim_in_w sim_out_w'.split()
GROUP = {'plug_in':'插电储能', 'rack':'机架与家储', 'expansion':'扩展电池', 'dc':'直流储能', 'c_i':'工商业储能', 'unassigned':'待分类'}
RESERVE = {'factory':'出厂设置', 'observed_locked':'实测锁定', 'observed':'实测截止', 'class_mean':'同类均值', 'brand_mean':'品牌均值', 'host':'跟随主机', 'policy':'模拟规则', 'clamped_mean':'按范围修正', 'overall_mean':'全库均值'}
POWER = {'datasheet':'规格表', 'manual':'手册', 'measured':'实测', 'documented':'有据可查', 'not_inferred':'未推算', 'source':'产品资料', 'rated':'额定值', 'class_mean':'同类均值', 'brand_mean':'品牌均值', 'host':'跟随主机', 'policy':'模拟规则', 'unknown':'待核实', 'direct':'直接取值', 'ac':'交流侧推算', 'dc':'直流侧参数', 'none':'不适用', '':'—'}
KEYS = {'factory':'known', 'observed_locked':'known', 'observed':'obs', 'class_mean':'estimate', 'brand_mean':'estimate', 'clamped_mean':'estimate', 'overall_mean':'estimate'}
def number(s, key):
    if s.lower() in ('','-','null','none','na','n/a','—'):
        return None
    try:
        n = Decimal(s.rstrip('%') if key in {'reserve_pct','floor'} else s)
    except InvalidOperation:
        raise ValueError(f'Invalid number {key} {s!r}') from None
    if not n.is_finite() or n<0 or (key in {'reserve_pct','floor'} and n>100):
        raise ValueError(f'Out of range {key} {s!r}')
    return n

def read(path):
    ids, rows = set(), []
    with path.open(encoding='utf-8-sig', newline='') as f:
        rd = csv.DictReader(f)
        missing = set(FIELDS) - set(rd.fieldnames or [])
        if missing: raise ValueError(f'Missing columns {missing}')
        for i,raw in enumerate(rd,2):
            if None in raw or any(x is None for x in raw.values()):
                raise ValueError(f'Bad CSV row {i}')
            r = {k:v.strip() for k,v in raw.items()}
            if not r['id'] or r['id'] in ids or not r['model'] or not r['brand']:
                raise ValueError(f'Missing or duplicate identity in row {i}')
            ids.add(r['id'])
            for k in NUMBERS: r[k] = number(r[k], k)
            refs = []
            for u in dict.fromkeys(x.strip() for x in r['urls'].split('|') if x.strip()):
                p = urlsplit(u)
                if p.scheme.lower() not in ('http','https') or not p.hostname or p.username is not None:
                    raise ValueError(f'Invalid link in {r["id"]} {u!r}')
                refs.append((p.hostname.removeprefix('www.'),u))
            r['refs'] = refs
            r['style'] = KEYS.get(r['reserve_basis'],'other')
            rows.append(r)
    if not rows: raise ValueError('Refusing to overwrite report with empty data')
    return rows

def nfmt(value, suffix=''):
    if value is None: return '—'
    s = format(value, ',f')
    if '.' in s: s = s.rstrip('0').rstrip('.')
    return s + suffix

def pair(a,b):
    if a is None and b is None: return '<span class="blank">—</span>'
    return f'{nfmt(a)}<span class="sep"> / </span>{nfmt(b)}'

def terms(r, direction):
    k = r[direction+'_basis']
    return escape(POWER.get(k,k))

def extra(r):
    parts=[]
    for field,label in [('lower','放电下限可选'),('upper','充电上限可选'),('observed','实测截止')]:
        v = r.get(field,'')
        if v:
            parts.append(f'<span>{label} <b>{escape(v.replace("-", "–").replace("/", "%、"))}%</b></span>')
    return '<div class="range">'+''.join(parts)+'</div>' if parts else ''

def entry(r,i):
    a=escape
    raw=r['model']
    brand=r['brand']
    model=raw if brand.lower() in raw.lower() else f'{brand} {raw}'
    group=GROUP.get(r['group'],r['group'])
    rs=RESERVE.get(r['reserve_basis'],r['reserve_basis'] or '待核实')
    refs=''.join(f'<a href="{a(url)}" target="_blank" rel="noopener noreferrer">{j} · {a(host)} ↗</a>' for j,(host,url) in enumerate(r['refs'],1))
    refs=refs or '<span>本条未附公开链接</span>'
    rating='—' if r['nominal_wh'] is None else nfmt(r['nominal_wh']/Decimal(1000))
    floor=nfmt(r['floor'],'%')
    reserve=nfmt(r['reserve_pct'],'%')
    fields=[brand,r['group'],r['reserve_basis'],r['in_basis'],r['out_basis'],r['id']]
    attrs=' '.join(f'data-{key}="{a(val)}"' for key,val in zip(('brand','group','basis','cin','cout','id'),fields))
    labels=terms(r,'in'),terms(r,'out')
    simbasis=labels[0] if labels[0]==labels[1] else f'{labels[0]} / {labels[1]}'
    return f'''<tbody {attrs}>
<tr class="item">
<td><button class="open" aria-expanded="false" aria-controls="more{i}"><span class="mark" aria-hidden="true"></span><span>{a(model)}<small>{a(group)} · {a(r['id'])}</small></span></button></td>
<td>{rating}</td><td>{floor}<small>{a(rs) if r['style']=='known' else ''}</small></td>
<td><b>{reserve}</b><small class="tag {r['style']}">{a(rs)}</small></td>
<td>{pair(r['acIn'],r['acOut'])}</td><td>{pair(r['dcIn'],r['dcOut'])}</td>
<td class="sim"><b>{pair(r['sim_in_w'],r['sim_out_w'])}</b><small>{simbasis}</small></td>
</tr>
<tr class="more" id="more{i}" hidden><td colspan="7"><div class="morebox">
<section><h3>核验记录</h3>{extra(r)}<p>{a(r['note'] or '本条没有补充说明。')}</p><div class="sources">{refs}</div></section>
<dl><dt>模拟保留</dt><dd>{reserve} · {a(rs)}</dd><dt>模拟充电</dt><dd>{nfmt(r['sim_in_w'],' W')} · {labels[0]}</dd><dt>模拟放电</dt><dd>{nfmt(r['sim_out_w'],' W')} · {labels[1]}</dd></dl>
</div></td></tr></tbody>'''

def options(rows,field,legend):
    counts=Counter(r[field] for r in rows)
    return ''.join(f'<option value="{escape(x)}">{escape(legend.get(x,x))}（{counts[x]}）</option>' for x in sorted(counts, key=lambda x: legend.get(x,x).casefold()) if x)

def report(rows,path):
    total=len(rows)
    counts=Counter(r['style'] for r in rows)
    brands=len(set(r['brand'] for r in rows))
    stats=[('设备与扩展包',total,f'{brands} 个品牌'),('出厂或测试锁定',counts['known'],'有明确依据的保留值'),('实测放电截止',counts['obs'],'测试条件见型号详情'),('保留值估算',counts['estimate'],'按品牌、类别或全库均值')]
    kpis=''.join(f'<div><span>{title}</span><strong>{n}</strong><small>{memo}</small></div>' for title,n,memo in stats)
    now=datetime.fromtimestamp(path.stat().st_mtime).strftime('%Y.%m.%d')
    return (HEAD.replace('@@STAMP@@',now).replace('@@KPI@@',kpis)
       .replace('@@BRANDS@@',options(rows,'brand',{}))
       .replace('@@GROUPS@@',options(rows,'group',GROUP))
       .replace('@@BASES@@',options(rows,'reserve_basis',RESERVE))
       .replace('@@TOTAL@@',str(total)).replace('@@POLICY@@',str(sum(r['reserve_basis']=='policy' for r in rows))).replace('@@HOST@@',str(sum(r['reserve_basis']=='host' for r in rows))) + '\n'.join(entry(r,i) for i,r in enumerate(rows)) + TAIL)

HEAD = '''<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="referrer" content="no-referrer">
<title>储能设备数据核验 · Mini Power</title>
<style>
:root{--ink:#152e43;--muted:#51687b;--blue:#006e98;--line:#dce7ee;--bg:#f4f8fa;--teal:#086854}
*{box-sizing:border-box}
body{margin:0;color:var(--ink);background:var(--bg);font:14px/1.6 "Segoe UI","Microsoft YaHei","PingFang SC",sans-serif;font-variant-numeric:tabular-nums}
main{width:min(1480px,94%);margin:0 auto 34px}
header,.top,.toolbar,.meta,.sources,.range{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
header,.top,.meta{justify-content:space-between}
header{height:65px;border-bottom:1px solid var(--line);font-size:12px;color:var(--muted)}
.wordmark{font-size:20px;letter-spacing:-.7px;font-weight:850;color:var(--ink)}
.wordmark em{color:#008bc9;font-style:normal}
.top{margin:23px 0 18px}
h1,h3,p{margin:0}
h1{font-size:clamp(24px,3vw,34px);line-height:1.28;letter-spacing:.015em}
.top p{color:var(--muted);margin-top:7px}
.kpis,.panel,details{background:white;border:1px solid var(--line);border-radius:16px}
.kpis{display:grid;grid-template-columns:repeat(4,1fr);padding:19px 0;margin-bottom:14px}
.kpis>div{padding:0 24px}
.kpis>div+div{border-left:1px solid var(--line)}
.kpis strong{display:block;color:var(--ink);font-size:31px;line-height:1.25;font-weight:650}
.kpis>div:first-child strong{color:var(--blue)}
small{display:block;color:var(--muted);font-size:12px;font-weight:400;line-height:1.45;margin-top:3px}
.kpis span{font-weight:600;font-size:13px}
details{margin:0 0 18px;padding:12px 20px;color:var(--muted);font-size:13px}
details p{max-width:95ch;margin:7px 0}
summary{cursor:pointer;color:var(--blue);font-weight:600}
.panel{box-shadow:0 5px 16px #0e335605;overflow:hidden}
button,input,select{font:inherit;color:inherit;border:1px solid #cbd9e3;border-radius:8px;background:white;padding:8px 12px;min-height:39px}
button,select{cursor:pointer}
button:hover,select:hover{border-color:var(--blue);color:var(--blue)}
:focus-visible{outline:3px solid #199fc7;outline-offset:1px}
.toolbar{padding:20px 20px 0;gap:10px}
.toolbar input{width:195px;flex:1 1 190px}
.toolbar input::placeholder{color:#687e8f}
select{max-width:100%;padding-right:7px}
#clear{background:#edf6fb;border:1px solid transparent;color:var(--blue);font-weight:600}
#clear:hover{background:#dff0f9}
.meta{padding:13px 20px;color:var(--muted);font-size:13px}
.meta strong{color:var(--ink)}
.grid{overflow:auto;max-height:min(74vh,1080px);overscroll-behavior:contain}
table{width:100%;border-spacing:0;border-collapse:separate;min-width:1080px;text-align:right}
th,td{border-bottom:1px solid var(--line);padding:13px 14px;vertical-align:middle}
th{position:sticky;top:0;background:#eaf1f5;z-index:2;font-weight:600;font-size:13px;white-space:nowrap}
th:first-child,td:first-child{text-align:left;padding-left:20px}
th:first-child{width:28%}
th:last-child,td:last-child{padding-right:20px}
th:last-child{background:#dfedf4;color:#005b85}
th small{font-size:11.5px}
td:not(:first-child){white-space:nowrap}
td.sim{background:#f6fafc;color:#075d83}
td.sim small{max-width:160px;margin-left:auto;white-space:normal}
td:first-child{overflow-wrap:anywhere}
tbody:last-child .item td{border-bottom:0}
tbody:hover .item td,tbody.active .item td{background:#edf7fb}
.open{border:0;display:flex;gap:12px;align-items:center;text-align:left;width:100%;background:transparent;padding:0;line-height:1.4;font-weight:600}
.mark{height:8px;width:8px;border:solid var(--blue);border-width:0 2px 2px 0;transform:rotate(-45deg);flex:none}
.active .mark{transform:rotate(45deg)}
.sep,.blank{color:#8498a8}
.tag{display:table;margin-left:auto;padding:2px 7px;border-radius:5px;font-size:11.5px;color:var(--muted);background:#eff3f6}
.known{color:var(--teal);background:#e2f5ee}
.obs{color:#2550a0;background:#e6eeff}
.estimate{color:#86510e;background:#fff2da}
.more td{background:#f7fbfd;padding:0 25px 0 39px}
.morebox{display:grid;grid-template-columns:minmax(0,1fr) 300px;gap:28px;padding:18px 0 20px}
h3{font-size:14px;margin-bottom:5px}
.morebox p{color:#2c475b;white-space:pre-line}
.range{margin:7px 0;gap:8px}
.range span{color:var(--teal);background:#e1f4ed;border-radius:4px;padding:3px 8px;font-size:13px}
.sources{gap:7px;margin-top:11px;color:var(--muted);font-size:12px}
a{color:var(--blue);text-decoration:none;border:1px solid #c2dfe9;background:white;border-radius:6px;padding:4px 8px}
a:hover{text-decoration:underline}
dl{margin:0;align-self:start;display:grid;grid-template-columns:auto 1fr;gap:7px 15px;font-size:13px;border-left:1px solid var(--line);padding-left:22px}
dt{color:var(--muted)}
dd{margin:0;text-align:right}
#empty{text-align:center;padding:50px 10px;color:var(--muted)}
footer{color:var(--muted);font-size:12px;padding:15px 3px;overflow-wrap:anywhere}
[hidden]{display:none!important}
@media(max-width:850px){
.kpis{grid-template-columns:repeat(2,1fr);gap:18px 0}
.kpis>div{padding:0 15px}
.kpis>div:nth-child(3){border:0}
.toolbar{padding:13px 12px 0;gap:8px}
.toolbar input{flex-basis:100%}
.toolbar select{min-width:0;flex:1 1 40%}
.meta{padding:12px}
.top{margin:18px 0 14px}
.top p{font-size:13px}
table{min-width:980px}
th,td{padding:12px 9px}
th:first-child{width:205px}
tr.item td:first-child,th:first-child{position:sticky;left:0;box-shadow:2px 0 2px #0b425b10}
tr.item td:first-child{background:white;z-index:1}
th:first-child{z-index:3}
.morebox{display:block;width:min(76vw,640px);position:sticky;left:18px}
dl{margin-top:14px;padding:0;border:0}
.more td:first-child{padding:0 20px}
}
@media print{
@page{size:A4 landscape;margin:10mm}
main{width:100%}
body{background:white;font-size:10px}
.top button,.toolbar,.mark,.meta span,details{display:none}
.grid,.panel{overflow:visible;max-height:none;box-shadow:none}
table{min-width:0;width:100%}
th,td{padding:6px;position:static!important}
th,small,.tag{font-size:10px}
tbody{break-inside:avoid}
.open{min-height:0}
}
</style></head>
<body><main>
<header><div class="wordmark">MINI<em>POWER</em></div><div>模拟器数据核验　·　数据文件日期 @@STAMP@@</div></header>
<div class="top"><div><h1>储能设备的保留电量与充放电功率</h1><p>先看设备保留多少电，再对比交流接口、电池本身和模拟器使用的功率。</p></div><button id="print" type="button">打印筛选结果</button></div>
<section class="kpis" aria-label="全库概况">@@KPI@@</section>
<details><summary>这些数值怎么用？</summary>
<p><b>保留电量</b> 是正常自用时的模拟保留目标。实际停止点还受技术下限和玩家设置影响。全库均值取 11 组常规保留或测试数据，华为 S0 三种容量共用一个设定，计一次。上方概况统计整个设备库，另有 @@POLICY@@ 条采用模拟规则、@@HOST@@ 条跟随主机。</p>
<p><b>出厂或锁定</b> 只列明确的出厂设置或测试固件锁定值。测试者自行选择的截止点和可调范围请查看型号详情。可选值中的短横线表示范围，顿号分隔多个档位。</p>
<p><b>功率</b> 每组左边为充电，右边为放电，单位为 W。交流侧列出并网、网充或接口上限，部分需专业接线。不同型号的直流值可能是额定值或电压与电流换算值，请展开查看。实际功率还受主机、温度、剩余电量、接线方式和当地并网条件限制。</p>
<p><b>模拟直流</b> 是型号级参考值。实际可用设备会按配置、接线、端口与温度限功率。表中也包括未上架的研究型号。“有据可查”包含规格表、产品目录、额定参数换算及实测，口径见逐条注释。品牌或同类均值按相近容量组的平均充放电倍率估算。</p>
<p>缺少独立直流读数时，部分设备仅列接口值。“—”表示暂无独立数值或该项不适用。扩展电池受主机调度，不能直接把每个电池包的功率相加。</p></details>
@@CHECKS@@
<section class="panel" aria-label="设备核验明细">
<div class="toolbar" role="search">
<input id="search" type="search" aria-label="搜索型号、品牌、编号或核验记录" placeholder="搜索型号、品牌、编号或记录">
<select id="brand" aria-label="品牌"><option value="">全部品牌</option>@@BRANDS@@</select>
<select id="group" aria-label="设备类型"><option value="">全部类型</option>@@GROUPS@@</select>
<select id="basis" aria-label="保留电量的依据"><option value="">全部保留依据</option>@@BASES@@</select>
<select id="power" aria-label="模拟功率的依据"><option value="">全部功率依据</option><option value="both">两项有据可查</option><option value="estimate">含估算功率</option><option value="not_inferred">含未推算项</option><option value="host">含主机决定项</option></select>
<button id="clear" type="button">重置</button></div>
<div class="meta"><strong role="status" id="status">显示 @@TOTAL@@ / @@TOTAL@@ 条</strong><span>点击型号查看核验记录与资料来源　·　功率均为充电 / 放电</span></div>
<div class="grid" tabindex="0" role="region" aria-label="储能设备数据表，可横向滚动">
<table><thead><tr>
<th scope="col">品牌与型号<small>类型 · 设备编号</small></th><th scope="col">标称容量<small>kWh</small></th>
<th scope="col">出厂或锁定<small>保留电量</small></th><th scope="col">模拟保留<small>比例与依据</small></th>
<th scope="col">交流接口 AC<small>充 / 放 W</small></th><th scope="col">电池直流 DC<small>充 / 放 W</small></th>
<th scope="col">模拟直流<small>充 / 放 W</small></th></tr></thead>
'''

TAIL = r'''</table>
<div id="empty" hidden>没有匹配的设备。请调整筛选条件，或点“重置”查看全部。</div>
</div></section>
<footer>数据源　storage-power-filled.csv　·　数据与核验记录可离线查看。打开原始资料链接需要联网。</footer>
</main>
<script>
'use strict';
const byId=id=>document.getElementById(id);
const normalize=s=>s.normalize("NFKC").toLowerCase().replace(/[\s._·+\/()-]+/g,'');
const items=[...document.querySelectorAll('tbody[data-id]')].map(row=>{
  const button=row.querySelector('.open'), info=row.querySelector('.more');
  button.addEventListener('click',()=>{
    info.hidden=!info.hidden;
    row.classList.toggle('active',!info.hidden);
    button.setAttribute('aria-expanded',String(!info.hidden));
  });
  return {row,text:normalize(row.textContent+' '+row.dataset.brand+' '+row.dataset.id)};
});
function matchPower(key,cin,cout){
  const pair=[cin,cout];
  if(!key)return true;
  if(key==='both')return pair.every(v=>v==='documented');
  if(key==='estimate')return pair.some(v=>v==='class_mean'||v==='brand_mean');
  return pair.includes(key);
}
function filter(){
  const q=normalize(byId('search').value);
  let count=0;
  for(const {row,text} of items){
    const d=row.dataset;
    const keep=text.includes(q)&&['brand','group','basis'].every(k=>!byId(k).value||byId(k).value===d[k])
      &&matchPower(byId('power').value,d.cin,d.cout);
    row.hidden=!keep;
    if(keep)++count;
  }
  byId('status').textContent='显示 '+count+' / '+items.length+' 条';
  byId('empty').hidden=count>0;
  document.querySelector('.grid').scrollTop=0;
}
byId('search').addEventListener('input',filter);
document.querySelectorAll('select').forEach(el=>el.addEventListener('change',filter));
byId('clear').addEventListener('click',()=>{
  document.querySelectorAll('.toolbar select,.toolbar input').forEach(el=>el.value='');
  for(const {row} of items)if(row.classList.contains('active'))row.querySelector('.open').click();
  document.querySelector('.grid').scrollLeft=0;
  filter();
  byId('search').focus();
});
byId('print').addEventListener('click',()=>window.print());
filter();
</script></body></html>
'''

if __name__ == '__main__':
    source = Path(sys.argv[1]) if len(sys.argv)>1 else DEFAULT
    rows = read(source)
    html = report(rows,source)
    with source.with_name('storage-power-check.csv').open(encoding='utf-8-sig',newline='') as f:
        samples = list(csv.DictReader(f))
    names = {r['id']:r['model'] for r in rows}
    block = ['<details><summary>7 款设备的放电回算 · 校准前后</summary>',
             '<p>从满电开始，20 °C，按分钟恒功率放电到模拟下限。部分公开数据混合了多个负载档位，缺少相同时段的原始曲线。下列参考数据参与过模型校准，不能用这组差值推断其他设备或家庭的全年误差。</p>',
             '<div style="overflow:auto"><table style="min-width:720px;width:100%;table-layout:auto"><thead><tr><th>产品</th><th>负载 W</th><th>参考 Wh</th><th>校准前 Wh</th><th>校准后 Wh</th><th>偏差 %</th></tr></thead><tbody>']
    for sample in samples:
        vals=[names[sample['id']]]+[sample[k] for k in ('test_W','published_Wh','pre_calibration_Wh','calibrated_Wh','delta_pct')]
        block.append('<tr>'+''.join('<td>'+escape(v)+'</td>' for v in vals)+'</tr>')
    block.append('</tbody></table></div><p>MS-A2 标称 2240 Wh，按保留 10% 最多可用 2016 Wh。参考值 2044 Wh 超出这个上限，可能与实际容量或显示电量的标定有关，原因未核实。模型保留物理上限。</p></details>')
    html=html.replace('@@CHECKS@@',''.join(block))
    if '@@' in html or html.count('<tbody ') != len(rows) or html.count('class="more"') != len(rows):
        raise ValueError('Missing report section or table rows')
    TARGET.parent.mkdir(parents=True,exist_ok=True)
    TARGET.write_text(html,encoding='utf-8')
    if TARGET.read_text(encoding='utf-8') != html: raise OSError('File verification failed')
    print(f'{TARGET} | {len(rows)} rows | {len(set(r["brand"] for r in rows))} brands | {len(html.encode("utf-8"))} bytes')
