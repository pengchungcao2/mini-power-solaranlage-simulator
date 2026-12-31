// Full charge/discharge checks for the measured pairs in lab-evidence.json.
// These are calibration anchors. External checks are described in
// research/spec/measurement-calibration.md.
#include "../Source/Solarwerk/SolarGridCharging.h"
#include <cassert>
#include <cstdio>

using namespace solar;

static double cycle(int u,bool ac,int watts)
{
    Build b{Site::Tile,1,u,2};
    b.resetPose();
    auto spec=b.spec(); spec.storage.thermal=false;
    assert(spec.storageWh>0. && spec.storage.count);
    gridcharge::detail::System sys(spec,gridcharge::device(b));
    gridcharge::detail::Store soc{};
    // Lab PV data count DC at the inlet. The production meter provides
    // AC-equivalent W, whereas measured mains purchases are already AC.
    const double inverter=efficiency::conversion(b).percent*.01;
    gridcharge::detail::Slot fill{12,.35,0.,ac?0.:750.*inverter,0.,20.};
    gridcharge::detail::Slot drain{22,.35,double(watts),0.,0.,20.};
    fill.hours=drain.hours=1./60.;
    double in=0.,out=0.;
    for(int i=0;i<2000 && soc.level()+1.e-6<sys.cap;i++) {
         auto f=gridcharge::detail::step(sys,soc,fill,ac?10000.:0.,false);
         in+=f.pvCharge/inverter+f.gridCharge;
    }
    assert(std::abs(soc.level()-sys.cap)<1.e-5);
    for(int i=0;i<9000 && soc.level()>1.e-6;i++){
         auto f=gridcharge::detail::step(sys,soc,drain,0.,false);
         out+=f.output;
    }
    assert(soc.level()<1.e-5 && in>out && out>0.);
    return out/in;
}

static void sameChargeState()
{
    namespace gd=gridcharge::detail;
    for(int u:{2,3,4,5,7,16,23,solarbankMaxUnit})
    {
        Build b{Site::Tile,1,u,2};
        b.resetPose();
        auto spec=b.spec(); spec.storage.thermal=false;
        gd::System sys(spec,gridcharge::device(b));
        assert(sys.gridW>0. && sys.cap>=300.);
        for(int w:{50,100,200,300,500,800})
        {
            gd::Slot drain{22,.35,double(w),0.,0.,20.};
            drain.hours=1./60.;
            double baseline=0.;
            for(double share:{0.,.5,1.})
            {
                gd::Store state{};
                state.sun=300.*(1.-share);
                state.grid=300.*share;
                double total=0.,draw=0.;
                for(int m=0;m<500 && state.level()>1.e-8;++m)
                {
                    const auto f=gd::step(sys,state,drain,0.,false);
                    total+=f.output; draw+=f.taken;
                }
                assert(total>0. && total<300. && std::abs(draw-300.)<1.e-6);
                if(!share) baseline=total;
                else assert(std::abs(total-baseline)<1.e-6);
            }
        }
        if(u==5 || u==23)
        {
            // Equal charging and discharging watts in the measured AC tests.
            const auto steady=[&](double w){
                return sys.gridPoint(20.,w,0.).inLeg*sys.gridPoint(20.,0.,w).outLeg;
            };
            if(u==5)
            {
                assert(std::abs(steady(200.)-.503)<1.e-7);
                assert(std::abs(steady(500.)-.807)<1.e-7);
                assert(std::abs(steady(800.)-.858)<1.e-7);
                const auto full=sys.gridPoint(20.,sys.gridW,0.);
                assert(full.chargeW==2000.);
                assert(std::abs(full.inLeg*sys.gridPoint(20.,0.,200.).outLeg-.800)<1.e-7);
            }
            else assert(std::abs(steady(250.)-.710)<1.e-7);
        }
    }
}

int main()
{
    sameChargeState();
    struct Pair { int unit,watts; double low,high,ac; };
    const Pair pairs[]={
        { 2,150,.716,.835,.813}, // Solarbank 3 Pro
        { 4,200,.770,.843,.770}, // Solarbank 4 Pro
        { 7,200,.750,.826,.739}, // STREAM Ultra
        {16,200,.684,.799,.651}, // STREAM 5000
        {23,200,.862,.882,.849}  // SolarFlow 2400 Pro
    };
    for(const auto& p:pairs)
    {
        const double low=cycle(p.unit,false,p.watts);
        const double high=cycle(p.unit,false,800);
        assert(std::abs(low-p.low)<1.e-7 && std::abs(high-p.high)<1.e-7);
        // Halfway in output watts, input watts must be halfway too.
        const double expected=(p.watts+800.)/(p.watts/p.low+800./p.high);
        assert(std::abs(cycle(p.unit,false,(800+p.watts)/2)-expected)<1.e-7);
        assert(std::abs(cycle(p.unit,true,800)-p.ac)<1.e-7);
        assert(cycle(p.unit,false,50)<low);
    }
    std::puts("PASS: 8 devices x 6 loads x 3 origins, 5 AC points, 5 paired PV cycles, low-load losses and separate AC cycles.");
}
