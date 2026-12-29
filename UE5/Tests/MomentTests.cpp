// The reading of the live meter: Life::moment() stands on the power levels of
// the running appliances, keeps the balance in every reading, averages to the
// means of the step and holds still within one display span.
#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

using namespace solar;
namespace ls=solar::loadseconds;

namespace
{
std::unique_ptr<Life> noon(const Build& b,bool fine)
{
    ls::setEnabled(fine);
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Self,2027,6,14,0.);
    sim->autoEvents=false;
    sim->stored=.5*b.storage();
    sim->advance(b,Policy::Self,12.5);
    return sim;
}
bool balanced(const Life::Moment& m)
{
    return std::abs(m.pv+m.discharge+m.gridIn-(m.load+m.charge+m.gridOut))<1.e-6;
}
void sweep(Site site,int unit,int count)
{
    Build b{site,0,unit,count};
    b.city=0;
    b.resetPose();
    // Plain load: the reading is the step itself.
    {
        const auto plain=noon(b,false);
        const auto m=plain->moment(1.);
        assert(m.pv==plain->pv && m.load==plain->load && m.gridIn==plain->gridIn && m.gridOut==plain->gridOut);
    }
    const auto sim=noon(b,true);
    assert(sim->pv>50.);
    // Far faster than a display can follow: the means, both directions.
    const auto mean=sim->moment(1.e9);
    assert(balanced(mean));
    assert(mean.gridIn>=sim->gridIn-1.e-9 && mean.gridOut>=sim->gridOut-1.e-9);
    assert(std::abs((mean.gridIn-mean.gridOut)-(sim->gridIn-sim->gridOut))<1.e-9);
    assert(mean.pv==sim->pv && mean.load==sim->load);
    // Second by second over many days of this hour.
    Life probe=*sim;
    double in=0.,out=0.,load=0.,pv=0.,charge=0.,discharge=0.,peakIn=0.,peakOut=0.;
    long long shots=0;
    bool boughtInSun=false;
    for(int d=0;d<60;++d)
        for(int s=0;s<3600;s+=3)
        {
            probe.days=sim->days+d;
            probe.hour=12.+s/3600.;
            const auto m=probe.moment(1.);
            assert(balanced(m));
            assert(m.gridIn>=0. && m.gridOut>=0. && m.charge>=0. && m.discharge>=0.);
            in+=m.gridIn; out+=m.gridOut; load+=m.load; pv+=m.pv; charge+=m.charge; discharge+=m.discharge;
            peakIn=std::max(peakIn,m.gridIn);
            peakOut=std::max(peakOut,m.gridOut);
            boughtInSun|=m.pv>50. && m.gridIn>50.;
            ++shots;
        }
    in/=shots; out/=shots; load/=shots; pv/=shots; charge/=shots; discharge/=shots;
    std::printf("site %d unit %d: load %.1f / %.1f W, in %.1f / %.1f W, out %.1f / %.1f W, charge %.1f / %.1f W, peak in %.0f W\n",
        int(site),unit,load,mean.load,in,mean.gridIn,out,mean.gridOut,charge,mean.charge,peakIn);
    std::fflush(stdout);
    assert(std::abs(load-mean.load)<.03*mean.load+2.);
    assert(std::abs(pv-mean.pv)<.03*mean.pv+2.);
    assert(std::abs(in-mean.gridIn)<.08*mean.gridIn+4.);
    assert(std::abs(out-mean.gridOut)<.08*mean.gridOut+4.);
    assert(std::abs(charge-mean.charge)<.08*mean.charge+4.);
    assert(std::abs(discharge-mean.discharge)<.08*mean.discharge+4.);
    // The point of the reading: a purchase while the modules deliver.
    assert(boughtInSun && peakIn>500.);
    // One display span, one reading.
    probe.days=sim->days;
    probe.hour=12.+60./3600.;
    const auto first=probe.moment(30.);
    probe.hour=12.+75./3600.;
    const auto same=probe.moment(30.);
    probe.hour=12.+95./3600.;
    const auto next=probe.moment(30.);
    assert(first.load==same.load && first.gridIn==same.gridIn && first.gridOut==same.gridOut);
    assert(balanced(first) && balanced(next));
    ls::setEnabled(false);
}
}

int main()
{
    // The reading describes the household. The storage's own draw has its
    // own test, StandbyTests.
    storagecycle::setOwnDrawEnabled(false);
    sweep(Site::Balcony,0,2);
    sweep(Site::Balcony,2,2);
    sweep(Site::Garden,2,4);
    std::puts("moment: balance in every reading, means of the step, purchase beside sun, steady display span");
    return 0;
}
