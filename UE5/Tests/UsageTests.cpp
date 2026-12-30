#include "../Source/Solarwerk/SolarUsage.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <numeric>
#include <set>
#include <string_view>

namespace
{
using namespace solar::usage;
bool near(double a,double b) { return std::abs(a-b)<1.e-7; }
Result profile(const Schedule& s,bool fromDevices=false)
{
    auto r=calculate(s,fromDevices);
    assert(r.valid && !r.exceeds && r.wh.size()==8760);
    for(double wh:r.wh) assert(std::isfinite(wh) && wh>=0.);
    const double measured=std::accumulate(r.wh.begin(),r.wh.end(),0.)*.001;
    assert(near(measured,r.totalKWh));
    assert(near(demandKWh(r.intervals),r.totalKWh));
    std::vector<double> hourly(8760);
    for(const auto& item:r.intervals) hourly[item.hour]+=item.watts*item.minutes/60.;
    for(int h=0;h<8760;++h) assert(near(hourly[h],r.wh[h]));
    return r;
}

void examples()
{
    static_assert(count>=40 && count<=60);
    std::set<std::string_view> names;
    for(int i=0;i<count;++i)
    {
        const auto e=example(i);
        assert(e.kind==i && valid(e) && annual(e)>0.);
        assert(catalog[i].name && *catalog[i].name && names.insert(catalog[i].name).second);
        const auto r=profile({false,0.,0.,{e}});
        assert(near(r.listedKWh,annual(e)) && near(r.totalKWh,r.listedKWh));
    }
    for(const char* item:{"Kühlschrank","Gefriertruhe","Beleuchtung","Laptop","Monitor","Fernseher",
                          "Wärmepumpe","Mobile Klimaanlage","Herd","Waschmaschine","Gartenpumpe",
                          "E-Auto mit Wallbox","Eigenes Gerät"}) assert(names.contains(item));
    assert(!valid(example(-1)) && !valid(example(count)));
    std::printf("PASS: %d editable presets, each measured against its annual contribution.\n",count);
}

void hours()
{
    Entry e{count-1,1200,2,23*60+30,15,7};
    const auto full=profile({false,0.,0.,{e}});
    assert(full.wh[0]==600. && full.wh[23]==1200. && full.wh[24]==600. && full.wh.back()==1200.);
    assert(near(full.totalKWh,1.8*365.));
    for(int d=1;d<=7;++d)
    {
        e.days=d;
        const auto weekly=profile({false,0.,0.,{e}});
        for(int h=0;h<24;++h) assert(weekly.wh[h]==weekly.wh[h+168]);
        const double firstWeek=std::accumulate(weekly.wh.begin(),weekly.wh.begin()+168,0.);
        assert(near(firstWeek,1800.*d));
        if(d==5)
        {
            // Friday's run ends on Saturday, Sunday and early Monday remain off.
            assert(weekly.wh[23]==1200. && weekly.wh[24]==600. && weekly.wh[47]==0.);
            assert(weekly.wh[48]==0. && weekly.wh[72]==0. && weekly.wh[95]==1200.);
        }
    }
    e={0,600,1,7*60+59,8*60+1,7};
    const auto partial=profile({false,0.,0.,{e,e}});
    assert(partial.wh[7]==20. && partial.wh[8]==20. && partial.wh[9]==0.);
    // Two brief loads at an hour boundary must stay at the full instantaneous power.
    int minutes=0;
    for(const auto& item:partial.intervals)
        if(item.watts>0.)
        {
            assert((item.hour%24==7 || item.hour%24==8) && item.minutes==1 && item.watts==1200.);
            minutes+=item.minutes;
        }
    assert(minutes==730);
    e={0,240,1,23*60,0,7};
    const auto midnight=profile({false,0.,0.,{e}});
    assert(midnight.wh[23]==240. && midnight.wh[24]==0.);
    std::puts("PASS: minute boundaries, midnight, year boundary, 1-7 days/week and quantity.");
}

void budgets()
{
    const auto a=profile({});
    assert(a.totalKWh==3500. && near(a.nightKWh,175.2));
    assert(a.wh[0]==60. && a.wh[21]>60. && a.wh[22]==60.);
    Schedule s{true,3500.,60.,{{0,40,1,0,1440,7},{count-1,1200,1,23*60+45,0,7}}};
    const auto t=profile(s);
    assert(near(t.listedKWh,350.4+109.5) && near(t.nightKWh,7.75*365*.02));
    assert(t.wh[0]==60. && t.wh[23]==355. && t.totalKWh==3500.);
    s.total=false;
    const auto b=profile(s);
    assert(near(b.totalKWh,3500.+t.listedKWh) && near(b.requiredKWh,t.nightKWh));
    s.annualKWh-=t.listedKWh;
    const auto same=profile(s);
    for(int h=0;h<8760;++h) assert(near(same.wh[h],t.wh[h]));
    for(bool total:{false,true})
    {
        s.total=total;
        s.annualKWh=0.;
        const auto small=calculate(s);
        assert(!small.valid && small.exceeds && small.wh.empty());
        s.annualKWh=small.requiredKWh;
        assert(near(profile(s).totalKWh,t.listedKWh+t.nightKWh));
    }
    s={true,100.,0.,{example(0)}};
    assert(calculate(s).exceeds && near(calculate(s).requiredKWh,annual(s.items.front())));
    std::puts("PASS: annual total versus base plus appliances, night minimum without duplication, deficits.");
}

void withoutBill()
{
    Schedule s;
    assert(!calculate(s,true).valid); // A night-time minimum alone is not a household.
    s.items={{7,480,1,795,900,6},{8,500,1,840,870,1},
             {12,1200,1,1065,1090,4},{10,1450,1,1080,1140,7}};
    for(double bill:{0.,3500.})
    {
        s.annualKWh=bill;
        const auto r=profile(s,true);
        assert(near(r.listedKWh,909.67) && near(r.nightKWh,175.2));
        assert(near(r.totalKWh,1084.87) && near(r.totalKWh*.3797,411.925139));
        assert(r.wh[0]==60. && r.wh[7]==0. && r.wh[14]==480.);
    }
    assert(near(profile(s).totalKWh,3500.));
    s.items={{customKind,1200,1,1350,90,7},{customKind,1200,1,720,750,7}};
    const auto custom=profile(s,true);
    assert(near(custom.listedKWh,4.2*365.) && near(custom.nightKWh,.06*5.*365.));
    assert(custom.wh[0]==1200. && custom.wh[1]==630. && custom.wh[12]==600.);
    std::puts("PASS: annual input optional, 4 appliance example = 1084.87 kWh, two custom windows, night baseline counted once.");
}

void inlineRows()
{
    Schedule s;
    s.suggest();
    assert(s.items.size()==6 && !calculate(s,true).valid);
    for(const auto& item:s.items) assert(!item.enabled && annual(item)==0.);
    assert(profile(s).wh==profile({}).wh);
    auto& e=s.items[s.first(7)];
    assert(adjust(e,Control::Begin,15) && e.enabled);
    assert(adjust(e,Control::Quantity,1));
    assert(adjust(e,Control::End,-60));
    assert(adjust(e,Control::Days,3) && e.days==7);
    assert(e.begin==795 && e.end==840 && e.quantity==2);
    const auto on=profile(s,true);
    assert(near(on.listedKWh,480.*2*.75*365./1000.) && on.wh[13]==720.);
    e.enabled=false;
    assert(!calculate(s,true).valid && profile(s).wh==profile({}).wh);
    e.enabled=true;
    assert(profile(s,true).wh==on.wh);
    assert(adjust(e,Control::Quantity,100) && e.quantity==99);
    assert(adjust(e,Control::Quantity,-100) && e.quantity==1);
    assert(adjust(e,Control::Days,-10) && e.days==1);
    auto& fridge=s.items[s.first(0)];
    assert(adjust(fridge,Control::Begin,-15) && fridge.begin==1425);
    assert(adjust(fridge,Control::End,1) && fridge.end==1);
    assert(near(annual(fridge),fridge.watts*16.*365./60000.));
    assert(adjust(fridge,Control::Begin,15) && adjust(fridge,Control::End,-1));
    assert(fridge.begin==0 && fridge.end==1440);
    Schedule listed{true,3500.,60.,{example(7)}};
    listed.suggest();
    assert(listed.first(7)==0 && listed.items.size()==6 && near(profile(listed).listedKWh,annual(example(7))));
    std::puts("PASS: quick device rows, no double count, retained schedules, active hours and overnight controls.");
}

void badInputs()
{
    auto reject=[](const Schedule& s){ const auto r=calculate(s); assert(!r.valid && r.wh.empty()); };
    for(const auto& e:{Entry{-1,1},Entry{0,-1},Entry{0,0},Entry{0,100001},Entry{0,50,0},
                       Entry{0,50,100},Entry{0,50,1,1440,0},Entry{0,50,1,10,10},
                       Entry{0,50,1,-1,0},Entry{0,50,1,0,1441},Entry{0,50,1,5,-1},
                       Entry{0,50,1,0,50,8},Entry{0,50,1,0,50,0}})
    {
        assert(!valid(e) && annual(e)==0.);
        reject({true,3500.,0.,{example(0),e}});
    }
    for(double bad:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
    {
        reject({true,bad,60.,{}});
        reject({true,3500.,bad,{}});
    }
    reject({true,0.,0.,{}});
    std::puts("PASS: invalid times, quantities, frequency, watts and nonfinite demand refused.");
}
}
int main()
{
    examples();
    hours();
    budgets();
    withoutBill();
    inlineRows();
    badInputs();
}
