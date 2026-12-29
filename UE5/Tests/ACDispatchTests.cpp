#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cstdio>

int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    using namespace solar;
    Build bare{Site::Garden,0,1,4};
    bare.resetPose();
    Life start;
    start.begin(bare,Policy::Self,2027,1,1,0.);
    start.autoEvents=false;
    Life plain=start;
    plain.advance(bare,Policy::Self,365*24.);
    for(int id=0;id<acStoreCount;++id)
    {
        Build b=bare;
        b.acStore=id;
        b.acStoreOffset=85;
        assert(b.hasACStore() && !b.spec().dcChargeW);
        Life actual=start;
        actual.advance(b,Policy::Self,365*24.);
        const auto& t=actual.total;
        constexpr double rates[]={.781,.840,.864,.838};
        const double r=rates[id];
        assert(t.charge>0. && t.discharge>0.);
        assert(std::abs((actual.acceptedWh-actual.withdrawnWh-actual.stored)*.001)<1.e-6);
        assert(actual.acceptedWh<=t.charge*1000. && actual.withdrawnWh>=t.discharge*1000.);
        assert(t.charge*r>=t.discharge);
        assert(std::abs(t.pv-plain.total.pv)<1.e-6);
        assert(t.euro()>plain.total.euro());
        TestBench test;
        test.open(b,Policy::Self,start,false,0,2,0,365);
        assert(test.setup(0).hasACStore() && test.columns[0].cycle.roundTrip==r);
        assert(test.columns[0].cycle.calibrated && test.columns[0].cycle.source==TestBench::StorageCycle::LabReference);
        assert(std::string_view(test.columns[0].cycle.reference)=="AC");
        assert(test.cycle(1,1) && !test.setup(1).hasACStore() && test.renderSource(1)==1);
        assert(test.restore(1) && test.setup(1).hasACStore() && test.renderSource(1)==0);
        test.finish();
        const auto& result=test.columns[1];
        assert(std::abs(result.pv-t.pv)<1.e-5 && std::abs(result.saved-t.euro())<1.e-5);
        std::printf("PASS %s, cycle %.1f%%, PV %.3f kWh, AC in %.3f / out %.3f kWh, base %.2f, after %.2f, delta %.2f EUR\n",
            acStores[id].name,100*r,t.pv,t.charge,t.discharge,plain.total.euro(),t.euro(),t.euro()-plain.total.euro());
    }
}
