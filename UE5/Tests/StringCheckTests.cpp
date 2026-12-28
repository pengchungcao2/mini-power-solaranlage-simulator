// Electrical fit of modules on one input. The module and input figures below
// are round illustration values in the range of a 500 Wp glass-glass module
// and a low-voltage storage input. They are not taken from a data sheet.
#include "../Source/Solarwerk/SolarStringCheck.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace solar::stringcheck;

namespace
{
bool near(double A,double B,double Tolerance=1.e-6) { return std::fabs(A-B)<=Tolerance; }

constexpr Module Sample{500.,45.,38.,14.,13.2,-.25,-.30,.045,45.};
// One input: 60 V limit, tracker 16 to 55 V from 20 V, 22 A, 25 A, 625 W.
constexpr Input Port{60.,20.,16.,55.,22.,25.,625.};
}

int main()
{
    // One module on the input fits, apart from nothing being clipped.
    {
        const auto F=check(Sample,Port,{1,1});
        assert(F.complete());
        assert(F.worst()==Level::Ok);
        assert(near(F.hotCell,35.+25./800.*1000.));
        assert(near(F.vocCold,45.*(1.+.25*.01*35.)));
        assert(F.vocCold<60. && F.vmpHot>20. && F.vmpCold<55.);
        assert(near(F.pUsable,500.) && near(F.clipShare,0.));
    }
    // Two modules in parallel on that input: the case the owner described.
    // Current and power are clipped, and the short-circuit current is above
    // the input's rating.
    {
        const auto F=check(Sample,Port,{1,2});
        assert(F.voltage==Level::Ok && F.window==Level::Ok);
        assert(F.current==Level::Limited && near(F.iOperating,26.4));
        assert(F.shortCircuit==Level::Unsafe && F.iShort>25.);
        assert(F.power==Level::Limited && near(F.pUsable,625.) && near(F.clipShare,.375));
        assert(F.worst()==Level::Unsafe);
    }
    // Two in series: the cold open-circuit voltage is far above the limit.
    {
        const auto F=check(Sample,Port,{2,1});
        assert(F.voltage==Level::Unsafe && F.vocCold>90.);
        assert(F.current==Level::Ok && F.shortCircuit==Level::Ok);
        assert(F.window==Level::Limited);
        assert(F.worst()==Level::Unsafe);
    }
    // A larger input takes the pair without loss.
    {
        Input Wide=Port;
        Wide.iMax=30.; Wide.iscMax=36.; Wide.pMax=1200.;
        const auto F=check(Sample,Wide,{1,2});
        assert(F.worst()==Level::Ok && near(F.clipShare,0.));
    }
    // Missing figures answer Unknown and are never guessed.
    {
        Module Bare=Sample;
        Bare.vocPerK=0.; Bare.noct=0.;
        const auto F=check(Bare,Port,{1,1});
        assert(F.voltage==Level::Unknown && F.window==Level::Unknown);
        assert(F.shortCircuit==Level::Unknown);
        assert(F.current==Level::Ok && F.power==Level::Ok);
        assert(!F.complete() && F.worst()==Level::Unknown);
        Input Blank;
        const auto G=check(Sample,Blank,{1,1});
        assert(!G.complete() && G.worst()==Level::Unknown);
        assert(G.vocCold>0. && G.pArray>0.);
    }
    // An unsafe rule outranks an unknown one, and an unknown one is not
    // hidden behind a limited one.
    {
        Input Partial;
        Partial.iscMax=25.;
        assert(check(Sample,Partial,{1,2}).worst()==Level::Unsafe);
        Input Loose;
        Loose.pMax=625.;
        const auto F=check(Sample,Loose,{1,2});
        assert(F.power==Level::Limited && F.worst()==Level::Unknown && !F.complete());
    }
    // A missing Isc coefficient leaves the short-circuit rule open.
    {
        Module NoAlpha=Sample;
        NoAlpha.iscPerK=0.;
        const auto F=check(NoAlpha,Port,{1,2});
        assert(F.shortCircuit==Level::Unknown && F.worst()==Level::Unknown);
        assert(F.current==Level::Limited);
    }
    // Invalid layouts give no result instead of a division by zero.
    assert(!check(Sample,Port,{0,1}).complete());

    // Temperature: a hot roof costs power, a cold clear day gains some.
    {
        const double Hot=cellTemperature(35.,1000.,45.);
        assert(near(modulePower(Sample,1000.,25.),500.));
        assert(near(modulePower(Sample,1000.,Hot),500.*(1.-.30*.01*(Hot-25.))));
        assert(modulePower(Sample,1000.,Hot)<450.);
        assert(modulePower(Sample,1000.,0.)>500.);
        assert(near(modulePower(Sample,0.,25.),0.));
        assert(near(modulePower(Sample,500.,25.),250.));
    }
    // Ageing: one percent in the first year, 0.4 percent a year after it.
    {
        assert(near(remainingShare(0,1.,.4),1.));
        assert(near(remainingShare(1,1.,.4),.99));
        assert(near(remainingShare(10,1.,.4),.954));
        assert(near(remainingShare(25,1.,.4),.894));
        assert(near(remainingShare(400,1.,.4),0.));
        assert(near(remainingShare(25,0.,0.),1.));
    }
    // Clipping at a moment in time.
    assert(near(usable(Port,400.),400.) && near(usable(Port,900.),625.) && near(usable(Port,-5.),0.));
    assert(near(usable(Input{},900.),900.));

    // The whole check is usable at compile time.
    static_assert(check(Sample,Port,{1,2}).worst()==Level::Unsafe);
    static_assert(check(Sample,Port,{1,1}).worst()==Level::Ok);

    std::puts("StringCheckTests passed");
    return 0;
}
