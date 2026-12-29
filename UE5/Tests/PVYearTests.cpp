#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main()
{
    using namespace solar;
    using energy::InputYear;
    assert(!(InputYear{100.,90.}).discourage());
    assert((InputYear{100.,89.999}).discourage());
    assert(!InputYear{}.discourage());

    // A real SXT parallel pair is unsafe regardless of the annual clipping.
    auto game=std::make_unique<Game>();
    auto& b=game->cfg;
    b={Site::Flat,0,22,5};
    b.resetPose();
    game->stage=Stage::BuildPlan;
    game->editing=true;
    assert(game->inputConflict() && !game->reviewOrder());
    assert(game->stage==Stage::BuildPlan && !game->paid);
    const auto rejected=game->inputYear();
    assert(!rejected.reference && !rejected.discourage());

    b={Site::Flat,0,1,4};
    b.resetPose();
    const auto rated=b.spec();
    assert(rated.tracked() && !game->inputConflict());
    const auto clean=game->inputYear();
    assert(clean.reference>0. && clean.planned<=clean.reference+1.e-6);
    assert(!clean.discourage());
    // On the 500 W module both coefficients and NOCT are known.
    const auto panel=pvdata::module(0);
    const double cold=energy::available(900.,0.,1.,1.,1.,0.,500,0.,.86,panel);
    const double hot=energy::available(900.,0.,1.,1.,1.,35.,500,0.,.86,panel);
    assert(cold>hot && hot>0.);
    // Four 33.5 V modules on one 200 V minimum tracker will never start.
    // The test fixture isolates the window, leaving all AC limits unchanged.
    auto shortString=rated;
    auto& p=shortString.inputs;
    p.groups=1;
    p.routes[0]={pvplan::device("sun15mb0"),0,0,4,1,false};
    for(int i=0;i<4;++i) p.channel[i]=0;
    assert(!p.unsafe() && p.limited());
    const auto loss=energy::inputYear(shortString);
    assert(loss.reference==clean.reference && loss.planned==0. && loss.discourage());
    // Missing NOCT must never be treated as a measured voltage cut.
    p.moduleIndex=1;
    shortString.watts=480;
    assert(p.unknown());
    const auto partial=energy::inputYear(shortString);
    assert(partial.planned>0.);
    std::printf("PV year: 4x500 W / HMS1600 %.3f -> %.3f kWh; short MB0 test string %.3f -> %.3f, partial %.3f.\n",
        clean.reference,clean.planned,loss.reference,loss.planned,partial.planned);
}
