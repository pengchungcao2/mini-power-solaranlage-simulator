#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarDaylight.h"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace solar;

static Build garden(double gapCm)
{
    Build b{Site::Garden,0,1,4};
    b.city=0;
    for(int i=0;i<4;++i)
    {
        b.pose[i].up=170.+(i/2)*(2.*b.panelHalfRun(i)+gapCm)-b.rowX(i);
        b.pose[i].across=(i%2?104.:-104.)-b.across(i);
    }
    assert(b.layoutOK());
    return b;
}

// Independent reference: sample the receiving surface and intersect the
// actual neighbouring module planes, without using the polygon projection.
static double rays(const Build& b,int i,energy::Sun sun)
{
    const double s=std::sin(b.headingDeg*energy::degree),c=std::cos(b.headingDeg*energy::degree);
    const V direction{-sun.south*c-sun.west*s,sun.south*s-sun.west*c,sun.up};
    int hits=0;
    constexpr int n=240;
    for(int u=0;u<n;++u)
        for(int v=0;v<n;++v)
        {
            const auto start=b.local(i,((u+.5)/n-.5)*b.panelHeight(i),((v+.5)/n-.5)*b.panelWidth(i),1.5);
            for(int j=0;j<b.count;++j)
            {
                if(i==j) continue;
                const V d=start-b.local(j,0.,0.,1.5);
                const double den=direction.dot(b.normal(j));
                if(std::abs(den)<1.e-9) continue;
                const double t=-d.dot(b.normal(j))/den;
                const V p=d+direction*t;
                if(t>0. && std::abs(p.dot(b.upAxis(j)))<.5*b.panelHeight(j) &&
                   std::abs(p.dot(b.sideAxis(j)))<.5*b.panelWidth(j)) { ++hits; break; }
            }
        }
    return double(hits)/(n*n);
}

static void checkOverlap()
{
    const energy::Sun zenith{1.,0.,0.};
    energy::ShadowField f;
    f.panels={{0.,0.,0.,20.,0.,0.,0.,20.},{-25.,0.,30.,20.,0.,0.,0.,20.},
              {-25.,0.,60.,20.,0.,0.,0.,20.}};
    assert(std::abs(f.cover(0,zenith)-.75)<1.e-9);
    f.items=1;
    f.objects.push_back({3,-25.,0.,10.,25.,50.,50.,0.,0.});
    assert(std::abs(f.cover(0,zenith)-.75)<1.e-9);
    f.panels[2].x=25.;
    assert(std::abs(f.cover(0,zenith)-1.)<1.e-9);
    f.items=0;
    f.objects.clear();
    f.panels[1].x=f.panels[2].x=0.;
    f.panels[1].ux=f.panels[2].vy=10.;
    assert(std::abs(f.cover(0,zenith)-.75)<1.e-9);
    f.panels[2].z=-15.;
    assert(std::abs(f.cover(0,zenith)-.5)<1.e-9);
    f.panels[1].z=0.;
    assert(f.cover(0,zenith)==0.);

    const auto watts=[](double dhi,double cover){ return energy::available(680.,dhi,.7,.85,.94,15.,500,cover); };
    assert(watts(680.,0.)==watts(680.,1.));
    assert(watts(110.,1.)>0. && watts(110.,1.)<watts(110.,.5) && watts(110.,.5)<watts(110.,0.));
    assert(std::abs(watts(110.,.5)-.5*(watts(110.,1.)+watts(110.,0.)))<1.e-9);
}

