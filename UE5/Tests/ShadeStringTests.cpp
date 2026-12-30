// Cell groups, bypass diodes and the tracker of one MPPT input.
// clang++ -std=c++20 -O0 ShadeStringTests.cpp -o ShadeStringTests
// Run with "table" to print the comparison of research/spec/shading-string.md.
#include "../Source/Solarwerk/SolarEnergy.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace solar;
using namespace solar::shadestring;

static double mean(const double* v,int n)
{
    double sum=0.;
    for(int i=0;i<n;++i) sum+=v[i];
    return sum/n;
}

// One module of n carries the given pattern. Returns the input's share of
// its unshaded power and writes the shaded module's own share.
static double input(const Cells& cells,const unsigned char* shade,bool longU,int n,bool optimizer,Tracker tracker,
                    double* own=nullptr,double diffuse=.15)
{
    const auto c=Curve::fit(39.78,33.22,14.38,13.55);
    Panel p[12];
    double s[12];
    for(int i=0;i<n;++i) p[i].light=.8;
    p[0].diffuse=diffuse;
    p[0].shade=shade;
    p[0].longU=longU;
    p[0].optimizer=optimizer;
    solve(c,cells,p,n,tracker,s);
    if(own) *own=s[0];
    return mean(s,n);
}

static void groups()
{
    const Cells half{},full{3,false,20,15.},abc=layout(1);
    unsigned char lower[samples]{},edge[samples]{};
    // The lower two of five rows along u, about the lower third and a bit.
    for(int u=0;u<2;++u) for(int v=0;v<side;++v) lower[u*side+v]=255;
    for(int u=0;u<side;++u) edge[u*side]=255;
    const Tracker scan{true,16.},climb{false,16.};
    assert(std::abs(input(half,nullptr,true,1,false,scan)-1.)<1.e-9);
    assert(std::abs(input(half,nullptr,true,8,false,climb)-1.)<1.e-9);

    // Upright module, shadow across the lower edge. Every diode group is hit.
    // Full cells fall to the diffuse light. Half cells keep the upper half.
    const double upright=input(half,lower,true,1,false,scan);
    const double uprightFull=input(full,lower,true,1,false,scan);
    assert(upright>.5 && upright<.6);
    assert(uprightFull>.1 && uprightFull<.2);
    // Lying module, same shadow: one diode group of three is lost.
    const double lying=input(half,lower,false,1,false,scan);
    assert(lying>.63 && lying<.67);
    // A shadow along one long edge takes one group in either cell layout.
    assert(std::abs(input(full,edge,true,1,false,scan)-lying)<.01);
    // A tracker that only climbs stays beside the open-circuit voltage.
    assert(input(half,lower,false,1,false,climb)<.2);

    // Eight in series. With a sweep the diodes take the shaded module out.
    double own=0.;
    const double swept=input(half,lower,true,8,false,scan,&own);
    assert(own<.01 && swept>.86 && swept<.88);
    // An optimizer returns the half the module can still give.
    const double fitted=input(half,lower,true,8,true,scan,&own);
    assert(own>.5 && own<.6 && fitted>swept+.06 && fitted<1.);
    // Without a sweep the whole string follows the shaded module's current.
    const double stuck=input(half,lower,true,8,false,climb);
    assert(stuck<swept-.1);
    // Where the diodes already isolate the shadow, the optimizer adds nothing.
    const double lyingString=input(half,lower,false,8,false,scan);
    const double lyingFitted=input(half,lower,false,8,true,scan);
    assert(lyingString>.95 && std::abs(lyingFitted-lyingString)<.005);
    // On its own input the optimizer only costs its conversion.
    assert(input(half,lower,true,1,true,scan)<=upright);
    // Back-contact cells never do worse than ordinary half cells.
    assert(input(abc,lower,true,1,false,scan)>=upright-1.e-6);

    // The lower third of the window. A module with two dark groups offers
    // its last maximum near 11 V, below a 16 V window.
    unsigned char two[samples]{};
    for(int u=0;u<side;++u) for(int v=0;v<3;++v) two[u*side+v]=255;
    const double reach=input(half,two,true,1,false,{true,0.},nullptr,.05);
    const double held=input(half,two,true,1,false,{true,16.},nullptr,.05);
    assert(reach>.3 && reach<.34 && held<reach-.05);

    // Two modules on one input in parallel share one voltage. The sweep
    // settles lower, where the shaded module works on two groups.
    {
        const auto c=Curve::fit(39.78,33.22,14.38,13.55);
        Panel p[2];
        double s[2];
        p[0].light=p[1].light=.8;
        p[0].diffuse=.15;
        p[0].shade=lower;
        p[0].longU=false;
        p[1].branch=1;
        solve(c,half,p,2,scan,s);
        assert(s[1]>.85 && s[1]<.95 && s[0]>.6 && s[0]<.67);
        const double both=s[0]+s[1];
        solve(c,half,p,2,climb,s);
        assert(s[1]>.97 && s[0]<.2 && s[0]+s[1]<both);
    }
}

