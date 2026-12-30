#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using namespace solar;
    using Why=Life::FlowReason;
    Build b{Site::Balcony,0,2,2};
    b.resetPose();
    auto l=std::make_unique<Life>();
    l->begin(b,Policy::Reserve,2027,7,1,1.);
    l->autoEvents=false;
    l->reservePercent=65;
    l->stored=b.storage()*.65;
    l->advance(b,Policy::Reserve,0.);
    const auto at=l->moment(1.);
    const auto floor=l->explain(at);
    assert(at.gridIn>0. && at.discharge==0. && floor.why==Why::Reserve && std::abs(floor.percent-65.)<1.e-6);
    const double wh=l->stored;
    // Both signs at the grid meter are possible within a sampled window.
    loadseconds::setMeter(loadseconds::Meter::Balanced);
    assert(l->explain({650.,550.,20.,120.}).why==Why::Peaks);
    loadseconds::setMeter(loadseconds::Meter::PerPhase);
    assert(l->explain({650.,550.,20.,120.}).why==Why::Phases);
    loadseconds::setMeter(loadseconds::Meter::Balanced);
    const auto captured=l->explain({1100.,900.,100.,0.,300.});
    assert(captured.why==Why::Charging && captured.acW==800.);
    assert(l->explain({600.,500.,0.,100.}).why==Why::Solar);
    l->ev.gridW=200.;
    assert(l->explain({0.,500.,500.}).why==Why::Car);
    l->ev.gridW=0.;
    assert(l->stored==wh && l->reservePercent==65);
    l->advance(b,Policy::Direct,0.);
    assert(l->explain(l->moment(1.)).why==Why::Direct);
    l->isolated=true;
    assert(l->explain(l->moment(1.)).why==Why::Isolated);
    std::puts("Live flow explanations passed.");
}
