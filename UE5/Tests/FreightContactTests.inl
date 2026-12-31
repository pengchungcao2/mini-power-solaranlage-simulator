// Standalone regression. Use cl /TpFreightContactTests.inl with the usual test objects.
#include <cassert>
#include <iostream>
#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarFreightRoute.h"

int main()
{
    using Cab=solartruck::CabTrim;
    using Jack=solartruck::PalletJack;
    constexpr double eps=1.e-8;
    // The old blade centre sat inside the windscreen, the indicator and
    // running light intersected and the reflectors shared the rail face.
    const double oldBlade=7.*std::cos(.165)-33.*std::sin(.165)-1.5-.95;
    assert(oldBlade<0. && 89.+33.*.5>105.-2.5 && 125.+1.==121.+5.);
    assert(Cab::BladeDepth-(Cab::GlassThickness+Cab::BladeDiameter)*.5>=.19);
    assert(Cab::LampX+Cab::LampWidth*.5<Cab::SignalX-Cab::SignalWidth*.5);
    const double face=Cab::RailX+Cab::RailWidth*.5;
    assert(Cab::MarkerX-Cab::MarkerWidth*.5<face && Cab::MarkerX+Cab::MarkerWidth*.5>face);

    double oldWorst=0.,newWorst=0.,maxLift=0.;
    for(int step=0;step<=20;++step)
    {
        const double drop=step/20.;
        for(int sample=6000;sample<=12000;++sample)
        {
            const double d=sample*.01;
            const double top=d<=112.?-Jack::RibFall(std::ceil(d/7.)*7.-3.5,drop):
                (d<=113.5?-5.5:-5.9)*drop;
            const double grade=-Jack::RibFall(d,drop)-.4*drop*std::clamp((d-112.)/6.,0.,1.);
            const double support=Jack::SoleBase(d,drop);
            oldWorst=std::max(oldWorst,top-grade);
            newWorst=std::max(newWorst,top-support);
            maxLift=std::max(maxLift,support-grade);
            assert(support>=grade-eps && support<=eps);
        }
    }
    assert(oldWorst>.39 && newWorst<eps && maxLift<.43);
    std::cout<<"Ramp tread penetration in cm "<<oldWorst<<" -> "<<newWorst
             <<", peak correction "<<maxLift<<" cm\n";
}