// AIKO: one shaded cell costs a single-digit share, from four cells on the
// bypass diode conducts. Count cells directly, finer than the 5 x 5 grid.
static double shadedCells(int count,const Cells& cells)
{
    using namespace detail;
    const auto c=Curve::fit(40.9,34.5,14.8,13.92);
    Unit u;
    u.groups=3;
    u.light=1.;
    u.reference=unshaded(1.,c);
    for(int g=0;g<3;++g)
    {
        auto& group=u.g[g];
        group.halves=2;
        group.iph=c.isc;
        for(int h=0;h<2;++h)
        {
            auto& half=group.half[h];
            half.n=1;
            half.f[0]=half.w[0]=half.low=half.high=1.;
        }
    }
    auto& first=u.g[0].half[0];
    first.n=2;
    first.f[0]=.1;
    first.f[1]=1.;
    first.w[0]=double(count)/cells.series;
    first.w[1]=1.-first.w[0];
    first.low=.1;
    u.g[0].cellwise=cells.reverseV<cells.series*.6;
    u.g[0].iph=c.isc*.55;
    Levels all;
    levels(u,c,all);
    double best=0.;
    for(int k=0;k<all.n;++k) for(double r:ratios) best=std::max(best,all.v[k]*r*moduleV(u,all.v[k]*r,c,cells));
    return best/u.reference;
}
static void backContact()
{
    const auto abc=layout(1);
    const Cells plain{};
    const double one=shadedCells(1,abc),three=shadedCells(3,abc),four=shadedCells(4,abc);
    std::fprintf(stderr,"ABC cells shaded 1: %.3f  2: %.3f  3: %.3f  4: %.3f  5: %.3f, ordinary 1: %.3f\n",one,shadedCells(2,abc),three,four,shadedCells(5,abc),shadedCells(1,Cells{}));
    assert(one>.9 && one<.95);
    assert(three>four && three>.70);
    // From four cells the result is the bypassed group, as for ordinary cells.
    assert(std::abs(four-shadedCells(4,plain))<.01);
    assert(shadedCells(1,plain)<.68);
}

// A roof row of eight upright modules facing south at 35 degrees. A stack
// stands on the roof just south of the first module.
static energy::ArraySpec roof(int module,bool lying=false)
{
    energy::ArraySpec b{0,35,module==1?480:450,8};
    b.module=module;
    b.cellStrings=true;
    const double longEdge=176.2,shortEdge=113.4,angle=35.*energy::degree;
    const double up=lying?shortEdge:longEdge,across=lying?longEdge:shortEdge;
    auto& f=b.shadows;
    f.items=1;
    f.objects.resize(1);
    f.panels.resize(8);
    for(int i=0;i<8;++i)
        f.panels[i]={0.,(across+2.)*i,300.,std::cos(angle)*up/5.,0.,std::sin(angle)*up/5.,0.,across/5.};
    // Item 3 is the chimney: half depth, half width, height.
    f.objects[0]={3,-std::cos(angle)*up*.5-45.,0.,300.-std::sin(angle)*up*.5-20.,25.,30.,lying?80.:105.,0.,0.};
    return b;
}
static double year(const energy::ArraySpec& b)
{
    energy::Annual a;
    a.update(b);
    return a.total;
}
static double noon(const energy::ArraySpec& b,int month,double* first=nullptr)
{
    energy::Raw raw;
    energy::production(b,month,&raw,energy::Irradiance::Sunny);
    double best=0.;
    for(int k=7;k<=10;++k)
    {
        double sum=0.;
        for(int j=0;j<b.count;++j) sum+=raw.outputW[2][j][k];
        if(sum>best)
        {
            best=sum;
            if(first) *first=raw.outputW[2][0][k];
        }
    }
    return best;
}

struct Case { const char* name; int module; int strings; bool scan; unsigned long long tigo; bool cells; };
static void table(bool print)
{
    const Case cases[]={
        {"alte Rechnung, String",2,1,true,0,false},
        {"String, Tracker ohne Suchlauf",2,1,false,0,true},
        {"String, Tracker mit Suchlauf",2,1,true,0,true},
        {"String mit Suchlauf, Tigo am Modul",2,1,true,1,true},
        {"String mit Suchlauf, AIKO ABC",1,1,true,0,true},
        {"alte Rechnung, je Modul ein Eingang",2,0,true,0,false},
        {"je Modul ein Eingang",2,0,true,0,true},
        {"je Modul ein Eingang, AIKO ABC",1,0,true,0,true},
    };
    double result[2][8][3]{};
    for(int lying=0;lying<2;++lying) for(int i=0;i<8;++i)
    {
        const auto& c=cases[i];
        auto b=roof(c.module,lying!=0);
        auto open=b;
        open.shadows={};
        b.strings=open.strings=c.strings;
        b.peakScan=c.scan;
        b.optimized=c.tigo;
        b.cellStrings=c.cells;
        const double clear=year(open),shaded=year(b);
        const double clearW=noon(open,2),shadedW=noon(b,2);
        result[lying][i][0]=1.-shadedW/clearW;
        result[lying][i][1]=1.-shaded/clear;
        result[lying][i][2]=shaded;
        if(print) std::printf("%s | %-36s | %5.1f %% | %5.2f %% | %7.1f kWh\n",lying?"quer":"hoch",c.name,
                              100.*result[lying][i][0],100.*result[lying][i][1],shaded);
    }
    for(int lying=0;lying<2;++lying)
    {
        const auto& r=result[lying];
        // A sweep never loses to a climbing tracker, an optimizer never to the bare string by more than its conversion.
        assert(r[2][1]<=r[1][1]+1.e-9);
        assert(r[3][1]<=r[2][1]+.005);
        assert(r[4][1]<=r[2][1]+1.e-6);
        // The old area blend understates what a string loses.
        assert(r[2][1]>r[0][1]);
        for(int i=0;i<8;++i) assert(r[i][1]>0. && r[i][1]<.5 && r[i][0]>=0.);
    }
    // No shadow, equal modules: both calculations agree to the last digit.
    {
        auto b=roof(2);
        b.shadows={};
        b.strings=1;
        auto old=b;
        old.cellStrings=false;
        assert(year(b)==year(old));
    }
}

int main(int argc,char** argv)
{
    groups();
    backContact();
    table(argc>1 && !std::strcmp(argv[1],"table"));
    std::puts("ShadeString: ok");
}