static void checkDiffuseEdges()
{
    auto close=garden(10.),wide=garden(140.);
    int minutes=0;
    for(int city=0;city<3;++city) for(int m=0;m<12;++m)
    {
        close.city=wide.city=city;
        const auto spec=close.spec();
        auto open=spec;
        open.shadows={};
        const energy::Sky sky(city,m,1);
        energy::Raw raw,clear;
        const auto day=energy::production(spec,m,&raw,energy::Irradiance::Typical,1);
        energy::production(open,m,&clear,energy::Irradiance::Typical,1);
        energy::Daylight shaded,unshaded;
        shaded.build(spec,m,raw);
        unshaded.build(open,m,clear);
        Life a,b;
        a.begin(close,Policy::Direct,2027,m+1,1,0.);
        b.begin(wide,Policy::Direct,2027,m+1,1,0.);
        for(int minute=0;minute<1440;++minute)
        {
            const double h=minute/60.;
            const auto sun=sky.at(h);
            if(sun.up<=0. || sun.up>=.06) continue;
            ++minutes;
            a.advance(close,Policy::Direct,h-a.hour);
            b.advance(wide,Policy::Direct,h-b.hour);
            assert(a.coveredBySun(2,sun)==0. && a.pv==b.pv);
            assert(shaded.at(shaded.ac,h)==unshaded.at(unshaded.ac,h));
            for(int i=0;i<4;++i)
                assert(a.module[i]==b.module[i] &&
                       shaded.at(shaded.panels[i],h)==unshaded.at(unshaded.panels[i],h));
        }
        a.advance(close,Policy::Direct,24.-a.hour);
        assert(std::abs(a.total.pv-day.kWh())<1.e-8);
        // Check the pre-inverter curve integral and the clipped live ledger
        // separately; each must preserve its own set of hourly Wh.
        for(int i=0;i<4;++i)
        {
            double expected=0.,metered=0.;
            for(double watts:raw.outputW[0][i]) expected+=watts;
            for(const auto& row:day.h) metered+=row.module[i];
            assert(std::abs(shaded.wattHours(shaded.panels[i],0.,24.)-expected*energy::yieldFactor)<1.e-7);
            assert(std::abs(a.total.module[i]*1000.-metered)<1.e-7);
        }
    }
    assert(minutes>0);
    std::printf("Diffuse-only shoulders: %d clock minutes across 36 city/month profiles, no loss, Wh preserved.\n",minutes);
}

int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    checkOverlap();
    checkDiffuseEdges();
    const energy::Sky winter(0,11),summer(0,5);
    const auto sun=winter.at(12.+winter.offset);
    double previous=0.;
    for(double gap:{10.,60.,140.})
    {
        auto b=garden(gap);
        const auto f=b.spec().shadows;
        const double a=b.tilt()*energy::degree;
        const double expected=std::max(0.,1.-(2.*b.halfRun()+gap)*sun.up/
                                    (b.height()*(std::cos(a)*sun.up+std::sin(a)*sun.south)));
        assert(f.cover(0,sun)==0. && f.cover(1,sun)==0.);
        const double rear=shadeAt(b,2,12,12.+winter.offset);
        assert(std::abs(rear-expected)<1.e-9 && std::abs(rear-f.cover(3,sun))<1.e-9);
        assert(shadeAt(b,2,12,2.)==0.);
        const double kWh=b.forecast().total;
        assert(kWh>previous);
        previous=kWh;
        std::printf("2x2 500 Wp 20 deg / %.0f cm: Dec 10:00 rear %.2f / %.2f%%, Dec noon %.2f%%, Jun noon %.2f%%, AC %.3f kWh/yr\n",
                    gap,100.*shadeAt(b,2,12,10.),100.*shadeAt(b,3,12,10.),100.*rear,
                    100.*shadeAt(b,2,6,12.+summer.offset),kWh);
    }
    auto turn=garden(60.);
    turn.headingDeg=17;
    turn.pose[0].yaw=25;
    turn.pose[1].yaw=345;
    turn.pose[2].yaw=7;
    const auto f=turn.spec().shadows;
    double peak=0.;
    for(double hour:{9.,11.,13.,15.})
        for(int i=0;i<4;++i)
        {
            const auto light=winter.at(hour);
            const double hit=f.cover(i,light);
            assert(std::abs(hit-rays(turn,i,light))<.008);
            peak=std::max(peak,hit);
        }
    assert(peak>.1);
    const auto close=garden(10.),wide=garden(140.);
    Life live;
    live.begin(close,Policy::Direct,2027,12,15,12.);
    assert(live.coveredBySun(2,live.sun())==close.spec().shadows.beamCover(2,energy::Sky(close.city,11,15).at(12.)));
    assert(live.module[0]>live.module[2] && !live.currentBuild(wide));
    const double moved=live.previewEnvironment(wide);
    assert(moved>live.pv);
    live.applyEnvironment(wide);
    assert(moved==live.pv && live.currentBuild(wide));

    Life year;
    year.begin(close,Policy::Direct,2027,1,1,0.);
    year.autoEvents=false;
    TestBench bench;
    const auto start=std::chrono::steady_clock::now();
    bench.open(close,Policy::Direct,year,false,0,2,0,365);
    bench.finish();
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    year.advance(close,Policy::Direct,365.*24.);
    for(const auto& column:bench.columns) assert(std::abs(column.pv-year.total.pv)<1.e-5);
    double expected=0.;
    const auto spec=close.spec();
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m);
        for(int d=1;d<=weather::days[m];++d)
            expected+=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape).kWh();
    }
    assert(std::abs(year.total.pv-expected)<1.e-5);
    std::printf("Forecast, operation and three lanes %.6f kWh. Three-lane calendar year %.2f ms.\n",
                year.total.pv,elapsed);
}
