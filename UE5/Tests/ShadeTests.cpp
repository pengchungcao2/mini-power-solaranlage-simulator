#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cstdio>
using namespace solar;
// The fast candidate filter must agree exactly with unfiltered ray tracing
// even on sloped roofs, elevated terrain and very low winter sun.
static void checkRays()
{
    energy::ShadowField f;
    f.panels.push_back({81.,57.,240.,18.,-7.,13.,8.,20.});
    f.c=std::cos(.6);
    f.s=std::sin(.6);
    f.items=1;
    f.objects.resize(1);
    int hits=0,misses=0;
    for(int m=0;m<12;++m)
    {
        energy::Sky sky(1,m);
        for(int k=0;k<18;++k)
        {
            const auto sun=sky.at(3.5+k+sky.offset);
            if(sun.up<=0.) continue;
            const double sx=-sun.south*f.c-sun.west*f.s,sy=sun.south*f.s-sun.west*f.c;
            for(int j=0;j<20;++j)
            {
                const double t=double(j*j*22);
                const double h=j>9?3000.:100.;
                auto& obj=f.objects[0];
                obj={j%5,sx*t+80.+(j%3-1)*90.,sy*t+60.,sun.up*t+240.-.4*h,
                     64.,54.,h,.8*h,j%5>2?.7:0.};
                const auto& p=f.panels[0];
                // Include the outer half cells, which now also receive
                // sub-cell shadow projections. A culled ray must be clear.
                const bool keep=f.candidate(p,obj,sx,sy,sun.up);
                double total=0.,filtered=0.;
                for(double u=-2.5;u<=2.5;u+=.5) for(double v=-2.5;v<=2.5;v+=.5)
                {
                    const double a=obj.opacity(p.x+p.ux*u+p.vx*v,p.y+p.uy*u+p.vy*v,p.z+p.uz*u,sx,sy,sun.up);
                    total+=a;
                    if(keep) filtered+=a;
                }
                assert(filtered==total);
                if(!keep) assert(f.cover(0,sun)==0.);
                if(total) ++hits; else ++misses;
            }
        }
    }
    assert(hits && misses);
}
static void checkBeamReadout()
{
    energy::ArraySpec front{1,20,500,2};
    constexpr energy::Sun noon{.8,.6,0.};
    const auto empty=directShade(front,noon);
    assert(empty.incident>0. && empty.panels==2 && !empty.affected && !empty.blocked);
    assert(!directShade(front,energy::Sun{.01,.99,0.}).incident);
    assert(!directShade(front,energy::Sun{-.8,.6,0.}).incident);
    // Independent inverter: a shaded 450 Wp panel next to two 500 Wp
    // panels sees the same ray. Its share is not one third by count.
    auto other=std::make_shared<energy::ArraySpec>(front);
    other->count=1;
    other->watts=450;
    other->shadows.panels={{0.,0.,100.,20.,0.,0.,0.,20.}};
    other->shadows.items=1;
    other->shadows.objects={{2,-300.,0.,0.,85.,90.,900.,860.,0.}};
    front.balcony=other;
    const auto combo=directShade(front,noon);
    assert(combo.panels==3 && combo.affected==1);
    assert(std::abs(combo.fraction()-450./1450.)<1.e-9);
    // Vertical module facing away, with and without a free bifacial rear.
    other->tilt=90;
    other->azimuth[0]=180;
    other->module=2;
    assert(!directShade(*other,noon).incident);
    other->rear[0]=energy::RearView::rack(1.,0.,0.,90.);
    assert(directShade(*other,noon).fraction()==1.);
    other->shadows.objects[0].x=300.;
    assert(!directShade(*other,noon).affected);
    std::puts("Direct shade OK: night, low sun, two inverters, optical weighting, exposed and closed rear.");
}
int main()
{
    checkBeamReadout();
    checkRays();
    for(int id:{2,4,16})
    {
        const int n=id==2?8:12;
        Build setup{Site::Tile,0,id,n};
        const auto tracked=setup.spec();
        assert(tracked.tracked() && tracked.inputs.unsafe()==(n>8));
        // Jolywood 500 STC Vmp=33.50 V. Per tracker limits are 900 W /
        // 32 A for Solarbank 3, 1250 W / 36 A for Solarbank 4 and
        // 1250 W / 32 A for STREAM 5000. The sample already includes
        // the array conversion. A weak input must not donate its headroom.
        const double ceiling=(id==2?900.:(id==4?36.:32.)*33.50)*tracked.conversion;
        for(bool partlyShaded:{false,true})
        {
            double sample[12]{},total=0.;
            for(int i=0;i<n;++i) sample[i]=partlyShaded && !(i%4)?100.:500.;
            tracked.capInputs(sample);
            for(int i=0;i<n;++i)
            {
                const double expected=partlyShaded && !(i%4)?100.:ceiling/(n/4);
                assert(std::abs(sample[i]-expected)<1.e-7);
                total+=sample[i];
            }
            assert(std::abs(total-(partlyShaded?3.*ceiling+100.*n/4.:4.*ceiling))<1.e-7);
        }
        // Keep the untracked power-only model as a separate regression.
        auto spec=tracked;
        spec.inputs={};
        assert(!spec.tracked() && !spec.strings && spec.inputLimitW==(id==2?900:1250));
        double p[12]{},watts=0.;
        for(int i=0;i<n;++i)p[i]=i%4?500.:100.;
        spec.capInputs(p);
        for(int i=0;i<n;++i)
        {
            if(!(i%4)) assert(p[i]==100.);
            watts+=p[i];
        }
        assert(std::abs(watts-(3.*spec.inputLimitW+100.*n/4.))<1.e-7);
        for(int i=0;i<n;++i)p[i]=500.;
        spec.capInputs(p);
        watts=0.;
        for(int i=0;i<n;++i) watts+=p[i];
        assert(std::abs(watts-setup.pvLimitW())<1.e-7);
    }
    double weaker[]={500.,500.,500.,500.,100.,200.,200.,200.,200.,200.};
    auto output=[&](unsigned long long mask)
    {
        double p[10]{};
        std::copy(weaker,weaker+10,p);
        energy::seriesPower(p,10,2,mask);
        double sum=0.;
        for(int i=0;i<10;++i)
        {
            assert(p[i]>=0. && p[i]<=weaker[i]);
            if(i>=5) assert(p[i]==200.);
            sum+=p[i];
        }
        return sum;
    };
    assert(std::abs(output(0)-3050.)<1.e-7);
    assert(output(1)==output(0));
    assert(std::abs(output(16)-3090.)<1.e-7);
    assert(output(31)==output(16));
    // HIT now follows the cable slots too. Move the weak module from
    // slot 0 to slot 6. Its optimizer must follow it onto the second run.
    {
        Build swapped{Site::Flat,0,8,12};
        swapped.switchPort(0,6);
        swapped.pose[0].yaw=30;
        assert(tigoMaskFor(swapped,0)==0xf81ULL);
        swapped.tigoMask=1;
        assert(!tigoLayoutOK(swapped));
        swapped.pose[0].yaw=0;
        assert(tigoLayoutOK(swapped));
        const auto crossed=swapped.spec();
        assert(crossed.seriesSlot[0]==7 && crossed.seriesSlot[6]==1 && crossed.optimized==1);
        for(bool fitted:{false,true})
        {
            double sample[12]{};
            std::fill_n(sample,12,500.);
            sample[0]=100.;
            if(fitted) crossed.applyStrings(sample);
            else crossed.applyStrings(sample,0);
            double second=sample[0];
            for(int i=1;i<=6;++i) assert(sample[i]==500.);
            for(int i=7;i<12;++i) second+=sample[i];
            assert(std::abs(second-(fitted?2590.:2550.))<1.e-7);
        }
    }
    Build b{Site::Garden,0,8,6};
    assert(tigoMaskFor(b,0)==1ULL);
    b.pose[1].yaw=30;
    assert(tigoMaskFor(b,0)==63ULL);
    b.tigoMask=1ULL;
    assert(!tigoLayoutOK(b) && b.spec().optimized==0);
    b.tigoMask=0;
    b.pose[1].yaw=0;
    b.items=1;
    const auto p=b.center(0);
    auto& tree=b.decor[0];
    tree={Item::Maple,{Face::Ground,p.x-280.,p.y},0};
    tree.heightCm=630.;
    const energy::Sky sky(b.city,5);
    const auto hour=12.+sky.offset;
    assert(shadeAt(b,0,6,hour)>0. && shadeAt(b,0,6,2.)==0.);
    assert(shadeAt(b,0,6,hour)>shadeAt(b,1,6,hour));
    const auto shade=shadeAt(b,0,6,hour);
    const double shadow=b.forecast().total;
    Life l;
    l.begin(b,Policy::Self,2027,6,1,hour);
    const auto before=l.pv;
    b.tigoMask=tigoMaskFor(b,0);
    assert(tigoLayoutOK(b) && shadeAt(b,0,6,hour)==shade);
    const double after=b.forecast().total;
    assert(after>shadow);
    const auto preview=l.previewEnvironment(b);
    assert(l.pv==before && !l.currentBuild(b));
    const auto h=l.hour,stored=l.stored,kwh=l.total.pv;
    l.applyEnvironment(b);
    assert(l.pv==preview && preview>=before && l.currentBuild(b));
    assert(h==l.hour && l.stored==stored && l.total.pv==kwh);
    auto empty=b;
    empty.items=0;
    const auto ceiling=empty.forecast().total;
    assert(ceiling>after);
    // Removing the tree still leaves a 4+2 rack. The front row can shade
    // the back row in winter and vice versa under rear illumination.
    const auto fitted=empty.tigoMask;
    assert(empty.spec().shadows.active());
    empty.tigoMask=0;
    const double bare=empty.forecast().total;
    assert(ceiling<bare && bare-ceiling<.006*bare);
    solar::storagecycle::setOwnDrawEnabled(false);
    assert(empty.forecast().total==bare);
    empty.tigoMask=fitted;
    const double rack=empty.forecast().total;
    assert(rack>=bare);
    // With no obstruction at all, an optimizer with its own draw disabled
    // must not change this otherwise identical bifacial array.
    auto open=empty.spec();
    open.shadows={};
    energy::Annual result;
    result.update(open);
    const double clear=result.total;
    open.optimized=0;
    result.update(open);
    assert(result.total==clear && clear>rack);
    // Preserve the original single-face control with both rows in place.
    empty.rearEnabled=false;
    const double frontOnly=empty.forecast().total;
    empty.tigoMask=0;
    assert(empty.forecast().total==frontOnly);
    solar::storagecycle::setOwnDrawEnabled(true);
    b.unit=4;
    assert(!tigoLayoutOK(b) && tigoMaskFor(b,1)==0 && !b.spec().optimized);
    b.items=capacity;
    for(int i=1;i<capacity;++i)b.decor[i]=tree;
    assert(shadeAt(b,0,6,hour)==shade);
    tree.heightCm=200.;
    b.items=1;
    assert(shadeAt(b,0,6,hour)<shade);
    std::printf("Shade: %.2f kWh shaded, %.2f with Tigo, %.2f without tree; %.2f W -> %.2f W\n",
                shadow,after,ceiling,before,preview);
    std::printf("No idle draw: row mismatch %.6f kWh, clear control %.6f kWh.\n",rack-bare,clear);
}
