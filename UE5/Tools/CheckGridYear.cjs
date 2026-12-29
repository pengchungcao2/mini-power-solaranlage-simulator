// Run GridAudit.exe > year.csv, then node CheckGridYear.cjs year.csv days.csv
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const table=f=>fs.readFileSync(f,'utf8').trim().split(/\r?\n/).slice(1).map(l=>l.split(','));
const spot=table(path.resolve(__dirname,'../../research/spec/smard/smard-de-lu-2025.csv'));
const rows=table(process.argv[2]);
assert.equal(spot.length,8760);
assert.equal(rows.length,3*spot.length);
let report=['date,hours,pv_eur,timer_eur,smart_eur,timer_saving_eur,smart_saving_eur,smart_grid_charge_kwh,smart_extra_output_kwh,charge_hours,discharge_hours'];
let totals=[0,0,0],active=0,days=0,day;
for(let i=0;i<spot.length;i++){
    const [a,b,c]=rows.slice(i*3,i*3+3),time=spot[i][1],date=time.slice(0,10),hour=+time.slice(11,13);
    if(!day) day={cost:[0,0,0],n:0,input:0,output:0,buy:[],sell:[]};
    day.n++;
    for(const [j,row] of [a,b,c].entries()){
        assert.equal(+row[0],i);
        assert.equal(row[1],time);
        assert.equal(row[2],['pv','timer','smart'][j]);
        assert.equal(+row[3],+spot[i][2]);
        const euro=+row[11]*+spot[i][2]*1.e-6;
        assert(Math.abs(euro-row[20])<1.e-8);
        day.cost[j]+=euro;
        totals[j]+=euro;
    }
    const charge=+c[9],output=c[13]-a[13];
    assert(Math.abs(c[10]-a[10])<1.e-7 && Math.abs(c[17]-a[17])<1.e-7);
    assert(output>=-1.e-7 && charge>=0 && !(charge>0 && +c[13]>0));
    if(charge>1.e-7) {assert(hour<18); day.buy.push(time.slice(11,16)+time.slice(19));}
    if(output>1.e-7) {assert(hour>=18); day.sell.push(time.slice(11,16)+time.slice(19));}
    day.input+=charge*.001;
    day.output+=output*.001;
    if(spot[i+1]?.[1].slice(0,10)===date) continue;
    assert.equal(day.n,date==='2025-03-30'?23:date==='2025-10-26'?25:24);
    const [pv,timer,smart]=day.cost;
    assert(smart<=pv+1.e-9 && +c[18]===0 && Math.abs(c[16]-a[16])<1.e-7);
    if(day.input>0){assert(smart<pv && day.output>0);active++;}
    else assert(Math.abs(smart-pv)<1.e-10);
    report.push([date,day.n,...[pv,timer,smart,pv-timer,pv-smart,day.input,day.output].map(v=>v.toFixed(9)),day.buy.join(' '),day.sell.join(' ')].join(','));
    day=undefined;
    days++;
}
assert.equal(days,365);
console.log({totals,active,idle:days-active,saved:totals[0]-totals[2]});
if(process.argv[3]) fs.writeFileSync(process.argv[3],report.join('\n')+'\n');
